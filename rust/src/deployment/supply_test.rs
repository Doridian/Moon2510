use super::*;
use crate::archive::Archive;
use crate::mission::tests::fixture_with_body;
use crate::world::Command;
use std::{env, fs, path::PathBuf};

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_mare_nectaris_supply_only_grids_and_compacted_slots()
-> Result<(), Box<dyn std::error::Error>> {
    let dir = PathBuf::from(env::var_os("MOON_WD").unwrap());
    let levels = Archive::parse(fs::read(dir.join("Levels.wd"))?)?;
    let (mission, land) = levels.mission("marenectaris")?;
    for archive in ["Parameters.wd", "Update21.wd"] {
        let params = Archive::parse(fs::read(dir.join(archive))?)?.parameters()?;
        let load = || Deployment::read(land.clone(), &mission, &params, 12);
        assert_eq!(load()?.slots(), [0, 1, 2, 3, 4]);
        for (players, count) in [(2, 16), (3, 21), (4, 29), (5, 43)] {
            let game = load()?.start(players)?;
            let bytes = game.save();
            let restored = Session::restore(land.clone(), &bytes)?;
            assert_eq!(restored.save(), bytes);
            assert_eq!(load()?.matching_roster(&restored)?.len(), count);
            let w = restored.world();
            let mut owners = [0; 5];
            let mut cells = BTreeSet::new();
            let mut centers = Vec::new();
            for u in w.units() {
                let owner = u.player().0;
                owners[usize::from(owner)] += 1;
                assert!(u.tiles().all(|p| cells.insert(p)));
                if u.is_supply_center() {
                    assert!(w.power_enabled(u.id()) && w.powered(u.id()));
                    centers.push(owner);
                }
                if owner == 2 {
                    assert!(u.lc_kind().is_none());
                }
            }
            assert_eq!(
                centers,
                [1, 0, 4, 3]
                    .into_iter()
                    .filter(|&p| p < players)
                    .collect::<Vec<_>>()
            );
            if players == 5 {
                assert_eq!(cells.len(), 68);
                assert_eq!(owners, [8, 8, 5, 8, 14]);
                assert_eq!(w.spare_power(Player(4)), Some(450));
            }
        }
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_placed_supply_preserves_reservations_and_requires_a_matching_source()
-> Result<(), Box<dyn std::error::Error>> {
    let dir = PathBuf::from(env::var_os("MOON_WD").unwrap());
    let params = Archive::open(&dir)?.parameters()?;
    let objects = fixture_with_body(
        false,
        &[],
        &[
            b"5,8,0,64,2,100,0,0,-1 UCSBAB", // fourth tile loses to an existing ED plant
            b"6,9,0,64,2,100,0,0,-1 EDBPP",
            b"6,13,0,64,2,100,0,0,-1 EDBBT",
            b"9,8,0,64,2,100,0,0,-1 UCSBPP", // rejected center cannot activate this grid
            b"8,15,0,64,15,100,0,0,-1 EDBAB",
            b"8,19,0,64,15,100,0,0,-1 EDBPP", // only the center consumes power
            b"9,15,0,64,15,100,0,0,-1 EDUBU1", // empty corner in the ED mask
            b"4,4,0,0,2,100,0,0,-1 EDUBU1",
        ],
    );
    let land = Land::flat(32, 64)?;
    let read = |name, slots| {
        Deployment::read_for(
            land.clone(),
            &Mission::from_member(&objects, 0, name)?,
            &params,
            12,
            slots,
        )
    };
    let public = "Maps\\supply.mis";
    let (mut w, roster) = read(public, None)?.deploy(2)?;
    let hulls: Vec<_> = roster.iter().map(|(_, _, art)| art.hull.as_str()).collect();
    assert_eq!(
        hulls,
        ["EDUBU1", "EDUBU1", "EDBPP", "EDBBT", "EDBPP", "EDBAB"]
    );
    let unit = roster[5].0;
    assert_eq!(w.unit(unit).unwrap().tiles().count(), 3);
    assert!(w.powered(unit));
    w.issue(
        Player(1),
        Command::Power {
            unit,
            enabled: false,
        },
    )?;
    w.step()?;
    let saved = w.snapshot();
    let w = World::restore(land.clone(), &saved)?;
    assert!(!w.power_enabled(unit) && !w.powered(unit));
    assert_eq!(read("Maps\\!hidden.mis", None)?.unit_count(), 2);
    assert_eq!(read(public, None)?.deploy_tutorial()?.1.len(), 2);
    assert_eq!(read(public, Some(&[2, 15]))?.unit_count(), 0);
    Ok(())
}
