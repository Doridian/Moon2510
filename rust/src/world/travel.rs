//! Vehicle::set_time uses the terrain under the mover when a step starts.
//! Raw straight times are in ticks. Diagonals use the native factor 11/8.
use super::{Layer, Order, Pos, Unit, World};
use crate::land::WaterDepth;

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub(crate) enum Travel {
    Instant,
    Vehicle {
        straight: u16,
    },
    Amphibious {
        straight: u16,
        shallow: u16,
        deep: u16,
    },
}

/// Vehicles with the same reachable terrain share a formation. Speeds
/// need not match. Keep dry-only groups first when assigning destinations.
#[derive(Clone, Copy, Debug, PartialEq, Eq, PartialOrd, Ord)]
pub(crate) enum Domain {
    Ground,
    Water { shallow: bool, deep: bool },
    Tunnel,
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
    pub(crate) fn valid(self) -> bool {
        let valid = |n: u16| u32::from(n) * 11 / 8 <= u32::from(u16::MAX);
        match self {
            Self::Instant => true,
            Self::Vehicle { straight } => straight != 0 && valid(straight),
            Self::Amphibious {
                straight,
                shallow,
                deep,
            } => {
                straight != 0
                    && (shallow != 0 || deep != 0)
                    && [straight, shallow, deep].into_iter().all(valid)
            }
        }
    }
}

fn diagonal(straight: u16) -> u16 {
    (u32::from(straight) * 11 / 8) as u16
}

impl Unit {
    pub(crate) fn domain(&self) -> Domain {
        match (self.layer, self.combat.travel) {
            (Layer::Tunnel, _) => Domain::Tunnel,
            (_, Travel::Amphibious { shallow, deep, .. }) => Domain::Water {
                shallow: shallow != 0,
                deep: deep != 0,
            },
            _ => Domain::Ground,
        }
    }

    /// Elapsed ticks toward the next step. The destination is re-evaluated
    /// against current occupancy before the vehicle actually moves.
    pub fn travel_progress(&self) -> u16 {
        self.travel_progress
    }

    /// Straight time on normal ground. See World::step_ticks for this tile.
    pub fn travel_ticks(&self) -> u16 {
        match self.combat.travel {
            Travel::Instant => 1,
            Travel::Vehicle { straight } | Travel::Amphibious { straight, .. } => straight,
        }
    }

    pub fn diagonal_ticks(&self) -> u16 {
        diagonal(self.travel_ticks())
    }

    pub(super) fn valid_travel(&self, world: &World) -> bool {
        self.combat.travel.valid()
            && (self.combat.travel == Travel::Instant || self.building().is_none())
            && (self.travel_progress == 0
                || self.order() != Order::Idle
                    && self.travel_progress < world.diagonal_ticks(self)
                    && u64::from(self.travel_progress) <= world.tick)
    }
}

impl World {
    pub(super) fn traversable(&self, domain: Domain, at: Pos) -> bool {
        if self.standable_on(domain.layer(), at) {
            return true;
        }
        let Domain::Water { shallow, deep } = domain else {
            return false;
        };
        match self.land.water_depth(at.x, at.y) {
            Some(WaterDepth::Shallow) => shallow,
            Some(WaterDepth::Deep) => deep,
            None => false,
        }
    }

    /// Static terrain only. Structures, moving traffic and fog are separate.
    pub fn can_stand(&self, unit: &Unit, at: Pos) -> bool {
        self.traversable(unit.domain(), at)
    }

    pub fn step_ticks(&self, unit: &Unit) -> u16 {
        if unit.layer == Layer::Surface
            && let Travel::Amphibious { shallow, deep, .. } = unit.combat.travel
            && let Some(depth) = self.land.water_depth(unit.pos.x, unit.pos.y)
        {
            match depth {
                WaterDepth::Shallow => shallow,
                WaterDepth::Deep => deep,
            }
        } else {
            unit.travel_ticks()
        }
    }

    pub fn diagonal_ticks(&self, unit: &Unit) -> u16 {
        diagonal(self.step_ticks(unit))
    }
}
