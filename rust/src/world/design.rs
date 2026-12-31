//! Ground factory choice. Research is resolved at launch. Checkpoints keep
//! the same production terms even when replayed without the PAR file.
use super::{
    AirWeapon, Error, FactoryProfile, Player, Product, Recipe, Scenario, Split, Travel, UnitId,
    World,
};
use crate::parameters::{GroundDesign, Parameters};
use crate::research::{Mode, Queue};
use crate::session::invalid;
use std::io;

#[cfg(test)]
mod switch;

impl Split {
    pub(super) fn uses_alternate(&self, owner_bit: u16) -> bool {
        (self.slots ^ self.flipped) & owner_bit != 0
    }
}

// All installed builder slots share the opening ED technology. Resolving
// the IDs again on restore also fixes the ammunition level for this match.
fn builder_design(params: &Parameters, ids: [u32; 2]) -> io::Result<GroundDesign<'_>> {
    let queue = Queue::new(2, Mode::Skirmish).map_err(|e| invalid(e.to_string()))?;
    params.ground_design_by_id(&queue, ids)
}

impl World {
    /// Faction supplying the configurable ground factory product.
    /// Installed builder skirmishes use the opening ED catalog for every slot.
    /// UCS2 uses its original factories. ED3 has no vehicle production.
    pub fn factory_race(&self) -> Option<u8> {
        match self.scenario {
            Scenario::UcsConquest => Some(1),
            Scenario::UcsDefense if self.shaft.is_some() => Some(1),
            // LC3–6 use static outposts. The tutorial shares LC7's orbital
            // grid but teaches a fixed product.
            Scenario::Lc if !self.tutorial_lc() => Some(3),
            Scenario::InstalledBuilders
            | Scenario::Ed1
            | Scenario::Ed2
            | Scenario::Ed4
            | Scenario::Ed5
            | Scenario::Ed6
            | Scenario::Ed7
            | Scenario::Ed8
            | Scenario::Ed9
            | Scenario::Ed10 => Some(2),
            _ => None,
        }
    }

    fn factory_product(&self) -> Option<Product> {
        match self.factory_race()? {
            1 if self.is_defense() => self.defender,
            1 => Some(self.kit?.vehicle),
            2 => Some(self.recipe?.vehicle),
            3 => self.defender,
            _ => None,
        }
    }

    /// Price and powered ticks for one vehicle of the selected or default design.
    pub fn factory_terms(&self) -> Option<(u32, u16)> {
        self.factory_product().map(|p| (p.price, p.ticks))
    }

    pub(super) fn factory_owner_bit(&self, player: Player) -> Option<u16> {
        let bit = player.bit().ok()?;
        if self.builder_skirmish() {
            (self.participants & bit != 0).then_some(bit)
        } else {
            (player == Player(1)).then_some(bit)
        }
    }

    pub(super) fn original_recipe_for(&self, owner_bit: u16) -> Option<&Recipe> {
        let split = self.split.as_ref()?;
        (!split.uses_alternate(owner_bit)).then_some(&split.original)
    }

    /// Opening assignment for the lobby. Zero means a uniform setup.
    pub fn factory_slots(&self) -> u16 {
        self.split.as_ref().map_or(0, |split| split.slots)
    }

    /// Current product in a split builder match, including after a rebuild.
    /// True selects the alternate hull and gun, false the installed default.
    pub fn factory_choice(&self, player: Player) -> Option<bool> {
        let split = self.split.as_ref()?;
        Some(split.uses_alternate(self.factory_owner_bit(player)?))
    }

    /// A launched vehicle retains its original design across factory changes.
    pub fn alternate_vehicle(&self, id: UnitId) -> bool {
        self.split
            .as_ref()
            .is_some_and(|s| s.vehicles.contains_key(&id))
    }

    fn factory_choice_product(&self, alternate: bool) -> Option<Product> {
        let split = self.split.as_ref()?;
        Some(if alternate {
            self.recipe.as_ref()?.vehicle
        } else {
            split.original.vehicle
        })
    }

    /// Combat stats of either saved design in a split builder match.
    pub fn factory_choice_profile(&self, alternate: bool) -> Option<FactoryProfile> {
        FactoryProfile::from_combat(self.factory_choice_product(alternate)?.combat)
    }

    /// Price and powered ticks for either product of a split builder match.
    pub fn factory_choice_terms(&self, alternate: bool) -> Option<(u32, u16)> {
        let product = self.factory_choice_product(alternate)?;
        Some((product.price, product.ticks))
    }

    /// The explicit hull and weapon for this owner, if different from the default.
    pub fn factory_design_for(&self, player: Player) -> Option<[u32; 2]> {
        if self
            .original_recipe_for(self.factory_owner_bit(player)?)
            .is_some()
        {
            return None;
        }
        self.factory_design
    }

    /// Price and powered build time for this owner's ground factory.
    pub fn factory_terms_for(&self, player: Player) -> Option<(u32, u16)> {
        if self.scenario == Scenario::InstalledBuilders {
            let p = self.recipe_for(player)?.vehicle;
            return Some((p.price, p.ticks));
        }
        self.factory_owner_bit(player)?;
        self.factory_terms()
    }

    // A pad or a scripted flight alone does not imply air combat.
    fn supports_factory_aa(&self) -> bool {
        self.ed2()
            || self.ed4()
            || self.ed5()
            || self.ed6()
            || self.ed7()
            || self.ed8()
            || self.ed10()
            || self.ucs3()
            || self.siege()
            || self.ucs7()
            || self.ucs8()
            || self.coalition.is_some()
            || self.defense_air.is_some()
            || self.lc1()
            || self.lc2()
            || self.lc7()
            || self.lc8()
            || self.lc9()
            || self.lc10()
    }

    pub(super) fn factory_gun(&self, default: AirWeapon) -> AirWeapon {
        if self.factory_design.is_none() {
            default
        } else if self.factory_aa {
            AirWeapon::Shared
        } else {
            AirWeapon::None
        }
    }

    /// Explicit PAR hull and gun IDs. None retains the mission default.
    pub fn factory_design(&self) -> Option<[u32; 2]> {
        self.factory_design
    }

    /// Call with a design qualified against the match's opening
    /// research to check a restored session against the installed assets.
    pub fn matches_factory_design(&self, design: &GroundDesign<'_>) -> bool {
        Some(design.race) == self.factory_race()
            && self.factory_design == Some(design.ids)
            && self.factory_aa == (self.supports_factory_aa() && design.can_attack_air())
            && self.factory_product() == Some(design.product)
    }

