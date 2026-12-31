//! One unshielded, ground-capable hull and one primary gun. Launch-time
//! selection uses the research report for the same catalog. The complete
//! product is frozen at launch. Saved entry IDs alone do not imply grants.
use super::{
    AIR, DesignKind, Footprint, GROUND, Object, Parameters, Product, Stats, UCS_FACTORY, VEHICLE,
    WEAPON, Weapon, invalid, io,
};
use crate::research::Queue;
use crate::world::{FactoryProfile, PlacedProduct};
use std::collections::{BTreeMap, BTreeSet};

// Keep the rotated collision masks independent of local artwork. Each entry
// identifies the factory by its PAR key at placement and faction on restore.
const FACTORIES: [(&str, u8, [u32; 4]); 3] = [
    (
        UCS_FACTORY,
        1,
        [0x3000_04cc, 0xce00, 0xc000_3320, 0xf000_0073],
    ),
    ("EDBFA", 2, [0x3000_00cc, 0xcc00, 0xc000_3300, 0xf000_0033]),
    ("LCBBF", 3, [0x3000_0eee, 0xeee0, 0xc000_7770, 0xf000_0777]),
];

pub(crate) fn placed_factory_shape(key: &str, facing: u8) -> io::Result<Footprint> {
    let Some((_, _, masks)) = FACTORIES
        .iter()
        .find(|(name, _, _)| key.eq_ignore_ascii_case(name))
    else {
        return Ok(Footprint::SINGLE);
    };
    Footprint::decode(masks[usize::from(facing >> 6)])
}

pub(crate) fn valid_factory_shape(side: u8, shape: Footprint) -> bool {
    FACTORIES.iter().any(|&(_, faction, masks)| {
        side == faction && (shape == Footprint::SINGLE || masks.contains(&shape.raw()))
    })
}

#[derive(Clone, Copy, Debug)]
pub struct GroundDesign<'a> {
    pub race: u8,
    pub hull: &'a str,
    pub weapon: &'a str,
    pub ammo: &'a str,
    /// PAR-local [hull, weapon] IDs. Each is (group ordinal << 16) | level.
    pub ids: [u32; 2],
    pub(crate) product: Product,
    dual_purpose: bool,
}

impl GroundDesign<'_> {
    /// The same ground weapon stats a factory shows after launch.
    pub fn factory_profile(&self) -> FactoryProfile {
        // candidates() resolves every mount against the ground target mask,
        // including mounts that can also be used against aircraft.
        FactoryProfile::from_combat(self.product.combat)
            .expect("ground design has a validated ground weapon")
    }

    pub fn price(&self) -> u32 {
        self.product.price
    }
    pub fn ticks(&self) -> u16 {
        self.product.ticks
    }
    pub fn max_hp(&self) -> u16 {
        self.product.combat.max_hp
    }
    pub fn armor(&self) -> u8 {
        self.product.combat.armor
    }
    fn gun(&self) -> Weapon {
        self.product
            .combat
            .weapon
            .expect("ground design has a validated weapon")
    }
    /// The primary mount can also engage aircraft, sharing the ground
    /// weapon's ammunition and reload cycle. This never adds a second gun.
    pub fn can_attack_air(&self) -> bool {
        self.dual_purpose
    }
    /// Total rank-zero damage before shields and per-projectile armor.
    pub fn damage(&self) -> u16 {
        self.gun().damage
    }
    pub fn rounds(&self) -> u16 {
        self.gun().rounds
    }
    pub fn delay(&self) -> u8 {
        self.gun().delay
    }
    pub fn range(&self) -> u16 {
        self.gun().range.tiles()
    }
}

pub(super) fn masks_match(hull: u32, part: u32) -> bool {
    (hull ^ part) & 1 == 0 && hull & part & !1 != 0
}

pub(super) fn costs(hull: (u32, u32), part: (u32, u32)) -> io::Result<(u32, u16)> {
    if [hull, part]
        .iter()
        .any(|&(price, ticks)| price == 0 || ticks == 0)
    {
        return Err(invalid("invalid component cost or build time"));
    }
    let price = hull
        .0
        .checked_add(part.0)
        .filter(|&n| n <= i32::MAX as u32)
        .ok_or_else(|| invalid("production cost overflow"))?;
    let ticks = hull
        .1
        .checked_add(part.1)
        .and_then(|n| u16::try_from(n).ok())
        .ok_or_else(|| invalid("production time overflow"))?;
    Ok((price, ticks))
}

#[derive(Clone, Copy)]
struct Component<'a> {
    id: u32,
    side: u8,
    name: &'a str,
    object: &'a Object,
}

impl Component<'_> {
    fn accepts(self, part: Self) -> bool {
        self.side == part.side && masks_match(self.object.fit_mask, part.object.fit_mask)
    }
}

