//! Local profile chooser. Names have no role in peer or player identity.
use super::{
    Canvas, Choice, KeyCode, Preferences, STYLES,
    interface::{button, frame, heading, label},
    page::inside,
};
use crate::display::scene::{GOLD, PAPER};

pub(super) struct Player {
    pub next: Choice,
    pub name: String,
    pub select_text: bool,
}

#[derive(PartialEq)]
pub(super) enum Input {
    Character(char),
    Erase,
    Clear,
    Pick(usize),
    Cycle(bool),
    Continue,
    Save,
    Back,
}

fn row(c: &Canvas, i: usize) -> [f32; 4] {
    [
        c.w * 0.5 - 248.,
        c.h * 0.5 - 114. + i as f32 * 37.,
        496.,
        34.,
    ]
}
fn foot(c: &Canvas, i: usize) -> [f32; 4] {
    [
        c.w * 0.5 - 248. + i as f32 * 168.,
        c.h * 0.5 + 208.,
        158.,
        44.,
    ]
}

impl Player {
    pub(super) fn draw(
        &self,
        c: &mut Canvas,
        entries: &[(String, Preferences)],
        prefs: &Preferences,
    ) {
        let [x, y] = [c.w * 0.5, c.h * 0.5];
        frame(c, 0, 0, [x - 270., y - 266., 540., 536.]);
        heading(c, [x - 248., y - 248., 496., 38.], "Local player", GOLD);
        frame(c, 35, 0, [x - 248., y - 200., 496., 44.]);
        let name = if self.name.is_empty() {
            "Type a name"
        } else {
            &self.name
        };
        label(
            c,
            [x - 234., y - 198., 390., 40.],
            name,
            if self.select_text { GOLD } else { PAPER },
        );
        button(
            c,
            [x + 164., y - 193., 74., 30.],
            [f32::NAN; 2],
            "Clear",
            false,
        );
        label(
            c,
            [x - 248., y - 151., 496., 31.],
            &format!(
                "Interface   {}     |     Up / Down to choose a player",
                STYLES[prefs.style]
            ),
            PAPER,
        );
        for (i, (name, style)) in entries.iter().enumerate() {
            let title = format!("{}      {}", name, STYLES[style.style]);
            button(
                c,
                row(c, i),
                [f32::NAN; 2],
                &title,
                self.name.eq_ignore_ascii_case(name),
            );
        }
        if entries.is_empty() {
            label(
                c,
                [x - 248., y - 38., 496., 30.],
                "Save a name to keep your settings on this computer.",
                PAPER,
            );
            label(
                c,
                [x - 248., y - 5., 496., 30.],
                "Continue plays without saving changes.",
                PAPER,
            );
        }
        for (i, text) in ["Back", "Save & play", "Continue"].into_iter().enumerate() {
            button(c, foot(c, i), [f32::NAN; 2], text, i == 2);
        }
    }
    pub(super) fn click(&self, c: &Canvas, point: [f32; 2], count: usize) -> Option<Input> {
        if inside([c.w * 0.5 + 164., c.h * 0.5 - 193., 74., 30.], point) {
            return Some(Input::Clear);
        }
        if let Some(i) = (0..count).find(|&i| inside(row(c, i), point)) {
            return Some(Input::Pick(i));
        }
        [Input::Back, Input::Save, Input::Continue]
            .into_iter()
            .enumerate()
            .find_map(|(i, input)| inside(foot(c, i), point).then_some(input))
    }
    pub(super) fn key(&self, key: KeyCode) -> Option<Input> {
        Some(match key {
            KeyCode::Escape => Input::Back,
            KeyCode::Enter | KeyCode::NumpadEnter => Input::Continue,
            KeyCode::F5 => Input::Save,
            KeyCode::Backspace => Input::Erase,
            KeyCode::Delete => Input::Clear,
            KeyCode::ArrowUp => Input::Cycle(false),
            KeyCode::ArrowDown | KeyCode::Tab => Input::Cycle(true),
            _ => return None,
        })
    }
    pub(super) fn edit(
        &mut self,
        input: Input,
        entries: &[(String, Preferences)],
    ) -> Option<Preferences> {
        let selection = match input {
            Input::Character(ch) if ch.is_ascii_alphanumeric() || matches!(ch, '-' | '_' | ' ') => {
                if self.select_text {
                    self.name.clear();
                    self.select_text = false;
                }
                if self.name.len() < 24 {
                    self.name.push(ch);
                }
                return None;
            }
            Input::Clear | Input::Erase if self.select_text || input == Input::Clear => {
                self.name.clear();
                self.select_text = false;
                return None;
            }
            Input::Erase => {
                self.name.pop();
                return None;
            }
            Input::Pick(index) => index,
            Input::Cycle(next) if !entries.is_empty() => {
                let n = entries.len();
                entries
                    .iter()
                    .position(|(name, _)| name.eq_ignore_ascii_case(&self.name))
                    .map_or(if next { 0 } else { n - 1 }, |i| {
                        (i + if next { 1 } else { n - 1 }) % n
                    })
            }
            _ => return None,
        };
        let (name, prefs) = entries.get(selection)?;
        self.name.clone_from(name);
        self.select_text = true;
        Some(prefs.clone())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn typing_replaces_the_selected_name_and_only_edits_local_preferences() {
        let mut p = Player {
            next: Choice::Skirmish,
            name: String::new(),
            select_text: false,
        };
        let entries = vec![(
            "Alice".into(),
            Preferences {
                style: 2,
                ..Preferences::default()
            },
        )];
        assert_eq!(p.edit(Input::Cycle(true), &entries).unwrap().style, 2);
        assert_eq!(p.name, "Alice");
        for ch in "Bob-17/.".chars() {
            p.edit(Input::Character(ch), &entries);
        }
        assert_eq!(p.name, "Bob-17");
        assert_eq!(entries[0].0, "Alice");
        p.edit(Input::Erase, &entries);
        assert_eq!(p.name, "Bob-1");
    }
}
