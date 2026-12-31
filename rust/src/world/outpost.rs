//! Occupied tiles and friendly or hostile building masks. A builder remains
//! a one-tile unit while reserving its separate construction site.
use super::{Error, Player, Pos, Role, Scenario, Unit, UnitId, WeaponRange, World};
use crate::mesh::Footprint;

impl Role {
    fn footprint(&self) -> Footprint {
        match self {
            Role::Outpost { footprint, .. }
            | Role::Building(_, footprint)
            | Role::Producer(_, _, footprint) => *footprint,
            Role::Lc(site, _) => site.footprint,
            Role::Grid(site, _) => site.footprint,
            _ => Footprint::SINGLE,
        }
    }
}

impl Unit {
    pub fn is_dormant(&self) -> bool {
        matches!(self.role, Role::Outpost { dormant: true, .. })
    }

    pub fn is_outpost(&self) -> bool {
        matches!(
            self.role,
            Role::Outpost { .. } | Role::Lc(..) | Role::Grid(..)
        )
    }

    pub fn footprint(&self) -> Footprint {
        self.role.footprint()
    }

    pub fn tiles(&self) -> impl Iterator<Item = Pos> {
        self.footprint().tiles(self.pos)
    }

    pub fn occupies(&self, at: Pos) -> bool {
        self.footprint().contains(self.pos, at)
    }

    /// The impact tile is the nearest occupied tile in the weapon metric.
    /// Equal distances are resolved in row-major order.
    pub fn closest_tile(&self, from: Pos) -> Pos {
        if self.footprint() == Footprint::SINGLE {
            return self.pos;
        }
        self.tiles()
            .min_by_key(|&p| (WeaponRange::half_distance(from, p), p.y, p.x))
            .expect("an installed footprint always contains the anchor")
    }

    pub fn construction_tiles(&self) -> impl Iterator<Item = Pos> {
        let site = match self.role {
            Role::Builder { site, .. } => site,
            _ => None,
        };
        site.into_iter()
            .flat_map(|(_, at, _, shape)| shape.tiles(at))
    }

    pub fn reserved_tiles(&self) -> impl Iterator<Item = Pos> {
        self.tiles().chain(self.construction_tiles())
    }

    pub(super) fn reaches_target_from(&self, from: Pos, target: &Unit) -> bool {
        // Reject distant search nodes before examining any part of the 4x4
        // mask. A corner anchor is at most three steps from any other tile.
        if from.distance(target.pos) > self.range_against(target).tiles() + 3 {
            return false;
        }
        self.range_against(target)
            .includes(from, target.closest_tile(from))
    }
}

impl World {
    pub(crate) fn outpost(
        &mut self,
        at: Pos,
        dormant: bool,
        footprint: Footprint,
    ) -> Result<UnitId, Error> {
        self.hostile_outpost(Player(0), at, dormant, footprint)
    }

    pub(crate) fn hostile_outpost(
        &mut self,
        owner: Player,
        at: Pos,
        dormant: bool,
        footprint: Footprint,
    ) -> Result<UnitId, Error> {
        if self.tick != 0 || self.scenario != Scenario::Skirmish || self.recipe.is_some() {
            return Err(Error::InvalidProfile);
        }
        let id = self.place(owner, at, Role::Outpost { dormant, footprint })?;
        self.refresh_vision();
        Ok(id)
    }

    pub(super) fn check_placement(
        &self,
        at: Pos,
        role: &Role,
        domain: super::Domain,
    ) -> Result<(), Error> {
        let shape = role.footprint();
        // The anchor must be traversable. A coastal platform may extend over water.
        if !self.traversable(domain, at)
            || !shape.fits(
                at,
                self.land.width(),
                self.land.height(),
                self.land.border(),
            )
            || matches!(role, Role::Building(..) | Role::Producer(..))
                && !shape.tiles(at).all(|p| {
                    self.standable(p)
                        && self.land.bridge(p.x, p.y).is_none()
                        && !self.gates.contains(&p)
                })
        {
            return Err(Error::Blocked);
        }
        if self
            .shaft_site()
            .is_some_and(|tile| shape.contains(at, tile))
            || self
                .units()
                .filter(|u| u.layer == super::Layer::Surface && !u.airborne())
                .flat_map(Unit::reserved_tiles)
                .any(|tile| shape.contains(at, tile))
        {
            return Err(Error::Occupied);
        }
        Ok(())
    }

