//! Vehicle::set_time uses the terrain under the mover when a step starts.
//! Raw straight times are in ticks. Diagonals use the native factor 11/8.
use super::{Layer, Order, Pos, Unit, World};
use crate::land::WaterDepth;

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub(crate) enum Travel {
    Instant,
    Vehicle {
        straight: u16,
        rough: u16,
        // Optional PAR overrides. Zero retains normal deck or anchor timing.
        paved: u16,
        shore: u16,
    },
    Ship {
        shallow: u16,
        deep: u16,
    },
    Amphibious {
        straight: u16,
        rough: u16,
        // Optional PAR overrides. Zero retains normal deck or anchor timing.
        paved: u16,
        shore: u16,
        shallow: u16,
        deep: u16,
    },
}

/// Vehicles with the same reachable terrain share a formation. Speeds
/// need not match. Assign land-only and water-only groups before hovercraft.
#[derive(Clone, Copy, Debug, PartialEq, Eq, PartialOrd, Ord)]
pub(crate) enum Domain {
    Ground,
    Ship { shallow: bool, deep: bool },
    Water { shallow: bool, deep: bool },
    Tunnel,
    Air,
}

impl Domain {
    pub(crate) fn layer(self) -> Layer {
        if self == Self::Tunnel {
            Layer::Tunnel
        } else {
            Layer::Surface
        }
    }
}

impl Travel {
    /// Constant land timing for synthetic units and aircraft.
    pub(crate) const fn vehicle(straight: u16) -> Self {
        Self::Vehicle {
            straight,
            rough: straight,
            paved: 0,
            shore: 0,
        }
    }

    pub(crate) fn domain(self, layer: Layer) -> Domain {
        match (layer, self) {
            (_, Self::Ship { shallow, deep }) => Domain::Ship {
                shallow: shallow != 0,
                deep: deep != 0,
            },
            (Layer::Tunnel, _) => Domain::Tunnel,
            (_, Self::Amphibious { shallow, deep, .. }) => Domain::Water {
                shallow: shallow != 0,
                deep: deep != 0,
            },
            _ => Domain::Ground,
        }
    }

    pub(crate) fn valid(self) -> bool {
        let valid = |n: u16| u32::from(n) * 11 / 8 <= u32::from(u16::MAX);
        match self {
            Self::Instant => true,
            Self::Vehicle {
                straight,
                rough,
                paved,
                shore,
            } => {
                straight != 0
                    && rough != 0
                    && [straight, rough, paved, shore].into_iter().all(valid)
            }
            Self::Ship { shallow, deep } => {
                (shallow != 0 || deep != 0) && valid(shallow) && valid(deep)
            }
            Self::Amphibious {
                straight,
                rough,
                paved,
                shore,
                shallow,
                deep,
            } => {
                straight != 0
                    && rough != 0
                    && (shallow != 0 || deep != 0)
                    && [straight, rough, paved, shore, shallow, deep]
                        .into_iter()
                        .all(valid)
            }
        }
    }
}

pub(super) fn diagonal(straight: u16) -> u16 {
    (u32::from(straight) * 11 / 8) as u16
}

impl Unit {
    pub fn is_ship(&self) -> bool {
        matches!(self.combat.travel, Travel::Ship { .. })
    }

    pub(crate) fn domain(&self) -> Domain {
        if self.is_aircraft() {
            Domain::Air
        } else {
            self.combat.travel.domain(self.layer)
        }
    }

    /// Elapsed ticks toward the next step. The destination is re-evaluated
    /// against current occupancy before the vehicle actually moves.
    pub fn travel_progress(&self) -> u16 {
        self.travel_progress
    }

    /// Straight time on normal ground or the first supported ship depth.
    /// See World::step_ticks for the actual tile.
    pub fn travel_ticks(&self) -> u16 {
        match self.combat.travel {
            Travel::Instant => 1,
            Travel::Ship { shallow: 0, deep } => deep,
            Travel::Ship { shallow, .. } => shallow,
            Travel::Vehicle { straight, .. } | Travel::Amphibious { straight, .. } => straight,
        }
    }