    /// Selection replaces only the vehicle. All facility plans, carrier
    /// costs and power terms stay fixed. For a custom campaign vehicle,
    /// also verify the product with matches_factory_design.
    pub fn matches_factory_economy(&self, params: &Parameters) -> io::Result<bool> {
        if self.scenario == Scenario::InstalledBuilders {
            let mut expected = params.ed_recipe()?;
            if self
                .split
                .as_ref()
                .is_some_and(|split| split.original != expected)
                || self.validate_factory_design().is_err()
            {
                return Ok(false);
            }
            if let Some(ids) = self.factory_design {
                let design = builder_design(params, ids)?;
                if !self.matches_factory_design(&design) || params.is_builder_default(&design)? {
                    return Ok(false);
                }
                expected.vehicle = design.product;
            }
            return Ok(self.recipe == Some(expected)
                && self.tower == params.ed_tower()?
                && !self.factory_aa);
        }
        if self.factory_race().is_some() && self.defender.is_some() {
            if self.is_defense() && !self.matches_defense_air(params)? {
                return Ok(false);
            }
            // UCS2 and LC keep the vehicle product separate from deployed
            // sites, scripted arrivals and construction costs.
            if let Some(ids) = self.factory_design {
                return Ok(params
                    .installed_ground_designs(ids)?
                    .any(|d| self.matches_factory_design(&d)));
            }
            let default = if self.is_defense() {
                params.ucs_defender()?
            } else if self.lc7() {
                params.lc7_defender()?
            } else if self.lc8() || self.lc9() || self.lc10() {
                params.lc8_defender()?
            } else {
                params.lc_defender()?
            };
            return Ok(self.defender == Some(default));
        }
        if self.conquest() {
            let Some(kit) = self.kit else {
                return Ok(false);
            };
            let mut expected = params.conquest_kit()?;
            // The fixed walker replaces the original defender from UCS5.
            let later = self.ucs6() || self.ucs7() || self.ucs8() || self.coalition.is_some();
            if self.factory_design.is_some() {
                expected.vehicle = kit.vehicle;
            } else if self.ucs3() {
                expected.vehicle = params.ucs3_guard()?;
            } else if self.ucs5() || later {
                expected.vehicle = params.ucs5_guard()?;
            }
            // The construction vehicle in these levels comes from a mission
            // placement. validate_conquest checks it against the saved unit.
            if self.siege() || later {
                expected.builder = kit.builder;
            }
            if let Some(fleet) = &self.fleet
                && (fleet.bomber != params.ucs7_bomber()?
                    || (fleet.harbor, fleet.boat) != params.ucs7_harbor()?)
            {
                return Ok(false);
            }
            let launcher = self
                .vanguard
                .as_ref()
                .map(|v| v.launcher)
                .or_else(|| self.coalition.as_ref().map(|c| c.launcher));
            if let Some(gun) = launcher
                && params.air_weapon(&["UCSWBHC2".into(), "UCSWSSR3".into()])?
                    != AirWeapon::Separate(gun)
            {
                return Ok(false);
            }
            return Ok(kit == expected);
        }
        let Some(recipe) = self.recipe.filter(|_| self.factory_race() == Some(2)) else {
            return Ok(false);
        };
        if let Some(d) = &self.demolition
            && params.air_weapon(&["EDWHL3".into(), "EDWSR3".into()])?
                != AirWeapon::Separate(d.launcher)
        {
            return Ok(false);
        }
        let mut expected = if self.ed7() || self.ed8() || self.ed9() || self.ed10() {
            let (default, aa) = params.ed7_loadout()?;
            if self.supply.is_some()
                && let Some(ids) = self.factory_design
            {
                let mut found = false;
                for design in params
                    .installed_ground_designs(ids)?
                    .filter(|d| self.matches_factory_design(d))
                {
                    if self.matches_supply_product(params.ground_supply(&design)?) {
                        found = true;
                        break;
                    }
                }
                if !found {
                    return Ok(false);
                }
            }
            if self.dam.as_ref().is_some_and(|d| d.aa != aa)
                || self.rcc.as_ref().is_some_and(|d| d.aa != aa)
            {
                return Ok(false);
            }
            if let Some(d) = &self.finale
                && (d.aa != aa || d.battery != params.ed10_battery()?)
            {
                return Ok(false);
            }
            default
        } else {
            params.timed_ed_recipe()?
        };
        if self.factory_design.is_some() {
            expected.vehicle = recipe.vehicle;
        }
        Ok(recipe == expected)
    }

    /// Verify an unmodified mission product against the installed table.
    /// A missing ID pair alone does not prove a save used the default.
    pub fn matches_default_factory_design(&self, params: &Parameters) -> io::Result<bool> {
        Ok(self.factory_design.is_none() && self.matches_factory_economy(params)?)
    }

    pub(crate) fn select_builder_design(
        &mut self,
        params: &Parameters,
        ids: [u32; 2],
        slots: u16,
    ) -> io::Result<()> {
        if self.scenario != Scenario::InstalledBuilders
            || !self.matches_default_factory_design(params)?
        {
            return Err(invalid("expected the original installed builder recipe"));
        }
        if slots & !self.participants != 0 {
            return Err(invalid("factory slot is outside the match"));
        }
        let original = self
            .recipe
            .ok_or_else(|| invalid("missing builder recipe"))?;
        let design = builder_design(params, ids)?;
        let default = params.is_builder_default(&design)?;
        let split = !default && slots != 0 && slots != self.participants;
        if split && !ground_product(original.vehicle) {
            return Err(invalid("invalid original builder vehicle"));
        }
        self.select_factory_design(design.ids, design.product, design.can_attack_air())?;
        if default {
            // Preserve one canonical opening save for the default vehicle.
            self.factory_design = None;
        } else if split {
            self.split = Some(Box::new(Split::new(slots, original)));
        }
        Ok(())
    }

    pub(crate) fn select_factory_design(
        &mut self,
        ids: [u32; 2],
        product: Product,
        dual: bool,
    ) -> io::Result<()> {
        if self.tick != 0
            || self.factory_design.is_some()
            // A World may have accepted orders before Session::new.
            || self.scenario == Scenario::InstalledBuilders
                && self.players().any(|p| self.credits(p) != self.starting_credits(usize::from(p.0)))
            || !ground(ids, product)
            || dual && self.supports_factory_aa() && !product.combat.valid_shared_gun()
        {
            return Err(invalid("choose a ground factory design once at launch"));
        }
        match (self.factory_race(), self.kit, self.recipe) {
            (Some(1), Some(mut kit), None) => {
                kit.vehicle = product;
                if !kit.valid()
                    || self
                        .fleet
                        .as_ref()
                        .is_some_and(|f| f.bomber.combat == product.combat)
                {
                    return Err(invalid("invalid UCS ground factory design"));
                }
                self.kit = Some(kit);
            }
            (Some(2), None, Some(mut recipe)) => {
                recipe.vehicle = product;
                if !recipe.valid() {
                    return Err(invalid("invalid ED factory design"));
                }
                self.recipe = Some(recipe);
            }
            (Some(1 | 3), None, None)
                if self.defender.is_some()
                    && product.combat.valid(false)
                    && product.combat.weapon.is_some() =>
            {
                self.defender = Some(product);
            }
            _ => return Err(invalid("mission has no configurable ground factory")),
        }
        self.factory_design = Some(ids);
        self.factory_aa = dual && self.supports_factory_aa();
        Ok(())
    }

