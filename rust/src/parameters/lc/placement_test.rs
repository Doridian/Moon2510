use super::*;
use crate::archive::Archive;
use crate::parameters::{GROUND, Stats};

#[test]
fn placed_lc_footprints_rotate_about_the_placement_tile() -> io::Result<()> {
    let directions = [(1, 0), (0, 1), (-1, 0), (0, -1)];
    assert!(!valid_lc_supply_shape(Footprint::SINGLE));
    for (i, direction) in directions.into_iter().enumerate() {
        for raw in [TWIN[i], POWER[(i + 1) % 4]] {
            let shape = Footprint::decode(raw)?;
            assert!(!valid_lc_supply_shape(shape));
            let cells: Vec<_> = shape.offsets().collect();
            assert_eq!(cells.len(), 2);
            assert!(cells.contains(&(0, 0)) && cells.contains(&direction));
        }
        let depot = Footprint::decode(SUPPLY[i])?;
        assert!(valid_lc_supply_shape(depot));
        assert_eq!(depot.offsets().count(), 6);
        assert!(
            depot
                .offsets()
                .any(|cell| cell == (2 * direction.0, 2 * direction.1))
        );
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to the installed WDFiles directory"]
fn installed_public_lc_placements_match_meshes_and_parameter_versions() -> io::Result<()> {
    let wd = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
    let data = Archive::open(&wd)?;
    let mut params = data.parameters()?;
    for version in [
        "Parameters.wd",
        "Update001.wd",
        "update002.wd",
        "Update21.wd",
    ] {
        let table = Archive::parse(std::fs::read(wd.join(version))?)?.parameters()?;
        let updated = version == "Update21.wd";
        for (map, count, guns, demand, depots) in [
            ("aegeansea", 128, 114, if updated { 1240 } else { 525 }, 2),
            ("marevaporum", 10, 16, if updated { 130 } else { 0 }, 0),
            ("marenectaris", 14, 0, 50, 1),
        ] {
            let (mission, _) = data.mission(map)?;
            let mut totals = [0u32; 4];
            for object in mission.placements() {
                let Some(design) = table.placed_lc(object)? else {
                    continue;
                };
                let site = design.site;
                assert_eq!(
                    site.footprint,
                    params.placed_lc(object)?.unwrap().site.footprint
                );
                totals[0] += 1;
                totals[1] += u32::from(site.guns);
                totals[2] += u32::from(site.demand);
                if site.kind == 8 {
                    totals[3] += 1;
                    assert_eq!(
                        (site.guns, site.demand, design.combat.max_hp),
                        (0, 50, 3000)
                    );
                    assert!(design.parts.iter().all(Option::is_none));
                    assert!(design.combat.weapon.is_none());
                }
            }
            assert_eq!(totals, [count, guns, demand, depots], "{version} {map}");
        }
    }

    let (mission, _) = data.mission("aegeansea")?;
    let find = |name: &str| {
        mission
            .placements()
            .iter()
            .find(|p| p.entry.eq_ignore_ascii_case(name))
            .unwrap()
            .clone()
    };
    for name in [
        "LCBNE", "LCBGA", "LCBDE", "LCBPP", "LCBBA", "LCBSB", "LCBAB",
    ] {
        let mesh = data.mesh(params.mesh_name(name).unwrap())?;
        let mut object = find(name);
        for facing in [0, 64, 128, 192] {
            object.facing = facing;
            let site = params.placed_lc(&object)?.unwrap().site;
            assert_eq!(site.footprint, mesh.footprint(facing)?);
        }
    }
    let mut depot = find("LCBAB");
    depot.links[0] = Some((1, 1));
    assert!(params.placed_lc(&depot).is_err());
    depot.links[0] = None;
    let site = params.lc.iter_mut().find(|d| d.name == "lcbab").unwrap();
    site.demand = 0;
    assert!(params.placed_lc(&depot).is_err());
    assert!(params.placed_lc(&find("LCBART"))?.is_none());
    let mut tower = find("LCBGA");
    tower.parts.push("LCCSR1".into());
    assert!(params.placed_lc(&tower)?.is_none());
    tower.parts.clear();
    tower.shield = 1;
    assert!(params.placed_lc(&tower)?.is_none());
    tower.shield = -1;
    let i = params.lc.iter().position(|d| d.name == "lcbga").unwrap();
    params.lc[i].facility.as_mut().unwrap().parts[1] = None;
    assert!(params.placed_lc(&tower).is_err());
    params.lc[i].facility.as_mut().unwrap().parts[1] = Some("LCCSR1".into());
    assert_eq!(params.placed_lc(&tower)?.unwrap().site.guns, 2);
    let mount = params.entries.get_mut("lccsr1").unwrap().as_mut().unwrap();
    let Stats::Mount { targets, .. } = &mut mount.stats else {
        panic!("expected rocket mount")
    };
    *targets = GROUND;
    assert!(params.placed_lc(&tower).is_err());
    Ok(())
}
