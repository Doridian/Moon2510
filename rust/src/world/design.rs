//! Ground factory choice. Research is resolved at launch. Checkpoints keep
//! the same production terms even when replayed without the PAR file.
use super::{Error, Product, Scenario, Travel, World};
use crate::parameters::{GroundDesign, Parameters};
use crate::session::invalid;
use std::io;

impl World {
    /// Campaign side with a single configurable ground production slot.
    /// UCS2 uses fixed defenders. Later ED missions have special loadouts.
    pub fn factory_race(&self) -> Option<u8> {
        match self.scenario {
            Scenario::UcsConquest => Some(1),
            Scenario::Ed1 | Scenario::Ed2 | Scenario::Ed4 | Scenario::Ed5 | Scenario::Ed6 => {
                Some(2)
            }
            _ => None,
        }
    }

    fn factory_product(&self) -> Option<Product> {
        match self.factory_race()? {
            1 => Some(self.kit?.vehicle),
            2 => Some(self.recipe?.vehicle),
            _ => None,
        }
    }

    /// Explicit PAR hull and gun IDs. None retains the mission default.
    pub fn factory_design(&self) -> Option<[u32; 2]> {
        self.factory_design
    }

    /// Call with a design qualified against the launching campaign's
    /// research to check a restored session against the installed assets.
    pub fn matches_factory_design(&self, design: &GroundDesign<'_>) -> bool {
        Some(design.race) == self.factory_race()
            && self.factory_design == Some(design.ids)
            && self.factory_product() == Some(design.product)
    }

    /// Selection replaces only the vehicle. All facility plans, carrier
    /// costs and power terms stay fixed throughout these missions. For a
    /// custom vehicle, also verify the product with matches_factory_design.
    pub fn matches_factory_economy(&self, params: &Parameters) -> io::Result<bool> {
        if self.conquest() {
            let Some(kit) = self.kit else {
                return Ok(false);
            };
            let mut expected = params.conquest_kit()?;
            // The fixed walker replaces the original defender from UCS5.
            let later = self.ucs6() || self.ucs7() || self.ucs8() || self.coalition.is_some();
            if self.factory_design.is_some() {
                expected.vehicle = kit.vehicle;
            } else if self.ucs5() || later {
                expected.vehicle = params.ucs5_guard()?;
            }
            // The construction vehicle in these levels comes from a mission
            // placement. validate_conquest checks it against the saved unit.
            if self.siege() || later {
                expected.builder = kit.builder;
            }
            if let Some(fleet) = &self.fleet
                && fleet.bomber != params.ucs7_bomber()?
            {
                return Ok(false);
            }
            return Ok(kit == expected);
        }
        let Some(recipe) = self.recipe.filter(|_| self.factory_race() == Some(2)) else {
            return Ok(false);
        };
        let mut expected = params.ed_recipe()?;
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

    pub(crate) fn select_factory_design(
        &mut self,
        ids: [u32; 2],
        product: Product,
    ) -> io::Result<()> {
        if self.tick != 0 || self.factory_design.is_some() || !ground(ids, product) {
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
            _ => return Err(invalid("mission has no configurable ground factory")),
        }
        self.factory_design = Some(ids);
        Ok(())
    }

    pub(super) fn validate_factory_design(&self) -> Result<(), Error> {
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
    hull >> 16 != gun >> 16
        && product.price >= 2
        && product.ticks >= 2
        && product.combat.shield.is_none()
        && matches!(
            product.combat.travel,
            Travel::Vehicle { .. } | Travel::Amphibious { .. }
        )
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::land::Land;
    use crate::mesh::Footprint;
    use crate::world::{Building, Command, Player, Pos, UnitId};

    const HUMAN: Player = Player(1);
    const IDS: [u32; 2] = [9 << 16, (13 << 16) + 1];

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
        replacement.combat.travel = Travel::Vehicle { straight: 7 };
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
        w.select_factory_design(IDS, product).unwrap();
        assert_ne!(w.snapshot(), original.snapshot());
        assert!(w.select_factory_design(IDS, product).is_err());
        assert_eq!(w.recipe.unwrap().carrier, old.carrier);
        assert_eq!(w.unit(placed).unwrap().combat, old.vehicle.combat);
        original.step().unwrap();
        assert!(original.select_factory_design(IDS, product).is_err());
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
            assert!(w.select_factory_design(IDS, bad).is_err());
        }
        assert!(
            w.select_factory_design([IDS[0], IDS[0] + 1], product)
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
            assert!(w.select_factory_design(IDS, partial).is_err());
        }
        let mut unarmed = product;
        unarmed.combat.weapon = None;
        assert!(w.select_factory_design(IDS, unarmed).is_err());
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
        assert!(w.select_factory_design(IDS, product).is_err());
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
        let default = params.ed_recipe()?;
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
        ];
        let ucs = Queue::new(1, Mode::Campaign).unwrap();
        let foreign = params.ground_designs(&ucs)?.next().unwrap();
        for (index, open) in openings.into_iter().enumerate() {
            let n = index + 1;
            let (mission, land) = data.mission(&format!("!ds_edmission{n}"))?;
            let (game, _) = open(land.clone(), &mission, &params, &data, 12)?;
            assert_eq!(game.world().factory_design(), None);
            if matches!(n, 3 | 7) {
                assert!(game.world().factory_race().is_none());
                assert!(game.with_factory_design(&params, &queue, ids).is_err());
                continue;
            }
            assert!(game.world().matches_default_factory_design(&params)?);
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
            reverted.factory_design = None;
            assert!(!reverted.matches_default_factory_design(&params)?);
            reverted.recipe.as_mut().unwrap().vehicle = default.vehicle;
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
    fn installed_ucs_ground_factory_preserves_placed_units_and_airfield() -> io::Result<()> {
        use crate::archive::Archive;
        use crate::research::{Mode, Queue};
        use crate::session::Session;
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let params = data.parameters()?;
        let queue = Queue::new(1, Mode::Campaign).unwrap();
        let defaults = [params.ucs_defender()?, params.ucs5_guard()?];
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
            assert_eq!(base.factory_product(), Some(defaults[usize::from(n >= 5)]));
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
                assert!(forged.select_factory_design(custom.ids, bomber).is_err());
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

    // Use a real ED6 factory. Record the launch choice and an ordinary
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
        let before = game.world().credits(HUMAN);
        let mut source = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
        while game.world().tick() < 70 {
            let orders = if game.world().tick() == 65 {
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
        let w = recovered.world();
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
