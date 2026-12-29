//! Replay commands at mission boundaries. Derive money and completed
//! projects from the campaign scripts and the elapsed simulation ticks.
use crate::{Archive, Result};
use moon2510::{
    eco::{
        base::{BaseLab, ResearchEffect, ResearchEvent},
        campaign::CampaignRuntime,
    },
    parameters::{Parameters, Research},
    research::{Mode, Queue},
    session::checksum,
};
use std::io::Write;

pub(super) const LIMIT: usize = 256;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(crate) enum Action {
    Queue(u32),
    Cancel(u32),
    Hold(u32),
    Release(u32),
    Pause(bool),
}
impl Action {
    fn parts(self) -> (u8, u32) {
        match self {
            Self::Queue(id) => (0, id),
            Self::Cancel(id) => (1, id),
            Self::Hold(id) => (2, id),
            Self::Release(id) => (3, id),
            Self::Pause(on) => (4, u32::from(on)),
        }
    }
    pub(super) fn apply(self, state: &mut Funding, items: &[Research]) -> Result<()> {
        let q = &mut state.queue;
        let changed = match self {
            Self::Queue(id) => q.enqueue(items, id)? != 0,
            Self::Cancel(id) => q.cancel(id, &mut state.credits)? != 0,
            Self::Hold(id) => q.hold(id, true),
            Self::Release(id) => q.hold(id, false),
            Self::Pause(on) => {
                let changed = on != q.paused();
                q.set_paused(on);
                changed
            }
        };
        if !changed {
            return Err("research order would have no effect".into());
        }
        Ok(())
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) struct Order {
    pub after: u8,
    pub action: Action,
}
impl Order {
    pub fn write(self, bytes: &mut Vec<u8>) {
        let (tag, id) = self.action.parts();
        bytes.extend([self.after, tag]);
        bytes.extend(id.to_le_bytes());
    }
    pub fn read([after, tag, a, b, c, d]: [u8; 6]) -> Result<Self> {
        let n = u32::from_le_bytes([a, b, c, d]);
        let action = match tag {
            0 => Action::Queue(n),
            1 => Action::Cancel(n),
            2 => Action::Hold(n),
            3 => Action::Release(n),
            4 if n <= 1 => Action::Pause(n == 1),
            _ => return Err("invalid research order".into()),
        };
        Ok(Self { after, action })
    }
}

/// Each eligible mission can launch one flight. The validated
/// result determines the refund. ED4 pays out its tactical wallet on
/// victory. UCS7 keeps delivered credits on the surface.
#[derive(Clone, Copy, Debug)]
pub(super) struct Flight {
    pub slot: u32,
    pub launch: u32,
    pub amount: u32,
    pub end: u32,
    pub pending: u32,
    pub carriers: u8,
    pub aboard: u8,
}

/// Reconstructed from validated victories, never from a second copy of
/// the balances in the journal. Store in play order, even if the player
/// selects a later-numbered mission first.
#[derive(Default)]
pub(super) struct Flights {
    trips: Vec<Flight>,
    pub stock: Stock,
}

/// Indices into the two original placements in the ED home mission.
/// Never reissue an unloaded carrier even if it died on the surface.
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub(super) struct Stock {
    sent: [bool; 2],
}

impl Stock {
    pub(super) fn available(self) -> impl Iterator<Item = usize> {
        (0..2).filter(move |&i| !self.sent[i])
    }

    // Take the first available placements in order. The transport
    // unloads from the back, so any prefix still aboard returns home.
    fn after(mut self, count: u8, pending: u8) -> Result<Self> {
        if pending > count || usize::from(count) > self.available().count() {
            return Err("insufficient home carriers for shipment".into());
        }
        for index in self
            .available()
            .take(usize::from(count))
            .skip(usize::from(pending))
        {
            self.sent[index] = true;
        }
        Ok(self)
    }
}

impl Flights {
    pub(super) fn is_empty(&self) -> bool {
        self.trips.is_empty()
    }

    pub(super) fn push(&mut self, trip: Flight) -> Result<()> {
        if self.trips.len() >= super::LIMIT || self.trips.iter().any(|prev| prev.slot == trip.slot)
        {
            return Err("duplicate or excess campaign shipment".into());
        }
        if trip.end < trip.launch
            || self.trips.last().is_some_and(|prev| prev.end > trip.launch)
            || trip.amount > moon2510::world::CARGO_CAPACITY_CREDITS
            || trip.amount == 0 && trip.carriers == 0
            || trip.carriers != 0
                && trip.amount != 0
                && (trip.pending != 0) != (trip.aboard == trip.carriers)
            || trip.pending != 0 && trip.pending != trip.amount
        {
            return Err("invalid campaign shipment".into());
        }
        self.stock = self.stock.after(trip.carriers, trip.aboard)?;
        self.trips.push(trip);
        Ok(())
    }

