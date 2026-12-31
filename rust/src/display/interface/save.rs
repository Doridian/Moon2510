//! Local save name entry. Only confirmation returns a name to the writer.
use super::{Canvas, GOLD, KeyCode, TEXT, button, frame, heading, inside, label};

const LIMIT: usize = 32;
const WIDTH: f32 = 660.;
const HEIGHT: f32 = 352.;

#[derive(Debug, PartialEq, Eq)]
pub(in crate::display) enum SaveAction {
    Cancel,
    Save(String),
}

pub(in crate::display) struct SaveDialog {
    player: u8,
    tick: u64,
    name: String,
    caret: usize,
    error: Option<String>,
}

fn origin(c: &Canvas) -> [f32; 2] {
    [(c.w - WIDTH) * 0.5, (c.h - HEIGHT) * 0.5]
}

fn buttons(c: &Canvas) -> [[f32; 4]; 3] {
    let [x, y] = origin(c);
    [24., 232., 440.].map(|left| [x + left, y + 282., 196., 46.])
}

impl SaveDialog {
    pub(in crate::display) fn new(player: u8, tick: u64) -> Self {
        Self {
            player,
            tick,
            name: String::new(),
            caret: 0,
            error: None,
        }
    }

    pub(in crate::display) fn error(&mut self, message: String) {
        // Keep the writer's diagnostic readable on the bitmap fallback.
        let mut text: String = message
            .chars()
            .take(65)
            .map(|ch| match ch {
                c if c.is_ascii_graphic() => c,
                c if c.is_whitespace() => ' ',
                _ => '?',
            })
            .collect();
        if text.len() > 64 {
            text.replace_range(61.., "...");
        }
        self.error = Some(text);
    }

    fn confirm(&mut self) -> Option<SaveAction> {
        let name = self.name.trim();
        if !crate::display::quicksave::valid_label(name) {
            self.error("Enter a name before saving.".into());
            return None;
        }
        Some(SaveAction::Save(name.to_owned()))
    }

    pub(in crate::display) fn key(
        &mut self,
        key: KeyCode,
        text: Option<&str>,
    ) -> Option<SaveAction> {
        use KeyCode::*;
        // Only ASCII reaches the field, so every caret position is a byte
        // boundary. Validate the complete event before inserting any of it.
        match key {
            Escape => return Some(SaveAction::Cancel),
            Enter | NumpadEnter => return self.confirm(),
            ArrowLeft => self.caret = self.caret.saturating_sub(1),
            ArrowRight => self.caret = (self.caret + 1).min(self.name.len()),
            Home => self.caret = 0,
            End => self.caret = self.name.len(),
            Backspace if self.caret > 0 => {
                self.caret -= 1;
                self.name.remove(self.caret);
                self.error = None;
            }
            Delete if self.caret < self.name.len() => {
                self.name.remove(self.caret);
                self.error = None;
            }
            Backspace | Delete => {}
            _ => {
                let text = text.or((key == Space).then_some(" "))?;
                if text.is_empty() {
                    return None;
                }
                if text.len() > LIMIT - self.name.len() {
                    self.error(format!("Names can contain at most {LIMIT} characters."));
                } else if !text
                    .bytes()
                    .all(|b| b.is_ascii_alphanumeric() || matches!(b, b' ' | b'-' | b'_'))
                {
                    self.error("Use A-Z, a-z, digits, spaces, hyphens or underscores.".into());
                } else {
                    self.name.insert_str(self.caret, text);
                    self.caret += text.len();
                    self.error = None;
                }
            }
        }
        None
    }

    pub(in crate::display) fn click(&mut self, c: &Canvas, cursor: [f32; 2]) -> Option<SaveAction> {
        let [cancel, clear, save] = buttons(c);
        if inside(cancel, cursor) {
            return Some(SaveAction::Cancel);
        }
        if inside(save, cursor) {
            return self.confirm();
        }
        if inside(clear, cursor) {
            self.name.clear();
            self.caret = 0;
            self.error = None;
        }
        None
    }

