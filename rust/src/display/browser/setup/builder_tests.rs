//! Installed builder starts can move away from the mission markers to
//! keep the constructors on connected dry ground with access to ore.
use super::*;
use moon2510::skirmish::installed_builders;
use std::path::Path;

const SEED: u64 = 812;

fn options(mode: &str, map: &[&str]) -> Result<Options> {
    let seed = SEED.to_string();
    let flags = ["--players", "2", "--seed", &seed, "--teams", "4,8", "--fog"];
    crate::options::parse(
        mode.into(),
        std::iter::once("--builders")
            .chain(map.iter().copied())
            .chain(flags)
            .map(String::from),
    )
}

fn check_preview(menu: &Setup, dir: &str, member: &str, reference: &Session) -> Result<()> {
    let Map::Mission(path, name) = &menu.opts.map else {
        panic!("expected an installed builder map");
    };
    assert_eq!(path, dir);
    assert_eq!(name, member);
    assert!(menu.opts.builders);
    assert_eq!(menu.game.objective(), Objective::None);
    let world = menu.game.world();
    assert!(world.builder_skirmish() && world.fog_enabled());
    assert_eq!(world.units().count(), 2);
    for (actual, expected) in world.units().zip(reference.world().units()) {
        assert!(actual.is_builder());
        assert_eq!(actual.player(), expected.player());
        assert_eq!(actual.pos(), expected.pos(), "builder start on {member}");
        assert_eq!(world.credits(actual.player()), 20_000);
        assert!(world.mine_deposit(actual.pos()).is_some());
    }
    let direct = options("play", &["--mission", dir, member, "--window"])?;
    let game = crate::prepare(direct)?.state.game;
    assert!(
        menu.game.save() == game.save(),
        "preview differs for {member}"
    );
    Ok(())
}

fn cycle(menu: &mut Setup, forward: bool) {
    assert!(menu.apply(Action::Change(0, forward)).is_none());
    assert!(menu.error.is_none(), "{:?}", menu.error);
}

#[test]
#[ignore = "requires MOON_WD pointing to the installed WDFiles directory"]
fn installed_builder_maps_cycle_between_playable_sites_and_launch_the_preview() -> Result<()> {
    let dir = std::env::var("MOON_WD")?;
    let data = crate::Archive::open(Path::new(&dir))?;
    let params = data.parameters()?;
    let mut names: Vec<_> = data
        .missions()
        .filter(|name| !name.rsplit(['/', '\\']).next().unwrap().starts_with('!'))
        .collect();
    names.sort_by_cached_key(|name| name.to_ascii_lowercase());

    // Probe only the ends of the list. Site placement flood-fills the
    // terrain, so avoid starting every installed map just to test wrapping.
    let mut playable = names.into_iter().filter_map(|name| {
        let (mission, land) = data.mission(name).unwrap();
        match installed_builders(land, &mission, &params, 2, SEED) {
            Ok(game) => Some((name, game)),
            Err(e) if e.kind() == std::io::ErrorKind::Unsupported => None,
            Err(e) => panic!("cannot initialize {name}: {e}"),
        }
    });
    let (first, first_game) = playable.next().unwrap();
    let (second, second_game) = playable.next().unwrap();
    let (last, last_game) = playable.next_back().unwrap();
    let mut menu = Setup::new(options("skirmish", &["--browse", &dir])?)?;
    check_preview(&menu, &dir, first, &first_game)?;
    let opening = menu.game.save();
    cycle(&mut menu, true);
    check_preview(&menu, &dir, second, &second_game)?;
    cycle(&mut menu, false);
    assert!(menu.game.save() == opening);
    cycle(&mut menu, false);
    check_preview(&menu, &dir, last, &last_game)?;
    let preview = menu.game.save();
    cycle(&mut menu, true);
    assert!(menu.game.save() == opening);

    let mut single = Setup::new(options("skirmish", &["--mission", &dir, last])?)?;
    assert!(single.game.save() == preview);
    let launch = single
        .apply(Action::Start)
        .expect("launch installed builders");
    assert!(launch.state.game.save() == preview);
    Ok(())
}

