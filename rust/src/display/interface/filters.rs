//! Shortcuts for the current viewport. A modified letter must never
//! dispatch the underlying command (e.g. attack-move or production).
use super::{App, Canvas, GOLD, KeyCode, Result, button, frame, label};
use crate::display::PhysicalSize;

const FILTERS: [(KeyCode, &str); 6] = [
    (KeyCode::KeyA, "Ctrl+A   All vehicles"),
    (KeyCode::KeyG, "Ctrl+G   Ground"),
    (KeyCode::KeyF, "Ctrl+F   Aircraft"),
    (KeyCode::KeyM, "Ctrl+M   Armed"),
    (KeyCode::KeyC, "Ctrl+C   Unarmed"),
    (KeyCode::Home, "Ctrl+Home   Center selection"),
];

impl App {
    pub(in crate::display) fn keyboard_action(
        &mut self,
        key: KeyCode,
        size: PhysicalSize<u32>,
    ) -> Result<()> {
        // Handle this only on the keyboard. Holding Ctrl while clicking
        // a power button must still dispatch the ordinary O action.
        if self.assign_group
            && key == KeyCode::KeyO
            && !self.dock.menu
            && !self.help_open
            && !self.bookmarks.open
            && !self.viewing_results()
            && self.options.is_none()
            && self.save_dialog.is_none()
            && self.rescue.is_none()
        {
            self.order_display.cycle(!self.shift);
            self.notice = Some(format!(
                "ORDERS   {}",
                self.order_display.label().to_uppercase()
            ));
            return Ok(());
        }
        if self.assign_group
            && FILTERS.iter().any(|&(k, _)| k == key)
            && !self.help_open
            && !self.bookmarks.open
            && !self.viewing_results()
            && self.options.is_none()
            && self.save_dialog.is_none()
            && self.selection_frame().is_some()
        {
            if self.dock.menu {
                self.close_menu();
            }
            return self.apply_filter(key, size);
        }
        self.key(key)
    }

    pub(super) fn apply_filter(&mut self, key: KeyCode, size: PhysicalSize<u32>) -> Result<()> {
        if key == KeyCode::Home {
            self.center_selection()
        } else {
            self.select_visible(key, size)
        }
    }

    pub(super) fn filter_menu(&self, c: &mut Canvas, cursor: [f32; 2]) -> Option<KeyCode> {
        self.selection_frame()?;
        let x = 270.;
        let h = 20. + 34. * (FILTERS.len() + 1) as f32;
        let y = c.h - 32. - h;
        frame(c, 0, 0, [x, y, 300., h]);
        let row = |i: usize| [x + 10., y + 10. + 34. * i as f32, 280., 31.];
        frame(c, 23, 0, row(0));
        label(
            c,
            row(0),
            if self.shift {
                "ADD VISIBLE"
            } else {
                "SELECT VISIBLE"
            },
            GOLD,
        );
        let mut hit = None;
        for (i, (key, title)) in FILTERS.into_iter().enumerate() {
            if button(c, row(i + 1), cursor, title, false) {
                hit = Some(key);
            }
        }
        hit
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{MouseButton, tests::client};
    #[test]
    fn selection_menu_and_keyboard_do_not_send_letter_orders() -> Result<()> {
        for (width, height) in [(600, 370), (1200, 740), (1920, 1080)] {
            let mut app = client();
            let size = PhysicalSize::new(width, height);
            let mut c = Canvas::new(width, height);
            app.selected.clear();
            app.dock.menu = true;
            let before = app.state.as_ref().unwrap().game.save();
            let all = [400., c.h - 230.];
            assert_eq!(app.filter_menu(&mut c, all), Some(KeyCode::KeyA));
            assert!(app.dock_click(&mut c, all, MouseButton::Left)?);
            assert!(!app.dock.menu && !app.selected.is_empty());
            let selected = app.selected.clone();
            app.selected.clear();
            app.assign_group = true;
            app.keyboard_action(KeyCode::KeyA, size)?;
            assert_eq!(app.selected, selected);
            app.keyboard_action(KeyCode::Home, size)?;
            assert_eq!(app.selected, selected);
            assert!(app.advance.is_none() && app.inputs.is_empty());
            assert_eq!(app.state.as_ref().unwrap().game.save(), before);
        }
        Ok(())
    }

    #[test]
    fn refund_click_only_dispatches_inside_the_product_cell() -> Result<()> {
        let mut app = client();
        let state = app.state.as_ref().unwrap();
        let before = state.game.save();
        let id = state
            .game
            .world()
            .units()
            .find(|u| u.player() == state.player && u.is_factory())
            .unwrap()
            .id();
        app.selected = [id].into();
        let mut c = Canvas::new(1200, 740);
        let [x, y, ..] = super::super::command_area(&c);
        let at = [x + 10., y + 10.];
        assert!(app.dock_click(&mut c, at, MouseButton::Left)?);
        assert_eq!(app.inputs.len(), 1);
        assert!(app.dock_click(&mut c, [x - 1., y + 10.], MouseButton::Right)?);
        assert_eq!(app.inputs.len(), 1);
        app.key(KeyCode::KeyX)?;
        let expected = app.inputs.clone();
        app.key(KeyCode::Backspace)?;
        assert_eq!(app.inputs.len(), 1);
        assert!(app.dock_click(&mut c, at, MouseButton::Right)?);
        assert_eq!(app.inputs, expected);
        assert!(app.dock_click(&mut c, at, MouseButton::Right)?);
        assert_eq!(app.inputs, expected);
        assert_eq!(app.state.as_ref().unwrap().game.save(), before);
        Ok(())
    }
}
