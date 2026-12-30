//! Vehicle commands share the keyboard handlers and the same logical hit areas
//! at every display scale. The top of the panel remains reserved for unit data.
use super::{
    ATTACK_MOVE, Advance, BOTTOM, Canvas, GOLD, INK, KeyCode, MAX_WAYPOINTS, MOVE, MUTED,
    Objective, PAPER, PATROL,
};
use crate::{Match, display::App};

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

impl App {
    fn command_bar_visible(&self, state: &Match) -> bool {
        !state.auto
            && state.playback.is_none()
            && !state.finished()
            && state.game.objective() == Objective::None
            && !self.bookmarks.open
            && !self.help_open
            && !self.help_open
            && self.placing.is_none()
            && self.orbital.is_none()
            && self.can_attack_move(self.visible_world(state), state.player)
    }

    fn command_enabled(&self, key: KeyCode) -> bool {
        key != KeyCode::Backspace || self.advance.is_some() || !self.undo.is_empty()
    }

    pub(in crate::display) fn command_bar_hit(
        &self,
        c: &Canvas,
        state: &Match,
        cursor: [f32; 2],
    ) -> Option<KeyCode> {
        let button = Button::at(c, cursor)?;
        (self.command_bar_visible(state) && self.command_enabled(button.key)).then_some(button.key)
    }

    fn command_hint(&self, hover: Option<KeyCode>) -> (String, u32) {
        if let Some(notice) = &self.notice {
            return (notice.clone(), GOLD);
        }
        if let Some(mode) = self.advance {
            return match mode {
                Advance::AttackMove => (
                    "RMB DESTINATION   FIRE IN RANGE AND HOLD ON ARRIVAL   A OR ESC CANCEL".into(),
                    ATTACK_MOVE,
                ),
                Advance::Patrol => (
                    "RMB ENDPOINT   PATROL BETWEEN HERE AND THERE   Q OR ESC CANCEL".into(),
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

    pub(super) fn draw_command_bar(&self, c: &mut Canvas, state: &Match) -> bool {
        if !self.command_bar_visible(state) {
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
        let (hint, color) = self.command_hint(hover);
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
    fn vehicle_buttons_issue_the_same_orders_as_keys() -> crate::Result<()> {
        use crate::display::{ElementState, MouseButton, PhysicalSize};
        use moon2510::world::Pos;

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
                assert!(app.draw_command_bar(&mut c, state));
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
            assert_eq!(app.draw_command_bar(&mut c, state), enabled);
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
