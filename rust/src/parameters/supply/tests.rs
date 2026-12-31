use super::*;
use crate::eco::startup::audit_with_assets;
use crate::parameters::tests::ed_fixture;

#[test]
fn placed_belts_require_one_external_round_and_the_correct_capacity() -> io::Result<()> {
    // A single gun entry is sufficient for the supply lookup. The hull
    // and ammunition are checked separately when resolving combat.
    let table = |name: &str, capacity, supply, rounds| {
        let mut data = b"PAR\0".to_vec();
        for n in [0u32, 1, 0, 2, 2, 1] {
            data.extend(n.to_le_bytes());
        }
        let mut gun = [0; 37];
        gun[0] = WEAPON;
        gun[23] = rounds;
        gun[26..35].copy_from_slice(&[4, 3, 8, 0, 1, 20, supply, 0, capacity]);
        crate::parameters::tests::entry(&mut data, name.as_bytes(), &gun, Some(b"round"));
        data.extend([0; 8]);
        Parameters::parse(&data)
    };
    for (name, capacity) in [
        ("edcch1", 200),
        ("UCSCSCH1", 200),
        ("LCCCH1", 200),
        ("EDCCA1", 100),
        ("LCCSR1", 90),
        ("LCCSR1", 100),
    ] {
        let params = table(name, capacity, 1, 1)?;
        assert_eq!(u32::from(params.placed_belt(name)?), capacity);
        assert!(table(name, capacity + 1, 1, 1)?.placed_belt(name).is_err());
    }
    for (capacity, supply, rounds) in [
        (200, 0, 1), // autonomous
        (200, 2, 1), // unknown supply mode
        (200, 1, 2), // multiple rounds
        (0, 1, 1),
        (456, 1, 1), // would truncate to 200
    ] {
        let params = table("EDCCH1", capacity, supply, rounds)?;
        assert!(params.placed_belt("EDCCH1").is_err());
    }
    Ok(())
}

#[test]
fn load_requires_a_complete_affordable_magazine() {
    let mut profile = SupplyAmmo {
        gun: "gun",
        ammo: "round",
        capacity: 10,
        rounds: 2,
        price: 5,
        weight: 3,
    };
    let load = SupplyLoad {
        rounds: 8,
        weight: 24,
        price: 40,
    };
    assert_eq!(profile.load(2, 24, 40), Some(load));
    assert_eq!(profile.load(2, 23, 40), None);
    assert_eq!(profile.load(2, 24, 39), None);
    assert_eq!(profile.load(10, 24, 40), None);
    assert_eq!(profile.load(11, 24, 40), None);
    profile.price = u32::MAX;
    assert_eq!(profile.load(0, 100, u32::MAX), None);
    profile.price = 0;
    profile.weight = u16::MAX;
    assert_eq!(profile.load(0, u16::MAX, 0), None);
}

