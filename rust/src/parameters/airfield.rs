//! Public bases make unarmed aircraft. LC shares its existing factory
//! queue with ground units (Building::record_in_production).
use super::{
    BUILDING, Combat, ED_COURIER, Electronics, Footprint, Parameters, Product, Travel, UCS_BASE,
    invalid, io, supply::Part,
};
use crate::mission::{Layer, Placement};
use crate::world::CourierDesign;

// Occupied cells and anchor, indexed by facing >> 6. Local meshes are
// optional for headless deployments and never needed to restore a game.
const BASES: [(&str, u8, [u32; 4]); 2] = [
    (UCS_BASE, 1, [0x3000_00ee, 0xccc0, 0xc000_7700, 0xf000_0333]),
    ("EDBBA", 2, [0x3000_00cc, 0xcc00, 0xc000_3300, 0xf000_0033]),
];

pub(crate) fn valid_airfield_shape(side: u8, shape: Footprint) -> bool {
    BASES
        .iter()
        .any(|&(_, faction, masks)| side == faction && masks.contains(&shape.raw()))
}

// Reader::object retains only the first mount mask. Check all four here,
// along with the integral slots and the carried-building reference.
pub(super) fn stock_layout(
    key: &str,
    slots: [Option<&[u8]>; 4],
    link: Option<&[u8]>,
    values: &[Option<u32>; 66],
) -> bool {
    let second = match key {
        "ucsbba" => 0,
        "edbba" => 32,
        _ => return false,
    };
    values[4..6] == [Some(1000), Some(500)]
        && values[27..34] == [4112, second, 0, 0, 5, 0, 0].map(Some)
        && slots == [Some(b"".as_slice()); 4]
        && link == Some(b"".as_slice())
}

impl Parameters {
    pub(crate) fn airfield(&self, p: &Placement) -> io::Result<Option<(u8, Footprint, Combat)>> {
        let Some((name, side, masks)) = BASES
            .into_iter()
            .find(|(name, _, _)| p.entry.eq_ignore_ascii_case(name))
        else {
            return Ok(None);
        };
        if p.at.layer != Layer::Surface
            || !p.parts.is_empty()
            || p.shield != -1
            || p.electronics != 0
        {
            return Ok(None);
        }
        let bad = || invalid(format!("invalid placed airfield {name}"));
        let hull = self.object(name).ok_or_else(bad)?;
        let power = self.base_power(name)?;
        let combat = self.placed_combat(p)?;
        if p.links != [None, None]
            || hull.kind != BUILDING
            || hull.side != u32::from(side)
            || !hull.grid_layout
            || !hull
                .mesh
                .as_deref()
                .is_some_and(|mesh| mesh.eq_ignore_ascii_case(name))
            || (
                power.purpose,
                power.demand,
                power.carries,
                power.output,
                power.reach,
                power.source_reach,
            ) != (5, 50, 0, 0, 0, 0)
            || self.self_repair(name)? != 0
            || combat.max_hp != if side == 1 { 3600 } else { 3000 }
            || !matches!(combat.max_temperature, 25000 | 30000)
            || (combat.armor, combat.sight) != (0, 2)
        {
            return Err(bad());
        }
        let shape = Footprint::decode(masks[usize::from(p.facing >> 6)])?;
        Ok(Some((side, shape, combat)))
    }

