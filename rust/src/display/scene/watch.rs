//! Local perspective controls for verified skirmish replay frames.
use super::{BOTTOM, Camera, Canvas, GOLD, INK, KeyCode, MUTED, PAPER, View, art};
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
        let camera = self.camera_hint(c, world, view);
        let hint = self
            .notice
            .as_deref()
            .or(camera.as_deref())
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
