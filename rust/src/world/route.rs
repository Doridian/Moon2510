//! A route is a plain move with a bounded list of subsequent destinations.
//! No cached path is shared between ticks or stored in a checkpoint.
use super::{Error, Layer, Order, Player, Pos, Role, Unit, UnitId, World};

/// Includes the active destination.
pub const MAX_WAYPOINTS: usize = 8;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) struct Route {
    stops: [Pos; MAX_WAYPOINTS],
    len: u8,
}

impl Route {
    // Single moves use Order::Move. Keep the unused suffix canonical so
    // advancing a route and restoring it produce the same Order.
    pub(super) fn new(points: &[Pos]) -> Result<Self, Error> {
        if points.len() > MAX_WAYPOINTS {
            return Err(Error::QueueFull);
        }
        if points.len() < 2 || points.windows(2).any(|pair| pair[0] == pair[1]) {
            return Err(Error::Blocked);
        }
        let mut stops = [Pos { x: 0, y: 0 }; MAX_WAYPOINTS];
        stops[..points.len()].copy_from_slice(points);
        Ok(Self {
            stops,
            len: points.len() as u8,
        })
    }

    pub(super) fn points(&self) -> &[Pos] {
        &self.stops[..usize::from(self.len)]
    }

    pub(super) fn destination(&self) -> Pos {
        self.stops[0]
    }

    fn append(mut self, to: Pos) -> Result<Self, Error> {
        let n = usize::from(self.len);
        if n == MAX_WAYPOINTS {
            return Err(Error::QueueFull);
        }
        if self.stops[n - 1] == to {
            return Err(Error::Blocked);
        }
        self.stops[n] = to;
        self.len += 1;
        Ok(self)
    }

    pub(super) fn arrived(mut self) -> Order {
        if self.len == 2 {
            return Order::Move(self.stops[1]);
        }
        self.len -= 1;
        self.stops.copy_within(1.., 0);
        self.stops[usize::from(self.len)] = Pos { x: 0, y: 0 };
        Order::Route(self)
    }
}

impl Unit {
    /// Remaining stops in travel order, including the active leg. A single
    /// remaining destination uses the ordinary Move command and no queue.
    pub fn waypoints(&self) -> &[Pos] {
        match &self.role {
            Role::Vehicle {
                order: Order::Route(route),
                ..
            }
            | Role::Builder {
                order: Order::Route(route),
                ..
            } => route.points(),
            _ => &[],
        }
    }
}

impl World {
    /// Capability only. Check pending orders in sequence before appending.
    pub fn can_waypoint(&self, id: UnitId) -> bool {
        self.unit(id).is_some_and(|unit| self.route_capable(unit))
    }

    fn route_capable(&self, unit: &Unit) -> bool {
        (self.generic_skirmish() || self.builder_skirmish())
            && unit.layer == Layer::Surface
            && matches!(unit.role, Role::Vehicle { .. } | Role::Builder { .. })
            && !unit.is_aircraft()
            && !unit.is_carrier()
    }

    pub(super) fn validate_route(
        &self,
        unit: &Unit,
        route: Route,
        destination: impl Fn(Pos) -> bool,
    ) -> Result<(), Error> {
        if !self.route_capable(unit) {
            return Err(Error::WrongUnitType);
        }
        if route.destination() == unit.pos || route.points().iter().any(|&p| !destination(p)) {
            return Err(Error::Blocked);
        }
        Ok(())
    }

    pub(super) fn waypoint_order(
        &self,
        player: Player,
        id: UnitId,
        to: Pos,
    ) -> Result<Order, Error> {
        let unit = self.unit(id).ok_or(Error::UnknownUnit)?;
        if unit.player != player {
            return Err(Error::WrongOwner);
        }
        if !self.route_capable(unit) {
            return Err(Error::WrongUnitType);
        }
        match unit.order() {
            Order::Idle if to == unit.pos => Err(Error::Blocked),
            Order::Idle => Ok(Order::Move(to)),
            Order::Move(at) if at == to => Err(Error::Blocked),
            Order::Move(at) if at == unit.pos => Ok(Order::Move(to)),
            Order::Move(at) => Ok(Order::Route(Route::new(&[at, to])?)),
            Order::Route(route) => Ok(Order::Route(route.append(to)?)),
            _ => Err(Error::Busy),
        }
    }
}
