//! A skirmish replay cursor can move independently of the verified session.
//! Offline exports, live matches and missions never retain this history.
use super::{App, Match, TICKS_PER_TURN, facing::Headings};
use moon2510::session::Session;
use moon2510::{mission::Layer, world::Player};

const LAST: usize = TICKS_PER_TURN - 1;

/// Last visual state immediately before the retained frames. Keep it
/// separate per perspective so switching viewers never imports hidden
/// movement or damage. No world, GPU handles or additional turns survive.
#[derive(Default)]
pub(super) struct Seed(std::collections::BTreeMap<(u8, Layer), Headings>);

impl Seed {
    pub(super) fn absorb(&mut self, game: &Session, models: Option<&super::models::Models>) {
        for index in 0..=last_frame(game) {
            let world = game.frame(index);
            let underground = world.units().any(|u| u.layer() == Layer::Tunnel);
            for viewer in world.players() {
                self.0
                    .entry((viewer.0, Layer::Surface))
                    .or_default()
                    .observe_placed(world, viewer, Layer::Surface, models);
                // Most skirmishes never use the tunnel layer. Once used,
                // keep observing empty ticks too so earlier effects expire.
                let key = (viewer.0, Layer::Tunnel);
                if underground || self.0.contains_key(&key) {
                    self.0
                        .entry(key)
                        .or_default()
                        .observe(world, viewer, Layer::Tunnel);
                }
            }
        }
    }
}

fn last_frame(game: &Session) -> usize {
    if game.frame(0).tick() == game.world().tick() {
        0
    } else {
        LAST
    }
}

impl App {
    // The reader has consumed its final block. Only the home menu keeps
    // this window open. History navigation must never read another block.
    pub(super) fn at_home_replay_end(&self) -> bool {
        self.frame_index == TICKS_PER_TURN
            && self.review_back == 0
            && self.state.as_ref().is_some_and(|s| {
                self.can_return_to_menu(s)
                    && s.playback.as_ref().is_some_and(|r| r.at_verified_end())
            })
    }

    pub(super) fn show_latest(&self) -> bool {
        self.review_back != 0
            || (self.frame_index < TICKS_PER_TURN
                && self
                    .state
                    .as_ref()
                    .is_some_and(|s| s.playback.as_ref().is_some_and(|r| r.at_verified_end())))
    }

    pub(super) fn review_game<'a>(&self, state: &'a Match) -> &'a Session {
        if self.review_back == 0 {
            return &state.game;
        }
        state
            .playback
            .as_ref()
            .and_then(|r| r.previous(self.review_back))
            .expect("review cursor only enters a retained turn")
    }

    // Reconstruct bearings, flashes and casualties in chronological order.
    // A later observation must never supply the heading of an earlier unit.
    pub(super) fn review_headings(&self, state: &Match, viewer: Player, layer: Layer) -> Headings {
        let mut headings = self
            .review_seed
            .0
            .get(&(viewer.0, layer))
            .cloned()
            .unwrap_or_default();
        let mut observe = |game: &Session, last: usize| {
            for index in 0..=last.min(last_frame(game)) {
                headings.observe_placed(game.frame(index), viewer, layer, self.model.as_deref());
            }
        };
        if let Some(reader) = &state.playback {
            let mut oldest = self.review_back;
            while reader.previous(oldest + 1).is_some() {
                oldest += 1;
            }
            for back in (self.review_back + 1..=oldest).rev() {
                if let Some(game) = reader.previous(back) {
                    observe(game, LAST);
                }
            }
        }
        observe(self.review_game(state), self.frame_index);
        headings.settle();
        headings
    }

    pub(super) fn review_frame(&mut self, back: usize, frame: usize) {
        let Some(state) = &self.state else { return };
        self.running = false;
        self.inspecting_tick = true;
        self.phase = 1.;
        if back != 0
            && state
                .playback
                .as_ref()
                .and_then(|r| r.previous(back))
                .is_none()
        {
            self.notice = Some("START OF REPLAY HISTORY".into());
            self.headings.settle();
            return;
        }
        // At EOF the settled frame and the last captured tick are
        // identical. Return to the settled HUD, including report access.
        let frame = if back == 0
            && frame == LAST
            && state.playback.as_ref().is_some_and(|r| r.at_verified_end())
        {
            TICKS_PER_TURN
        } else {
            frame
        };
        self.review_back = back;
        self.drag_start = None;
        self.panning_map = false;
        // The old camera may have seen units, flashes or headings which
        // have not yet appeared on the destination tick.
        self.headings = Default::default();
        self.notice = None;
        self.show_frame(frame);
        if let Some(state) = &self.state {
            self.headings = self.review_headings(state, state.player, self.camera.layer);
        }
    }

    pub(super) fn inspect_turn(&mut self, forward: bool) {
        let back = if forward {
            self.review_back.saturating_sub(1)
        } else {
            self.review_back + 1
        };
        self.review_frame(back, LAST);
    }

    pub(super) fn inspect_tick(&mut self, forward: bool) {
        let Some(state) = &self.state else { return };
        let game = self.review_game(state);
        // The opening (including a CLI start checkpoint) has only one
        // presentation frame. A complete turn has TICKS_PER_TURN of them.
        let single = game.frame(0).tick() == game.world().tick();
        let index = self.frame_index.min(LAST);
        if forward {
            if !single && index < LAST {
                self.review_frame(self.review_back, index + 1);
            } else if self.review_back > 0 {
                self.review_frame(self.review_back - 1, 0);
            } else {
                self.review_frame(0, LAST);
                self.notice = Some("SPACE TO READ THE NEXT TURN".into());
            }
        } else if !single && index > 0 {
            self.review_frame(self.review_back, index - 1);
        } else {
            self.inspect_turn(false);
        }
    }
}
