//! One reservation from home, dispatched only once a paid surface pad exists.
//! The journal accounts for the home debit. Only a receipt funds this level.
use super::*;

const HUMAN: Player = Player(1);

#[derive(Clone, Copy, Debug)]
pub(super) struct Shipment {
    credits: u16,
    carriers: u8,
    // Indexed by loading order. The first receipt survives a failed
    // second unload, loss of the pad and death of the first carrier.
    arrivals: [Option<Arrival>; 2],
    state: State,
}

#[derive(Clone, Copy, Debug)]
struct Arrival {
    id: UnitId,
    pad: UnitId,
    tick: u64,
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
    pub(crate) fn load_pad_manifest(&mut self, credits: u32, carriers: u8) -> bool {
        if self.tick != 0
            || self.shipment.is_some()
            || self.plan(Building::LandingZone).is_none()
            || credits > CARGO_CAPACITY_CREDITS
            || credits == 0 && carriers == 0
            || carriers > 2
            || carriers > 0 && !self.supports_ed_pad()
            || self.spare_ids().is_none_or(|n| n < u32::from(carriers))
        {
            return false;
        }
        self.shipment = Some(Shipment {
            credits: credits as u16,
            carriers,
            arrivals: [None; 2],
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
        self.shipment
            .filter(|s| !s.received())
            .map_or(0, |s| u32::from(s.credits))
    }

    pub fn pad_carriers(&self) -> u8 {
        self.shipment.map_or(0, |s| s.carriers)
    }

    pub(super) fn pad_unloaded(&self) -> u8 {
        self.shipment
            .map_or(0, |s| s.arrivals.iter().flatten().count() as u8)
    }

    pub(super) fn imported_carriers(&self) -> u8 {
        self.ed4_unloaded() + self.pad_unloaded()
    }

    pub fn pad_carriers_in_transit(&self) -> u8 {
        self.pad_carriers().saturating_sub(self.pad_unloaded())
    }

    /// Original loading order. An issued ID stays available after death.
    pub fn pad_carrier_id(&self, index: usize) -> Option<UnitId> {
        self.shipment?.arrivals.get(index)?.map(|a| a.id)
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
                if left == 0
                    && let Some(at) = self.unloading_tile(pad, true)
                {
                    let remaining = self.pad_carriers_in_transit();
                    let credits = self.credits[1]
                        .checked_add(self.pad_in_transit())
                        .ok_or(Error::InvalidSnapshot)?;
                    if remaining > 0 {
                        let carrier = self.recipe.ok_or(Error::InvalidSnapshot)?.carrier.combat;
                        let id = self.place_vehicle(HUMAN, at, true)?;
                        self.apply_profile(id, carrier);
                        load.arrivals[usize::from(remaining - 1)] = Some(Arrival {
                            id,
                            pad,
                            tick: self.tick,
                        });
                    }
                    self.credits[1] = credits;
                    if remaining > 1 {
                        State::Flying { pad, left: 0 }
                    } else {
                        State::Delivered {
                            pad,
                            receipt: self.tick,
                        }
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
        let build = u64::from(self.plan(Building::LandingZone).ok_or(bad)?.ticks);
        let live = self.built_pad();
        let count = u64::from(
            self.completed_buildings(HUMAN, Building::LandingZone)
                .ok_or(bad)?,
        );
        let latest = self.validate_arrivals(load, build, count)?;
        if let Some(last) = latest
            && live.is_some_and(|id| id != last.pad && id <= last.id)
        {
            return Err(bad);
        }
        let (pad, travel) = match load.state {
            State::Waiting if live.is_none() => return Ok(()),
            State::Flying { pad, left } if live == Some(pad) && left <= CARGO_TRAVEL_TICKS => {
                let elapsed = TRAVEL - u64::from(left);
                if let Some(first) = latest {
                    if first.pad == pad {
                        if left != 0 {
                            return Err(bad);
                        }
                    } else if self.tick - first.tick <= build + elapsed {
                        return Err(bad);
                    }
                }
                // Only one arrival per tick. The terminal turn can advance
                // the clock without simulating another unload.
                if left == 0
                    && self.unloading_tile(pad, true).is_some()
                    && !latest.is_some_and(|a| {
                        a.pad == pad && self.tick - a.tick <= crate::session::TICKS_PER_TURN as u64
                    })
                {
                    return Err(bad);
                }
                (pad, elapsed)
            }
            State::Delivered { pad, receipt } => {
                if !(build + TRAVEL..=self.tick).contains(&receipt)
                    || self.unit(pad).is_some() && live != Some(pad)
                    || live.is_some_and(|id| {
                        id < pad || id > pad && (count < 2 || self.tick - receipt <= build)
                    })
                    || latest.is_some_and(|a| a.tick != receipt || a.pad != pad)
                    || latest.is_none()
                        && receipt == self.tick
                        && self.unloading_tile(pad, false).is_none()
                {
                    return Err(bad);
                }
                (pad, TRAVEL)
            }
            _ => return Err(bad),
        };
        if !self.valid_pad_id(pad) || count == 0 || count * build + travel > self.tick {
            return Err(bad);
        }
        Ok(())
    }

    // IDs follow the registered constructor and any ED6 starting trucks.
    fn valid_pad_id(&self, pad: UnitId) -> bool {
        self.constructor_id
            .and_then(|id| id.get().checked_add(if self.ed6() { 3 } else { 0 }))
            .is_some_and(|first| pad.get() > first)
            && self.has_issued(pad)
    }

    pub(crate) fn missed_pad_unload(&self) -> bool {
        let Some(load) = self.shipment else {
            return false;
        };
        let State::Flying { pad, left: 0 } = load.state else {
            return false;
        };
        self.unloading_tile(pad, true).is_some()
            && !load.arrivals.iter().flatten().any(|a| a.tick == self.tick)
    }

    fn validate_arrivals(
        &self,
        load: Shipment,
        build: u64,
        pads: u64,
    ) -> Result<Option<Arrival>, Error> {
        let bad = Error::InvalidSnapshot;
        let pending = self.pad_carriers_in_transit();
        if load.carriers != 0
            && (!self.supports_ed_pad()
                || (pending == 0) != matches!(load.state, State::Delivered { .. }))
        {
            return Err(bad);
        }
        let mut used_pads = 0u64;
        let mut previous: Option<Arrival> = None;
        for (slot, entry) in load.arrivals.into_iter().enumerate().rev() {
            if entry.is_some() != (pending..load.carriers).contains(&(slot as u8)) {
                return Err(bad);
            }
            let Some(a) = entry else { continue };
            if pads == 0
                || !self.valid_pad_id(a.pad)
                || a.id <= a.pad
                || !self.has_issued(a.id)
                || self
                    .rcc
                    .as_ref()
                    .is_some_and(|d| !d.permits_delivery(a.pad, a.id, a.tick))
                || !(build + TRAVEL..=self.tick).contains(&a.tick)
                || self.unit(a.pad).is_some_and(|u| {
                    u.player != HUMAN || u.building() != Some(Building::LandingZone)
                })
                || self
                    .unit(a.id)
                    .is_some_and(|u| u.player != HUMAN || !u.is_carrier())
            {
                return Err(bad);
            }
            if let Some(first) = previous
                && (a.tick <= first.tick
                    || a.id <= first.id
                    || a.pad != first.pad
                        && (pads < 2 || a.pad <= first.id || a.tick - first.tick <= build + TRAVEL))
            {
                return Err(bad);
            }
            if previous.is_none_or(|first| first.pad != a.pad) {
                used_pads += 1;
            }
            if self.tick == a.tick {
                let pad = self.unit(a.pad).ok_or(bad)?;
                let carrier = self.unit(a.id).ok_or(bad)?;
                if a.id.get() != self.last_id
                    || carrier.hp != carrier.max_hp()
                    || carrier.cargo() != 0
                    || !production::exits(pad.footprint(), pad.pos).any(|p| p == carrier.pos)
                {
                    return Err(bad);
                }
            }
            previous = Some(a);
        }
        if let Some(last) = previous {
            let replacement = self.built_pad().is_some_and(|id| id != last.pad);
            if used_pads + u64::from(replacement) > pads
                || pads * build + used_pads * TRAVEL > self.tick
            {
                return Err(bad);
            }
        }
        Ok(previous)
    }
}

impl Shipment {
    fn received(&self) -> bool {
        matches!(self.state, State::Delivered { .. }) || self.arrivals.iter().any(Option::is_some)
    }

    pub(super) fn write(self, out: &mut Vec<u8>) {
        // The upper two bits are free under the 5000-credit cap. Cash-only
        // saves keep their original encoding.
        out.extend((self.credits | (u16::from(self.carriers) << 14)).to_le_bytes());
        for entry in self.arrivals.into_iter().take(usize::from(self.carriers)) {
            out.extend(entry.map_or(0, |a| a.id.get()).to_le_bytes());
            if let Some(a) = entry {
                out.extend(a.pad.get().to_le_bytes());
                out.extend(a.tick.to_le_bytes());
            }
        }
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
        let packed = u16::from_le_bytes(r.take()?);
        let carriers = (packed >> 14) as u8;
        let credits = packed & 0x3fff;
        if packed == 0 || carriers > 2 || u32::from(credits) > CARGO_CAPACITY_CREDITS {
            return Err(bad);
        }
        let mut arrivals = [None; 2];
        for entry in &mut arrivals[..usize::from(carriers)] {
            if let Some(id) = UnitId::new(u32::from_le_bytes(r.take()?)) {
                *entry = Some(Arrival {
                    id,
                    pad: UnitId::new(u32::from_le_bytes(r.take()?)).ok_or(bad)?,
                    tick: u64::from_le_bytes(r.take()?),
                });
            }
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
        Ok(Self {
            credits,
            carriers,
            arrivals,
            state,
        })
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    const AT: Pos = Pos { x: 7, y: 7 };

    fn reserve(block: bool) -> World {
        manifest(block, 2345, 0)
    }

    fn manifest(block: bool, credits: u32, carriers: u8) -> World {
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
        assert!(w.load_pad_manifest(credits, carriers));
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
    fn partial_manifest_holds_at_blocked_exit_and_flies_again_after_loss() {
        let mut w = manifest(true, 1300, 2);
        assert_eq!(w.pad_carriers(), 2);
        assert_eq!(w.pad_carriers_in_transit(), 2);
        assert_eq!(w.spare_ids(), Some(u32::MAX - w.last_id - 2));
        build(&mut w);
        let pad = w.ed_pad().unwrap();
        advance(&mut w, 63);
        assert_eq!(w.credits(HUMAN), 15500);
        assert_eq!(w.pad_in_transit(), 1300);
        assert_eq!(w.pad_carrier_id(1), None);
        let blocker = w.units().find(|u| u.is_outpost()).unwrap().id;
        w.units.get_mut(&blocker).unwrap().hp = 0;
        w.step().unwrap();
        let mut w = restored(&w);
        let first = w.pad_carrier_id(1).unwrap();
        assert_eq!(w.pad_in_transit(), 0);
        assert_eq!(w.pad_carriers_in_transit(), 1);
        assert_eq!(w.credits(HUMAN), 16800);
        // The first carrier is now blocking the sole exit.
        advance(&mut w, 10);
        let mut w = restored(&w);
        assert_eq!(w.pad_eta(), Some(0));
        assert_eq!(w.pad_carrier_id(0), None);
        w.units.get_mut(&pad).unwrap().hp = 0;
        w.step().unwrap();
        let mut w = restored(&w);
        assert_eq!(w.pad_eta(), None);
        assert_eq!(w.pad_carriers_in_transit(), 1);
        w.units.get_mut(&first).unwrap().hp = 0;
        w.step().unwrap();
        build(&mut w);
        let mut w = restored(&w);
        assert_eq!(w.pad_eta(), Some(60));
        advance(&mut w, 59);
        assert_eq!(w.pad_carrier_id(0), None);
        w.step().unwrap();
        let mut w = restored(&w);
        assert_eq!(w.pad_carriers_in_transit(), 0);
        assert_eq!(w.pad_carrier_id(1), Some(first));
        assert!(w.unit(first).is_none());
        let second = w.pad_carrier_id(0).unwrap();
        assert!(second > w.ed_pad().unwrap());
        w.units.get_mut(&second).unwrap().hp = 0;
        advance(&mut w, 65);
        let w = restored(&w);
        assert_eq!(w.pad_carrier_id(0), Some(second));
        assert_eq!(w.credits(HUMAN), 16300);
        assert_eq!(w.pad_carrier_id(2), None);
    }

    #[test]
    fn carriers_only_and_impossible_landing_records() {
        let mut w = manifest(false, 0, 2);
        build(&mut w);
        advance(&mut w, 60);
        let mut w = restored(&w);
        let id = w.pad_carrier_id(1).unwrap();
        assert!(!w.missed_pad_unload());
        let mut paused = w.clone();
        paused.advance_clock().unwrap();
        assert!(restored(&paused).missed_pad_unload());
        assert_eq!(w.credits(HUMAN), 15500);
        assert_eq!(w.pad_carriers_in_transit(), 1);
        let mut bad = w.clone();
        bad.shipment.as_mut().unwrap().arrivals.swap(0, 1);
        reject(&bad);
        let mut bad = w.clone();
        bad.units.get_mut(&id).unwrap().hp -= 1;
        reject(&bad);
        let mut bad = w.clone();
        bad.shipment.as_mut().unwrap().arrivals[1]
            .as_mut()
            .unwrap()
            .pad = w.constructor_id.unwrap();
        reject(&bad);
        w.step().unwrap();
        let w = restored(&w);
        let second = w.pad_carrier_id(0).unwrap();
        assert!(second > id);
        assert_eq!(w.credits(HUMAN), 15500);
        for mutate in 0..4 {
            let mut bad = w.clone();
            let a = bad.shipment.as_mut().unwrap().arrivals[1].as_mut().unwrap();
            match mutate {
                0 => a.id = second,
                1 => a.tick = w.tick,
                2 => a.tick = 0,
                _ => a.id = a.pad,
            }
            reject(&bad);
        }
        let mut single = manifest(false, 0, 1);
        build(&mut single);
        advance(&mut single, 61);
        assert_eq!(restored(&single).pad_carriers_in_transit(), 0);
        assert_eq!(single.pad_carrier_id(1), None);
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
