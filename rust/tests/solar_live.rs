//! Nighttime checkpoint and independent energy accounting for live_docker.py.
use moon2510::archive::Archive;
use moon2510::deployment::Deployment;
use moon2510::session::Session;
use moon2510::turns::Host;
use moon2510::world::Player;
use std::{env, fs, path::PathBuf};

#[test]
#[ignore = "tests/live_docker.py --solar WDFILES"]
fn solar_handoff() -> Result<(), Box<dyn std::error::Error>> {
    let folder = PathBuf::from(env::var_os("MOON_TEST_OUTPUT").unwrap());
    let data = Archive::open(&folder)?;
    let (mission, land) = data.mission("aegeansea")?;
    let start = folder.join("sunset.save");
    let end = folder.join("whole.save");
    if end.exists() {
        let opening = Session::restore(land.clone(), &fs::read(start)?)?;
        let bytes = fs::read(end)?;
        let game = Session::restore(land, &bytes)?;
        assert_eq!(bytes, game.save());
        let w = game.world();
        assert_eq!(w.solar_percent(), 0);
        let elapsed = w.tick() - opening.world().tick();
        assert_eq!(elapsed, 310);
        let (before, full) = opening.world().lc_energy();
        // Update 21. Each NE draws 10, GA draws 25 and DE draws 15.
        let load = 46 * 10 + 17 * 25 + 17 * 15;
        assert_eq!(w.lc_energy(), (before - elapsed * load, full));
        assert_eq!(w.units().filter(|u| u.discharging()).count(), 3);
        return Ok(());
    }

    let deployment = Deployment::read(land.clone(), &mission, &data.parameters()?, 12)?;
    let mut game = deployment.start(4)?.with_fog()?;
    let mut host = Host::new(4)?;
    while game.world().tick() < 7300 {
        game.advance(host.seal()?)?;
    }
    let w = game.world();
    assert_eq!(w.solar_percent(), 0);
    let (charge, capacity) = w.lc_energy();
    assert!(charge < capacity && charge > 310 * 1140);
    let sites = w
        .units()
        .filter(|u| u.lc_guns() != 0 && u.player() == Player(2));
    assert_eq!(sites.filter(|u| w.powered(u.id())).count(), 80);
    let bytes = game.save();
    assert_eq!(Session::restore(land, &bytes)?.save(), bytes);
    fs::write(start, bytes)?;
    Ok(())
}
