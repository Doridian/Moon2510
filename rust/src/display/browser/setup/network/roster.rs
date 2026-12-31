//! Last verified guest preview. Seat availability is advisory until admission.
use super::config::Roster;
use super::{
    ACTIVE, CYAN, Canvas, Config, GOLD, MUTED, Network, Options, PANEL, PAPER, interface, panel,
};

impl Network {
    pub(in crate::display::browser::setup) fn returned(&mut self) -> Option<&'static str> {
        if let Some(roster) = &mut self.config.roster {
            // The preview remains valid, but every guest seat was taken
            // when the previous match started. A failed fetch must not
            // restore those seats or silently switch to a manual join.
            roster.open.clear();
            self.focus = super::ROLE;
            self.caret = None;
            Some(super::REFRESH)
        } else if self.config.can_fetch() {
            self.focus = super::ROLE;
            self.caret = None;
            Some("Press F to check the host's current seats before joining again.")
        } else {
            None
        }
    }

    pub(super) fn fetched(&self) -> Option<&Roster> {
        self.config
            .roster
            .as_ref()
            .filter(|r| !r.open.is_empty() && self.draft.is_none() && self.config.can_fetch())
    }
}

impl Roster {
    // Keep the same logical rectangles for mouse input and drawing. A
    // fetched roster has 2..=16 slots, including the host and host bots.
    pub(super) fn rect(&self, id: u8) -> [f32; 4] {
        let columns = if self.count <= 4 {
            self.count
        } else {
            self.count.div_ceil(2)
        };
        let step = 706. / f32::from(columns);
        let left = 290. + step * f32::from(id % columns);
        let top = if self.count <= 4 {
            38.
        } else {
            16. + 44. * f32::from(id / columns)
        };
        [left, top, step - 6., 36.]
    }

    fn role(&self, host: u8, id: u8) -> (&'static str, u32) {
        if id == host {
            ("HOST", CYAN)
        } else if self.bots.contains(&id) {
            ("BOT", PAPER)
        } else if self.open.contains(&id) {
            ("OPEN", crate::display::art::ALLY)
        } else {
            ("TAKEN", MUTED)
        }
    }

    pub(super) fn draw(
        &self,
        c: &mut Canvas,
        [x, y]: [f32; 2],
        cfg: &Config,
        opts: &Options,
        tick: u64,
    ) {
        interface::backdrop(c);
        panel(c, [x + 40., y + 16., 238., 80.], PANEL);
        let summary = format!("LAST FETCH   {} OPEN", self.open.len());
        let line = |dy| [x + 49., y + dy, 220., 22.];
        interface::label(c, line(23.), &summary, GOLD);
        if opts.load.is_some() {
            interface::label(c, line(45.), &format!("SAVED TICK {tick}"), PAPER);
        } else {
            interface::label(c, line(45.), "NETWORK MATCH", PAPER);
        }
        let save = if opts.autosave.is_some() {
            "AUTOSAVE ON"
        } else {
            "GUEST PREVIEW"
        };
        interface::label(c, line(67.), save, CYAN);

        for id in 0..self.count {
            let [l, t, w, h] = self.rect(id);
            let rect = [x + l, y + t, w, h];
            let (role, color) = self.role(cfg.host_slot, id);
            let label = format!("P{id} {role}");
            let selected = id == cfg.slot;
            if self.open.contains(&id) {
                if c.interface.is_some() {
                    interface::button(c, rect, [f32::NAN; 2], &label, selected);
                } else {
                    panel(c, rect, ACTIVE);
                    interface::label(c, rect, &label, color);
                }
                if selected {
                    c.rect(x + l + 4., y + t + h - 5., w - 8., 3., GOLD);
                }
            } else {
                panel(c, rect, PANEL);
                interface::label(c, rect, &label, color);
            }
        }
        let choice = [x + 1010., y + 16., 150., 36.];
        panel(c, choice, PANEL);
        interface::label(c, choice, &format!("P{} SELECTED", cfg.slot), GOLD);
    }
}

#[cfg(test)]
mod tests {
    use super::super::{GUEST, Input, KeyCode, PORT, Result};
    use super::*;
    use crate::host_settings::Source;
    use crate::options::parse;

    fn guest(count: u8) -> Result<(Network, Options)> {
        let args = format!("--players {count} --turns 27");
        let opts = parse("skirmish".into(), args.split_whitespace().map(String::from))?;
        let mut form = Network::new(&opts);
        form.paste("192.0.2.2:2510")?;
        Ok((form, opts))
    }