#[test]
fn selected_gun_and_round_must_fit_the_installed_product() -> io::Result<()> {
    let q = Queue::new(2, Mode::Campaign).unwrap();
    let mut bytes = ed_fixture();
    let at = bytes.windows(5).rposition(|v| v == b"round").unwrap() + 5 + 8 + 36;
    let field = |n: usize| at + 4 * n;
    bytes[field(4)..field(5)].copy_from_slice(&3u32.to_le_bytes());
    bytes[field(23)..field(24)].copy_from_slice(&4u32.to_le_bytes());
    let p = Parameters::parse(&bytes)?;
    let d = p.ground_design(&q, "hull", "gun")?;
    let profile = p.ground_supply(&d)?.unwrap();
    assert_eq!(
        (
            profile.capacity,
            profile.rounds,
            profile.price,
            profile.weight
        ),
        (50, 1, 3, 4)
    );
    assert_eq!(profile.ammo, d.ammo);
    let mut stale = d;
    stale.ammo = "other";
    assert!(p.ground_supply(&stale).is_err());
    stale = d;
    stale.product.price += 1;
    assert!(p.ground_supply(&stale).is_err());
    for (index, value) in [(23, u32::MAX), (4, u32::MAX)] {
        let mut broken = bytes.clone();
        broken[field(index)..field(index + 1)].copy_from_slice(&value.to_le_bytes());
        let db = Parameters::parse(&broken)?;
        assert!(db.ground_supply(&d).is_err());
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_ed_supply_permissions_and_ammunition() -> io::Result<()> {
    let dir = std::env::var_os("MOON_WD").unwrap();
    let data = Archive::open(std::path::Path::new(&dir))?;
    let p = data.parameters()?;
    let mut q = Queue::new(2, Mode::Campaign).unwrap();
    let (map, _) = data.mission("!ds_edmission7")?;
    let script = data.script("ls_ed_m07")?;
    let mut opening = audit_with_assets(&script, &map, &p, &data)?;
    let supply = p.ed_supply(&data, &script, &opening, &q)?.unwrap();
    let (first, _) = data.mission("!ds_edmission1")?;
    let first_script = data.script("ls_ed_m01")?;
    let raid = audit_with_assets(&first_script, &first, &p, &data)?;
    assert_eq!(p.ed_supply(&data, &first_script, &raid, &q)?, Some(supply));
    assert_eq!(
        (
            supply.center_price(),
            supply.center_ticks(),
            supply.center_demand()
        ),
        (1500, 500, 50)
    );
    assert_ne!(supply.center_footprint(), Footprint::SINGLE);
    assert_eq!(
        (supply.courier_price(), supply.courier_ticks(), supply.room),
        (800, 300, 500)
    );
    for (key, combat, n) in [
        (ED_SUPPLY_CENTER, supply.center.combat, 1),
        (ED_COURIER, supply.courier.combat, 2),
    ] {
        let units = map
            .placements()
            .iter()
            .filter(|u| u.player == 2 && u.entry == key)
            .collect::<Vec<_>>();
        assert_eq!(units.len(), n);
        for u in units {
            assert_eq!(p.placed_combat(u)?, combat);
        }
    }
    assert_eq!(opening.spawns.len(), 45);
    for u in &opening.spawns {
        let count = |gun| {
            u.parts
                .iter()
                .flatten()
                .filter(|part| part.as_str() == gun)
                .count()
        };
        assert_eq!(count("EDWHC2"), if u.hull == "EDUBT2" { 2 } else { 1 });
        assert_eq!(count(ED7_ROCKET), 1);
    }
    for (a, key, rounds) in [
        (supply.light, "MIS_SC1", 1),
        (supply.heavy, "MIS_HC1", 2),
        (supply.rockets, "MIS_SR1", 2),
    ] {
        assert_eq!((a.ammo, a.rounds, a.price, a.weight), (key, rounds, 0, 1));
        assert_eq!(a.capacity, if rounds == 1 { 60 } else { 100 });
        assert_eq!(a.load(0, supply.room, 0).unwrap().weight, a.capacity);
    }
    let d = p.ground_design(&q, "EDUST1", "EDWCA1")?;
    assert_eq!(p.ground_supply(&d)?.unwrap().ammo, supply.light.ammo);
    let (recipe, aa) = p.ed7_loadout()?;
    assert!(recipe.vehicle.combat.weapon.unwrap().magazine.is_some());
    assert_eq!(aa.rounds, supply.rockets.rounds);
    let grants = p.prerequisites("MIS_HC2").unwrap();
    assert!(!grants.is_empty());
    for &id in grants {
        q.enqueue(p.research_items(), id).unwrap();
    }
    assert_eq!(p.ed_supply(&data, &script, &opening, &q)?, Some(supply));
    for &id in grants {
        q.grant(p.research_items(), id).unwrap();
    }
    assert_eq!(
        p.ed_supply(&data, &script, &opening, &q)?
            .unwrap()
            .heavy
            .ammo,
        "MIS_HC2"
    );
    for item in p.research_items() {
        q.grant(p.research_items(), item.id).unwrap();
    }
    let upgraded = p.ed_supply(&data, &script, &opening, &q)?.unwrap();
    assert_eq!(
        [
            upgraded.light.ammo,
            upgraded.heavy.ammo,
            upgraded.rockets.ammo
        ],
        ["MIS_SC4", "MIS_HC4", "MIS_SR4"]
    );
    let laser = p.ground_design(&q, "EDUHT3", "EDWHL3")?;
    assert!(p.ground_supply(&laser)?.is_none());
    let mut artillery = false;
    for d in p.ground_designs(&q)? {
        let ammo = p.ground_supply(&d)?;
        if d.weapon == "EDWART" {
            artillery = true;
            let load = ammo.unwrap().load(0, 0, 0).unwrap();
            assert_eq!(
                load,
                SupplyLoad {
                    rounds: 160,
                    price: 0,
                    weight: 0
                }
            );
        }
        assert_eq!(
            ammo.is_some(),
            d.product.combat.weapon.unwrap().magazine.is_none(),
            "{}",
            d.weapon
        );
        if let Some(load) = ammo {
            assert_eq!(
                (load.gun, load.ammo, load.rounds),
                (d.weapon, d.ammo, d.rounds())
            );
        }
    }
    assert!(artillery);
    let other = Queue::new(1, Mode::Campaign).unwrap();
    assert!(p.ed_supply(&data, &script, &opening, &other).is_err());
    for call in opening.calls.iter_mut().filter(|c| c.native == 506) {
        call.args[2] = 0;
    }
    assert!(p.ed_supply(&data, &script, &opening, &q)?.is_none());
    opening.unsupported = Some(1);
    assert!(p.ed_supply(&data, &script, &opening, &q).is_err());
    Ok(())
}
