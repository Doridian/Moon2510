//! Compare the setup preview with a direct skirmish on the installed terrain.
use super::*;
use std::collections::BTreeSet;
use std::path::Path;

fn options(mode: &str, map: &[&str]) -> Result<Options> {
    // Pass the WD path and member as individual arguments, including spaces.
    let flags = [
        "--players",
        "2",
        "--seed",
        "712",
        "--teams",
        "15,3",
        "--fog",
    ];
    crate::options::parse(
        mode.into(),
        map.iter().copied().chain(flags).map(String::from),
    )
}

fn stem(member: &str) -> &str {
    let file = member.rsplit(['/', '\\']).next().unwrap();
    file.rsplit_once('.')
        .filter(|(_, ext)| ext.eq_ignore_ascii_case("mis"))
        .map_or(file, |(name, _)| name)
}

fn selected<'a>(opts: &'a Options, dir: &str) -> &'a str {
    let Map::Mission(path, name) = &opts.map else {
        panic!("skirmish did not resolve to a mission map");
    };
    assert_eq!(path, dir);
    assert_eq!(opts.seed, Some(712));
    assert_eq!(opts.players, Some(2));
    assert_eq!(opts.teams.as_deref(), Some(&[15, 3][..]));
    assert!(opts.fog && !opts.builders);
    name
}

fn cycle(menu: &mut Setup, next: bool) {
    assert!(menu.apply(Action::Change(0, next)).is_none());
    assert!(menu.error.is_none(), "{:?}", menu.error);
}

#[test]
#[ignore = "requires MOON_WD pointing to the installed WDFiles directory"]
fn installed_skirmish_map_list_discards_or_confirms_the_focused_map() -> Result<()> {
    use KeyCode::{ArrowDown, ArrowLeft, ArrowRight, ArrowUp, Enter, Escape, KeyM};

    let dir = std::env::var("MOON_WD")?;
    let mut menu = Setup::new(options("skirmish", &["--browse", &dir])?)?;
    let press = |menu: &mut Setup, key| {
        let action = menu.key(key).unwrap_or_else(|| panic!("unhandled {key:?}"));
        assert_ne!(action, Action::Quit);
        assert!(menu.apply(action).is_none(), "unexpected launch on {key:?}");
        assert!(menu.error.is_none(), "{:?}", menu.error);
    };
    let count = menu.catalog.choices(2).len();
    assert!(count > 1);
    let opening = selected(&menu.opts, &dir).to_owned();
    let save = menu.game.save();
    assert_eq!(menu.scroll(1), None);
    press(&mut menu, KeyM);
    for rows in [1000, -1000, 1] {
        assert!(menu.apply(menu.scroll(rows).unwrap()).is_none());
        assert_eq!(menu.game.save(), save);
    }
    press(&mut menu, ArrowDown);
    assert!(menu.maps.is_some());
    press(&mut menu, Escape);
    assert!(menu.maps.is_none());
    assert_eq!(selected(&menu.opts, &dir), opening);
    assert!(menu.game.save() == save);

    // Compare the confirmed choice against cycling the same roster one map.
    press(&mut menu, ArrowRight);
    let neighbor = selected(&menu.opts, &dir).to_owned();
    let expected = menu.game.save();
    assert_ne!(neighbor, opening);
    press(&mut menu, ArrowLeft);
    for key in [KeyM, ArrowDown, Enter] {
        press(&mut menu, key);
    }
    assert!(menu.maps.is_none());
    assert_eq!(selected(&menu.opts, &dir), neighbor);
    assert!(menu.game.save() == expected);
    assert!(menu.launch_data()?.unwrap().game().save() == expected);

    // Reopen at the committed choice and wrap once before stepping back.
    press(&mut menu, KeyM);
    for _ in 0..=count {
        press(&mut menu, ArrowUp);
    }
    press(&mut menu, Enter);
    assert!(menu.maps.is_none());
    assert_eq!(selected(&menu.opts, &dir), opening);
    assert!(menu.game.save() == save);
    Ok(())
}

