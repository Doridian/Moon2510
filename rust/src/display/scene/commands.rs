//! Vehicle commands share the keyboard handlers and the same logical hit areas
//! at every display scale. The top of the panel remains reserved for unit data.
use super::{
    ATTACK_MOVE, Advance, BOTTOM, Canvas, GOLD, INK, KeyCode, MAX_WAYPOINTS, MOVE, MUTED,
    Objective, PAPER, PATROL, Pos,
};
use crate::{Match, display::App};
use moon2510::world::RoutePreview;

const TOP: f32 = 39.;
const HEIGHT: f32 = 28.;
const RIGHT: f32 = 1176.;
const WAYPOINT: &str = if cfg!(target_os = "macos") {
    "CTRL/CMD+RMB"
} else {
    "CTRL+RMB"
};

#[derive(Clone, Copy)]
struct Button {
    key: KeyCode,
    cap: &'static str,
    label: &'static str,
    x: f32,
    width: f32,
    color: u32,
}

impl Button {
    const fn new(
        key: KeyCode,
        cap: &'static str,
        label: &'static str,
        x: f32,
        width: f32,
        color: u32,
    ) -> Self {
        Self {
            key,
            cap,
            label,
            x,
            width,
            color,
        }
    }

    fn at(c: &Canvas, [x, y]: [f32; 2]) -> Option<Self> {
        let top = c.h - BOTTOM + TOP;
        if !(top..top + HEIGHT).contains(&y) {
            return None;
        }
        BUTTONS
            .into_iter()
            .find(|b| (b.x..b.x + b.width).contains(&x))
    }
}

const BUTTONS: [Button; 6] = [
    Button::new(KeyCode::KeyA, "A", "ATTACK MOVE", 24., 228., ATTACK_MOVE),
    Button::new(KeyCode::KeyQ, "Q", "PATROL", 259., 154., PATROL),
    Button::new(KeyCode::KeyW, "W", "HOLD", 420., 140., GOLD),
    Button::new(KeyCode::KeyS, "S", "STOP", 567., 142., PAPER),
    Button::new(KeyCode::KeyI, "I", "NEXT IDLE", 716., 192., MOVE),
    Button::new(KeyCode::Backspace, "BACKSPACE", "UNDO", 915., 261., PAPER),
];

// One pick and one optional route search supply both the board and the bar.
#[derive(Default)]
pub(super) struct BoardHint {
    tile: Option<Pos>,
    pub(super) blocked: Option<&'static str>,
    pub(super) route: Option<(Pos, RoutePreview)>,
}

impl App {
    fn command_bar_visible(&self, state: &Match) -> bool {
        !state.auto
            && state.playback.is_none()
            && !self.displayed_finished(state)
            && state.game.objective() == Objective::None
            && !self.bookmarks.open
            && !self.help_open
            && self.placing.is_none()
            && self.orbital.is_none()
            && self.can_attack_move(self.visible_world(state), state.player)
    }

    fn command_enabled(&self, key: KeyCode) -> bool {
        key != KeyCode::Backspace || self.advance.is_some() || !self.undo.is_empty()
    }

    pub(super) fn board_hint(&self, state: &Match, tile: Option<Pos>) -> BoardHint {
        let blocked = tile.and_then(|to| self.blocked_advance(state, to));
        let route = if self.advance.is_some()
            && self.show_range
            && blocked.is_none()
            && let (Some(to), Some(id)) = (tile, self.single())
            && self.command_bar_visible(state)
        {
            let world = self.visible_world(state);
            world.unit(id).and_then(|unit| {
                world
                    .known_route(state.player, id, to)
                    .map(|route| (unit.pos(), route))
            })
        } else {
            None
        };
        BoardHint {
            tile,
            blocked,
            route,
        }
    }

    pub(in crate::display) fn command_bar_hit(
        &self,
        c: &Canvas,
        state: &Match,
        cursor: [f32; 2],
    ) -> Option<KeyCode> {
        let button = Button::at(c, cursor)?;
        (!state.finished() && self.command_bar_visible(state) && self.command_enabled(button.key))
            .then_some(button.key)
    }

