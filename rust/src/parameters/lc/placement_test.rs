use super::*;
use crate::archive::Archive;
use crate::parameters::{GROUND, Stats};

#[test]
fn placed_lc_footprints_rotate_about_the_placement_tile() -> io::Result<()> {
    let directions = [(1, 0), (0, 1), (-1, 0), (0, -1)];
    for (i, direction) in directions.into_iter().enumerate() {
        for raw in [TWIN[i], POWER[(i + 1) % 4]] {
            let cells: Vec<_> = Footprint::decode(raw)?.offsets().collect();
            assert_eq!(cells.len(), 2);
            assert!(cells.contains(&(0, 0)) && cells.contains(&direction));
        }
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to the installed WDFiles directory"]
fn installed_public_lc_placements_match_meshes_and_parameter_versions() -> io::Result<()> {
    let wd = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
    let data = Archive::open(&wd)?;
    let original = Archive::parse(std::fs::read(wd.join("Parameters.wd"))?)?.parameters()?;
    let mut params = data.parameters()?;
    for (map, count, guns, demand, original_demand) in [
        ("aegeansea", 126, 114, 1140, 425),
        ("marevaporum", 10, 16, 130, 0),
    ] {
        let (mission, _) = data.mission(map)?;
        let mut totals = [0u32; 4];
        for object in mission.placements() {
            let Some(design) = params.placed_lc(object)? else {
                continue;
            };
            let site = design.site;
            let old = original.placed_lc(object)?.unwrap();
            assert_eq!(site.footprint, old.site.footprint);
            totals[0] += 1;
            totals[1] += u32::from(site.guns);
            totals[2] += u32::from(site.demand);
            totals[3] += u32::from(old.site.demand);
        }
        assert_eq!(totals, [count, guns, demand, original_demand]);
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
    for name in ["LCBNE", "LCBGA", "LCBDE", "LCBPP", "LCBBA", "LCBSB"] {
        let mesh = data.mesh(params.mesh_name(name).unwrap())?;
        let mut object = find(name);
        for facing in [0, 64, 128, 192] {
            object.facing = facing;
            let site = params.placed_lc(&object)?.unwrap().site;
            assert_eq!(site.footprint, mesh.footprint(facing)?);
        }
    }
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