    pub fn diagonal_ticks(&self) -> u16 {
        diagonal(self.travel_ticks())
    }

    /// A disabled water depth never adds a second cost to a route.
    pub(super) fn variable_travel(&self) -> bool {
        if self.layer != Layer::Surface || self.is_aircraft() {
            return false;
        }
        let base = self.travel_ticks();
        let differs = |ticks| ticks != 0 && ticks != base;
        match self.combat.travel {
            Travel::Instant => false,
            Travel::Vehicle {
                rough,
                paved,
                shore,
                ..
            } => [rough, paved, shore].into_iter().any(differs),
            Travel::Ship { deep, .. } => differs(deep),
            Travel::Amphibious {
                rough,
                paved,
                shore,
                shallow,
                deep,
                ..
            } => [rough, paved, shore, shallow, deep]
                .into_iter()
                .any(differs),
        }
    }

    pub(super) fn valid_travel(&self, world: &World) -> bool {
        self.combat.travel.valid()
            && self.domain().layer() == self.layer
            && (self.combat.travel == Travel::Instant || self.building().is_none())
            && (self.travel_progress == 0
                || self.order() != Order::Idle
                    && self.travel_progress < world.diagonal_ticks(self)
                    && u64::from(self.travel_progress) <= world.tick)
    }
}

impl World {
    fn travel_depth(&self, domain: Domain, at: Pos) -> Option<WaterDepth> {
        match domain {
            Domain::Ship { .. } => self.land.ship_depth(at.x, at.y),
            Domain::Water { .. } => self.land.water_depth(at.x, at.y),
            Domain::Ground | Domain::Tunnel | Domain::Air => None,
        }
    }

    pub(super) fn traversable(&self, domain: Domain, at: Pos) -> bool {
        let (shallow, deep) = match domain {
            Domain::Air => {
                let b = self.land.border();
                return (b..self.land.width() - b).contains(&at.x)
                    && (b..self.land.height() - b).contains(&at.y);
            }
            Domain::Ground | Domain::Tunnel => return self.standable_on(domain.layer(), at),
            Domain::Water { .. } if self.standable(at) => return true,
            Domain::Water { shallow, deep } | Domain::Ship { shallow, deep } => (shallow, deep),
        };
        match self.travel_depth(domain, at) {
            Some(WaterDepth::Shallow) => shallow,
            Some(WaterDepth::Deep) => deep,
            None => false,
        }
    }

    /// Static terrain only. Structures, moving traffic and fog are separate.
    pub fn can_stand(&self, unit: &Unit, at: Pos) -> bool {
        let domain = unit.domain();
        domain.layer() == unit.layer && self.traversable(domain, at)
    }

    pub fn step_ticks(&self, unit: &Unit) -> u16 {
        self.step_ticks_at(unit, unit.pos)
    }

    /// Straight time to leave a traversable source cell along a candidate route.
    pub(super) fn step_ticks_at(&self, unit: &Unit, at: Pos) -> u16 {
        if unit.layer != Layer::Surface || unit.is_aircraft() {
            return unit.travel_ticks();
        }
        let travel = unit.combat.travel;
        // Built bridge decks take precedence over the underlying water.
        // Shores with a wet anchor use the shore slot before the hover
        // depth check. The set of traversable cells stays unchanged.
        if self.enforces_relief()
            && let Travel::Vehicle { paved, shore, .. } | Travel::Amphibious { paved, shore, .. } =
                travel
            && (paved != 0 || shore != 0)
        {
            if self.land.bridge(at.x, at.y).is_some() {
                return if paved == 0 {
                    unit.travel_ticks()
                } else {
                    paved
                };
            }
            if shore != 0
                && !self.land.is_lava()
                && matches!(self.land.wet_corners(at.x, at.y), Some(1..=3))
            {
                return shore;
            }
        }
        if let Travel::Amphibious { shallow, deep, .. } | Travel::Ship { shallow, deep } = travel
            && let Some(depth) = self.travel_depth(unit.domain(), at)
        {
            return match depth {
                WaterDepth::Shallow => shallow,
                WaterDepth::Deep => deep,
            };
        }
        // Timing belongs to the cell being left, including while the
        // destination changes. A uniform profile needs no corner lookup.
        match travel {
            Travel::Vehicle {
                straight, rough, ..
            }
            | Travel::Amphibious {
                straight, rough, ..
            } if straight != rough
                && self.enforces_relief()
                && (self.land.slope(at.x, at.y) || self.land.rough_ground(at.x, at.y)) =>
            {
                rough
            }
            _ => unit.travel_ticks(),
        }
    }

