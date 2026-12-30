//! Rebuild a fresh installed match from the guest's own map and PAR files.
//! These tests exercise the form without opening a socket or output file.
use super::{KeyCode, Map, Mode, Options, Picker, Setup, terrain_id};
use crate::Result;
use KeyCode::{ArrowDown, ArrowRight, Digit1, Digit4, Digit6, Digit7, KeyN};
use moon2510::peer::{HostSettings, SkirmishMap};
use moon2510::session::checksum;

fn setup(args: &[&str]) -> Result<Setup> {
    Setup::new(crate::options::parse(
        "skirmish".into(),
        args.iter().copied().map(String::from),
    )?)
}

fn edit(menu: &mut Setup, keys: &[KeyCode]) {
    for &key in keys {
        let action = menu.key(key).unwrap_or_else(|| panic!("unhandled {key:?}"));
        assert!(menu.apply(action).is_none());
    }
}

fn guest_options(menu: &Setup, dir: &str, name: &str) -> Result<Options> {
    let opts = menu.network.as_ref().unwrap().options(&menu.opts)?;
    assert!(matches!(&opts.mode, Mode::Join(addr) if addr == "127.0.0.1:7461"));
    assert!(matches!(&opts.map, Map::Mission(path, map) if path == dir && map == name));
    assert!(opts.builders && opts.trace && opts.bots.is_empty());
    assert_eq!(opts.record.as_deref(), Some("local.rec"));
    assert_eq!(opts.save.as_deref(), Some("local.save"));
    assert_eq!(opts.autosave, Some("local.resume".into()));
    Ok(opts)
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_guest_adopts_only_a_verified_builder_opening() -> Result<()> {
    let dir = std::env::var("MOON_WD")?;
    let browser = setup(&["--builders", "--browse", &dir, "--players", "4"])?;
    let Map::Mission(_, name) = &browser.opts.map else {
        panic!("expected an installed skirmish map");
    };
    let [hull, gun] = browser.designs.first().expect("alternative ED product");
    let mut host = setup(&[
        "--mission",
        &dir,
        name,
        "--builders",
        "--teams",
        "4,8,4,8",
        "--bots",
        "1,3",
        "--seed",
        "812",
        "--turns",
        "137",
        "--fog",
        "--factory-design",
        hull,
        gun,
    ])?;
    // Host on P2. P1 and P3 are bots, leaving only P0 for this guest.
    edit(
        &mut host,
        &[KeyN, ArrowDown, ArrowDown, ArrowDown, ArrowRight],
    );
    let opts = host.network.as_ref().unwrap().options(&host.opts)?;
    assert!(matches!(opts.mode, Mode::Host(_)));
    assert_eq!(opts.host_slot, Some(2));
    let expected = host.game.save();
    // The peer handshake uses the checksum at the end of the save.
    let (body, trailer) = expected.split_last_chunk::<8>().unwrap();
    let mut settings = HostSettings {
        map: SkirmishMap::Builders,
        seed: opts.seed.unwrap(),
        turns: opts.turns.unwrap(),
        count: opts.players.unwrap(),
        host: opts.host_slot.unwrap(),
        bots: 0b1010,
        open: 0b0001,
        teams: opts.teams,
        fog: opts.fog,
        design: host.game.world().factory_design(),
        terrain: terrain_id(host.game.world().land()),
        checksum: checksum(body),
    };
    assert_eq!(settings.checksum, u64::from_le_bytes(*trailer));
    assert!(settings.design.is_some());

    let mut guest = setup(&[
        "--mission",
        &dir,
        name,
        "--builders",
        "--players",
        "2",
        "--seed",
        "711",
        "--turns",
        "29",
        "--trace",
        "--record",
        "local.rec",
        "--save",
        "local.save",
        "--autosave",
        "local.resume",
    ])?;
    edit(
        &mut guest,
        &[
            KeyN, ArrowRight, ArrowDown, ArrowDown, Digit7, Digit4, Digit6, Digit1,
        ],
    );
    let original = guest.game.save();
    let unchanged = |guest: &Setup| -> Result<()> {
        let opts = guest_options(guest, &dir, name)?;
        assert_eq!((opts.host_slot, opts.slot), (Some(0), Some(1)));
        assert_eq!(opts.players, Some(2));
        assert_eq!((opts.seed, opts.turns), (Some(711), Some(29)));
        assert!(opts.teams.is_none() && !opts.fog && opts.factory_design.is_none());
        assert_eq!(guest.terrain, host.terrain);
        assert_eq!(guest.game.save(), original);
        Ok(())
    };
    unchanged(&guest)?;
    settings.terrain ^= 1;
    assert!(guest.adopt_settings(&settings).is_err());
    unchanged(&guest)?;
    settings.terrain ^= 1;
    settings.checksum ^= 1;
    assert!(guest.adopt_settings(&settings).is_err());
    unchanged(&guest)?;
    settings.checksum ^= 1;
    // The terrain still matches, but the host's checksum commits to a
    // non-default product. Omitting its IDs must not silently fall back.
    let design = settings.design.take();
    assert!(guest.adopt_settings(&settings).is_err());
    unchanged(&guest)?;
    settings.design = design;

    guest.adopt_settings(&settings)?;
    let opts = guest_options(&guest, &dir, name)?;
    assert_eq!((opts.host_slot, opts.slot), (Some(2), Some(0)));
    assert_eq!(opts.players, Some(4));
    assert_eq!(opts.teams.as_deref(), Some(&[4, 8, 4, 8][..]));
    assert_eq!((opts.seed, opts.turns), (Some(812), Some(137)));
    assert!(opts.fog && guest.game.world().fog_enabled());
    assert_eq!(opts.factory_design, Some([hull.clone(), gun.clone()]));
    assert_eq!(guest.game.world().factory_design(), settings.design);
    assert_eq!(guest.game.save(), expected);
    assert_eq!(guest.launch_data()?.unwrap().game().save(), expected);
    Ok(())
}
