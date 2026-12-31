//! Aircraft occupy a ground slot until liftoff and an air slot until
//! touchdown. Both transitions test the slots at the start of the tick.
use super::*;

const SPIN: u8 = 22;
const HEIGHT: u8 = 8;

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(u8)]
pub enum FlightPhase {
    Grounded,
    SpinUp,
    Rising,
    Flying,
    Landing,
}
use FlightPhase::*;

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub(super) struct Flight {
    pub(super) rotor: bool,
    phase: FlightPhase,
    elapsed: u8,
}

impl Flight {
    fn spin_ticks(self) -> u8 {
        if self.rotor { SPIN } else { 0 }
    }

    pub(super) fn cruising() -> Self {
        Self {
            rotor: false,
            phase: Flying,
            elapsed: 0,
        }
    }

    pub(super) fn new(rotor: bool) -> Self {
        Self {
            rotor,
            phase: Grounded,
            elapsed: 0,
        }
    }

    pub(super) fn encode(self) -> [u8; 3] {
        [u8::from(self.rotor), self.phase as u8, self.elapsed]
    }

    pub(super) fn decode([rotor, phase, elapsed]: [u8; 3]) -> Result<Self, Error> {
        let phase = match (phase, elapsed) {
            (0, 0) => Grounded,
            (1, 1..=SPIN) if rotor == 1 => SpinUp,
            (2, 1..=HEIGHT) => Rising,
            (3, 0) => Flying,
            (4, 1..HEIGHT) => Landing,
            _ => return Err(Error::InvalidSnapshot),
        };
        if rotor > 1 {
            return Err(Error::InvalidSnapshot);
        }
        Ok(Self {
            rotor: rotor == 1,
            phase,
            elapsed,
        })
    }

    fn tick(&mut self, active: bool, free_air: bool, free_ground: bool) {
        let t = self.elapsed;
        (self.phase, self.elapsed) = match self.phase {
            Grounded | SpinUp if !active => (Grounded, 0),
            Grounded if self.rotor => (SpinUp, 1),
            SpinUp if t < SPIN => (SpinUp, t + 1),
            Grounded | SpinUp if !free_air => (self.phase, t),
            Grounded | SpinUp => (Rising, 1),
            Rising if t < HEIGHT => (Rising, t + 1),
            Rising | Flying if active || !free_ground => (Flying, 0),
            Rising | Flying => (Landing, 1),
            // A new destination or a vehicle moving beneath the aircraft
            // aborts descent without a jump in altitude.
            Landing if active || !free_ground => (Rising, HEIGHT - t + 1),
            Landing if t + 1 < HEIGHT => (Landing, t + 1),
            Landing => (Grounded, 0),
        };
    }
}

impl Unit {
    pub fn is_aircraft(&self) -> bool {
        self.flight.is_some()
    }

    pub fn airborne(&self) -> bool {
        self.altitude() != 0
    }

    pub fn in_flight(&self) -> bool {
        self.flight_phase() == Some(Flying)
    }

    pub fn flight_phase(&self) -> Option<FlightPhase> {
        self.flight.map(|f| f.phase)
    }

    /// Altitude, from zero on the ground to eight at cruise.
    pub fn altitude(&self) -> u8 {
        self.flight.map_or(0, |f| match f.phase {
            Grounded | SpinUp => 0,
            Rising => f.elapsed,
            Flying => HEIGHT,
            Landing => HEIGHT - f.elapsed,
        })
    }
}

impl World {
    // Skirmish aircraft start grounded. They can fire on the first tick
    // in Flying, one tick after reaching full height. Scripted aircraft
    // may arrive already cruising.
    pub(super) fn first_vehicle_fire_tick(&self, u: &Unit) -> u64 {
        // Public factory launches happen after that tick's combat. The
        // opening roster and per-owner product survive factory losses.
        if self
            .placed_products
            .as_ref()
            .is_some_and(|p| u.id.get() > p.opening)
            && let Some(design) = self.placed_product(u.player)
        {
            return u64::from(design.product.ticks) + 1;
        }
        if self.generic_skirmish()
            && let Some(f) = u.flight
        {
            return u64::from(f.spin_ticks() + HEIGHT) + 1;
        }
        1
    }

    pub fn visible_aircraft_at(&self, viewer: Player, at: Pos) -> Option<&Unit> {
        self.units()
            .find(|u| u.airborne() && u.pos == at && self.visible_unit(viewer, u))
    }

