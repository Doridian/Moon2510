use super::*;
use crate::archive::Archive;
use crate::mission::tests::fixture_with_body;
use crate::parameters::tests::{entry, group};
use crate::world::Command;

#[test]
fn only_generic_placements_receive_hull_and_factory_repair() -> io::Result<()> {
    let mut bytes = group(2);
    let mut hull = [0; 82];
    hull[0] = 0x00c0_0101;
    hull[14] = 100;
    hull[15] = 3;
    hull[31] = 1;
    entry(&mut bytes, b"hull", &hull, None);
    hull[0] = 0x0001_0101;
    hull[15] = 1;
    hull[31] = 6;
    entry(&mut bytes, b"factory", &hull, None);
    bytes.extend([0; 8]);
    let params = Parameters::parse(&bytes)?;
    let mission = Mission::parse(
        &fixture_with_body(
            false,
            &[],
            &[b"5,5,0,0,2,50,0,0,-1 factory", b"8,5,0,0,15,75,0,0,-1 hull"],
        ),
        None,
    )?;
    let land = Land::flat(32, 64).unwrap();
    let load = || Deployment::read(land.clone(), &mission, &params, 12);
    let world = load()?.into_world(2)?;
    let rates = |world: &World| {
        world
            .units()
            .map(|u| (u.is_factory(), u.self_repair()))
            .collect::<Vec<_>>()
    };
    assert_eq!(rates(&world), [(false, 3), (true, 1)]);
    assert_eq!(
        rates(&load()?.deploy_tutorial()?.0),
        [(false, 0), (true, 0)]
    );
    let campaign = Deployment::read_for(land, &mission, &params, 12, Some(&[2, 15]))?;
    // Campaigns omit the unarmed vehicle but retain the factory.
    assert_eq!(campaign.unit_count(), 1);
    assert_eq!(campaign.spawns[0].self_repair, 0);
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_mare_nectaris_repair_survives_flight_and_restore()
-> Result<(), Box<dyn std::error::Error>> {
    let dir = std::env::var_os("MOON_WD").unwrap();
    let data = Archive::open(std::path::Path::new(&dir))?;
    let (mission, land) = data.mission("marenectaris")?;
    let (mut world, roster) =
        Deployment::read(land.clone(), &mission, &data.parameters()?, 12)?.deploy(5)?;
    let mut planes = Vec::new();
    let mut rates = [0; 4];
    for (id, owner, design) in roster {
        let unit = world.unit(id).unwrap();
        let expected = match design.hull.to_ascii_uppercase().as_str() {
            "LCUFG3" => 3,
            "LCUMO3" | "LCBPP" | "LCBSB" | "LCBBA" | "LCBAB" => 1,
            "LCUOB1" => {
                assert!(unit.is_aircraft());
                planes.push((id, owner, unit.pos()));
                1
            }
            _ => 0,
        };
        assert_eq!(unit.self_repair(), expected, "{}", design.hull);
        rates[usize::from(expected)] += 1;
    }
    assert_eq!(rates, [24, 16, 0, 3]);
    assert_eq!(planes.len(), 2);
    let (unit, owner, _) = planes[0];
    world.issue(
        owner,
        Command::Move {
            unit,
            to: planes[1].2,
        },
    )?;
    for _ in 0..31 {
        world.step()?;
    }
    assert!(world.unit(unit).unwrap().in_flight());
    let saved = world.snapshot();
    let mut restored = World::restore(land, &saved)?;
    assert_eq!(restored.snapshot(), saved);
    assert_eq!(restored.unit(unit).unwrap().self_repair(), 1);
    world.step()?;
    restored.step()?;
    assert_eq!(restored.snapshot(), world.snapshot());
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_public_lc_sites_keep_their_repair_rates() -> Result<(), Box<dyn std::error::Error>> {
    let dir = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
    let levels = Archive::parse(std::fs::read(dir.join("Levels.wd"))?)?;
    for version in [
        "Parameters.wd",
        "Update001.wd",
        "update002.wd",
        "Update21.wd",
    ] {
        let params = Archive::parse(std::fs::read(dir.join(version))?)?.parameters()?;
        for (map, players, towers, infrastructure) in [
            ("aegeansea", 4, 80, 48),
            ("marevaporum", 2, 10, 0),
            // Only owner 4 has a consumer for its LC grid.
            ("marenectaris", 5, 0, 8),
        ] {
            let (mission, land) = levels.mission(map)?;
            let (world, roster) = Deployment::read(land, &mission, &params, 12)?.deploy(players)?;
            let mut counts = [0; 2];
            for (id, _, design) in roster {
                let unit = world.unit(id).unwrap();
                let rate = params.self_repair(&design.hull)?;
                assert_eq!(unit.self_repair(), rate, "{version} {map} {}", design.hull);
                if let Some(kind) = unit.lc_kind() {
                    assert_eq!(rate, 1, "{version} {map} {}", design.hull);
                    counts[usize::from(kind != 0)] += 1;
                }
            }
            assert_eq!(counts, [towers, infrastructure], "{version} {map}");
        }
        damaged_lc_sites(&params)?;
    }
    Ok(())
}

fn damaged_lc_sites(params: &Parameters) -> Result<(), Box<dyn std::error::Error>> {
    // The tower has no generation. Switch the factory and depot off by hand.
    let bytes = fixture_with_body(
        false,
        &[],
        &[
            b"8,9,0,64,2,50,0,0,-1 LCBBF",
            b"8,14,0,64,2,50,0,0,-1 LCBPP",
            b"8,18,0,64,2,50,0,0,-1 LCBGA",
            b"8,22,0,64,2,50,0,0,-1 LCBAB",
            b"20,48,0,0,15,100,0,0,-1 EDUST1 # EDWCA1",
        ],
    );
    let mission = Mission::from_member(&bytes, 0, "Maps\\repair.mis")?;
    let land = Land::flat(32, 64)?;
    let mut w = Deployment::read(land.clone(), &mission, params, 12)?.into_world(2)?;
    let owner = Player(0);
    let sites: Vec<_> = w
        .units()
        .filter(|u| u.player() == owner)
        .map(|u| u.id())
        .collect();
    assert_eq!(sites.len(), 4);
    for &unit in &sites {
        let u = w.unit(unit).unwrap();
        if u.is_factory() || u.is_supply_center() {
            w.issue(
                owner,
                Command::Power {
                    unit,
                    enabled: false,
                },
            )?;
            assert!(!w.power_enabled(unit));
        } else if u.lc_kind() == Some(0) {
            assert!(!w.powered(unit));
        }
    }
    for tick in 1..=32 {
        if tick == 16 {
            w = World::restore(land.clone(), &w.snapshot())?;
        }
        w.step()?;
        for &id in &sites {
            let u = w.unit(id).unwrap();
            assert_eq!(u.hp(), u.max_hp() / 2 + tick / 16, "tick {tick} {id:?}");
        }
    }
    Ok(())
}