    fn command_hint(
        &self,
        hover: Option<KeyCode>,
        state: &Match,
        board: &BoardHint,
    ) -> (String, u32) {
        if let Some(notice) = &self.notice {
            return (notice.clone(), GOLD);
        }
        if let Some(mode) = self.advance {
            if let Some(reason) = board.blocked {
                return (
                    format!("{reason}   CHOOSE ANOTHER TILE   ESC CANCEL"),
                    super::BLOCKED_ORDER,
                );
            }
            if let Some((_, route)) = &board.route {
                let (prompt, color) = match mode {
                    Advance::AttackMove => ("RMB DESTINATION", ATTACK_MOVE),
                    Advance::Patrol => ("RMB ENDPOINT   OUTBOUND", PATROL),
                };
                let steps = route.steps.len();
                let ticks = route.ticks;
                let step = if steps == 1 { "STEP" } else { "STEPS" };
                let tick = if ticks == 1 { "TICK" } else { "TICKS" };
                return (
                    format!("{prompt}   EST. {steps} {step}  {ticks} {tick}   ESC CANCEL"),
                    color,
                );
            }
            return match mode {
                Advance::AttackMove => (
                    "RMB DESTINATION   FIRE IN RANGE AND HOLD ON ARRIVAL   ALT ROUTE   A OR ESC CANCEL".into(),
                    ATTACK_MOVE,
                ),
                Advance::Patrol => (
                    "RMB ENDPOINT   PATROL BETWEEN HERE AND THERE   ALT ROUTE   Q OR ESC CANCEL".into(),
                    PATROL,
                ),
            };
        }
        let hint = match hover {
            Some(KeyCode::KeyA) => "ATTACK MOVE   CHOOSE A DESTINATION WITH RMB   HOLD ON ARRIVAL",
            Some(KeyCode::KeyQ) => "PATROL   CHOOSE THE OTHER END WITH RMB   RETURN AND REPEAT",
            Some(KeyCode::KeyW) => "HOLD POSITION   STAY HERE AND FIRE AT ENEMIES IN RANGE",
            Some(KeyCode::KeyS) => "STOP   CLEAR CURRENT ORDERS FOR THE SELECTION",
            Some(KeyCode::KeyI) => "SELECT AND CENTER AN IDLE VEHICLE   SHIFT+I PREVIOUS",
            Some(KeyCode::Backspace) if self.undo.is_empty() => "NO PLANNED ORDERS TO UNDO",
            Some(KeyCode::Backspace) => "UNDO THE LAST PLANNED ACTION FOR THE WHOLE GROUP",
            _ if self.show_range && self.single().is_none() => {
                "ALT   SELECT ONE VEHICLE TO SEE WEAPON REACH"
            }
            _ if self.show_range => {
                if let (Some(at), Some(unit)) = (board.tile, self.single())
                    && let Some(info) =
                        self.visible_world(state)
                            .known_travel(state.player, unit, at)
                {
                    let terrain = info.terrain.label();
                    let cost = match info.ticks {
                        Some([straight, diagonal]) => {
                            format!("LEAVE {straight}T STRAIGHT  {diagonal}T DIAGONAL")
                        }
                        None => "BLOCKED".into(),
                    };
                    return (
                        format!(
                            "{terrain} {},{}   {cost}   RANGE  GOLD GROUND  CYAN AA",
                            at.x, at.y
                        ),
                        PAPER,
                    );
                }
                "WEAPON REACH   GOLD GROUND   CYAN ANTI-AIR   RELEASE ALT TO HIDE THE OUTLINE"
            }
            _ if self.shift => {
                "SHIFT+RMB FORCE MOVE   SHIFT+LMB TOGGLE SELECTION   SHIFT+I PREVIOUS IDLE"
            }
            _ if self.assign_group => {
                return (
                    format!(
                        "{WAYPOINT} APPEND A WAYPOINT   UP TO {MAX_WAYPOINTS} POINTS INCLUDING THE CURRENT LEG"
                    ),
                    MOVE,
                );
            }
            _ => {
                let world = self.visible_world(state);
                if let Some(unit) = self.single().and_then(|id| world.unit(id))
                    && unit.player() == state.player
                    && super::delivery::needs_ammo(unit)
                {
                    let color = if crate::terminal::empty_defense(unit, state.player) {
                        super::BLOCKED_ORDER
                    } else {
                        MUTED
                    };
                    return (super::delivery::resupply_help(world, unit), color);
                }
                let camera = if self.camera.following.is_some() && self.camera.subject.is_some() {
                    "F2 UNFOLLOW"
                } else {
                    "F2 FOLLOW"
                };
                return (
                    format!(
                        "RMB MOVE / ATTACK   {WAYPOINT} WAYPOINT   ALT RANGE   {camera}   F3 COMBAT"
                    ),
                    MUTED,
                );
            }
        };
        (hint.into(), PAPER)
    }

