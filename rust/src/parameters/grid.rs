//! Stock ED and UCS power networks and their integral guns.
use super::{
    AIR, Combat, ED_TOWER_GUN, Footprint, GROUND, Object, Parameters, Stats, UCS_TOWER_GUN, WEAPON,
    invalid, io,
};
use crate::mission::{Layer, Placement};
use crate::world::{GridKind, GridSite, Pos};

pub(crate) struct GridDesign {
    pub site: GridSite,
    pub combat: Combat,
    pub parts: [Option<String>; 4],
}

// Mesh::footprint keeps only the occupied cells and the rotated anchor.
// A skirmish can load from Levels.wd and Parameters.wd alone.
impl GridKind {
    pub(crate) fn footprint(self, facing: u8) -> io::Result<Footprint> {
        let shapes = match self {
            Self::EdPlant => [0x3000_0088, 0xc000, 0xc000_1100, 0xf000_0003],
            Self::EdSupply => [0x3000_004c, 0x8c00, 0xc000_3200, 0xf000_0031],
            Self::UcsPlant | Self::UcsQuad | Self::UcsSupply => {
                [0x3000_00cc, 0xcc00, 0xc000_3300, 0xf000_0033]
            }
            _ => return Ok(Footprint::SINGLE),
        };
        Footprint::decode(shapes[usize::from(facing >> 6)])
    }
}

// The second field distinguishes tower variants at BuildingValues[32].
fn stock(key: &str) -> Option<(GridKind, u32)> {
    use GridKind::*;
    Some(match key {
        "edbpp" => (EdPlant, 0),
        "edbab" => (EdSupply, 0),
        "edbbt" => (EdTower, 1),
        "edbpb" => (EdTower, 2),
        "edbht" => (EdHeavy, 1),
        "ucsbpp" => (UcsPlant, 0),
        "ucsbab" => (UcsSupply, 0),
        "ucsbpr" => (UcsReactor, 0),
        "ucsbet" => (UcsRelay, 0),
        "ucsbbt" => (UcsTower, 1),
        "ucsbht" => (UcsTriple, 1),
        "ucsbfo" => (UcsQuad, 2),
        _ => return None,
    })
}

fn gun(kind: GridKind, slot: usize) -> &'static str {
    match kind {
        GridKind::EdHeavy if slot > 0 => ED_TOWER_GUN,
        GridKind::EdTower | GridKind::EdHeavy => "EDCCA1",
        _ => UCS_TOWER_GUN,
    }
}

pub(super) fn stock_layout(
    key: &str,
    slots: [Option<&[u8]>; 4],
    link: Option<&[u8]>,
    variant: Option<u32>,
    mode: Option<u32>,
) -> bool {
    let Some((kind, expected)) = stock(key) else {
        return false;
    };
    let reactor = if kind == GridKind::UcsPlant {
        "UCSBPR"
    } else {
        ""
    };
    variant == Some(expected)
        && mode == Some(if kind.guns() == 0 { 0 } else { 2 })
        && link.is_some_and(|s| s.eq_ignore_ascii_case(reactor.as_bytes()))
        && slots.iter().enumerate().all(|(i, slot)| {
            let part = if i < usize::from(kind.guns()) {
                gun(kind, i)
            } else {
                ""
            };
            slot.is_some_and(|s| s.eq_ignore_ascii_case(part.as_bytes()))
        })
}

