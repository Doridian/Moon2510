//! Check inherited factory queues against the same public opening at each handoff.
use moon2510::archive::Archive;
use moon2510::deployment::Deployment;
use moon2510::session::Session;
use moon2510::turns::{Host, MachineId, OrderNo, OrderSource};
use moon2510::world::{Command, FlightPhase, Player, Pos};
use std::{collections::BTreeMap, env, fs, path::PathBuf};

const CAPACITY: [u8; 4] = [100, 60, 100, 100];

#[test]
#[ignore = "tests/live_docker.py --towers WDFILES"]
fn production_handoff() -> Result<(), Box<dyn std::error::Error>> {
    let folder = PathBuf::from(env::var_os("MOON_TEST_OUTPUT").unwrap());
    let data = Archive::open(&folder)?;
    let (mission, land) = data.mission("aegeansea")?;
    let params = data.parameters()?;
    let mut rounds = BTreeMap::new();
    for (leg, tick, expected, income) in [
        (0, 390, [0, 0, 0, 0], [100, 100, 255, 100]),
        (1, 690, [0, 0, 2, 0], [200, 200, 1375, 200]),
        // The first two LC hovercraft survive. Hauling the island's
        // entire 2,040 ore pays for six more, one still in production.
        (2, 1210, [1, 1, 7, 1], [355, 355, 2040, 255]),
    ] {
        let bytes = fs::read(folder.join(format!("{leg}-0.save")))?;
        let game = Session::restore(land.clone(), &bytes)?;
        assert_eq!(bytes, game.save());
        let opening = Deployment::read(land.clone(), &mission, &params, 12)?;
        let first = opening.unit_count() as u32;
        assert_eq!(first, 700);
        opening.matching_roster(&game)?;
        let world = game.world();
        assert_eq!(world.tick(), tick);
        let mut survivors = [0u32; 4];
        let mut orders = [0u32; 4];
        let mut factories = [0u32; 4];
        let mut airfields = [0u32; 4];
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
                assert!(
                    unit.tiles()
                        .all(|p| world.unit_at(p).is_some_and(|u| u.id() == unit.id()))
                );
                if world.is_airfield(unit.id()) {
                    assert_eq!(unit.tiles().count(), if slot == 1 { 4 } else { 6 });
                    assert_eq!(unit.production(), Some((0, 0)));
                    airfields[slot] += 1;
                } else {
                    assert_eq!(unit.tiles().count(), [5, 4, 9, 5][slot]);
                    factories[slot] += 1;
                    orders[slot] += u32::from(count);
                }
            }
            if unit.id().get() > first {
                survivors[slot] += 1;
                assert_eq!(unit.shared_anti_air(), slot != 1);
                assert_eq!(unit.anti_air_damage().is_some(), slot != 1);
                assert_eq!((unit.ammo(), unit.anti_air_ammo()), (None, None));
                // Bots may fire between checkpoints. No courier is
                // produced in this match, so the belt cannot refill.
                let (left, capacity) = unit.placed_ammo().expect("paid vehicle belt");
                assert_eq!(capacity, u16::from(CAPACITY[slot]));
                let previous = rounds.insert(unit.id(), left).unwrap_or(capacity);
                assert!(left <= previous, "tick {tick}, unit {:?}", unit.id());
                assert_eq!(unit.self_repair(), u16::from(slot == 2));
            }
        }
        assert_eq!(factories, [3, 3, 4, 3], "tick {tick}");
        assert_eq!(airfields, [2, 2, 0, 2], "tick {tick}");
        assert_eq!(centers, [2; 4], "tick {tick}");
        assert_eq!(survivors, expected, "tick {tick}");
        assert_eq!(world.last_issued(), first + survivors.iter().sum::<u32>());
        for (slot, cost) in [400, 600, 300, 400].into_iter().enumerate() {
            let player = Player(slot as u8);
            let budget = 600 + income[slot];
            assert_eq!(world.income(player), income[slot]);
            assert_eq!(orders[slot] + survivors[slot], budget / cost);
            assert_eq!(world.credits(player), budget % cost);
            assert!(world.placed_design(player).is_some());
            assert_eq!(world.placed_capacity(player), Some(CAPACITY[slot]));
            assert_eq!(world.placed_aa(player), Some(slot != 1));
        }
    }
    Ok(())
}

