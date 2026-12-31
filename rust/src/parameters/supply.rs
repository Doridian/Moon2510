//! Supply data only. Loading a weapon at a center is distinct from its
//! autonomous magazine and must not silently give it a timed refill.
use super::{
    AIR, AMMUNITION, BUILDING, Combat, DesignKind, ED7_ROCKET, Effect, GROUND, GroundDesign,
    Parameters, Plan, Product, RocketKind, Stats, VEHICLE, WEAPON, invalid, io,
};
use crate::{
    archive::Archive,
    eco::{Script, startup::Report},
    mesh::Footprint,
    mission::Placement,
    research::{Mode, Queue},
};
use std::collections::BTreeSet;

pub const ED_SUPPLY_CENTER: &str = "EDBAB";
pub const ED_COURIER: &str = "EDUAS1";
const SUPPLY_VEHICLE: u32 = 0x01c0_0101;

#[derive(Clone, Copy)]
pub(super) enum Part {
    Center { price: u32, ticks: u32, demand: u32 },
    Courier(u32),
    Magazine(u32),
    Round { price: u32, weight: u32 },
}
impl Part {
    // src/supply.cpp, buildingloads.cpp and weapon.cpp. Preserve the raw
    // fields until a caller opts into logistics for this particular entry.
    pub(super) fn read(group: u32, kind: u32, values: &[Option<u32>; 66]) -> Option<Self> {
        match (group, kind) {
            (4, BUILDING) if values[31] == Some(8) => Some(Self::Center {
                price: values[4]?,
                ticks: values[5]?,
                demand: values[53]?,
            }),
            (1, SUPPLY_VEHICLE) => Some(Self::Courier(values[49]?)),
            (2, WEAPON) if values[32]? == 1 => Some(Self::Magazine(values[34]?)),
            (3, AMMUNITION) => Some(Self::Round {
                price: values[4]?,
                weight: values[23]?,
            }),
            _ => None,
        }
    }
}

/// A single external magazine. Price and weight apply to each round.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct SupplyAmmo<'a> {
    pub gun: &'a str,
    pub ammo: &'a str,
    pub capacity: u16,
    /// Rounds consumed by one volley from this mount.
    pub rounds: u16,
    pub price: u32,
    /// MIS_EDG1 artillery rounds have zero weight and still need delivery.
    pub weight: u16,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct SupplyLoad {
    pub rounds: u16,
    pub weight: u16,
    pub price: u32,
}

impl SupplyAmmo<'_> {
    /// Building::find_lacking_ammunition accepts the entire deficit of a
    /// mount if it fits. Another mount may have to wait for a later trip.
    pub fn load(self, remaining: u16, room: u16, credits: u32) -> Option<SupplyLoad> {
        let rounds = self.capacity.checked_sub(remaining)?;
        let weight = rounds.checked_mul(self.weight)?;
        let price = u32::from(rounds).checked_mul(self.price)?;
        (rounds > 0 && weight <= room && price <= credits).then_some(SupplyLoad {
            rounds,
            weight,
            price,
        })
    }
}

/// Supply infrastructure and fixed external guns used by the early ED assault
/// and late ED defenders. Resolve a player-selected gun with [Parameters::ground_supply].
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct EdSupply<'a> {
    pub(crate) center: Plan,
    pub(crate) courier: Product,
    pub room: u16,
    pub light: SupplyAmmo<'a>,
    pub heavy: SupplyAmmo<'a>,
    pub rockets: SupplyAmmo<'a>,
}

impl EdSupply<'_> {
    pub fn center_price(&self) -> u32 {
        self.center.price
    }
    pub fn center_ticks(&self) -> u16 {
        self.center.ticks
    }
    pub fn center_demand(&self) -> u16 {
        self.center.demand
    }
    pub fn center_footprint(&self) -> Footprint {
        self.center.footprint
    }
    pub fn courier_price(&self) -> u32 {
        self.courier.price
    }
    pub fn courier_ticks(&self) -> u16 {
        self.courier.ticks
    }
}

