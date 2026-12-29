//! One reservation from home, dispatched only once a paid surface pad exists.
//! The journal accounts for the home debit. Only a receipt funds this level.
use super::*;

const HUMAN: Player = Player(1);

#[derive(Clone, Copy, Debug)]
pub(super) struct Shipment {
    credits: u16,
    state: State,
}

#[derive(Clone, Copy, Debug)]
enum State {
    Waiting,
    // Count simulation ticks, excluding terminal turn padding. Zero means
    // the transport is circling until an exit is free.
    Flying { pad: UnitId, left: u16 },
    Delivered { pad: UnitId, receipt: u64 },
}

impl World {
    pub(crate) fn load_pad_cargo(&mut self, credits: u32) -> bool {
        if self.tick != 0
            || self.shipment.is_some()
            || self.plan(Building::LandingZone).is_none()
            || !(1..=CARGO_CAPACITY_CREDITS).contains(&credits)
        {
            return false;
        }
        self.shipment = Some(Shipment {
            credits: credits as u16,
            state: State::Waiting,
        });
        true
    }

    /// Credits reserved for a player-built pad, even after delivery.
    pub fn pad_cargo(&self) -> u32 {
        self.shipment.map_or(0, |c| u32::from(c.credits))
    }

    /// Credits reserved at home or in flight. The campaign can
    /// return them to home if the surface ends before delivery.
    pub fn pad_in_transit(&self) -> u32 {
        if matches!(
            self.shipment,
            Some(Shipment {
                state: State::Delivered { .. },
                ..
            })
        ) {
            0
        } else {
            self.pad_cargo()
        }
    }

    /// Remaining airborne ticks, including zero while waiting for an exit.
    /// A pending load without an ETA still needs a landing zone.
    pub fn pad_eta(&self) -> Option<u16> {
        match self.shipment?.state {
            State::Flying { left, .. } => Some(left),
            _ => None,
        }
    }

    pub(super) fn tick_pad_cargo(&mut self) -> Result<(), Error> {
        let Some(mut load) = self.shipment else {
            return Ok(());
        };
        if matches!(load.state, State::Delivered { .. }) {
            return Ok(());
        }
        load.state = match (self.built_pad(), load.state) {
            (None, _) => State::Waiting,
            (Some(live), State::Flying { pad, left }) if live == pad => {
                let left = left.saturating_sub(1);
                if left == 0 && self.unloading_tile(pad, true).is_some() {
                    self.credits[1] = self.credits[1]
                        .checked_add(u32::from(load.credits))
                        .ok_or(Error::InvalidSnapshot)?;
                    State::Delivered {
                        pad,
                        receipt: self.tick,
                    }
                } else {
                    State::Flying { pad, left }
                }
            }
            (Some(pad), _) => State::Flying {
                pad,
                left: CARGO_TRAVEL_TICKS,
            },
        };
        self.shipment = Some(load);
        Ok(())
    }

    pub(super) fn validate_shipment(&self) -> Result<(), Error> {
        let Some(load) = self.shipment else {
            return Ok(());
        };
        let bad = Error::InvalidSnapshot;
        let plan = self.plan(Building::LandingZone).ok_or(bad)?;
        let live = self.built_pad();
        let count = u64::from(
            self.completed_buildings(HUMAN, Building::LandingZone)
                .ok_or(bad)?,
        );
        let build = u64::from(plan.ticks);
        let (pad, travel) = match load.state {
            State::Waiting if live.is_none() => return Ok(()),
            State::Flying { pad, left }
                if live == Some(pad)
                    && left <= CARGO_TRAVEL_TICKS
                    && (left != 0 || self.unloading_tile(pad, true).is_none()) =>
            {
                (pad, TRAVEL - u64::from(left))
            }
            State::Delivered { pad, receipt } => {
                if !(build + TRAVEL..=self.tick).contains(&receipt)
                    || self.unit(pad).is_some() && live != Some(pad)
                    || live.is_some_and(|id| {
                        id < pad || id > pad && (count < 2 || self.tick - receipt <= build)
                    })
                    || receipt == self.tick && self.unloading_tile(pad, false).is_none()
                {
                    return Err(bad);
                }
                (pad, TRAVEL)
            }
            _ => return Err(bad),
        };
        // IDs follow the registered constructor and any ED6 starting trucks.
        // A second pad cannot start until the first pad has been destroyed.
        let first = self
            .constructor_id
            .ok_or(bad)?
            .get()
            .checked_add(if self.ed6() { 3 } else { 0 })
            .ok_or(bad)?;
        if count == 0
            || !self.has_issued(pad)
            || pad.get() <= first
            || count * build + travel > self.tick
        {
            return Err(bad);
        }
        Ok(())
    }
}

impl Shipment {
    pub(super) fn write(self, out: &mut Vec<u8>) {
        out.extend(self.credits.to_le_bytes());
        match self.state {
            State::Waiting => out.push(0),
            State::Flying { pad, left } => {
                out.push(1);
                out.extend(pad.get().to_le_bytes());
                out.extend(left.to_le_bytes());
            }
            State::Delivered { pad, receipt } => {
                out.push(2);
                out.extend(pad.get().to_le_bytes());
                out.extend(receipt.to_le_bytes());
            }
        }
    }

