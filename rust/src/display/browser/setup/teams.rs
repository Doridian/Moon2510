//! Edit a copy of the team list. The preview stays valid even while all
//! players temporarily belong to the same team.
use super::{
    ACTIVE, BACK, CYAN, Canvas, GOLD, INK, KeyCode, MUTED, NETWORK, PANEL, PAPER, START, sides,
};

#[derive(Clone, Copy, Debug, PartialEq)]
pub(in crate::display::browser) enum Edit {
    Player(usize),
    Focus(bool),
    Change(bool),
    Assign(u8),
    Reset,
    Accept,
    Cancel,
}

pub(super) struct Draft {
    pub(super) ids: Vec<u8>,
    pub(super) slot: usize,
}

const PREV: [f32; 4] = [48., 120., 62., 56.];
const NEXT: [f32; 4] = [620., 120., 62., 56.];

fn button(id: u8) -> [f32; 4] {
    [
        40. + 165. * f32::from(id % 4),
        217. + 82. * f32::from(id / 4),
        155.,
        72.,
    ]
}

pub(super) fn key(code: KeyCode) -> Option<Edit> {
    Some(match code {
        KeyCode::ArrowUp => Edit::Focus(false),
        KeyCode::ArrowDown | KeyCode::Tab => Edit::Focus(true),
        KeyCode::ArrowLeft => Edit::Change(false),
        KeyCode::ArrowRight | KeyCode::Space => Edit::Change(true),
        KeyCode::KeyR => Edit::Reset,
        KeyCode::Escape => Edit::Cancel,
        KeyCode::Enter | KeyCode::NumpadEnter => Edit::Accept,
        _ => return None,
    })
}

pub(super) fn click([x, y]: [f32; 2]) -> Option<Edit> {
    let hit = |[l, t, w, h]: [f32; 4]| (l..l + w).contains(&x) && (t..t + h).contains(&y);
    for (rect, edit) in [
        (PREV, Edit::Focus(false)),
        (NEXT, Edit::Focus(true)),
        (BACK, Edit::Cancel),
        (NETWORK, Edit::Reset),
        (START, Edit::Accept),
    ] {
        if hit(rect) {
            return Some(edit);
        }
    }
    (0..16).find(|&id| hit(button(id))).map(Edit::Assign)
}

impl Draft {
    pub(super) fn update(&mut self, edit: Edit) {
        let n = self.ids.len();
        match edit {
            Edit::Player(i) => self.slot = i,
            Edit::Focus(next) => self.slot = (self.slot + if next { 1 } else { n - 1 }) % n,
            Edit::Assign(id) => self.ids[self.slot] = id,
            Edit::Change(next) => {
                self.ids[self.slot] = (self.ids[self.slot] + if next { 1 } else { 15 }) % 16
            }
            Edit::Reset => self.ids = sides(n as u8),
            Edit::Accept | Edit::Cancel => unreachable!("handled by setup"),
        }
    }

    pub(super) fn draw(&self, c: &mut Canvas, [x, y]: [f32; 2], error: Option<&str>) {
        c.text(x + 40., y + 35., "EDIT TEAMS", 3.4, PAPER);
        c.text(x + 40., y + 78., "UP/DOWN PLAYER    < > TEAM", 1.5, CYAN);
        c.rect(x + 40., y + 112., 650., 72., PANEL);
        for ([l, t, w, h], symbol) in [(PREV, "<"), (NEXT, ">")] {
            c.rect(x + l, y + t, w, h, INK);
            c.text(x + l + 21., y + t + 17., symbol, 2.4, CYAN);
        }
        let current = self.ids[self.slot];
        let title = format!("PLAYER {}   TEAM {current}", self.slot);
        c.text(
            x + 365. - 10.8 * title.len() as f32,
            y + 139.,
            &title,
            2.4,
            PAPER,
        );
        for id in 0..16 {
            let [l, t, w, h] = button(id);
            let selected = id == current;
            let count = self.ids.iter().filter(|&&v| v == id).count();
            let (bg, fg, sub) = if selected {
                (GOLD, INK, INK)
            } else if count > 0 {
                (ACTIVE, PAPER, CYAN)
            } else {
                (PANEL, MUTED, MUTED)
            };
            c.rect(x + l, y + t, w, h, bg);
            c.text(x + l + 14., y + t + 12., &format!("TEAM {id}"), 1.95, fg);
            let count = match count {
                0 => "Open".into(),
                1 => "1 player".into(),
                n => format!("{n} players"),
            };
            c.text(x + l + 14., y + t + 44., &count, 1.35, sub);
        }
        c.text(
            x + 40.,
            y + 565.,
            "Choose a player on the map panel, then a team.",
            1.35,
            PAPER,
        );
        let note = error.unwrap_or("Allies share sight and can send credits.");
        c.text(
            x + 40.,
            y + 596.,
            &note.chars().take(52).collect::<String>(),
            1.35,
            if error.is_some() { GOLD } else { MUTED },
        );
        for ([l, t, w, h], label, bg, fg) in [
            (BACK, "ESC BACK", ACTIVE, PAPER),
            (NETWORK, "R  TWO SIDES", ACTIVE, CYAN),
            (START, "ENTER  APPLY", GOLD, INK),
        ] {
            c.rect(x + l, y + t, w, h, bg);
            c.text(
                x + l + w * 0.5 - 9. * label.len() as f32,
                y + t + 24.,
                label,
                2.,
                fg,
            );
        }
    }
}
