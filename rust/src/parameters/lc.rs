//! LC surface defense. Production uses an unlocked ground design. Existing
//! facilities keep the integral parts declared on their parameter entries.
use super::{Parameters, Product, ShieldLevel, WEAPON, invalid, io};
use crate::mesh::Footprint;
use crate::mission::Placement;
use crate::world::{Combat, LcSite};

pub const LC_DEFENDER: &str = "LCUMO1";
pub const LC_DEFENDER_GUN: &str = "LCWSR1";

pub(super) struct Facility {
    parts: [Option<String>; 4],
    panels: u16,
    battery_room: u16,
    loading_ticks: u16,
    sale_ticks: u16,
}

impl Facility {
    pub(super) fn read(names: [Option<&[u8]>; 4], values: &[Option<u32>]) -> io::Result<Box<Self>> {
        let mut parts = [const { None }; 4];
        for (part, name) in parts.iter_mut().zip(names) {
            let name = name.ok_or_else(|| invalid("missing LC mount key"))?;
            if name.is_empty() {
                continue;
            };
            if name.len() > 255 || name.contains(&0) {
                return Err(invalid("invalid integral component name"));
            }
            *part = Some(name.iter().copied().map(char::from).collect());
        }
        let number = |index: usize| {
            values[index]
                .and_then(|n| u16::try_from(n).ok())
                .ok_or_else(|| invalid("invalid LC facility field"))
        };
        number(53)?;
        number(57)?;
        let controller = values[31] == Some(2);
        let mine = values[31] == Some(31);
        Ok(Box::new(Self {
            parts,
            battery_room: if values[31] == Some(4) {
                number(60)?
            } else {
                0
            },
            panels: if controller { number(56)? } else { 0 },
            loading_ticks: if mine { number(62)? } else { 0 },
            sale_ticks: if mine { number(65)? } else { 0 },
        }))
    }
}

pub(crate) struct FacilityDesign {
    pub site: LcSite,
    pub combat: Combat,
    pub parts: [Option<String>; 4],
}

impl Parameters {
    /// The second LC ground chassis carries more armor than the scout.
    /// Its light rocket launcher is compatible without research.
    pub(crate) fn lc_defender(&self) -> io::Result<Product> {
        let design = |group, name: &str| {
            self.lc
                .iter()
                .find(|d| d.group == group && d.name.eq_ignore_ascii_case(name))
                .ok_or_else(|| invalid(format!("missing unlocked LC component {name}")))
        };
        let hull = design(1, LC_DEFENDER)?;
        let gun = design(2, LC_DEFENDER_GUN)?;
        if !self.drives_on_land(&hull.name)
            || !hull.accepts(gun)
            || self.kind(&gun.name) != Some(WEAPON)
        {
            return Err(invalid("incompatible LC defender"));
        }
        let product = self.product(hull, gun)?;
        if product.combat.weapon.is_none() {
            return Err(invalid("LC defender requires a ground weapon"));
        }
        Ok(product)
    }

    /// One complete block in script order. Each pair of arrival points uses
    /// the same six designs, including both copies of the cannon tank.
    pub fn lc_raiders(&self) -> io::Result<[super::Raider; 6]> {
        let tank = self.raider("EDUST3", "EDWCA2", -1)?;
        Ok([
            self.raider("EDUOH1", "EDWSL3", 2)?,
            self.raider("EDUOH1", "EDWSR3", 2)?,
            self.raider("EDUST3", "EDWSR3", -1)?,
            tank,
            tank,
            self.raider("EDUA11", "EDWAR2", -1)?,
        ])
    }

