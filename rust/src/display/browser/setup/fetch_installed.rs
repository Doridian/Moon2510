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
        "--factory-slots",
        "0,2",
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
        saved_tick: None,
        turns: opts.turns.unwrap(),
        count: opts.players.unwrap(),
        host: opts.host_slot.unwrap(),
        bots: 0b1010,
        open: 0b0001,
        teams: opts.teams,
        fog: opts.fog,
        design: host.game.world().factory_design(),
        factory_slots: host.game.world().factory_slots(),
        funds: 20_000,
        terrain: terrain_id(host.game.world().land()),
        checksum: checksum(body),
    };
    assert_eq!(settings.checksum, u64::from_le_bytes(*trailer));
    assert!(settings.design.is_some());
    assert_eq!(settings.factory_slots, 0b0101);
    assert_eq!(opts.factory_slots, settings.factory_slots);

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
        assert_eq!(opts.factory_slots, 0);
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
    // A valid product assigned to the opposite side is still a different game.
    settings.factory_slots = 0b1010;
    assert!(guest.adopt_settings(&settings).is_err());
    unchanged(&guest)?;
    settings.factory_slots = 0b0101;

    guest.adopt_settings(&settings)?;
    let opts = guest_options(&guest, &dir, name)?;
    assert_eq!((opts.host_slot, opts.slot), (Some(2), Some(0)));
    assert_eq!(opts.players, Some(4));
    assert_eq!(opts.teams.as_deref(), Some(&[4, 8, 4, 8][..]));
    assert_eq!((opts.seed, opts.turns), (Some(812), Some(137)));
    assert!(opts.fog && guest.game.world().fog_enabled());
    assert_eq!(opts.factory_design, Some([hull.clone(), gun.clone()]));
    assert_eq!(guest.game.world().factory_design(), settings.design);
    assert_eq!(opts.factory_slots, settings.factory_slots);
    assert_eq!(guest.game.world().factory_slots(), settings.factory_slots);
    assert_eq!(guest.game.save(), expected);
    assert_eq!(guest.launch_data()?.unwrap().game().save(), expected);
    Ok(())
}

