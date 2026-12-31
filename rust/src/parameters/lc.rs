//! LC surface defense. Production uses an unlocked ground design. Existing
//! facilities keep the integral parts declared on their parameter entries.
use super::{Parameters, Product, ShieldLevel, WEAPON, invalid, io};
use crate::mesh::Footprint;
use crate::mission::Placement;
use crate::world::{Combat, Effect, LcSite, OrbitPlan, Orbital};

#[cfg(test)]
mod placement_test;

pub const LC7_DEFENDER: &str = "LCULU3";
pub const LC7_GUN: &str = "LCWSR3";
pub const LC8_DEFENDER: &str = "LCUHT1";
pub const LC8_GUN: &str = "LCWHC1";

pub(super) fn campaign_part(name: &str) -> bool {
    [LC7_DEFENDER, LC7_GUN, LC8_DEFENDER, LC8_GUN]
        .iter()
        .any(|n| name.eq_ignore_ascii_case(n))
}

fn orbital_design(building: Orbital) -> &'static str {
    match building {
        Orbital::Factory => "LCBBF",
        Orbital::Controller => "LCBPP",
        Orbital::Panel => "LCBSB",
        Orbital::Battery => "LCBBA",
        Orbital::Mine => "LCBMR",
        Orbital::Tower => "LCBDE",
    }
}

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

// The generic placement loader needs only Parameters.wd. These are the
// canonical occupied cells and anchors of the installed models by heading.
// The twin turret stands across the tile axis of the power buildings.
const TWIN: [u32; 4] = [0x3000_000c, 0x8800, 0xc000_3000, 0xf000_0011];
const POWER: [u32; 4] = [0x3000_0088, 0xc000, 0xc000_1100, 0xf000_0003];
const SUPPLY: [u32; 4] = [0x3000_00ee, 0xccc0, 0xc000_7700, 0xf000_0333];

pub(crate) fn valid_lc_supply_shape(shape: Footprint) -> bool {
    SUPPLY.contains(&shape.raw())
}

impl Parameters {
    /// Public skirmishes support the stock LC grid and its integral
    /// defenses. Leave custom loadouts and artillery to other rules.
    pub(crate) fn placed_lc(&self, object: &Placement) -> io::Result<Option<FacilityDesign>> {
        let name = &object.entry;
        let heading = usize::from(object.facing >> 6);
        let single = Footprint::SINGLE.raw();
        let (kind, shape, keys): (_, _, &[&str]) = match name.to_ascii_uppercase().as_str() {
            "LCBNE" => (0, single, &["LCCSR1"]),
            "LCBGA" => (0, TWIN[heading], &["LCCSR1", "LCCSR1"]),
            "LCBDE" => (0, TWIN[heading], &["LCCCH1", "LCCCH1"]),
            "LCBPP" => (2, POWER[heading], &[]),
            "LCBBA" => (4, POWER[heading], &[]),
            "LCBAB" => (8, SUPPLY[heading], &[]),
            "LCBSB" => (23, single, &["LCCSB"]),
            _ => return Ok(None),
        };
        if !object.parts.is_empty() || object.shield != -1 || object.electronics != 0 {
            return Ok(None);
        }
        if self.kind(name) != Some(super::BUILDING)
            || !self
                .mesh_name(name)
                .is_some_and(|mesh| mesh.eq_ignore_ascii_case(name))
        {
            return Err(invalid("invalid LC placement model"));
        }
        let design = self.facility_design(name, object.shield, Footprint::decode(shape)?)?;
        let site = design.site;
        let mounts_match =
            design
                .parts
                .iter()
                .enumerate()
                .all(|(slot, part)| match (keys.get(slot), part) {
                    (Some(expected), Some(actual)) => actual.eq_ignore_ascii_case(expected),
                    (None, None) => true,
                    _ => false,
                });
        let power = self.base_power(name)?;
        if site.kind != kind
            || !mounts_match
            || !site.valid_placed(design.combat)
            || (!matches!(kind, 0 | 8) && site.demand != 0)
            || (kind == 8
                && (site.demand != 50
                    || object.links != [None, None]
                    || (power.carries, power.output, power.reach, power.source_reach)
                        != (0, 0, 0, 0)))
            || (kind == 2 && !matches!((power.reach, power.source_reach), (80, 80) | (500, 500)))
        {
            return Err(invalid("invalid LC placement purpose, mounts or power"));
        }
        if kind == 0 {
            let shared = matches!(self.object(keys[0]).map(|o| &o.stats),
                Some(super::Stats::Mount { targets, .. }) if *targets == (super::GROUND | super::AIR));
            let effect = design.combat.weapon.map(|gun| gun.effect);
            let correct_gun = matches!(
                (keys[0], effect),
                ("LCCSR1", Some(Effect::PointRocket(_))) | ("LCCCH1", Some(Effect::Traced))
            );
            if !shared || !correct_gun || usize::from(site.guns) != keys.len() {
                return Err(invalid("expected shared LC tower guns"));
            }
        }
        Ok(Some(design))
    }

