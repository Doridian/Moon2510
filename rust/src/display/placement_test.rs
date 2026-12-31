//! Installed placement art must survive replay and checkpoint loads.
use super::models::{Model, Models};
use super::{App, Canvas, with_assets};
use crate::{Result, options, prepare};
use moon2510::{session::Session, turns::Host};

fn assert_same_model(a: &Model, b: &Model) {
    assert!(a.vertices == b.vertices);
    assert_eq!(a.muzzles, b.muzzles);
    assert_eq!(a.bounds, b.bounds);
    assert_eq!(a.batches.len(), b.batches.len());
    for ((range, texture), (other, image)) in a.batches.iter().zip(&b.batches) {
        assert_eq!(range, other);
        assert_eq!(texture.size, image.size);
        assert!(texture.pixels == image.pixels);
    }
}

#[test]
#[ignore = "set MOON_WD to the installed WDFiles directory"]
fn installed_mare_nectaris_placement_models_survive_replay() -> Result<()> {
    let dir = std::env::var("MOON_WD")?;
    let member = "marenectaris";
    let path = std::env::temp_dir().join(format!("moon-placement-{}.rec", std::process::id()));
    let file = path.to_str().ok_or("non-Unicode temporary path")?;
    let mut fresh = prepare(options::parse(
        "play".into(),
        [
            "--window",
            "--mission",
            &dir,
            member,
            "--placements",
            &dir,
            "--players",
            "5",
            "--seed",
            "12",
            "--record",
            file,
        ]
        .into_iter()
        .map(String::from),
    )?)?;
    assert!(fresh.mission.is_some());
    let opening = fresh.state.game.save();
    let land = fresh.state.game.world().land().clone();
    let mut reference = Session::restore(land, &opening)?;
    let turn = Host::new(5)?.seal()?;
    let ticks = reference.advance(turn.clone())?;
    let writer = fresh.state.recording.take().unwrap();
    writer.record(&turn, &ticks)?;
    writer.finish()?;

    // Replay takes only the local map name. Supplying --placements here
    // would bypass the missing-roster case and is forbidden by the CLI.
    let replay = prepare(options::parse(
        "replay".into(),
        [file, "--window", "--mission", &dir, member]
            .into_iter()
            .map(String::from),
    )?);
    std::fs::remove_file(path)?;
    let replay = replay?;
    assert!(replay.state.playback.is_some() && replay.mission.is_none());
    assert_eq!(replay.stock_member.as_deref(), Some(member));
    assert_eq!(replay.state.game.save(), opening);

    let mut original = with_assets(fresh);
    let mut restored = with_assets(replay);
    // The placed builder faces north and its nearby escort faces west.
    // Reconstruct the replay opening independently of the current camera.
    for app in [&original, &restored] {
        let state = app.state.as_ref().unwrap();
        let w = state.game.world();
        assert!(app.camera.perspective);
        let c = Canvas::new(1280, 768);
        let view = app.board_view(&c, w);
        let selected = w.unit(app.single().unwrap()).unwrap();
        let (center, span) = view.unit_symbol(selected);
        assert!(span > 60.);
        assert_eq!(view.pick(&c, w, center), Some(selected.pos()));
        let review = app.review_headings(state, state.player, app.camera.layer);
        for (x, y, angle) in [(151, 43, 0.), (152, 46, 3. * std::f32::consts::FRAC_PI_2)] {
            let unit = w
                .visible_unit_at(state.player, moon2510::world::Pos { x, y })
                .unwrap();
            let facing = app.headings.get(unit.id());
            assert_eq!(facing.hull, angle);
            assert_eq!(facing.turret, angle);
            assert_eq!(review.get(unit.id()), facing);
        }
    }
    let designs = |app: &App| {
        let state = app.state.as_ref().unwrap();
        let world = state.game.world();
        let models = app.model.as_ref().expect("installed placement catalog");
        world
            .visible_units(state.player)
            .map(|u| (u.id(), models.visible_index(u, world, state.player)))
            .collect::<Vec<_>>()
    };
    let expected = designs(&original);
    assert_eq!(expected, designs(&restored));
    let (unit, index) = expected
        .iter()
        .find_map(|&(id, mesh)| mesh.map(|i| (id, i)))
        .expect("a visible placed unit has a model");
    let before = original.model.as_ref().unwrap();
    let after = restored.model.as_ref().unwrap();
    assert_eq!(before.meshes.len(), after.meshes.len());
    for (a, b) in before.meshes.iter().zip(&after.meshes) {
        assert_same_model(a, b);
    }

    let draw = |app: &mut App| {
        let state = app.state.as_ref().unwrap();
        let u = state.game.world().unit(unit).unwrap();
        app.camera.following = None;
        app.camera.layer = u.layer();
        app.camera.focus = [f32::from(u.pos().x) + 0.5, f32::from(u.pos().y) + 0.5];
        app.camera.zoom = 2.;
        let mut c = Canvas::new(1200, 740);
        // A replay has no dock, which would center the board elsewhere.
        c.no_hud = true;
        app.frame(&mut c, state);
        assert!(c.placements.instances.contains_key(&index));
        assert_eq!(state.game.save(), opening);
        c.placements.instances
    };
    assert_eq!(draw(&mut original), draw(&mut restored));
    // Loading and drawing must also leave the first recorded turn unread.
    let state = restored.state.unwrap();
    let mut reader = state.playback.unwrap();
    let mut check = Session::restore(state.game.world().land().clone(), &opening)?;
    assert_eq!(reader.advance(&mut check)?, Some(ticks));
    assert_eq!(check.save(), reference.save());
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to the installed WDFiles directory"]
fn installed_aegeansea_factory_bays_match_hover_selection_and_fog() -> Result<()> {
    use super::{MouseButton, scene::symbol};
    use moon2510::{deployment::Deployment, world::Player};
    let dir = std::env::var("MOON_WD")?;
    let data = crate::Archive::open(std::path::Path::new(&dir))?;
    let (mission, land) = data.mission("aegeansea")?;
    let mut state = super::tests::client().state.unwrap();
    state.game = Deployment::read(land, &mission, &data.parameters()?, 12)?
        .start(4)?
        .with_fog()?;
    let models = Models::load(&data, &state.game, &mission)?;
    let mut app = App::new(state);
    app.model = Some(std::sync::Arc::new(models));
    app.selected.clear();
    app.camera.zoom = 2.;
    for (slot, airfield, count, tiles, dx, dy, scale) in [
        (0, false, 3, 5, 1., 0., 2.),
        (1, false, 3, 4, 1., 0., 2.),
        (2, false, 4, 9, -0.5, -0.5, 3.),
        (3, false, 3, 5, 0., 1., 2.),
        (0, true, 2, 6, 1.5, 0., 2.),
        (1, true, 2, 4, 1., 0., 2.),
        (3, true, 2, 6, 1.5, 0., 2.),
    ] {
        let owner = Player(slot);
        let enemy = Player((slot + 1) % 4);
        app.state.as_mut().unwrap().player = owner;
        let state = app.state.as_ref().unwrap();
        let w = state.game.world();
        let factories = w
            .units()
            .filter(|u| u.player() == owner && u.is_factory() && w.is_airfield(u.id()) == airfield);
        let mut seen = 0;
        for unit in factories {
            seen += 1;
            assert_eq!(unit.tiles().count(), tiles);
            let at = unit.pos();
            let focus = [f32::from(at.x) + dx, f32::from(at.y) + dy];
            assert_eq!(symbol(unit), (focus, scale));
            app.camera.focus = focus;
            let mut c = Canvas::new(1200, 740);
            let view = app.camera.view(&c, w);
            let (center, size) = view.unit_symbol(unit);
            let mesh = app
                .model
                .as_ref()
                .unwrap()
                .visible_index(unit, w, owner)
                .unwrap();
            assert!(!w.visible_unit(enemy, unit));
            for tile in unit.tiles() {
                let cursor = view.center(tile);
                assert_eq!(view.pick(&c, w, cursor), Some(tile));
                let pick = |player| {
                    app.click_unit(w, player, tile, false, MouseButton::Left)
                        .map(|u| u.id())
                };
                assert_eq!(pick(owner), Some(unit.id()));
                assert_eq!(pick(enemy), None);
                assert!(app.hover_unit(w, enemy, tile, false).is_none());
            }
            // Hover a non-anchor tile, including the spur on the UCS bay.
            let tip = unit
                .tiles()
                .max_by_key(|p| p.x.abs_diff(at.x) + p.y.abs_diff(at.y))
                .unwrap();
            app.cursor = view.center(tip).map(|v| v * c.scale);
            app.frame(&mut c, state);
            let rect = c.model_rect(center, size);
            assert!(
                c.placements.instances[&mesh]
                    .iter()
                    .any(|i| i.rect == rect && i.shadow == rect)
            );
            let health = [118_f32, 233., 172.].map(|n| n / 255.);
            let bars = c.vertices[c.placements.split..].iter().filter(|v| {
                let x = (1. + v.pos[0]) * c.w * 0.5;
                let y = (1. - v.pos[1]) * c.h * 0.5;
                v.color[..3] == health
                    && (x - center[0]).abs() < size * 0.5
                    && (center[1] - y - size * 0.45).abs() < size * 0.1
            });
            assert_eq!(bars.count(), 6);
        }
        assert_eq!(seen, count);
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to the installed WDFiles directory"]
fn installed_aegeansea_placed_factory_models_survive_restore() -> Result<()> {
    use moon2510::{
        deployment::Deployment,
        research::{Mode, Queue},
        session::TICKS_PER_TURN,
        turns::{MachineId, OrderNo, OrderSource},
        world::Command,
    };
    let dir = std::env::var("MOON_WD")?;
    let data = crate::Archive::open(std::path::Path::new(&dir))?;
    let (mission, land) = data.mission("aegeansea")?;
    let params = data.parameters()?;
    let deployment = Deployment::read(land.clone(), &mission, &params, 12)?;
    assert_eq!(deployment.slots(), &[1, 2, 3, 4]);
    let opening = deployment.start(4)?;
    assert!(!opening.world().stock_skirmish());
    let models = Models::load(&data, &opening, &mission)?;
    let initial: Vec<_> = opening
        .world()
        .units()
        .map(|u| (u.id(), models.resolve(u, opening.world())))
        .collect();
    assert_eq!(initial.len(), 700);
    assert_eq!(
        opening
            .world()
            .units()
            .filter(|u| u.grid_kind().is_some())
            .count(),
        306
    );
    let power = opening.world().grid_power();
    assert_eq!(power.len(), 314);
    assert_eq!(
        opening
            .world()
            .units()
            .filter(|u| u.is_factory() && power.contains(&u.id()))
            .count(),
        15
    );
    let solar = opening.world().units().filter(|u| u.lc_kind().is_some());
    assert_eq!(solar.count(), 128);
    let last = initial.iter().map(|&(id, _)| id).max().unwrap();

    // Resolve the public map's opening designs by name, independently
    // of the saved IDs. The two UCS walkers have different owners.
    let mut reference = Vec::new();
    for (owner, (race, hull, gun)) in opening.world().players().zip([
        (1, "UCSUSL1", "UCSWTCH1"),
        (2, "EDUST1", "EDWCA1"),
        (3, "LCULU1", "LCWCH1"),
        (1, "UCSUSL1", "UCSWTCH1"),
    ]) {
        let design = params.ground_design(&Queue::new(race, Mode::Skirmish)?, hull, gun)?;
        assert_eq!(opening.world().placed_design(owner), Some(design.ids));
        let mesh = Model::named_vehicle(&data, &params, owner, hull, gun)?;
        assert!(mesh.vertices.iter().any(|v| v[10] == 1.), "{gun}");
        assert_eq!(mesh.muzzles.len(), 1, "{gun}");
        reference.push((design, mesh));
    }
    let mut previous = None;
    for fog in [false, true] {
        let game = Session::restore(land.clone(), &opening.save())?;
        let mut game = if fog { game.with_fog()? } else { game };
        let mut host = Host::new(4)?;
        let mut ticks = 0;
        for player in game.world().players() {
            let unit = game
                .world()
                .units()
                .find(|u| {
                    u.player() == player && u.is_factory() && !game.world().is_airfield(u.id())
                })
                .expect("placed factory")
                .id();
            let design = reference[usize::from(player.0)].0;
            assert_eq!(game.world().vehicle_cost(unit), design.price());
            assert_eq!(game.world().vehicle_ticks(unit), design.ticks());
            let mut source = OrderSource::new(MachineId(player.0), OrderNo(0))?;
            host.submit(source.issue(Command::Produce { unit })?)?;
            ticks = ticks.max(usize::from(game.world().vehicle_ticks(unit)));
        }
        for _ in 0..ticks.div_ceil(TICKS_PER_TURN) {
            game.advance(host.seal()?)?;
        }
        let saved = game.save();
        let restored = Session::restore(land.clone(), &saved)?;
        let reloaded = Models::load(&data, &restored, &mission)?;
        let w = restored.world();
        // Match every restored factory to its original mesh and orientation,
        // including two UCS owners with the same design but opposite bearings.
        for factory in w.units().filter(|u| u.is_factory()) {
            let owner = factory.player();
            let at = factory.pos();
            let original = mission
                .placements()
                .iter()
                .find(|p| {
                    (p.at.x, p.at.y) == (at.x, at.y)
                        && if w.is_airfield(factory.id()) {
                            matches!(p.entry.as_str(), "EDBBA" | "UCSBBA")
                        } else {
                            params.is_factory(&p.entry)
                        }
                })
                .expect("placed factory");
            let name = params
                .mesh_name(&original.entry)
                .expect("factory mesh name");
            assert_eq!(
                factory.footprint(),
                data.mesh(name)?.footprint(original.facing)?
            );
            let (sin, cos) = match original.facing {
                0 => (0., 1.),
                128 => (0., -1.),
                192 => (-1., 0.),
                _ => panic!("unexpected Aegean Sea factory orientation"),
            };
            let pose = |catalog: &Models| {
                let index = catalog
                    .visible_index(factory, w, owner)
                    .expect("factory mesh");
                catalog.board_instance(index, factory.id(), [0.; 4], Default::default())
            };
            let placed = pose(&models);
            for (actual, expected) in placed.angles.into_iter().zip([sin, cos, sin, cos]) {
                assert!((actual - expected).abs() < 1e-6);
            }
            assert_eq!(placed, pose(&reloaded));
        }
        for &(id, index) in &initial {
            let u = w.unit(id).expect("opening roster");
            assert_eq!(reloaded.resolve(u, w), index);
            if u.lc_kind().is_some() || u.grid_kind().is_some() {
                let i = index.expect("placed grid installation mesh");
                assert_eq!(reloaded.visible_index(u, w, u.player()), Some(i));
                assert_eq!(
                    models.board_instance(i, id, [0.; 4], Default::default()),
                    reloaded.board_instance(i, id, [0.; 4], Default::default()),
                );
            }
        }
        let mut indices = Vec::new();
        for owner in w.players() {
            let tank = w
                .visible_units(owner)
                .find(|u| u.id() > last && u.player() == owner)
                .expect("newly launched tank");
            let live = game.world().unit(tank.id()).unwrap();
            let index = models
                .visible_index(live, game.world(), owner)
                .expect("live tank art");
            assert!(!indices.contains(&index), "owners shared tank art");
            indices.push(index);
            for viewer in w.players().filter(|&p| w.visible_unit(p, tank)) {
                assert_eq!(reloaded.visible_index(tank, w, viewer), Some(index));
            }
            let (design, expected) = &reference[usize::from(owner.0)];
            assert_eq!(w.placed_design(owner), Some(design.ids));
            assert_eq!(tank.max_hp(), design.max_hp());
            assert_eq!(tank.armor(), design.armor());
            assert_same_model(&models.meshes[index], expected);
            assert_same_model(&models.meshes[index], &reloaded.meshes[index]);
        }
        assert_eq!(indices.len(), 4);
        if let Some(clear) = &previous {
            assert_eq!(clear, &indices);
        } else {
            previous = Some(indices);
        }
        assert_eq!(restored.save(), saved);
    }
    Ok(())
}