#[derive(Clone, Copy)]
struct Gun<'a> {
    part: Component<'a>,
    ammo: &'a str,
    weapon: Weapon,
    dual_purpose: bool,
}

impl Parameters {
    /// A public placement imports one opening design from the factory's
    /// faction. Resolve names against this catalog, since even the group
    /// numbers of the same hull can change between parameter releases.
    pub(crate) fn placed_product(&self, factory: &str) -> io::Result<Option<PlacedProduct>> {
        let (side, hull, gun) = match self.factory_side(factory) {
            Some(1) => (1, "UCSUSL1", "UCSWTCH1"),
            Some(2) => (2, "EDUST1", "EDWCA1"),
            Some(3) => (3, "LCULU1", "LCWCH1"),
            Some(0) => return Ok(None),
            _ => return Err(invalid("unknown placed factory faction")),
        };
        // A small synthetic catalog may omit both components. A partial
        // pair must still pass the same checks as an installed design.
        if self.prerequisites(hull).is_none() && self.prerequisites(gun).is_none() {
            return Ok(None);
        }
        let queue = Queue::new(side, crate::research::Mode::Skirmish)
            .map_err(|e| invalid(e.to_string()))?;
        let design = self.ground_design(&queue, hull, gun)?;
        if design.race != side {
            return Err(invalid("placed factory design belongs to another faction"));
        }
        let placed = PlacedProduct {
            side,
            ids: design.ids,
            product: design.product,
            dual: design.can_attack_air(),
            repair: self.self_repair(design.hull)?,
            capacity: self.product_belt(&design)?,
        };
        // Placed factories derive demand from the frozen faction on restore.
        // Reject a catalog that would require different power in the match.
        if self.base_power(factory)?.demand != placed.demand() {
            return Err(invalid(format!(
                "invalid placed factory demand for {factory}"
            )));
        }
        Ok(Some(placed))
    }

    fn fit<'a>(&self, hull: Component<'a>, gun: Gun<'a>) -> Option<GroundDesign<'a>> {
        let part = gun.part;
        if !hull.accepts(part) {
            return None;
        }
        let (price, ticks) = costs(hull.object.production?, part.object.production?).ok()?;
        let mut combat = self.combat(hull.name, &[]).ok()?;
        combat.sight = combat.sight.max(part.object.sight);
        combat.weapon = Some(gun.weapon);
        Some(GroundDesign {
            race: hull.side,
            hull: hull.name,
            weapon: part.name,
            ammo: gun.ammo,
            dual_purpose: gun.dual_purpose,
            ids: [hull.id, part.id],
            product: Product {
                combat,
                price,
                ticks,
            },
        })
    }

