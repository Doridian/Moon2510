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
    check_base(|game| artwork.basin_catalog(game).expect("Basin models"))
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