    fn settle(&self, tick: u32, cash: &mut u32) -> Result<()> {
        // When teardown and launch share a tick, refund the previous
        // mission first. Future payouts cannot fund an earlier launch.
        for trip in &self.trips {
            if trip.launch > tick {
                break;
            }
            trip.settle(tick, cash)?;
        }
        Ok(())
    }
}

impl Flight {
    fn settle(self, tick: u32, cash: &mut u32) -> Result<()> {
        if tick == self.launch {
            *cash = cash
                .checked_sub(self.amount)
                .ok_or("insufficient home credits for shipment")?;
        }
        if tick == self.end {
            *cash = cash
                .checked_add(self.pending)
                .ok_or("shipment refund overflow")?;
        }
        Ok(())
    }
}

pub(crate) struct Funding {
    pub queue: Queue,
    pub(super) stock: Stock,
    credits: [u32; 4],
    pub unknown: std::collections::BTreeSet<String>,
}
impl Funding {
    pub fn home_carriers_left(&self) -> u8 {
        if self.queue.race() == 2 {
            self.stock.available().count() as u8
        } else {
            0
        }
    }
    pub fn cash(&self) -> u32 {
        self.credits[usize::from(self.queue.race())]
    }
    pub fn describe(&self, params: &Parameters, mut out: impl Write) -> Result<()> {
        let queue = &self.queue;
        let labs: u32 = queue.labs().into_iter().map(u32::from).sum();
        let status = if queue.paused() {
            "paused"
        } else if queue.payment_short() {
            "short of credits"
        } else if queue.current().is_some() {
            "running"
        } else {
            "idle"
        };
        writeln!(
            out,
            "Home base   {} credits   {labs} labs   research {status}",
            self.cash()
        )?;
        if self.queue.race() == 2 {
            writeln!(
                out,
                "Home carriers   {} available",
                self.home_carriers_left()
            )?;
        }
        for entry in queue.entries() {
            let name = &params
                .research(entry.id)
                .ok_or("unknown research entry")?
                .name;
            let state = if entry.held {
                "Held"
            } else if queue.current() == Some(entry) {
                "Active"
            } else {
                "Queued"
            };
            writeln!(
                out,
                "  {state}   {name}   {}/{} credits paid   {} ticks left",
                entry.paid(),
                entry.cost,
                entry.time_left
            )?;
        }
        Ok(())
    }
    pub(super) fn digest(&self) -> u64 {
        let mut bytes = self.queue.encode();
        for value in self.credits {
            bytes.extend(value.to_le_bytes());
        }
        if self.stock != Stock::default() {
            bytes.extend(self.stock.sent.map(u8::from));
        }
        checksum(&bytes)
    }
    pub(crate) fn preview(data: &Archive, run: &CampaignRuntime<'_>) -> Result<Self> {
        Self::rebuild(data, run, &[run.ticks().max(1)], &[])
    }

    pub(super) fn rebuild(
        data: &Archive,
        run: &CampaignRuntime<'_>,
        boundaries: &[u32],
        orders: &[Order],
    ) -> Result<Self> {
        Self::settled(data, run, boundaries, orders, &Flights::default())
    }