#[test]
#[ignore = "requires MOON_WD pointing to the installed WDFiles directory"]
fn installed_builder_sixteen_seats_split_designs_and_launch_the_preview() -> Result<()> {
    let dir = std::env::var("MOON_WD")?;
    let mut menu = Setup::new(options("skirmish", &["--mission", &dir, "marenectaris"])?)?;
    menu.cycle_design()?;
    menu.toggle_design(0)?;
    assert_eq!(menu.opts.factory_slots, 0b10);
    let custom = menu.game.world().factory_design().unwrap();
    // Left from two wraps to the installed limit. Preserve P1's choice,
    // and let the new slots start with the default vehicle.
    menu.change(1, false)?;
    assert_eq!(menu.opts.players, Some(16));
    assert_eq!(menu.opts.factory_slots, 2);
    assert_eq!(menu.key(KeyCode::Digit0), Some(Action::FactorySlot(0)));
    assert_eq!(menu.key(KeyCode::KeyD), Some(Action::Design));
    let mut canvas = Canvas::new(1200, 740);
    menu.draw(&mut canvas);
    assert!(
        canvas
            .vertices
            .iter()
            .all(|v| v.pos.iter().all(|p| p.abs() <= 1.001))
    );
    let p15 = menu.click(&canvas, [1145., 65.]).unwrap();
    assert_eq!(p15, Action::FactorySlot(15));
    assert_eq!(Some(p15), menu.key(KeyCode::F6));
    menu.apply(p15);
    assert!(menu.error.is_none(), "{:?}", menu.error);
    assert_eq!(
        menu.click(&canvas, [1060., 594.]),
        Some(Action::Team(teams::Edit::Player(15)))
    );
    let world = menu.game.world();
    assert_eq!(world.units().filter(|u| u.is_builder()).count(), 16);
    assert_eq!(world.factory_slots(), 0x8002);
    for slot in 0..16 {
        assert_eq!(
            world.factory_design_for(Player(slot)),
            matches!(slot, 1 | 15).then_some(custom)
        );
        assert_eq!(world.team(Player(slot)), Some(slot % 2));
    }
    let opening = menu.game.save();
    let launched = menu.apply(Action::Start).expect("launch 16 builders");
    assert!(launched.state.game.save() == opening);
    // Removing a custom slot resets the assignment to all players.
    menu.change(1, true)?;
    assert_eq!(menu.opts.players, Some(2));
    assert_eq!(menu.opts.factory_slots, 0);
    assert_eq!(menu.key(KeyCode::Digit0), Some(Action::FactorySlot(0)));
    Ok(())
}

