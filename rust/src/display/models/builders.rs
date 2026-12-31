//! Skirmish art follows the owner and unit type. Placed factory products
//! are separate from the opening roster, even if their designs coincide.
mod rig;
use super::{
    Appearance, Archive, Artwork, Building, ED_BUILDER, Models, Parameters, Player, Product,
    Result, Session, UCS_FACTORY, Unit, design, ed_product, lc_product, ucs_product,
};
use moon2510::mission::Start;
use moon2510::parameters::{ED_TOWER, ED_TOWER_GUN};
use moon2510::world::World;

#[derive(Clone, Copy, Eq, PartialEq)]
pub(super) enum Kind {
    Constructor,
    Structure(Building),
    Carrier,
    LoadedCarrier,
    LoadedVehicle,
    Vehicle,
    AlternateVehicle,
}

impl Kind {
    pub(super) fn for_unit(unit: &Unit) -> Self {
        if let Some(building) = unit.building() {
            Self::Structure(building)
        } else if unit.is_builder() {
            Self::Constructor
        } else if unit.is_carrier() {
            Self::Carrier
        } else {
            Self::Vehicle
        }
    }
}

fn products(game: &Session, shared: &[(Kind, Appearance)]) -> Vec<(Product, Appearance)> {
    let mut products = Vec::new();
    for (kind, appearance) in shared {
        for owner in game.world().players() {
            products.push((Product::Skirmish(owner, *kind), appearance.clone()));
        }
    }
    products
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
enum StockArt {
    Ucs,
    Ed,
    Lc,
}

impl StockArt {
    fn vehicle(self, params: &Parameters, world: &World) -> std::io::Result<Appearance> {
        let (hull, gun) = match self {
            Self::Ucs => ucs_product(params, world)?,
            Self::Ed => return ed_product(params, world),
            Self::Lc => lc_product(params, world)?,
        };
        Ok(design(hull, Some(gun)))
    }

    // start_match numbers the active entries in order, even if the map
    // skips slots. A checkpoint can have more players than the local map.
    fn for_owner(starts: &[Start], owner: Player) -> Self {
        match starts.get(usize::from(owner.0)).map(|s| s.race) {
            Some(1) => Self::Ucs,
            Some(3) => Self::Lc,
            _ => Self::Ed,
        }
    }
}

pub(super) fn placed_products(
    params: &Parameters,
    world: &World,
    roster: &super::Roster,
) -> Vec<(Product, Appearance)> {
    // The recorded design survives the loss of every factory. Resolve
    // only those exact IDs, even if a local asset is missing.
    if world.players().any(|p| world.placed_faction(p).is_some()) {
        let mut catalog: Vec<_> = world
            .players()
            .filter_map(|owner| {
                let (hull, gun) = params.ground_names(world.placed_design(owner)?).ok()?;
                Some((
                    Product::Skirmish(owner, Kind::Vehicle),
                    design(hull, Some(gun)),
                ))
            })
            .collect();
        // LC can launch both products from one bay. Use the saved side
        // even when the last airfield or factory has since been lost.
        for owner in world.players() {
            let hull = match world.placed_faction(owner) {
                Some(1) => "UCSUAS1",
                Some(2) => moon2510::parameters::ED_COURIER,
                Some(3) => "LCUAS1",
                _ => continue,
            };
            if params.kind(hull) == Some(0x01c0_0101) {
                catalog.push((Product::PlacedCourier(owner), design(hull, None)));
            }
        }
        return catalog;
    }
    // Legacy placements use stock tanks. Take each compacted owner's
    // first factory in the opening roster, including any since destroyed.
    let mut catalog = Vec::new();
    let mut assigned = [false; 16];
    for (_, owner, factory) in roster {
        let used = &mut assigned[usize::from(owner.0)];
        if *used {
            continue;
        }
        let side = match params.factory_side(&factory.hull) {
            Some(1) => StockArt::Ucs,
            Some(2) => StockArt::Ed,
            Some(3) => StockArt::Lc,
            _ => continue,
        };
        if let Ok(vehicle) = side.vehicle(params, world) {
            catalog.push((Product::Skirmish(*owner, Kind::Vehicle), vehicle));
            *used = true;
        }
    }
    catalog
}

impl Models {
    /// Map race hints select local art only. Initial units and later
    /// launches share a design and keep their stock combat profiles.
    pub fn stock(data: &Archive, game: &Session, starts: &[Start]) -> Result<Self> {
        let world = game.world();
        if !world.stock_skirmish() {
            return Err("expected a standard skirmish".into());
        }
        let params = data.parameters()?;
        let mut catalog = Vec::new();
        let mut factories = Vec::new();
        for owner in world.players() {
            let side = StockArt::for_owner(starts, owner);
            let vehicle = side.vehicle(&params, world)?;
            let factory = match side {
                StockArt::Ucs => UCS_FACTORY,
                StockArt::Ed => params.ed_building_design(Building::Factory)?,
                StockArt::Lc => "LCBBF",
            };
            catalog.push((Product::Skirmish(owner, Kind::Vehicle), vehicle));
            factories.push((
                Product::Skirmish(owner, Kind::Structure(Building::Factory)),
                design(factory, None),
            ));
        }
        // Give every player's vehicles priority under the mesh budget.
        catalog.extend(factories);
        Self::load_catalog(data, params, Vec::new(), catalog, &Artwork::discover())
    }

    // The HUD needs the current line. A vehicle already on the board
    // keeps its own launch design even when the factory switches.
    pub(in crate::display) fn builder_vehicle(
        params: &Parameters,
        world: &World,
        owner: Player,
    ) -> std::io::Result<Appearance> {
        Self::builder_product(params, world, world.factory_design_for(owner).is_some())
    }

    pub(in crate::display) fn builder_product(
        params: &Parameters,
        world: &World,
        alternate: bool,
    ) -> std::io::Result<Appearance> {
        let (hull, gun) = if alternate {
            let ids = world.factory_design().ok_or_else(|| {
                std::io::Error::new(std::io::ErrorKind::InvalidData, "missing alternate vehicle")
            })?;
            params.ground_names(ids)?
        } else {
            params.ed_vehicle_design(false)?
        };
        Ok(design(hull, Some(gun)))
    }

    pub(in crate::display) fn visible_index(
        &self,
        unit: &Unit,
        world: &World,
        viewer: Player,
    ) -> Option<usize> {
        // Match the cargo visibility of tactical symbols. A visible hauler
        // under fog does not reveal its load to another player.
        if (unit.player() == viewer || !world.fog_enabled()) && unit.cargo() > 0 {
            let loaded = if unit.is_carrier() {
                Kind::LoadedCarrier
            } else {
                Kind::LoadedVehicle
            };
            let key = Product::Skirmish(unit.player(), loaded);
            if let Some((_, index)) = self.products.iter().find(|(product, _)| *product == key) {
                return Some(*index);
            }
        }
        self.resolve(unit, world)
    }

    pub(in crate::display) fn preview_index(
        &self,
        player: Player,
        building: Building,
    ) -> Option<usize> {
        let product = Product::Skirmish(player, Kind::Structure(building));
        self.products
            .iter()
            .find_map(|&(kind, index)| (kind == product).then_some(index))
    }

    pub fn builders(data: &Archive, game: &Session) -> Result<Self> {
        let world = game.world();
        if !world.builder_skirmish() || world.factory_race() != Some(2) {
            return Err("expected an installed builder skirmish".into());
        }
        let params = data.parameters()?;
        let split = world.factory_slots() != 0;
        let mut shared = vec![
            (Kind::Constructor, design(ED_BUILDER, None)),
            (
                Kind::Vehicle,
                Self::builder_product(&params, world, !split && world.factory_design().is_some())?,
            ),
        ];
        if split {
            // Both lines are available to every owner. Preload in a fixed
            // order independent of the current choice or surviving fleet.
            shared.push((
                Kind::AlternateVehicle,
                Self::builder_product(&params, world, true)?,
            ));
        }
        let (hull, arm) = params.ed_vehicle_design(true)?;
        shared.push((Kind::Carrier, design(hull, Some(arm))));
        for kind in [
            Building::PowerPlant,
            Building::Factory,
            Building::Base,
            Building::Mine,
            Building::Refinery,
        ] {
            shared.push((
                Kind::Structure(kind),
                design(params.ed_building_design(kind)?, None),
            ));
        }
        // The small tower carries its chain gun in the first equipment slot.
        // Share this design across the placement ghost, site and finished unit.
        if world.construction_cost(Building::Tower).is_some() {
            shared.push((
                Kind::Structure(Building::Tower),
                design(ED_TOWER, Some(ED_TOWER_GUN)),
            ));
        }
        Self::load_catalog(
            data,
            params,
            Vec::new(),
            products(game, &shared),
            &Artwork::discover(),
        )
    }
}

#[cfg(test)]
mod tests {
    use super::super::{Model, Stage};
    use super::*;
    use crate::display::{App, Canvas, KeyCode, tests::client};
    use moon2510::world::Command;
    use moon2510::{land::Land, skirmish, world::Pos};
    use std::sync::Arc;

    impl Model {
        // Independent reference for the placed factory launch test, with
        // the same optional replacement art as the board.
        pub(in crate::display) fn named_vehicle(
            data: &Archive,
            params: &Parameters,
            owner: Player,
            hull: &str,
            gun: &str,
        ) -> Result<Self> {
            let vehicle = design(hull, Some(gun));
            Self::load(data, params, &vehicle, owner, Some(&Artwork::discover()))
                .or_else(|_| Self::load(data, params, &vehicle, owner, None))
        }
    }

    fn catalog(game: &Session, designs: &[(Kind, Appearance)]) -> Arc<Models> {
        Arc::new(Models::catalog(
            Vec::new(),
            products(game, designs),
            |_, _| {
                Ok(Model {
                    vertices: Vec::new(),
                    bounds: [0., 0., 0., 1.],
                    muzzles: Vec::new(),
                    damage: Default::default(),
                    batches: Vec::new(),
                })
            },
            |_, _| None,
        ))
    }

    #[test]
    fn tactical_toggle_keeps_orders_selection_and_uploaded_catalog() -> Result<()> {
        let mut app = client();
        let unit = app.single().unwrap();
        app.queue(&[Command::Stop { unit }])?;
        let draw = |app: &App| {
            let mut c = Canvas::new(1280, 768);
            app.frame(&mut c, app.state.as_ref().unwrap());
            c.placements.instances
        };
        let state = app.state.as_ref().unwrap();
        let saved = state.game.save();
        let designs = [(Kind::Vehicle, design("tank", Some("gun")))];
        let models = catalog(&state.game, &designs);
        app.key(KeyCode::F10)?;
        assert!(!app.symbols_only);
        app.model = Some(models.clone());
        let original = draw(&app);
        assert!(!original.is_empty());
        app.key(KeyCode::F10)?;
        assert!(draw(&app).is_empty());
        app.key(KeyCode::F10)?;
        assert_eq!(draw(&app), original);
        assert!(Arc::ptr_eq(&models, app.model.as_ref().unwrap()));
        assert_eq!(app.single(), Some(unit));
        assert_eq!(app.inputs, [Command::Stop { unit }]);
        assert_eq!(app.state.as_ref().unwrap().game.save(), saved);
        Ok(())
    }

    #[test]
    fn hovering_a_valid_factory_site_previews_the_owners_mesh_without_purchase() -> Result<()> {
        let mut state = client().state.unwrap();
        state.game = skirmish::builders(2, 12)?;
        let saved = state.game.save();
        let factory = Building::Factory;
        let models = catalog(
            &state.game,
            &[(Kind::Structure(factory), design("factory", None))],
        );
        let index = models.preview_index(state.player, factory).unwrap();
        assert_ne!(models.preview_index(Player(1), factory), Some(index));
        let mut app = App::new(state);
        app.model = Some(models);
        let builder = app.single().unwrap();
        let valid = Pos { x: 10, y: 9 };
        let occupied = Pos { x: 9, y: 9 };
        let hover = |app: &mut App, tile| {
            let mut c = Canvas::new(1280, 768);
            let state = app.state.as_ref().unwrap();
            let view = app.board_view(&c, state.game.world());
            app.cursor = view.center(tile).map(|x| x * c.scale);
            app.frame(&mut c, state);
            c.placements.instances
        };
        assert!(hover(&mut app, valid).is_empty());
        app.key(KeyCode::KeyF)?;
        assert_eq!(app.placing, Some(factory));
        let sites = app.sites(app.state.as_ref().unwrap());
        assert!(sites.contains(&valid) && !sites.contains(&occupied));
        let preview = hover(&mut app, valid);
        assert_eq!(preview.len(), 1);
        assert_eq!(preview[&index].len(), 1);
        let instance = preview[&index][0];
        assert_eq!(instance.stage, Stage::Preview);
        assert_eq!(instance.shadow, [0.; 4]);
        assert!(hover(&mut app, occupied).is_empty());
        app.key(KeyCode::F10)?;
        assert!(hover(&mut app, valid).is_empty());
        app.key(KeyCode::F10)?;
        assert_eq!(hover(&mut app, valid), preview);
        app.key(KeyCode::Backspace)?;
        assert!(hover(&mut app, valid).is_empty());
        assert_eq!(app.single(), Some(builder));
        assert!(app.inputs.is_empty());
        assert_eq!(app.state.as_ref().unwrap().game.save(), saved);
        Ok(())
    }

    #[test]
    fn factory_mesh_follows_the_displayed_construction_tick_until_completion() -> Result<()> {
        use moon2510::session::TICKS_PER_TURN;

        let mut state = client().state.unwrap();
        state.game = skirmish::builders(2, 12)?;
        let building = Building::Factory;
        let total = state.game.world().construction_ticks(building).unwrap();
        let models = catalog(
            &state.game,
            &[(Kind::Structure(building), design("factory", None))],
        );
        let index = models.preview_index(state.player, building).unwrap();
        let mut app = App::new(state);
        app.model = Some(models);
        let unit = app.single().unwrap();
        let at = Pos { x: 10, y: 9 };
        let draw = |app: &App, no_hud| {
            let mut c = Canvas::new(1200, 740);
            c.no_hud = no_hud;
            app.frame(&mut c, app.state.as_ref().unwrap());
            c.placements.instances.get(&index).map(|instances| {
                assert_eq!(instances.len(), 1);
                instances[0]
            })
        };
        let check_site = |app: &App, tick: u16| {
            let world = app.visible_world(app.state.as_ref().unwrap());
            assert_eq!(world.tick(), u64::from(tick));
            assert_eq!(
                world.unit(unit).unwrap().construction(),
                Some((building, at, total - tick))
            );
            let site = draw(app, false).unwrap();
            let Stage::Constructing(progress) = site.stage else {
                panic!("expected construction at tick {tick}, got {:?}", site.stage);
            };
            let expected = f32::from(tick) / f32::from(total);
            assert!(
                (progress - expected).abs() < 1e-6,
                "tick {tick}: {progress}"
            );
            assert_eq!(site.shadow, [0.; 4]);
            assert_eq!(draw(app, true).unwrap().stage, site.stage);
        };
        app.queue(&[Command::Construct { unit, at, building }])?;
        assert!(draw(&app, false).is_none());
        app.submit()?;
        check_site(&app, 1);
        app.key(KeyCode::F10)?;
        assert!(draw(&app, false).is_none());
        app.key(KeyCode::F10)?;
        app.show_frame(2);
        check_site(&app, 3);

        // The confirmed world already contains a completed factory while
        // the previous frame still shows the last tick of its construction.
        for _ in (TICKS_PER_TURN..usize::from(total)).step_by(TICKS_PER_TURN) {
            app.submit()?;
        }
        app.show_frame(TICKS_PER_TURN - 2);
        check_site(&app, total - 1);
        app.show_frame(TICKS_PER_TURN);
        let finished = draw(&app, false).unwrap();
        assert_eq!(finished.stage, Stage::Complete);
        assert_ne!(finished.shadow, [0.; 4]);
        Ok(())
    }

    fn factory_and_tank() -> Result<Session> {
        use moon2510::session::TICKS_PER_TURN;
        use moon2510::turns::{Host, MachineId, OrderNo, OrderSource};

        // Give the synthetic factory a solid 2x2 footprint. The plan ends
        // in its price, duration, power demand and original one-tile mask.
        let mut bytes = skirmish::builders(2, 12)?.world().snapshot();
        let plan = [200, 0, 0, 0, 30, 0, 40, 0, 0, 128, 0, 0];
        let offset = bytes.windows(plan.len()).position(|v| v == plan).unwrap() + 8;
        bytes[offset..offset + 4].copy_from_slice(&0xcc00u32.to_le_bytes());
        let world = World::restore(Land::flat(64, 64)?, &bytes)?;
        let unit = world
            .units()
            .find(|u| u.player() == Player(0))
            .unwrap()
            .id();
        let mut game = Session::new(world, 2)?;
        let mut host = Host::new(2)?;
        let mut source = OrderSource::new(MachineId(0), OrderNo(0))?;
        for (building, at) in [
            (Building::PowerPlant, Pos { x: 9, y: 8 }),
            (Building::Factory, Pos { x: 10, y: 9 }),
        ] {
            host.submit(source.issue(Command::Construct { unit, building, at })?)?;
            let ticks = game.world().construction_ticks(building).unwrap();
            for _ in (0..ticks).step_by(TICKS_PER_TURN) {
                game.advance(host.seal()?)?;
            }
        }
        let factory = game.world().units().find(|u| u.is_factory()).unwrap();
        assert_eq!(factory.tiles().count(), 4);
        host.submit(source.issue(Command::Produce { unit: factory.id() })?)?;
        let ticks = game.world().vehicle_ticks(factory.id());
        for _ in (0..ticks).step_by(TICKS_PER_TURN) {
            game.advance(host.seal()?)?;
        }
        Ok(game)
    }

    #[test]
    fn projected_size_selects_mesh_or_tactical_symbol_per_unit() -> Result<()> {
        let mut state = client().state.unwrap();
        state.game = factory_and_tank()?;
        let factory = Kind::Structure(Building::Factory);
        let models = catalog(
            &state.game,
            &[
                (factory, design("factory", None)),
                (Kind::Vehicle, design("tank", Some("gun"))),
            ],
        );
        let world = state.game.world();
        let find = |kind| world.units().find(|u| Kind::for_unit(u) == kind).unwrap();
        let building = models.resolve(find(factory), world).unwrap();
        let tank = models.resolve(find(Kind::Vehicle), world).unwrap();
        let at = find(Kind::Vehicle).pos();
        assert_ne!(building, tank);
        let mut app = App::new(state);
        app.model = Some(models);
        let draw = |app: &App| {
            let state = app.state.as_ref().unwrap();
            let mut c = Canvas::new(1200, 740);
            c.no_hud = true;
            app.frame(&mut c, state);
            // Without HUD bars, team color inside the tank's tile comes
            // from the tactical hull. Mesh instances live in a separate pass.
            let [x, y] = app.board_view(&c, state.game.world()).center(at);
            let symbol = c.vertices.iter().any(|v| {
                v.color == [72. / 255., 230. / 255., 244. / 255., 1.]
                    && ((v.pos[0] + 1.) * c.w * 0.5 - x).abs() < 5.
                    && ((1. - v.pos[1]) * c.h * 0.5 - y).abs() < 5.
            });
            let meshes = &c.placements.instances;
            (
                meshes.contains_key(&building),
                meshes.contains_key(&tank),
                symbol,
            )
        };
        // At 64x64 the fitted camera clamps to 22 pixels per tile.
        app.camera.zoom = 16. / 22.;
        assert_eq!(draw(&app), (true, true, false));
        app.camera.zoom = 15.99 / 22.;
        assert_eq!(draw(&app), (true, false, true));
        app.camera.zoom = 13. / 22.;
        assert_eq!(draw(&app), (true, false, true));
        app.key(KeyCode::F10)?;
        assert_eq!(draw(&app), (false, false, true));
        app.key(KeyCode::F10)?;
        assert_eq!(draw(&app), (true, false, true));
        Ok(())
    }

    #[test]
    fn stock_art_uses_active_start_order_and_defaults_to_ed() {
        let starts = [(2, 3), (5, 1), (9, 2), (12, 0), (15, 99)].map(|(slot, race)| Start {
            slot,
            race,
            x: 0,
            y: 0,
        });
        assert_eq!(StockArt::for_owner(&starts, Player(0)), StockArt::Lc);
        assert_eq!(StockArt::for_owner(&starts, Player(1)), StockArt::Ucs);
        for slot in [2, 3, 4, 5, 15] {
            assert_eq!(StockArt::for_owner(&starts, Player(slot)), StockArt::Ed);
        }
        assert_eq!(StockArt::for_owner(&[], Player(0)), StockArt::Ed);
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_builder_tower_keeps_its_gun_from_preview_to_completion() -> Result<()> {
        use moon2510::session::TICKS_PER_TURN;

        let wd = std::env::var("MOON_WD")?;
        let data = Archive::open(std::path::Path::new(&wd))?;
        let (mission, land) = data.mission("Every Army")?;
        let mut state = client().state.unwrap();
        state.game =
            skirmish::installed_builders(land, &mission, &data.parameters()?, 2, 12)?.with_fog()?;
        let building = Building::Tower;
        let ticks = state.game.world().construction_ticks(building).unwrap();
        let models = Models::builders(&data, &state.game)?;
        let index = models.preview_index(state.player, building).unwrap();
        assert_ne!(index, models.preview_index(Player(1), building).unwrap());
        let mesh = &models.meshes[index];
        assert!(mesh.vertices.iter().any(|v| v[10] == 0.));
        assert!(mesh.vertices.iter().any(|v| v[10] == 1.));
        assert!(mesh.muzzle(Default::default(), 0).is_some());

        let mut app = App::new(state);
        app.model = Some(Arc::new(models));
        app.choose_building(building)?;
        let unit = app.single().unwrap();
        let state = app.state.as_ref().unwrap();
        let at = app.sites(state)[0];
        app.camera.following = None;
        app.camera.focus = [f32::from(at.x) + 0.5, f32::from(at.y) + 0.5];
        app.camera.zoom = 5.;
        let c = Canvas::new(1280, 768);
        let view = app.board_view(&c, state.game.world());
        app.cursor = view.center(at).map(|v| v * c.scale);
        let stage = |app: &App| {
            let mut c = Canvas::new(1280, 768);
            app.frame(&mut c, app.state.as_ref().unwrap());
            c.placements.instances.get(&index).map(|v| v[0].stage)
        };
        assert_eq!(stage(&app), Some(Stage::Preview));
        app.placing = None;
        app.queue(&[Command::Construct { unit, at, building }])?;
        app.submit()?;
        assert!(matches!(stage(&app), Some(Stage::Constructing(_))));
        for _ in (TICKS_PER_TURN..usize::from(ticks)).step_by(TICKS_PER_TURN) {
            app.submit()?;
        }
        app.show_frame(TICKS_PER_TURN);
        assert_eq!(stage(&app), Some(Stage::Complete));
        app.key(KeyCode::F10)?;
        assert_eq!(stage(&app), None);
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_split_fleets_keep_their_launch_models_after_switch_and_restore() -> Result<()> {
        use moon2510::{
            research::{Mode, Queue},
            session::TICKS_PER_TURN,
            turns::{Host, MachineId, OrderNo, OrderSource},
        };

        let dir = std::env::var("MOON_WD")?;
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("Every Army")?;
        let params = data.parameters()?;
        let queue = Queue::new(2, Mode::Skirmish)?;
        let choice = params
            .ground_designs(&queue)?
            .filter(|d| !params.is_builder_default(d).unwrap())
            .min_by_key(|d| d.price())
            .expect("alternative ED vehicle");
        let mut game = skirmish::installed_builders(land, &mission, &params, 2, 12)?
            .with_builder_design_slots(&params, choice.ids, 0b01)?
            .with_fog()?;
        assert_eq!(game.world().factory_slots(), 0b01);
        let initial = Models::builders(&data, &game)?;
        let owners = [Player(0), Player(1)];
        let mut host = Host::new(2)?;
        let mut sources = owners.map(|p| OrderSource::new(MachineId(p.0), OrderNo(0)).unwrap());
        for building in [Building::PowerPlant, Building::Factory] {
            let w = game.world();
            for (owner, source) in owners.into_iter().zip(&mut sources) {
                let unit = w
                    .units()
                    .find(|u| u.player() == owner && u.is_builder())
                    .unwrap()
                    .id();
                let at = crate::terminal::build_sites(w, unit, building)[0];
                host.submit(source.issue(Command::Construct { unit, building, at })?)?;
            }
            for _ in (0..w.construction_ticks(building).unwrap()).step_by(TICKS_PER_TURN) {
                game.advance(host.seal()?)?;
            }
        }
        let factories = owners.map(|owner| {
            game.world()
                .units()
                .find(|u| u.player() == owner && u.is_factory())
                .unwrap()
                .id()
        });
        let mut launch = |game: &mut Session, switch: bool| -> Result<()> {
            for ((owner, unit), source) in owners.into_iter().zip(factories).zip(&mut sources) {
                if switch {
                    host.submit(source.issue(Command::FactoryDesign {
                        unit,
                        alternate: owner == Player(1),
                    })?)?;
                }
                host.submit(source.issue(Command::Produce { unit })?)?;
            }
            let ticks = factories
                .map(|unit| game.world().vehicle_ticks(unit))
                .into_iter()
                .max()
                .unwrap();
            for _ in (0..ticks).step_by(TICKS_PER_TURN) {
                game.advance(host.seal()?)?;
            }
            Ok(())
        };
        launch(&mut game, false)?;
        let first = game.world().clone();
        launch(&mut game, true)?;
        let saved = game.save();
        let restored = Session::restore(game.world().land().clone(), &saved)?;
        let loaded = Models::builders(&data, &restored)?;

        // Both catalogs must draw either side of the line change. P0 opens
        // on the alternate chassis while P1 opens on the original one.
        let mut distinct = std::collections::BTreeSet::new();
        for owner in owners {
            let alternate = owner == Player(0);
            let designs = [Kind::Vehicle, Kind::AlternateVehicle].map(|kind| {
                let key = Product::Skirmish(owner, kind);
                let index = initial
                    .products
                    .iter()
                    .find(|(p, _)| *p == key)
                    .expect("both lines preloaded for each owner")
                    .1;
                assert!(distinct.insert(index));
                assert!(initial.meshes[index].vertices == loaded.meshes[index].vertices);
                index
            });
            for (w, count) in [(&first, 1), (game.world(), 2), (restored.world(), 2)] {
                assert!(w.fog_enabled());
                assert_eq!(w.factory_slots(), 0b01);
                assert_eq!(
                    w.factory_choice(owner),
                    Some(if count == 1 { alternate } else { !alternate })
                );
                let fleet: Vec<_> = w
                    .visible_units(owner)
                    .filter(|u| u.player() == owner && Kind::for_unit(u) == Kind::Vehicle)
                    .collect();
                assert_eq!(fleet.len(), count);
                for (tank, selected) in fleet.into_iter().zip([alternate, !alternate]) {
                    let index = designs[usize::from(selected)];
                    for models in [&initial, &loaded] {
                        assert_eq!(models.visible_index(tank, w, owner), Some(index));
                    }
                }
            }
        }
        assert_eq!(restored.save(), saved);
        Ok(())
    }

    #[test]
    fn split_catalog_fits_all_sixteen_owners_including_last_tower() -> Result<()> {
        let game = skirmish::start_match(Land::flat(64, 64)?, 16, None, 12)?;
        let designs = [
            (Kind::Constructor, design(ED_BUILDER, None)),
            (Kind::Vehicle, design("tank", None)),
            (Kind::AlternateVehicle, design("alternate", None)),
            (Kind::Carrier, design("carrier", None)),
            (Kind::Structure(Building::PowerPlant), design("plant", None)),
            (Kind::Structure(Building::Factory), design("factory", None)),
            (Kind::Structure(Building::Base), design("base", None)),
            (Kind::Structure(Building::Mine), design("mine", None)),
            (
                Kind::Structure(Building::Refinery),
                design("refinery", None),
            ),
            (Kind::Structure(Building::Tower), design("tower", None)),
        ];
        let models = catalog(&game, &designs);
        assert_eq!(models.meshes.len(), 16 * designs.len());
        for owner in game.world().players() {
            for (i, (kind, _)) in designs.iter().enumerate() {
                if let Kind::Structure(building) = *kind {
                    assert_eq!(
                        models.preview_index(owner, building),
                        Some(i * 16 + usize::from(owner.0))
                    );
                }
            }
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_split_sixteen_keeps_high_slot_labels_and_art_on_restore() -> Result<()> {
        use crate::display::scene;
        use moon2510::research::{Mode, Queue};

        let dir = std::env::var("MOON_WD")?;
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("marenectaris")?;
        let params = data.parameters()?;
        let queue = Queue::new(2, Mode::Skirmish)?;
        let choice = params.ground_design(&queue, "EDUOH1", "EDWCH1")?;
        let default = params.ed_vehicle_design(false)?;
        let game = skirmish::installed_builders(land, &mission, &params, 16, 2510)?
            .with_builder_design_slots(&params, choice.ids, 0x8001)?
            .with_fog()?;
        let saved = game.save();
        let mut state = client().state.unwrap();
        state.game = Session::restore(game.world().land().clone(), &saved)?;
        let models = Models::builders(&data, &state.game)?;
        let mut app = client();
        app.factory_keys = scene::factory_keys(&data, &state).unwrap();
        let mut distinct = std::collections::BTreeSet::new();
        for owner in state.game.world().players() {
            state.player = owner;
            let (hull, gun) = if matches!(owner.0, 0 | 15) {
                (choice.hull, choice.weapon)
            } else {
                default
            };
            assert_eq!(
                app.factory_label(&state).unwrap(),
                format!("{hull} + {gun}")
            );
            for kind in [Kind::Vehicle, Kind::AlternateVehicle] {
                let key = Product::Skirmish(owner, kind);
                let index = models.products.iter().find(|(p, _)| *p == key).unwrap().1;
                assert!(distinct.insert(index));
            }
            for building in [Building::Factory, Building::Tower] {
                assert!(distinct.insert(models.preview_index(owner, building).unwrap()));
            }
        }
        assert_eq!(state.game.save(), saved);
        Ok(())
    }

    #[test]
    fn slots_resolve_shared_designs_by_owner_and_kind_even_with_reused_ids() -> Result<()> {
        let game = skirmish::builders(4, 12)?.with_teams(&[0, 1, 0, 1])?;
        let designs = [
            (Kind::Constructor, design(ED_BUILDER, None)),
            (Kind::Vehicle, design("tank", Some("gun"))),
            (Kind::Structure(Building::Factory), design("factory", None)),
        ];
        let mut loaded = Vec::new();
        let models = Models::catalog(
            Vec::new(),
            products(&game, &designs),
            |appearance, owner| {
                if owner == Player(2) && appearance.hull == "factory" {
                    return Err("missing texture".into());
                }
                loaded.push((owner, appearance.hull.clone()));
                Ok(Model {
                    vertices: Vec::new(),
                    bounds: [0.; 4],
                    muzzles: Vec::new(),
                    damage: Default::default(),
                    batches: Vec::new(),
                })
            },
            |_, _| None,
        );
        assert!(models.initial.is_empty());
        for constructor in game.world().units() {
            let index = models.resolve(constructor, game.world()).unwrap();
            assert_eq!(loaded[index], (constructor.player(), ED_BUILDER.to_owned()));
        }
        let mut w = World::new(Land::flat(16, 16)?, 12);
        for owner in game.world().players() {
            let x = u16::from(owner.0);
            let factory = w.spawn_factory(owner, Pos { x, y: 0 })?;
            let vehicle = w.spawn(owner, Pos { x, y: 1 })?;
            let tank = models.index(w.unit(vehicle).unwrap()).unwrap();
            assert_eq!(loaded[tank], (owner, "tank".to_owned()));
            let mesh = models.index(w.unit(factory).unwrap());
            if owner == Player(2) {
                assert_eq!(mesh, None);
            } else {
                assert_eq!(loaded[mesh.unwrap()], (owner, "factory".to_owned()));
            }
        }
        Ok(())
    }
}
