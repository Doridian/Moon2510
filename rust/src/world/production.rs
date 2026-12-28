//! Factory queue from src/buildingorder.cpp and Building::make_units in
//! src/buildingticks.cpp. Our first recipe costs one up-front payment. There
//! is no second charge on completion, retry, or save/resume.
use super::{Error, Player, Pos, Role, Unit, UnitId, World, path::DIRECTIONS};

pub(super) const STARTING_CREDITS: u32 = 500;
pub(super) const QUEUE_LIMIT: u8 = 5;
pub(super) const PRICE: u32 = 100;
pub(super) const BUILD_TICKS: u8 = 20;

// Every entry makes the same vehicle. Only the head needs a countdown.
#[derive(Clone, Debug)]
pub(super) struct Production {
    pub(super) queued: u8,
    pub(super) remaining: u8,
}

impl Unit {
    /// (Total vehicles queued, ticks left on the first). A nonempty queue
    /// at zero is waiting for a free exit.
    pub fn production(&self) -> Option<(u8, u8)> {
        match &self.role {
            Role::Factory(q) => Some((q.queued, q.remaining)),
            Role::Vehicle { .. } => None,
        }
    }
}

impl World {
    pub fn spawn_factory(&mut self, player: Player, at: Pos) -> Result<UnitId, Error> {
        self.require_spare_id()?;
        self.place(
            player,
            at,
            Role::Factory(Production {
                queued: 0,
                remaining: 0,
            }),
        )
    }

    pub fn credits(&self, player: Player) -> u32 {
        self.credits
            .get(usize::from(player.0))
            .copied()
            .unwrap_or(0)
    }

    pub(super) fn queue_vehicle(&mut self, player: Player, id: UnitId) -> Result<(), Error> {
        self.require_spare_id()?;
        let unit = self.units.get_mut(&id).ok_or(Error::UnknownUnit)?;
        if unit.player != player {
            return Err(Error::WrongOwner);
        }
        let Role::Factory(q) = &mut unit.role else {
            return Err(Error::WrongUnitType);
        };
        if q.queued >= QUEUE_LIMIT {
            return Err(Error::QueueFull);
        }
        let credits = &mut self.credits[usize::from(player.0)];
        *credits = credits
            .checked_sub(PRICE)
            .ok_or(Error::InsufficientCredits)?;
        if q.queued == 0 {
            q.remaining = BUILD_TICKS;
        }
        q.queued += 1;
        Ok(())
    }

    pub(super) fn tick_factories(&mut self) {
        let mut ready = Vec::new();
        for unit in self.units.values_mut() {
            if let Role::Factory(q) = &mut unit.role
                && q.queued > 0
            {
                q.remaining = q.remaining.saturating_sub(1);
                if q.remaining == 0 {
                    ready.push((unit.id, unit.player, unit.pos));
                }
            }
        }
        // A vehicle occupies its exit immediately, giving the lower factory ID
        // first choice. A blocked door retains the paid vehicle for next tick.
        for (id, player, at) in ready {
            for (dx, dy) in DIRECTIONS {
                let Some(x) = at.x.checked_add_signed(dx) else {
                    continue;
                };
                let Some(y) = at.y.checked_add_signed(dy) else {
                    continue;
                };
                // This queue entry already reserved capacity for one ID.
                if self.place_vehicle(player, Pos { x, y }).is_ok() {
                    let Role::Factory(q) = &mut self.units.get_mut(&id).unwrap().role else {
                        unreachable!("only factories can have a ready vehicle");
                    };
                    q.queued -= 1;
                    if q.queued != 0 {
                        q.remaining = BUILD_TICKS;
                    }
                    break;
                }
            }
        }
    }
}