#[test]
#[ignore = "requires MOON_WD pointing to the installed WDFiles directory"]
fn installed_builder_products_confirm_or_discard_a_slot_assignment() -> Result<()> {
    use KeyCode::{ArrowDown, Enter, Escape, Home, KeyL};
    use moon2510::research::{Mode as ResearchMode, Queue};

    let dir = std::env::var("MOON_WD")?;
    let mut menu = Setup::new(options("skirmish", &["--browse", &dir])?)?;
    let opening = menu.game.save();
    let params = crate::Archive::open(Path::new(&dir))?.parameters()?;
    let queue = Queue::new(2, ResearchMode::Skirmish)?;
    let alternatives: Vec<_> = params
        .ground_designs(&queue)?
        .filter(|d| !params.is_builder_default(d).unwrap())
        .collect();
    let first = alternatives[0];
    let canvas = Canvas::new(1200, 740);
    let press = |menu: &mut Setup, key| {
        let action = menu.key(key).unwrap();
        assert!(menu.apply(action).is_none(), "unexpected launch on {key:?}");
        assert!(menu.error.is_none(), "{:?}", menu.error);
    };
    let open_list = |menu: &mut Setup| {
        let open = Some(Action::Products(maps::Input::Open));
        assert_eq!(menu.key(KeyL), open);
        assert_eq!(menu.click(&canvas, [875., 42.]), open);
        press(menu, KeyL);
        let list = menu.products.as_ref().unwrap();
        assert_eq!(list.entries.len(), alternatives.len() + 1);
        let current = &list.entries[list.cursor];
        assert_eq!(
            (!current.default).then_some(&current.name),
            menu.opts.factory_design.as_ref()
        );
    };

    open_list(&mut menu);
    for (delta, index) in [(10000, alternatives.len()), (-10000, 0)] {
        assert!(menu.apply(menu.scroll(delta).unwrap()).is_none());
        assert_eq!(menu.products.as_ref().unwrap().cursor, index);
        assert_eq!(menu.game.save(), opening);
    }
    press(&mut menu, ArrowDown);
    assert_eq!(menu.products.as_ref().unwrap().cursor, 1);
    let selected = menu.products.as_ref().unwrap().entries[1].name.clone();
    // A header click must keep focus on the same product, even on a
    // resized screen. No choice or slot assignment changes until Enter.
    let small = Canvas::new(720, 560);
    let point = [
        ((small.w - 1200.) * 0.5 + 1040.) * small.scale,
        ((small.h - 740.) * 0.5 + 90.) * small.scale,
    ];
    let action = menu.click(&small, point).unwrap();
    assert_eq!(action, Action::SortProducts(super::sort::Column::Range));
    assert!(menu.apply(action).is_none());
    let list = menu.products.as_ref().unwrap();
    assert!(
        list.entries
            .is_sorted_by_key(|e| std::cmp::Reverse(e.profile.range_half_tiles))
    );
    assert_eq!(list.entries[list.cursor].name, selected);
    press(&mut menu, KeyCode::KeyR);
    assert!(
        menu.products
            .as_ref()
            .unwrap()
            .entries
            .is_sorted_by_key(|e| e.profile.range_half_tiles)
    );
    press(&mut menu, KeyCode::Digit0);
    assert_eq!(menu.products.as_ref().unwrap().cursor, 1);
    assert_eq!(menu.game.save(), opening);
    menu.draw(&mut Canvas::new(1200, 740));
    for key in [KeyCode::KeyM, KeyCode::KeyD, KeyCode::KeyT, KeyCode::KeyN] {
        assert_eq!(menu.key(key), None);
    }
    press(&mut menu, Escape);
    assert!(menu.products.is_none() && menu.model().is_none());
    assert_eq!(menu.game.save(), opening);

    open_list(&mut menu);
    press(&mut menu, ArrowDown);
    press(&mut menu, KeyCode::KeyS);
    press(&mut menu, KeyCode::KeyS); // shortest build time first
    let list = menu.products.as_ref().unwrap();
    let models = menu.model().expect("installed factory previews");
    let mut c = Canvas::new(1200, 740);
    menu.draw(&mut c);
    let current = &list.entries[list.cursor];
    let mesh = models.setup_index(current.number).unwrap();
    assert_eq!(current.name, selected);
    let [x, y, ..] = c.placements.instances[&mesh][0].rect;
    let point = [
        (1. + x) * c.w * 0.5 * c.scale,
        (1. - y) * c.h * 0.5 * c.scale,
    ];
    let action = menu.click(&c, point).unwrap();
    assert_eq!(action, Action::Products(maps::Input::Select(list.cursor)));
    assert!(menu.apply(action).is_none());
    assert!(menu.products.is_none() && menu.model().is_none());
    assert!(menu.game.world().matches_factory_design(&first));
    press(&mut menu, KeyCode::Digit0);
    assert_eq!(menu.opts.factory_slots, 0b10);
    // Some archives have only one alternate to reconfirm.
    open_list(&mut menu);
    let second = if let Some(&other) = alternatives.get(1) {
        press(&mut menu, ArrowDown);
        other
    } else {
        first
    };
    assert_eq!(menu.key(KeyCode::Digit1), None);
    press(&mut menu, Enter);
    let w = menu.game.world();
    assert_eq!(menu.opts.factory_slots, 0b10);
    assert_eq!(w.factory_slots(), 0b10);
    assert_eq!(w.factory_design_for(Player(0)), None);
    assert_eq!(w.factory_design_for(Player(1)), Some(second.ids));

    open_list(&mut menu);
    press(&mut menu, Home);
    press(&mut menu, Enter);
    assert!(menu.products.is_none() && menu.opts.factory_design.is_none());
    assert_eq!(menu.opts.factory_slots, 0);
    assert_eq!(menu.game.save(), opening);
    Ok(())
}

