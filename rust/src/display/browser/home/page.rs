//! Local main menu. The installed Bkg00 carries its own title in the upper
//! right, leaving the upper left clear of the vehicle and the logo.
use crate::display::{
    Canvas, KeyCode,
    interface::{button, frame, label},
    scene::GOLD,
};

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum Choice {
    Skirmish,
    Multiplayer,
    Resume,
    Missions,
    Settings,
    Quit,
}

const ITEMS: [(Choice, KeyCode, &str, &str); 6] = [
    (Choice::Skirmish, KeyCode::KeyS, "S", "SKIRMISH"),
    (Choice::Multiplayer, KeyCode::KeyM, "M", "MULTIPLAYER"),
    (Choice::Resume, KeyCode::KeyR, "R", "RESUME"),
    (Choice::Missions, KeyCode::KeyI, "I", "MISSIONS"),
    (Choice::Settings, KeyCode::KeyO, "O", "SETTINGS"),
    (Choice::Quit, KeyCode::KeyQ, "Q", "QUIT"),
];

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum Input {
    Move(bool),
    Open(Choice),
    Answer(bool),
}

#[derive(Default)]
pub(super) struct Page {
    focus: usize,
    // None on the main page. The confirmation always starts on No.
    confirm: Option<bool>,
}

const WIDTH: f32 = 268.;
const ROW: f32 = 42.;
const PAD: f32 = 10.;

fn panel(c: &Canvas) -> [f32; 4] {
    [
        c.w * 0.08,
        c.h * 0.12,
        WIDTH,
        2. * PAD + ROW * ITEMS.len() as f32 - 4.,
    ]
}

fn item(c: &Canvas, index: usize) -> [f32; 4] {
    let [x, y, w, _] = panel(c);
    [
        x + PAD,
        y + PAD + ROW * index as f32,
        w - 2. * PAD,
        ROW - 4.,
    ]
}

fn answer(c: &Canvas, yes: bool) -> [f32; 4] {
    let [x, y] = [c.w * 0.5, c.h * 0.5];
    [if yes { x - 142. } else { x + 4. }, y + 6., 138., ROW - 4.]
}

pub(super) fn inside([x, y, w, h]: [f32; 4], [u, v]: [f32; 2]) -> bool {
    (x..x + w).contains(&u) && (y..y + h).contains(&v)
}

impl Page {
    pub(super) fn draw(&self, c: &mut Canvas) {
        let cursor = [f32::NAN; 2];
        if let Some(yes) = self.confirm {
            let [x, y] = [c.w * 0.5, c.h * 0.5];
            frame(c, 0, 0, [x - 156., y - 62., 312., 124.]);
            label(c, [x - 142., y - 50., 284., 46.], "QUIT THE GAME?", GOLD);
            button(c, answer(c, true), cursor, "Y   YES", yes);
            button(c, answer(c, false), cursor, "N   NO", !yes);
            return;
        }
        frame(c, 0, 0, panel(c));
        for (i, (_, _, shortcut, title)) in ITEMS.into_iter().enumerate() {
            let rect = item(c, i);
            button(c, rect, cursor, title, self.focus == i);
            let [x, y, _, h] = rect;
            label(c, [x + 6., y, 30., h], shortcut, GOLD);
        }
    }

    pub(super) fn key(&self, key: KeyCode) -> Option<Input> {
        use KeyCode::*;
        match key {
            ArrowUp | ArrowLeft => Some(Input::Move(false)),
            ArrowDown | ArrowRight | Tab => Some(Input::Move(true)),
            Enter | NumpadEnter | Space => Some(match self.confirm {
                Some(yes) => Input::Answer(yes),
                None => Input::Open(ITEMS[self.focus].0),
            }),
            Escape | KeyN if self.confirm.is_some() => Some(Input::Answer(false)),
            KeyY if self.confirm.is_some() => Some(Input::Answer(true)),
            _ if self.confirm.is_some() => None,
            Escape => Some(Input::Open(Choice::Quit)),
            _ => ITEMS
                .into_iter()
                .find(|row| row.1 == key)
                .map(|row| Input::Open(row.0)),
        }
    }