impl Parameters {
    pub(super) fn product_belt(&self, design: &GroundDesign<'_>) -> io::Result<Option<u8>> {
        // Small catalogs can reuse the opening hull and gun names with
        // their own ammunition. They have no stock delivery profile.
        if ["MIS_CH1", "MIS_SC1", "MIS_SR1"]
            .iter()
            .all(|key| self.prerequisites(key).is_none())
        {
            return Ok(None);
        }
        // Ground designs select the best unlocked round in the group.
        // A delivery must refill the same round the product fires.
        if !matches!(self.object(design.weapon).map(|o| &o.stats),
            Some(Stats::Mount { ammo, .. }) if ammo.eq_ignore_ascii_case(design.ammo))
        {
            return Err(invalid("unexpected opening ammunition upgrade"));
        }
        self.placed_belt(design.weapon).map(Some)
    }

    // Each firing mount consumes one externally supplied round per volley.
    // Mixed defenses can have different capacities for each type of mount.
    pub(crate) fn placed_belt(&self, gun: &str) -> io::Result<u8> {
        let bad = || invalid(format!("invalid external magazine for {gun}"));
        let mount = self.object(gun).ok_or_else(bad)?;
        let Some(Part::Magazine(capacity)) = mount.supply else {
            return Err(bad());
        };
        let Stats::Mount {
            ammo,
            count: 1,
            auto_refill: None,
            ..
        } = &mount.stats
        else {
            return Err(bad());
        };
        let expected = match (gun.to_ascii_uppercase().as_str(), capacity) {
            (super::ED_TOWER_GUN | super::UCS_TOWER_GUN | "LCCCH1", 200)
            | ("UCSWTCH1" | "LCWCH1", 100) => "MIS_CH1",
            ("EDCCA1", 100) | ("EDWCA1", 60) => "MIS_SC1",
            // Update21 reduces the LC rocket launcher from 100 to 90.
            ("LCCSR1", 90 | 100) => "MIS_SR1",
            _ => return Err(bad()),
        };
        if !self.delivery_round(ammo, expected) {
            return Err(bad());
        }
        Ok(capacity as u8)
    }

    fn delivery_round(&self, ammo: &str, expected: &str) -> bool {
        let Some(round) = self.object(expected) else {
            return false;
        };
        ammo.eq_ignore_ascii_case(expected)
            && round.side == 0
            && self.prerequisites(expected) == Some(&[])
            && matches!(
                round.supply,
                Some(Part::Round {
                    price: 0,
                    weight: 1
                })
            )
    }

    // Only complete public vehicle loadouts have a known per-barrel
    // capacity. Never assign the first gun's magazine to a mixed mount.
    pub(crate) fn placed_vehicle_belt(
        &self,
        object: &Placement,
        combat: Combat,
    ) -> io::Result<Option<u8>> {
        let Some(first) = object.parts.first() else {
            return Ok(None);
        };
        if object.shield != -1
            || object.electronics != 0
            || !object
                .parts
                .iter()
                .all(|part| part.eq_ignore_ascii_case(first))
        {
            return Ok(None);
        }
        let hull = object.entry.to_ascii_uppercase();
        let key = first.to_ascii_uppercase();
        let (side, round, rounds) = match (hull.as_str(), key.as_str(), object.parts.len()) {
            ("UCSUSL1", "UCSWTSR1", 1) => (1, "MIS_SR1", 2),
            ("UCSUSL1", "UCSWTSC2", 1) => (1, "MIS_UCSSC1", 2),
            ("UCSUML1", "UCSWSSR1", 1) => (1, "MIS_SR1", 1),
            ("LCUMO3", "LCWSR3", 1) | ("LCUFG3", "LCWSR3", 4) => (3, "MIS_SR1", 2),
            _ => return Ok(None),
        };
        let bad = || invalid(format!("invalid placed magazine for {hull} with {key}"));
        let vehicle = self.object(&hull).ok_or_else(bad)?;
        let mount = self.object(&key).ok_or_else(bad)?;
        let gun = combat.weapon.ok_or_else(bad)?;
        let Some(Part::Magazine(capacity)) = mount.supply else {
            return Err(bad());
        };
        let Stats::Mount {
            ammo,
            targets,
            mode,
            ..
        } = &mount.stats
        else {
            return Err(bad());
        };
        // Update21 uses half of a two-shot burst for UCSWSSR1. Resolve the
        // cost from the decoded weapon, independently of linked mount count.
        use Effect::{PointRocket, Traced};
        use RocketKind::{Original, Updated};
        if vehicle.kind != VEHICLE
            || vehicle.side != side
            || mount.side != side
            || !super::production::masks_match(vehicle.fit_mask, mount.fit_mask)
            || !self.delivery_round(ammo, round)
            || gun.rounds != rounds
            || gun.magazine.is_some()
            || *targets
                != if gun.effect == Traced {
                    GROUND
                } else {
                    GROUND | AIR
                }
            || !matches!(
                (key.as_str(), gun.effect, *mode, capacity, gun.delay),
                ("UCSWTSR1", PointRocket(Original), 1, 50, 40)
                    | ("UCSWTSR1", PointRocket(Updated), 1, 50, 32)
                    | ("UCSWTSC2", Traced, 1, 200 | 120, 26)
                    | ("UCSWSSR1", PointRocket(Original), 0, 50, 20)
                    | ("UCSWSSR1", PointRocket(Updated), 2, 50, 13)
                    | ("LCWSR3", PointRocket(Original), 1, 110, 18)
                    | ("LCWSR3", PointRocket(Updated), 1, 100, 18)
            )
        {
            return Err(bad());
        }
        Ok(Some(capacity as u8))
    }

