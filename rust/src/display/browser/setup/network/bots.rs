//! Edit the host's bot slots without changing the match until Apply.
use super::super::NETWORK;
use super::{
    ACTIVE, BACK, CYAN, Canvas, GOLD, INK, KeyCode, MUTED, Options, PANEL, PAPER, START, summary,
};

#[derive(Clone, Copy, Debug, PartialEq)]
pub(in crate::display::browser) enum Edit {
    Open,
    Focus(bool),
    Toggle(u8),
    Reset,
    Accept,
    Cancel,
}

pub(super) struct Draft {
    pub(super) ids: Vec<u8>,
    host: u8,
    players: u8,
    slot: u8,
}

fn button(id: u8) -> [f32; 4] {
    [
        40. + 165. * f32::from(id % 4),
        217. + 82. * f32::from(id / 4),
        155.,
        72.,
    ]
}

impl Draft {
    pub(super) fn new(opts: &Options, host: u8) -> Self {
        Self {
            ids: opts.bots.clone(),
            host,
            players: opts.players.unwrap_or(2),
            slot: 0,
        }
    }

    pub(super) fn key(&self, key: KeyCode) -> Option<Edit> {
        Some(match key {
            KeyCode::ArrowUp | KeyCode::ArrowLeft => Edit::Focus(false),
            KeyCode::ArrowDown | KeyCode::ArrowRight | KeyCode::Tab => Edit::Focus(true),
            KeyCode::Space => Edit::Toggle(self.slot),
            KeyCode::KeyR => Edit::Reset,
            KeyCode::Enter | KeyCode::NumpadEnter => Edit::Accept,
            KeyCode::Escape => Edit::Cancel,
            _ => return None,
        })
    }

    pub(super) fn click(&self, [x, y]: [f32; 2]) -> Option<Edit> {
        let hit = |[l, t, w, h]: [f32; 4]| (l..l + w).contains(&x) && (t..t + h).contains(&y);
        for (rect, edit) in [
            (BACK, Edit::Cancel),
            (NETWORK, Edit::Reset),
            (START, Edit::Accept),
        ] {
            if hit(rect) {
                return Some(edit);
            }
        }
        (0..self.players)
            .find(|&id| hit(button(id)))
            .map(Edit::Toggle)
    }

    pub(super) fn update(&mut self, edit: Edit) -> crate::Result<()> {
        match edit {
            Edit::Focus(next) => {
                let step = if next { 1 } else { self.players - 1 };
                self.slot = (self.slot + step) % self.players;
            }
            Edit::Toggle(id) => {
                if id >= self.players {
                    return Err("Choose a slot in this match".into());
                }
                self.slot = id;
                if id == self.host {
                    return Err(format!("P{id} is reserved for the host").into());
                }
                match self.ids.binary_search(&id) {
                    Ok(i) => {
                        self.ids.remove(i);
                    }
                    Err(i) => self.ids.insert(i, id),
                }
            }
            Edit::Reset => self.ids.clear(),
            Edit::Open | Edit::Accept | Edit::Cancel => unreachable!("handled by network setup"),
        }
        Ok(())
    }

