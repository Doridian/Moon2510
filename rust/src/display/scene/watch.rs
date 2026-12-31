//! Local perspective controls for verified skirmish replay frames.
use super::{BOTTOM, Camera, Canvas, GOLD, INK, KeyCode, MUTED, PAPER, View, art};
use crate::{Match, Objective, display::App};
use moon2510::session::TICKS_PER_TURN;

const BUTTONS: [(KeyCode, f32, f32, &str); 6] = [
    (KeyCode::BracketLeft, 24., 126., "[ PREVIOUS"),
    (KeyCode::BracketRight, 158., 106., "] NEXT"),
    (KeyCode::PageUp, 442., 118., "PGUP -TURN"),
    (KeyCode::Comma, 568., 90., ", -TICK"),
    (KeyCode::Period, 666., 90., ". +TICK"),
    (KeyCode::PageDown, 764., 118., "PGDN +TURN"),
];
const TOP_OFFSET: f32 = 43.;
const HEIGHT: f32 = 37.;
const PLAYER_X: f32 = 276.;
const HINT_X: f32 = 894.;

fn button_at(x: f32) -> Option<KeyCode> {
    BUTTONS
        .into_iter()
        .find_map(|(key, left, width, _)| (left..left + width).contains(&x).then_some(key))
}

impl App {
    pub(in crate::display) fn replay_clean(&self) -> bool {
        self.replay_hud_hidden
            && self.watching()
            && !self.help_open
            && !self.bookmarks.open
            && !self.viewing_results()
    }

    pub(in crate::display) fn watching(&self) -> bool {
        self.state.as_ref().is_some_and(|state| {
            state.playback.is_some()
                && state.auto
                && state.peer.is_none()
                && state.game.objective() == Objective::None
                && (self.review_back > 0 || !state.finished() || self.frame_index < TICKS_PER_TURN)
        })
    }

    pub(in crate::display) fn switch_viewer(&mut self, next: bool) {
        if !self.watching() {
            return;
        }
        let Some(state) = &self.state else { return };
        let world = self.review_game(state).frame(self.frame_index);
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
        let camera = Camera {
            perspective: self.camera.perspective,
            yaw: self.camera.yaw,
            zoom: self.camera.zoom,
            ..Camera::new(world, viewer)
        };
        // Old poses and bursts might be outside this viewer's sight.
        let headings = self.review_headings(state, viewer, camera.layer);
        let Some(state) = &mut self.state else { return };
        state.player = viewer;
        self.camera = camera;
        self.headings = headings;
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
            || self.replay_clean()
            || self.bookmarks.open
            || self.grab.is_some()
            || !self.watching()
            || !(top..top + HEIGHT).contains(&y)
        {
            return None;
        }
        button_at(x)
    }

    // Use the same physical pointer and projected tile as a click. Show
    // coordinates even over fog without querying any unit or ore there.
    fn camera_hint(
        &self,
        c: &Canvas,
        world: &moon2510::world::World,
        view: &View,
    ) -> Option<String> {
        let cursor = self.cursor.map(|v| v / c.scale);
        let tile = view.pick(c, world, cursor).or_else(|| {
            let [x, y] = view.minimap_focus(cursor)?;
            Some(moon2510::world::Pos {
                x: (x as u16).min(world.land().width() - 1),
                y: (y as u16).min(world.land().height() - 1),
            })
        })?;
        Some(format!(
            "TILE {} {}   ZOOM {:.2}",
            tile.x, tile.y, self.camera.zoom
        ))
    }