    pub(super) fn validate_factory_design(&self) -> Result<(), Error> {
        if let Some(split) = &self.split {
            let slots = split.slots;
            let original = split.original;
            let selected = self.recipe.ok_or(Error::InvalidSnapshot)?;
            if self.scenario != Scenario::InstalledBuilders
                || !self.scenario.accepts_builders(self.participants)
                || self.factory_design.is_none()
                || slots == 0
                || slots == self.participants
                || slots & !self.participants != 0
                || split.flipped & !self.participants != 0
                || !original.valid()
                || !ground_product(original.vehicle)
                || (Recipe {
                    vehicle: selected.vehicle,
                    ..original
                }) != selected
            {
                return Err(Error::InvalidSnapshot);
            }
        }
        if self.factory_aa && (self.factory_design.is_none() || !self.supports_factory_aa()) {
            return Err(Error::InvalidSnapshot);
        }
        if self.production_gun() == AirWeapon::Shared
            && self
                .factory_product()
                .is_none_or(|p| !p.combat.valid_shared_gun())
        {
            return Err(Error::InvalidSnapshot);
        }
        if let Some(ids) = self.factory_design
            && !self.factory_product().is_some_and(|p| ground(ids, p))
        {
            return Err(Error::InvalidSnapshot);
        }
        Ok(())
    }
}

// The PAR group index occupies the upper word. Hulls and weapons
// cannot be levels of the same group. Each contributes a positive
// price and build time. Recipe::valid checks bounds and the required gun.
fn ground([hull, gun]: [u32; 2], product: Product) -> bool {
    hull >> 16 != gun >> 16 && ground_product(product)
}

pub(super) fn ground_product(product: Product) -> bool {
    product.price >= 2
        && product.ticks >= 2
        && product.combat.weapon.is_some()
        && product.combat.shield.is_none()
        && matches!(
            product.combat.travel,
            Travel::Vehicle { .. } | Travel::Amphibious { .. }
        )
}

#[cfg(test)]
pub(super) mod tests {
    use super::*;
    use crate::land::Land;
    use crate::mesh::Footprint;
    use crate::world::{Building, Command, Pos, UnitId};

    const HUMAN: Player = Player(1);
    const IDS: [u32; 2] = [9 << 16, (13 << 16) + 1];

    pub(crate) fn builder_params(lock_second: bool) -> Parameters {
        let mut bytes = crate::parameters::tests::ed_fixture();
        // Make the fixture's first gun fit. Its product costs more but
        // launches sooner. The 37 tags precede the field words.
        let first = b"wrong_mask";
        let end = bytes.windows(first.len()).position(|s| s == first).unwrap() + first.len();
        let fields = end + 8 + 37;
        bytes[fields + 4 * 4] = 44;
        bytes[fields + 5 * 4] = 109;
        bytes[fields + 15 * 4] = 4;
        if lock_second {
            // Require research item zero without changing the gun's ID or stats.
            let at = bytes.windows(3).position(|s| s == b"gun").unwrap() + 3;
            bytes.splice(at..at + 4, [1, 0, 0, 0, 0, 0, 0, 0]);
        }
        Parameters::parse(&bytes).unwrap()
    }

    fn installed_opening(params: &Parameters) -> World {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        for slot in 0..3 {
            w.spawn(
                Player(slot),
                Pos {
                    x: 3 + 5 * u16::from(slot),
                    y: 6,
                },
            )
            .unwrap();
        }
        w.set_installed_builders(params.ed_recipe().unwrap())
            .unwrap();
        w
    }

    pub(crate) fn split_builder_opening(slots: u16) -> crate::session::Session {
        let params = builder_params(false);
        let queue = Queue::new(2, Mode::Skirmish).unwrap();
        let selected = params.ground_design(&queue, "hull", "gun").unwrap();
        crate::session::Session::new(installed_opening(&params), 3)
            .unwrap()
            .with_builder_design_slots(&params, selected.ids, slots)
            .unwrap()
    }

    #[test]
    fn installed_builders_share_only_an_opening_design() -> io::Result<()> {
        use crate::session::Session;
        let params = builder_params(false);
        let queue = Queue::new(2, Mode::Campaign).unwrap();
        let selected = params.ground_design(&queue, "hull", "gun")?;
        let ids = selected.ids;
        let opening = Session::new(installed_opening(&params), 3)?.with_teams(&[0, 1, 0])?;
        assert_eq!(opening.world().factory_terms(), Some((95, 310)));
        assert!(
            opening
                .fork()
                .with_factory_design(&params, &queue, ids)
                .is_err()
        );
        let default = params.ground_design(&queue, "hull", "wrong_mask")?;
        assert!(params.is_builder_default(&default)?);
        let explicit = opening.fork().with_builder_design(&params, default.ids)?;
        assert_eq!(opening.save(), explicit.save());
        let chosen = opening.with_builder_design(&params, ids)?;
        assert!(chosen.fork().with_builder_design(&params, ids).is_err());
        let restored = Session::restore(chosen.world().land().clone(), &chosen.save())?;
        let w = restored.world();
        assert_eq!(w.factory_terms(), Some((73, 321)));
        assert!(w.matches_factory_economy(&params)?);
        for player in w.players() {
            assert_eq!(w.recipe_for(player).unwrap().vehicle, selected.product);
        }
        let mut forged = w.clone();
        forged.recipe.as_mut().unwrap().vehicle.price += 1;
        assert!(!forged.matches_factory_economy(&params)?);
        let mut forged = w.clone();
        forged.recipe.as_mut().unwrap().carrier.ticks += 1;
        assert!(!forged.matches_factory_economy(&params)?);

        // The saved product still exists in the catalog, but a new match
        // under these parameters cannot open with the second gun.
        let locked = builder_params(true);
        assert!(
            locked
                .installed_ground_designs(ids)?
                .any(|d| w.matches_factory_design(&d))
        );
        assert!(w.matches_factory_economy(&locked).is_err());
        assert!(
            Session::new(installed_opening(&locked), 3)?
                .with_builder_design(&locked, ids)
                .is_err()
        );
        Ok(())
    }

    fn wide_builder_lobby(params: &Parameters, count: u8) -> World {
        let mut w = World::new(Land::flat(32, 16).unwrap(), 12);
        for slot in 0..count {
            w.spawn(
                Player(slot),
                Pos {
                    x: 3 + 6 * u16::from(slot % 4),
                    y: 3 + 3 * u16::from(slot / 4),
                },
            )
            .unwrap();
        }
        w.set_installed_builders(params.ed_recipe().unwrap())
            .unwrap();
        w
    }

    pub(crate) fn wide_split_opening() -> crate::session::Session {
        let params = builder_params(false);
        let queue = Queue::new(2, Mode::Skirmish).unwrap();
        let ids = params.ground_design(&queue, "hull", "gun").unwrap().ids;
        crate::session::Session::new(wide_builder_lobby(&params, 16), 16)
            .unwrap()
            .with_builder_design_slots(&params, ids, 1 << 15)
            .unwrap()
    }

