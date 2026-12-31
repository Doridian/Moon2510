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
    for (name, original, total) in [("aegeansea", 19, 260), ("marevaporum", 26, 32)] {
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
            assert!(occupied.insert(u.pos()));
            assert_eq!(u.building() == Some(Building::Tower), i >= original);
            if i >= original {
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
            .all(|s| s.kind != SpawnKind::Tower)
    );
    Ok(())
}
