//! ED factory choice. Research is resolved at launch. Checkpoints keep
//! the same production terms even when replayed without the PAR file.
use super::{Error, Product, Scenario, Travel, World};
use crate::parameters::{GroundDesign, Parameters};
use crate::session::invalid;
use std::io;

impl World {
    /// ED3 is an escort without factories. Later maps assign special
    /// weapon loadouts to produced vehicles, including a second mount.
    pub fn supports_ed_design(&self) -> bool {
        matches!(
            self.scenario,
            Scenario::Ed1 | Scenario::Ed2 | Scenario::Ed4 | Scenario::Ed5 | Scenario::Ed6
        )
    }

    /// Explicit PAR hull and gun IDs. None retains the mission default.
    pub fn ed_design(&self) -> Option<[u32; 2]> {
        self.ed_design
    }

    /// Call with a design qualified against the launching campaign's
    /// research to check a restored session against the installed assets.
    pub fn matches_ed_design(&self, design: &GroundDesign<'_>) -> bool {
        design.race == 2
            && self.ed_design == Some(design.ids)
            && self.recipe.is_some_and(|r| r.vehicle == design.product)
    }

    /// Selection replaces only the vehicle. All facility plans, carrier
    /// costs and power terms stay fixed throughout these missions. For a
    /// custom vehicle, also verify the product with matches_ed_design.
    pub fn matches_ed_economy(&self, params: &Parameters) -> io::Result<bool> {
        let Some(recipe) = self.recipe.filter(|_| self.supports_ed_design()) else {
            return Ok(false);
        };
        let mut expected = params.ed_recipe()?;
        if self.ed_design.is_some() {
            expected.vehicle = recipe.vehicle;
        }
        Ok(recipe == expected)
    }

    /// Verify an unmodified mission product against the installed table.
    /// A missing ID pair alone does not prove a save used the default.
    pub fn matches_default_ed_design(&self, params: &Parameters) -> io::Result<bool> {
        Ok(self.ed_design.is_none() && self.matches_ed_economy(params)?)
    }

    pub(crate) fn select_ed_design(&mut self, ids: [u32; 2], product: Product) -> io::Result<()> {
        if self.tick != 0 || self.ed_design.is_some() || !self.supports_ed_design() {
            return Err(invalid(
                "choose an ED factory design once at launch on a supported mission",
            ));
        }
        let mut recipe = self
            .recipe
            .ok_or_else(|| invalid("missing factory recipe"))?;
        recipe.vehicle = product;
        if !recipe.valid() || !ground(ids, product) {
            return Err(invalid("invalid ED factory design"));
        }
        self.recipe = Some(recipe);
        self.ed_design = Some(ids);
        Ok(())
    }

    pub(super) fn validate_ed_design(&self) -> Result<(), Error> {
        if let Some(ids) = self.ed_design
            && (!self.supports_ed_design()
                || !ground(ids, self.recipe.ok_or(Error::InvalidSnapshot)?.vehicle))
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
        w.select_ed_design(IDS, product).unwrap();
        assert_ne!(w.snapshot(), original.snapshot());
        assert!(w.select_ed_design(IDS, product).is_err());
        assert_eq!(w.recipe.unwrap().carrier, old.carrier);
        assert_eq!(w.unit(placed).unwrap().combat, old.vehicle.combat);
        original.step().unwrap();
        assert!(original.select_ed_design(IDS, product).is_err());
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
        assert_eq!(resumed.ed_design(), Some(IDS));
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
            assert!(w.select_ed_design(IDS, bad).is_err());
        }
        assert!(w.select_ed_design([IDS[0], IDS[0] + 1], product).is_err());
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
            assert!(w.select_ed_design(IDS, partial).is_err());
        }
        let mut unarmed = product;
        unarmed.combat.weapon = None;
        assert!(w.select_ed_design(IDS, unarmed).is_err());
        assert_eq!(w.snapshot(), before);
        w.ed_design = Some(IDS); // original product uses synthetic instant travel
        assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
        w.recipe.as_mut().unwrap().vehicle = product;
        w.ed_design = Some([IDS[0]; 2]);
        assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
        let mut w = World::new(w.land().clone(), 0);
        w.spawn(HUMAN, Pos { x: 0, y: 0 }).unwrap();
        w.spawn(Player(0), Pos { x: 1, y: 1 }).unwrap();
        w.set_builders(crate::world::tests::builder_recipe())
            .unwrap();
        assert!(w.select_ed_design(IDS, product).is_err());
        w.recipe.as_mut().unwrap().vehicle = product;
        World::restore(w.land().clone(), &w.snapshot()).unwrap();
        w.ed_design = Some(IDS);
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
            assert_eq!(game.world().ed_design(), None);
            if matches!(n, 3 | 7) {
                assert!(!game.world().supports_ed_design());
                assert!(game.with_ed_design(&params, &queue, ids).is_err());
                continue;
            }
            assert!(game.world().matches_default_ed_design(&params)?);
            if n == 2 {
                let mut forged = game.world().clone();
                forged.recipe.as_mut().unwrap().buildings[Building::Factory as usize].price = 1;
                let restored = World::restore(land.clone(), &forged.snapshot()).unwrap();
                assert!(!restored.matches_default_ed_design(&params)?);
                assert!(game.fork().with_ed_design(&params, &initial, ids).is_err());
                assert!(
                    game.fork()
                        .with_ed_design(&params, &queue, [ids[1], ids[0]])
                        .is_err()
                );
                for (race, mode) in [(1, Mode::Campaign), (2, Mode::Skirmish)] {
                    let wrong = Queue::new(race, mode).unwrap();
                    assert!(game.fork().with_ed_design(&params, &wrong, ids).is_err());
                }
            }
            let selected = game.fork().with_ed_design(&params, &queue, ids)?;
            assert_ne!(selected.save(), game.save());
            assert!(
                selected
                    .fork()
                    .with_ed_design(&params, &queue, ids)
                    .is_err()
            );
            let restored = Session::restore(land, &selected.save())?;
            let w = restored.world();
            assert!(w.matches_ed_design(&custom));
            assert!(w.matches_ed_economy(&params)?);
            if n == 2 {
                let mut forged = w.clone();
                let recipe = forged.recipe.as_mut().unwrap();
                recipe.carrier.ticks = 1;
                recipe.reach = u16::MAX;
                let restored = World::restore(w.land().clone(), &forged.snapshot()).unwrap();
                assert!(restored.matches_ed_design(&custom));
                assert!(!restored.matches_ed_economy(&params)?);
            }
            assert!(
                params
                    .installed_ground_designs(ids)?
                    .any(|d| w.matches_ed_design(&d))
            );
            if n == 2 {
                let mut forged = w.clone();
                forged.ed_design = Some(foreign.ids);
                forged.recipe.as_mut().unwrap().vehicle = foreign.product;
                assert!(!forged.matches_ed_design(&foreign));
            }
            let mut different = custom;
            different.product.ticks += 1;
            assert!(!w.matches_ed_design(&different));
            assert_eq!(w.ed_design(), Some(ids));
            // Reversing just the choice must reproduce the entire deployment.
            let mut reverted = w.clone();
            reverted.ed_design = None;
            assert!(!reverted.matches_default_ed_design(&params)?);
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
        assert!(w.matches_ed_design(&design));
        assert!(w.matches_ed_economy(params)?);
        assert_eq!(
            w.unit(factory).unwrap().production(),
            Some((1, design.ticks() - 5))
        );
        assert_eq!(w.credits(HUMAN), before - design.price());
        Ok(())
    }
}