fn mission<'a>(opts: &'a Options, dir: &str) -> &'a str {
    let Map::Mission(path, member) = &opts.map else {
        panic!("expected a locally selected mission");
    };
    assert_eq!(path, dir);
    assert!(!opts.builders);
    member
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_aegean_route_warning_tracks_the_roster_and_allows_launch() -> Result<()> {
    use super::{Action, Canvas, GOLD, NO_LAND_ROUTE};
    let dir = std::env::var("MOON_WD")?;
    let mut menu = setup(&["--mission", &dir, "aegeansea", "--placements", &dir])?;
    let shows_advice = |menu: &Setup, top: f32| {
        let mut canvas = Canvas::new(1200, 740);
        menu.draw(&mut canvas);
        let mut expected = Canvas::new(1200, 740);
        expected.text(40., top, NO_LAND_ROUTE, 1.35, GOLD);
        canvas.vertices.windows(expected.vertices.len()).any(|row| {
            row.iter()
                .zip(&expected.vertices)
                .all(|(a, b)| a.pos == b.pos && a.color == b.color)
        })
    };
    assert_eq!(menu.opts.players, Some(2));
    assert!(shows_advice(&menu, 565.));
    assert_eq!(menu.key(KeyCode::KeyR), None);
    let opening = menu.game.save();
    menu.apply(Action::Network);
    assert!(shows_advice(&menu, 546.));
    menu.apply(Action::Edit(super::network::Input::Back));
    let launched = menu.apply(Action::Start).expect("advisory allows launch");
    assert_eq!(launched.state.game.save(), opening);

    menu.change(1, true)?;
    menu.change(1, true)?;
    assert_eq!(menu.opts.players, Some(4));
    assert_eq!(menu.placement_advice, None);
    assert!(!shows_advice(&menu, 565.));
    assert!(menu.apply(Action::Start).is_some());
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_find_another_map_keeps_the_roster_and_requires_a_separate_launch() -> Result<()> {
    use super::{Action, Canvas, FIND_MAP};
    let dir = std::env::var("MOON_WD")?;
    let mut menu = setup(&[
        "--browse",
        &dir,
        "--placements",
        &dir,
        "--teams",
        "9,4",
        "--seed",
        "712",
        "--fog",
    ])?;
    let before = menu.preview_save();
    assert!(menu.placement_advice.is_some());
    let key = menu.key(KeyCode::KeyR).expect("map search");
    assert_eq!(key, Action::Alternative);
    for (width, height) in [(600, 370), (1200, 740), (1920, 1080), (900, 1200)] {
        let mut c = Canvas::new(width, height);
        menu.draw(&mut c);
        let [x, y, w, h] = FIND_MAP;
        let at = [
            (x + w * 0.5 + (c.w - 1200.) * 0.5) * c.scale,
            (y + h * 0.5 + (c.h - 740.) * 0.5) * c.scale,
        ];
        assert_eq!(menu.click(&c, at), Some(key));
    }
    assert!(menu.apply(key).is_none());
    assert_eq!(menu.error, None);
    assert!(!menu.game.finished() && menu.placement_advice.is_none());
    assert_eq!(menu.key(KeyCode::KeyR), None);
    assert_eq!(menu.opts.teams, Some(vec![9, 4]));
    assert_eq!(menu.opts.seed, Some(712));
    assert!(menu.game.world().fog_enabled());
    let after = menu.preview_save();
    assert_ne!(before, after);
    assert!(menu.apply(key).is_none());
    assert_eq!(after, menu.preview_save());
    assert!(menu.network.is_none() && menu.waiting.is_none());
    let launched = menu.apply(Action::Start).expect("manual launch");
    assert_eq!(after, launched.state.game.save());
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_placement_setup_counts_usable_owners_and_verifies_mare_nectaris() -> Result<()> {
    let dir = std::env::var("MOON_WD")?;
    // Karthago has six start markers, but only five deployable owners.
    let mut single = setup(&["--mission", &dir, "x_karthago", "--placements", &dir])?;
    assert_eq!(single.catalog.capacity(), 5);
    single.change(1, false)?;
    assert_eq!(single.opts.players, Some(5));
    single.change(1, true)?;
    assert_eq!(single.opts.players, Some(2));

    let name = "marenectaris";
    // Keep the earlier roster ahead of the added grid sites so its
    // IDs and opening bearings stay stable.
    let mut preview = setup(&[
        "--mission",
        &dir,
        name,
        "--placements",
        &dir,
        "--players",
        "2",
    ])?;
    for (players, count) in [(2, 16), (3, 21), (4, 29), (5, 43)] {
        if players != 2 {
            preview.change(1, true)?;
        }
        assert_eq!(preview.opts.players, Some(players));
        assert_eq!(preview.game.world().units().count(), count);
    }
    let mut roster = preview.game.world().units();
    assert!(
        roster
            .by_ref()
            .take(29)
            .all(|u| u.lc_kind().is_none() && u.grid_kind().is_none())
    );
    let mut solar = 0;
    let mut ucs_owners = std::collections::BTreeSet::new();
    for site in roster {
        if site.lc_kind().is_some() {
            assert_eq!(site.player().0, 4);
            solar += 1;
        } else {
            assert!(!site.grid_kind().unwrap().ed());
            ucs_owners.insert(site.player().0);
        }
    }
    assert_eq!(solar, 8);
    assert!(ucs_owners.into_iter().eq([0, 1, 3]));
    let host = setup(&[
        "--mission",
        &dir,
        name,
        "--placements",
        &dir,
        "--teams",
        "4,8,4,8,4",
        "--seed",
        "712",
        "--turns",
        "137",
        "--fog",
    ])?;
    assert!(host.value(0).ends_with(" / Placements"));
    let expected = host.game.save();
    assert_eq!(host.game.world().units().count(), 43);
    assert_eq!(host.launch_data()?.unwrap().game().save(), expected);
    let settings = HostSettings {
        map: SkirmishMap::Placements,
        count: 5,
        host: 1,
        open: 0b11101,
        bots: 0,
        teams: host.opts.teams.clone(),
        seed: 712,
        saved_tick: None,
        turns: 137,
        fog: true,
        design: None,
        factory_slots: 0,
        funds: 0,
        terrain: host.terrain,
        checksum: u64::from_le_bytes(*expected.last_chunk::<8>().unwrap()),
    };
    assert!(settings.matches(&host.game));

    // A host cannot opt a local standard game into loading parameters.
    let mut standard = setup(&["--mission", &dir, name])?;
    edit(&mut standard, &[KeyN, ArrowRight]);
    let before = standard.game.save();
    assert!(
        standard
            .adopt_settings(&settings)
            .unwrap_err()
            .to_string()
            .contains("--placements")
    );
    assert!(standard.opts.placements.is_none());
    assert_eq!(standard.game.save(), before);

    let mut guest = setup(&[
        "--browse",
        &dir,
        "--placements",
        &dir,
        "--seed",
        "711",
        "--turns",
        "29",
    ])?;
    edit(&mut guest, &[KeyN, ArrowRight]);
    let original = guest.game.save();
    let original_map = guest.catalog.choices(2);
    for bad in [
        HostSettings {
            map: SkirmishMap::Mission,
            ..settings.clone()
        },
        HostSettings {
            map: SkirmishMap::Builders,
            ..settings.clone()
        },
        HostSettings {
            checksum: settings.checksum ^ 1,
            ..settings.clone()
        },
    ] {
        assert!(guest.adopt_settings(&bad).is_err());
        let opts = guest.network.as_ref().unwrap().options(&guest.opts)?;
        assert_eq!(opts.placements.as_ref(), Some(&dir));
        assert_eq!((opts.host_slot, opts.slot), (Some(0), Some(1)));
        assert_eq!((opts.seed, opts.turns), (Some(711), Some(29)));
        assert!(opts.teams.is_none() && !opts.fog && !opts.builders);
        assert_eq!(guest.catalog.choices(2), original_map);
        assert_eq!(guest.game.save(), original);
    }

    guest.adopt_settings(&settings)?;
    let opts = guest.network.as_ref().unwrap().options(&guest.opts)?;
    assert_eq!(opts.placements.as_ref(), Some(&dir));
    assert_eq!((opts.host_slot, opts.slot), (Some(1), Some(0)));
    assert_eq!((opts.seed, opts.turns), (Some(712), Some(137)));
    assert_eq!(opts.teams, host.opts.teams);
    assert_eq!(opts.players, Some(5));
    assert!(opts.fog && !opts.builders);
    assert!(
        mission(&opts, &dir)
            .to_ascii_lowercase()
            .ends_with("marenectaris.mis")
    );
    assert_eq!(guest.game.save(), expected);
    assert_eq!(guest.launch_data()?.unwrap().game().save(), expected);
    // A failed refresh also keeps the already verified roster and slots.
    let mut changed = settings.clone();
    changed.seed ^= 1;
    changed.open = 0b10000;
    assert!(guest.adopt_settings(&changed).is_err());
    let after = guest.network.as_ref().unwrap().options(&guest.opts)?;
    assert_eq!(
        (after.slot, after.host_slot, after.seed),
        (opts.slot, opts.host_slot, opts.seed)
    );
    assert_eq!(guest.game.save(), expected);
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn browse_guest_finds_another_installed_map_and_navigates_from_the_verified_match() -> Result<()> {
    let dir = std::env::var("MOON_WD")?;
    let mut guest = setup(&["--browse", &dir, "--seed", "711", "--turns", "29"])?;
    let original = guest.game.save();
    let original_map = mission(&guest.opts, &dir).to_owned();
    let original_terrain = guest.terrain;
    guest.change(0, true)?;
    let neighbor = mission(&guest.opts, &dir).to_owned();
    guest.change(0, false)?;
    assert_eq!(guest.game.save(), original);

    // Derive the host from the installed catalogue instead of relying on a
    // particular language, directory layout or map order.
    let mut host = setup(&[
        "--browse", &dir, "--teams", "15,3", "--seed", "712", "--turns", "137", "--fog",
    ])?;
    let first = mission(&host.opts, &dir).to_owned();
    while host.terrain == original_terrain || host.game.finished() {
        host.change(0, true)?;
        assert_ne!(mission(&host.opts, &dir), first, "need two playable maps");
    }
    let target = mission(&host.opts, &dir).to_owned();
    assert_ne!(target, original_map);
    let expected = host.game.save();
    let settings = HostSettings {
        map: SkirmishMap::Mission,
        count: 2,
        host: 1,
        open: 1,
        bots: 0,
        teams: host.opts.teams.clone(),
        seed: host.opts.seed.unwrap(),
        saved_tick: None,
        turns: host.opts.turns.unwrap(),
        fog: host.opts.fog,
        design: None,
        factory_slots: 0,
        funds: 0,
        terrain: host.terrain,
        checksum: u64::from_le_bytes(*expected.last_chunk::<8>().unwrap()),
    };
    assert!(settings.matches(&host.game));

    edit(&mut guest, &[KeyN, ArrowRight]);
    for bad in [
        HostSettings {
            terrain: settings.terrain ^ 1,
            ..settings.clone()
        },
        HostSettings {
            checksum: settings.checksum ^ 1,
            ..settings.clone()
        },
        HostSettings {
            map: SkirmishMap::Builders,
            ..settings.clone()
        },
    ] {
        assert!(guest.adopt_settings(&bad).is_err());
        let opts = guest.network.as_ref().unwrap().options(&guest.opts)?;
        assert_eq!(mission(&opts, &dir), original_map);
        assert_eq!((opts.host_slot, opts.slot), (Some(0), Some(1)));
        assert_eq!((opts.seed, opts.turns), (Some(711), Some(29)));
        assert!(opts.teams.is_none() && !opts.fog);
        assert_eq!(guest.terrain, original_terrain);
        assert_eq!(guest.game.save(), original);
    }
    // A rejected candidate must also leave the catalogue cursor unchanged.
    edit(&mut guest, &[KeyCode::Escape, ArrowRight]);
    assert_eq!(mission(&guest.opts, &dir), neighbor);
    edit(&mut guest, &[KeyCode::ArrowLeft, KeyN, ArrowRight]);
    assert_eq!(guest.game.save(), original);

    guest.adopt_settings(&settings)?;
    let opts = guest.network.as_ref().unwrap().options(&guest.opts)?;
    assert_eq!(mission(&opts, &dir), target);
    assert_eq!((opts.host_slot, opts.slot), (Some(1), Some(0)));
    assert_eq!((opts.seed, opts.turns), (Some(712), Some(137)));
    assert_eq!(guest.terrain, settings.terrain);
    assert_eq!(guest.game.save(), expected);
    assert_eq!(guest.launch_data()?.unwrap().game().save(), expected);
    assert!(guest.waiting.is_none());

    edit(&mut guest, &[KeyCode::Escape, ArrowRight]);
    host.change(0, true)?;
    assert_eq!(mission(&guest.opts, &dir), mission(&host.opts, &dir));
    assert_eq!(guest.game.save(), host.game.save());
    edit(&mut guest, &[KeyCode::ArrowLeft]);
    assert_eq!(mission(&guest.opts, &dir), target);
    assert_eq!(guest.game.save(), expected);
    Ok(())
}
