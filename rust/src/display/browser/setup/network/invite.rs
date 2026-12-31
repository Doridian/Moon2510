//! Invite strings are manual connection details. Only the picker accesses
//! the clipboard or opens a connection after a separate Fetch or Start.
use super::{
    ACTIVE, Canvas, Config, FIELD_LIMIT, GOLD, GUEST, Input, KeyCode, Network, Options, PAPER,
    PORT_LIMIT, Result, heading, interface,
};
use crate::display::browser::shareable;

impl Network {
    // The caller checks the platform's command modifier. Ordinary C/V
    // keystrokes never read or write the clipboard.
    pub(in crate::display::browser::setup) fn clipboard(&self, key: KeyCode) -> Option<Input> {
        if self.draft.is_some() {
            return None;
        }
        match key {
            KeyCode::KeyC if self.config.hosting => Some(Input::Copy),
            KeyCode::KeyV if !self.config.local_bots => Some(Input::Paste),
            _ => None,
        }
    }

    pub(in crate::display::browser::setup) fn invite(&self) -> Result<String> {
        if self.clipboard(KeyCode::KeyC).is_none() {
            return Err("Choose Host to copy an invite.".into());
        }
        let endpoint = self.config.endpoint()?;
        if !shareable(endpoint) {
            return Err("Bind to a specific IPv4 or IPv6 address to copy an invite.".into());
        }
        Ok(endpoint.to_string())
    }

    pub(in crate::display::browser::setup) fn paste(&mut self, text: &str) -> Result<()> {
        if self.clipboard(KeyCode::KeyV).is_none() {
            return Err("Close the bot editor and clear local bots to paste an invite.".into());
        }
        // Parse the port separately so padded decimal ports follow the
        // manual form's rules. Only IPv6 literals take brackets.
        let text = text.trim();
        let (address, port) = if let Some(v6) = text.strip_prefix('[') {
            v6.split_once("]:").filter(|(ip, _)| ip.contains(':'))
        } else {
            text.split_once(':').filter(|(_, port)| !port.contains(':'))
        }
        .filter(|(address, port)| address.len() <= FIELD_LIMIT && port.len() <= PORT_LIMIT)
        .ok_or("Paste one address and port, e.g. 192.0.2.1:2510 or [::1]:2510.")?;
        let endpoint = Config::parse_endpoint(address, port, false)?;
        // Commit only after both fields pass the same checks as manual
        // guest entry. Even a repeated invite must expire the old roster.
        if self.config.hosting {
            self.swap_bots = None;
        }
        self.config.hosting = false;
        self.config.address = endpoint.ip().to_string();
        self.config.port = endpoint.port().to_string();
        self.config.roster = None;
        self.caret = None;
        self.focus = GUEST;
        Ok(())
    }

    pub(super) fn invite_buttons(&self) -> impl Iterator<Item = ([f32; 4], &'static str, Input)> {
        [
            (16., "COPY INVITE", KeyCode::KeyC),
            (60., "PASTE INVITE", KeyCode::KeyV),
        ]
        .into_iter()
        .filter_map(move |(y, label, key)| {
            Some(([1010., y, 150., 36.], label, self.clipboard(key)?))
        })
    }

    pub(super) fn invite_header(
        &self,
        c: &mut Canvas,
        [x, y]: [f32; 2],
        opts: &Options,
        tick: u64,
    ) {
        if let Some(roster) = self.fetched() {
            roster.draw(c, [x, y], &self.config, opts, tick);
        } else {
            manual_header(c, [x, y], opts, tick);
        }
        for ([l, t, w, h], label, _) in self.invite_buttons() {
            let rect = [x + l, y + t, w, h];
            if c.interface.is_some() {
                interface::button(c, rect, [f32::NAN; 2], label, false);
            } else {
                c.rect(x + l, y + t, w, h, ACTIVE);
                interface::label(c, rect, label, PAPER);
            }
        }
    }
}