#[test]
#[ignore = "requires MOON_WD pointing to the installed WDFiles directory"]
fn installed_skirmish_maps_cycle_once_and_match_direct_launches() -> Result<()> {
    let dir = std::env::var("MOON_WD")?;
    let data = crate::Archive::open(Path::new(&dir))?;
    let mut expected = Vec::new();
    for member in data.missions() {
        if !stem(member).starts_with('!') && data.mission(member)?.0.starts().len() >= 2 {
            expected.push(member);
        }
    }
    expected.sort_by_cached_key(|member| stem(member).to_lowercase());
    assert!(expected.len() > 1);

    let mut first = 0;
    for (index, &member) in expected.iter().enumerate() {
        let direct = options("play", &["--mission", &dir, member, "--window"])?;
        if !crate::prepare(direct)?.state.game.finished() {
            first = index;
            break;
        }
    }
    expected.rotate_left(first);
    let mut menu = Setup::new(options("skirmish", &["--browse", &dir])?)?;
    assert!(!menu.game.finished());
    let opening = menu.game.save();
    let mut seen = BTreeSet::new();
    for &member in &expected {
        let name = stem(selected(&menu.opts, &dir));
        assert_eq!(name, stem(member));
        assert!(seen.insert(name.to_owned()), "repeated map {name}");
        let direct = options("play", &["--mission", &dir, member, "--window"])?;
        let game = crate::prepare(direct)?.state.game;
        assert_eq!(menu.game.objective(), Objective::None);
        assert!(
            menu.game.save() == game.save(),
            "preview differs for {member}"
        );
        cycle(&mut menu, true);
    }
    assert_eq!(seen.len(), expected.len());
    assert!(seen.iter().any(|name| name.contains(' ')));
    assert!(seen.iter().any(|name| !name.is_ascii()));
    assert_eq!(stem(selected(&menu.opts, &dir)), stem(expected[0]));
    assert!(menu.game.save() == opening);
    cycle(&mut menu, false);
    assert_eq!(
        stem(selected(&menu.opts, &dir)),
        stem(expected.last().unwrap())
    );
    cycle(&mut menu, true);
    assert!(menu.game.save() == opening);

    // A direct choice keeps the same map for local play and for both
    // network roles. Inspect the connection options without opening sockets.
    let explicit = expected.iter().copied().find(|m| !m.is_ascii()).unwrap();
    let mut single = Setup::new(options("skirmish", &["--mission", &dir, explicit])?)?;
    let direct = options("play", &["--mission", &dir, explicit, "--window"])?;
    let save = crate::prepare(direct)?.state.game.save();
    assert!(single.game.save() == save);
    cycle(&mut single, true);
    assert!(!single.catalog.can_cycle(2));
    assert_eq!(selected(&single.opts, &dir), explicit);
    single.apply(Action::Network);
    for host in [true, false] {
        let opts = single.network.as_ref().unwrap().options(&single.opts)?;
        assert!(!opts.setup && opts.window);
        assert!(matches!(
            (&opts.mode, host),
            (Mode::Host(_), true) | (Mode::Join(_), false)
        ));
        assert_eq!(selected(&opts, &dir), explicit);
        if host {
            single.apply(Action::Edit(network::Input::Change(0, true)));
        }
    }
    single.apply(Action::Edit(network::Input::Back));
    assert!(single.apply(Action::Start).unwrap().state.game.save() == save);
    Ok(())
}

