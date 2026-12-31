//! Installed ED builders use the small tower's single integral chain gun.
use super::{AIR, Building, ED_TOWER, ED_TOWER_GUN, GROUND, Parameters, Plan, Stats, invalid, io};

impl Parameters {
    pub(crate) fn ed_tower(&self) -> io::Result<Option<Plan>> {
        // Small synthetic builder tables can omit the whole tower family.
        // A partial or invalid family must not silently disable construction.
        if [ED_TOWER, ED_TOWER_GUN]
            .iter()
            .all(|key| self.prerequisites(key).is_none())
        {
            return Ok(None);
        }
        let tower = self.ed_building(Building::Tower)?;
        let mount = self
            .ed
            .iter()
            .find(|d| d.group == 2 && d.name.eq_ignore_ascii_case(ED_TOWER_GUN) && tower.accepts(d))
            .and_then(|d| self.object(&d.name))
            .ok_or_else(|| invalid("missing ED small tower gun"))?;
        let Stats::Mount { targets, ammo, .. } = &mount.stats else {
            return Err(invalid("invalid ED small tower mount"));
        };
        if *targets != (GROUND | AIR) || self.prerequisites(ammo) != Some(&[]) {
            return Err(invalid("unsupported ED small tower targets or ammunition"));
        }
        let mut plan = self.facility_plan(tower)?;
        plan.combat.weapon = self.weapon(&mount.stats, GROUND)?;
        plan.combat.sight = plan.combat.sight.max(mount.sight);
        if !plan.valid_tower() {
            return Err(invalid("invalid ED small tower plan"));
        }
        Ok(Some(plan))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::archive::Archive;
    use crate::mesh::Footprint;
    use crate::world::{AirWeapon, Effect, Travel, Weapon};

    #[test]
    fn tower_requires_its_named_integral_gun_and_no_other_mounts() -> io::Result<()> {
        use crate::parameters::{AMMUNITION, BUILDING, WEAPON, tests::entry};
        let mut bytes = b"PAR\0".to_vec();
        for n in [0u32, 3, 0, 2, 4, 1] {
            bytes.extend(n.to_le_bytes());
        }
        let mut tower = [0; 82];
        tower[0] = BUILDING;
        tower[4..6].copy_from_slice(&[200, 300]);
        tower[14] = 500;
        tower[27] = 16;
        entry(&mut bytes, b"edbst", &tower, None);
        // The four string keys replace numeric words in this fixture.
        let fields = bytes.len() - tower.len() * 4;
        for slot in [34, 36, 38, 40] {
            bytes[fields - tower.len() + slot] = 1;
        }
        let mount = fields + 34 * 4;
        bytes[mount..mount + 4].copy_from_slice(&6u32.to_le_bytes());
        bytes.splice(mount + 4..mount + 4, *b"EdCCH1");

        let mut gun = [0; 37];
        gun[0] = WEAPON;
        gun[14] = 2;
        gun[15] = 16;
        gun[26..35].copy_from_slice(&[4, 3, 8, 0, 0, 20, 1, 0, 200]);
        for n in [2u32, 2, 1] {
            bytes.extend(n.to_le_bytes());
        }
        entry(&mut bytes, b"EDCCH1", &gun, Some(b"bullet"));
        for n in [0u32, 3, 1] {
            bytes.extend(n.to_le_bytes());
        }
        let mut ammo = [0; 36];
        ammo[0] = AMMUNITION;
        ammo[21] = 4;
        ammo[32..34].copy_from_slice(&[2, 15]);
        entry(&mut bytes, b"bullet", &ammo, None);
        bytes.extend([0; 8]);
        let plan = Parameters::parse(&bytes)?.ed_tower()?.unwrap();
        assert_eq!(plan.combat.sight, 2);
        assert_eq!(plan.combat.weapon.unwrap().damage, 15);
        bytes[mount + 9] = b'2';
        assert!(Parameters::parse(&bytes)?.ed_tower().is_err());
        bytes[mount + 9] = b'1';
        let extra = mount + 8 + 6;
        bytes[extra..extra + 4].copy_from_slice(&6u32.to_le_bytes());
        bytes.splice(extra + 4..extra + 4, *b"EDCCH1");
        assert!(Parameters::parse(&bytes)?.ed_tower().is_err());
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed_small_tower_resolves_the_integral_dual_gun() -> io::Result<()> {
        let wd = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
        let installed = Archive::open(&wd)?;
        let mut original =
            Archive::parse(std::fs::read(wd.join("Parameters.wd"))?)?.parameters()?;
        original.read_footprints(&installed);
        for (mut params, hp, ticks) in [(original, 350, 500), (installed.parameters()?, 500, 300)] {
            let plan = params.ed_tower()?.unwrap();
            assert!(
                params
                    .ed_building_design(Building::Tower)?
                    .eq_ignore_ascii_case(ED_TOWER)
            );
            assert_eq!(plan.footprint, Footprint::SINGLE);
            assert_eq!((plan.price, plan.ticks, plan.demand), (200, ticks, 0));
            let combat = plan.combat;
            assert_eq!((combat.max_hp, combat.armor, combat.sight), (hp, 50, 2));
            assert_eq!(combat.travel, Travel::Instant);
            assert!(combat.shield.is_none() && combat.electronics.is_none());
            assert_eq!(
                params.air_weapon(&[ED_TOWER_GUN.into()])?,
                AirWeapon::Shared
            );
            assert_eq!(
                combat.weapon,
                Some(Weapon {
                    damage: 15,
                    rounds: 1,
                    range: 8.into(),
                    delay: 20,
                    burst_hold: Some(0),
                    effect: Effect::Traced,
                    magazine: None,
                    harm: 2,
                })
            );

            let i = params.ed.iter().position(|d| d.small_tower).unwrap();
            params.ed[i].demand = 1;
            assert!(params.ed_tower().is_err());
            params.ed[i].demand = 0;
            params.ed[i].small_tower = false;
            assert!(params.ed_tower().is_err());
            params.ed[i].small_tower = true;
            let key = ED_TOWER_GUN.to_ascii_lowercase();
            let mount = params.entries.get_mut(&key).unwrap().as_mut().unwrap();
            let Stats::Mount { targets, .. } = &mut mount.stats else {
                panic!("expected ED weapon")
            };
            *targets = GROUND;
            assert!(params.ed_tower().is_err());
            params.entries.remove(&key);
            assert!(params.ed_tower().is_err());
        }
        Ok(())
    }
}