    fn role(&self, id: u8) -> &'static str {
        if id == self.host {
            "HOST"
        } else if self.ids.contains(&id) {
            "BOT"
        } else {
            "GUEST"
        }
    }

    pub(super) fn draw(
        &self,
        c: &mut Canvas,
        opts: &Options,
        terrain_id: u64,
        error: Option<&str>,
    ) {
        let x = (c.w - 1200.) * 0.5;
        let y = (c.h - 740.) * 0.5;
        c.rect(0., 0., c.w, c.h, INK);
        c.text(x + 40., y + 35., "EDIT HOST BOTS", 3.4, PAPER);
        c.text(
            x + 40.,
            y + 78.,
            "UP/DOWN SLOT    SPACE SWITCH GUEST/BOT",
            1.5,
            CYAN,
        );
        c.rect(x + 40., y + 112., 650., 72., PANEL);
        let status = if self.slot == self.host {
            "HOST RESERVED"
        } else {
            self.role(self.slot)
        };
        c.text(
            x + 58.,
            y + 139.,
            &format!("P{}   {status}", self.slot),
            2.,
            PAPER,
        );
        let guests = (0..self.players)
            .filter(|&id| id != self.host && !self.ids.contains(&id))
            .count();
        let counts = format!("GUESTS {guests}   BOTS {}", self.ids.len());
        c.text(
            x + 672. - 13.5 * counts.len() as f32,
            y + 141.,
            &counts,
            1.5,
            if guests == 0 { GOLD } else { CYAN },
        );
        for id in 0..self.players {
            let [l, t, w, h] = button(id);
            let (bg, fg, sub) = if self.slot == id {
                (GOLD, INK, INK)
            } else if self.host == id {
                (PANEL, MUTED, MUTED)
            } else if self.ids.contains(&id) {
                (ACTIVE, PAPER, CYAN)
            } else {
                (PANEL, PAPER, MUTED)
            };
            c.rect(x + l, y + t, w, h, bg);
            let color = crate::display::art::team(moon2510::world::Player(id));
            c.rect(x + l + 115., y + t + 14., 24., 14., color);
            c.text(x + l + 14., y + t + 12., &format!("P{id}"), 1.95, fg);
            c.text(x + l + 14., y + t + 44., self.role(id), 1.45, sub);
        }
        summary(c, opts, terrain_id, x + 730., y + 112.);
        c.text(
            x + 40.,
            y + 565.,
            "Click a slot to switch between a network guest and a bot run by the host.",
            1.4,
            PAPER,
        );
        let note = error.unwrap_or("The host slot stays fixed. Keep at least one guest slot open.");
        c.text(
            x + 40.,
            y + 596.,
            note,
            (1120. / (9. * note.chars().count().max(1) as f32)).min(1.4),
            if error.is_some() { GOLD } else { MUTED },
        );
        for ([l, t, w, h], label, bg, fg) in [
            (BACK, "ESC BACK", ACTIVE, PAPER),
            (NETWORK, "R  CLEAR BOTS", ACTIVE, CYAN),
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

#[cfg(test)]
mod tests {
    use super::*;
    use crate::options::parse;

    #[test]
    fn guest_changes_are_sorted_and_private_to_the_draft() -> crate::Result<()> {
        let args = "--players 5 --bots 1,3"
            .split_whitespace()
            .map(String::from);
        let opts = parse("skirmish".into(), args)?;
        let mut draft = Draft::new(&opts, 0);
        assert_eq!(draft.key(KeyCode::Space), Some(Edit::Toggle(0)));
        assert!(draft.update(Edit::Toggle(0)).is_err());
        draft.update(Edit::Focus(false))?;
        assert_eq!(draft.key(KeyCode::Space), Some(Edit::Toggle(4)));
        draft.update(Edit::Focus(true))?;
        assert_eq!(draft.slot, 0);
        draft.update(Edit::Toggle(2))?;
        assert_eq!(draft.ids, [1, 2, 3]);
        draft.update(Edit::Toggle(1))?;
        assert_eq!(draft.ids, [2, 3]);
        assert_eq!(draft.click([41., 218.]), Some(Edit::Toggle(0)));
        assert_eq!(draft.click([206., 300.]), None);
        assert_eq!(draft.click([195., 218.]), None);
        assert!(draft.update(Edit::Toggle(5)).is_err());
        draft.update(Edit::Reset)?;
        assert!(draft.ids.is_empty());
        assert_eq!(opts.bots, [1, 3]);
        Ok(())
    }

    #[test]
    fn full_grid_and_actions_fit_the_network_canvas() -> crate::Result<()> {
        let args = "--teams 15,15,2,3,4,5,6,7,8,9,10,11,12,13,14,15"
            .split_whitespace()
            .map(String::from);
        let opts = parse("skirmish".into(), args)?;
        let mut draft = Draft::new(&opts, 15);
        for id in 0..16 {
            let [x, y, w, h] = button(id);
            let edit = draft.click([x + w * 0.5, y + h * 0.5]);
            assert_eq!(edit, Some(Edit::Toggle(id)));
            assert_eq!(draft.update(Edit::Toggle(id)).is_err(), id == 15);
        }
        assert_eq!(draft.role(15), "HOST");
        assert_eq!(draft.ids.len(), 15);
        for ([x, y, _, _], key, edit) in [
            (BACK, KeyCode::Escape, Edit::Cancel),
            (NETWORK, KeyCode::KeyR, Edit::Reset),
            (START, KeyCode::Enter, Edit::Accept),
        ] {
            assert_eq!(draft.key(key), Some(edit));
            assert_eq!(draft.click([x, y]), Some(edit));
        }
        for (w, h) in [(1200, 740), (800, 1200), (3100, 1350)] {
            let mut c = Canvas::new(w, h);
            draft.draw(&mut c, &opts, u64::MAX, Some(&"x".repeat(200)));
            assert!(
                c.vertices
                    .iter()
                    .all(|v| v.pos.iter().all(|p| p.abs() <= 1.001))
            );
        }
        Ok(())
    }
}