    pub fn diagonal_ticks(&self, unit: &Unit) -> u16 {
        diagonal(self.step_ticks(unit))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{
        land::Land,
        mission::Bridge,
        world::{Combat, Player},
    };

    #[test]
    fn route_costs_follow_the_candidate_source_without_moving_the_unit() {
        let mut w = World::new(Land::arena(), 12);
        let start = Pos { x: 16, y: 2 };
        let rough = Pos { x: 15, y: 3 };
        let shallow = Pos { x: 9, y: 4 };
        let deep = Pos { x: 10, y: 4 };
        let id = w.spawn(Player(0), start).unwrap();
        let mut mover = w.unit(id).unwrap().clone();
        assert!(!mover.variable_travel());
        mover.combat.travel = Travel::Amphibious {
            straight: 6,
            rough: 9,
            shallow: 8,
            deep: 13,
            paved: 0,
            shore: 0,
        };
        assert!(mover.variable_travel());
        assert_eq!(w.step_ticks_at(&mover, rough), 9);
        assert_eq!(w.step_ticks_at(&mover, shallow), 8);
        assert_eq!(w.step_ticks_at(&mover, deep), 13);
        assert_eq!(w.step_ticks(&mover), 6);
        // Campaign deployments retain their own land policy before and
        // after mission binding. Amphibious depth remains independent.
        let script = World::for_script(w.land().clone(), 12);
        assert_eq!(script.step_ticks_at(&mover, rough), 6);
        assert_eq!(script.step_ticks_at(&mover, shallow), 8);
        assert_eq!(script.step_ticks_at(&mover, deep), 13);
        mover.combat.travel = Travel::Vehicle {
            straight: 6,
            rough: 9,
            paved: 0,
            shore: 0,
        };
        assert!(mover.variable_travel());
        assert_eq!(script.step_ticks_at(&mover, rough), 6);
        mover.layer = Layer::Tunnel;
        assert!(!mover.variable_travel());
        assert_eq!(w.step_ticks_at(&mover, rough), 6);
        mover.layer = Layer::Surface;
        mover.flight = Some(crate::world::Flight::cruising());
        assert!(!mover.variable_travel());
        assert_eq!(w.step_ticks_at(&mover, rough), 6);
    }

    #[test]
    fn only_supported_depths_count_towards_route_cost_variation() {
        let mut w = World::new(Land::arena(), 12);
        let id = w.spawn(Player(0), Pos { x: 7, y: 4 }).unwrap();
        let mut mover = w.unit(id).unwrap().clone();
        for (shallow, deep) in [(0, 8), (8, 0), (8, 8), (8, 13), (13, 0)] {
            mover.combat.travel = Travel::Ship { shallow, deep };
            assert_eq!(mover.variable_travel(), (shallow, deep) == (8, 13));
            mover.combat.travel = Travel::Amphibious {
                straight: 8,
                rough: 8,
                shallow,
                deep,
                paved: 0,
                shore: 0,
            };
            assert_eq!(mover.variable_travel(), shallow == 13 || deep == 13);
        }
    }

    // At tick 15 a normal diagonal would already be complete.
    // The painted source requires 19 ticks.
    #[test]
    fn timed_movement_interchange_rough() {
        use crate::{
            interchange::mission_with_orders,
            session::Session,
            turns::{Host, MachineId, OrderSource},
            world::Command,
        };

        let mut w = World::new(Land::arena(), 12);
        let start = Pos { x: 15, y: 3 };
        let to = Pos { x: 16, y: 2 };
        let profile = Combat {
            travel: Travel::Vehicle {
                straight: 10,
                rough: 14,
                paved: 0,
                shore: 0,
            },
            ..Combat::STOCK
        };
        let unit = w.spawn_profile(Player(0), start, profile, 100).unwrap();
        w.spawn(Player(1), Pos { x: 2, y: 2 }).unwrap();
        let game = Session::new(w, 2).unwrap().with_fog().unwrap();
        mission_with_orders(game, "rough", 15, |game| {
            let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
            let world = game.world();
            let mover = world.unit(unit).unwrap();
            match world.tick() {
                0 => {
                    let mut player =
                        OrderSource::new(MachineId(0), game.next_sequences()[0]).unwrap();
                    let order = player.issue(Command::Move { unit, to }).unwrap();
                    assert!(host.submit(order).unwrap());
                }
                15 => {
                    assert_eq!(mover.pos(), start);
                    assert_eq!(mover.travel_progress(), 15);
                    assert_eq!(world.diagonal_ticks(mover), 19);
                }
                20 => {
                    assert_eq!(mover.pos(), to);
                    assert_eq!(world.step_ticks(mover), 10);
                    assert_eq!(mover.travel_progress(), 0);
                }
                _ => {}
            }
            host.seal().unwrap()
        });
    }

    #[test]
    fn ship_requires_surface_water_of_a_supported_depth() {
        let shallow = Pos { x: 9, y: 4 };
        let deep = Pos { x: 10, y: 4 };
        let shore = Pos { x: 8, y: 4 };
        let dry = Pos { x: 7, y: 4 };
        let profile = Combat {
            max_hp: 100,
            armor: 20,
            sight: 2,
            travel: Travel::Ship {
                shallow: 8,
                deep: 13,
            },
            weapon: None,
            max_temperature: 0,
            electronics: None,
            shield: None,
        };
        let land = Land::arena();
        let mut w = World::new(land.clone(), 12);
        for (shallow_ticks, deep_ticks) in [(8, 0), (0, 13), (8, 13)] {
            let travel = Travel::Ship {
                shallow: shallow_ticks,
                deep: deep_ticks,
            };
            let domain = travel.domain(Layer::Surface);
            assert_eq!(w.traversable(domain, shallow), shallow_ticks != 0);
            assert_eq!(w.traversable(domain, deep), deep_ticks != 0);
            assert!(!w.traversable(domain, shore));
            assert!(!w.traversable(domain, dry));
        }
        let id = w.spawn_profile(Player(0), shallow, profile, 100).unwrap();
        let other = w.spawn_profile(Player(1), deep, profile, 100).unwrap();
        let vessel = w.unit(id).unwrap();
        assert!(vessel.is_ship());
        assert_eq!(w.step_ticks(vessel), 8);
        assert_eq!(w.step_ticks(w.unit(other).unwrap()), 13);
        let save = w.snapshot();
        assert_eq!(
            World::restore(land.clone(), &save).unwrap().snapshot(),
            save
        );
        assert!(World::restore(land.clone().with_lava(true), &save).is_err());
        let bridge = Bridge {
            entry: "deck".into(),
            x: shallow.x,
            y: shallow.y,
            facing: 0,
            height: 0x800,
            kind: 0,
        };
        assert!(World::restore(land.with_bridges(&[bridge]), &save).is_err());
        w.units.get_mut(&id).unwrap().layer = Layer::Tunnel;
        let impossible = w.unit(id).unwrap();
        assert!(!w.can_stand(impossible, shallow));
        assert!(!impossible.valid_travel(&w));
    }
}