    #[test]
    fn fetched_roster_distinguishes_claimed_host_bot_and_open_slots() -> Result<()> {
        let (mut form, mut opts) = guest(16)?;
        opts.load = Some("game.sav".into());
        opts.autosave = Some("continue.state".into());
        form.config.adopt(16, 12, 1 << 4, (1 << 15) | 1, 50);
        let mut c = Canvas::new(1200, 740);
        form.draw(&mut c, &opts, 3, 42, None, Some("Refresh failed"));
        let roster = form.fetched().unwrap();
        let label = |rect, text: &str, color| {
            let mut expected = Canvas::new(1200, 740);
            interface::label(&mut expected, rect, text, color);
            assert!(
                c.vertices.windows(expected.vertices.len()).any(|group| {
                    group
                        .iter()
                        .zip(&expected.vertices)
                        .all(|(a, b)| a.pos == b.pos && a.color == b.color)
                }),
                "{text}"
            );
        };
        label([49., 23., 220., 22.], "LAST FETCH   2 OPEN", GOLD);
        label([49., 45., 220., 22.], "SAVED TICK 42", PAPER);
        label([49., 67., 220., 22.], "AUTOSAVE ON", CYAN);
        label(roster.rect(12), "P12 HOST", CYAN);
        label(roster.rect(4), "P4 BOT", PAPER);
        label(roster.rect(14), "P14 TAKEN", MUTED);
        label(roster.rect(15), "P15 OPEN", crate::display::art::ALLY);
        label([1010., 16., 150., 36.], "P0 SELECTED", GOLD);
        assert_eq!(form.key(KeyCode::KeyF), Some(Input::Fetch));
        assert_eq!(form.click(&c, [400., 650.]), Some(Input::Fetch));
        assert_eq!(form.options(&opts)?.load, opts.load);
        Ok(())
    }

    #[test]
    fn only_open_cards_select_a_guest_and_leave_admission_explicit() -> Result<()> {
        for count in 2..=16 {
            let (mut form, opts) = guest(count)?;
            let last = count - 1;
            let bots = if count > 2 { 1 << 1 } else { 0 };
            let open = (1 << last) | if count > 4 { 1 << 2 } else { 0 };
            form.config.adopt(count, 0, bots, open, 55);
            for (w, h) in [(1200, 740), (800, 1200), (3100, 1350)] {
                let mut c = Canvas::new(w, h);
                form.draw(&mut c, &opts, u64::MAX, 0, None, None);
                assert!(
                    c.vertices
                        .iter()
                        .all(|v| v.pos.iter().all(|p| p.abs() <= 1.001))
                );
                for id in 0..count {
                    let [l, t, width, height] = form.fetched().unwrap().rect(id);
                    let click = form.click(
                        &c,
                        [
                            (l + (width + c.w - 1200.) * 0.5) * c.scale,
                            (t + (height + c.h - 740.) * 0.5) * c.scale,
                        ],
                    );
                    assert_eq!(
                        click,
                        (open & (1 << id) != 0).then_some(Input::SelectGuest(id))
                    );
                    if let Some(input) = click {
                        form.apply(input);
                        let preview = form.options(&opts)?;
                        assert_eq!(
                            (form.focus, preview.slot, preview.turns),
                            (GUEST, Some(id), Some(55))
                        );
                        assert!(
                            matches!(preview.settings, Source::Preview { bots: mask } if mask == bots)
                        );
                        assert!(preview.bots.is_empty());
                        assert_eq!(form.key(KeyCode::Enter), Some(Input::Start));
                    }
                }
            }
        }
        Ok(())
    }

    #[test]
    fn stale_selection_cannot_override_a_refresh_or_reactivate_a_manual_preview() -> Result<()> {
        let (mut form, opts) = guest(16)?;
        form.config.adopt(16, 7, 1 << 3, (1 << 15) | 1, 44);
        let select = Input::SelectGuest(15);
        form.apply(select);
        assert_eq!(form.options(&opts)?.slot, Some(15));
        // Another guest claimed P15. Only P8 remains open on refresh.
        form.config.adopt(16, 7, 1 << 3, 1 << 8, 49);
        for input in [
            select,
            Input::SelectGuest(7),
            Input::SelectGuest(3),
            Input::SelectGuest(16),
        ] {
            form.apply(input);
            assert_eq!(form.options(&opts)?.slot, Some(8));
        }
        assert_eq!(form.options(&opts)?.turns, Some(49));
        let [l, t, _, _] = form.fetched().unwrap().rect(8);
        let c = Canvas::new(1200, 740);
        assert_eq!(
            form.click(&c, [l + 5., t + 5.]),
            Some(Input::SelectGuest(8))
        );
        form.apply(Input::Focus(PORT));
        form.apply(Input::Insert('9'));
        assert!(form.fetched().is_none());
        form.apply(select);
        assert_eq!(form.click(&c, [l + 5., t + 5.]), None);
        let manual = form.options(&opts)?;
        assert_eq!(
            (form.focus, manual.slot, manual.turns),
            (PORT, Some(8), Some(27))
        );
        assert!(matches!(manual.settings, Source::Manual));
        assert!(manual.bots.is_empty());
        Ok(())
    }
}