    /// ED10 starts with the first model of the launcher. The factory uses
    /// the third, which has the same ammunition but a different magazine.
    pub(crate) fn ed10_launcher(&self) -> io::Result<SupplyAmmo<'_>> {
        let gun = "EDWSR1";
        let Some(Stats::Mount { ammo, targets, .. }) = self.object(gun).map(|o| &o.stats) else {
            return Err(invalid("missing ED10 launcher"));
        };
        if targets & super::AIR == 0 {
            return Err(invalid("ED10 launcher cannot attack aircraft"));
        }
        self.supply_ammo(gun, ammo)
    }

    fn supply_ammo<'a>(&'a self, gun: &'a str, ammo: &'a str) -> io::Result<SupplyAmmo<'a>> {
        let bad = || invalid("invalid external ammunition");
        let narrow = |n| u16::try_from(n).map_err(|_| bad());
        let mount = self.object(gun).ok_or_else(bad)?;
        let Some(Part::Magazine(capacity)) = mount.supply else {
            return Err(bad());
        };
        let shell = self.object(ammo).ok_or_else(bad)?;
        let Some(Part::Round { price, weight }) = shell.supply else {
            return Err(bad());
        };
        let weapon = self
            .weapon_with_ammo(&mount.stats, GROUND, Some(ammo))?
            .ok_or_else(bad)?;
        if weapon.magazine.is_some()
            || !matches!(shell.side, 0 | 2)
            || mount.side != 2
            || capacity < u32::from(weapon.rounds)
            || capacity
                .checked_mul(price)
                .is_none_or(|cost| cost > i32::MAX as u32)
        {
            return Err(bad());
        }
        Ok(SupplyAmmo {
            gun,
            ammo,
            capacity: narrow(capacity)?,
            rounds: weapon.rounds,
            price,
            weight: narrow(weight)?,
        })
    }

    /// Check an already selected ED product against this installation. A
    /// self-refilling gun has no external load. This does not grant a design.
    pub fn ground_supply(&self, design: &GroundDesign<'_>) -> io::Result<Option<SupplyAmmo<'_>>> {
        let d = self
            .installed_ground_designs(design.ids)?
            .find(|d| {
                d.race == 2
                    && design.race == 2
                    && d.hull == design.hull
                    && d.weapon == design.weapon
                    && d.ammo == design.ammo
                    && d.product == design.product
                    && d.can_attack_air() == design.can_attack_air()
            })
            .ok_or_else(|| invalid("incompatible ED supply design"))?;
        if d.product
            .combat
            .weapon
            .is_some_and(|w| w.magazine.is_some())
        {
            return Ok(None);
        }
        self.supply_ammo(d.weapon, d.ammo).map(Some)
    }

    /// Resolve a buildable ED center and its unarmed supply helicopter.
    /// The caller supplies the mission's startup report and the campaign
    /// queue after applying its grants. A disabled or locked facility returns
    /// None. The caller must still validate any preplaced units separately.
    pub fn ed_supply(
        &self,
        data: &Archive,
        script: &Script,
        opening: &Report,
        queue: &Queue,
    ) -> io::Result<Option<EdSupply<'_>>> {
        if queue.race() != 2 || queue.mode() != Mode::Campaign {
            return Err(invalid("expected ED campaign research"));
        }
        let best: BTreeSet<_> = self
            .designs(queue)?
            .filter(|d| d.best)
            .map(|d| d.name)
            .collect();
        if opening.building_enabled(script, 2, ED_SUPPLY_CENTER)? != Some(true)
            || !best
                .iter()
                .any(|k| k.eq_ignore_ascii_case(ED_SUPPLY_CENTER))
            || !best.iter().any(|k| k.eq_ignore_ascii_case(ED_COURIER))
        {
            return Ok(None);
        }
        let bad = || invalid("invalid ED supply center or courier");
        let narrow = |n| u16::try_from(n).map_err(|_| bad());
        let center = self
            .object(ED_SUPPLY_CENTER)
            .filter(|o| o.kind == BUILDING && o.purpose == Some(8) && o.side == 2)
            .ok_or_else(bad)?;
        let Some(Part::Center {
            price: center_price,
            ticks: center_ticks,
            demand,
        }) = center.supply
        else {
            return Err(bad());
        };
        let courier = self
            .object(ED_COURIER)
            .filter(|o| o.side == 2)
            .ok_or_else(bad)?;
        let Some(Part::Courier(room)) = courier.supply else {
            return Err(bad());
        };
        let (price, ticks) = courier.production.ok_or_else(bad)?;
        if self.aircraft_rotor(ED_COURIER) != Some(true)
            || room == 0
            || !(1..=i32::MAX as u32).contains(&price)
            || ticks == 0
            || !(1..=i32::MAX as u32).contains(&center_price)
            || center_ticks == 0
            || demand == 0
        {
            return Err(bad());
        }
        let center = Plan {
            combat: self.combat(ED_SUPPLY_CENTER, &[])?,
            footprint: data
                .mesh(center.mesh.as_deref().ok_or_else(bad)?)?
                .footprint(0)?,
            price: center_price,
            ticks: narrow(center_ticks)?,
            demand: narrow(demand)?,
        };
        let courier = Product {
            combat: self.combat(ED_COURIER, &[])?,
            price,
            ticks: narrow(ticks)?,
        };
        let room = narrow(room)?;
        // The scripted vehicle may mount a gun without unlocking it for
        // production. The depot can only load the best available ammo in
        // that gun's referenced group (src/buildingloads.cpp).
        let fixed = |gun| {
            let Stats::Mount {
                ref ammo, targets, ..
            } = self.object(gun).ok_or_else(bad)?.stats
            else {
                return Err(invalid("missing ED supply weapon"));
            };
            if (targets & super::AIR != 0) != (gun == ED7_ROCKET) {
                return Err(invalid("unexpected ED supply weapon targets"));
            }
            let ammunition = || {
                self.design_levels()
                    .filter(|(_, _, k, _)| *k == DesignKind::Ammunition)
            };
            let (id, ..) = ammunition()
                .find(|(_, _, _, name)| name.eq_ignore_ascii_case(ammo))
                .ok_or_else(bad)?;
            let (_, _, _, name) = ammunition()
                .find(|(n, _, _, name)| n >> 16 == id >> 16 && best.contains(name))
                .ok_or_else(|| invalid("no unlocked ED supply ammunition"))?;
            let profile = self.supply_ammo(gun, name)?;
            if profile.load(0, room, i32::MAX as u32).is_none() {
                return Err(invalid("ED supply load exceeds courier capacity"));
            }
            Ok(profile)
        };
        Ok(Some(EdSupply {
            center,
            courier,
            room,
            light: fixed("EDWCA1")?,
            heavy: fixed("EDWHC2")?,
            rockets: fixed(ED7_ROCKET)?,
        }))
    }
}
#[cfg(test)]
mod tests;
