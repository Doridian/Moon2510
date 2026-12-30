use super::*;
use crate::archive::Archive;
use crate::mission::tests::fixture_with_body;
use crate::parameters::tests::{armed_fixture, entry};

fn parameters() -> io::Result<Parameters> {
    let mut bytes = armed_fixture(false, 18, b"round");
    bytes.truncate(bytes.len() - 8);
    bytes[24..28].copy_from_slice(&10u32.to_le_bytes());
    let mut plane = [0; 49];
    plane[0] = 0x00c0_0101;
    plane[14] = 100;
    plane[37..39].copy_from_slice(&[7, 26]);
    entry(&mut bytes, b"plane", &plane, None);

    let mut gun = [0; 37];
    gun[0] = 0x102;
    gun[26..35].copy_from_slice(&[3, 1, 6, 0, 0, 12, 0, 40, 10]);
    entry(&mut bytes, b"beam", &gun, Some(b"pulse"));
    entry(&mut bytes, b"alias", &gun, Some(b"pulse"));
    let mut shot = [0; 36];
    shot[0] = 0x10401;
    shot[21] = 3;
    shot[28] = 8;
    shot[32..34].copy_from_slice(&[5, 60]);
    entry(&mut bytes, b"pulse", &shot, None);

    gun[23] = 2;
    gun[26..35].copy_from_slice(&[6, 3, 8, 0, 1, 18, 1, 0, 100]);
    entry(&mut bytes, b"launcher", &gun, Some(b"rocket"));
    shot[21..23].copy_from_slice(&[6, 1]);
    shot[27..34].copy_from_slice(&[60, 0, 0, 0, 1, 2, 20]);
    entry(&mut bytes, b"rocket", &shot, None);
    bytes.extend([0; 8]);
    Parameters::parse(&bytes)
}

#[test]
fn only_matching_beams_and_rockets_link_in_generic_placements()
-> Result<(), Box<dyn std::error::Error>> {
    let params = parameters()?;
    let mission = Mission::parse(
        &fixture_with_body(
            false,
            &[],
            &[
                b"3,4,0,0,2,100,0,0,-1 hull # beam BEAM",
                b"4,4,0,0,2,100,0,0,-1 hull # launcher launcher launcher",
                b"5,4,0,0,2,100,0,0,-1 hull # beam beam alias",
                b"6,4,0,0,2,100,0,0,-1 hull # beam beam launcher",
                b"7,4,0,0,2,100,0,0,-1 hull # beam beam@gun",
                b"8,4,0,0,2,100,0,0,-1 hull # gun gun",
                b"9,4,0,0,15,100,0,0,-1 hull # beam",
                b"10,4,0,0,15,100,0,0,-1 plane # beam beam beam beam",
            ],
        ),
        None,
    )?;
    let land = Land::flat(32, 64).unwrap();
    let load = || Deployment::read(land.clone(), &mission, &params, 12);
    let deployment = load()?;
    let beam = params.combat("hull", &["beam".into()])?;
    assert_eq!(deployment.spawns[0].combat, beam);
    let world = deployment.into_world(2)?;
    let saved = world.snapshot();
    let restored = World::restore(land.clone(), &saved)?;
    assert_eq!(restored.snapshot(), saved);
    for w in [&world, &restored] {
        let units = w.units().collect::<Vec<_>>();
        assert_eq!(
            units.iter().map(|u| u.linked_guns()).collect::<Vec<_>>(),
            [2, 3, 1, 1, 1, 1, 1, 4]
        );
        assert_eq!(units[0].ammo(), Some((10, 10)));
        assert_eq!(units[0].weapon_damage(), Some(60));
        assert_eq!(units[1].weapon_damage(), Some(40));
        assert!(units[1].shared_anti_air());
        assert!(units[7].is_aircraft());
    }
    let (tutorial, _) = load()?.deploy_tutorial()?;
    assert!(tutorial.units().all(|u| u.linked_guns() == 1));
    let campaign = Deployment::read_for(land, &mission, &params, 12, Some(&[2, 15]))?;
    assert_eq!(campaign.unit_count(), 7);
    assert!(campaign.spawns.iter().all(|s| s.linked_guns == 1));
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_mare_nectaris_links_four_launchers_per_lcufg3()
-> Result<(), Box<dyn std::error::Error>> {
    let dir = std::env::var_os("MOON_WD").unwrap();
    let data = Archive::open(std::path::Path::new(&dir))?;
    let (mission, land) = data.mission("marenectaris")?;
    let (world, roster) =
        Deployment::read(land.clone(), &mission, &data.parameters()?, 12)?.deploy(5)?;
    let saved = world.snapshot();
    let restored = World::restore(land, &saved)?;
    assert_eq!(restored.snapshot(), saved);
    let mut linked = 0;
    for (id, _, design) in roster {
        let expected = if design.hull.eq_ignore_ascii_case("LCUFG3") {
            assert_eq!(world.unit(id).unwrap().weapon_damage(), Some(40));
            assert!(design.parts.iter().all(|part| {
                part.as_ref()
                    .is_some_and(|name| name.eq_ignore_ascii_case("LCWSR3"))
            }));
            linked += 1;
            4
        } else {
            1
        };
        for w in [&world, &restored] {
            assert_eq!(
                w.unit(id).unwrap().linked_guns(),
                expected,
                "{}",
                design.hull
            );
        }
    }
    assert_eq!(linked, 3);
    Ok(())
}
