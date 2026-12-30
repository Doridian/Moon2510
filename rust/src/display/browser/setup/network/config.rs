//! Convert a skirmish preview into the same options as a direct host or join.
use crate::Result;
use crate::options::{Mode, Options};
use std::net::Ipv4Addr;

pub(super) struct Config {
    pub(super) hosting: bool,
    pub(super) address: String,
    pub(super) port: String,
    pub(super) slot: u8,
    pub(super) host_slot: u8,
    pub(super) auto: bool,
    pub(super) players: u8,
}

impl Config {
    pub(super) fn new(opts: &Options) -> Self {
        Self {
            hosting: true,
            address: "127.0.0.1".into(),
            port: "2510".into(),
            slot: 1,
            host_slot: 0,
            auto: matches!(opts.mode, Mode::Demo),
            players: opts.players.unwrap_or(2),
        }
    }

    pub(super) fn toggle_role(&mut self) {
        self.hosting = !self.hosting;
    }

    pub(super) fn rotate_slot(&mut self, host: bool, next: bool) {
        let step = if next { 1 } else { self.players - 1 };
        let rotate = |slot| (slot + step) % self.players;
        if host {
            let new_host = rotate(self.host_slot);
            if new_host == self.slot {
                self.slot = self.host_slot;
            }
            self.host_slot = new_host;
        } else {
            self.slot = rotate(self.slot);
            if self.slot == self.host_slot {
                self.slot = rotate(self.slot);
            }
        }
    }

    pub(super) fn options(&self, opts: &Options) -> Result<Options> {
        let address = self
            .address
            .parse::<Ipv4Addr>()
            .map_err(|_| "Enter an IPv4 address")?;
        if !self.hosting && address.is_unspecified() {
            return Err("Enter the host's IPv4 address".into());
        }
        let port = self
            .port
            .parse::<u16>()
            .ok()
            .filter(|&port| port != 0 && self.port.bytes().all(|b| b.is_ascii_digit()))
            .ok_or("Port must be 1 to 65535")?;
        let players = opts.players.unwrap_or(2);
        if self.host_slot >= players {
            return Err("Choose a valid host slot".into());
        }
        if !self.hosting && (self.slot == self.host_slot || self.slot >= players) {
            return Err("Choose a free guest slot".into());
        }
        let endpoint = format!("{address}:{port}");
        let mut game = opts.clone();
        game.mode = if self.hosting {
            Mode::Host(endpoint)
        } else {
            Mode::Join(endpoint)
        };
        game.slot = (!self.hosting).then_some(self.slot);
        game.host_slot = Some(self.host_slot);
        game.auto = self.auto;
        game.setup = false;
        game.window = true;
        if game.recover.is_some() {
            // Restored settings describe the roster for this form only.
            // The recovery file supplies them again at connection time.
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
        let flags = "--arena --turns 75 --recover last.state --autosave next.state";
        let mut setup = cli(&format!("skirmish {flags}"));
        setup.players = Some(4);
        setup.teams = Some(vec![15, 3, 15, 3]);
        setup.fog = true;
        // Even a stale local preview seed must never override a recovery.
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
        for invalid in ["", "localhost", "::1", "1.2.3", "256.0.0.1", "1.2.3.4:5"] {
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
}
