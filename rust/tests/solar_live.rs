//! Nighttime checkpoint and independent energy accounting for live_docker.py.
use moon2510::archive::Archive;
use moon2510::deployment::Deployment;
use moon2510::session::Session;
use moon2510::turns::Host;
use moon2510::world::{Player, World};
use std::{env, fs, path::PathBuf};

// Update 21. Each NE draws 10, GA draws 25 and DE draws 15. All four
// factories and both supply centers stay on, even when idle.
const NIGHT_LOAD: u64 = 46 * 10 + 17 * 25 + 17 * 15 + 4 * 100 + 2 * 50;

fn check_night(w: &World) {
    assert_eq!(w.solar_percent(), 0);
    assert_eq!(w.units().filter(|u| u.discharging()).count(), 3);
    let mut factories = 0;
    let mut towers = 0;
    let mut centers = 0;
    for unit in w.units().filter(|u| u.player() == Player(2)) {
        if unit.is_factory() {
            assert_eq!(w.placed_factory_demand(unit.id()), Some(100));
            assert!(w.power_enabled(unit.id()));
            factories += 1;
        } else if unit.is_supply_center() {
            assert!(w.power_enabled(unit.id()));
            centers += 1;
        } else if unit.lc_guns() != 0 {
            towers += 1;
        } else {
            continue;
        }
        assert!(w.powered(unit.id()));
    }
    assert_eq!((factories, towers, centers), (4, 80, 2));
}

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
        check_night(w);
        let elapsed = w.tick() - opening.world().tick();
        assert_eq!(elapsed, 310);
        let (before, full) = opening.world().lc_energy();
        assert_eq!(w.lc_energy(), (before - elapsed * NIGHT_LOAD, full));
        return Ok(());
    }

    let deployment = Deployment::read(land.clone(), &mission, &data.parameters()?, 12)?;
    let mut game = deployment.start(4)?.with_fog()?;
    let mut host = Host::new(4)?;
    while game.world().tick() < 7300 {
        game.advance(host.seal()?)?;
    }
    let w = game.world();
    check_night(w);
    let (charge, capacity) = w.lc_energy();
    assert_eq!(capacity, 3 * (500 << 14));
    // The first shortfall occurs at phase 198. The 39 panels produce
    // floor((210 - phase) * 100 / 30) each until phase 210.
    let dusk: u64 = (198..210)
        .map(|phase| 64 * (NIGHT_LOAD - 39 * ((210 - phase) * 100 / 30)))
        .sum();
    let dark_ticks = w.tick() - (210 - 96) * 64 + 1;
    assert_eq!(charge, capacity - dusk - dark_ticks * NIGHT_LOAD);
    let bytes = game.save();
    assert_eq!(Session::restore(land, &bytes)?.save(), bytes);
    fs::write(start, bytes)?;
    Ok(())
}