    /// Enumerate in PAR hull order then weapon order. A queued item cannot
    /// supply a component until its grant, and an older level is replaced.
    pub fn ground_designs(
        &self,
        queue: &Queue,
    ) -> io::Result<impl Iterator<Item = GroundDesign<'_>>> {
        self.candidates(Some(queue), |_, _, _| true)
    }

    fn candidates<'a, F: Fn(DesignKind, u32, &str) -> bool>(
        &'a self,
        queue: Option<&Queue>,
        select: F,
    ) -> io::Result<impl Iterator<Item = GroundDesign<'a>> + use<'a, F>> {
        let best = queue
            .map(|q| {
                self.designs(q).map(|designs| {
                    designs
                        .filter(|d| d.best)
                        .map(|d| d.name)
                        .collect::<BTreeSet<_>>()
                })
            })
            .transpose()?;
        let eligible = |name: &str| best.as_ref().is_none_or(|active| active.contains(name));
        let mut hulls = Vec::new();
        let mut parts = Vec::new();
        let mut ammo_groups = BTreeMap::new();
        let mut ammo_levels = BTreeMap::new();
        for (id, side, kind, name) in self.design_levels() {
            if kind == DesignKind::Ammunition {
                ammo_groups.insert(name.to_ascii_lowercase(), (side, id >> 16));
                if eligible(name) {
                    ammo_levels
                        .entry(id >> 16)
                        .or_insert_with(Vec::new)
                        .push(name);
                }
                continue;
            }
            if !eligible(name) || !select(kind, id, name) {
                continue;
            }
            let Some(object) = self.object(name) else {
                continue;
            };
            let component = Component {
                id,
                side,
                name,
                object,
            };
            match kind {
                // Supply, builder, repair, transport and mine-laying vehicles
                // need additional roles, even when a weapon would fit.
                DesignKind::Hull if object.kind == VEHICLE && self.drives_on_land(name) => {
                    hulls.push(component)
                }
                DesignKind::Weapon if object.kind == WEAPON => parts.push(component),
                _ => {}
            }
        }
        let mut guns = Vec::new();
        for part in parts {
            // Require ground capability even on a dual-purpose mount.
            // Exclude special firing modes such as
            // electronic disable, terrain effects and strategic shots.
            let Stats::Mount {
                ammo,
                targets,
                kind: 1 | 4 | 6 | 10 | 13,
                ..
            } = &part.object.stats
            else {
                continue;
            };
            let Some(&(side, group)) = ammo_groups.get(&ammo.to_ascii_lowercase()) else {
                continue;
            };
            if side != 0 && side != part.side {
                continue;
            }
            // Weapon::better_ammunition uses the best entry of the referenced
            // group. Standalone restores test every possible ammunition level.
            for &ammo in ammo_levels.get(&group).into_iter().flatten() {
                if let Ok(Some(weapon)) =
                    self.weapon_with_ammo(&part.object.stats, GROUND, Some(ammo))
                {
                    guns.push(Gun {
                        part,
                        ammo,
                        weapon,
                        dual_purpose: targets & AIR != 0,
                    });
                }
            }
        }
        let n = guns.len();
        Ok(hulls
            .into_iter()
            .flat_map(move |h| (0..n).map(move |i| (h, i)))
            .filter_map(move |(h, i)| self.fit(h, guns[i])))
    }

    /// Fixed UCS3 factory loadout. The campaign grants this missile walker
    /// and fourth ammunition level before the six aircraft arrive.
    pub(crate) fn ucs3_guard(&self) -> io::Result<Product> {
        self.candidates(None, |kind, _, name| match kind {
            DesignKind::Hull => name.eq_ignore_ascii_case(super::UCS3_GUARD),
            DesignKind::Weapon => name.eq_ignore_ascii_case(super::UCS3_GUN),
            _ => false,
        })?
        .find(|design| design.can_attack_air() && design.ammo.eq_ignore_ascii_case("MIS_MR4"))
        .map(|design| design.product)
        .ok_or_else(|| invalid("missing UCS3 missile walker"))
    }

    /// Resolve both requested names exactly (ASCII case insensitive).
    pub fn ground_design(
        &self,
        queue: &Queue,
        hull: &str,
        weapon: &str,
    ) -> io::Result<GroundDesign<'_>> {
        self.candidates(Some(queue), |kind, _, name| match kind {
            DesignKind::Hull => name.eq_ignore_ascii_case(hull),
            DesignKind::Weapon => name.eq_ignore_ascii_case(weapon),
            _ => false,
        })?
        .next()
        .ok_or_else(|| invalid("unavailable or incompatible ground design"))
    }

    pub fn ground_design_by_id(
        &self,
        queue: &Queue,
        ids: [u32; 2],
    ) -> io::Result<GroundDesign<'_>> {
        self.candidates(Some(queue), select_ids(ids))?
            .next()
            .ok_or_else(|| invalid("unavailable or incompatible ground design IDs"))
    }

    /// Only collapse an explicit selection into the default if both
    /// the installed keys and the complete production profile agree.
    pub fn is_builder_default(&self, design: &GroundDesign<'_>) -> io::Result<bool> {
        let (hull, gun) = self.ed_vehicle_design(false)?;
        Ok(design.race == 2
            && hull.eq_ignore_ascii_case(design.hull)
            && gun.eq_ignore_ascii_case(design.weapon)
            && design.product == self.ed_product(false)?)
    }

    /// Check a standalone save against the original catalog. The pair does
    /// not record which ammunition upgrades had been granted. Match the full
    /// product against one of these variants. Never use this to start play.
    pub fn installed_ground_designs(
        &self,
        ids: [u32; 2],
    ) -> io::Result<impl Iterator<Item = GroundDesign<'_>>> {
        let mut options = self.candidates(None, select_ids(ids))?.peekable();
        if options.peek().is_none() {
            return Err(invalid("invalid ground design IDs"));
        }
        Ok(options)
    }

    /// Resolve art keys in the original catalog on replay, without using
    /// the current research queue or altering the saved production profile.
    /// This checks compatibility, never authorizes production.
    pub fn ground_names(&self, ids: [u32; 2]) -> io::Result<(&str, &str)> {
        self.installed_ground_designs(ids)?
            .next()
            .map(|d| (d.hull, d.weapon))
            .ok_or_else(|| invalid("invalid ground design IDs"))
    }
}

fn select_ids(ids: [u32; 2]) -> impl Fn(DesignKind, u32, &str) -> bool {
    move |kind, id, _| match kind {
        DesignKind::Hull => id == ids[0],
        DesignKind::Weapon => id == ids[1],
        _ => false,
    }
}

#[cfg(test)]
mod tests;
