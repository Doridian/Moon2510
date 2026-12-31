//! Check inherited factory queues against the same public opening at each handoff.
use moon2510::archive::Archive;
use moon2510::deployment::Deployment;
use moon2510::session::Session;
use moon2510::world::Player;
use std::{env, fs, path::PathBuf};

#[test]
#[ignore = "tests/live_docker.py --towers WDFILES"]
fn production_handoff() -> Result<(), Box<dyn std::error::Error>> {
    let folder = PathBuf::from(env::var_os("MOON_TEST_OUTPUT").unwrap());
    let data = Archive::open(&folder)?;
    let (mission, land) = data.mission("aegeansea")?;
    let params = data.parameters()?;
    for (leg, tick, expected) in [
        (0, 390, [0, 0, 0, 0]),
        (1, 690, [0, 0, 2, 0]),
        // Both LC vehicles launch outside their bays under host 3 and survive host 2.
        (2, 1210, [1, 1, 2, 1]),
    ] {
        let bytes = fs::read(folder.join(format!("{leg}-0.save")))?;
        let game = Session::restore(land.clone(), &bytes)?;
        assert_eq!(bytes, game.save());
        let opening = Deployment::read(land.clone(), &mission, &params, 12)?;
        let first = opening.unit_count() as u32;
        assert_eq!(first, 694);
        opening.matching_roster(&game)?;
        let world = game.world();
        assert_eq!(world.tick(), tick);
        let mut survivors = [0u32; 4];
        let mut orders = [0u32; 4];
        let mut factories = [0u32; 4];
        let mut centers = [0u32; 4];
        for unit in world.units() {
            let slot = usize::from(unit.player().0);
            if unit.is_supply_center() {
                assert!(world.power_enabled(unit.id()) && world.powered(unit.id()));
                assert_eq!(unit.tiles().count(), [4, 3, 6, 4][slot]);
                centers[slot] += 1;
            }
            if let Some((count, _)) = unit.production() {
                assert!(world.power_enabled(unit.id()) && world.powered(unit.id()));
                assert_eq!(
                    world.placed_factory_demand(unit.id()),
                    Some(if slot == 2 { 100 } else { 50 })
                );
                assert_eq!(unit.tiles().count(), [5, 4, 9, 5][slot]);
                assert!(
                    unit.tiles()
                        .all(|p| world.unit_at(p).is_some_and(|u| u.id() == unit.id()))
                );
                factories[slot] += 1;
                orders[slot] += u32::from(count);
            }
            if unit.id().get() > first {
                survivors[slot] += 1;
                assert_eq!(unit.shared_anti_air(), slot != 1);
                assert_eq!(unit.self_repair(), u16::from(slot == 2));
            }
        }
        assert_eq!(factories, [3, 3, 4, 3], "tick {tick}");
        assert_eq!(centers, [2; 4], "tick {tick}");
        assert_eq!(survivors, expected, "tick {tick}");
        assert_eq!(world.last_issued(), first + survivors.iter().sum::<u32>());
        for (slot, paid) in [1, 1, 2, 1].into_iter().enumerate() {
            assert_eq!(orders[slot] + survivors[slot], paid);
            assert!(world.placed_design(Player(slot as u8)).is_some());
        }
    }
    Ok(())
}