    #[test]
    fn wide_builder_masks_are_canonical_and_confined_to_participants() -> io::Result<()> {
        let params = builder_params(false);
        let queue = Queue::new(2, Mode::Skirmish).unwrap();
        let ids = params.ground_design(&queue, "hull", "gun")?.ids;
        let default = params.ground_design(&queue, "hull", "wrong_mask")?.ids;
        for count in [5, 8, 9, 15, 16] {
            let mut w = wide_builder_lobby(&params, count);
            let high = 1u16 << (count - 1);
            let before = w.snapshot();
            if count < 16 {
                for design in [ids, default] {
                    assert!(w.select_builder_design(&params, design, high << 1).is_err());
                    assert_eq!(before, w.snapshot());
                }
            }
            let mut uniform = w.clone();
            uniform.select_builder_design(&params, ids, w.participants)?;
            assert_eq!(uniform.factory_slots(), 0);
            let mut all = w.clone();
            all.select_builder_design(&params, ids, 0)?;
            assert_eq!(uniform.snapshot(), all.snapshot());
            let mut unchanged = w.clone();
            unchanged.select_builder_design(&params, default, high)?;
            assert_eq!(unchanged.snapshot(), before);

            w.select_builder_design(&params, ids, high | 1)?;
            let copy = World::restore(w.land().clone(), &w.snapshot()).unwrap();
            assert_eq!(copy.snapshot(), w.snapshot());
            assert_eq!(copy.factory_slots(), high | 1);
            assert!(copy.matches_factory_economy(&params)?);
            for p in copy.players() {
                let selected = p.0 == 0 || p.0 == count - 1;
                assert_eq!(copy.factory_design_for(p), selected.then_some(ids));
            }
            assert_eq!(copy.factory_choice(Player(count)), None);
            let reject = |change: fn(&mut Split)| {
                let mut bad = copy.clone();
                change(bad.split.as_mut().unwrap());
                assert!(matches!(
                    World::restore(bad.land().clone(), &bad.snapshot()),
                    Err(Error::InvalidSnapshot)
                ));
            };
            reject(|s| s.slots = u16::MAX);
            // No player has built a factory yet, including slot 16.
            reject(|s| s.flipped = 1 << 15);
            if count < 16 {
                reject(|s| s.slots = 1 << 15);
                reject(|s| s.alternate[15].paid = 1);
            }
        }
        Ok(())
    }

    #[test]
    fn builder_slots_are_canonical_and_both_products_are_checked() -> io::Result<()> {
        use crate::session::Session;
        let params = builder_params(false);
        let queue = Queue::new(2, Mode::Skirmish).unwrap();
        let default = params.ground_design(&queue, "hull", "wrong_mask")?;
        let selected = params.ground_design(&queue, "hull", "gun")?;
        let opening = Session::new(installed_opening(&params), 3)?;
        let select = |ids, slots| {
            opening
                .fork()
                .with_builder_design_slots(&params, ids, slots)
        };
        assert_eq!(select(default.ids, 1)?.save(), opening.save());
        assert_eq!(
            select(selected.ids, 7)?.save(),
            select(selected.ids, 0)?.save()
        );
        assert!(select(selected.ids, 9).is_err());
        assert!(select(default.ids, 8).is_err());

        let mixed = select(selected.ids, 0b010)?;
        let w = mixed.world();
        assert_eq!(w.factory_slots(), 0b010);
        assert!(w.matches_factory_economy(&params)?);
        assert!(w.matches_factory_economy(&builder_params(true)).is_err());
        for p in w.players() {
            let use_selected = p == Player(1);
            let product = if use_selected { selected } else { default };
            assert_eq!(
                w.factory_design_for(p),
                use_selected.then_some(selected.ids)
            );
            assert_eq!(
                w.factory_terms_for(p),
                Some((product.price(), product.ticks()))
            );
            assert_eq!(
                w.recipe_for(p).unwrap().carrier,
                params.ed_recipe()?.carrier
            );
        }
        for p in [Player(3), Player(255)] {
            assert_eq!(w.factory_design_for(p), None);
            assert_eq!(w.factory_terms_for(p), None);
        }
        for slots in [0, 7, 8, 255] {
            let mut bad = w.clone();
            bad.split.as_mut().unwrap().slots = slots;
            assert!(bad.validate_factory_design().is_err());
        }
        let mut bad = w.clone();
        bad.scenario = Scenario::Builders;
        assert!(bad.validate_factory_design().is_err());
        let mut bad = w.clone();
        bad.split.as_mut().unwrap().original.vehicle.price += 1;
        assert!(!bad.matches_factory_economy(&params)?);
        let mut bad = w.clone();
        bad.recipe.as_mut().unwrap().vehicle.ticks += 1;
        assert!(!bad.matches_factory_economy(&params)?);
        Ok(())
    }

