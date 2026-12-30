//! A saved multiplayer game can continue locally under any skirmish player.
use moon2510::{
    land::Land,
    session::Session,
    skirmish,
    world::{Player, Pos, World},
};
use std::fs;
use std::process::Command;

#[test]
fn local_slot_controls_the_saved_player() -> Result<(), Box<dyn std::error::Error>> {
    let root = std::env::temp_dir().join(format!("moon-local-slot-{}", std::process::id()));
    fs::create_dir(&root)?;
    let play = || {
        let mut command = Command::new(env!("CARGO_BIN_EXE_moon2510"));
        command
            .current_dir(&root)
            .args(["play", "--load", "game", "--turns", "1"]);
        command
    };
    let land = Land::flat(32, 16)?;
    let opening = skirmish::start_match(land.clone(), 4, None, 12)?
        .with_teams(&[0, 1, 0, 1])?
        .with_fog()?;
    fs::write(root.join("game"), opening.save())?;
    // P1's vehicle shares vision with P3, but only P1 can command it.
    let other = opening
        .world()
        .units()
        .find(|u| u.player() == Player(1) && !u.is_factory())
        .unwrap();
    fs::write(
        root.join("orders"),
        format!("stop {}\nproduction pause\n", other.id().get()),
    )?;
    for (slot, player) in [(Some("3"), Player(3)), (None, Player(0))] {
        let mut cmd = play();
        if let Some(slot) = slot {
            cmd.args(["--slot", slot]);
        }
        let result = cmd
            .stdin(fs::File::open(root.join("orders"))?)
            .args(["--save", "after"])
            .output()?;
        assert!(
            result.status.success(),
            "{}",
            String::from_utf8_lossy(&result.stderr)
        );
        let prompt = String::from_utf8(result.stdout)?;
        assert!(prompt.contains(&format!("P{} > ", player.0)));
        assert!(prompt.contains("unknown player unit"));
        let game = Session::restore(land.clone(), &fs::read(root.join("after"))?)?;
        fs::remove_file(root.join("after"))?;
        let world = game.world();
        assert!(world.fog_enabled());
        for p in world.players() {
            assert_eq!(world.team(p), Some(p.0 % 2));
            assert_eq!(world.production_paused(p), p == player);
        }
    }

    let invalid = play().args(["--slot", "4"]).output()?;
    assert!(!invalid.status.success());
    assert!(String::from_utf8(invalid.stderr)?.contains("player 4 is absent"));

    // Even when the terrain matches, an objective locks the local side.
    let mut world = World::new(land, 12);
    world.spawn(Player(0), Pos { x: 4, y: 5 })?;
    let tracked = world.spawn(Player(1), Pos { x: 5, y: 5 })?;
    let mission =
        Session::new(world, 2)?.with_ucs(tracked, Pos { x: 12, y: 8 }, Pos { x: 24, y: 11 })?;
    fs::write(root.join("game"), mission.save())?;
    let scripted = play().args(["--slot", "0"]).output()?;
    assert!(!scripted.status.success());
    assert!(String::from_utf8(scripted.stderr)?.contains("requires a skirmish save"));
    fs::remove_dir_all(root)?;
    Ok(())
}