    pub(in crate::display) fn draw(&self, c: &mut Canvas, cursor: [f32; 2]) {
        let start = c.vertices.len();
        c.rect(0., 0., c.w, c.h, 0x060a10);
        for vertex in &mut c.vertices[start..] {
            vertex.color[3] = 0.62;
        }
        let [x, y] = origin(c);
        let row = |top, height| [x + 24., y + top, WIDTH - 48., height];
        frame(c, 0, 0, [x, y, WIDTH, HEIGHT]);
        frame(c, 23, 0, row(20., 42.));
        heading(c, row(20., 42.), "Save as", GOLD);
        label(
            c,
            row(65., 31.),
            &format!("Player P{}     /     Tick {}", self.player, self.tick),
            TEXT,
        );
        frame(c, 35, 0, row(100., 52.));
        let mut field = self.name.clone();
        field.insert(self.caret, '|');
        label(c, [x + 36., y + 104., 484., 44.], &field, GOLD);
        label(
            c,
            [x + 522., y + 104., 102., 44.],
            &format!("{} / {LIMIT}", self.name.len()),
            TEXT,
        );
        let name = self.name.trim();
        if let Some(error) = &self.error {
            label(c, row(160., 34.), error, 0xffab83);
        } else if name.is_empty() {
            label(
                c,
                row(160., 34.),
                "Type a name using letters, digits, spaces, - or _",
                TEXT,
            );
        } else {
            let path = format!("{name}--p{}-t{}.save", self.player, self.tick);
            label(c, row(160., 34.), &path, TEXT);
        }
        label(c, row(200., 30.), "Saves go in the current folder.", TEXT);
        label(
            c,
            row(230., 30.),
            "Existing files stay intact. Duplicate names get a number.",
            TEXT,
        );
        for (rect, title) in buttons(c)
            .into_iter()
            .zip(["Esc   Cancel", "Clear", "Enter   Save"])
        {
            button(c, rect, cursor, title, false);
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use KeyCode::*;

    fn center([x, y, w, h]: [f32; 4]) -> [f32; 2] {
        [x + w * 0.5, y + h * 0.5]
    }

    #[test]
    fn only_confirmed_nonblank_names_reach_the_writer() {
        let mut dialog = SaveDialog::new(3, 125);
        assert_eq!(dialog.key(Space, None), None);
        assert_eq!(dialog.key(Enter, Some("\r")), None);
        assert!(dialog.error.is_some());
        for invalid in ["../save", "bad\\name", "é", "name.save", "line\nbreak"] {
            assert_eq!(dialog.key(KeyA, Some(invalid)), None);
            assert_eq!(dialog.name, " ");
        }
        assert_eq!(dialog.key(KeyA, Some("Alpha-1_b  ")), None);
        assert!(dialog.error.is_none());
        assert_eq!(
            dialog.key(NumpadEnter, None),
            Some(SaveAction::Save("Alpha-1_b".into()))
        );
        assert_eq!(dialog.key(Escape, None), Some(SaveAction::Cancel));
    }

    #[test]
    fn edits_preserve_the_length_limit_and_clear_a_previous_failure() {
        let mut dialog = SaveDialog::new(0, 0);
        let full = "a".repeat(LIMIT);
        dialog.key(KeyA, Some(&full));
        dialog.key(KeyB, Some("b"));
        assert_eq!(dialog.name, full);
        assert_eq!(dialog.key(Enter, None), Some(SaveAction::Save(full)));
        dialog.error("Could not save".into());
        dialog.key(Home, None);
        dialog.key(Delete, None);
        assert!(dialog.error.is_none());
        dialog.key(KeyB, Some("B"));
        dialog.key(End, None);
        dialog.key(ArrowLeft, None);
        dialog.key(Backspace, None);
        dialog.key(KeyC, Some("C"));
        let result = format!("B{}Ca", "a".repeat(29));
        assert!(crate::display::quicksave::valid_label(&result));
        assert_eq!(dialog.key(Enter, None), Some(SaveAction::Save(result)));
    }

    #[test]
    fn buttons_use_logical_positions_and_errors_stay_in_the_modal() {
        for (width, height) in [(600, 370), (1920, 1080), (900, 1400)] {
            let mut c = Canvas::new(width, height);
            let mut dialog = SaveDialog::new(15, u64::MAX);
            let [cancel, clear, save] = buttons(&c).map(center);
            assert_eq!(dialog.click(&c, [0., 0.]), None);
            assert_eq!(dialog.click(&c, save), None);
            dialog.key(KeyA, Some(" North Gate "));
            assert_eq!(
                dialog.click(&c, save),
                Some(SaveAction::Save("North Gate".into()))
            );
            dialog.error("Failed\nÅ".repeat(100));
            dialog.draw(&mut c, save);
            assert!(c.vertices[..6].iter().all(|v| v.color[3] == 0.62));
            assert!(
                c.vertices[6..]
                    .iter()
                    .all(|v| v.pos.iter().all(|p| p.abs() < 1.))
            );
            assert_eq!(dialog.name, " North Gate ");
            assert_eq!(dialog.click(&c, clear), None);
            assert!(dialog.name.is_empty() && dialog.error.is_none());
            assert_eq!(dialog.click(&c, save), None);
            assert_eq!(dialog.click(&c, cancel), Some(SaveAction::Cancel));
        }
    }
}