    // The two allies choose different vehicles. Cancel one tail per
    // queue and resume with 5 or 16 ticks left on the paid heads.
    #[test]
    fn skirmish_factory_design_interchange() -> io::Result<()> {
        use crate::session::Session;
        use crate::turns::{Host, MachineId, OrderSource};
        let params = builder_params(false);
        let queue = Queue::new(2, Mode::Skirmish).unwrap();
        let selected = params.ground_design(&queue, "hull", "gun")?;
        let default = params.ground_design(&queue, "hull", "wrong_mask")?;
        let product = |p| if p == Player(2) { default } else { selected };
        let game = Session::new(installed_opening(&params), 3)?
            .with_builder_design_slots(&params, selected.ids, 0b011)?
            .with_teams(&[0, 1, 0])?
            .with_fog()?;
        let balance = game.world().credits(Player(0))
            - game
                .world()
                .construction_cost(Building::PowerPlant)
                .unwrap()
            - game.world().construction_cost(Building::Factory).unwrap();
        let end = crate::interchange::mission_with_orders(game, "builderchoice", 1105, |game| {
            let w = game.world();
            let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
            for p in w.players() {
                let unit = |factory| {
                    w.units()
                        .find(|u| {
                            u.player() == p
                                && if factory {
                                    u.is_factory()
                                } else {
                                    u.is_builder()
                                }
                        })
                        .unwrap()
                };
                let command = match w.tick() {
                    t @ (0 | 400) => {
                        let u = unit(false);
                        Command::Construct {
                            unit: u.id(),
                            building: if t == 0 {
                                Building::PowerPlant
                            } else {
                                Building::Factory
                            },
                            at: Pos {
                                x: if t == 0 { u.pos().x - 1 } else { u.pos().x + 1 },
                                y: 6,
                            },
                        }
                    }
                    800 => {
                        assert_eq!(w.credits(p), balance);
                        Command::Produce {
                            unit: unit(true).id(),
                        }
                    }
                    805 => {
                        assert_eq!(w.credits(p), balance - 2 * product(p).price());
                        assert_eq!(unit(true).production(), Some((2, product(p).ticks() - 5)));
                        Command::CancelProduction {
                            unit: unit(true).id(),
                        }
                    }
                    1105 => {
                        assert_eq!(w.credits(p), balance - product(p).price());
                        assert_eq!(unit(true).production(), Some((1, product(p).ticks() - 305)));
                        let id = unit(true).id();
                        let profile = w.factory_profile(p, id).unwrap();
                        assert_eq!(profile.damage, product(p).damage());
                        assert_eq!(w.factory_profile(p, unit(false).id()), None);
                        for other in w.players().filter(|&other| other != p) {
                            assert_eq!(w.factory_profile(other, id), None);
                        }
                        let loaded = Session::restore(w.land().clone(), &game.save()).unwrap();
                        assert_eq!(loaded.world().factory_profile(p, id), Some(profile));
                        continue;
                    }
                    1110 => {
                        let expected = if p == Player(2) { (0, 0) } else { (1, 11) };
                        assert_eq!(unit(true).production(), Some(expected));
                        continue;
                    }
                    _ => continue,
                };
                let mut source =
                    OrderSource::new(MachineId(p.0), game.next_sequences()[usize::from(p.0)])
                        .unwrap();
                if w.tick() == 800 {
                    host.submit(source.issue(command).unwrap()).unwrap();
                }
                host.submit(source.issue(command).unwrap()).unwrap();
            }
            host.seal().unwrap()
        });
        assert!(end.world().matches_factory_design(&selected));
        assert!(end.world().matches_factory_economy(&params)?);
        for p in end.world().players() {
            let vehicle = end
                .world()
                .units()
                .find(|u| u.player() == p && u.building().is_none() && !u.is_builder())
                .unwrap();
            let factory = end
                .world()
                .units()
                .find(|u| u.player() == p && u.is_factory())
                .unwrap();
            let profile = end.world().factory_profile(p, factory.id()).unwrap();
            assert_eq!(profile.hp, vehicle.max_hp());
            assert_eq!(profile.armor, u16::from(vehicle.armor()));
            assert_eq!(
                profile.range_half_tiles,
                vehicle.weapon_range().half_tiles()
            );
            assert_eq!(profile.delay, vehicle.fire_delay());
            assert_eq!(Some(profile.damage), vehicle.weapon_damage());
            assert_eq!(profile.rounds, vehicle.combat.weapon.unwrap().rounds);
            assert_eq!(vehicle.max_hp(), product(p).max_hp());
            assert_eq!(vehicle.weapon_damage(), Some(product(p).damage()));
            assert_eq!(end.world().credits(p), balance - product(p).price());
        }
        Ok(())
    }

    #[test]
    fn builder_design_cannot_follow_a_tick_zero_payment() -> io::Result<()> {
        use crate::session::Session;
        let params = builder_params(false);
        let ids = [9 << 16, 14 << 16];
        let mut w = installed_opening(&params);
        let unit = w.units().last().unwrap().id();
        w.issue(
            Player(2),
            Command::Construct {
                unit,
                at: Pos { x: 12, y: 6 },
                building: Building::PowerPlant,
            },
        )
        .unwrap();
        assert_eq!(w.tick(), 0);
        assert!(
            Session::new(w, 3)?
                .with_builder_design(&params, ids)
                .is_err()
        );
        assert!(
            crate::skirmish::builders(2, 12)?
                .with_builder_design(&params, ids)
                .is_err()
        );
        Ok(())
    }

    fn setup() -> (World, UnitId, Product) {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        let r = crate::world::tests::builder_recipe();
        w.outpost(Pos { x: 1, y: 1 }, false, Footprint::SINGLE)
            .unwrap();
        let existing = w.spawn(HUMAN, Pos { x: 3, y: 2 }).unwrap();
        w.set_initial_profile(existing, r.vehicle.combat, 100)
            .unwrap();
        let builder = w.spawn(HUMAN, Pos { x: 6, y: 6 }).unwrap();
        w.set_ed2(r, [r.vehicle.combat; 3], builder).unwrap();
        let mut replacement = r.vehicle;
        replacement.price = 721;
        replacement.ticks = 8;
        replacement.combat.max_hp = 303;
        replacement.combat.travel = Travel::vehicle(7);
        (w, builder, replacement)
    }

    #[test]
    fn selected_product_replays_paid_queue_without_retrofitting_soldiers() {
        let (mut w, builder, product) = setup();
        let old = w.recipe.unwrap();
        let placed = w
            .units()
            .find(|u| u.player() == HUMAN && !u.is_builder())
            .unwrap()
            .id();
        let mut original = w.clone();
        w.select_factory_design(IDS, product, false).unwrap();
        assert_ne!(w.snapshot(), original.snapshot());
        assert!(w.select_factory_design(IDS, product, false).is_err());
        assert_eq!(w.recipe.unwrap().carrier, old.carrier);
        assert_eq!(w.unit(placed).unwrap().combat, old.vehicle.combat);
        original.step().unwrap();
        assert!(original.select_factory_design(IDS, product, false).is_err());
        for (building, x) in [(Building::PowerPlant, 5), (Building::Factory, 7)] {
            w.issue(
                HUMAN,
                Command::Construct {
                    unit: builder,
                    building,
                    at: Pos { x, y: 6 },
                },
            )
            .unwrap();
            for _ in 0..2 {
                w.step().unwrap();
            }
        }
        let factory = w.units().find(|u| u.is_factory()).unwrap().id();
        assert_eq!(
            (w.vehicle_cost(factory), w.vehicle_ticks(factory)),
            (product.price, product.ticks)
        );
        let before = w.credits(HUMAN);
        w.issue(HUMAN, Command::Produce { unit: factory }).unwrap();
        w.step().unwrap();
        assert_eq!(w.credits(HUMAN), before - product.price);
        let mut resumed = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        assert_eq!(resumed.factory_design(), Some(IDS));
        for _ in 1..product.ticks {
            w.step().unwrap();
            resumed.step().unwrap();
            assert_eq!(w.snapshot(), resumed.snapshot());
        }
        assert_eq!(w.units().last().unwrap().combat, product.combat);
        assert_eq!(w.credits(HUMAN), before - product.price);
        World::restore(w.land().clone(), &w.snapshot()).unwrap();

        // A different paid price or delivered loadout breaks the ledger.
        let mut overpriced = product;
        overpriced.price += 1;
        let mut changed = product;
        changed.combat.max_hp += 1;
        for forged in [overpriced, changed] {
            let mut bad = w.clone();
            bad.recipe.as_mut().unwrap().vehicle = forged;
            assert!(World::restore(w.land().clone(), &bad.snapshot()).is_err());
        }
    }

