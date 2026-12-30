//! Exercise the bundled Basin base and a second, explicitly substituted
//! headquarters mesh without a local game installation.
use super::*;
use crate::display::{App, gpu, tests::client};
use moon2510::{
    session::TICKS_PER_TURN,
    skirmish,
    turns::{Host, MachineId, OrderNo, OrderSource},
    world::{Command, Pos},
};
use std::{fs, path::Path, sync::Arc};

#[test]
#[ignore = "requires a GPU adapter and the repository art/models directory"]
fn offscreen_triangle_bundled_hq_site_and_completed_base() -> Result<()> {
    let root = Path::new(env!("CARGO_MANIFEST_DIR")).join("../art/models");
    let artwork = Artwork::open(&root)?;
    let mesh = geometry::parse(&fs::read(root.join("meshes/EDBHQ.msh"))?)?;
    let building = Building::Base;
    let base = Model::build(&mesh.nodes, false, |name| {
        artwork
            .picture(name, Player(0))
            .ok_or_else(|| format!("missing HQ texture {name}"))?
    })?;
    check_base(|_| Models {
        meshes: vec![base],
        products: vec![(
            Product::Skirmish(Player(0), builders::Kind::Structure(building)),
            0,
        )],
        ..Default::default()
    })
}

#[test]
#[ignore = "requires a GPU adapter and the repository art/models directory"]
fn offscreen_triangle_basin_base_from_pack() -> Result<()> {
    let root = Path::new(env!("CARGO_MANIFEST_DIR")).join("../art/models");
    let artwork = Artwork::open(&root)?;
    check_base(|game| artwork.basin_catalog(game))
}

fn check_base(load: impl FnOnce(&Session) -> Models) -> Result<()> {
    let building = Building::Base;
    let mut state = client().state.unwrap();
    state.game = skirmish::builders(2, 12)?.with_fog()?;
    let saved = state.game.save();
    let model = load(&state.game);
    let index = model.preview_index(Player(0), building).unwrap();
    let mut app = App::new(state);
    app.model = Some(Arc::new(model));
    let at = Pos { x: 10, y: 9 };
    app.camera.following = None;
    app.camera.focus = [10.5, 9.5];
    app.camera.zoom = 5.;
    app.choose_building(building)?;
    let state = app.state.as_ref().unwrap();
    assert!(app.sites(state).contains(&at));
    let mut canvas = gpu::board_canvas();
    let view = app.board_view(&canvas, state.game.world());
    app.cursor = view.center(at).map(|p| p * canvas.scale);
    app.frame(&mut canvas, state);
    let ghost = canvas.placements.instances[&index][0];
    assert_eq!(ghost.stage, Stage::Preview);
    let mut renderer = gpu::BoardRenderer::new(&app)?;
    let preview = renderer.rgba(&canvas)?;
    let delta = |a: &[u8], b: &[u8]| {
        a.as_chunks::<4>()
            .0
            .iter()
            .zip(b.as_chunks::<4>().0)
            .filter(|(x, y)| x != y)
            .count()
    };
    canvas.placements.instances.clear();
    let bare = renderer.rgba(&canvas)?;
    let changed = delta(&preview, &bare);
    assert!(changed > 100, "preview changed only {changed} pixels");
    assert_eq!(saved, state.game.save());
    let ticks = state.game.world().construction_ticks(building).unwrap();
    let mut source = OrderSource::new(MachineId(0), OrderNo(0))?;
    let mut host = Host::new(2)?;
    host.submit(source.issue(Command::Construct {
        unit: app.single().unwrap(),
        building,
        at,
    })?)?;
    app.placing = None;
    let mut partial = 0;
    for start in (0..ticks).step_by(TICKS_PER_TURN) {
        app.state.as_mut().unwrap().game.advance(host.seal()?)?;
        let middle = ticks / 2;
        if (start..start + TICKS_PER_TURN as u16).contains(&(middle - 1)) {
            app.show_frame(usize::from(middle - 1 - start));
            let state = app.state.as_ref().unwrap();
            let mut canvas = gpu::board_canvas();
            app.frame(&mut canvas, state);
            let site = canvas.placements.instances[&index][0];
            assert_eq!(site.stage, Stage::Constructing(0.5));
            assert_eq!(site.preview(), ghost);
            let halfway = renderer.rgba(&canvas)?;
            canvas.placements.instances.clear();
            partial = delta(&halfway, &renderer.rgba(&canvas)?);
        }
    }
    app.show_frame(TICKS_PER_TURN - 1);
    let state = app.state.as_ref().unwrap();
    let mut canvas = gpu::board_canvas();
    app.frame(&mut canvas, state);
    let finished = canvas.placements.instances[&index][0];
    assert_eq!(finished.preview(), ghost);
    let built = renderer.rgba(&canvas)?;
    canvas.placements.instances.clear();
    let covered = delta(&built, &renderer.rgba(&canvas)?);
    assert!(
        partial > 100 && partial < covered,
        "halfway {partial}, completed {covered}"
    );
    assert!(covered > changed, "preview {changed}, completed {covered}");
    Ok(())
}

