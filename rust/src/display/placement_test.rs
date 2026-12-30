//! Installed placement art must survive the replay's checkpoint-only launch.
use super::{App, Canvas, with_assets};
use crate::{Result, options, prepare};
use moon2510::{session::Session, turns::Host};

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
        assert!(a.vertices == b.vertices);
        assert_eq!(a.bounds, b.bounds);
        assert_eq!(a.batches.len(), b.batches.len());
        for ((range, texture), (other, image)) in a.batches.iter().zip(&b.batches) {
            assert_eq!(range, other);
            assert_eq!(texture.size, image.size);
            assert!(texture.pixels == image.pixels);
        }
    }

    let draw = |app: &mut App| {
        let state = app.state.as_ref().unwrap();
        let u = state.game.world().unit(unit).unwrap();
        app.camera.following = None;
        app.camera.layer = u.layer();
        app.camera.focus = [f32::from(u.pos().x) + 0.5, f32::from(u.pos().y) + 0.5];
        app.camera.zoom = 2.;
        let mut c = Canvas::new(1200, 740);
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
