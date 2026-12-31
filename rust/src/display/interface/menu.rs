//! The original bottom bar opens a column upward (src/menu.cpp).
//! Return a shortcut so mouse and keyboard share the same action.
use super::{GOLD, button, frame, label};
use crate::display::{App, Canvas, KeyCode, scene::bookmarks};
use moon2510::mission::Layer;

const WIDTH: f32 = 260.;
const INSET: f32 = 10.;
const ROW: f32 = 34.;
const GAP: f32 = 3.;

impl App {
    fn network_menu(&self) -> bool {
        self.exchange.is_some() || self.state.as_ref().is_some_and(|s| s.peer.is_some())
    }

    fn menu_rows(&self) -> impl Iterator<Item = (KeyCode, &'static str)> + Clone {
        use KeyCode::*;
        let state = self.state.as_ref();
        let online = self.network_menu();
        let skirmish = state.is_some_and(|s| s.game.objective() == crate::Objective::None);
        let playing = skirmish && state.is_some_and(|s| !s.finished() && s.playback.is_none());
        let help = self.watching() || playing && state.is_some_and(|s| !s.auto);
        let save = self.inputs.is_empty() && playing;
        let slots = self.inputs.is_empty() && !online && state.is_some_and(bookmarks::enabled);
        let surface = self.camera.layer == Layer::Surface;
        let camera = if self.camera.perspective {
            "`  OVERHEAD VIEW"
        } else {
            "`  PERSPECTIVE VIEW"
        };
        let models = if self.symbols_only {
            "F10  SHOW MODELS"
        } else {
            "F10  SHOW SYMBOLS"
        };
        // Place the common actions nearest the bar. Optional rows appear
        // above them, keeping Resume in the same spot in every mode.
        [
            Some((
                Escape,
                if self.dock.resume {
                    "ESC  RESUME"
                } else {
                    "ESC  BACK TO GAME"
                },
            )),
            Some((Slash, "/  DIAGNOSTIC HUD")),
            Some((Home, "HOME  CENTER VIEW")),
            surface.then_some((Backquote, camera)),
            surface.then_some((Semicolon, ";  ROTATE LEFT")),
            surface.then_some((Quote, "'  ROTATE RIGHT")),
            self.model.is_some().then_some((F10, models)),
            help.then_some((F1, "F1  CONTROLS")),
            slots.then_some((F6, "F6  BOOKMARKS")),
            save.then_some((F8, "F8  QUICK SAVE")),
            (save && !online).then_some((F7, "F7  SAVE AS")),
            Some((KeyO, "O  OPTIONS")),
            (self.dock.leave == super::Leave::Playing).then_some((End, "END  LEAVE MATCH")),
        ]
        .into_iter()
        .flatten()
    }

    pub(in crate::display) fn menu_key(&self, key: KeyCode) -> bool {
        self.menu_rows().any(|(action, _)| key == action)
    }

    pub(in crate::display) fn menu(&self, c: &mut Canvas, cursor: [f32; 2]) -> Option<KeyCode> {
        let rows = self.menu_rows();
        let bottom = c.h - 32.;
        let height = 2. * INSET + ROW * (1 + rows.clone().count()) as f32;
        let top = bottom - height;
        let x = 4.;
        frame(c, 0, 0, [x, top, WIDTH, height]);
        let column = |y| [x + INSET, y, WIDTH - 2. * INSET, ROW - GAP];
        let header = column(top + INSET);
        frame(c, 23, 0, header);
        label(
            c,
            header,
            if self.network_menu() {
                "NETWORK GAME"
            } else {
                "GAME MENU"
            },
            GOLD,
        );
        let mut hit = None;
        for (i, (key, text)) in rows.enumerate() {
            let rect = column(bottom - INSET - (i + 1) as f32 * ROW);
            if button(c, rect, cursor, text, false) {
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

    fn row(app: &App, index: u8) -> Option<KeyCode> {
        let mut c = Canvas::new(1200, 740);
        let y = c.h - 32. - INSET - (f32::from(index) + 0.5) * ROW;
        app.menu(&mut c, [WIDTH * 0.5, y])
    }

    #[test]
    fn menu_returns_shortcuts_without_issuing_them() {
        use KeyCode::*;
        let app = client();
        let before = app.state.as_ref().unwrap().game.save();
        let keys = [
            Escape, Slash, Home, Backquote, Semicolon, Quote, F1, F6, F8, F7, KeyO,
        ];
        for (i, key) in keys.into_iter().enumerate() {
            assert_eq!(row(&app, i as u8), Some(key));
            assert!(app.menu_key(key));
        }
        assert!(!app.menu_key(KeyS));
        assert!(!app.menu_key(Space));
        assert_eq!(row(&app, keys.len() as u8), None);
        let mut c = Canvas::new(1200, 740);
        for cursor in [[3., 680.], [4. + WIDTH, 680.], [20., 710.]] {
            assert_eq!(app.menu(&mut c, cursor), None);
        }
        assert_eq!(app.state.as_ref().unwrap().game.save(), before);
        assert!(app.inputs.is_empty());
    }

    #[test]
    fn menu_omits_surface_controls_in_tunnels_and_saves_with_pending_orders() {
        let mut app = client();
        app.camera.layer = Layer::Tunnel;
        assert!(!app.menu_key(KeyCode::Semicolon));
        assert!(!app.menu_key(KeyCode::Quote));
        assert!(!app.menu_key(KeyCode::Backquote));
        assert_eq!(row(&app, 3), Some(KeyCode::F1));
        assert_eq!(row(&app, 4), Some(KeyCode::F6));
        assert_eq!(row(&app, 5), Some(KeyCode::F8));
        let unit = app.single().unwrap();
        app.inputs.push(Command::Stop { unit });
        assert!(!app.menu_key(KeyCode::F6));
        assert!(!app.menu_key(KeyCode::F8));
        assert_eq!(row(&app, 4), Some(KeyCode::KeyO));
        assert_eq!(row(&app, 0), Some(KeyCode::Escape));
        assert_eq!(app.inputs, [Command::Stop { unit }]);
    }
}
