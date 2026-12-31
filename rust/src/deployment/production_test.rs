use super::*;
use crate::archive::Archive;
use crate::parameters::GroundDesign;
use crate::research::{Mode, Queue};
use crate::turns::{Host, MachineId, OrderSource};
use crate::world::{Command, Error};

fn installed(name: &str) -> io::Result<Archive> {
    let wd = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
    Archive::parse(std::fs::read(wd.join(name))?)
}

fn expected(params: &Parameters, player: Player) -> io::Result<GroundDesign<'_>> {
    let (side, hull, gun) = match player.0 {
        0 | 3 => (1, "UCSUSL1", "UCSWTCH1"),
        1 => (2, "EDUST1", "EDWCA1"),
        2 => (3, "LCULU1", "LCWCH1"),
        _ => unreachable!(),
    };
    params.ground_design(&Queue::new(side, Mode::Skirmish).unwrap(), hull, gun)
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_aegeansea_placed_production_opening() -> io::Result<()> {
    let (mission, land) = installed("Levels.wd")?.mission("aegeansea")?;
    for (name, lc_terms) in [("Parameters.wd", (300, 400)), ("Update21.wd", (400, 500))] {
        let params = installed(name)?.parameters()?;
        let load = || Deployment::read(land.clone(), &mission, &params, 12);
        let deployment = load()?;
        assert_eq!(deployment.slots(), [1, 2, 3, 4]);
        let opening = deployment.start(4)?;
        let bytes = opening.save();
        let restored = Session::restore(land.clone(), &bytes)?;
        assert_eq!(restored.save(), bytes);
        let w = restored.world();
        let roster = load()?.matching_roster(&restored)?;
        for (slot, factory, count, terms) in [
            (0, "UCSBFA", 3, (400, 700)),
            (1, "EDBFA", 3, (600, 1200)),
            (2, "LCBBF", 4, lc_terms),
            (3, "UCSBFA", 3, (400, 700)),
        ] {
            let player = Player(slot);
            assert_eq!(w.credits(player), 600);
            let product = expected(&params, player)?;
            assert_eq!(w.placed_design(player), Some(product.ids));
            assert_eq!(w.placed_faction(player), Some(product.race));
            assert_eq!(w.placed_aa(player), Some(slot != 1));
            let factories: Vec<_> = w
                .units()
                .filter(|u| u.player() == player && u.is_factory())
                .collect();
            assert_eq!(factories.len(), count);
            for u in factories {
                let id = u.id();
                let (_, owner, art) = roster.iter().find(|entry| entry.0 == id).unwrap();
                assert_eq!(*owner, player);
                assert!(art.hull.eq_ignore_ascii_case(factory));
                assert_eq!((w.vehicle_cost(id), w.vehicle_ticks(id)), terms);
                assert_eq!(
                    w.placed_factory_demand(id),
                    Some(if slot == 2 { 100 } else { 50 })
                );
                assert!(w.can_switch_power(id) && w.power_enabled(id) && w.powered(id));
                assert_eq!(u.production(), Some((0, 0)));
            }
        }
        assert_eq!(w.placed_design(Player(4)), None);
        // A different product alone must invalidate an otherwise identical
        // opening, even before any factory has accepted its first order.
        let mut other = load()?;
        other.products.insert(3, params.placed_product("EDBFA"));
        assert!(other.matching_roster(&restored).is_err());
        let smaller = load()?.start(2)?;
        assert_eq!(smaller.world().placed_design(Player(2)), None);
        assert_eq!(smaller.world().placed_design(Player(3)), None);
        load()?.matching_roster(&smaller)?;
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_aegeansea_placed_factory_switches_hold_paid_orders()
-> Result<(), Box<dyn std::error::Error>> {
    let (mission, land) = installed("Levels.wd")?.mission("aegeansea")?;
    let params = installed("Update21.wd")?.parameters()?;
    let (mut w, _) = Deployment::read(land.clone(), &mission, &params, 12)?.deploy(4)?;
    let factories: Vec<_> = w
        .units()
        .filter(|u| u.is_factory())
        .map(|u| (u.id(), u.player()))
        .collect();
    assert_eq!(factories.len(), 13);
    let mut paid = BTreeMap::new();
    for &(unit, owner) in &factories {
        if let std::collections::btree_map::Entry::Vacant(first) = paid.entry(owner.0) {
            w.issue(owner, Command::Produce { unit })?;
            first.insert(unit);
        }
    }
    assert_eq!(paid.len(), 4);
    w.step()?;
    for &(unit, owner) in &factories {
        w.issue(
            owner,
            Command::Power {
                unit,
                enabled: false,
            },
        )?;
    }
    w.step()?;
    let bytes = w.snapshot();
    let mut w = World::restore(land, &bytes)?;
    assert_eq!(w.snapshot(), bytes);
    assert_eq!(w.grid_power().len(), 293);
    for &(unit, owner) in &factories {
        assert!(!w.power_enabled(unit) && !w.powered(unit));
        assert_eq!(
            w.placed_factory_demand(unit),
            Some(if owner == Player(2) { 100 } else { 50 })
        );
        assert_eq!(
            w.issue(owner, Command::Produce { unit }),
            Err(Error::NoPower)
        );
        if paid[&owner.0] == unit {
            assert_eq!(
                w.unit(unit).unwrap().production(),
                Some((1, w.vehicle_ticks(unit) - 1))
            );
        }
        w.issue(
            owner,
            Command::Power {
                unit,
                enabled: true,
            },
        )?;
    }
    w.step()?;
    assert_eq!(w.grid_power().len(), 302);
    for (owner, unit) in paid {
        assert!(w.power_enabled(unit) && w.powered(unit));
        assert_eq!(
            w.unit(unit).unwrap().production(),
            Some((1, w.vehicle_ticks(unit) - 2))
        );
        assert_eq!(w.credits(Player(owner)), 600 - w.vehicle_cost(unit));
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_placed_factories_keep_their_own_power_sources_without_towers() -> io::Result<()> {
    use crate::mission::tests::fixture_with_body;
    let params = installed("Update21.wd")?.parameters()?;
    // Identical factories share a location's coverage but never share
    // power between players. Only the first player owns a source.
    let fixtures: [&[&[u8]]; 3] = [
        &[
            b"8,9,0,64,2,100,0,0,-1 EDBFA",
            b"12,9,0,64,15,100,0,0,-1 EDBFA",
            b"10,13,0,64,2,100,0,0,-1 EDBPP",
        ],
        &[
            b"8,9,0,64,2,100,0,0,-1 UCSBFA",
            b"12,9,0,64,15,100,0,0,-1 UCSBFA",
            b"10,13,0,64,2,100,0,0,-1 UCSBPP",
        ],
        &[
            b"8,9,0,64,2,100,0,0,-1 LCBBF",
            b"12,9,0,64,15,100,0,0,-1 LCBBF",
            b"10,13,0,64,2,100,0,0,-1 LCBPP",
            b"10,15,0,64,2,100,0,0,-1 LCBSB",
        ],
    ];
    for objects in fixtures {
        let bytes = fixture_with_body(false, &[], objects);
        let mission = Mission::from_member(&bytes, 0, "Maps\\factory.mis")?;
        let (w, roster) =
            Deployment::read(Land::flat(32, 64).unwrap(), &mission, &params, 12)?.deploy(2)?;
        assert_eq!(roster.len(), objects.len());
        for &(id, player, _) in &roster[..2] {
            assert!(w.power_enabled(id));
            assert_eq!(w.powered(id), player == Player(0));
        }
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles and run in release for 1200 ticks"]
fn installed_aegeansea_placed_production_launches() -> Result<(), Box<dyn std::error::Error>> {
    let (mission, land) = installed("Levels.wd")?.mission("aegeansea")?;
    let params = installed("Update21.wd")?.parameters()?;
    let load = || Deployment::read(land.clone(), &mission, &params, 12);
    let mut game = load()?.start(4)?;
    let opening = load()?.matching_roster(&game)?;
    let last = game.world().last_issued();
    let mut host = Host::new(4)?;
    let mut orders = Vec::new();
    for player in game.world().players() {
        let unit = game
            .world()
            .units()
            .find(|u| u.player() == player && u.is_factory())
            .unwrap()
            .id();
        let mut source = OrderSource::new(
            MachineId(player.0),
            game.next_sequences()[usize::from(player.0)],
        )?;
        assert!(host.submit(source.issue(Command::Produce { unit })?)?);
        orders.push((player, unit, expected(&params, player)?));
    }
    assert_eq!(orders.len(), 4);
    // Restore while all four orders are paid, then after each set of
    // launches. The two UCS products finish on the same turn.
    for tick in [5, 495, 500, 695, 700, 1195, 1200] {
        while game.world().tick() < tick {
            assert!(!game.finished());
            game.advance(host.seal()?)?;
        }
        let saved = game.save();
        game = Session::restore(land.clone(), &saved)?;
        assert_eq!(game.save(), saved);
        assert_eq!(load()?.matching_roster(&game)?, opening);
        let w = game.world();
        for &(player, factory, product) in &orders {
            assert_eq!(w.placed_design(player), Some(product.ids));
            assert_eq!(w.credits(player), 600 - product.price());
            let left = product.ticks().saturating_sub(u16::try_from(tick)?);
            assert_eq!(
                w.unit(factory).unwrap().production(),
                Some((u8::from(left > 0), left))
            );
            let mut paid = w
                .units()
                .filter(|u| u.id().get() > last && u.player() == player);
            if left > 0 {
                assert!(paid.next().is_none());
                continue;
            }
            let tank = paid.next().expect("paid vehicle at its factory exit");
            assert!(paid.next().is_none());
            assert!(tank.matches_combat(product.product.combat));
            assert_eq!(tank.shared_anti_air(), player != Player(1));
            assert_eq!(tank.anti_air_damage().is_some(), player != Player(1));
            assert_eq!(tank.self_repair(), u16::from(player == Player(2)));
        }
    }
    Ok(())
}
