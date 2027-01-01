//! Returning to setup keeps pending orders until the player confirms.
//! Wait for any submitted turn before offering to disconnect.
use super::{App, Canvas, GOLD, KeyCode, Leave, TEXT, button, frame, label};

const PATIENCE: std::time::Duration = std::time::Duration::from_secs(10);

impl App {
    pub(in crate::display) fn ask_leave(&mut self) {
        if self.exchange.is_some() {
            let (next, title) = match self.dock.leave {
                Leave::Playing => (
                    Leave::AfterExchange,
                    "Moon2510 | Leave after this turn? Esc cancels request",
                ),
                Leave::AfterExchange => (Leave::Playing, "Moon2510 | Waiting for peers"),
                _ => return,
            };
            self.dock.leave = next;
            self.leave_asked =
                (next == Leave::AfterExchange).then(crate::display::presentation_time);
            if let Some(window) = &self.window {
                window.set_title(title);
            }
            return;
        }
        if self.dock.leave != Leave::Playing || self.state.is_none() {
            return;
        }
        // An open game menu may already have paused this match.
        self.dock.resume |= self.running;
        self.dock.menu = false;
        self.running = false;
        self.drag_start = None;
        self.panning_map = false;
        self.grab = None;
        self.clicks = Default::default();
        self.dock.leave = Leave::Confirm;
    }

    /// Somebody else may be away from the keyboard. Having asked to leave,
    /// wait a little for their turn, then give up on it. The last confirmed
    /// turn stays available for export, as after any lost connection.
    pub(in crate::display) fn abandon_stalled_turn(&mut self, now: std::time::Instant) {
        if self
            .leave_asked
            .is_some_and(|asked| now.saturating_duration_since(asked) >= PATIENCE)
        {
            self.leave_asked = None;
            if let Some(stop) = &self.stop_waiting {
                stop.store(true, std::sync::atomic::Ordering::Relaxed);
            }
        }
    }

    pub(in crate::display) fn leave_key(&mut self, key: KeyCode) {
        if self.dock.leave != Leave::Confirm {
            return;
        }
        match key {
            KeyCode::Escape => {
                self.dock.leave = Leave::Playing;
                self.close_menu();
            }
            KeyCode::Enter => {
                self.dock.resume = false;
                self.dock.leave = Leave::Accepted;
            }
            _ => {}
        }
    }

    pub(in crate::display) fn leave_dialog(
        &self,
        c: &mut Canvas,
        cursor: [f32; 2],
    ) -> Option<KeyCode> {
        if self.dock.leave != Leave::Confirm {
            return None;
        }
        let start = c.vertices.len();
        c.rect(0., 0., c.w, c.h, 0x060a10);
        for v in &mut c.vertices[start..] {
            v.color[3] = 0.62;
        }
        let x = (c.w - 452.) * 0.5;
        let y = (c.h - 158.) * 0.5;
        frame(c, 0, 0, [x, y, 452., 158.]);
        let title = [x + 12., y + 12., 428., 32.];
        frame(c, 23, 0, title);
        let network = self.state.as_ref().is_some_and(|s| s.peer.is_some());
        label(
            c,
            title,
            if network {
                "LEAVE NETWORK GAME?"
            } else {
                "LEAVE MATCH?"
            },
            GOLD,
        );
        label(
            c,
            [x + 12., y + 54., 428., 32.],
            if network {
                "Disconnect and return to network setup."
            } else {
                "Unsaved progress will be lost."
            },
            TEXT,
        );
        let mut hit = None;
        for (left, key, title) in [
            (x + 16., KeyCode::Escape, "ESC  CANCEL"),
            (x + 232., KeyCode::Enter, "ENTER  LEAVE MATCH"),
        ] {
            if button(c, [left, y + 104., 204., 36.], cursor, title, false) {
                hit = Some(key);
            }
        }
        hit
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::tests::client;
    use moon2510::world::Command;

    #[test]
    fn cancel_restores_play_state_and_preserves_pending_orders() {
        for running in [false, true] {
            let mut app = client();
            app.dock.leave = Leave::Playing;
            app.running = running;
            app.drag_start = Some([20., 40.]);
            app.panning_map = true;
            app.grab = Some(crate::display::Grab::Pan(
                app.camera.layer,
                app.camera.focus,
            ));
            let order = Command::Stop {
                unit: app.single().unwrap(),
            };
            app.inputs.push(order);
            let before = app.state.as_ref().unwrap().game.save();
            app.ask_leave();
            app.ask_leave();
            app.leave_key(KeyCode::Space);
            assert_eq!(app.dock.leave, Leave::Confirm);
            assert!(!app.running && !app.panning_map);
            assert!(app.drag_start.is_none() && app.grab.is_none());
            app.leave_key(KeyCode::Escape);
            assert_eq!(app.dock.leave, Leave::Playing);
            assert_eq!(app.running, running);
            assert!(!app.dock.resume);
            assert_eq!(app.inputs, [order]);
            assert_eq!(app.state.as_ref().unwrap().game.save(), before);
        }
    }

    #[test]
    fn leave_requires_an_enabled_match_and_an_explicit_confirmation() {
        let mut app = client();
        app.running = true;
        app.ask_leave();
        app.leave_key(KeyCode::Enter);
        assert_eq!(app.dock.leave, Leave::Disabled);
        assert!(app.running);

        app.dock.leave = Leave::Playing;
        app.leave_key(KeyCode::Enter);
        assert_eq!(app.dock.leave, Leave::Playing);
        app.dock.menu = true;
        app.dock.resume = true;
        app.running = false;
        app.ask_leave();
        assert!(!app.dock.menu);
        app.leave_key(KeyCode::Escape);
        assert!(app.running);
        app.ask_leave();
        app.leave_key(KeyCode::Enter);
        app.leave_key(KeyCode::Escape);
        assert_eq!(app.dock.leave, Leave::Accepted);
        assert!(!app.running && !app.dock.resume);
    }

    #[test]
    fn only_visible_buttons_return_shortcuts_at_different_window_sizes() {
        let mut app = client();
        app.dock.leave = Leave::Playing;
        let mut c = Canvas::new(1200, 740);
        assert_eq!(app.leave_dialog(&mut c, [708., 413.]), None);
        assert!(c.vertices.is_empty());
        app.ask_leave();
        for (width, height) in [(1200, 740), (1920, 1080), (720, 960)] {
            let mut c = Canvas::new(width, height);
            let x = c.w * 0.5;
            let y = c.h * 0.5 + 43.;
            for (cursor, expected) in [
                ([x - 108., y], Some(KeyCode::Escape)),
                ([x + 108., y], Some(KeyCode::Enter)),
                ([x, y], None),
                ([x, y - 90.], None),
                ([0., 0.], None),
            ] {
                assert_eq!(app.leave_dialog(&mut c, cursor), expected);
            }
            assert_eq!(app.dock.leave, Leave::Confirm);
        }
    }
}
