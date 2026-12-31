use super::*;
use crate::archive::Archive;
use crate::mission::tests::fixture_with_body;
use crate::parameters::{ED_TOWER, ED_TOWER_GUN, UCS_TOWER, UCS_TOWER_GUN};
use crate::turns::Host;
use crate::world::Building;

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_public_towers_follow_existing_ids_and_survive_restore()
-> Result<(), Box<dyn std::error::Error>> {
    let dir = std::env::var_os("MOON_WD").unwrap();
    let data = Archive::open(std::path::Path::new(&dir))?;
    let params = data.parameters()?;
    for (name, original, lc_start, total) in
        [("aegeansea", 19, 260, 386), ("marevaporum", 26, 32, 42)]
    {
        let (mission, land) = data.mission(name)?;
        let load = || Deployment::read(land.clone(), &mission, &params, 12);
        let deployment = load()?;
        let players = u8::try_from(deployment.slots().len())?;
        if name == "aegeansea" {
            assert_eq!(deployment.slots(), [1, 2, 3, 4]);
        }
        assert_eq!(deployment.unit_count(), total, "{name}");
        let mut game = deployment.start(players)?;
        let (roster, bearings) = load()?.matching_placements(&game)?;
        assert_eq!(roster.len(), total);
        let mut occupied = BTreeSet::new();
        for (i, (id, owner, design)) in roster.iter().enumerate() {
            let u = game.world().unit(*id).unwrap();
            assert_eq!(id.get() as usize, i + 1);
            assert_eq!(u.player(), *owner);
            assert!(u.tiles().all(|tile| occupied.insert(tile)));
            let tower = (original..lc_start).contains(&i);
            assert_eq!(u.lc_kind().is_some(), i >= lc_start);
            if i < lc_start {
                assert_eq!(u.building() == Some(Building::Tower), tower);
            }
            if tower {
                let gun = if design.hull.eq_ignore_ascii_case(ED_TOWER) {
                    ED_TOWER_GUN
                } else {
                    assert!(design.hull.eq_ignore_ascii_case(UCS_TOWER));
                    UCS_TOWER_GUN
                };
                assert_eq!(design.parts, [Some(gun.into()), None, None, None]);
                assert!(u.shared_anti_air());
                assert!(u.weapon_damage().is_some());
            }
        }
        let guns = || game.world().units().filter(|u| u.lc_kind() == Some(0));
        assert!(guns().all(|u| u.shared_anti_air() && u.weapon_damage().is_some()));
        if name == "marevaporum" {
            assert_eq!(guns().count(), 10);
            assert!(guns().all(|u| !game.world().powered(u.id())));
        } else {
            assert!(guns().any(|u| game.world().powered(u.id())));
            assert!(
                roster[lc_start..]
                    .iter()
                    .all(|(_, owner, _)| *owner == Player(2))
            );
            assert!(
                load()?
                    .start(2)?
                    .world()
                    .units()
                    .all(|u| u.lc_kind().is_none())
            );
        }
        let mut host = Host::new(players)?;
        game.advance(host.seal()?)?;
        let saved = game.save();
        let restored = Session::restore(land.clone(), &saved)?;
        assert_eq!(restored.save(), saved);
        let (reloaded, fixed) = load()?.matching_placements(&restored)?;
        assert_eq!(reloaded, roster);
        for (id, _, _) in &roster[original..] {
            if restored.world().unit(*id).is_some() {
                assert_eq!(fixed[id], bearings[id]);
            }
        }
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_towers_respect_active_slots_occupied_tiles_and_script_boundaries()
-> Result<(), Box<dyn std::error::Error>> {
    let dir = std::env::var_os("MOON_WD").unwrap();
    let params = Archive::open(std::path::Path::new(&dir))?.parameters()?;
    let bytes = fixture_with_body(
        false,
        &[],
        &[
            b"8,9,0,0,2,100,0,0,-1 EDBST",   // later factory takes precedence
            b"7,9,0,0,15,100,0,0,-1 UCSBST", // later vehicle takes precedence
            b"6,9,0,64,2,50,0,0,-1 EDBST",
            b"6,9,0,0,15,100,0,0,-1 UCSBST", // first tower wins
            b"5,9,0,0,4,100,0,0,-1 EDBST",   // inactive slot
            b"4,9,1,0,2,100,0,0,-1 EDBST",   // underground
            b"3,9,0,0,2,0,0,0,-1 EDBST",     // destroyed
            b"8,9,0,0,15,100,0,0,-1 UCSBFA",
            b"7,9,0,0,2,100,0,0,-1 EDUBU1",
        ],
    );
    let land = Land::flat(32, 64)?;
    let read = |name, slots| {
        Deployment::read_for(
            land.clone(),
            &Mission::from_member(&bytes, 0, name)?,
            &params,
            12,
            slots,
        )
    };
    let public = "Maps\\skirmish.mis";
    let d = read(public, None)?;
    assert_eq!(d.slots(), [2, 15]);
    let game = d.start(2)?;
    let (roster, bearings) = read(public, None)?.matching_placements(&game)?;
    assert_eq!(roster.len(), 3);
    assert_eq!(roster[0].2.hull, "EDUBU1");
    assert_eq!(roster[1].2.hull, "UCSBFA");
    let (id, owner, design) = &roster[2];
    assert_eq!(*owner, Player(0));
    assert_eq!(design.hull, ED_TOWER);
    assert_eq!(bearings[id], 64);
    let unit = game.world().unit(*id).unwrap();
    assert_eq!(unit.hp(), unit.max_hp() / 2);
    assert_eq!(unit.pos(), Pos { x: 6, y: 9 });
    assert_eq!(read("Maps\\!script.mis", None)?.unit_count(), 2);
    assert_eq!(read(public, None)?.deploy_tutorial()?.1.len(), 2);
    assert!(
        read(public, Some(&[2, 15]))?
            .spawns
            .iter()
            .all(|s| s.kind.tutorial())
    );
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_lc_sites_reserve_whole_footprints_and_keep_file_order()
-> Result<(), Box<dyn std::error::Error>> {
    let dir = std::env::var_os("MOON_WD").unwrap();
    let params = Archive::open(std::path::Path::new(&dir))?.parameters()?;
    let bytes = fixture_with_body(
        false,
        &[],
        &[
            // A later ED tower blocks the second tile of this gun. Its
            // first tile stays available for the other owner's battery.
            b"8,12,0,64,15,100,0,0,-1 LCBDE",
            b"8,12,0,64,2,100,0,0,-1 LCBBA",
            b"18,12,0,64,15,100,0,0,-1 LCBPP", // no surviving defense
            b"12,12,0,64,2,100,0,0,-1 LCBPP",  // second tile under the twin gun
            b"13,12,0,64,2,50,0,0,-1 LCBGA",
            b"13,13,0,0,2,100,0,0,-1 LCBNE", // occupied by the twin gun
            b"22,12,0,0,4,100,0,0,-1 LCBNE", // inactive owner
            b"8,13,0,0,2,100,0,0,-1 EDBST",
            b"8,9,0,0,15,100,0,0,-1 UCSBFA",
            b"7,9,0,0,2,100,0,0,-1 EDUBU1",
        ],
    );
    let read = |name, slots| {
        Deployment::read_for(
            Land::flat(32, 64).unwrap(),
            &Mission::from_member(&bytes, 0, name)?,
            &params,
            12,
            slots,
        )
    };
    let public = "Maps\\solar.mis";
    let (world, roster) = read(public, None)?.deploy(2)?;
    let hulls: Vec<_> = roster
        .iter()
        .map(|(_, _, design)| design.hull.as_str())
        .collect();
    assert_eq!(hulls, ["EDUBU1", "UCSBFA", "EDBST", "LCBBA", "LCBGA"]);
    let battery = world.unit(roster[3].0).unwrap();
    assert!(battery.occupies(Pos { x: 9, y: 12 }));
    let (charge, capacity) = battery.battery().unwrap();
    assert_eq!(charge, capacity);
    let (id, owner, design) = &roster[4];
    let gun = world.unit(*id).unwrap();
    assert_eq!(*owner, Player(0));
    assert!(gun.occupies(Pos { x: 13, y: 13 }));
    assert_eq!(gun.hp(), gun.max_hp() / 2);
    assert!(design.parts[..2].iter().all(|part| {
        part.as_ref()
            .is_some_and(|p| p.eq_ignore_ascii_case("LCCSR1"))
    }));
    assert!(!world.powered(*id)); // No controller connects the battery.
    assert_eq!(read("Maps\\!solar.mis", None)?.unit_count(), 2);
    assert_eq!(read(public, None)?.deploy_tutorial()?.1.len(), 2);
    assert!(
        read(public, Some(&[2, 15]))?
            .spawns
            .iter()
            .all(|s| s.kind.tutorial())
    );
    Ok(())
}