    #[test]
    fn ground_only_factory_design_cannot_gain_a_shared_gun_before_delivery() {
        use crate::world::{Effect, IonSpeed, Weapon};
        let (mut w, _, mut product) = setup();
        product.combat.weapon = Some(Weapon {
            effect: Effect::Ion(IonSpeed::Updated),
            harm: 5,
            burst_hold: Some(0),
            ..Weapon::test_gun()
        });
        assert!(w.select_factory_design(IDS, product, true).is_err());
        w.select_factory_design(IDS, product, false).unwrap();
        let mut forged = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        forged.factory_aa = true;
        assert!(matches!(
            World::restore(w.land().clone(), &forged.snapshot()),
            Err(Error::InvalidSnapshot)
        ));
    }

    #[test]
    fn design_rejects_bad_products_and_unsupported_scenarios() {
        let (mut w, _, product) = setup();
        let before = w.snapshot();
        for travel in [
            Travel::Instant,
            Travel::Ship {
                shallow: 1,
                deep: 1,
            },
        ] {
            let mut bad = product;
            bad.combat.travel = travel;
            assert!(w.select_factory_design(IDS, bad, false).is_err());
        }
        assert!(
            w.select_factory_design([IDS[0], IDS[0] + 1], product, false)
                .is_err()
        );
        for partial in [
            Product {
                price: 1,
                ..product
            },
            Product {
                ticks: 1,
                ..product
            },
        ] {
            assert!(w.select_factory_design(IDS, partial, false).is_err());
        }
        let mut unarmed = product;
        unarmed.combat.weapon = None;
        assert!(w.select_factory_design(IDS, unarmed, false).is_err());
        assert_eq!(w.snapshot(), before);
        w.factory_design = Some(IDS); // original product uses synthetic instant travel
        assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
        w.recipe.as_mut().unwrap().vehicle = product;
        w.factory_design = Some([IDS[0]; 2]);
        assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
        let mut w = World::new(w.land().clone(), 0);
        w.spawn(HUMAN, Pos { x: 0, y: 0 }).unwrap();
        w.spawn(Player(0), Pos { x: 1, y: 1 }).unwrap();
        w.set_builders(crate::world::tests::builder_recipe())
            .unwrap();
        assert!(w.select_factory_design(IDS, product, false).is_err());
        w.recipe.as_mut().unwrap().vehicle = product;
        World::restore(w.land().clone(), &w.snapshot()).unwrap();
        w.factory_design = Some(IDS);
        assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_factory_choice_is_bound_to_the_opening_recipe() -> io::Result<()> {
        use crate::archive::Archive;
        use crate::eco::{base::BaseResearch, campaign::CampaignRuntime};
        use crate::research::{Mode, Queue};
        use crate::session::Session;
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let params = data.parameters()?;
        let script = data.script("campaignED_LS")?;
        let mut runtime = CampaignRuntime::start(&script)?;
        runtime.advance_to_choice(200)?;
        let initial = BaseResearch::replay(&params, &runtime.bases(&data)?, 2)?.queue;
        let mut queue = initial.clone();
        for key in ["RES_ED_MOBART", "RES_ED_UHT1"] {
            queue
                .grant(
                    params.research_items(),
                    params.research_named(key).unwrap().id,
                )
                .unwrap();
        }
        let default = params.timed_ed_recipe()?;
        let mut changed = data.parameters()?;
        crate::parameters::tests::set_ed_sale_ticks(&mut changed, 51);
        let custom = params.ground_design(&queue, "EDUHT1", "EDWART")?;
        let ids = custom.ids;
        assert_ne!(custom.product, default.vehicle);
        assert_eq!(params.ground_names(ids)?, (custom.hull, custom.weapon));
        let openings = [
            Session::ed1_with_roster,
            Session::ed2_with_roster,
            Session::ed3_with_roster,
            Session::ed4_with_roster,
            Session::ed5_with_roster,
            Session::ed6_with_roster,
            Session::ed7_with_roster,
            Session::ed8_with_roster,
            Session::ed9_with_roster,
            Session::ed10_with_roster,
        ];
        let ucs = Queue::new(1, Mode::Campaign).unwrap();
        let foreign = params.ground_designs(&ucs)?.next().unwrap();
        for (index, open) in openings.into_iter().enumerate() {
            let n = index + 1;
            let (mission, land) = data.mission(&format!("!ds_edmission{n}"))?;
            let (game, _) = open(land.clone(), &mission, &params, &data, 12)?;
            assert_eq!(game.world().factory_design(), None);
            assert_eq!(game.world().timed_ed_economy(), n != 3);
            if n == 3 {
                assert!(game.world().factory_race().is_none());
                open(land, &mission, &changed, &data, 12)?;
                assert!(game.with_factory_design(&params, &queue, ids).is_err());
                continue;
            }
            assert!(game.world().matches_default_factory_design(&params)?);
            assert!(open(land.clone(), &mission, &changed, &data, 12).is_err());
            assert!(
                game.world()
                    .matches_default_factory_design(&changed)
                    .is_err()
            );
            assert!(
                game.fork()
                    .with_factory_design(&changed, &queue, ids)
                    .is_err()
            );
            if n == 2 {
                let mut forged = game.world().clone();
                forged.recipe.as_mut().unwrap().buildings[Building::Factory as usize].price = 1;
                let restored = World::restore(land.clone(), &forged.snapshot()).unwrap();
                assert!(!restored.matches_default_factory_design(&params)?);
                assert!(
                    game.fork()
                        .with_factory_design(&params, &initial, ids)
                        .is_err()
                );
                assert!(
                    game.fork()
                        .with_factory_design(&params, &queue, [ids[1], ids[0]])
                        .is_err()
                );
                for (race, mode) in [(1, Mode::Campaign), (2, Mode::Skirmish)] {
                    let wrong = Queue::new(race, mode).unwrap();
                    assert!(
                        game.fork()
                            .with_factory_design(&params, &wrong, ids)
                            .is_err()
                    );
                }
            }
            let selected = game.fork().with_factory_design(&params, &queue, ids)?;
            assert_ne!(selected.save(), game.save());
            assert!(
                selected
                    .fork()
                    .with_factory_design(&params, &queue, ids)
                    .is_err()
            );
            let restored = Session::restore(land, &selected.save())?;
            let w = restored.world();
            assert!(w.matches_factory_design(&custom));
            assert!(w.matches_factory_economy(&params)?);
            // A custom product replaces only the vehicle. The installed
            // mine and refinery timing must still match after restore.
            assert!(w.matches_factory_economy(&changed).is_err());
            if n == 10 {
                let mut bad = w.clone();
                bad.finale.as_mut().unwrap().aa.damage += 1;
                assert!(!bad.matches_factory_economy(&params)?);
                let mut bad = w.clone();
                bad.finale.as_mut().unwrap().battery.damage += 1;
                assert!(!bad.matches_factory_economy(&params)?);
            }
            if matches!(n, 7 | 8) {
                let count = w
                    .units()
                    .filter(|u| u.player() == HUMAN && u.is_factory())
                    .count();
                assert_eq!(count, if n == 7 { 25 } else { 9 });
                let mut bad = w.clone();
                if let Some(d) = &mut bad.dam {
                    d.aa.damage += 1;
                }
                if let Some(d) = &mut bad.rcc {
                    d.aa.damage += 1;
                }
                assert!(!bad.matches_factory_economy(&params)?);
            }
            if n == 2 {
                let mut forged = w.clone();
                let recipe = forged.recipe.as_mut().unwrap();
                recipe.carrier.ticks = 1;
                recipe.reach = u16::MAX;
                let restored = World::restore(w.land().clone(), &forged.snapshot()).unwrap();
                assert!(restored.matches_factory_design(&custom));
                assert!(!restored.matches_factory_economy(&params)?);
            }
            assert!(
                params
                    .installed_ground_designs(ids)?
                    .any(|d| w.matches_factory_design(&d))
            );
            if n == 2 {
                let mut forged = w.clone();
                forged.factory_design = Some(foreign.ids);
                forged.recipe.as_mut().unwrap().vehicle = foreign.product;
                assert!(!forged.matches_factory_design(&foreign));
            }
            let mut different = custom;
            different.product.ticks += 1;
            assert!(!w.matches_factory_design(&different));
            assert_eq!(w.factory_design(), Some(ids));
            // Reversing just the choice must reproduce the entire deployment.
            let mut reverted = w.clone();
            if n == 7 || n == 10 {
                reverted.set_supply_product(None)?;
                assert!(World::restore(w.land().clone(), &reverted.snapshot()).is_err());
            }
            reverted.factory_design = None;
            reverted.factory_aa = false;
            assert!(!reverted.matches_default_factory_design(&params)?);
            reverted.recipe.as_mut().unwrap().vehicle = if n >= 7 {
                params.ed7_recipe()?.vehicle
            } else {
                default.vehicle
            };
            assert_eq!(reverted.snapshot(), game.world().snapshot());
            if n == 6 {
                let factory = w
                    .units()
                    .find(|u| u.is_factory() && u.player() == HUMAN && w.powered(u.id()))
                    .unwrap()
                    .id();
                assert_eq!(
                    (w.vehicle_cost(factory), w.vehicle_ticks(factory)),
                    (custom.price(), custom.ticks())
                );
                verify_recording(restored, factory, custom, &params)?;
            }
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ucs2_factory_preserves_shaft_and_wave_profiles() -> io::Result<()> {
        use crate::archive::Archive;
        use crate::eco::{base::BaseResearch, campaign::CampaignRuntime};
        use crate::research::{Mode, Queue};
        use crate::session::Session;
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let params = data.parameters()?;
        let script = data.script("campaignUCS_LS")?;
        let mut runtime = CampaignRuntime::start(&script)?;
        runtime.advance_to_choice(200)?;
        let queue = BaseResearch::replay(&params, &runtime.bases(&data)?, 1)?.queue;
        let (m, land) = data.mission("!ds_ucsmission2")?;
        let game =
            Session::ucs_defense(land.clone(), &m, &params, &data.script("ls_ucs_m02")?, 12)?
                .with_fog()?;
        let base = game.world();
        assert_eq!(base.factory_race(), Some(1));
        assert!(base.matches_default_factory_design(&params)?);
        let default = params.ucs_defender()?;
        let custom = params
            .ground_designs(&queue)?
            .find(|d| d.product != default && d.price() + World::SHAFT_PRICE <= base.credits(HUMAN))
            .expect("UCS ground design affordable alongside a shaft");
        let foreign = Queue::new(2, Mode::Campaign).unwrap();
        let ed = params.ground_designs(&foreign)?.next().unwrap();
        assert!(
            game.fork()
                .with_factory_design(&params, &foreign, ed.ids)
                .is_err()
        );
        let selected = game
            .fork()
            .with_factory_design(&params, &queue, custom.ids)?;
        let restored = Session::restore(land.clone(), &selected.save())?;
        let w = restored.world();
        assert!(w.matches_factory_economy(&params)?);
        assert!(w.matches_factory_design(&params.ground_design_by_id(&queue, custom.ids)?));
        assert!(!w.matches_default_factory_design(&params)?);
        let mut reverted = w.clone();
        reverted.factory_design = None;
        reverted.factory_aa = false;
        reverted.defender = Some(default);
        assert_eq!(reverted.snapshot(), base.snapshot());
        let mut wrong = custom;
        wrong.product.ticks += 1;
        for other in [ed, wrong] {
            let mut bad = w.clone();
            bad.defender = Some(other.product);
            bad.factory_design = Some(other.ids);
            let loaded = World::restore(land.clone(), &bad.snapshot()).unwrap();
            assert!(!loaded.matches_factory_economy(&params)?);
            assert!(
                !params
                    .installed_ground_designs(other.ids)?
                    .any(|d| loaded.matches_factory_design(&d))
            );
        }
        let factories = w
            .units()
            .filter(|u| u.is_factory())
            .map(|u| u.id())
            .collect::<Vec<_>>();
        assert_eq!(factories.len(), 3);
        assert!(
            factories
                .iter()
                .all(|&id| w.production_plan(id) == Some(custom.product))
        );
        verify_recording(restored, factories[0], custom, &params)
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ucs_ground_factory_preserves_placed_units_and_airfield() -> io::Result<()> {
        use crate::archive::Archive;
        use crate::research::{Mode, Queue};
        use crate::session::Session;
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let params = data.parameters()?;
        let queue = Queue::new(1, Mode::Campaign).unwrap();
        let defaults = [
            params.ucs3_guard()?,
            params.ucs_defender()?,
            params.ucs5_guard()?,
        ];
        let custom = params
            .ground_designs(&queue)?
            .find(|d| !defaults.contains(&d.product))
            .expect("initial UCS ground design");
        let foreign = Queue::new(2, Mode::Campaign).unwrap();
        let ed = params.ground_designs(&foreign)?.next().unwrap();
        let launches = [
            Session::ucs_conquest,
            Session::ucs_siege,
            Session::ucs5,
            Session::ucs6,
            Session::ucs7,
            Session::ucs8,
            Session::ucs9,
            Session::ucs10,
        ];
        for (n, launch) in (3..=10).zip(launches) {
            let (mission, land) = data.mission(&format!("!ds_ucsmission{n}"))?;
            let original = launch(land.clone(), &mission, &params, &data, 12)?;
            let base = original.world();
            assert_eq!(base.factory_race(), Some(1));
            assert!(base.matches_default_factory_design(&params)?, "UCS{n}");
            assert_eq!(
                base.factory_product(),
                Some(
                    defaults[match n {
                        3 => 0,
                        4 => 1,
                        _ => 2,
                    }]
                )
            );
            assert!(
                original
                    .fork()
                    .with_factory_design(&params, &foreign, ed.ids)
                    .is_err()
            );
            let selected = original
                .fork()
                .with_factory_design(&params, &queue, custom.ids)?;
            let resumed = Session::restore(land, &selected.save())?;
            let w = resumed.world();
            assert!(w.matches_factory_design(&custom));
            assert!(w.matches_factory_economy(&params)?);
            assert!(!w.matches_default_factory_design(&params)?);
            let mut reverted = w.clone();
            reverted.factory_design = None;
            reverted.factory_aa = false;
            reverted.kit.as_mut().unwrap().vehicle = base.factory_product().unwrap();
            assert_eq!(reverted.snapshot(), base.snapshot(), "UCS{n}");
            if n == 7 {
                let air = w.ucs7_airfield().unwrap();
                let bomber = params.ucs7_bomber()?;
                assert_eq!(w.production_plan(air), Some(bomber));
                let mut forged = w.clone();
                forged.fleet.as_mut().unwrap().bomber.price += 1;
                assert!(!forged.matches_factory_economy(&params)?);
                forged = base.clone();
                assert!(
                    forged
                        .select_factory_design(custom.ids, bomber, false)
                        .is_err()
                );
            }
            if n >= 8 {
                let mut forged = w.clone();
                let gun = if let Some(v) = &mut forged.vanguard {
                    &mut v.launcher
                } else {
                    &mut forged.coalition.as_mut().unwrap().launcher
                };
                gun.damage += 1;
                assert!(!forged.matches_factory_economy(&params)?, "UCS{n}");
            }
            if matches!(n, 7 | 10) {
                let ground = w
                    .units()
                    .find(|u| u.player() == HUMAN && u.is_factory())
                    .unwrap();
                assert_eq!(w.production_plan(ground.id()), Some(custom.product));
            }
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc_factory_choice_preserves_placed_units_and_scripted_profiles() -> io::Result<()>
    {
        use crate::archive::Archive;
        use crate::eco::{base::BaseResearch, campaign::CampaignRuntime};
        use crate::research::{Mode, Queue};
        use crate::session::Session;

        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let params = data.parameters()?;
        let script = data.script("campaignLC_DS")?;
        let mut runtime = CampaignRuntime::start(&script)?;
        runtime.advance_to_choice(200)?;
        let queue = BaseResearch::replay(&params, &runtime.bases(&data)?, 3)?.queue;
        let custom = params.ground_design(&queue, "LCULU2", "LCWCH2")?;
        let ids = custom.ids;
        let ucs = Queue::new(1, Mode::Campaign).unwrap();
        let foreign = params.ground_designs(&ucs)?.next().unwrap();
        let openings = [
            Session::lc_with_roster,
            Session::lc2_with_roster,
            Session::lc3_with_roster,
            Session::lc4_with_roster,
            Session::lc5_with_roster,
            Session::lc6_with_roster,
            Session::lc7_with_roster,
            Session::lc8_with_roster,
            Session::lc9_with_roster,
            Session::lc10_with_roster,
            Session::tutorial_lc_with_roster,
        ];
        for (n, open) in (1..).zip(openings) {
            let name = if n == 11 {
                "!TutorialLC".into()
            } else {
                format!("!ds_lcmission{n}")
            };
            let (mission, land) = data.mission(&name)?;
            let (game, _) = open(land.clone(), &mission, &params, &data, 12)?;
            if matches!(n, 3..=6 | 11) {
                assert_eq!(game.world().factory_race(), None);
                let mut bad = game.world().clone();
                bad.factory_design = Some(ids);
                assert!(World::restore(land, &bad.snapshot()).is_err());
                assert!(game.with_factory_design(&params, &queue, ids).is_err());
                continue;
            }
            let game = game.with_fog()?;
            assert_eq!(game.world().factory_race(), Some(3));
            assert!(game.world().matches_default_factory_design(&params)?);
            assert!(
                game.fork()
                    .with_factory_design(&params, &ucs, foreign.ids)
                    .is_err()
            );
            let selected = game.fork().with_factory_design(&params, &queue, ids)?;
            let restored = Session::restore(land.clone(), &selected.save())?;
            let w = restored.world();
            assert!(w.matches_factory_design(&params.ground_design_by_id(&queue, ids)?));
            assert!(w.matches_factory_economy(&params)?);
            assert!(
                params
                    .installed_ground_designs(ids)?
                    .any(|d| w.matches_factory_design(&d))
            );
            // Neither the kit, orbital plans, nor any deployed unit changed.
            let mut original = w.clone();
            original.factory_design = None;
            original.factory_aa = false;
            assert!(!original.matches_default_factory_design(&params)?);
            original.defender = game.world().defender;
            assert_eq!(original.snapshot(), game.world().snapshot());
            if n == 1 {
                for mut forged in [custom, foreign] {
                    if forged.ids == ids {
                        forged.product.ticks += 1;
                    }
                    let mut bad = w.clone();
                    bad.factory_design = Some(forged.ids);
                    bad.defender = Some(forged.product);
                    let loaded = World::restore(land.clone(), &bad.snapshot()).unwrap();
                    assert!(!loaded.matches_factory_economy(&params)?);
                    assert!(
                        !params
                            .installed_ground_designs(forged.ids)?
                            .any(|d| loaded.matches_factory_design(&d))
                    );
                }
                let factory = w
                    .units()
                    .find(|u| u.is_factory() && w.powered(u.id()))
                    .unwrap()
                    .id();
                verify_recording(restored, factory, custom, &params)?;
            }
        }
        Ok(())
    }

    // Use a real factory. Record the launch choice and an ordinary
    // order, then verify the partial production countdown without assets.
    fn verify_recording(
        mut game: crate::session::Session,
        factory: UnitId,
        design: GroundDesign<'_>,
        params: &Parameters,
    ) -> io::Result<()> {
        use crate::replay::{self, Recorder};
        use crate::turns::{MachineId, OrderSource, Turn};
        let mut tape = Recorder::start(Vec::new(), &game)?;
        let mut before = 0;
        let mut source = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
        while game.world().tick() < 70 {
            let orders = if game.world().tick() == 65 {
                before = game.world().credits(HUMAN);
                vec![source.issue(Command::Produce { unit: factory }).unwrap()]
            } else {
                vec![]
            };
            let turn = Turn {
                number: game.next_turn(),
                orders,
            };
            let ticks = game.advance(turn.clone())?;
            tape.record(&turn, &ticks)?;
        }
        let recovered = replay::play(
            game.world().land().clone(),
            tape.finish()?.as_slice(),
            |_| {},
        )?;
        assert_eq!(recovered.save(), game.save());
        let loaded =
            crate::session::Session::restore(game.world().land().clone(), &recovered.save())?;
        assert_eq!(loaded.save(), game.save());
        let w = loaded.world();
        assert!(w.matches_factory_design(&design));
        assert!(w.matches_factory_economy(params)?);
        assert_eq!(
            w.unit(factory).unwrap().production(),
            Some((1, design.ticks() - 5))
        );
        assert_eq!(w.credits(HUMAN), before - design.price());
        Ok(())
    }
}

#[cfg(test)]
mod dual;