    pub(super) fn valid_flight(&self, u: &Unit) -> bool {
        let Some(f) = u.flight else { return true };
        let bomber_age = self.bomber_age(u).or_else(|| self.ed10_bomber_age(u));
        let courier_age = self.courier_age(u.id);
        let scripted = courier_age.is_some() && f.rotor
            || self.tutorial_ed1() && !f.rotor
            || self.scenario == Scenario::Ucs && !f.rotor
            || self.tutorial_ucs() && u.player == Player(0) && f.rotor
            || !f.rotor && bomber_age.is_some()
            || (self.ucs3() && !f.rotor || self.siege() && f.rotor) && u.player == Player(0)
            || (self.ed2() || self.ed3()) && !f.rotor && u.player == Player(0)
            || self.ed4() && !f.rotor
            || (self.ed5() || self.ed6()) && f.rotor
            || self.ed10() && matches!((u.id.get(), f.rotor), (52..=59, true) | (550..=565, false))
            || self.ed7() && (u.player == Player(1) || f.rotor && self.ed7_arrival(u) == Some(2))
            || self.ed8() && f.rotor && self.ed8_rotor(u)
            || self.coalition.is_some() && f.rotor == (u.player == Player(2))
            || self.ucs8() && !f.rotor && matches!(u.player, Player(0) | Player(2))
            || self.ucs7() && u.player == Player(0) && f.rotor
            || self.lc10()
            || self.lc1() && f.rotor
            || (self.lc2() || self.lc3()) && f.rotor == (u.player == Player(0))
            || self.lc9()
            || self.lc8()
            || self.lc7() && u.player == Player(0)
            || (self.lc4() || self.lc5() || self.lc6() || self.ucs7() && u.player == Player(1))
                && !f.rotor;
        if self.scenario != Scenario::Skirmish && !scripted
            || u.layer != Layer::Surface
            || !matches!(
                u.role,
                Role::Vehicle {
                    kind: VehicleKind::Profiled,
                    cargo: 0,
                    ..
                }
            )
            || !matches!(u.combat.travel, Travel::Vehicle { .. })
            || !u.in_flight() && u.travel_progress != 0
            || !u.airborne() && !self.standable(u.pos)
        {
            return false;
        }
        courier_age.or(bomber_age).unwrap_or(self.tick) >= u.minimum_flight_ticks()
    }
}

impl Unit {
    pub(super) fn minimum_flight_ticks(&self) -> u64 {
        let Some(f) = self.flight else { return 0 };
        let spin = f.spin_ticks();
        let first = match f.phase {
            Grounded => 0,
            SpinUp => f.elapsed,
            Rising => spin + f.elapsed,
            Flying => spin + HEIGHT,
            Landing => spin + HEIGHT + f.elapsed,
        };
        u64::from(first) + u64::from(self.travel_progress.max(u16::from(self.in_flight())))
    }
}

impl World {
    pub(super) fn tick_flight(&mut self) {
        if !self.units().any(Unit::is_aircraft) {
            return;
        }
        let mut occupied = vec![0u8; self.land.points().len()];
        let index =
            |at: Pos| usize::from(at.y) * usize::from(self.land.width()) + usize::from(at.x);
        for u in self.units().filter(|u| u.layer == Layer::Surface) {
            for at in u.reserved_tiles() {
                occupied[index(at)] |= if u.airborne() { 2 } else { 1 };
            }
        }
        let mut changes = Vec::new();
        for u in self.units() {
            let Some(mut flight) = u.flight else { continue };
            let active = self.passage_aboard()
                || self.lc4_fixed(u)
                || u.order() != Order::Idle && u.order() != Order::Move(u.pos);
            let slots = occupied[index(u.pos)];
            flight.tick(
                active,
                slots & 2 == 0,
                slots & 1 == 0 && self.standable(u.pos),
            );
            changes.push((u.id, flight));
        }
        for (id, flight) in changes {
            let u = self
                .units
                .get_mut(&id)
                .expect("aircraft before the movement pass");
            u.flight = Some(flight);
            if !u.in_flight() {
                u.travel_progress = 0;
                u.check = None;
            }
        }
        self.clear_invalid_targets();
    }
}

#[cfg(test)]
mod tests;
