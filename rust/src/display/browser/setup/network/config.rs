//! Convert a skirmish preview into the same options as a direct host or join.
use crate::Result;
use crate::display::browser::shareable;
use crate::options::{Mode, Options};
use std::net::{IpAddr, SocketAddr};

// Remote seats are a snapshot for this endpoint, never local bot orders.
pub(super) struct Roster {
    pub(super) count: u8,
    pub(super) bots: Vec<u8>,
    pub(super) open: Vec<u8>,
    pub(super) turns: u32,
}

pub(super) struct Config {
    pub(super) hosting: bool,
    pub(super) address: String,
    pub(super) port: String,
    pub(super) slot: u8,
    pub(super) host_slot: u8,
    pub(super) auto: bool,
    pub(super) roster: Option<Roster>,
    pub(super) local_bots: bool,
    pub(super) recovery: bool,
    peer_slots: Vec<u8>,
}

impl Config {
    pub(super) fn new(opts: &Options) -> Self {
        let peer_slots: Vec<_> = (0..opts.players.unwrap_or(2))
            .filter(|slot| !opts.bots.contains(slot))
            .collect();
        Self {
            hosting: true,
            address: "127.0.0.1".into(),
            port: "2510".into(),
            slot: peer_slots.get(1).copied().unwrap_or(1),
            host_slot: peer_slots.first().copied().unwrap_or(0),
            auto: matches!(opts.mode, Mode::Demo),
            roster: None,
            local_bots: !opts.bots.is_empty(),
            recovery: opts.recover.is_some(),
            peer_slots,
        }
    }

    // Update only the roster: the address, port, control mode and host
    // slot are still valid after assigning a guest to the host.
    pub(super) fn assign_bots(&mut self, opts: &mut Options, ids: &[u8]) -> Result<()> {
        let count = opts.players.unwrap_or(2);
        if ids.contains(&self.host_slot) {
            return Err("The host cannot occupy a bot slot.".into());
        }
        if ids.iter().any(|&id| id >= count) {
            return Err("Bot outside this roster. Press R to clear.".into());
        }
        let peers: Vec<_> = (0..count).filter(|id| !ids.contains(id)).collect();
        if peers.len() < 2 {
            return Err("Leave at least one guest slot open.".into());
        }
        if !peers.contains(&self.slot) || self.slot == self.host_slot {
            self.slot = *peers
                .iter()
                .find(|&&id| id != self.host_slot)
                .expect("guest slot");
        }
        opts.bots = ids.to_vec();
        opts.bots.sort_unstable();
        self.local_bots = !opts.bots.is_empty();
        self.peer_slots = peers;
        Ok(())
    }

    pub(super) fn toggle_role(&mut self) {
        self.roster = None;
        self.hosting = !self.hosting;
    }

    pub(super) fn can_fetch(&self) -> bool {
        !self.hosting && !self.recovery && !self.local_bots
    }

    // A successful fetch always has an open seat. Returning from play
    // expires availability until the next fetch or a manual endpoint edit.
    pub(super) fn needs_refresh(&self) -> bool {
        self.roster.as_ref().is_some_and(|r| r.open.is_empty())
    }

    pub(super) fn adopt(&mut self, count: u8, host: u8, bots: u16, open: u16, turns: u32) {
        // The picker validated the host's settings before replacing its preview.
        self.peer_slots = (0..count).collect();
        self.host_slot = host;
        let slots = |mask: u16| {
            (0..count)
                .filter(|&id| mask & (1 << id) != 0)
                .collect::<Vec<_>>()
        };
        let open = slots(open);
        if !open.contains(&self.slot)
            && let Some(&first) = open.first()
        {
            self.slot = first;
        }
        self.roster = Some(Roster {
            count,
            bots: slots(bots),
            open,
            turns,
        });
    }

    pub(super) fn rotate_slot(&mut self, host: bool, next: bool) {
        if host {
            self.roster = None;
        }
        let slots = self.roster.as_ref().map_or(&self.peer_slots, |r| &r.open);
        let count = slots.len();
        if count < 2 {
            return;
        }
        let step = if next { 1 } else { count - 1 };
        let current = if host { self.host_slot } else { self.slot };
        let Some(index) = slots.iter().position(|&id| id == current) else {
            return;
        };
        let candidate = (index + step) % count;
        if host {
            let new_host = slots[candidate];
            if new_host == self.slot {
                self.slot = self.host_slot;
            }
            self.host_slot = new_host;
        } else {
            self.slot = slots[candidate];
            if self.slot == self.host_slot {
                self.slot = slots[(candidate + step) % count];
            }
        }
    }

