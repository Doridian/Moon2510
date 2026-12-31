use super::*;
use crate::display::{App, KeyCode, scene::Camera, tests::client};
use moon2510::world::{Building, Command};

#[test]
fn trees_yield_to_reservations_ore_and_interpolated_steps() -> crate::Result<()> {
    let mut world = moon2510::skirmish::builders(2, 12)?.world().clone();
    let player = Player(0);
    let c = Canvas::new(1200, 740);
    let mut view = Camera::new(&world, player).view(&c, &world);
    let builder = Pos { x: 9, y: 9 };
    let unit = world.unit_at(builder).unwrap().id();
    let site = Pos { x: 9, y: 8 };
    let free = Pos { x: 10, y: 9 };
    let ore = Pos { x: 10, y: 12 };
    assert_ne!(world.resources(ore), 0);
    let tiles = |view: &View, world: &World, viewer| {
        let sites = [
            builder,
            site,
            free,
            ore,
            Pos { x: 8, y: 8 },
            Pos { x: 8, y: 9 },
            Pos { x: 53, y: 54 },
        ];
        view.foliage_tiles(&c, world, viewer, sites.into_iter().map(|at| (at, 0, 0)))
    };
    assert_eq!(tiles(&view, &world, player).len(), 4);
    view.offsets.insert(unit, [-0.5, -0.25]);
    assert!(tiles(&view, &world, player).into_keys().eq([free]));
    view.offsets.clear();
    world.enable_fog()?;
    assert!(tiles(&view, &world, Player(1)).is_empty());
    let building = Building::PowerPlant;
    world.issue(
        player,
        Command::Construct {
            unit,
            at: site,
            building,
        },
    )?;
    assert_eq!(tiles(&view, &world, player).len(), 3);
    for _ in 0..world.construction_ticks(building).unwrap() {
        world.step()?;
    }
    assert_eq!(world.unit_at(site).unwrap().building(), Some(building));
    assert!(!tiles(&view, &world, player).contains_key(&site));
    view.size = 15.;
    assert!(tiles(&view, &world, player).is_empty());
    view.size = 32.;
    view.layer = Layer::Tunnel;
    assert!(tiles(&view, &world, player).is_empty());
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_aegeansea_foliage_honors_sight_occupancy_and_f10() -> crate::Result<()> {
    let data = crate::archive(std::env::var("MOON_WD")?)?;
    let (mission, land) = data.mission("aegeansea")?;
    let mut state = client().state.unwrap();
    state.game = crate::Deployment::read(land.clone(), &mission, &data.parameters()?, 12)?
        .start(4)?
        .with_fog()?;
    let saved = state.game.save();
    let models = Models::load(&data, &state.game, &mission)?;
    let player = Player(1);
    state.player = player;
    let mut app = App::new(state);
    app.camera.following = None;
    app.camera.focus = [147.5, 31.5];
    app.camera.zoom = 1.;
    let state = app.state.as_ref().unwrap();
    let world = app.visible_world(state);
    let canvas = Canvas::new(1200, 740);
    let view = app.board_view(&canvas, world);
    let visible = view.foliage_tiles(&canvas, world, player, models.foliage());
    assert_eq!(models.foliage().len(), 710);
    assert!(visible.len() < models.foliage().len());
    let (at, (angle, index)) = visible
        .into_iter()
        .find(|(at, _)| {
            view.on_board(&canvas, view.center(*at))
                && world.standable(*at)
                && !world.visible(Player(0), *at)
        })
        .expect("visible tree in ED territory");
    let center = view.center(at);
    let rect = canvas.model_rect(center, view.size);
    let present = |c: &Canvas| {
        c.placements.instances.get(&index).is_some_and(|instances| {
            instances
                .iter()
                .any(|instance| instance.stage == Stage::Foliage && instance.rect == rect)
        })
    };
    let mut occupied = World::new(land, 12);
    occupied.spawn(player, at)?;
    let mut c = Canvas::new(1200, 740);
    view.foliage(&mut c, &occupied, player, &models);
    assert!(!present(&c));
    app.model = Some(std::sync::Arc::new(models));
    let frame = |app: &App| {
        let mut c = Canvas::new(1200, 740);
        app.frame(&mut c, app.state.as_ref().unwrap());
        c
    };
    let c = frame(&app);
    assert!(present(&c));
    let instance = c.placements.instances[&index]
        .iter()
        .find(|i| i.rect == rect)
        .unwrap();
    let (sin, cos) = placed_angle(angle).sin_cos();
    assert_eq!(instance.angles, [sin, cos, sin, cos]);
    assert_eq!(instance.shadow, [0.; 4]);
    assert_eq!(view.pick(&c, world, center), Some(at));
    app.state.as_mut().unwrap().player = Player(0);
    assert!(!present(&frame(&app)));
    app.state.as_mut().unwrap().player = player;
    app.key(KeyCode::F10)?;
    assert!(!present(&frame(&app)));
    app.key(KeyCode::F10)?;
    assert!(present(&frame(&app)));
    assert_eq!(app.state.as_ref().unwrap().game.save(), saved);
    Ok(())
}