#[test]
#[ignore = "requires a GPU adapter and the repository art/models directory"]
fn offscreen_triangle_basin_damage_follows_the_displayed_tick() -> Result<()> {
    let mut state = client().state.unwrap();
    state.game = skirmish::builders(3, 12)?;
    let mut host = Host::new(3)?;
    let mut sources = (0..3)
        .map(|slot| OrderSource::new(MachineId(slot), OrderNo(0)))
        .collect::<std::result::Result<Vec<_>, _>>()?;
    let mut app = App::new(state);
    let game = &app.state.as_ref().unwrap().game;
    let models = Models::built_in(game).unwrap();
    let base = models.preview_index(Player(0), Building::Base).unwrap();
    app.model = Some(Arc::new(models));
    app.camera.following = None;
    app.camera.focus = [10.5, 9.5];
    app.camera.zoom = 5.;
    let mut stages = [false; 4];

    for turn in 1..=249 {
        let game = &mut app.state.as_mut().unwrap().game;
        for (slot, source) in sources.iter_mut().enumerate() {
            for order in skirmish::bot(game.world(), Player(slot as u8)) {
                host.submit(source.issue(order)?)?;
            }
        }
        game.advance(host.seal()?)?;
        // Watch the other base fall. At tick 940 the ten-tick burst
        // is over and the ground should still show a burn.
        if (184..=188).contains(&turn) {
            for tick in 0..TICKS_PER_TURN {
                app.show_frame(tick);
            }
            if turn == 188 {
                check_scorch(&mut app)?;
            }
            continue;
        }
        // Three hits on the home base cross thresholds on the third
        // tick of a turn. The simulation has already resolved all five.
        if !matches!(turn, 243 | 246 | 249) {
            continue;
        }
        let saved = game.save();
        let mut first = None;
        for tick in 0..TICKS_PER_TURN {
            app.show_frame(tick);
            let state = app.state.as_ref().unwrap();
            let world = app.visible_world(state);
            let unit = world.unit_at(Pos { x: 10, y: 9 }).unwrap();
            let stage = match unit.hp() {
                165.. => 0,
                110.. => 1,
                55.. => 2,
                _ => 3,
            };
            let mut canvas = gpu::board_canvas();
            app.frame(&mut canvas, state);
            assert_eq!(canvas.placements.instances[&base][0].damage, stage);
            if tick == 0 {
                first = Some(stage);
            }
            if tick == 2 {
                assert_eq!(stage, first.unwrap() + 1);
            }
            stages[usize::from(stage)] = true;
            assert_eq!(state.game.save(), saved);
        }
    }

    assert_eq!(stages, [true; 4]);
    Ok(())
}

// Compare only the former base's center against a redraw without
// visual history. Other tiles may still have moving vehicles.
fn check_scorch(app: &mut App) -> Result<()> {
    let tile = Pos { x: 53, y: 9 };
    let focus = app.camera.focus;
    app.camera.focus = [53.5, 9.5];
    let state = app.state.as_ref().unwrap();
    let saved = state.game.save();
    let world = app.visible_world(state);
    assert!(world.unit_at(tile).is_none());
    let mut renderer = gpu::BoardRenderer::new(app)?;
    let mut brightness = |app: &App| -> Result<u32> {
        let mut c = gpu::board_canvas();
        c.no_hud = true;
        app.frame(&mut c, state);
        let [x, y] = app
            .board_view(&c, world)
            .center(tile)
            .map(|v| (v * c.scale).round() as usize);
        let width = (c.w * c.scale).round() as usize;
        let pixels = renderer.rgba(&c)?;
        let mut sum = 0;
        for row in y - 5..y + 5 {
            let start = 4 * (row * width + x - 5);
            for pixel in pixels[start..start + 40].as_chunks::<4>().0 {
                sum += u32::from(pixel[1]);
            }
        }
        Ok(sum)
    };
    let marked = brightness(app)?;
    let history = std::mem::take(&mut app.headings);
    let bare = brightness(app)?;
    assert!(
        marked + 1000 < bare,
        "green channel: burnt {marked}, bare {bare}"
    );
    app.headings = history;
    app.camera.focus = focus;
    assert_eq!(saved, state.game.save());
    Ok(())
}