fn check_stock_models(app: &mut crate::display::App, tanks: usize) {
    let state = app.state.as_ref().unwrap();
    let w = state.game.world();
    assert_eq!(state.player, Player(0));
    assert_eq!(state.game.objective(), Objective::None);
    assert!(w.stock_skirmish() && w.fog_enabled());
    assert!(app.terrain.is_some());
    let models = app.model.as_ref().expect("installed stock models");
    let mut catalog = BTreeSet::new();
    let mut home = Canvas::new(1200, 740);
    app.frame(&mut home, state);
    for slot in 0..4 {
        let owned = || w.units().filter(|u| u.player() == Player(slot));
        let factory = owned().find(|u| u.is_factory()).unwrap();
        let factory_mesh = models.resolve(factory, w).expect("factory mesh");
        let vehicles: Vec<_> = owned()
            .filter(|u| u.building().is_none())
            .map(|u| models.resolve(u, w).expect("tank mesh"))
            .collect();
        assert_eq!(vehicles.len(), tanks);
        let tank_mesh = vehicles[0];
        assert!(vehicles.iter().all(|&i| i == tank_mesh));
        for mesh in [factory_mesh, tank_mesh] {
            assert!(!models.meshes[mesh].vertices.is_empty());
            assert!(catalog.insert(mesh), "shared factory, tank or owner mesh");
        }
        if slot == 0 {
            assert_eq!(home.placements.instances[&factory_mesh].len(), 1);
            assert_eq!(home.placements.instances[&tank_mesh].len(), tanks);
        }
    }
    assert_eq!(w.units().count(), 4 * (1 + tanks));
    // Check fog at a hidden factory with its actual model in the catalog
    // and its tile in the middle of the viewport.
    let enemy = w
        .units()
        .find(|u| u.is_factory() && !w.visible_unit(state.player, u))
        .unwrap();
    let pos = enemy.pos();
    let focus = app.camera.focus;
    app.camera.focus = [f32::from(pos.x) + 0.5, f32::from(pos.y) + 0.5];
    let mut away = Canvas::new(1200, 740);
    let view = app.camera.view(&away, w);
    assert!(view.on_board(&away, view.center(pos)));
    app.frame(&mut away, state);
    assert!(
        !away
            .placements
            .instances
            .contains_key(&models.resolve(enemy, w).unwrap())
    );
    app.camera.focus = focus;
}

#[test]
#[ignore = "requires MOON_WD pointing to the installed WDFiles directory"]
fn installed_stock_models_follow_production_and_resume_without_a_mission_roster() -> Result<()> {
    for member in ["levels/Every Army.mis", "x_wien"] {
        stock_round_trip(member)?;
    }
    Ok(())
}

fn stock_round_trip(member: &str) -> Result<()> {
    use moon2510::{
        session::TICKS_PER_TURN,
        turns::{Host, MachineId, OrderNo, OrderSource},
        world::Command,
    };
    let dir = std::env::var("MOON_WD")?;
    let options = |extra: &[&str]| {
        crate::options::parse(
            "skirmish".into(),
            ["--mission", &dir, member]
                .into_iter()
                .chain(extra.iter().copied())
                .map(String::from),
        )
    };
    let mut menu = Setup::new(options(&["--players", "4", "--seed", "712", "--fog"])?)?;
    let ready = menu
        .apply(Action::Start)
        .unwrap_or_else(|| panic!("{member} launch failed {:?}", menu.error));
    assert!(ready.mission.is_none());
    assert_eq!(ready.stock_member.as_deref(), Some(member));
    let mut app = crate::display::with_assets(ready);
    check_stock_models(&mut app, 1);
    let game = &mut app.state.as_mut().unwrap().game;
    assert_eq!(game.save(), menu.game.save());

    // Advance the model-free preview alongside the graphical session.
    let mut host = Host::new(4)?;
    let w = game.world();
    let mut ticks = 0;
    for factory in w.units().filter(|u| u.is_factory()) {
        let unit = factory.id();
        let mut source = OrderSource::new(MachineId(factory.player().0), OrderNo(0))?;
        host.submit(source.issue(Command::Produce { unit })?)?;
        ticks = ticks.max(usize::from(w.vehicle_ticks(unit)));
    }
    for _ in 0..ticks.div_ceil(TICKS_PER_TURN) {
        let turn = host.seal()?;
        assert_eq!(game.advance(turn.clone())?, menu.game.advance(turn)?);
    }
    check_stock_models(&mut app, 2);
    let save = menu.game.save();
    assert_eq!(app.state.as_ref().unwrap().game.save(), save);
    drop(app);

    let path = std::env::temp_dir().join(format!("moon-stock-models-{}.save", std::process::id()));
    let opts = options(&["--load", path.to_str().unwrap()])?;
    crate::recovery_file::write_new(&path, &save)?;
    let loaded = Setup::new(opts);
    std::fs::remove_file(path)?;
    let ready = loaded?
        .apply(Action::Start)
        .expect("resume standard skirmish");
    assert!(ready.mission.is_none());
    assert_eq!(ready.stock_member.as_deref(), Some(member));
    let mut app = crate::display::with_assets(ready);
    check_stock_models(&mut app, 2);
    assert_eq!(app.state.as_ref().unwrap().game.save(), save);
    Ok(())
}