    pub(super) fn click(&self, c: &Canvas, cursor: [f32; 2]) -> Option<Input> {
        if self.confirm.is_some() {
            return [true, false]
                .into_iter()
                .find(|&yes| inside(answer(c, yes), cursor))
                .map(Input::Answer);
        }
        ITEMS
            .into_iter()
            .enumerate()
            .find(|(i, _)| inside(item(c, *i), cursor))
            .map(|(_, row)| Input::Open(row.0))
    }

    pub(super) fn apply(&mut self, input: Input) -> Option<Choice> {
        match (self.confirm, input) {
            (Some(yes), Input::Move(_)) => self.confirm = Some(!yes),
            (Some(_), Input::Answer(yes)) => {
                self.confirm = None;
                return yes.then_some(Choice::Quit);
            }
            (None, Input::Move(forward)) => {
                let step = if forward { 1 } else { ITEMS.len() - 1 };
                self.focus = (self.focus + step) % ITEMS.len();
            }
            (None, Input::Open(Choice::Quit)) => self.confirm = Some(false),
            (None, Input::Open(choice)) => {
                self.focus = ITEMS.iter().position(|row| row.0 == choice)?;
                return Some(choice);
            }
            _ => {}
        }
        None
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use KeyCode::*;

    fn press(page: &mut Page, key: KeyCode) -> Option<Choice> {
        page.apply(page.key(key)?)
    }

    fn center([x, y, w, h]: [f32; 4]) -> [f32; 2] {
        [x + w * 0.5, y + h * 0.5]
    }

    #[test]
    fn resume_shortcut_sits_between_multiplayer_and_missions() {
        let mut page = Page::default();
        assert_eq!(press(&mut page, KeyR), Some(Choice::Resume));
        assert_eq!(press(&mut page, ArrowUp), None);
        assert_eq!(press(&mut page, Enter), Some(Choice::Multiplayer));
        assert_eq!(press(&mut page, ArrowDown), None);
        assert_eq!(press(&mut page, Enter), Some(Choice::Resume));
        assert_eq!(press(&mut page, ArrowDown), None);
        assert_eq!(press(&mut page, Enter), Some(Choice::Missions));
    }

    #[test]
    fn keyboard_wraps_and_confirmation_defaults_to_staying() {
        let mut page = Page::default();
        assert_eq!(press(&mut page, Enter), Some(Choice::Skirmish));
        assert_eq!(press(&mut page, ArrowUp), None);
        assert_eq!(press(&mut page, Enter), None);
        assert_eq!(page.key(KeyM), None);
        assert_eq!(press(&mut page, Enter), None);
        assert_eq!(press(&mut page, Tab), None);
        assert_eq!(press(&mut page, Enter), Some(Choice::Skirmish));
        assert_eq!(press(&mut page, Escape), None);
        assert_eq!(press(&mut page, Escape), None);
        assert_eq!(press(&mut page, KeyY), None);
        assert_eq!(press(&mut page, KeyQ), None);
        assert_eq!(press(&mut page, ArrowLeft), None);
        assert_eq!(press(&mut page, Enter), Some(Choice::Quit));
    }

    #[test]
    fn logical_hits_match_shortcuts_and_double_click_cannot_confirm_quit() {
        for (w, h) in [(640, 480), (1920, 1080), (3440, 1440)] {
            let mut page = Page::default();
            let mut c = Canvas::new(w, h);
            page.draw(&mut c);
            for (i, (choice, key, _, _)) in ITEMS.into_iter().enumerate() {
                let point = center(item(&c, i));
                assert_eq!(page.click(&c, point), page.key(key));
                let input = page.click(&c, point).expect("button");
                assert_eq!(input, Input::Open(choice));
                if choice == Choice::Quit {
                    assert_eq!(page.apply(input), None);
                    page.draw(&mut c);
                    assert_eq!(page.click(&c, point), None);
                    let yes = page.click(&c, center(answer(&c, true))).expect("yes");
                    assert_eq!(page.apply(yes), Some(Choice::Quit));
                } else {
                    assert_eq!(page.apply(input), Some(choice));
                }
            }
        }
    }
}