    /// The second LC ground chassis carries more armor than the scout.
    /// Its light rocket launcher is compatible without research.
    pub(crate) fn lc_defender(&self) -> io::Result<Product> {
        self.lc_product(LC_DEFENDER, LC_DEFENDER_GUN)
    }

    // Use the upgraded rocket vehicle deployed earlier in this campaign.
    pub(crate) fn lc7_defender(&self) -> io::Result<Product> {
        self.lc_product(LC7_DEFENDER, LC7_GUN)
    }

    // Retain the siege tank available from the earlier LC relief column.
    pub(crate) fn lc8_defender(&self) -> io::Result<Product> {
        self.lc_product(LC8_DEFENDER, LC8_GUN)
    }

    fn lc_product(&self, hull: &str, gun: &str) -> io::Result<Product> {
        let design = |group, name: &str| {
            self.lc
                .iter()
                .find(|d| d.group == group && d.name.eq_ignore_ascii_case(name))
                .ok_or_else(|| invalid(format!("missing unlocked LC component {name}")))
        };
        let hull = design(1, hull)?;
        let gun = design(2, gun)?;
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
        if self.aircraft_rotor("EDUA11") != Some(true) {
            return Err(invalid("LC1 wave requires a rotorcraft"));
        }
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
        if !placement.parts.is_empty() {
            return Err(invalid("unexpected equipment on LC installation"));
        }
        self.facility_design(&placement.entry, placement.shield, footprint)
    }

    pub fn orbital_appearance(
        &self,
        building: Orbital,
    ) -> io::Result<crate::deployment::Appearance> {
        let name = orbital_design(building);
        let facility = self
            .facility(name)?
            .facility
            .as_ref()
            .ok_or_else(|| invalid("missing LC facility"))?;
        Ok(crate::deployment::Appearance {
            hull: name.into(),
            parts: facility.parts.clone(),
        })
    }

    pub(crate) fn lc7_plans(&self, data: &crate::archive::Archive) -> io::Result<[OrbitPlan; 6]> {
        let plan = |building| {
            let name = orbital_design(building);
            let design = self.facility(name)?;
            let mesh = self
                .mesh_name(name)
                .ok_or_else(|| invalid("missing orbital building mesh"))?;
            let footprint = data.mesh(mesh)?.footprint(0)?;
            let facility = self.facility_design(name, -1, footprint)?;
            let ticks = u16::try_from(design.ticks)
                .map_err(|_| invalid("invalid orbital construction time"))?;
            if facility.site.kind != building.kind()
                || ticks == 0
                || !(1..=i32::MAX as u32).contains(&design.price)
            {
                return Err(invalid("invalid orbital construction plan"));
            }
            Ok(OrbitPlan {
                site: facility.site,
                combat: facility.combat,
                price: design.price,
                ticks,
            })
        };
        let [a, b, c, d, e, f] = Orbital::ALL.map(plan);
        Ok([a?, b?, c?, d?, e?, f?])
    }

    fn facility(&self, name: &str) -> io::Result<&super::Design> {
        self.lc
            .iter()
            .find(|d| d.group == 4 && d.name.eq_ignore_ascii_case(name))
            .ok_or_else(|| invalid("missing LC building design"))
    }

    fn facility_design(
        &self,
        name: &str,
        shield: i8,
        footprint: Footprint,
    ) -> io::Result<FacilityDesign> {
        let design = self.facility(name)?;
        let facility = design
            .facility
            .as_ref()
            .ok_or_else(|| invalid("missing LC facility"))?;
        let kind = self
            .object(name)
            .and_then(|o| o.purpose)
            .and_then(|n| i32::try_from(n).ok())
            .ok_or_else(|| invalid("invalid LC building purpose"))?;
        // Building::own_set_up mounts the resolved references at fields
        // 35/37/39/41 (src/buildingticks.cpp). Solar panels have a
        // non-weapon component in the same array.
        let parts: Vec<_> = facility.parts.iter().flatten().cloned().collect();
        let mut combat = self.profile(name, &parts, ShieldLevel::Installed(shield))?;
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
        let plans = params.lc7_plans(&data)?;
        assert_eq!(
            plans.map(|p| (p.site.kind, p.price, p.ticks)),
            [
                (33, 2800, 440),
                (2, 1000, 300),
                (23, 80, 200),
                (4, 1000, 440),
                (31, 1500, 440),
                (0, 600, 300)
            ]
        );
        assert_eq!(plans[5].site.guns, 2);
        assert!(plans[5].combat.weapon.is_some());
        let heavy = params.lc7_defender()?;
        assert_eq!((heavy.price, heavy.ticks), (500, 800));
        assert_eq!(heavy.combat.weapon.unwrap().damage, 40);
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
