//! Edit a copy of the team list. The preview stays valid even while all
//! players temporarily belong to the same team.
use super::{
    ACTIVE, BACK, CYAN, Canvas, GOLD, INK, KeyCode, MUTED, NETWORK, PANEL, PAPER, START, sides,
};
use crate::display::{art, interface};
use moon2510::world::Player;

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
        let skinned = c.interface.is_some();
        let heading = "EDIT TEAMS";
        let keys = "UP/DOWN PLAYER    < > TEAM";
        if skinned {
            super::page_heading(c, [x, y], 650., heading, keys);
            interface::frame(c, 35, 0, [x + 40., y + 112., 650., 72.]);
        } else {
            c.text(x + 40., y + 35., heading, 3.4, PAPER);
            c.text(x + 40., y + 78., keys, 1.5, CYAN);
            c.rect(x + 40., y + 112., 650., 72., PANEL);
        }
        for ([l, t, w, h], symbol) in [(PREV, "<"), (NEXT, ">")] {
            if skinned {
                interface::button(c, [x + l, y + t, w, h], [f32::NAN; 2], symbol, false);
                continue;
            }
            c.rect(x + l, y + t, w, h, INK);
            c.text(x + l + 21., y + t + 17., symbol, 2.4, CYAN);
        }
        let current = self.ids[self.slot];
        let title = format!("PLAYER {}   TEAM {current}", self.slot);
        if skinned {
            c.rect(
                x + 135.,
                y + 141.,
                14.,
                14.,
                art::team(Player(self.slot as u8)),
            );
            interface::heading(c, [x + 154., y + 120., 422., 56.], &title, PAPER);
        } else {
            let left = x + 365. - 10.8 * title.len() as f32;
            c.text(left, y + 139., &title, 2.4, PAPER);
        }
        for id in 0..16 {
            let [l, t, w, h] = button(id);
            let selected = id == current;
            let count = self.ids.iter().filter(|&&v| v == id).count();
            let roster = match count {
                0 => "Open".into(),
                1 => "1 player".into(),
                n => format!("{n} players"),
            };
            if skinned {
                let (left, top) = (x + l, y + t);
                interface::frame(c, 3, if selected { 4 } else { 0 }, [left, top, w, h]);
                let title = if selected {
                    GOLD
                } else if count > 0 {
                    PAPER
                } else {
                    MUTED
                };
                interface::label(c, [left, top + 7., w, 23.], &format!("TEAM {id}"), title);
                interface::label(
                    c,
                    [left, top + 29., w, 22.],
                    &roster,
                    if selected { GOLD } else { PAPER },
                );
                // Match the map pins, retaining room for all sixteen members.
                let mut marker = left + w * 0.5 - 4. * count as f32;
                for (slot, &team) in self.ids.iter().enumerate() {
                    if team == id {
                        c.rect(marker, top + 54., 6., 6., art::team(Player(slot as u8)));
                        marker += 8.;
                    }
                }
                continue;
            }
            let (bg, fg, sub) = if selected {
                (GOLD, INK, INK)
            } else if count > 0 {
                (ACTIVE, PAPER, CYAN)
            } else {
                (PANEL, MUTED, MUTED)
            };
            c.rect(x + l, y + t, w, h, bg);
            c.text(x + l + 14., y + t + 12., &format!("TEAM {id}"), 1.95, fg);
            c.text(x + l + 14., y + t + 44., &roster, 1.35, sub);
        }
        let hint = "Choose a player on the map panel, then a team.";
        let note = error.unwrap_or("Allies share sight and can send credits.");
        let note = note.chars().take(52).collect::<String>();
        let color = if error.is_some() { GOLD } else { MUTED };
        if skinned {
            interface::frame(c, 35, 0, [x + 40., y + 548., 650., 69.]);
            interface::label(c, [x + 49., y + 555., 632., 26.], hint, PAPER);
            interface::label(c, [x + 49., y + 583., 632., 26.], &note, color);
        } else {
            c.text(x + 40., y + 565., hint, 1.35, PAPER);
            c.text(x + 40., y + 596., &note, 1.35, color);
        }
        for ([l, t, w, h], label, bg, fg) in [
            (BACK, "ESC BACK", ACTIVE, PAPER),
            (NETWORK, "R  TWO SIDES", ACTIVE, CYAN),
            (START, "ENTER  APPLY", GOLD, INK),
        ] {
            if skinned {
                let rect = [x + l, y + t, w, h];
                if l == START[0] {
                    interface::frame(c, 3, 8, rect);
                    interface::label(c, rect, label, GOLD);
                } else {
                    interface::button(c, rect, [f32::NAN; 2], label, false);
                }
                continue;
            }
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