    pub(super) fn endpoint(&self) -> Result<SocketAddr> {
        Self::parse_endpoint(&self.address, &self.port, self.hosting)
    }

    pub(super) fn parse_endpoint(address: &str, port: &str, hosting: bool) -> Result<SocketAddr> {
        let address = address
            .parse::<IpAddr>()
            .map_err(|_| "Enter a numeric IPv4 or IPv6 address without brackets or a scope.")?;
        let port = port
            .parse::<u16>()
            .ok()
            .filter(|&number| number != 0 && port.bytes().all(|b| b.is_ascii_digit()))
            .ok_or("Port must be 1 to 65535")?;
        let endpoint = SocketAddr::new(address, port);
        // Only native wildcards can bind all local interfaces. A mapped
        // IPv4 wildcard is never a usable host or guest address.
        if shareable(endpoint) || hosting && address.is_unspecified() {
            Ok(endpoint)
        } else {
            Err("Choose a unicast IPv4 or IPv6 address.".into())
        }
    }

    pub(super) fn options(&self, opts: &Options) -> Result<Options> {
        let endpoint = self.endpoint()?.to_string();
        let players = opts.players.unwrap_or(2);
        if !(2..=16).contains(&players) {
            return Err("Choose 2 to 16 players".into());
        }
        if !self.hosting && !opts.bots.is_empty() {
            return Err("Only the host assigns bots. Launch without --bots to join.".into());
        }
        for (i, &id) in opts.bots.iter().enumerate() {
            if id >= players || opts.bots[..i].contains(&id) {
                return Err(format!("Invalid bot slot P{id} for {players} players").into());
            }
            if id == self.host_slot {
                return Err(format!("Host slot P{id} is assigned to a bot").into());
            }
        }
        if opts.bots.len() > usize::from(players - 2) {
            return Err("Leave at least one guest slot free in addition to the host".into());
        }
        if self.host_slot >= players {
            return Err("Choose a valid host slot".into());
        }
        if !self.hosting && (self.slot == self.host_slot || self.slot >= players) {
            return Err("Choose a free guest slot".into());
        }
        if self
            .roster
            .as_ref()
            .is_some_and(|r| !r.open.contains(&self.slot))
        {
            return Err("That guest slot is unavailable. Press F to refresh.".into());
        }
        let mut game = opts.clone();
        game.mode = if self.hosting {
            Mode::Host(endpoint)
        } else {
            Mode::Join(endpoint)
        };
        game.slot = (!self.hosting).then_some(self.slot);
        game.host_slot = Some(self.host_slot);
        // A remote limit belongs only to the current guest connection.
        if let Some(roster) = &self.roster {
            game.turns = Some(roster.turns);
            let bots = roster
                .bots
                .iter()
                .fold(0u16, |mask, &slot| mask | (1 << slot));
            game.settings = crate::host_settings::Source::Preview { bots };
        }
        game.auto = self.auto;
        game.setup = false;
        game.window = true;
        if game.recover.is_some() || game.load.is_some() {
            // Restored settings describe the roster for this form only.
            // The checkpoint supplies them again at connection time.
            game.players = None;
            game.teams = None;
            game.fog = false;
            game.seed = None;
        }
        Ok(game)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::options::{Map, parse};

    fn cli(command: &str) -> Options {
        let mut args = command.split_whitespace().map(String::from);
        parse(args.next().unwrap(), args).unwrap()
    }

    #[test]
    fn host_and_guest_skip_bot_slots_in_both_directions() -> Result<()> {
        let setup = cli("skirmish --players 6 --bots 0,2,5");
        let mut config = Config::new(&setup);
        assert_eq!((config.host_slot, config.slot), (1, 3));
        config.rotate_slot(true, false);
        assert_eq!(config.host_slot, 4);
        config.rotate_slot(true, true);
        config.rotate_slot(true, true);
        assert_eq!((config.host_slot, config.slot), (3, 1));
        let game = config.options(&setup)?;
        assert!(matches!(game.mode, Mode::Host(_)));
        assert_eq!(game.host_slot, Some(3));
        assert_eq!(game.bots, [0, 2, 5]);
        config.toggle_role();
        assert!(config.options(&setup).is_err());
        config.rotate_slot(false, true);
        assert_eq!(config.slot, 4);
        config.toggle_role();
        assert_eq!(config.options(&setup)?.bots, game.bots);
        Ok(())
    }

    #[test]
    fn bot_roster_needs_distinct_valid_slots_and_two_peers() {
        let mut setup = cli("skirmish --players 4 --bots 1,3");
        let mut config = Config::new(&setup);
        config.host_slot = 3;
        assert!(config.options(&setup).is_err());
        for bots in [vec![4], vec![2, 2], vec![1, 2, 3], vec![0, 1, 2, 3]] {
            setup.bots = bots;
            let mut config = Config::new(&setup);
            config.rotate_slot(true, false);
            assert!(config.options(&setup).is_err());
        }
    }

    #[test]
    fn host_and_guest_match_direct_window_commands() -> Result<()> {
        let flags = "--arena --teams 15,1,15,3 --fog --seed 12 --turns 99 --record game.rec --save game.sav --autosave game.state --trace";
        let setup = cli(&format!("skirmish {flags}"));
        let mut config = Config::new(&setup);
        let host = config.options(&setup)?;
        config.toggle_role();
        config.rotate_slot(true, true);
        config.rotate_slot(false, false);
        config.auto = true;
        let guest = config.options(&setup)?;
        for (actual, command) in [
            (host, "host 127.0.0.1:2510 --host-slot 0"),
            (guest, "join 127.0.0.1:2510 --host-slot 1 --slot 3 --auto"),
        ] {
            let expected = cli(&format!("{command} --window {flags}"));
            match (&actual.mode, &expected.mode) {
                (Mode::Host(a), Mode::Host(b)) | (Mode::Join(a), Mode::Join(b)) => assert_eq!(a, b),
                _ => panic!("wrong network role"),
            }
            assert!(actual.window && !actual.setup && matches!(actual.map, Map::Arena));
            assert_eq!(actual.slot, expected.slot);
            assert_eq!(actual.host_slot, expected.host_slot);
            assert_eq!(actual.auto, expected.auto);
            assert_eq!(actual.players, expected.players);
            assert_eq!(actual.teams, expected.teams);
            assert_eq!(actual.seed, expected.seed);
            assert_eq!(actual.turns, expected.turns);
            assert_eq!(actual.record, expected.record);
            assert_eq!(actual.save, expected.save);
            assert_eq!(actual.autosave, expected.autosave);
            assert!(actual.trace && actual.fog && !actual.builders);
        }
        assert!(setup.setup && matches!(setup.mode, Mode::Play));
        Ok(())
    }

    #[test]
    fn recovery_uses_the_restored_roster_for_slots_without_launch_overrides() -> Result<()> {
        restored_roster("--recover last.state")
    }

    #[test]
    fn load_uses_the_restored_roster_for_slots_without_launch_overrides() -> Result<()> {
        restored_roster("--load game.sav")
    }

    fn restored_roster(source: &str) -> Result<()> {
        let flags = format!("--arena --turns 75 {source} --autosave next.state");
        let mut setup = cli(&format!("skirmish {flags}"));
        setup.players = Some(4);
        setup.teams = Some(vec![15, 3, 15, 3]);
        setup.fog = true;
        // Even a stale local preview seed must never override a checkpoint.
        setup.seed = Some(2510);
        let mut config = Config::new(&setup);
        config.rotate_slot(true, false);
        let host = config.options(&setup)?;
        config.toggle_role();
        config.rotate_slot(false, true);
        let guest = config.options(&setup)?;
        for (actual, command) in [
            (host, "host 127.0.0.1:2510 --host-slot 3"),
            (guest, "join 127.0.0.1:2510 --host-slot 3 --slot 2"),
        ] {
            let expected = cli(&format!("{command} --window {flags}"));
            assert_eq!(actual.host_slot, expected.host_slot);
            assert_eq!(actual.slot, expected.slot);
            assert_eq!(actual.recover, expected.recover);
            assert_eq!(actual.load, expected.load);
            assert_eq!(actual.autosave, expected.autosave);
            assert_eq!(actual.turns, expected.turns);
            assert_eq!(actual.players, expected.players);
            assert_eq!(actual.teams, expected.teams);
            assert_eq!(actual.fog, expected.fog);
            assert_eq!(actual.seed, expected.seed);
            assert!(!actual.setup && actual.window && matches!(actual.map, Map::Arena));
        }
        assert_eq!(setup.players, Some(4));
        assert_eq!(setup.teams, Some(vec![15, 3, 15, 3]));
        assert!(setup.fog);
        Ok(())
    }

    #[test]
    fn demo_control_and_slots_survive_role_changes() -> Result<()> {
        let mut setup = cli("skirmish --builders --players 2");
        setup.mode = Mode::Demo;
        let mut config = Config::new(&setup);
        config.rotate_slot(true, false);
        config.toggle_role();
        config.rotate_slot(false, true);
        let guest = config.options(&setup)?;
        assert!(guest.auto && guest.builders && matches!(guest.map, Map::Flat));
        assert_eq!((guest.host_slot, guest.slot), (Some(1), Some(0)));
        config.toggle_role();
        assert_eq!((config.host_slot, config.slot), (1, 0));
        assert_eq!(config.options(&setup)?.slot, None);
        Ok(())
    }

    #[test]
    fn slots_wrap_in_both_directions_without_collisions() {
        for count in 2u8..=16 {
            let setup = cli(&format!("skirmish --players {count}"));
            for next in [false, true] {
                let mut config = Config::new(&setup);
                for i in 0..count {
                    let host = if next { i } else { (count - i) % count };
                    assert_eq!(config.host_slot, host);
                    let start = config.slot;
                    let mut seen = vec![false; usize::from(count)];
                    seen[usize::from(host)] = true;
                    for _ in 1..count {
                        let used = &mut seen[usize::from(config.slot)];
                        assert!(!*used);
                        *used = true;
                        config.rotate_slot(false, next);
                    }
                    assert_eq!(config.slot, start);
                    config.rotate_slot(true, next);
                }
                assert_eq!(config.host_slot, 0);
            }
        }
    }

    #[test]
    fn only_hosts_can_use_an_unspecified_address() -> Result<()> {
        let setup = cli("skirmish --players 2");
        let mut config = Config::new(&setup);
        for invalid in ["", "localhost", "[::1]", "1.2.3", "256.0.0.1", "1.2.3.4:5"] {
            config.address = invalid.into();
            assert!(config.options(&setup).is_err());
        }
        config.address = "0.0.0.0".into();
        config.port = "1".into();
        assert!(matches!(config.options(&setup)?.mode, Mode::Host(a) if a == "0.0.0.0:1"));
        config.toggle_role();
        assert!(config.options(&setup).is_err());
        config.address = "192.0.2.8".into();
        config.port = "65535".into();
        assert!(matches!(config.options(&setup)?.mode, Mode::Join(a) if a == "192.0.2.8:65535"));
        for invalid in ["", "0", "+5", "-1", "2a", "65536"] {
            config.port = invalid.into();
            assert!(config.options(&setup).is_err());
        }
        Ok(())
    }

    #[test]
    fn manual_ipv6_is_bare_in_the_form_and_bracketed_in_host_and_guest_options() -> Result<()> {
        let setup = cli("skirmish --players 2");
        let mut config = Config::new(&setup);
        config.address = "::".into();
        config.port = "02510".into();
        assert!(matches!(config.options(&setup)?.mode, Mode::Host(a) if a == "[::]:2510"));
        config.port = "0".into();
        assert!(config.options(&setup).is_err());
        config.port = "02510".into();
        config.address = "2001:DB8::1".into();
        assert!(matches!(config.options(&setup)?.mode, Mode::Host(a) if a == "[2001:db8::1]:2510"));
        config.toggle_role();
        assert!(matches!(config.options(&setup)?.mode, Mode::Join(a) if a == "[2001:db8::1]:2510"));
        config.address = "::1".into();
        assert!(matches!(config.options(&setup)?.mode, Mode::Join(a) if a == "[::1]:2510"));
        config.address = "::".into();
        assert!(config.options(&setup).is_err());
        Ok(())
    }

    #[test]
    fn manual_endpoints_reject_scopes_and_non_unicast_destinations_for_both_roles() {
        for address in [
            "[::1]:2510",
            "fe80::1%0",
            "fe80::1%en0",
            "2001:db8:::2",
            "224.0.0.1",
            "255.255.255.255",
            "ff02::1",
            "::ffff:0.0.0.0",
            "::ffff:e000:1",
            "::ffff:255.255.255.255",
        ] {
            for hosting in [true, false] {
                assert!(
                    Config::parse_endpoint(address, "2510", hosting).is_err(),
                    "{address}"
                );
            }
        }
    }
}
