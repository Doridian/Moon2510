//! Skirmish art follows the owner and unit type. No unit comes from the
//! source mission's roster, even when loading a late checkpoint.
use super::{
    Appearance, Archive, Artwork, Building, ED_BUILDER, Models, Parameters, Player, Product,
    Result, Session, UCS_FACTORY, Unit, design, ed_product, lc_product, ucs_product,
};
use moon2510::mission::Start;
use moon2510::world::World;

#[derive(Clone, Copy, Eq, PartialEq)]
pub(super) enum Kind {
    Constructor,
    Structure(Building),
    Carrier,
    Vehicle,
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
            let (vehicle, factory) = match StockArt::for_owner(starts, owner) {
                StockArt::Ucs => {
                    let (hull, gun) = ucs_product(&params, world)?;
                    (design(hull, Some(gun)), UCS_FACTORY)
                }
                StockArt::Ed => (
                    ed_product(&params, world)?,
                    params.ed_building_design(Building::Factory)?,
                ),
                StockArt::Lc => {
                    let (hull, gun) = lc_product(&params, world)?;
                    // BUILDING_FACTORY_LC in src/buildingkind.h.
                    (design(hull, Some(gun)), "LCBBF")
                }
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

    // Keep the HUD and the catalog on the same saved design. In a mixed
    // game a slot without an override uses the installed ED default.
    pub(in crate::display) fn builder_vehicle(
        params: &Parameters,
        world: &World,
        owner: Player,
    ) -> std::io::Result<Appearance> {
        let (hull, gun) = match world.factory_design_for(owner) {
            Some(ids) => params.ground_names(ids)?,
            None => params.ed_vehicle_design(false)?,
        };
        Ok(design(hull, Some(gun)))
    }

    pub fn builders(data: &Archive, game: &Session) -> Result<Self> {
        let world = game.world();
        if !world.builder_skirmish() || world.factory_race() != Some(2) {
            return Err("expected an installed builder skirmish".into());
        }
        let params = data.parameters()?;
        let mut catalog = products(game, &[(Kind::Constructor, design(ED_BUILDER, None))]);
        for owner in world.players() {
            catalog.push((
                Product::Skirmish(owner, Kind::Vehicle),
                Self::builder_vehicle(&params, world, owner)?,
            ));
        }
        let (hull, arm) = params.ed_vehicle_design(true)?;
        let mut shared = vec![(Kind::Carrier, design(hull, Some(arm)))];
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
        catalog.extend(products(game, &shared));
        Self::load_catalog(data, params, Vec::new(), catalog, &Artwork::discover())
    }
}

#[cfg(test)]
mod tests {
    use super::super::Model;
    use super::*;
    use moon2510::{land::Land, skirmish, world::Pos};

    #[test]
    fn tactical_toggle_keeps_orders_selection_and_uploaded_catalog() -> Result<()> {
        use crate::display::{App, Canvas, KeyCode, tests::client};
        use moon2510::world::Command;
        use std::sync::Arc;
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
        let models = Arc::new(Models::catalog(
            Vec::new(),
            products(&state.game, &designs),
            |_, _| {
                Ok(Model {
                    vertices: Vec::new(),
                    bounds: [0., 0., 0., 1.],
                    muzzles: Vec::new(),
                    batches: Vec::new(),
                })
            },
            |_, _| None,
        ));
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