    pub(crate) fn lc_facility(
        &self,
        placement: &Placement,
        footprint: Footprint,
    ) -> io::Result<FacilityDesign> {
        let name = &placement.entry;
        let design = self
            .lc
            .iter()
            .find(|d| d.group == 4 && d.name.eq_ignore_ascii_case(name))
            .ok_or_else(|| invalid("missing LC building design"))?;
        let facility = design
            .facility
            .as_ref()
            .ok_or_else(|| invalid("missing LC facility"))?;
        let kind = self
            .object(name)
            .and_then(|o| o.purpose)
            .and_then(|n| i32::try_from(n).ok())
            .ok_or_else(|| invalid("invalid LC building purpose"))?;
        if !placement.parts.is_empty() {
            return Err(invalid("unexpected equipment on LC installation"));
        }

        // Building::own_set_up mounts the resolved references at fields
        // 35/37/39/41 (src/buildingticks.cpp). Solar panels have a
        // non-weapon component in the same array.
        let parts: Vec<_> = facility.parts.iter().flatten().cloned().collect();
        let mut combat = self.profile(name, &parts, ShieldLevel::Installed(placement.shield))?;
        let mut guns = 0;
        for key in &parts {
            let mount = self
                .object(key)
                .ok_or_else(|| invalid("missing integral LC equipment"))?;
            if mount.kind == WEAPON {
                let gun = self
                    .weapon(&mount.stats, super::GROUND)?
                    .ok_or_else(|| invalid("unsupported LC defense weapon"))?;
                if combat.weapon.is_some_and(|w| w != gun) {
                    return Err(invalid("unsupported mixed LC defense weapons"));
                }
                combat.weapon = Some(gun);
                guns += 1;
            } else if kind != 23 || mount.kind != 2 {
                return Err(invalid("unsupported LC facility component"));
            }
        }
        let narrow = |value| u16::try_from(value).map_err(|_| invalid("invalid LC power value"));
        Ok(FacilityDesign {
            combat,
            site: LcSite {
                footprint,
                kind,
                guns,
                demand: narrow(design.demand)?,
                generation: narrow(design.capacity)?,
                panels: facility.panels,
                battery_room: facility.battery_room,
                loading_ticks: facility.loading_ticks,
                sale_ticks: facility.sale_ticks,
            },
            parts: facility.parts.clone(),
        })
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_lc_defenses_and_production() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = crate::archive::Archive::open(std::path::Path::new(&dir))?;
        let params = data.parameters()?;
        let defender = params.lc_defender()?;
        assert_eq!((defender.price, defender.ticks), (700, 1200));
        assert_eq!((defender.combat.max_hp, defender.combat.armor), (300, 50));
        let wave = params.lc_raiders()?;
        assert!(wave.iter().all(|r| r.combat.weapon.is_some()));
        assert_eq!(wave[3].combat, wave[4].combat);
        let (mission, _) = data.mission("!ds_lcmission1")?;
        let mut totals = [0u32; 6];
        let mut dual_towers = 0;
        for (_, u) in mission
            .units_by_kind(|key| params.kind(key))
            .filter(|(_, u)| u.player == 3)
        {
            let d = params.lc_facility(u, Footprint::SINGLE)?;
            totals[0] += 1;
            totals[1] += u32::from(d.site.generation);
            totals[2] += u32::from(d.site.panels);
            totals[3] += u32::from(d.site.demand);
            totals[4] += u32::from(d.site.guns);
            totals[5] += u32::from(d.site.battery_room);
            if d.site.guns > 0 {
                let gun = d.combat.weapon.unwrap();
                // Each physical mount fires once, including the identical
                // pairs on the five cannon and four rocket installations.
                assert_eq!(gun.rounds, 1);
                dual_towers += u32::from(d.site.guns == 2);
                let stats = (gun.damage, gun.delay);
                assert!(matches!(stats, (15, 20) | (20, 18)));
            }
            if d.site.kind == 31 {
                assert_eq!((d.site.loading_ticks, d.site.sale_ticks), (285, 50));
            }
        }
        assert_eq!(totals, [64, 2000, 20, 1015, 29, 2000]);
        assert_eq!(dual_towers, 9);
        Ok(())
    }
}
