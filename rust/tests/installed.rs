//! Local smoke test. Only the user supplies WD archives. The suite never
//! extracts a map, writes a recording, or includes game data in a fixture.
use moon2510::archive::Archive;
use moon2510::deployment::Deployment;
use moon2510::session::Session;
use moon2510::skirmish;
use moon2510::turns::{Host, MachineId, OrderNo, OrderSource};
use moon2510::world::{Player, Pos};
use std::{env, error::Error, fs, path::Path};

#[test]
#[ignore = "set MOON_ARCHIVES to the platform path list of local level archives"]
fn installed_missions() -> Result<(), Box<dyn Error>> {
    let archives = env::var_os("MOON_ARCHIVES").ok_or("missing MOON_ARCHIVES")?;
    let mut pairs = 0;
    let mut bridge_tiles = 0;
    let mut deployed = 0;
    let mut spawned = 0;
    let mut ships = 0;
    let mut aircraft = 0;
    let mut air_defenses = 0;
    let mut unarmed = 0;
    let mut wet_hovercraft = 0;
    let mut terrain_starts = 0;
    let params = match env::var_os("MOON_PARAMETERS") {
        // Check either the original game on its own or a complete installed
        // overlay. An update archive can contain only a subset of the meshes.
        Some(path) if Path::new(&path).is_dir() => {
            Some(Archive::open(Path::new(&path))?.parameters()?)
        }
        Some(path) => Some(Archive::parse(fs::read(path)?)?.parameters()?),
        None => None,
    };
    let mut skirmishes = 0;
    for path in env::split_paths(&archives) {
        let archive = Archive::parse(fs::read(path)?)?;
        for name in archive.missions() {
            let (mission, land) = archive.mission(name)?;
            assert!(
                land.bridges().eq(mission.bridges()),
                "bridge overlay in {name}"
            );
            for tile in mission.bridges() {
                assert_eq!(land.bridge(tile.x, tile.y), Some(tile), "{name}");
                assert!(land.point(tile.x, tile.y).is_some(), "{name}");
            }
            bridge_tiles += mission.bridges().len();
            pairs += 1;
            let starts: Vec<_> = mission
                .starts()
                .iter()
                .map(|s| Pos { x: s.x, y: s.y })
                .collect();
            if starts.len() < 2 {
                continue;
            }
            if let Some(p) = &params {
                let deployment = Deployment::read(land.clone(), &mission, p, 12)?;
                if deployment.slots().len() >= 2 {
                    let count = deployment.slots().len() as u8;
                    let n = deployment.unit_count();
                    let mut deployed_game = deployment.start(count)?;
                    let world = deployed_game.world();
                    assert_eq!(world.units().count(), n);
                    assert_eq!(world.players().count(), usize::from(count));
                    for unit in world.units().filter(|u| !u.is_factory()) {
                        assert!(
                            world.can_stand(unit, unit.pos()),
                            "initial terrain in {name}"
                        );
                        assert_eq!(
                            unit.can_attack_ground(),
                            unit.weapon_damage().is_some(),
                            "incorrect ground weapon on {:?} in {name}",
                            unit.id()
                        );
                        if unit.anti_air_damage().is_some() {
                            air_defenses += 1;
                            assert_eq!(unit.anti_air_reload(), Some(0));
                        } else if unit.weapon_damage().is_none() {
                            unarmed += 1;
                        }
                        if unit.is_aircraft() {
                            assert!(world.standable(unit.pos()), "wet aircraft in {name}");
                            assert!(!unit.airborne(), "airborne at spawn in {name}");
                            aircraft += 1;
                        } else if unit.is_ship() {
                            assert!(!world.standable(unit.pos()), "dry ship in {name}");
                            ships += 1;
                        } else if !world.standable(unit.pos()) {
                            wet_hovercraft += 1;
                        } else if world.step_ticks(unit) != unit.travel_ticks() {
                            terrain_starts += 1;
                            assert_eq!(
                                u32::from(world.diagonal_ticks(unit)),
                                u32::from(world.step_ticks(unit)) * 11 / 8
                            );
                        }
                    }
                    check_resume(&mut deployed_game, count)?;
                    deployed += 1;
                    spawned += n;
                }
            }
            let mut game = skirmish::start_match(land, 2, Some(&starts), 12)?;
            check_resume(&mut game, 2)?;
            skirmishes += 1;
        }
    }
    eprintln!(
        "Checked {pairs} mission and terrain pairs, {bridge_tiles} bridge tiles, resumed {skirmishes} skirmishes"
    );
    if params.is_some() {
        eprintln!(
            "Loaded {spawned} vehicles and factories in {deployed} deployments, including {terrain_starts} vehicles with terrain-specific land timing, {ships} ships, {wet_hovercraft} hovercraft on water, {aircraft} aircraft, {air_defenses} units with anti-air weapons and {unarmed} unarmed vehicles"
        );
    }
    assert!(skirmishes > 0, "no playable starting positions found");
    Ok(())
}

fn check_resume(game: &mut Session, count: u8) -> Result<(), Box<dyn Error>> {
    let mut host = Host::new(count)?;
    for m in 0..count {
        let mut source = OrderSource::new(MachineId(m), OrderNo(0))?;
        for cmd in skirmish::bot(game.world(), Player(m)) {
            host.submit(source.issue(cmd)?)?;
        }
    }
    game.advance(host.seal()?)?;
    let mut resumed = Session::restore(game.world().land().clone(), &game.save())?;
    let turn = host.seal()?;
    assert_eq!(game.advance(turn.clone())?, resumed.advance(turn)?);
    assert_eq!(game.save(), resumed.save());

    Ok(())
}