impl Parameters {
    // The world stores the primary cannon and derives the two chain guns.
    // Both types must use the same firing clock and spend one external round.
    fn heavy_mount(&self, key: &str, mount: &Object) -> io::Result<()> {
        let (round, hit, sight) = if key == "EDCCA1" {
            ("MIS_SC1", 30, 3)
        } else {
            ("MIS_CH1", 15, 2)
        };
        self.placed_belt(key)?;
        if mount.sight != sight
            || mount.fit_mask != 48
            || !mount
                .mesh
                .as_deref()
                .is_some_and(|s| s.eq_ignore_ascii_case(key))
            || !matches!(&mount.stats, Stats::Mount {
                ammo, kind: 4, distance: 8, damage: 0, loading: 20, mode: 0, ..
            } if ammo.eq_ignore_ascii_case(round))
            || !matches!(self.object(round).map(|o| &o.stats), Some(Stats::Shot {
                kind: Some(4), subkind: Some(0), speed: Some(32), harms_area: Some(0),
                radius: Some(1), distance: 0, damage, burst: 0, harm: 2,
            }) if *damage == hit)
        {
            return Err(invalid(format!("invalid EDBHT weapon profile for {key}")));
        }
        Ok(())
    }

    pub(crate) fn placed_grid(&self, object: &Placement) -> io::Result<Option<GridDesign>> {
        let name = &object.entry;
        let Some((kind, _)) = stock(&name.to_ascii_lowercase()) else {
            return Ok(None);
        };
        if object.at.layer != Layer::Surface
            || !object.parts.is_empty()
            || object.shield != -1
            || object.electronics != 0
        {
            return Ok(None);
        }
        let parent = match (kind, object.links) {
            (GridKind::UcsReactor, [Some((x, y)), None]) => Some(Pos { x, y }),
            (GridKind::UcsReactor, _) => return Err(invalid("missing or ambiguous reactor link")),
            (_, [None, None]) => None,
            _ => return Err(invalid(format!("unexpected links on {name}"))),
        };
        let side = if kind.ed() { 2 } else { 1 };
        let hull = self
            .object(name)
            .filter(|o| {
                o.grid_layout
                    && o.side == side
                    && o.mesh
                        .as_ref()
                        .is_some_and(|s| s.eq_ignore_ascii_case(name))
            })
            .ok_or_else(|| {
                invalid(format!(
                    "invalid model or integral grid components for {name}"
                ))
            })?;
        let power = self.base_power(name)?;
        let expected = match kind {
            GridKind::EdPlant => (1, 0, 200, 10, 10),
            GridKind::UcsPlant => (1, 4, 400, 8, 16),
            GridKind::UcsReactor => (22, 0, 200, 0, 0),
            GridKind::UcsRelay => (3, 0, 0, 8, 16),
            GridKind::EdSupply | GridKind::UcsSupply => (8, 0, 0, 0, 0),
            _ => (0, 0, 0, 0, 0),
        };
        if power.demand != kind.demand()
            || (
                power.purpose,
                power.carries,
                power.output,
                power.reach,
                power.source_reach,
            ) != expected
        {
            return Err(invalid(format!("invalid power profile for {name}")));
        }
        let site = GridSite {
            kind,
            footprint: kind.footprint(object.facing)?,
            parent,
        };
        let mut combat = self.placed_combat(object)?;
        let mut parts = [const { None }; 4];
        for (slot, part) in parts[..usize::from(kind.guns())].iter_mut().enumerate() {
            let key = gun(kind, slot);
            let mount = self
                .object(key)
                .filter(|m| {
                    m.kind == WEAPON
                        && m.side == side
                        && super::production::masks_match(hull.fit_mask, m.fit_mask)
                })
                .ok_or_else(|| invalid(format!("missing or incompatible {key} on {name}")))?;
            let domains = if key == "EDCCA1" {
                GROUND
            } else {
                GROUND | AIR
            };
            if !matches!(&mount.stats, Stats::Mount { targets, .. } if *targets == domains) {
                return Err(invalid(format!("invalid target domains for {key}")));
            }
            if kind == GridKind::EdHeavy {
                self.heavy_mount(key, mount)?;
            }
            if slot == 0 {
                combat.weapon = self.weapon(&mount.stats, GROUND)?;
            }
            combat.sight = combat.sight.max(mount.sight);
            *part = Some(key.into());
        }
        if !site.valid(combat) {
            return Err(invalid(format!("invalid combat profile for {name}")));
        }
        Ok(Some(GridDesign {
            site,
            combat,
            parts,
        }))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::archive::Archive;

    #[test]
    fn grid_structures_rotate_around_the_anchor() -> io::Result<()> {
        for (facing, dx, dy) in [(0, 1, -1), (64, 1, 1), (128, -1, 1), (192, -1, -1)] {
            for kind in [GridKind::UcsPlant, GridKind::UcsQuad, GridKind::UcsSupply] {
                let cells: Vec<_> = kind.footprint(facing)?.offsets().collect();
                assert_eq!(cells.len(), 4);
                for corner in [(0, 0), (dx, 0), (0, dy), (dx, dy)] {
                    assert!(cells.contains(&corner));
                }
            }
            let plant = GridKind::EdPlant.footprint(facing)?;
            assert_eq!(plant.offsets().count(), 2);
            let other = if facing.is_multiple_of(128) {
                (0, dy)
            } else {
                (dx, 0)
            };
            assert!(plant.offsets().any(|cell| cell == other));
            // The ED depot leaves the plant's second cell unoccupied.
            let depot = GridKind::EdSupply.footprint(facing)?;
            assert_eq!(depot.offsets().count(), 3);
            assert!(!depot.offsets().any(|cell| cell == other));
            assert!(depot.offsets().any(|cell| cell == (dx, dy)));
        }
        Ok(())
    }

    #[test]
    fn triple_mount_requires_exactly_three_matching_guns() {
        let check = |slots| stock_layout("ucsbht", slots, Some(b""), Some(1), Some(2));
        let gun = Some(b"ucscsch1".as_slice());
        let empty = Some(b"".as_slice());
        assert!(check([gun, gun, gun, empty]));
        assert!(!check([gun, gun, empty, empty]));
        assert!(!check([gun, gun, Some(b"EDCCA1"), empty]));
        assert!(!check([gun; 4]));
        assert!(!check([gun, gun, gun, None]));
    }

    #[test]
    fn heavy_requires_the_cannon_first_and_both_chain_guns() {
        let check = |slots| stock_layout("edbht", slots, Some(b""), Some(1), Some(2));
        let cannon = Some(b"EDCCA1".as_slice());
        let chain = Some(b"edcch1".as_slice());
        let empty = Some(b"".as_slice());
        assert!(check([cannon, chain, chain, empty]));
        assert!(!check([chain, cannon, chain, empty]));
        assert!(!check([cannon, chain, empty, empty]));
        assert!(!check([cannon, chain, chain, chain]));
        assert!(!check([cannon, cannon, cannon, empty]));
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_heavy_rejects_incompatible_integral_weapons() -> io::Result<()> {
        use crate::parameters::supply::Part;

        let wd = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
        let data = Archive::open(&wd)?;
        let (mission, _) = data.mission("aegeansea")?;
        let heavy = mission
            .placements()
            .iter()
            .find(|p| p.entry.eq_ignore_ascii_case("EDBHT"))
            .unwrap();
        assert!(data.parameters()?.placed_grid(heavy)?.is_some());
        let rejects = |key: &str, change: fn(&mut Object)| -> io::Result<()> {
            let mut params = data.parameters()?;
            change(params.entries.get_mut(key).unwrap().as_mut().unwrap());
            assert!(params.placed_grid(heavy).is_err(), "{key}");
            Ok(())
        };
        rejects("edcca1", |m| m.supply = Some(Part::Magazine(200)))?;
        rejects("edcch1", |m| m.supply = Some(Part::Magazine(100)))?;
        rejects("edcch1", |m| {
            if let Stats::Mount { loading, .. } = &mut m.stats {
                *loading += 1;
            }
        })?;
        rejects("edcch1", |m| {
            if let Stats::Mount { targets, .. } = &mut m.stats {
                *targets = GROUND;
            }
        })?;
        rejects("mis_ch1", |m| {
            if let Stats::Shot { damage, .. } = &mut m.stats {
                *damage = 30;
            }
        })
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_grid_sites_match_stock_models_and_each_parameter_version() -> io::Result<()> {
        let wd = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
        let data = Archive::open(&wd)?;
        let mut placements = Vec::new();
        for map in data.missions().filter(|name| !name.contains('!')) {
            let (mission, _) = data.mission(map)?;
            for object in mission.placements() {
                if stock(&object.entry.to_ascii_lowercase()).is_some() {
                    placements.push((map, object.clone()));
                }
            }
        }
        assert_eq!(placements.len(), 319);
        for (key, count) in [("EDBHT", 33), ("EDBAB", 2), ("UCSBAB", 7)] {
            assert_eq!(
                placements
                    .iter()
                    .filter(|(_, p)| p.entry.eq_ignore_ascii_case(key))
                    .count(),
                count,
                "{key}"
            );
        }
        for version in [
            "Parameters.wd",
            "Update001.wd",
            "update002.wd",
            "Update21.wd",
        ] {
            let params = Archive::parse(std::fs::read(wd.join(version))?)?.parameters()?;
            let mut checked = std::collections::BTreeSet::new();
            for (map, object) in &placements {
                let at = format!("{version} {map} {} at {:?}", object.entry, object.at);
                let design = params
                    .placed_grid(object)
                    .unwrap_or_else(|error| panic!("{at}: {error}"))
                    .unwrap_or_else(|| panic!("skipped {at}"));
                let kind = design.site.kind;
                assert_eq!(
                    design.site.parent,
                    object.links[0].map(|(x, y)| Pos { x, y }),
                    "{at}"
                );
                assert_eq!(
                    design.parts.iter().flatten().count(),
                    usize::from(kind.guns()),
                    "{at}"
                );
                if kind.guns() > 0 {
                    let mount = design.combat.weapon.unwrap();
                    assert_eq!(mount.damage, if kind.ed() { 30 } else { 15 }, "{at}");
                    assert_eq!((mount.delay, mount.range.tiles()), (20, 8), "{at}");
                }
                if matches!(kind, GridKind::EdSupply | GridKind::UcsSupply) {
                    assert_eq!((kind.demand(), kind.guns()), (50, 0), "{at}");
                    assert_eq!(design.combat.max_hp, 2400, "{at}");
                    assert!(design.combat.weapon.is_none(), "{at}");
                }
                if kind == GridKind::EdHeavy {
                    assert_eq!(design.site.footprint, Footprint::SINGLE, "{at}");
                    assert_eq!(kind.demand(), 20, "{at}");
                    assert_eq!(
                        design.parts.each_ref().map(Option::as_deref),
                        [Some("EDCCA1"), Some("EDCCH1"), Some("EDCCH1"), None],
                        "{at}"
                    );
                    let c = design.combat;
                    assert_eq!((c.armor, c.sight), (75, 4), "{at}");
                    let hull = if version == "Update21.wd" {
                        (1800, 10000)
                    } else {
                        (1350, 15000)
                    };
                    assert_eq!((c.max_hp, c.max_temperature), hull, "{at}");
                }
                if checked.insert(object.entry.to_ascii_lowercase()) {
                    let mesh = data.mesh(params.mesh_name(&object.entry).unwrap())?;
                    for facing in [0, 64, 128, 192] {
                        assert_eq!(
                            kind.footprint(facing)?,
                            mesh.footprint(facing)?,
                            "{at} facing {facing}"
                        );
                    }
                }
            }
            assert_eq!(checked.len(), 12, "{version}");
            let mut reactor = placements
                .iter()
                .find(|(_, p)| p.entry.eq_ignore_ascii_case("UCSBPR"))
                .unwrap()
                .1
                .clone();
            reactor.links.swap(0, 1);
            assert!(params.placed_grid(&reactor).is_err(), "{version}");
            reactor.links = [None, None];
            assert!(params.placed_grid(&reactor).is_err(), "{version}");
            reactor.entry = "UCSBHT".into();
            reactor.parts.push("UCSCSCH1".into());
            assert!(params.placed_grid(&reactor)?.is_none(), "{version}");
        }
        Ok(())
    }
}