    pub(super) fn read(r: &mut snapshot::Reader<'_>) -> Result<Self, Error> {
        let bad = Error::InvalidSnapshot;
        let credits = u16::from_le_bytes(r.take()?);
        if !(1..=CARGO_CAPACITY_CREDITS).contains(&u32::from(credits)) {
            return Err(bad);
        }
        let state = match r.take()? {
            [0] => State::Waiting,
            [tag @ (1 | 2)] => {
                let pad = UnitId::new(u32::from_le_bytes(r.take()?)).ok_or(bad)?;
                if tag == 1 {
                    State::Flying {
                        pad,
                        left: u16::from_le_bytes(r.take()?),
                    }
                } else {
                    State::Delivered {
                        pad,
                        receipt: u64::from_le_bytes(r.take()?),
                    }
                }
            }
            _ => return Err(bad),
        };
        Ok(Self { credits, state })
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    const AT: Pos = Pos { x: 7, y: 7 };

    fn reserve(block: bool) -> World {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        w.allow_ed_pad(construction::SURFACE_PAD).unwrap();
        let builder_at = Pos { x: 7, y: 8 };
        // Occupy all exits except for the builder, which covers the south exit.
        if block {
            for p in production::exits(Footprint::SINGLE, AT).filter(|p| *p != builder_at) {
                w.outpost(p, false, Footprint::SINGLE).unwrap();
            }
        } else {
            w.outpost(Pos { x: 1, y: 1 }, false, Footprint::SINGLE)
                .unwrap();
        }
        let builder = w.spawn(HUMAN, builder_at).unwrap();
        let r = crate::world::tests::builder_recipe();
        w.set_ed2(r, [r.vehicle.combat; 3], builder).unwrap();
        assert!(w.load_pad_cargo(2345));
        restored(&w)
    }

    fn restored(w: &World) -> World {
        let bytes = w.snapshot();
        let copy = World::restore(w.land().clone(), &bytes).unwrap();
        assert_eq!(copy.snapshot(), bytes);
        copy
    }

    fn build(w: &mut World) {
        w.issue(
            HUMAN,
            Command::Construct {
                unit: w.constructor_id.unwrap(),
                building: Building::LandingZone,
                at: AT,
            },
        )
        .unwrap();
        advance(w, 500);
        assert_eq!(w.ed_pad(), w.unit_at(AT).map(Unit::id));
    }

    fn advance(w: &mut World, n: u32) {
        for _ in 0..n {
            w.step().unwrap();
        }
    }

    fn reject(w: &World) {
        assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
    }

    #[test]
    fn blocked_waits_and_replacement_restarts_even_on_the_same_tile() {
        let mut w = reserve(true);
        build(&mut w);
        let first = w.ed_pad().unwrap();
        advance(&mut w, 59);
        assert_eq!(w.pad_eta(), Some(1));
        let mut lost = restored(&w);
        lost.units.get_mut(&first).unwrap().hp = 0;
        advance(&mut lost, 2);
        let mut lost = restored(&lost);
        assert_eq!(lost.pad_eta(), None);
        assert_eq!(lost.pad_in_transit(), 2345);
        build(&mut lost);
        assert_ne!(lost.ed_pad(), Some(first));
        assert_eq!(lost.pad_eta(), Some(60));
        let mut forged = lost.clone();
        forged.shipment.as_mut().unwrap().state = State::Flying {
            pad: first,
            left: 60,
        };
        reject(&forged);
        let blocker = w.units().find(|u| u.is_outpost()).unwrap().id;
        lost.units.get_mut(&blocker).unwrap().hp = 0;
        advance(&mut lost, 59);
        assert_eq!(lost.pad_eta(), Some(1));
        lost.step().unwrap();
        assert_eq!(restored(&lost).credits(HUMAN), 16_000 - 1_000 + 2_345);

        advance(&mut w, 5);
        let mut w = restored(&w);
        assert_eq!(w.pad_eta(), Some(0));
        assert_eq!(w.credits(HUMAN), 15_500);
        let mut forged = w.clone();
        forged.shipment.as_mut().unwrap().state = State::Delivered {
            pad: first,
            receipt: w.tick,
        };
        forged.credits[1] += 2345;
        reject(&forged);
        w.units.get_mut(&blocker).unwrap().hp = 0;
        w.step().unwrap();
        let mut w = restored(&w);
        assert_eq!(w.pad_in_transit(), 0);
        assert_eq!(w.credits(HUMAN), 15_500 + 2345);
        w.units.get_mut(&first).unwrap().hp = 0;
        w.step().unwrap();
        let mut w = restored(&w);
        build(&mut w);
        advance(&mut w, 65);
        assert_eq!(w.pad_eta(), None);
        assert_eq!(restored(&w).credits(HUMAN), 15_000 + 2345);
    }

    #[test]
    fn shipment_rejects_invalid_wallet_receiver_and_early_arrival() {
        let mut w = reserve(false);
        let mut bad = w.clone();
        bad.landing = None;
        reject(&bad);
        for amount in [0, 5001, u16::MAX] {
            let mut bad = w.clone();
            bad.shipment.as_mut().unwrap().credits = amount;
            reject(&bad);
        }
        build(&mut w);
        let pad = w.ed_pad().unwrap();
        for state in [
            State::Waiting,
            State::Flying { pad, left: 59 },
            State::Flying { pad, left: 61 },
        ] {
            let mut bad = w.clone();
            bad.shipment.as_mut().unwrap().state = state;
            reject(&bad);
        }
        advance(&mut w, 60);
        assert_eq!(w.pad_in_transit(), 0);
        let mut bad = w.clone();
        bad.credits[1] += 2345;
        reject(&bad);
        for state in [
            State::Delivered {
                pad,
                receipt: w.tick - 1,
            },
            State::Delivered {
                pad,
                receipt: w.tick + 1,
            },
            State::Delivered {
                pad: w.constructor_id.unwrap(),
                receipt: w.tick,
            },
            State::Flying { pad, left: 0 },
        ] {
            let mut bad = w.clone();
            bad.shipment.as_mut().unwrap().state = state;
            if let State::Flying { .. } = state {
                bad.credits[1] -= 2345;
            }
            reject(&bad);
        }
    }
}