#[test]
#[ignore = "tests/live_docker.py --courier WDFILES"]
fn courier_handoff() -> Result<(), Box<dyn std::error::Error>> {
    let folder = PathBuf::from(env::var_os("MOON_TEST_OUTPUT").unwrap());
    let data = Archive::open(&folder)?;
    let (mission, land) = data.mission("aegeansea")?;
    let params = data.parameters()?;
    let load = || Deployment::read(land.clone(), &mission, &params, 12);
    let mut opening = load()?.start(4)?.with_fog()?;
    let sites = [0, 1, 2].map(|slot| {
        let w = opening.world();
        let site = w
            .units()
            .find(|u| u.player() == Player(slot) && w.courier_terms(u.id()).is_some())
            .unwrap();
        assert_eq!(w.courier_terms(site.id()), Some((400, 300)));
        assert_eq!(w.is_airfield(site.id()), slot != 2);
        site.id()
    });
    assert_eq!(sites[0].get(), 697); // Slot 0 orders this airfield through the terminal.
    assert_eq!(opening.world().last_issued(), 700);
    if !folder.join("whole.save").exists() {
        // ED and LC pay in the opening turn. The live UCS order arrives
        // five ticks later and loses fifteen ticks to a power outage.
        let mut host = Host::new(4)?;
        for slot in [1, 2] {
            let mut source = OrderSource::new(MachineId(slot), OrderNo(0))?;
            let unit = sites[usize::from(slot)];
            assert!(host.submit(source.issue(Command::ProduceCourier { unit })?)?);
        }
        opening.advance(host.seal()?)?;
        assert_eq!(opening.world().tick(), 5);
        for &id in &sites[1..] {
            assert!(opening.world().courier_queued(id));
            assert_eq!(
                opening.world().unit(id).unwrap().production(),
                Some((1, 295))
            );
        }
        fs::write(folder.join("courier-start.save"), opening.save())?;
        return Ok(());
    }

    for (leg, tick, remaining, launched) in [
        (0, 290, [20, 10, 10], 0),
        (1, 300, [20, 0, 0], 2),
        (2, 320, [0, 0, 0], 3),
        (3, 420, [0, 0, 0], 3),
        (4, 435, [0, 0, 0], 3),
    ] {
        let bytes = fs::read(folder.join(format!("{leg}-0.save")))?;
        let game = Session::restore(land.clone(), &bytes)?;
        assert_eq!(game.save(), bytes);
        load()?.matching_roster(&game)?;
        let w = game.world();
        assert_eq!(w.tick(), tick);
        for (slot, (&id, left)) in sites.iter().zip(remaining).enumerate() {
            assert_eq!(w.placed_capacity(Player(slot as u8)), Some(CAPACITY[slot]));
            let owner = Player(slot as u8);
            // The human flies a courier. ED starts earning after tick
            // 300. LC uses its first delivery to buy a hovercraft.
            let (income, extra) = match slot {
                0 => (0, 0),
                1 => (if tick >= 320 { 100 } else { 0 }, 0),
                _ => (if tick >= 420 { 255 } else { 100 }, 300),
            };
            assert_eq!(w.income(owner), income);
            assert_eq!(w.credits(owner), 200 + income - extra);
            assert_eq!(w.power_enabled(id), slot != 0 || tick >= 320);
            assert_eq!(w.powered(id), w.power_enabled(id));
            assert_eq!(w.courier_queued(id), left != 0);
            assert_eq!(
                w.unit(id).unwrap().production(),
                Some((u8::from(left != 0), left))
            );
        }
        // The shared LC factory has a lower ID than the dedicated ED
        // airfield. It launches first on the same tick.
        let craft: Vec<_> = w.units().filter(|u| w.placed_courier(u.id())).collect();
        assert_eq!(craft.len(), launched);
        assert_eq!(w.last_issued(), 700 + launched as u32);
        for (unit, (slot, birth)) in craft.into_iter().zip([(2, 300), (1, 300), (0, 320)]) {
            assert_eq!(unit.player(), Player(slot));
            assert!(unit.is_aircraft());
            assert_eq!((unit.weapon_damage(), unit.anti_air_damage()), (None, None));
            assert_eq!((unit.placed_ammo(), unit.flank_ammo()), (None, None));
            assert!(!unit.shared_anti_air());
            assert_eq!(
                (unit.max_hp(), unit.self_repair()),
                (900, u16::from(slot == 2))
            );
            if tick == birth {
                let at = unit.pos();
                let producer = w.unit(sites[usize::from(slot)]).unwrap();
                assert_eq!(unit.flight_phase(), Some(FlightPhase::Grounded));
                assert_eq!(w.courier_load(unit.id()), Some(0));
                assert_eq!(w.courier_service(unit.id()), None);
                assert!(
                    producer
                        .tiles()
                        .any(|p| p.x.abs_diff(at.x) <= 1 && p.y.abs_diff(at.y) <= 1)
                );
            }
            if slot == 0 {
                let plane = unit.id();
                assert_eq!(plane.get(), 703);
                let depot = w.unit_at(Pos { x: 41, y: 175 }).unwrap();
                assert_eq!(depot.id().get(), 691);
                assert!(depot.is_supply_center() && w.powered(depot.id()));
                assert_eq!(depot.player(), unit.player());
                // The first clear tile in row order among the six-step
                // approaches to the north edge of this depot.
                let landing = Pos { x: 38, y: 172 };
                let resolved = w.supply_landing(unit.player(), plane, depot.id());
                if tick == birth {
                    assert_eq!(unit.pos(), Pos { x: 42, y: 166 });
                    assert!(w.standable(landing) && w.unit_at(landing).is_none());
                    assert_eq!(resolved, Some(landing));
                    continue;
                }
                assert_eq!(unit.pos(), landing);
                assert_eq!(unit.flight_phase(), Some(FlightPhase::Grounded));
                assert_eq!(unit.command(), None);
                // Eight ticks up, two straight steps at eight ticks each,
                // four diagonal at eleven, eight down. Touchdown at tick
                // 396 counts toward loading, so tick 435 completes it.
                if tick == 420 {
                    assert_eq!(resolved, Some(landing));
                    assert_eq!(w.courier_service(plane), Some((depot.id(), 25, 40)));
                    assert_eq!(w.courier_load(plane), Some(0));
                } else {
                    assert_eq!(w.courier_service(plane), None);
                    assert_eq!(w.courier_load(plane), Some(500));
                    assert_eq!(resolved, None);
                }
            }
        }
    }
    Ok(())
}