    pub(crate) fn courier_design(&self, side: u8) -> io::Result<CourierDesign> {
        let (name, mesh) = match side {
            1 => ("UCSUAS1", "UCSUAS"),
            2 => (ED_COURIER, "EDUAS"),
            3 => ("LCUAS1", "LCUAS"),
            _ => return Err(invalid("unknown courier faction")),
        };
        let bad = || invalid(format!("invalid courier design {name}"));
        let hull = self.object(name).ok_or_else(bad)?;
        // Part::Courier requires group 1, OBJECT_SUPPLY_VEHICLE and
        // the cargo room from field 49, independent of weapon magazines.
        let Some(Part::Courier(room)) = hull.supply else {
            return Err(bad());
        };
        let (price, ticks) = hull.production.ok_or_else(bad)?;
        let rotor = self.aircraft_rotor(name).ok_or_else(bad)?;
        let repair = self.self_repair(name)?;
        let combat = self.combat(name, &[])?;
        // Update21 changes price, HP, armor and sight together.
        if hull.side != u32::from(side)
            || self.prerequisites(name) != Some(&[])
            || !hull
                .mesh
                .as_deref()
                .is_some_and(|key| key.eq_ignore_ascii_case(mesh))
            || hull.fit_mask != 0
            || hull.moves != Some(if side == 2 { 34 } else { 36 })
            || (room, ticks) != (500, 300)
            || repair != u16::from(side == 3)
            || combat.travel != Travel::vehicle(8)
            || combat.max_temperature != if side == 2 { 80 } else { 100 }
            || combat.electronics
                != Some(Electronics {
                    threshold: 200,
                    recovers: side == 3,
                })
            || combat.weapon.is_some()
            || combat.shield.is_some()
            || !matches!(
                (price, combat.max_hp, combat.armor, combat.sight),
                (400, 900, 0, 2) | (800, 1000, 25, 1)
            )
        {
            return Err(bad());
        }
        Ok(CourierDesign {
            product: Product {
                combat,
                price,
                ticks: ticks as u16,
            },
            rotor,
            repair,
            side,
            room: room as u16,
        })
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::archive::Archive;

    #[test]
    fn bases_require_empty_integral_slots_and_faction_specific_shapes() -> io::Result<()> {
        let empty = Some(b"".as_slice());
        let mut values = [Some(0); 66];
        values[4] = Some(1000);
        values[5] = Some(500);
        values[27] = Some(4112);
        values[31] = Some(5);
        for (key, side, masks) in BASES {
            let key = key.to_ascii_lowercase();
            values[28] = Some(if side == 2 { 32 } else { 0 });
            let slots = [empty; 4];
            assert!(stock_layout(&key, slots, empty, &values));
            assert!(!stock_layout(&key, slots, Some(b"UCSBPR"), &values));
            let mut armed = slots;
            armed[3] = Some(b"EDCCA1");
            assert!(!stock_layout(&key, armed, empty, &values));
            values[28] = None;
            assert!(!stock_layout(&key, slots, empty, &values));
            assert!(!valid_airfield_shape(side, Footprint::SINGLE));
            for raw in masks {
                let shape = Footprint::decode(raw)?;
                assert_eq!(shape.offsets().count(), if side == 2 { 4 } else { 6 });
                for faction in 0..=3 {
                    assert_eq!(valid_airfield_shape(faction, shape), faction == side);
                }
            }
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_airfields_and_couriers_match_all_catalogs() -> io::Result<()> {
        let dir = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
        let data = Archive::open(&dir)?;
        let (aegean, _) = data.mission("aegeansea")?;
        let (providence, _) = data.mission("providence")?;
        for version in [
            "Parameters.wd",
            "Update001.wd",
            "update002.wd",
            "Update21.wd",
        ] {
            let mut params = Archive::parse(std::fs::read(dir.join(version))?)?.parameters()?;
            let updated = version == "Update21.wd";
            let mut counts = [0; 2];
            for p in aegean.placements() {
                let Some((side, shape, combat)) = params.airfield(p)? else {
                    continue;
                };
                counts[usize::from(side - 1)] += 1;
                assert_eq!(combat.max_temperature, if updated { 25000 } else { 30000 });
                assert!(valid_airfield_shape(side, shape));
                let mesh = data.mesh(params.mesh_name(&p.entry).unwrap())?;
                let mut rotated = p.clone();
                for facing in [0, 64, 128, 192] {
                    rotated.facing = facing;
                    assert_eq!(
                        params.airfield(&rotated)?,
                        Some((side, mesh.footprint(facing)?, combat)),
                        "{version} {} {facing}",
                        p.entry
                    );
                }
                rotated.links[0] = Some((1, 1));
                assert!(params.airfield(&rotated).is_err());
            }
            assert_eq!(counts, [4, 2], "{version}");
            assert!(params.courier_design(0).is_err());
            for (side, key) in [(1, "UCSUAS1"), (2, "EDUAS1"), (3, "LCUAS1")] {
                let d = params.courier_design(side)?;
                assert_eq!(
                    (d.side, d.rotor, d.repair),
                    (side, side == 2, u16::from(side == 3))
                );
                assert_eq!((d.room, d.product.ticks), (500, 300));
                assert_eq!(d.product.price, if updated { 800 } else { 400 });
                let mesh = data.mesh(params.mesh_name(key).unwrap())?;
                let mut count = 0;
                for p in providence
                    .placements()
                    .iter()
                    .filter(|p| p.entry.eq_ignore_ascii_case(key))
                {
                    assert_eq!(
                        params.placed_combat(p)?,
                        d.product.combat,
                        "{version} {key}"
                    );
                    assert_eq!(mesh.footprint(p.facing)?, Footprint::SINGLE);
                    count += 1;
                }
                assert_eq!(count, 3);
                let key = key.to_ascii_lowercase();
                let unit = params.entries.get_mut(&key).unwrap().as_mut().unwrap();
                unit.supply = Some(Part::Courier(499));
                assert!(params.courier_design(side).is_err());
            }
        }
        Ok(())
    }
}
