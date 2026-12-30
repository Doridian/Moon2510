//! Local perspective controls for verified skirmish replay frames.
use super::{BOTTOM, Camera, Canvas, GOLD, INK, KeyCode, MUTED, PAPER, art};
use crate::{Match, Objective, display::App};
use moon2510::session::TICKS_PER_TURN;

const BUTTONS: [(KeyCode, f32, f32, &str); 4] = [
    (KeyCode::BracketLeft, 24., 144., "[ PREVIOUS"),
    (KeyCode::BracketRight, 176., 120., "] NEXT"),
    (KeyCode::Comma, 552., 112., ", BACK"),
    (KeyCode::Period, 672., 112., ". STEP"),
];
const TOP_OFFSET: f32 = 43.;
const HEIGHT: f32 = 37.;

impl App {
    pub(in crate::display) fn watching(&self) -> bool {
        self.state.as_ref().is_some_and(|state| {
            state.playback.is_some()
                && state.auto
                && state.peer.is_none()
                && state.game.objective() == Objective::None
                && (!state.finished() || self.frame_index < TICKS_PER_TURN)
        })
    }

    pub(in crate::display) fn switch_viewer(&mut self, next: bool) {
        if !self.watching() {
            return;
        }
        let Some(state) = &mut self.state else { return };
        let world = state.game.frame(self.frame_index);
        let viewer = if next {
            world
                .players()
                .find(|p| p.0 > state.player.0)
                .or_else(|| world.players().next())
        } else {
            world
                .players()
                .filter(|p| p.0 < state.player.0)
                .last()
                .or_else(|| world.players().last())
        };
        let Some(viewer) = viewer else { return };
        state.player = viewer;
        self.camera = Camera {
            zoom: self.camera.zoom,
            ..Camera::home(state, self.frame_index)
        };
        // Old poses and bursts might be outside this viewer's sight.
        self.headings = Default::default();
        self.headings.observe(world, viewer, self.camera.layer);
        self.phase = 1.;
        self.selected.clear();
        self.groups = Default::default();
        self.drag_start = None;
        self.panning_map = false;
        self.grab = None;
        self.placing = None;
        self.advance = None;
        self.orbital = None;
        self.gift_to = None;
        self.inputs.clear();
        self.undo.clear();
        self.notice = None;
    }

    pub(in crate::display) fn watch_hit(&self, c: &Canvas, [x, y]: [f32; 2]) -> Option<KeyCode> {
        let top = c.h - BOTTOM + TOP_OFFSET;
        if self.help_open
            || self.bookmarks.open
            || self.grab.is_some()
            || !self.watching()
            || !(top..top + HEIGHT).contains(&y)
        {
            return None;
        }
        BUTTONS
            .into_iter()
            .find_map(|(key, left, width, _)| (left..left + width).contains(&x).then_some(key))
    }

    pub(super) fn draw_watch(&self, c: &mut Canvas, state: &Match) -> bool {
        if !self.watching() {
            return false;
        }
        let top = c.h - BOTTOM + TOP_OFFSET;
        let hover = self.watch_hit(c, self.cursor.map(|v| v / c.scale));
        for (key, x, width, label) in BUTTONS {
            let (fill, ink) = if hover == Some(key) {
                (GOLD, INK)
            } else {
                (0x203342, PAPER)
            };
            c.rect(x, top, width, HEIGHT, fill);
            c.text(
                x + (width - 9. * 1.3 * label.len() as f32) * 0.5,
                top + 13.,
                label,
                1.3,
                ink,
            );
        }
        let world = self.visible_world(state);
        let player = state.player;
        let vision = if !world.fog_enabled() {
            "FULL VISION".into()
        } else if let Some(team) = world.team(player) {
            format!("TEAM {team} VISION")
        } else {
            "FOG OF WAR".into()
        };
        c.text(
            316.,
            top + 3.,
            &format!("P{} PERSPECTIVE", player.0),
            1.4,
            art::team(player),
        );
        c.text(316., top + 23., &vision, 1.25, MUTED);
        let hint = self
            .notice
            .as_deref()
            .unwrap_or(", / . STEP WITHIN LAST TURN");
        let scale = (366. / (9. * hint.len() as f32)).min(1.25);
        c.text(810., top + 3., hint, scale, GOLD);
        let action = if self.running { "PAUSE" } else { "PLAY" };
        c.text(
            810.,
            top + 23.,
            &format!("ENTER {action}   SPACE NEXT TURN"),
            1.25,
            PAPER,
        );
        true
    }
}