    pub(super) fn draw_command_bar(
        &self,
        c: &mut Canvas,
        state: &Match,
        board: &BoardHint,
    ) -> bool {
        if c.no_hud || !self.command_bar_visible(state) {
            return false;
        }
        let y = c.h - BOTTOM + TOP;
        let hover = Button::at(c, self.cursor.map(|p| p / c.scale)).map(|b| b.key);
        for b in BUTTONS {
            let enabled = self.command_enabled(b.key);
            let active = matches!(
                (self.advance, b.key),
                (Some(Advance::AttackMove), KeyCode::KeyA) | (Some(Advance::Patrol), KeyCode::KeyQ)
            );
            let label = match b.key {
                KeyCode::Backspace if self.advance.is_some() => "CANCEL",
                KeyCode::KeyI if self.shift => "PREV IDLE",
                _ => b.label,
            };
            let (fill, text, cap, glyph) = if active {
                (b.color, INK, INK, b.color)
            } else if !enabled {
                (0x131f29, MUTED, 0x263541, MUTED)
            } else {
                let fill = if hover == Some(b.key) {
                    0x345566
                } else {
                    0x203342
                };
                (fill, PAPER, b.color, INK)
            };
            c.rect(b.x, y, b.width, HEIGHT, fill);
            let (width, scale) = if b.key == KeyCode::Backspace {
                (124., 1.35)
            } else {
                (28., 1.8)
            };
            c.rect(b.x + 4., y + 3., width, HEIGHT - 6., cap);
            let offset = (width - 9. * scale * b.cap.len() as f32) / 2.;
            c.text(
                b.x + 5. + offset,
                y + HEIGHT / 2. - 4. * scale,
                b.cap,
                scale,
                glyph,
            );
            let left = b.x + (b.width + width + 4. - 9. * 1.6 * label.len() as f32) / 2.;
            c.text(left, y + 8., label, 1.6, text);
        }

        let mut x = 24.;
        let top = y + HEIGHT + 5.;
        if let Some(unit) = self
            .single()
            .and_then(|id| self.visible_world(state).unit(id))
            && let Some((damage, limit)) = unit.electronics()
            && damage != 0
        {
            let status = if unit.electronics_permanent() {
                "PERMANENTLY FROZEN".into()
            } else if unit.electronics_offline() {
                format!("FROZEN {}T", damage - limit)
            } else {
                "ONLINE".into()
            };
            let line = format!("ELEC {damage}/{limit}  {status}");
            let color = if unit.electronics_offline() {
                0xff7964
            } else {
                GOLD
            };
            let scale = 1.35;
            c.text(x, top, &line, scale, color);
            x += 9. * scale * line.len() as f32 + 22.;
        }
        let (hint, color) = self.command_hint(hover, state, board);
        let scale = ((RIGHT - x) / (9. * hint.chars().count().max(1) as f32)).min(1.5);
        c.text(x, top, &hint, scale, color);
        true
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::tests::client;
    use moon2510::world::Building;

    #[test]
    fn alt_reports_the_cost_to_leave_known_ground_without_overriding_commands() -> crate::Result<()>
    {
        let mut state = client().state.unwrap();
        state.game = crate::terminal::ship_fixture()?.with_fog()?;
        let mut app = App::new(state);
        let state = app.state.as_ref().unwrap();
        let water = Pos { x: 12, y: 7 };
        let shore = Pos { x: 12, y: 3 };
        let unknown = Pos { x: 30, y: 7 };
        let before = state.game.save();
        assert!(
            !app.command_hint(None, state, &app.board_hint(state, Some(water)))
                .0
                .contains("LEAVE")
        );
        app.show_range = true;
        let hint = |app: &App, tile| {
            app.command_hint(None, state, &app.board_hint(state, tile))
                .0
        };
        assert!(hint(&app, Some(water)).starts_with("DEEP 12,7   LEAVE 8T STRAIGHT  11T DIAGONAL"));
        assert!(hint(&app, Some(shore)).starts_with("GROUND 12,3   BLOCKED"));
        assert_eq!(hint(&app, Some(unknown)), hint(&app, None));
        assert!(
            app.command_hint(Some(KeyCode::KeyS), state, &app.board_hint(state, None))
                .0
                .starts_with("STOP")
        );
        app.advance = Some(Advance::Patrol);
        assert!(hint(&app, Some(water)).starts_with("PATROL NEEDS A DIFFERENT ENDPOINT"));
        assert!(hint(&app, Some(Pos { x: 13, y: 7 })).starts_with("RMB ENDPOINT"));
        app.notice = Some("WAIT".into());
        assert_eq!(hint(&app, Some(water)), "WAIT");
        assert_eq!(state.game.save(), before);
        assert!(app.inputs.is_empty());
        Ok(())
    }

    #[test]
    fn ship_aim_cross_and_explanation_follow_the_same_tile() -> crate::Result<()> {
        let mut state = client().state.unwrap();
        state.game = crate::terminal::ship_fixture()?.with_fog()?;
        let mut app = App::new(state);
        let state = app.state.as_ref().unwrap();
        let before = state.game.save();
        let c = Canvas::new(1200, 740);
        let view = app.board_view(&c, app.visible_world(state));
        app.show_range = true;
        for mode in [Advance::Patrol, Advance::AttackMove] {
            app.advance = Some(mode);
            for (at, blocked) in [(Pos { x: 12, y: 3 }, true), (Pos { x: 13, y: 7 }, false)] {
                app.cursor = view.center(at).map(|v| v * c.scale);
                let mut actual = Canvas::new(1200, 740);
                app.frame(&mut actual, state);
                let board = app.board_hint(state, Some(at));
                let (hint, _) = app.command_hint(None, state, &board);
                assert_eq!(hint.starts_with("TERRAIN BLOCKED"), blocked);
                assert_eq!(board.route.is_none(), blocked);
                assert_eq!(hint.contains("EST. 1 STEP  8 TICKS"), !blocked);
                let mut mark = Canvas::new(1200, 740);
                view.warning_cross(&mut mark, at, super::super::BLOCKED_ORDER);
                let matches = |mark: &Canvas| {
                    actual.vertices.windows(mark.vertices.len()).any(|part| {
                        part.iter()
                            .zip(&mark.vertices)
                            .all(|(a, b)| a.pos == b.pos && a.color == b.color)
                    })
                };
                assert_eq!(matches(&mark), blocked);
                mark.vertices.clear();
                view.advance_marker(&mut mark, at, mode);
                assert_eq!(matches(&mark), !blocked);
            }
        }
        assert_eq!(before, state.game.save());
        assert!(app.inputs.is_empty());
        Ok(())
    }

    #[test]
    fn alt_aim_shares_the_route_with_the_command_bar_only_for_one_vehicle() -> crate::Result<()> {
        let mut state = client().state.unwrap();
        state.game = crate::terminal::ship_fixture()?.with_fog()?;
        let mut app = App::new(state);
        let state = app.state.as_ref().unwrap();
        let world = app.visible_world(state);
        let before = state.game.save();
        let to = Pos { x: 15, y: 7 };
        let mut expected = Canvas::new(1200, 740);
        let view = app.board_view(&expected, world);
        app.cursor = view.center(to);
        for mode in [Advance::AttackMove, Advance::Patrol] {
            app.advance = Some(mode);
            app.show_range = false;
            assert!(app.board_hint(state, Some(to)).route.is_none());
            app.show_range = true;
            let board = app.board_hint(state, Some(to));
            let (from, route) = board.route.as_ref().unwrap();
            assert_eq!(
                (*from, route.steps.len(), route.ticks),
                (Pos { x: 12, y: 7 }, 3, 24)
            );
            let (hint, _) = app.command_hint(None, state, &board);
            assert!(hint.contains("EST. 3 STEPS  24 TICKS"));
            assert_eq!(hint.contains("OUTBOUND"), mode == Advance::Patrol);
            expected.vertices.clear();
            view.draw_route_preview(&mut expected, *from, &route.steps, mode);
            assert!(!expected.vertices.is_empty());
            let mut actual = Canvas::new(1200, 740);
            app.match_frame(&mut actual, state);
            assert!(
                actual
                    .vertices
                    .windows(expected.vertices.len())
                    .any(|part| {
                        part.iter()
                            .zip(&expected.vertices)
                            .all(|(a, b)| a.pos == b.pos && a.color == b.color)
                    })
            );
            app.notice = Some("WAIT".into());
            assert_eq!(app.command_hint(None, state, &board).0, "WAIT");
            app.notice = None;
        }
        for tile in [None, Some(Pos { x: 30, y: 7 })] {
            assert!(app.board_hint(state, tile).route.is_none());
        }
        app.selected
            .insert(world.unit_at(Pos { x: 11, y: 9 }).unwrap().id());
        assert!(app.board_hint(state, Some(to)).route.is_none());
        assert!(app.inputs.is_empty());
        assert_eq!(before, state.game.save());
        Ok(())
    }

    #[test]
    fn alt_uses_the_board_pick_and_ignores_drags_and_the_minimap() {
        let mut app = client();
        app.show_range = true;
        app.camera.zoom = 2.;
        let state = app.state.as_ref().unwrap();
        let c = Canvas::new(2400, 1480);
        let world = app.visible_world(state);
        let view = app.board_view(&c, world);
        let at = world.unit(app.single().unwrap()).unwrap().pos();
        let check = |app: &App, tile| {
            let mut expected = Canvas::new(2400, 1480);
            assert!(app.draw_command_bar(&mut expected, state, &app.board_hint(state, tile)));
            let mut actual = Canvas::new(2400, 1480);
            app.match_frame(&mut actual, state);
            let suffix = &actual.vertices[actual.vertices.len() - expected.vertices.len()..];
            assert!(
                suffix
                    .iter()
                    .zip(expected.vertices)
                    .all(|(a, b)| a.pos == b.pos && a.color == b.color)
            );
        };
        app.cursor = view.center(at).map(|v| v * c.scale);
        assert!(
            app.command_hint(None, state, &app.board_hint(state, Some(at)))
                .0
                .contains("LEAVE 1T STRAIGHT  1T DIAGONAL")
        );
        check(&app, Some(at));
        app.drag_start = Some(app.cursor);
        check(&app, None);
        app.drag_start = None;
        app.grab = Some(crate::display::Grab::Pan(view.layer, app.cursor));
        check(&app, None);
        app.grab = None;
        app.panning_map = true;
        check(&app, None);
        app.panning_map = false;
        app.cursor = view
            .minimap
            .as_ref()
            .unwrap()
            .center(at)
            .map(|v| v * c.scale);
        check(&app, None);
        let mut clean = Canvas::new(2400, 1480);
        clean.no_hud = true;
        assert!(!app.draw_command_bar(&mut clean, state, &BoardHint::default()));
        assert!(clean.vertices.is_empty());
    }

    #[test]
    fn vehicle_buttons_issue_the_same_orders_as_keys() -> crate::Result<()> {
        use crate::display::{ElementState, MouseButton, PhysicalSize};

        let mut pointer = client();
        let mut keyboard = client();
        let size = PhysicalSize::new(2400, 1480);
        let c = Canvas::new(size.width, size.height);
        for index in [4, 0, 5, 2, 5, 3, 5, 1] {
            let b = BUTTONS[index];
            pointer.cursor =
                [b.x + b.width * 0.5, c.h - BOTTOM + TOP + HEIGHT * 0.5].map(|v| v * c.scale);
            pointer.select_button(size, ElementState::Pressed)?;
            pointer.select_button(size, ElementState::Released)?;
            keyboard.key(b.key)?;
            assert_eq!(pointer.inputs, keyboard.inputs);
            assert_eq!(pointer.selected, keyboard.selected);
            assert_eq!(pointer.advance, keyboard.advance);
            assert_eq!(pointer.undo, keyboard.undo);
            assert_eq!(pointer.camera.focus, keyboard.camera.focus);
        }
        for app in [&mut pointer, &mut keyboard] {
            let world = app.state.as_ref().unwrap().game.world();
            let at = Pos { x: 15, y: 9 };
            app.cursor = app.camera.view(&c, world).center(at).map(|v| v * c.scale);
            app.click(size, MouseButton::Right)?;
            assert_eq!(app.inputs.len(), 1);
            app.step_once()?;
        }
        assert_eq!(
            pointer.state.unwrap().game.save(),
            keyboard.state.unwrap().game.save()
        );
        Ok(())
    }

    #[test]
    fn vehicle_buttons_use_logical_coordinates_and_keep_clear_of_status_rows() {
        let mut app = client();
        let state = app.state.as_ref().unwrap();
        for (width, height) in [(1200, 740), (2400, 1480), (640, 360), (700, 1100)] {
            let mut c = Canvas::new(width, height);
            let top = c.h - BOTTOM;
            let hit = |x, y| app.command_bar_hit(&c, state, [x, top + y]);
            assert_eq!(hit(24., 39.), Some(KeyCode::KeyA));
            assert_eq!(hit(24., 38.), None);
            assert_eq!(hit(252., 50.), None);
            assert_eq!(hit(260., 50.), Some(KeyCode::KeyQ));
            assert_eq!(hit(480., 50.), Some(KeyCode::KeyW));
            assert_eq!(hit(600., 50.), Some(KeyCode::KeyS));
            assert_eq!(hit(800., 50.), Some(KeyCode::KeyI));
            assert_eq!(hit(800., 67.), None);
            assert_eq!(hit(1050., 50.), None);
            assert_eq!(hit(RIGHT, 50.), None);
            for mode in [None, Some(Advance::Patrol), Some(Advance::AttackMove)] {
                app.advance = mode;
                app.shift = mode.is_some();
                app.cursor = [300. * c.scale, (top + 50.) * c.scale];
                assert_eq!(
                    app.command_bar_hit(&c, state, [1050., top + 50.]),
                    mode.map(|_| KeyCode::Backspace)
                );
                assert!(app.draw_command_bar(&mut c, state, &BoardHint::default()));
            }
            app.advance = None;
            app.shift = false;
            assert!(!c.vertices.is_empty());
            for vertex in c.vertices {
                let x = (1. + vertex.pos[0]) * c.w * 0.5;
                let y = (1. - vertex.pos[1]) * c.h * 0.5 - top;
                assert!((23.99..=1176.01).contains(&x), "{x}");
                assert!((38.99..=85.01).contains(&y), "{y}");
            }
        }
    }

    #[test]
    fn availability_matches_drawing_and_only_undoable_plans_enable_backspace() -> crate::Result<()>
    {
        let mut app = client();
        let check = |app: &App, enabled: bool| {
            let state = app.state.as_ref().unwrap();
            let mut c = Canvas::new(1200, 740);
            assert_eq!(
                app.draw_command_bar(&mut c, state, &BoardHint::default()),
                enabled
            );
            assert_eq!(
                app.command_bar_hit(&c, state, [50., 700.]),
                enabled.then_some(KeyCode::KeyA)
            );
            assert_eq!(
                app.command_bar_hit(&c, state, [1050., 700.]),
                (enabled && !app.undo.is_empty()).then_some(KeyCode::Backspace)
            );
        };
        check(&app, true);
        app.key(KeyCode::KeyS)?;
        assert!(!app.undo.is_empty());
        check(&app, true);
        app.key(KeyCode::Backspace)?;
        app.placing = Some(Building::Factory);
        check(&app, false);
        app.placing = None;
        app.state.as_mut().unwrap().auto = true;
        check(&app, false);
        app.state.as_mut().unwrap().auto = false;
        let w = app.state.as_ref().unwrap().game.world();
        for unit in w.units() {
            app.selected = [unit.id()].into();
            check(
                &app,
                unit.player() == app.state.as_ref().unwrap().player && !unit.is_factory(),
            );
        }
        app.selected.clear();
        check(&app, false);
        let mut state = app.state.take().unwrap();
        state.game = moon2510::skirmish::builders(2, 7)?;
        let app = App::new(state);
        assert!(app.single().is_some());
        check(&app, false);
        Ok(())
    }
}