    pub(super) fn draw_watch(&self, c: &mut Canvas, state: &Match, view: &View) -> bool {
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
            let scale = ((width - 10.) / (9. * label.len() as f32)).min(1.3);
            c.text(
                x + (width - 9. * scale * label.len() as f32) * 0.5,
                top + 13.,
                label,
                scale,
                ink,
            );
        }
        let world = self.review_game(state).frame(self.frame_index);
        let player = state.player;
        let vision = if !world.fog_enabled() {
            "FULL VISION".into()
        } else if let Some(team) = world.team(player) {
            format!("TEAM {team} VISION")
        } else {
            "FOG OF WAR".into()
        };
        let perspective = if self.review_back > 0 {
            let ticks = state.game.world().tick().saturating_sub(world.tick());
            format!("P{}  {ticks} TICKS BACK", player.0)
        } else {
            format!("P{} PERSPECTIVE", player.0)
        };
        c.text(
            PLAYER_X,
            top + 3.,
            &perspective,
            (154. / (9. * perspective.len() as f32)).min(1.25),
            art::team(player),
        );
        c.text(PLAYER_X, top + 23., &vision, 1.2, MUTED);
        let camera = self.camera_hint(c, world, view);
        let hint = self
            .notice
            .as_deref()
            .or(camera.as_deref())
            .unwrap_or("PGUP/PGDN PREV/NEXT TURN");
        let action = if self.running { "PAUSE" } else { "PLAY" };
        let space = if self.review_back > 0 {
            "LATEST"
        } else {
            "NEXT TURN"
        };
        let playback = format!("ENTER {action}   SPACE {space}   H HUD");
        for (line, dy, color) in [(hint, 3., GOLD), (playback.as_str(), 23., PAPER)] {
            let scale = ((c.w - HINT_X - 24.) / (9. * line.len() as f32)).min(1.25);
            c.text(HINT_X, top + dy, line, scale, color);
        }
        true
    }
}

#[test]
fn replay_strip_keeps_perspective_and_tick_targets_around_turn_controls() {
    for (x, key) in [
        (98., KeyCode::BracketLeft),
        (220., KeyCode::BracketRight),
        (501., KeyCode::PageUp),
        (608., KeyCode::Comma),
        (728., KeyCode::Period),
        (823., KeyCode::PageDown),
    ] {
        assert_eq!(button_at(x), Some(key));
    }
    let mut right = 0.;
    for (key, left, width, label) in BUTTONS {
        assert!(left >= right + 8.);
        assert!(width >= 9. * label.len() as f32 + 10.);
        assert_eq!(button_at(left), Some(key));
        right = left + width;
        assert_eq!(button_at(right), None);
    }
    assert_eq!(button_at(PLAYER_X), None);
    assert_eq!(button_at(PLAYER_X + 154.), None);
    assert!(right + 8. <= HINT_X);
    let c = Canvas::new(1200, 740);
    assert!(HINT_X + 9. * "ENTER PAUSE   SPACE NEXT TURN".len() as f32 <= c.w - 24.);
}

#[test]
fn camera_readout_tracks_board_and_minimap_without_probing_fog() -> crate::Result<()> {
    use moon2510::{land::Land, world::Pos};
    let mut app = crate::display::tests::client_on(Land::flat(64, 64)?);
    let state = app.state.take().unwrap();
    let game = state.game.with_fog()?;
    let world = game.world();
    let far = Pos { x: 63, y: 63 };
    assert!(!world.visible(state.player, far));
    app.camera.zoom = 1.25;
    app.camera.focus = [8.5, 9.5];
    for size in [[1200, 740], [2400, 1480]] {
        let c = Canvas::new(size[0], size[1]);
        let view = app.camera.view(&c, world);
        let map = view.minimap.as_ref().unwrap();
        let physical = |point: [f32; 2]| point.map(|p| p * c.scale);
        app.cursor = physical(map.center(far));
        assert_eq!(
            app.camera_hint(&c, world, &view).as_deref(),
            Some("TILE 63 63   ZOOM 1.25")
        );
        let at = Pos { x: 8, y: 9 };
        app.cursor = physical(view.center(at));
        assert_eq!(
            app.camera_hint(&c, world, &view).as_deref(),
            Some("TILE 8 9   ZOOM 1.25")
        );
        app.cursor = physical([24., c.h - 30.]);
        assert_eq!(app.camera_hint(&c, world, &view), None);
        let [left, bottom] = map.lower_left();
        app.cursor = physical([left + 1., bottom - 1.]);
        assert_eq!(app.camera_hint(&c, world, &view), None);
    }
    Ok(())
}
