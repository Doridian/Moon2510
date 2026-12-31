use super::*;
use crate::eco::startup::audit_with_assets;
use crate::parameters::tests::ed_fixture;

#[test]
fn placed_belts_require_one_external_round_and_the_correct_capacity() -> io::Result<()> {
    let table = |name: &str, ammo: &str, capacity, supply, rounds| {
        let mut data = b"PAR\0".to_vec();
        for n in [0u32, 2, 0, 2, 2, 1] {
            data.extend(n.to_le_bytes());
        }
        let mut gun = [0; 37];
        gun[0] = WEAPON;
        gun[23] = rounds;
        gun[26..35].copy_from_slice(&[4, 3, 8, 0, 1, 20, supply, 0, capacity]);
        crate::parameters::tests::entry(&mut data, name.as_bytes(), &gun, Some(ammo.as_bytes()));
        for n in [0u32, 3, 1] {
            data.extend(n.to_le_bytes());
        }
        let mut shot = [0; 36];
        shot[0] = AMMUNITION;
        shot[23] = 1;
        crate::parameters::tests::entry(&mut data, ammo.as_bytes(), &shot, None);
        data.extend([0; 8]);
        Parameters::parse(&data)
    };
    for (name, ammo, capacity) in [
        ("edcch1", "mis_ch1", 200),
        ("UCSCSCH1", "MIS_CH1", 200),
        ("LCCCH1", "MIS_CH1", 200),
        ("EDCCA1", "MIS_SC1", 100),
        ("LCCSR1", "MIS_SR1", 90),
        ("LCCSR1", "MIS_SR1", 100),
        ("UCSWTCH1", "MIS_CH1", 100),
        ("LCWCH1", "MIS_CH1", 100),
        ("EDWCA1", "MIS_SC1", 60),
    ] {
        let mut params = table(name, ammo, capacity, 1, 1)?;
        assert_eq!(u32::from(params.placed_belt(name)?), capacity);
        assert!(
            table(name, ammo, capacity + 1, 1, 1)?
                .placed_belt(name)
                .is_err()
        );
        let key = ammo.to_ascii_lowercase();
        for (price, weight) in [(1, 1), (0, 0), (0, 2)] {
            params
                .entries
                .get_mut(&key)
                .unwrap()
                .as_mut()
                .unwrap()
                .supply = Some(Part::Round { price, weight });
            assert!(params.placed_belt(name).is_err());
        }
    }
    for (capacity, supply, rounds) in [
        (200, 0, 1), // autonomous
        (200, 2, 1), // unknown supply mode
        (200, 1, 2), // multiple rounds
        (0, 1, 1),
        (456, 1, 1), // would truncate to 200
    ] {
        let params = table("EDCCH1", "MIS_CH1", capacity, supply, rounds)?;
        assert!(params.placed_belt("EDCCH1").is_err());
    }
    let swapped = table("EDWCA1", "MIS_CH1", 60, 1, 1)?;
    assert!(swapped.placed_belt("EDWCA1").is_err());
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_placed_deliveries_use_free_unit_weight_rounds() -> io::Result<()> {
    let dir = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
    for version in [
        "Parameters.wd",
        "Update001.wd",
        "update002.wd",
        "Update21.wd",
    ] {
        let mut params = Archive::parse(std::fs::read(dir.join(version))?)?.parameters()?;
        for (gun, capacity) in [
            ("EDCCH1", 200),
            ("UCSCSCH1", 200),
            ("LCCCH1", 200),
            ("EDCCA1", 100),
            ("LCCSR1", if version == "Update21.wd" { 90 } else { 100 }),
        ] {
            assert_eq!(params.placed_belt(gun)?, capacity, "{version} {gun}");
        }
        for (factory, capacity) in [("UCSBFA", 100), ("EDBFA", 60), ("LCBBF", 100)] {
            let product = params.placed_product(factory)?.unwrap();
            assert_eq!(product.capacity, Some(capacity), "{version} {factory}");
        }
        // The same crate of chain gun rounds supplies vehicles and towers.
        let round = params.entries.get_mut("mis_ch1").unwrap().as_mut().unwrap();
        round.supply = Some(Part::Round {
            price: 0,
            weight: 2,
        });
        assert!(params.placed_belt("EDCCH1").is_err());
        assert!(params.placed_product("UCSBFA").is_err());
        assert!(params.placed_product("LCBBF").is_err());
        assert_eq!(params.placed_product("EDBFA")?.unwrap().capacity, Some(60));
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_vehicle_belts_require_a_complete_mount_and_stock_rounds() -> io::Result<()> {
    let dir = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
    let data = Archive::open(&dir)?;
    let (mission, _) = data.mission("marenectaris")?;
    let mut vehicle = mission
        .placements()
        .iter()
        .find(|p| p.entry.eq_ignore_ascii_case("LCUFG3"))
        .unwrap()
        .clone();
    let mut params = data.parameters()?;
    let check = |p: &Parameters, v: &Placement| p.placed_vehicle_belt(v, p.placed_combat(v)?);
    vehicle.parts[1].make_ascii_lowercase();
    let capacity = check(&params, &vehicle)?.unwrap();
    assert!(matches!(capacity, 100 | 110));
    let mut custom = vehicle.clone();
    custom.parts[3] = "LCWSL2".into();
    assert_eq!(check(&params, &custom)?, None);
    custom.parts.pop();
    assert_eq!(check(&params, &custom)?, None);

    let mount = |p: &mut Parameters, capacity| {
        p.entries
            .get_mut("lcwsr3")
            .unwrap()
            .as_mut()
            .unwrap()
            .supply = Some(Part::Magazine(capacity));
    };
    mount(&mut params, if capacity == 110 { 100 } else { 110 });
    assert!(check(&params, &vehicle).is_err());
    mount(&mut params, u32::from(capacity));
    let rocket = params.entries.get_mut("mis_sr1").unwrap().as_mut().unwrap();
    rocket.supply = Some(Part::Round {
        price: 1,
        weight: 1,
    });
    assert!(check(&params, &vehicle).is_err());

    let cannon = mission
        .placements()
        .iter()
        .find(|p| {
            p.parts
                .first()
                .is_some_and(|key| key.eq_ignore_ascii_case("UCSWTSC2"))
        })
        .unwrap();
    assert!(matches!(check(&params, cannon)?, Some(120 | 200)));
    let gun = params
        .entries
        .get_mut("ucswtsc2")
        .unwrap()
        .as_mut()
        .unwrap();
    let Stats::Mount { count, .. } = &mut gun.stats else {
        unreachable!()
    };
    *count = 1;
    assert!(check(&params, cannon).is_err());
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
    assert_eq!(p.product_belt(&d)?, None);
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