    /// Sight of a reserved cell is independent of sight of its builder.
    /// The other cells, the builder and its progress can all remain hidden.
    pub fn visible_construction_tiles<'a>(
        &'a self,
        viewer: Player,
        unit: &'a Unit,
    ) -> impl Iterator<Item = Pos> + 'a {
        unit.construction_tiles()
            .filter(move |&at| unit.player == viewer || self.visible_on(viewer, unit.layer, at))
    }

    // Check the finished footprint and the unfinished site independently.
    // Callers pass every unit on the relevant movement plane.
    pub(crate) fn known_reservations<'a>(
        &'a self,
        viewer: Player,
        unit: &'a Unit,
    ) -> impl Iterator<Item = Pos> + 'a {
        self.visible_unit(viewer, unit)
            .then_some(unit)
            .into_iter()
            .flat_map(Unit::tiles)
            .chain(self.visible_construction_tiles(viewer, unit))
    }

    /// A sighting of any occupied tile reveals the entire structure.
    pub fn visible_unit(&self, viewer: Player, unit: &Unit) -> bool {
        // LC3 marks fixed emplacements on the map. Scouting those cells
        // never grants continued sight of the vehicles passing through.
        let known = self.lc3() && viewer == Player(1) && unit.building().is_some();
        unit.player == viewer
            || unit.tiles().any(|tile| {
                self.visible_on(viewer, unit.layer, tile) || known && self.explored(viewer, tile)
            })
    }

    pub fn unit_at(&self, at: Pos) -> Option<&Unit> {
        self.unit_at_on(super::Layer::Surface, at)
    }

    pub fn visible_unit_at(&self, viewer: Player, at: Pos) -> Option<&Unit> {
        self.unit_at(at).filter(|u| self.visible_unit(viewer, u))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{land::Land, world::Command};

    fn corner() -> Footprint {
        Footprint::decode(0xc800).unwrap()
    }

    #[test]
    fn placement_checks_all_tiles_but_allows_taking_the_missing_corner() {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 7);
        assert_eq!(
            w.outpost(Pos { x: 15, y: 1 }, false, corner()),
            Err(Error::Blocked)
        );
        let origin = Pos { x: 5, y: 5 };
        let id = w.outpost(origin, false, corner()).unwrap();
        let wing = Pos { x: 6, y: 5 };
        let hole = Pos { x: 6, y: 6 };
        assert_eq!(w.unit_at(wing).unwrap().id(), id);
        assert_eq!(w.spawn(Player(1), wing), Err(Error::Occupied));
        assert!(!w.arrival_tiles(wing).contains(&wing));
        assert!(w.arrival_tiles(wing).contains(&hole));
        assert_eq!(
            w.outpost(Pos { x: 6, y: 4 }, false, corner()),
            Err(Error::Occupied)
        );
        let missing = w.spawn(Player(1), hole).unwrap();
        assert_eq!(w.unit_at(hole).unwrap().id(), missing);
        assert_eq!(w.unit(id).unwrap().closest_tile(hole), wing);
    }

    #[test]
    fn attack_stops_at_weapon_reach_of_a_visible_wing() {
        let mut w = World::new(Land::flat(32, 16).unwrap(), 7);
        // The east wing is one sight cell closer than the anchor.
        let anchor = Pos { x: 11, y: 6 };
        let wing = Pos { x: 12, y: 6 };
        let target = w.outpost(anchor, false, corner()).unwrap();
        let unit = w.spawn(Player(1), Pos { x: 20, y: 6 }).unwrap();
        w.enable_fog().unwrap();
        assert!(!w.visible(Player(1), anchor));
        assert!(w.visible(Player(1), wing));
        assert_eq!(w.visible_unit_at(Player(1), anchor).unwrap().id(), target);
        w.issue(Player(1), Command::Attack { unit, target })
            .unwrap();
        for _ in 0..8 {
            w.step().unwrap();
            if let Some(&(from, to)) = w.shots().first() {
                let shooter = w.unit(unit).unwrap();
                assert_eq!(to, wing);
                assert!(shooter.reaches_from(from, wing));
                assert!(!shooter.reaches_from(from, anchor));
                return;
            }
        }
        panic!("unit failed to approach a visible outpost");
    }

    #[test]
    fn movement_routes_around_the_whole_footprint() {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 7);
        let target = w.outpost(Pos { x: 6, y: 6 }, false, corner()).unwrap();
        let unit = w.spawn(Player(1), Pos { x: 2, y: 7 }).unwrap();
        let to = Pos { x: 11, y: 7 };
        w.issue(Player(1), Command::Move { unit, to }).unwrap();
        for _ in 0..16 {
            w.step().unwrap();
            assert!(
                !w.unit(target)
                    .unwrap()
                    .occupies(w.unit(unit).unwrap().pos())
            );
        }
        assert_eq!(w.unit(unit).unwrap().pos(), to);
    }

    #[test]
    fn shore_platform_can_extend_over_water_but_needs_a_dry_anchor() {
        let mut w = World::new(Land::arena(), 7);
        let dry = Pos { x: 9, y: 3 };
        let water = Pos { x: 10, y: 3 };
        assert_eq!(w.outpost(water, false, corner()), Err(Error::Blocked));
        let id = w.outpost(dry, false, corner()).unwrap();
        assert_eq!(w.unit_at(water).unwrap().id(), id);
    }
}
