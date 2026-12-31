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
fn installed_placed_factory_rotations_preserve_their_occupied_tiles() -> io::Result<()> {
    use crate::mission::tests::fixture_with_body;
    let params = installed("Update21.wd")?.parameters()?;
    let land = Land::flat(32, 64).unwrap();
    for (key, cells) in [("UCSBFA", 5), ("EDBFA", 4), ("LCBBF", 9)] {
        let objects = [0, 64, 128, 192].map(|facing| {
            let y = 10 + (facing / 64) * 10;
            let owner = if facing < 128 { 2 } else { 15 };
            format!("12,{y},0,{facing},{owner},100,0,0,-1 {key}")
        });
        let bytes = fixture_with_body(false, &[], &objects.each_ref().map(String::as_bytes));
        let mission = Mission::from_member(&bytes, 0, "Maps\\factory.mis")?;
        let load = || Deployment::read(land.clone(), &mission, &params, 12);
        let game = load()?.start(2)?;
        let saved = game.save();
        let restored = Session::restore(land.clone(), &saved)?;
        assert_eq!(restored.save(), saved);
        let (roster, bearings) = load()?.matching_placements(&restored)?;
        assert_eq!(roster.len(), 4);
        for ((id, _, _), facing) in roster.into_iter().zip([0, 64, 128, 192]) {
            let w = restored.world();
            let u = w.unit(id).unwrap();
            assert_eq!(bearings[&id], facing);
            assert_eq!(
                u.footprint(),
                crate::parameters::placed_factory_shape(key, facing)?
            );
            assert_eq!(u.tiles().count(), cells);
            assert!(u.tiles().all(|p| w.unit_at(p).unwrap().id() == id));
        }
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_placed_factory_collision_does_not_choose_the_owners_product() -> io::Result<()> {
    use crate::mission::tests::fixture_with_body;
    let params = installed("Update21.wd")?.parameters()?;
    let objects = fixture_with_body(
        false,
        &[],
        &[
            b"10,10,0,0,2,100,0,0,-1 EDBST", // tower loses to the LC footprint
            b"12,11,0,0,2,100,0,0,-1 EDUBU1",
            b"10,10,0,64,15,100,0,0,-1 UCSBFA", // fifth tile overlaps the builder
            b"10,8,0,64,15,100,0,0,-1 LCBBF",
            b"15,10,0,64,15,100,0,0,-1 EDBFA", // uses the earlier LC product
            b"18,18,0,64,2,100,0,0,-1 EDBFA",
        ],
    );
    let mission = Mission::from_member(&objects, 0, "Maps\\factory.mis")?;
    let land = Land::flat(32, 64).unwrap();
    let load = || Deployment::read(land.clone(), &mission, &params, 12);
    let game = load()?.start(2)?;
    let restored = Session::restore(land.clone(), &game.save())?;
    let roster = load()?.matching_roster(&restored)?;
    let hulls: Vec<_> = roster.iter().map(|(_, _, a)| a.hull.as_str()).collect();
    assert_eq!(hulls, ["EDUBU1", "LCBBF", "EDBFA", "EDBFA"]);
    let w = restored.world();
    assert_eq!(w.placed_faction(Player(1)), Some(3));
    assert_eq!(w.unit_at(Pos { x: 10, y: 10 }).unwrap().id(), roster[1].0);
    assert_eq!(w.unit(roster[2].0).unwrap().footprint(), Footprint::SINGLE);
    assert_eq!(w.placed_factory_demand(roster[2].0), Some(100));
    assert_eq!(w.unit(roster[3].0).unwrap().tiles().count(), 4);
    Ok(())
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
        assert_eq!(roster.len(), 700);
        assert_eq!(
            w.spare_power(Player(2)),
            Some(if name == "Parameters.wd" { 2975 } else { 2260 })
        );
        assert_eq!(
            w.units()
                .filter(|u| u.is_supply_center() && w.powered(u.id()))
                .count(),
            8
        );
        for (slot, factory, count, terms, capacity) in [
            (0, "UCSBFA", 3, (400, 700), 100),
            (1, "EDBFA", 3, (600, 1200), 60),
            (2, "LCBBF", 4, lc_terms, 100),
            (3, "UCSBFA", 3, (400, 700), 100),
        ] {
            let player = Player(slot);
            assert_eq!(w.credits(player), 600);
            let product = expected(&params, player)?;
            assert_eq!(w.placed_design(player), Some(product.ids));
            assert_eq!(w.placed_faction(player), Some(product.race));
            assert_eq!(w.placed_aa(player), Some(slot != 1));
            assert_eq!(opening.world().placed_capacity(player), Some(capacity));
            assert_eq!(w.placed_capacity(player), Some(capacity));
            let factories: Vec<_> = w
                .units()
                .filter(|u| u.player() == player && u.is_factory() && !w.is_airfield(u.id()))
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
        let mut airfields = [0; 4];
        let courier = if name == "Parameters.wd" { 400 } else { 800 };
        // Check the wrong production order while the owner still has all
        // starting credits, including enough for a base-catalog courier.
        let mut checked = w.clone();
        let before = checked.snapshot();
        for u in w.units().filter(|u| w.is_airfield(u.id())) {
            let id = u.id();
            airfields[usize::from(u.player().0)] += 1;
            assert!(u.is_factory());
            assert_eq!((w.vehicle_cost(id), w.vehicle_ticks(id)), (courier, 300));
            assert_eq!(w.placed_factory_demand(id), Some(50));
            assert!(w.can_switch_power(id) && w.power_enabled(id) && w.powered(id));
            assert_eq!(u.production(), Some((0, 0)));
            assert!(
                checked
                    .issue(u.player(), Command::Produce { unit: id })
                    .is_err()
            );
            assert_eq!(checked.snapshot(), before);
        }
        assert_eq!(airfields, [2, 2, 0, 2]);
        assert_eq!(w.placed_design(Player(4)), None);
        assert_eq!(w.placed_capacity(Player(4)), None);
        // A different product alone must invalidate an otherwise identical
        // opening, even before any factory has accepted its first order.
        let mut other = load()?;
        other.products.insert(3, params.placed_product("EDBFA"));
        assert!(other.matching_roster(&restored).is_err());
        let smaller = load()?.start(2)?;
        assert_eq!(smaller.world().placed_design(Player(2)), None);
        assert_eq!(smaller.world().placed_design(Player(3)), None);
        assert_eq!(smaller.world().placed_capacity(Player(2)), None);
        assert_eq!(smaller.world().placed_capacity(Player(3)), None);
        assert_eq!(load()?.matching_roster(&smaller)?.len(), 443);
        let w = smaller.world();
        assert_eq!(w.units().flat_map(|u| u.tiles()).count(), 544);
        for owner in [Player(0), Player(1)] {
            assert_eq!(
                w.units()
                    .filter(|u| u.player() == owner && w.is_airfield(u.id()))
                    .count(),
                2
            );
        }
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
    assert_eq!(factories.len(), 19);
    let mut paid = BTreeMap::new();
    for &(unit, owner) in &factories {
        if w.is_airfield(unit) {
            continue;
        }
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
    assert_eq!(w.grid_power().len(), 299);
    for &(unit, owner) in &factories {
        assert!(!w.power_enabled(unit) && !w.powered(unit));
        assert_eq!(
            w.placed_factory_demand(unit),
            Some(if owner == Player(2) { 100 } else { 50 })
        );
        if w.is_airfield(unit) {
            let before = w.snapshot();
            assert!(w.issue(owner, Command::ProduceCourier { unit }).is_err());
            assert_eq!(w.snapshot(), before);
        } else {
            assert_eq!(
                w.issue(owner, Command::Produce { unit }),
                Err(Error::NoPower)
            );
        }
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
    assert_eq!(w.grid_power().len(), 314);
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
            .find(|u| u.player() == player && u.is_factory() && !game.world().is_airfield(u.id()))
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
        // No orders after production, so every tank stays idle with a
        // full belt both at launch and across later saves.
        for tank in game.world().units().filter(|u| u.id().get() > last) {
            let rounds = if tank.player() == Player(1) { 60 } else { 100 };
            assert_eq!(tank.placed_ammo(), Some((rounds, rounds)));
        }
        let saved = game.save();
        game = Session::restore(land.clone(), &saved)?;
        assert_eq!(game.save(), saved);
        assert_eq!(load()?.matching_roster(&game)?, opening);
        let w = game.world();
        for &(player, factory, product) in &orders {
            assert_eq!(w.placed_design(player), Some(product.ids));
            let capacity = if player == Player(1) { 60 } else { 100 };
            assert_eq!(w.placed_capacity(player), Some(capacity));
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
            let rounds = u16::from(capacity);
            assert_eq!(tank.placed_ammo(), Some((rounds, rounds)));
            assert_eq!(tank.flank_ammo(), None);
            assert_eq!((tank.ammo(), tank.anti_air_ammo()), (None, None));
            assert_eq!(tank.self_repair(), u16::from(player == Player(2)));
        }
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_aegeansea_dry_bases_warning_does_not_change_the_match() -> io::Result<()> {
    for wd in ["Levels.wd", "update002.wd"] {
        let (mission, land) = installed(wd)?.mission("aegeansea")?;
        for par in ["Parameters.wd", "Update21.wd"] {
            let params = installed(par)?.parameters()?;
            for n in 2..=4 {
                let game = Deployment::read(land.clone(), &mission, &params, 12)?
                    .start(n)?
                    .with_fog()?;
                let before = game.save();
                assert_eq!(
                    game.world().separated_placement_bases(),
                    n == 2,
                    "{wd} / {par} / {n}"
                );
                assert!(!game.finished());
                assert_eq!(before, game.save());
            }
        }
    }
    Ok(())
}
