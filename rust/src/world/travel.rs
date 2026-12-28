//! Travel profiles use the ordinary straight-line ground speed from the
//! vehicle table. A synthetic game retains one step per tick in all directions.
use super::{Order, Unit};

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub(crate) enum Travel {
    Instant,
    Vehicle { straight: u16 },
}

impl Travel {
    pub(crate) fn valid(self) -> bool {
        match self {
            Self::Instant => true,
            Self::Vehicle { straight } => {
                straight != 0 && u32::from(straight) * 11 / 8 <= u32::from(u16::MAX)
            }
        }
    }
}

impl Unit {
    /// Elapsed ticks toward the next step. The destination is re-evaluated
    /// against current occupancy before the vehicle actually moves.
    pub fn travel_progress(&self) -> u16 {
        self.travel_progress
    }

    pub fn travel_ticks(&self) -> u16 {
        match self.combat.travel {
            Travel::Instant => 1,
            Travel::Vehicle { straight } => straight,
        }
    }

    /// The native straight path factors are 8 and 11, with integer
    /// truncation in Vehicle::set_time (src/vehiclenext.cpp).
    pub fn diagonal_ticks(&self) -> u16 {
        (u32::from(self.travel_ticks()) * 11 / 8) as u16
    }

    pub(super) fn valid_travel(&self, tick: u64) -> bool {
        self.combat.travel.valid()
            && (self.combat.travel == Travel::Instant || self.building().is_none())
            && (self.travel_progress == 0
                || self.order() != Order::Idle
                    && self.travel_progress < self.diagonal_ticks()
                    && u64::from(self.travel_progress) <= tick)
    }
}