// The filename survives exporting and reopening on another machine.
// It suggests the original seat, never the current role or assignments.
fn recovery_label(opts: &Options, tick: u64) -> String {
    let hint = opts.recover.as_deref().and_then(|path| {
        let count = opts.players?;
        if !path.extension()?.eq_ignore_ascii_case("resume") {
            return None;
        }
        crate::display::quicksave::quick_slot(path, tick).filter(|&id| id < count)
    });
    let label = format!("LOCAL TICK {tick}");
    match hint {
        Some(slot) => format!("{label}   FILENAME SUGGESTS P{slot}"),
        None => label,
    }
}

fn manual_header(c: &mut Canvas, [x, y]: [f32; 2], opts: &Options, tick: u64) {
    let bots = &opts.bots;
    let recovery = opts.recover.is_some();
    let mode = if recovery {
        "NETWORK RECOVERY"
    } else {
        "NETWORK MATCH"
    };
    // Recovery negotiates the shared tick during admission.
    let status = if opts.load.is_some() {
        format!("SAVED TICK {tick}")
    } else if recovery {
        recovery_label(opts, tick)
    } else {
        String::new()
    };
    let details = !bots.is_empty() || !status.is_empty() || opts.autosave.is_some();
    let width = if details { 320. } else { 950. };
    heading(c, x, y, width, "SKIRMISH", mode);
    if details {
        let slots = bots
            .iter()
            .map(|id| format!("P{id}"))
            .collect::<Vec<_>>()
            .join(" ");
        let label = format!("HOST BOTS   {slots}");
        let save = "ROTATING AUTOSAVE ON";
        if c.interface.is_some() {
            interface::frame(c, 35, 0, [x + 380., y + 16., 610., 80.]);
            let caption = match (status.is_empty(), opts.autosave.is_some()) {
                (true, true) => save.to_owned(),
                (false, true) => format!("{status}     {save}"),
                (_, false) => status,
            };
            let line = |dy| [x + 391., y + dy, 588., 30.];
            if !bots.is_empty() {
                let top = if caption.is_empty() { 41. } else { 25. };
                interface::label(c, line(top), &label, GOLD);
            }
            let top = if bots.is_empty() { 41. } else { 56. };
            interface::label(c, line(top), &caption, PAPER);
        } else {
            if !bots.is_empty() {
                let scale = (640. / (9. * label.len() as f32)).min(1.6);
                c.text(x + 350., y + 42., &label, scale, GOLD);
            }
            if !status.is_empty() {
                let scale = (410. / (9. * status.len() as f32)).min(1.4);
                c.text(x + 300., y + 78., &status, scale, PAPER);
            }
            if opts.autosave.is_some() {
                c.text(x + 730., y + 78., save, 1.5, GOLD);
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::super::{ADDRESS, PORT, bots};
    use super::*;
    use crate::host_settings::Source;
    use crate::options::{Mode, parse};

    fn setup() -> Result<Options> {
        parse(
            "skirmish".into(),
            "--players 4 --turns 29"
                .split_whitespace()
                .map(String::from),
        )
    }

    #[test]
    fn recovery_name_suggests_a_seat_without_assigning_it() -> Result<()> {
        let mut opts = setup()?;
        opts.recover = Some("moon-p3-t5-2.RESUME".into());
        let mut form = Network::new(&opts);
        assert_eq!(
            recovery_label(&opts, 5),
            "LOCAL TICK 5   FILENAME SUGGESTS P3"
        );
        assert_eq!(form.options(&opts)?.host_slot, Some(0));
        form.config.toggle_role();
        assert_eq!(form.options(&opts)?.slot, Some(1));
        for name in [
            "moon-p2-t0.resume",
            "moon-p4-t5.resume",
            "moon-p3-t5-00.resume",
            "renamed--p2-t5.resume",
            "moon-p3--p2-t5.resume",
            "moon-p0-t5.save",
            "game.resume",
        ] {
            opts.recover = Some(name.into());
            assert_eq!(recovery_label(&opts, 5), "LOCAL TICK 5");
        }
        Ok(())
    }

    #[test]
    fn copied_invite_uses_the_checked_numeric_endpoint() -> Result<()> {
        let opts = setup()?;
        let mut form = Network::new(&opts);
        assert_eq!(form.invite()?, "127.0.0.1:2510");
        form.config.address = "0.0.0.0".into();
        assert!(matches!(form.options(&opts)?.mode, Mode::Host(_)));
        assert!(form.invite().is_err());
        form.config.address = "192.0.2.42".into();
        form.config.port = "65536".into();
        assert!(form.invite().is_err());
        form.config.port = "065535".into();
        let text = form.invite()?;
        assert_eq!(text, "192.0.2.42:65535");
        form.apply(Input::Focus(PORT));
        form.apply(Input::Change(PORT, false));
        assert!(form.caret.is_some());
        form.paste(&format!(" \t{text}\r\n"))?;
        assert_eq!(form.focus, GUEST);
        assert_eq!(form.caret, None);
        assert_eq!(form.query_address()?.to_string(), text);
        assert_eq!(form.key(KeyCode::KeyF), Some(Input::Fetch));
        assert_eq!(form.key(KeyCode::Enter), Some(Input::Start));
        assert!(matches!(form.options(&opts)?.mode, Mode::Join(a) if a == text));
        assert!(form.invite().is_err());
        // Subsequent typing is a new edit, not an insertion at the stale caret.
        form.apply(Input::Focus(ADDRESS));
        form.apply(Input::Insert('1'));
        assert_eq!(form.config.address, "1");
        Ok(())
    }

    #[test]
    fn ipv6_invites_round_trip_without_brackets_in_the_address_field() -> Result<()> {
        let opts = setup()?;
        let mut host = Network::new(&opts);
        host.config.address = "::".into();
        assert!(matches!(host.options(&opts)?.mode, Mode::Host(_)));
        assert!(host.invite().is_err());
        for (address, canonical) in [
            ("::1", "::1"),
            ("2001:0DB8:0:0:0:0:0:1", "2001:db8::1"),
            ("::ffff:192.0.2.42", "::ffff:192.0.2.42"),
            (
                "2001:db8:abcd:1234:5678:9abc:def0:1234",
                "2001:db8:abcd:1234:5678:9abc:def0:1234",
            ),
        ] {
            host.config.address = address.into();
            let invite = host.invite()?;
            assert_eq!(invite, format!("[{canonical}]:2510"));
            let mut guest = Network::new(&opts);
            guest.paste(&format!("  [{address}]:02510\n"))?;
            assert_eq!(guest.config.address, canonical);
            assert_eq!(guest.config.port, "2510");
            assert_eq!(guest.query_address()?.to_string(), invite);
            assert!(matches!(guest.options(&opts)?.mode, Mode::Join(a) if a == invite));
        }
        Ok(())
    }

    #[test]
    fn malformed_invites_never_partially_edit_or_expire_the_existing_preview() -> Result<()> {
        let opts = setup()?;
        let mut form = Network::new(&opts);
        assert!(form.paste("192.0.2.1:").is_err());
        assert!(form.config.hosting);
        form.paste("192.0.2.1:1")?;
        form.config.auto = true;
        form.config.adopt(4, 1, 1 << 3, 1 << 2, 175);
        form.apply(Input::Focus(PORT));
        form.apply(Input::Change(PORT, false));
        for bad in [
            "",
            "localhost:2510",
            "1.2.3:2510",
            "0.0.0.0:2510",
            "224.0.0.1:2510",
            "255.255.255.255:2510",
            "[192.0.2.1]:2510",
            "[::]:2510",
            "[::ffff:0.0.0.0]:2510",
            "[::ffff:e000:1]:2510",
            "[::ffff:255.255.255.255]:2510",
            "[ff02::1]:2510",
            "[fe80::1%0]:2510",
            "[fe80::1%en0]:2510",
            "::1:2510",
            "2001:db8::1:2510",
            "[::1]",
            "[::1:2510",
            "::1]:2510",
            "[::1] :2510",
            "[::1]:",
            "[::1]:0",
            "[::1]:+5",
            "[::1]:65536",
            "[::1]:00000000000000000001",
            "[::1]:2510:2",
            "https://192.0.2.1:5",
            "192.0.2.1",
            "192.0.2.1:0",
            "192.0.2.1:+5",
            "192.0.2.1: 5",
            "192.0.2.1:65536",
            "192.0.2.1:00000000000000000001",
            "192.0.2.1:2510\n192.0.2.2:5",
            "192.0.2.1:5/2",
            "192.0.2.1:5:2",
        ] {
            assert!(form.paste(bad).is_err(), "{bad}");
            assert_eq!(form.query_address()?.to_string(), "192.0.2.1:1");
            assert_eq!((form.focus, form.caret), (PORT, Some(0)));
            let guest = form.options(&opts)?;
            assert_eq!(guest.turns, Some(175));
            assert!(matches!(guest.settings, Source::Preview { bots: 8 }));
        }
        for text in ["192.0.2.1:1", "198.51.100.7:2510", "[::1]:2510"] {
            form.config.adopt(4, 1, 1 << 3, 1 << 2, 175);
            form.paste(text)?;
            let guest = form.options(&opts)?;
            assert!(matches!(guest.mode, Mode::Join(a) if a == text));
            assert_eq!((guest.slot, guest.host_slot), (Some(2), Some(1)));
            assert!(guest.auto && guest.bots.is_empty());
            assert!(form.config.roster.is_none());
            assert!(matches!(guest.settings, Source::Manual));
            assert_eq!(guest.turns, opts.turns);
        }
        Ok(())
    }

    #[test]
    fn clipboard_follows_bot_draft_local_roster_and_restored_guest_rules() -> Result<()> {
        let mut opts = setup()?;
        opts.bots = vec![2];
        let mut form = Network::new(&opts);
        let text = form.invite()?;
        assert_eq!(form.clipboard(KeyCode::KeyV), None);
        assert!(form.paste(&text).is_err());
        form.edit_bots(&mut opts, bots::Edit::Open)?;
        form.edit_bots(&mut opts, bots::Edit::Reset)?;
        assert!(form.invite().is_err());
        assert!(form.paste(&text).is_err());
        assert_eq!(form.clipboard(KeyCode::KeyC), None);
        form.edit_bots(&mut opts, bots::Edit::Accept)?;
        form.paste(&text)?;
        assert!(form.query_address().is_ok());
        for recovery in [true, false] {
            opts.recover = recovery.then(|| "last.state".into());
            opts.load = (!recovery).then(|| "saved.bin".into());
            let mut restored = Network::new(&opts);
            restored.paste(&text)?;
            assert_eq!(restored.query_address().is_ok(), !recovery);
            let guest = restored.options(&opts)?;
            assert!(matches!(guest.mode, Mode::Join(_)));
            assert_eq!(guest.load, opts.load);
            assert_eq!(guest.recover, opts.recover);
        }
        Ok(())
    }

    #[test]
    fn invite_clicks_match_modified_shortcuts_and_scale_with_the_form() -> Result<()> {
        let opts = setup()?;
        for (w, h) in [(1200, 740), (800, 1200), (3100, 1350)] {
            let mut form = Network::new(&opts);
            let mut c = Canvas::new(w, h);
            let point = |c: &Canvas, x, y| {
                [
                    (x + (c.w - 1200.) / 2.) * c.scale,
                    (y + (c.h - 740.) / 2.) * c.scale,
                ]
            };
            for host in [true, false] {
                form.draw(&mut c, &opts, 42, 0, None, None);
                assert!(
                    c.vertices
                        .iter()
                        .all(|v| v.pos.iter().all(|p| p.abs() <= 1.001))
                );
                for (y, key, input) in [
                    (34., KeyCode::KeyC, host.then_some(Input::Copy)),
                    (78., KeyCode::KeyV, Some(Input::Paste)),
                ] {
                    assert_eq!(form.key(key), None);
                    assert_eq!(form.clipboard(key), input);
                    assert_eq!(form.click(&c, point(&c, 1085., y)), input);
                    assert_eq!(form.click(&c, point(&c, 1000., y)), None);
                }
                form.paste("192.0.2.1:2510")?;
            }
        }
        Ok(())
    }
}