#[test]
#[ignore = "requires MOON_WD pointing to the installed WDFiles directory"]
fn installed_builder_design_cycle_matches_cli_and_locks_on_resume() -> Result<()> {
    use moon2510::research::{Mode as ResearchMode, Queue};

    let dir = std::env::var("MOON_WD")?;
    // Resolve a playable map before opening setup with an explicit member.
    let browser = Setup::new(options("skirmish", &["--browse", &dir])?)?;
    let Map::Mission(_, member) = browser.opts.map else {
        panic!("expected an installed builder map");
    };
    let mut opts = options("skirmish", &["--mission", &dir, &member])?;
    opts.fog = false;
    let mut menu = Setup::new(opts)?;
    let opening = menu.game.save();
    let data = crate::Archive::open(Path::new(&dir))?;
    let params = data.parameters()?;
    let queue = Queue::new(2, ResearchMode::Skirmish)?;
    let mut designs: Vec<_> = params.ground_designs(&queue)?.collect();
    assert!(designs.len() >= 2);
    let mut listing = Vec::new();
    crate::builder_designs(&data, &mut listing)?;
    let listing = String::from_utf8(listing)?;
    for design in &designs {
        assert!(listing.contains(&format!(
            "{} {}   {} credits   {} ticks",
            design.hull,
            design.weapon,
            design.price(),
            design.ticks()
        )));
    }
    let (hull, gun) = params.ed_vehicle_design(false)?;
    let mut default = options(
        "skirmish",
        &["--mission", &dir, &member, "--factory-design", hull, gun],
    )?;
    default.fog = false;
    let explicit = Setup::new(default)?;
    assert_eq!(opening, explicit.game.save());
    assert!(explicit.opts.factory_design.is_none());
    designs.retain(|d| !params.is_builder_default(d).unwrap());
    assert!(!designs.is_empty());
    let canvas = Canvas::new(1200, 740);
    assert_eq!(menu.key(KeyCode::Digit0), None);
    let next = |menu: &mut Setup| {
        assert_eq!(menu.key(KeyCode::KeyD), Some(Action::Design));
        assert_eq!(menu.click(&canvas, [800., 42.]), Some(Action::Design));
        assert!(menu.apply(Action::Design).is_none());
        assert!(menu.error.is_none(), "{:?}", menu.error);
    };
    for design in &designs {
        next(&mut menu);
        assert_eq!(
            menu.opts.factory_design,
            Some([design.hull.to_owned(), design.weapon.to_owned()])
        );
        assert!(menu.game.world().matches_factory_design(design));
    }
    next(&mut menu);
    assert!(menu.opts.factory_design.is_none());
    assert_eq!(menu.game.save(), opening);

    next(&mut menu);
    assert!(menu.apply(Action::Change(3, true)).is_none());
    assert!(menu.error.is_none(), "{:?}", menu.error);
    assert!(menu.game.world().fog_enabled());
    let selected = designs[0];
    assert!(menu.game.world().matches_factory_design(&selected));
    let uniform = menu.game.save();
    assert_eq!(menu.key(KeyCode::Digit2), None);
    assert_eq!(menu.click(&canvas, [1060., 54.]), None);
    let p0 = menu.key(KeyCode::Numpad0).unwrap();
    assert_eq!(p0, Action::FactorySlot(0));
    assert_eq!(menu.click(&canvas, [945., 54.]), Some(p0));
    menu.apply(p0);
    assert!(menu.error.is_none(), "{:?}", menu.error);
    let world = menu.game.world();
    assert_eq!(menu.opts.factory_slots, 0b10);
    assert_eq!(world.factory_slots(), 0b10);
    assert_eq!(world.factory_design_for(Player(0)), None);
    assert_eq!(world.factory_design_for(Player(1)), Some(selected.ids));
    assert_eq!(
        world.factory_terms_for(Player(0)),
        explicit.game.world().factory_terms()
    );
    assert_eq!(
        world.factory_terms_for(Player(1)),
        Some((selected.price(), selected.ticks()))
    );
    let mixed = options(
        "play",
        &[
            "--mission",
            &dir,
            &member,
            "--window",
            "--factory-design",
            selected.hull,
            selected.weapon,
            "--factory-slots",
            "1",
        ],
    )?;
    let expected = crate::prepare(mixed)?.state.game.save();
    assert_eq!(menu.game.save(), expected);
    assert_eq!(
        menu.apply(Action::Start).unwrap().state.game.save(),
        expected
    );
    menu.draw(&mut Canvas::new(1200, 740));

    // Adding the last missing slot uses the uniform encoding. Removing
    // the last custom slot restores the default product for everyone.
    menu.apply(p0);
    assert_eq!(menu.opts.factory_slots, 0);
    assert_eq!(menu.game.save(), uniform);
    menu.apply(p0);
    let p1 = menu.click(&canvas, [1005., 54.]).unwrap();
    assert_eq!(menu.key(KeyCode::Digit1), Some(p1));
    menu.apply(p1);
    assert!(menu.opts.factory_design.is_none());
    assert_eq!(menu.opts.factory_slots, 0);
    assert_eq!(menu.game.world().factory_design(), None);
    next(&mut menu);
    assert_eq!(menu.game.save(), uniform);
    let direct = |hull: &str, gun: &str| {
        options(
            "play",
            &[
                "--mission",
                &dir,
                &member,
                "--window",
                "--factory-design",
                hull,
                gun,
            ],
        )
    };
    let expected = crate::prepare(direct(selected.hull, selected.weapon)?)?
        .state
        .game;
    let preview = menu.game.save();
    assert_eq!(preview, expected.save());
    let launch = menu
        .apply(Action::Start)
        .expect("launch chosen builder design");
    assert_eq!(launch.state.game.save(), preview);

    // The heavy tank and mobile artillery fit only after research.
    assert!(params.ground_design(&queue, "EDUHT1", "EDWART").is_err());
    assert!(crate::prepare(direct("EDUHT1", "EDWART")?).is_err());

    let file =
        std::env::temp_dir().join(format!("moon-builder-design-{}.save", std::process::id()));
    let resume = |extra: &[&str]| {
        crate::options::parse(
            "skirmish".into(),
            [
                "--builders",
                "--mission",
                &dir,
                &member,
                "--load",
                file.to_str().unwrap(),
            ]
            .into_iter()
            .chain(extra.iter().copied())
            .map(String::from),
        )
    };
    assert!(resume(&["--factory-design", hull, gun]).is_err());
    let opts = resume(&[])?;
    crate::recovery_file::write_new(&file, &preview)?;
    let loaded = Setup::new(opts);
    std::fs::remove_file(file)?;
    let mut loaded = loaded?;
    assert_eq!(loaded.key(KeyCode::KeyD), None);
    assert_eq!(loaded.key(KeyCode::KeyL), None);
    assert_eq!(loaded.click(&canvas, [875., 42.]), None);
    assert_eq!(loaded.key(KeyCode::Digit1), None);
    assert_eq!(loaded.click(&canvas, [1005., 54.]), None);
    assert_eq!(loaded.click(&canvas, [800., 42.]), None);
    assert!(loaded.game.world().matches_factory_design(&selected));
    let resumed = loaded
        .apply(Action::Start)
        .expect("resume chosen builder design");
    assert_eq!(resumed.state.game.save(), preview);
    // Restored setup has no placement roster. Resolve models from the
    // recipe and the owner, including slot zero and the opposing slot.
    let app = crate::display::with_assets(resumed);
    let key = format!("{} + {}", selected.hull, selected.weapon);
    assert_eq!(
        app.factory_label(app.state.as_ref().unwrap()),
        Some(key.as_str())
    );
    let models = app.model.as_ref().expect("installed skirmish models");
    let world = app.state.as_ref().unwrap().game.world();
    let constructors: std::collections::BTreeSet<_> = world
        .units()
        .map(|u| models.resolve(u, world).expect("constructor mesh"))
        .collect();
    assert_eq!(constructors.len(), 2);
    assert!(models.meshes.len() >= 6);
    Ok(())
}
