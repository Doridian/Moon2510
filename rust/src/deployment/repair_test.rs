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
            "LCUMO3" => 1,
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
    assert_eq!(rates, [32, 8, 0, 3]);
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
