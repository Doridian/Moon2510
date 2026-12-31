use super::*;
use crate::{archive::Archive, parameters::tests::ed_fixture, research::Mode};

#[test]
fn placed_factory_shapes_are_specific_to_the_faction() -> io::Result<()> {
    let single = placed_factory_shape("factory", 128)?;
    assert_eq!(single, Footprint::SINGLE);
    for side in 0..=4 {
        assert_eq!(valid_factory_shape(side, single), (1..=3).contains(&side));
    }
    for (facing, extra) in [(0, (1, -2)), (64, (2, 1)), (128, (-1, 2)), (192, (-2, -1))] {
        for (key, faction, cells) in [("ucsbfa", 1, 5), ("edbfa", 2, 4), ("lcbbf", 3, 9)] {
            let shape = placed_factory_shape(key, facing)?;
            assert_eq!(shape.offsets().count(), cells);
            assert_eq!(shape, placed_factory_shape(key, facing + 63)?);
            if faction == 1 {
                assert!(shape.offsets().any(|p| p == extra));
            }
            for side in 0..=4 {
                assert_eq!(valid_factory_shape(side, shape), side == faction);
            }
        }
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_placed_factory_shapes_match_each_mesh_rotation() -> io::Result<()> {
    let dir = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
    let data = Archive::open(&dir)?;
    for version in [
        "Parameters.wd",
        "Update001.wd",
        "update002.wd",
        "Update21.wd",
    ] {
        let p = Archive::parse(std::fs::read(dir.join(version))?)?.parameters()?;
        for (key, side, _) in FACTORIES {
            assert_eq!(p.factory_side(key), Some(u32::from(side)));
            let mesh = data.mesh(p.mesh_name(key).unwrap())?;
            for facing in [0, 64, 128, 192] {
                assert_eq!(
                    placed_factory_shape(key, facing)?,
                    mesh.footprint(facing)?,
                    "{version} {key} facing {facing}"
                );
            }
        }
    }
    Ok(())
}

#[test]
fn factory_demand_requires_an_opening_product() -> io::Result<()> {
    let mut bytes = ed_fixture();
    let p = Parameters::parse(&bytes)?;
    assert_eq!(p.base_power("factory")?.demand, 12);
    assert!(p.placed_product("factory")?.is_none());

    // Give the synthetic vehicle and gun the ED opening design names.
    for (old, new) in [("hull", "EDUST1"), ("gun", "EDWCA1")] {
        let i = bytes
            .windows(old.len())
            .position(|s| s == old.as_bytes())
            .unwrap();
        bytes[i - 4..i].copy_from_slice(&(new.len() as u32).to_le_bytes());
        bytes.splice(i..i + old.len(), new.bytes());
    }
    let mut p = Parameters::parse(&bytes)?;
    assert!(p.placed_product("factory").is_err());
    let factory = p.entries.get_mut("factory").unwrap().as_mut().unwrap();
    factory.power.as_mut().unwrap().demand = 50;
    assert_eq!(p.placed_product("factory")?.unwrap().side, 2);
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_placed_factory_demand_matches_each_faction() -> io::Result<()> {
    let dir = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
    for version in [
        "Parameters.wd",
        "Update001.wd",
        "update002.wd",
        "Update21.wd",
    ] {
        let mut p = Archive::parse(std::fs::read(dir.join(version))?)?.parameters()?;
        for (factory, side, demand) in [("ucsbfa", 1, 50), ("edbfa", 2, 50), ("lcbbf", 3, 100)] {
            let product = p.placed_product(factory)?.unwrap();
            assert_eq!(
                (product.side, product.demand()),
                (side, demand),
                "{version} {factory}"
            );
            assert_eq!(p.base_power(factory)?.demand, demand, "{version} {factory}");
            let site = p.entries.get_mut(factory).unwrap().as_mut().unwrap();
            site.power.as_mut().unwrap().demand = 0;
            assert!(p.placed_product(factory).is_err(), "{version} {factory}");
        }
    }
    Ok(())
}

#[test]
fn primary_mount_and_no_fallback() -> io::Result<()> {
    let p = Parameters::parse(&ed_fixture())?;
    let q = Queue::new(2, Mode::Campaign).unwrap();
    assert_eq!(p.ground_designs(&q)?.count(), 1);
    let d = p.ground_design(&q, "HULL", "GuN")?;
    assert_eq!((d.hull, d.weapon, d.ammo), ("hull", "gun", "round"));
    assert_eq!(d.ids, [9 << 16, 14 << 16]);
    assert_eq!(p.ground_names(d.ids)?, (d.hull, d.weapon));
    assert_eq!(
        (d.price(), d.ticks(), d.max_hp(), d.armor()),
        (73, 321, 150, 0)
    );
    assert_eq!(
        (d.damage(), d.rounds(), d.delay(), d.range()),
        (18, 1, 7, 5)
    );
    assert_eq!(d.product.combat.sight, 3);
    assert!(d.product.combat.shield.is_none());
    for (hull, gun) in [
        ("builder", "gun"),
        ("hull", "wrong_mask"),
        ("truck", "gun"),
        ("hull", "round"),
        ("hull", "EDSCA1"),
        ("gun", "hull"),
    ] {
        assert!(p.ground_design(&q, hull, gun).is_err());
    }
    for ids in [
        [d.ids[1], d.ids[0]],
        [d.ids[0], 13 << 16],
        [d.ids[0] + 1, d.ids[1]],
        [u32::MAX; 2],
    ] {
        assert!(p.ground_names(ids).is_err());
        assert!(p.ground_design_by_id(&q, ids).is_err());
    }
    for race in [1, 3] {
        let other = Queue::new(race, Mode::Campaign).unwrap();
        assert!(p.ground_designs(&other)?.next().is_none());
        assert!(p.ground_design_by_id(&other, d.ids).is_err());
    }
    Ok(())
}

#[test]
fn target_mask_is_independent_of_damage_and_air_only_is_excluded() -> io::Result<()> {
    let mut bytes = ed_fixture();
    // Field 24 is the fixture gun's ammunition reference, followed by
    // two fixed-size words before the field 27 target flags.
    let at = bytes.windows(5).position(|v| v == b"ROUND").unwrap() + 5 + 8;
    let q = Queue::new(2, Mode::Campaign).unwrap();
    let params = Parameters::parse(&bytes)?;
    let ground = params.ground_design(&q, "hull", "gun")?;
    assert!(!ground.can_attack_air());
    for targets in [0u32, 1, 2, 3, 0x8000_0001, 0x8000_0003] {
        bytes[at..at + 4].copy_from_slice(&targets.to_le_bytes());
        let p = Parameters::parse(&bytes)?;
        if targets & 1 == 0 {
            assert!(p.ground_designs(&q)?.next().is_none());
            assert!(p.ground_design(&q, "hull", "gun").is_err());
            assert!(p.ground_design_by_id(&q, ground.ids).is_err());
            assert!(p.installed_ground_designs(ground.ids).is_err());
            continue;
        }
        let loaded = p.ground_design_by_id(&q, ground.ids)?;
        assert_eq!(loaded.product, ground.product);
        assert_eq!(loaded.can_attack_air(), targets & 2 != 0);
        let saved = p.installed_ground_designs(ground.ids)?.next().unwrap();
        assert_eq!(saved.can_attack_air(), loaded.can_attack_air());
        assert_eq!(saved.product, loaded.product);
    }
    Ok(())
}

#[test]
fn invalid_parts_are_excluded() -> io::Result<()> {
    let q = Queue::new(2, Mode::Campaign).unwrap();
    for case in 0..9 {
        let mut p = Parameters::parse(&ed_fixture())?;
        let ids = p.ground_design(&q, "hull", "gun")?.ids;
        let hull = p.entries.get_mut("hull").unwrap().as_mut().unwrap();
        match case {
            0 => hull.kind = super::super::BUILDER,
            1 => hull.moves = Some(3 << 3),
            2 => hull.production = Some((u32::MAX, 1)),
            3 => hull.production = Some((1, u16::MAX.into())),
            4 => hull.production = Some((0, 1)),
            _ => {
                let part = p.entries.get_mut("gun").unwrap().as_mut().unwrap();
                let Stats::Mount {
                    ammo,
                    targets,
                    kind,
                    count,
                    ..
                } = &mut part.stats
                else {
                    panic!()
                };
                match case {
                    5 => *targets = super::super::AIR,
                    6 => *kind = 12,
                    7 => *count = 0,
                    _ => *ammo = "absent".into(),
                }
            }
        }
        assert!(p.ground_designs(&q)?.next().is_none(), "{case}");
        assert!(p.ground_names(ids).is_err(), "{case}");
        assert!(p.ground_design(&q, "hull", "gun").is_err(), "{case}");
    }
    Ok(())
}

fn installed() -> io::Result<Parameters> {
    let dir = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
    Archive::open(&dir)?.parameters()
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_ground_catalog_roundtrips() -> io::Result<()> {
    let p = installed()?;
    let items = p.research_items();
    for (race, empty, trained) in [(1, 2, 23), (2, 2, 26), (3, 4, 11)] {
        let mut q = Queue::new(race, Mode::Campaign).unwrap();
        let mut initial = Vec::new();
        for expected in [empty, trained] {
            let mut ids = BTreeSet::new();
            let restored = Queue::decode(&q.encode(), items)?;
            for d in p.ground_designs(&q)? {
                assert!(ids.insert(d.ids));
                assert_eq!(d.race, race);
                let copy = p.ground_design_by_id(&restored, d.ids)?;
                assert_eq!(
                    (copy.hull, copy.weapon, copy.ammo),
                    (d.hull, d.weapon, d.ammo)
                );
                assert_eq!(copy.product, d.product);
                let named = p.ground_design(&q, d.hull, d.weapon)?;
                assert_eq!(named.can_attack_air(), d.can_attack_air());
                assert_eq!(copy.can_attack_air(), d.can_attack_air());
                assert!(p.installed_ground_designs(d.ids)?.any(|v| v.race == race
                    && v.ammo == d.ammo
                    && v.can_attack_air() == d.can_attack_air()
                    && v.product == d.product));
                assert_eq!(p.ground_names(d.ids)?, (d.hull, d.weapon));
                assert!(p.mesh_name(d.hull).is_some() && p.mesh_name(d.weapon).is_some());
                assert!(p.design_status(d.ammo, &q)?.unwrap().best);
            }
            assert_eq!(ids.len(), expected);
            if expected == empty {
                initial.extend(ids);
                for item in items {
                    if q.is_enabled(items, item.id) {
                        q.grant(items, item.id).unwrap();
                    }
                }
            } else {
                for id in &initial {
                    assert!(p.ground_design_by_id(&q, *id).is_err());
                    assert!(p.ground_names(*id).is_ok());
                }
            }
        }
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_target_domains_match_placement_guns_at_every_ammo_level() -> io::Result<()> {
    use crate::world::AirWeapon;
    let p = installed()?;
    // Include superseded and script-gated designs which an opening or
    // fully researched queue would miss. Replay needs every ammo level.
    let pairs = p
        .candidates(None, |_, _, _| true)?
        .map(|d| d.ids)
        .collect::<BTreeSet<_>>();
    let mut counts = [[0; 2]; 3];
    for ids in pairs {
        for d in p.installed_ground_designs(ids)? {
            let expected = p.air_weapon(&[d.weapon.to_owned()])?;
            assert_eq!(
                expected,
                if d.can_attack_air() {
                    AirWeapon::Shared
                } else {
                    AirWeapon::None
                },
                "{} / {} / {}",
                d.hull,
                d.weapon,
                d.ammo
            );
            let stats = &p.object(d.weapon).unwrap().stats;
            assert_eq!(
                p.weapon_with_ammo(stats, AIR, Some(d.ammo))?,
                d.can_attack_air().then_some(d.gun())
            );
            counts[usize::from(d.race - 1)][usize::from(d.can_attack_air())] += 1;
        }
    }
    // Ground-only and dual-purpose variants in UCS, ED, LC order.
    assert_eq!(counts, [[175, 352], [144, 288], [1, 272]]);
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_mobile_artillery_needs_a_fitting_hull() -> io::Result<()> {
    let p = installed()?;
    let items = p.research_items();
    let mut q = Queue::new(2, Mode::Campaign).unwrap();
    let artillery = p.research_named("RES_ED_MOBART").unwrap().id;
    let tank = p.research_named("RES_ED_UHT1").unwrap().id;
    q.enqueue(items, artillery).unwrap();
    q.enqueue(items, tank).unwrap();
    assert!(p.ground_design(&q, "EDUHT1", "EDWART").is_err());
    let mut credits = [100_000, 0, 0, 0];
    for _ in 0..60_000 {
        if q.tick([1, 0, 0, 0], &mut credits) == Some(artillery) {
            break;
        }
    }
    assert!(q.has(artillery));
    assert!(p.design_status("edwart", &q)?.unwrap().best);
    assert!(!p.ground_designs(&q)?.any(|d| d.weapon == "EDWART"));
    for _ in 0..30_000 {
        if q.tick([1, 0, 0, 0], &mut credits) == Some(tank) {
            break;
        }
    }
    let d = p.ground_design(&q, "eduht1", "edwart")?;
    assert_eq!(d.ammo, "MIS_EDG1");
    assert_eq!((d.price(), d.ticks()), (2000, 2400));
    assert_eq!(
        (d.range(), d.damage(), d.rounds(), d.delay()),
        (18, 130, 2, 13)
    );
    assert!(p.ground_design(&q, "edust1", "edwart").is_err());
    assert!(p.ground_design(&q, "eduht1", "UCSWDHG1").is_err());
    Ok(())
}

#[test]
fn ammunition_upgrade_changes_combat_but_not_entry_ids() -> io::Result<()> {
    use crate::parameters::{AMMUNITION, research::test_table, tests::entry};
    let mut b = ed_fixture();
    let mut table = Vec::new();
    test_table(&mut table);
    b.truncate(b.len() - table.len());
    // The fixture ends with a shared ammunition group named "round".
    let name = b.windows(5).rposition(|s| s == b"round").unwrap();
    b[name - 8..name - 4].copy_from_slice(&2u32.to_le_bytes());
    let mut ammo = [0; 36];
    ammo[0] = AMMUNITION;
    ammo[29] = 3;
    ammo[33] = 26;
    let needs = b.len() + 4 + 5;
    entry(&mut b, b"later", &ammo, None);
    b.splice(needs..needs + 4, [1, 0, 0, 0, 0, 0, 0, 0]);
    b.extend(table);
    let db = Parameters::parse(&b)?;
    let mut q = Queue::new(2, Mode::Campaign).unwrap();
    let items = db.research_items();
    q.enqueue(items, 0).unwrap();
    let d = db.ground_design(&q, "hull", "gun")?;
    assert_eq!((d.ammo, d.damage(), d.range()), ("round", 18, 5));
    q.grant(items, 0).unwrap();
    let trained = db.ground_design_by_id(&q, d.ids)?;
    assert_eq!(
        (trained.ammo, trained.damage(), trained.range()),
        ("later", 36, 8)
    );
    let options = db
        .installed_ground_designs(d.ids)?
        .map(|v| v.damage())
        .collect::<Vec<_>>();
    assert_eq!(options, [18, 36]);
    Ok(())
}