    pub(super) fn settled(
        data: &Archive,
        run: &CampaignRuntime<'_>,
        boundaries: &[u32],
        orders: &[Order],
        flights: &Flights,
    ) -> Result<Self> {
        if run.ended()
            && orders
                .iter()
                .any(|o| usize::from(o.after) + 1 == boundaries.len())
        {
            return Err("research order after campaign completion".into());
        }
        let player = run
            .base_home()
            .ok_or("campaign has no supported home base")?;
        let params = data.parameters()?;
        let labs = BaseLab::counts(&run.starting_labs(data, &params)?, player);
        // UCS starts at tick zero. Let the base initialize on a private
        // copy before scheduling its first order. Keep the campaign
        // clock unchanged and charge only from tick two.
        let mut run = run.clone();
        if run.ticks() == 0 {
            run.tick()?;
        }
        // Level zero runs before the auxiliary levels. A stable sort
        // preserves that order and each script's native call order.
        let mut events = Vec::new();
        for &(tick, slot) in run.surface_openings() {
            for effect in run.surface_research(data, slot)? {
                events.push(ResearchEvent { tick, effect });
            }
        }
        events.extend(run.research_events(data, player)?);
        events.sort_by_key(|event| event.tick);
        let mut events = events.into_iter().peekable();
        let mut state = Self {
            queue: Queue::new(player, Mode::Campaign)?,
            stock: flights.stock,
            credits: [0; 4],
            unknown: Default::default(),
        };
        state.queue.set_labs(labs);
        let level = usize::from(player);
        let mut tick = 0;
        let mut orders = orders.iter().peekable();
        for (n, &until) in boundaries.iter().enumerate() {
            // Players pay before scripts run. Orders at a victory
            // boundary take effect after the last committed tick.
            while tick <= until {
                if tick != 0 {
                    state.queue.tick(labs, &mut state.credits);
                }
                while events.peek().is_some_and(|e| e.tick == tick) {
                    match events.next().ok_or("missing base event")?.effect {
                        ResearchEffect::SetCash(cash) => state.credits[level] = cash,
                        ResearchEffect::AddCash(cash) => {
                            state.credits[level] = state.credits[level]
                                .checked_add(cash)
                                .ok_or("base balance overflow")?
                        }
                        ResearchEffect::Grant(name) => {
                            if let Some(item) = params.research_named(&name) {
                                state.queue.grant(params.research_items(), item.id)?;
                            } else {
                                state.unknown.insert(name);
                            }
                        }
                        ResearchEffect::Enable(name, on) => {
                            if let Some(item) = params.research_named(&name) {
                                state
                                    .queue
                                    .set_enabled(params.research_items(), item.id, on)?;
                            } else {
                                state.unknown.insert(name);
                            }
                        }
                    }
                }
                // A launch spends the balance left after the selection
                // tick. Only undelivered cargo returns at teardown.
                flights.settle(tick, &mut state.credits[level])?;
                tick += 1;
            }
            while orders.peek().is_some_and(|o| usize::from(o.after) == n) {
                orders
                    .next()
                    .ok_or("missing research order")?
                    .action
                    .apply(&mut state, params.research_items())?;
            }
        }
        if flights.trips.last().is_some_and(|trip| trip.end >= tick) {
            return Err("shipment outside campaign".into());
        }
        if events.next().is_some() || orders.next().is_some() {
            return Err("research event outside campaign".into());
        }
        Ok(state)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn unloaded_home_placements_are_never_reissued() {
        let both = Stock::default();
        assert_eq!(both.after(2, 2).unwrap(), both);
        let partial = both.after(2, 1).unwrap();
        let single = both.after(1, 0).unwrap();
        assert_eq!(partial.available().collect::<Vec<_>>(), [0]);
        assert_eq!(single.available().collect::<Vec<_>>(), [1]);
        for remaining in [partial, single] {
            assert!(remaining.after(2, 2).is_err());
            assert!(remaining.after(1, 2).is_err());
            assert_eq!(remaining.after(1, 1).unwrap(), remaining);
            assert!(remaining.after(1, 0).unwrap().after(1, 1).is_err());
        }
    }

    #[test]
    fn carrier_only_flights_charge_no_money_and_reject_reuse() {
        let mut flights = Flights::default();
        let trip = Flight {
            slot: 2,
            launch: 1,
            end: 600,
            amount: 0,
            pending: 0,
            carriers: 2,
            aboard: 1,
        };
        flights.push(trip).unwrap();
        let next = Flight {
            slot: 4,
            launch: 601,
            end: 1200,
            ..trip
        };
        assert!(flights.push(next).is_err());
        assert!(
            flights
                .push(Flight {
                    amount: 100,
                    pending: 0,
                    carriers: 1,
                    ..next
                })
                .is_err()
        );
        flights
            .push(Flight {
                carriers: 1,
                aboard: 0,
                ..next
            })
            .unwrap();
        assert_eq!(flights.stock.available().count(), 0);
        let mut cash = 0;
        for tick in [1, 600, 601, 1200] {
            flights.settle(tick, &mut cash).unwrap();
        }
        assert_eq!(cash, 0);
    }

    #[test]
    fn refunds_and_new_reservations_follow_mission_order() {
        let first = Flight {
            slot: 6,
            launch: 5,
            end: 20,
            amount: 3000,
            pending: 3000,
            carriers: 0,
            aboard: 0,
        };
        let second = Flight {
            slot: 4,
            launch: 20,
            end: 40,
            amount: 4000,
            pending: 0,
            carriers: 0,
            aboard: 0,
        };
        let mut trips = Flights::default();
        trips.push(first).unwrap();
        for bad in [
            Flight { slot: 6, ..second },
            Flight {
                launch: 19,
                ..second
            },
            Flight { end: 19, ..second },
            Flight {
                amount: 5001,
                ..second
            },
            Flight {
                pending: 500,
                ..second
            },
        ] {
            assert!(trips.push(bad).is_err());
        }
        trips.push(second).unwrap();
        let mut cash = 4500;
        for tick in 0..=50 {
            trips.settle(tick, &mut cash).unwrap();
            assert_eq!(
                cash,
                match tick {
                    0..5 => 4500,
                    5..20 => 1500,
                    _ => 500,
                }
            );
        }
        let mut cash = 2999;
        assert!(trips.settle(5, &mut cash).is_err());
        assert_eq!(cash, 2999);
    }

    #[test]
    fn reserve_only_available_funds_and_return_only_pending_cargo() {
        for pending in [0, 5000] {
            let trip = Flight {
                slot: 4,
                launch: 12,
                amount: 5000,
                end: 200,
                pending,
                carriers: 0,
                aboard: 0,
            };
            let mut short = 4999;
            assert!(trip.settle(12, &mut short).is_err());
            assert_eq!(short, 4999);
            let mut wallet = 5250;
            for tick in 0..=210 {
                if tick == 200 {
                    // The script pays the unspent tactical balance before
                    // teardown. Delivered money is already in this sum.
                    wallet += 850;
                }
                trip.settle(tick, &mut wallet).unwrap();
                let expected = match tick {
                    0..12 => 5250,
                    12..200 => 250,
                    _ => 1100 + pending,
                };
                assert_eq!(wallet, expected);
            }
        }
    }
}
