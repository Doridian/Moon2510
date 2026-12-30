//! Skirmish art follows the owner and unit type. No unit comes from the
//! source mission's roster, even when loading a late checkpoint.
use super::{
    Appearance, Archive, Artwork, Building, ED_BUILDER, Models, Parameters, Player, Product,
    Result, Session, Unit, design, ed_product,
};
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

impl Models {
    /// Stock skirmishes have synthetic rules. Borrow the same two ED
    /// designs for every player, preserving the stock combat profile.
    pub fn stock(data: &Archive, game: &Session) -> Result<Self> {
        let world = game.world();
        if !world.stock_skirmish() {
            return Err("expected a standard skirmish".into());
        }
        let params = data.parameters()?;
        let shared = [
            (Kind::Vehicle, ed_product(&params, world)?),
            (
                Kind::Structure(Building::Factory),
                design(params.ed_building_design(Building::Factory)?, None),
            ),
        ];
        Self::load_catalog(
            data,
            params,
            Vec::new(),
            products(game, &shared),
            &Artwork::discover(),
        )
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
