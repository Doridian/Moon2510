//! The skirmish turn controls sit above production and order buttons.
//! Space goes through the window's fatal turn-error handler on both paths.
use super::{BOTTOM, Canvas, GOLD, INK, KeyCode, PAPER};
use crate::{Match, Objective, display::App};

fn slots(c: &Canvas, replay: bool) -> [(KeyCode, f32, f32); 3] {
    [
        (
            if replay { KeyCode::Home } else { KeyCode::F1 },
            c.w - 260.,
            48.,
        ),
        (KeyCode::Enter, c.w - 208., 74.),
        (KeyCode::Space, c.w - 130., 106.),
    ]
}

impl App {
    fn turn_bar_enabled(&self, state: &Match) -> bool {
        self.watching()
            || state.game.objective() == Objective::None
                && !self.displayed_finished(state)
                && !state.auto
                && state.playback.is_none()
    }

    fn turn_bounds(&self, c: &Canvas, state: &Match) -> (f32, f32, Option<String>) {
        let world = self.visible_world(state);
        let heat = self
            .single()
            .and_then(|id| crate::terminal::thermal_status(world, world.unit(id)?, state.player));
        if heat.is_some() {
            (c.h - BOTTOM + 4., 19., heat)
        } else {
            (c.h - BOTTOM + 9., 28., heat)
        }
    }

    pub(in crate::display) fn step_pressed(&self, size: crate::display::PhysicalSize<u32>) -> bool {
        if self.viewing_results() {
            return false;
        }
        let mut c = Canvas::new(size.width, size.height);
        self.configure_dock(&mut c);
        if c.dock.is_some() {
            return self.dock_step(&c, self.cursor.map(|v| v / c.scale));
        }
        self.turn_bar_hit(&c, self.cursor.map(|v| v / c.scale)) == Some(KeyCode::Space)
    }

    pub(in crate::display) fn turn_bar_hit(&self, c: &Canvas, [x, y]: [f32; 2]) -> Option<KeyCode> {
        let state = self.state.as_ref()?;
        if (state.finished() && !self.watching())
            || self.help_open
            || self.replay_clean()
            || self.bookmarks.open
            || self.grab.is_some()
            || !self.turn_bar_enabled(state)
        {
            return None;
        }
        let (top, h, _) = self.turn_bounds(c, state);
        if !(top..top + h).contains(&y) {
            return None;
        }
        slots(c, self.watching())
            .into_iter()
            .find_map(|(key, left, width)| (left..left + width).contains(&x).then_some(key))
    }

    pub(super) fn draw_turn_bar(&self, c: &mut Canvas, state: &Match) -> bool {
        if !self.turn_bar_enabled(state) {
            return false;
        }
        let hover = self.turn_bar_hit(c, self.cursor.map(|v| v / c.scale));
        let (top, h, heat) = self.turn_bounds(c, state);
        if let Some(status) = heat {
            let scale = (236. / (9. * status.len() as f32)).min(1.25);
            c.text(c.w - 260., top + h + 3., &status, scale, 0xff9061);
        }
        let replay = self.watching();
        for ((key, x, w), label) in slots(c, replay).into_iter().zip([
            if replay { "HOME" } else { "F1" },
            if self.running { "PAUSE" } else { "RUN" },
            if self.review_back > 0 {
                "SPACE LATEST"
            } else if replay {
                "SPACE TURN"
            } else {
                "SPACE STEP"
            },
        ]) {
            let (fill, ink) = if hover == Some(key) {
                (GOLD, INK)
            } else if key == KeyCode::Space {
                (0x235368, PAPER)
            } else {
                (0x203342, PAPER)
            };
            c.rect(x, top, w, h, fill);
            let scale = ((w - 9.) / (9. * label.len() as f32)).min(1.38);
            c.text(
                x + (w - 9. * scale * label.len() as f32) * 0.5,
                top + h * 0.5 - scale * 4.,
                label,
                scale,
                ink,
            );
        }
        true
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{ElementState, PhysicalSize, tests::client};

    #[test]
    fn help_swallows_gameplay_and_dismissal_does_not_click_through() -> crate::Result<()> {
        let mut app = client();
        let size = PhysicalSize::new(1200, 740);
        let mut c = Canvas::new(size.width, size.height);
        app.key(KeyCode::KeyW)?;
        app.key(KeyCode::Enter)?;
        assert!(app.running);
        let orders = app.inputs.clone();
        let selection = app.selected.clone();
        let before = app.state.as_ref().unwrap().game.save();
        app.drag_start = Some([355., 355.]);
        app.key(KeyCode::F1)?;
        assert!(app.help_open && !app.running && app.drag_start.is_none());
        app.frame(&mut c, app.state.as_ref().unwrap());
        for key in [
            KeyCode::Enter,
            KeyCode::KeyS,
            KeyCode::Backspace,
            KeyCode::F6,
        ] {
            app.key(key)?;
        }
        assert!(app.help_open && !app.running && !app.bookmarks.open);
        app.cursor = [1100., 675.];
        assert!(!app.step_pressed(size));
        app.cursor = [322., 345.];
        for button in [ElementState::Pressed, ElementState::Released] {
            app.select_button(size, button)?;
        }
        assert!(!app.help_open);
        assert_eq!(app.inputs, orders);
        assert_eq!(app.selected, selection);
        assert_eq!(app.state.as_ref().unwrap().game.save(), before);
        Ok(())
    }

    #[test]
    fn click_run_and_step_at_different_scales() -> crate::Result<()> {
        for size in [
            PhysicalSize::new(800, 500),
            PhysicalSize::new(2400, 1480),
            PhysicalSize::new(1700, 740),
        ] {
            let mut app = client();
            let c = Canvas::new(size.width, size.height);
            let mut check = client();
            for (key, x, w) in slots(&c, false) {
                let center = [x + w * 0.5, c.h - BOTTOM + 23.];
                app.cursor = center.map(|v| v * c.scale);
                assert_eq!(app.turn_bar_hit(&c, center), Some(key));
                if key == KeyCode::Space {
                    assert!(app.step_pressed(size));
                    app.step_once()?;
                    assert!(!app.running);
                    check.submit()?;
                    assert_eq!(
                        app.state.as_ref().unwrap().game.save(),
                        check.state.as_ref().unwrap().game.save()
                    );
                    break;
                }
                app.select_button(size, ElementState::Pressed)?;
                app.select_button(size, ElementState::Released)?;
                if key == KeyCode::F1 {
                    assert!(app.help_open);
                    app.key(KeyCode::Escape)?;
                    assert!(!app.help_open);
                } else {
                    assert!(app.running);
                }
            }
            app.state.as_mut().unwrap().auto = true;
            assert!(!app.step_pressed(size));
        }
        Ok(())
    }
}
