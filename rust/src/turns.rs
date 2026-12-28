//! Lockstep orders (src/turnqueue.cpp, docs/NETPLAY.md).
//!
//! The host decides the boundary of each turn. Within it, commands run in
//! machine and then sequence order. A sequence belongs to one command for
//! its whole life, including retransmission and change of host. All counters
//! start at zero. A turn can be empty.
//!
//! The caller binds sockets to player slots and agrees on a committed
//! prefix before takeover. Transport timing never enters a replica.
//! The current TCP client requires trusted peers.

use std::collections::{BTreeMap, VecDeque};
use std::fmt;

pub(crate) const MACHINES: usize = 16;
const TURN_WINDOW: u32 = 64;
pub const ORDERS_PER_MACHINE: u32 = 256;
// A new host may take back the entire window of unplayed turns at once.
const PENDING_PER_MACHINE: u32 = TURN_WINDOW * ORDERS_PER_MACHINE;

#[derive(Clone, Copy, Debug, PartialEq, Eq, PartialOrd, Ord)]
pub struct MachineId(pub u8);

#[derive(Clone, Copy, Debug, PartialEq, Eq, PartialOrd, Ord)]
pub struct TurnNo(pub u32);

#[derive(Clone, Copy, Debug, PartialEq, Eq, PartialOrd, Ord)]
pub struct OrderNo(pub u32);

#[derive(Clone, Copy, Debug, PartialEq, Eq, PartialOrd, Ord)]
pub struct OrderKey {
    pub machine: MachineId,
    pub sequence: OrderNo,
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Order<C> {
    pub key: OrderKey,
    pub command: C,
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Turn<C> {
    pub number: TurnNo,
    pub orders: Vec<Order<C>>,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Error {
    MachineCount,
    InvalidCheckpoint,
    UnknownMachine(MachineId),
    Exhausted,
    OutsideWindow,
    ConflictingOrder(OrderKey),
    ConflictingTurn(TurnNo),
    Unordered(OrderKey),
    SequenceGap(OrderKey),
    TurnGap(TurnNo),
}

impl fmt::Display for Error {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::MachineCount => write!(f, "expected 1 to {MACHINES} machines"),
            Self::InvalidCheckpoint => {
                write!(f, "order count exceeds the committed turns' capacity")
            }
            Self::UnknownMachine(m) => write!(f, "unknown machine {}", m.0),
            Self::Exhausted => write!(f, "turn or order number exhausted"),
            Self::OutsideWindow => write!(f, "queue window exceeded"),
            Self::ConflictingOrder(k) => write!(f, "conflicting order {k:?}"),
            Self::ConflictingTurn(t) => write!(f, "conflicting turn {}", t.0),
            Self::Unordered(k) => write!(f, "duplicate or unordered key {k:?}"),
            Self::SequenceGap(k) => write!(f, "unexpected sequence at {k:?}"),
            Self::TurnGap(t) => write!(f, "missing turn {}", t.0),
        }
    }
}

impl std::error::Error for Error {}

/// One per local machine. Resend a previously issued order by its original key.
pub struct OrderSource {
    next: OrderKey,
}

impl OrderSource {
    pub fn new(machine: MachineId, sequence: OrderNo) -> Result<Self, Error> {
        if usize::from(machine.0) >= MACHINES {
            return Err(Error::UnknownMachine(machine));
        }
        Ok(Self {
            next: OrderKey { machine, sequence },
        })
    }

    pub fn issue<C>(&mut self, command: C) -> Result<Order<C>, Error> {
        let key = self.next;
        self.next.sequence.0 = key.sequence.0.checked_add(1).ok_or(Error::Exhausted)?;
        Ok(Order { key, command })
    }
}

// Keep a bounded history to diagnose conflicting retransmissions. Older
// duplicates, including those before a checkpoint, are ignored by number.
#[derive(Clone)]
struct Log<C> {
    next: TurnNo,
    sequences: Vec<OrderNo>,
    recent: VecDeque<Turn<C>>,
}

impl<C: Clone + Eq> Log<C> {
    fn resume(next: TurnNo, sequences: &[OrderNo]) -> Result<Self, Error> {
        if !(1..=MACHINES).contains(&sequences.len()) {
            return Err(Error::MachineCount);
        }
        let limit = next.0.saturating_mul(ORDERS_PER_MACHINE);
        if sequences.iter().any(|n| n.0 > limit) {
            return Err(Error::InvalidCheckpoint);
        }
        Ok(Self {
            next,
            sequences: sequences.to_vec(),
            recent: VecDeque::new(),
        })
    }

    fn sequence(&self, machine: MachineId) -> Result<OrderNo, Error> {
        self.sequences
            .get(usize::from(machine.0))
            .copied()
            .ok_or(Error::UnknownMachine(machine))
    }

    // Check shape even for a turn ahead of a gap. Only its predecessor
    // determines the expected first order number of each machine.
    fn is_new(&self, turn: &Turn<C>) -> Result<bool, Error> {
        if turn.number < self.next {
            if self
                .recent
                .iter()
                .any(|t| t.number == turn.number && t != turn)
            {
                return Err(Error::ConflictingTurn(turn.number));
            }
            return Ok(false);
        }
        if turn.number.0 == u32::MAX {
            return Err(Error::Exhausted);
        }
        if turn.number.0 - self.next.0 >= TURN_WINDOW {
            return Err(Error::OutsideWindow);
        }
        let mut previous = None;
        let mut count = [0u32; MACHINES];
        for order in &turn.orders {
            let key = order.key;
            self.sequence(key.machine)?;
            if key.sequence.0 == u32::MAX {
                return Err(Error::Exhausted);
            }
            if previous.is_some_and(|p| p >= key) {
                return Err(Error::Unordered(key));
            }
            previous = Some(key);
            let n = &mut count[usize::from(key.machine.0)];
            *n += 1;
            if *n > ORDERS_PER_MACHINE {
                return Err(Error::OutsideWindow);
            }
        }
        Ok(true)
    }

    // Only for turns checked by is_new. Validate every order before committing
    // any cursor so a rejected turn can be replaced by a valid retransmission.
    fn append(&mut self, turn: &Turn<C>) -> Result<(), Error> {
        if turn.number != self.next {
            return Err(Error::TurnGap(self.next));
        }
        let mut sequences = self.sequences.clone();
        for order in &turn.orders {
            let expected = &mut sequences[usize::from(order.key.machine.0)];
            if *expected != order.key.sequence {
                return Err(Error::SequenceGap(order.key));
            }
            expected.0 += 1;
        }
        self.sequences = sequences;
        self.next.0 += 1;
        if self.recent.len() == TURN_WINDOW as usize {
            self.recent.pop_front();
        }
        self.recent.push_back(turn.clone());
        Ok(())
    }
}

/// Assigns contiguous machine inputs to turns. A gap delays only its owner.
pub struct Host<C> {
    log: Log<C>,
    pending: BTreeMap<OrderKey, C>,
}

impl<C: Clone + Eq> Host<C> {
    pub fn new(machine_count: u8) -> Result<Self, Error> {
        Self::resume(TurnNo(0), &vec![OrderNo(0); usize::from(machine_count)])
    }

    pub fn resume(next_turn: TurnNo, next_sequences: &[OrderNo]) -> Result<Self, Error> {
        Ok(Self {
            log: Log::resume(next_turn, next_sequences)?,
            pending: BTreeMap::new(),
        })
    }

    /// A repeated key can never add a second command. Returns true on insertion.
    pub fn submit(&mut self, order: Order<C>) -> Result<bool, Error> {
        let Order { key, command } = order;
        let expected = self.log.sequence(key.machine)?;
        if key.sequence < expected {
            let mut assigned = self.log.recent.iter().flat_map(|t| &t.orders);
            if assigned.any(|old| old.key == key && old.command != command) {
                return Err(Error::ConflictingOrder(key));
            }
            return Ok(false);
        }
        // u32::MAX is the exhausted cursor. Even the next valid sequence
        // must fit in one of the remaining turns before we accept it.
        let remaining = (u32::MAX - self.log.next.0).saturating_mul(ORDERS_PER_MACHINE);
        let ahead = key.sequence.0 - expected.0;
        if key.sequence.0 == u32::MAX || ahead >= remaining {
            return Err(Error::Exhausted);
        }
        if ahead >= PENDING_PER_MACHINE {
            return Err(Error::OutsideWindow);
        }
        if let Some(old) = self.pending.get(&key) {
            return if *old == command {
                Ok(false)
            } else {
                Err(Error::ConflictingOrder(key))
            };
        }
        self.pending.insert(key, command);
        Ok(true)
    }

    pub fn seal(&mut self) -> Result<Turn<C>, Error> {
        let mut turn = Turn {
            number: self.log.next,
            orders: Vec::new(),
        };
        let later_capacity = (u32::MAX - turn.number.0)
            .saturating_sub(1)
            .saturating_mul(ORDERS_PER_MACHINE);
        let mut sequences = self.log.sequences.clone();
        for (&key, command) in &self.pending {
            let slot = usize::from(key.machine.0);
            let expected = &mut sequences[slot];
            if *expected == key.sequence
                && expected.0 - self.log.sequences[slot].0 < ORDERS_PER_MACHINE
            {
                turn.orders.push(Order {
                    key,
                    command: command.clone(),
                });
                expected.0 += 1;
            } else if key.sequence.0 - expected.0 >= later_capacity {
                // A gap would leave too few turns for an already accepted
                // input. Keep the entire turn pending until the gap closes.
                return Err(Error::Exhausted);
            }
        }
        self.log.is_new(&turn)?;
        self.log.append(&turn)?;
        for order in &turn.orders {
            self.pending.remove(&order.key);
        }
        Ok(turn)
    }

    /// The transport can retransmit recent turns without resealing them.
    pub fn sent(&self, number: TurnNo) -> Option<&Turn<C>> {
        self.log.recent.iter().find(|turn| turn.number == number)
    }
}

/// Buffers late or reordered turns. Only pop advances the checkpoint.
pub struct Replica<C> {
    log: Log<C>,
    waiting: BTreeMap<TurnNo, Turn<C>>,
}

impl<C: Clone + Eq> Replica<C> {
    pub fn new(machine_count: u8) -> Result<Self, Error> {
        Self::resume(TurnNo(0), &vec![OrderNo(0); usize::from(machine_count)])
    }

    /// Restore the consumed prefix. Re-send any outstanding turns after resume.
    pub fn resume(next_turn: TurnNo, next_sequences: &[OrderNo]) -> Result<Self, Error> {
        Ok(Self {
            log: Log::resume(next_turn, next_sequences)?,
            waiting: BTreeMap::new(),
        })
    }

    pub fn next_turn(&self) -> TurnNo {
        self.log.next
    }

    pub fn next_sequences(&self) -> &[OrderNo] {
        &self.log.sequences
    }

    pub fn receive(&mut self, turn: Turn<C>) -> Result<bool, Error> {
        if !self.log.is_new(&turn)? {
            return Ok(false);
        }
        if let Some(old) = self.waiting.get(&turn.number) {
            return if *old == turn {
                Ok(false)
            } else {
                Err(Error::ConflictingTurn(turn.number))
            };
        }
        self.waiting.insert(turn.number, turn);
        Ok(true)
    }

    /// A missing turn stalls the simulation. An empty turn advances it.
    pub fn pop(&mut self) -> Result<Option<Turn<C>>, Error> {
        let Some(turn) = self.waiting.remove(&self.log.next) else {
            return Ok(None);
        };
        self.log.append(&turn)?;
        Ok(Some(turn))
    }

    /// At a host change, discard speculative turns. Their owners report their
    /// own orders along with any inputs still in flight, using the same keys.
    pub fn take_back(&mut self, own: MachineId) -> Result<Vec<Order<C>>, Error> {
        self.log.sequence(own)?;
        Ok(std::mem::take(&mut self.waiting)
            .into_values()
            .flat_map(|t| t.orders)
            .filter(|order| order.key.machine == own)
            .collect())
    }

    /// Adopt the agreed committed turns in order before merging pending inputs
    /// from every machine. The local replica must still play any missed turns.
    /// A bad report leaves the replica untouched.
    pub fn promote(
        &self,
        committed: &[Turn<C>],
        pending: impl IntoIterator<Item = Order<C>>,
    ) -> Result<Host<C>, Error> {
        let mut host = Host {
            log: self.log.clone(),
            pending: BTreeMap::new(),
        };
        for turn in committed {
            if host.log.is_new(turn)? {
                host.log.append(turn)?;
            }
        }
        for order in pending {
            host.submit(order)?;
        }
        Ok(host)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn order(machine: u8, sequence: u32, command: u8) -> Order<u8> {
        Order {
            key: OrderKey {
                machine: MachineId(machine),
                sequence: OrderNo(sequence),
            },
            command,
        }
    }

    fn turn(number: u32, orders: Vec<Order<u8>>) -> Turn<u8> {
        Turn {
            number: TurnNo(number),
            orders,
        }
    }

    #[test]
    fn arrival_order_cannot_break_ties() {
        let orders = [order(0, 0, 1), order(0, 1, 2), order(1, 0, 3)];
        for permutation in [
            [0, 1, 2],
            [0, 2, 1],
            [1, 0, 2],
            [1, 2, 0],
            [2, 0, 1],
            [2, 1, 0],
        ] {
            let mut host = Host::new(2).unwrap();
            for i in permutation {
                assert_eq!(host.submit(orders[i].clone()), Ok(true));
                assert_eq!(host.submit(orders[i].clone()), Ok(false));
            }
            assert_eq!(host.seal(), Ok(turn(0, orders.to_vec())));
            assert_eq!(host.seal(), Ok(turn(1, vec![])));
        }
    }

    #[test]
    fn missing_order_blocks_its_owner_and_missing_turn_blocks_everyone() {
        let mut host = Host::new(2).unwrap();
        host.submit(order(1, 1, 3)).unwrap();
        host.submit(order(0, 0, 1)).unwrap();
        let first = host.seal().unwrap();
        assert_eq!(first, turn(0, vec![order(0, 0, 1)]));
        let empty = host.seal().unwrap();
        assert!(empty.orders.is_empty());
        host.submit(order(1, 0, 2)).unwrap();
        let last = host.seal().unwrap();
        assert_eq!(last, turn(2, vec![order(1, 0, 2), order(1, 1, 3)]));

        let mut follower = Replica::new(2).unwrap();
        follower.receive(last.clone()).unwrap();
        assert_eq!(follower.receive(last.clone()), Ok(false));
        assert_eq!(follower.pop(), Ok(None));
        follower.receive(first.clone()).unwrap();
        assert_eq!(follower.pop(), Ok(Some(first.clone())));
        assert_eq!(follower.pop(), Ok(None));
        assert_eq!(follower.receive(first), Ok(false));
        follower
            .receive(host.sent(TurnNo(1)).unwrap().clone())
            .unwrap();
        assert_eq!(follower.pop(), Ok(Some(empty)));
        assert_eq!(follower.pop(), Ok(Some(last)));
        assert_eq!(follower.next_sequences(), &[OrderNo(1), OrderNo(2)]);
    }

    #[test]
    fn conflicting_retransmission_never_replaces_the_original() {
        let mut host = Host::new(1).unwrap();
        let mut peer = Replica::new(1).unwrap();
        let bad = order(0, 0, 2);
        host.submit(order(0, 0, 1)).unwrap();
        let conflict = Err(Error::ConflictingOrder(bad.key));
        assert_eq!(host.submit(bad.clone()), conflict);
        let original = host.seal().unwrap();
        assert_eq!(host.submit(bad.clone()), conflict);
        peer.receive(original.clone()).unwrap();
        let fake = turn(0, vec![bad]);
        assert_eq!(
            peer.receive(fake.clone()),
            Err(Error::ConflictingTurn(TurnNo(0)))
        );
        assert_eq!(peer.pop(), Ok(Some(original)));
        assert_eq!(peer.receive(fake), Err(Error::ConflictingTurn(TurnNo(0))));
    }

    #[test]
    fn invalid_orders_do_not_partially_advance_a_replica() {
        let mut peer = Replica::new(2).unwrap();
        let a = order(0, 0, 1);
        let b = order(1, 0, 2);
        for invalid in [vec![a.clone(), a.clone()], vec![b.clone(), a.clone()]] {
            assert_eq!(peer.receive(turn(0, invalid)), Err(Error::Unordered(a.key)));
        }
        let gap = order(1, 1, 3);
        peer.receive(turn(0, vec![a.clone(), gap.clone()])).unwrap();
        assert_eq!(peer.pop(), Err(Error::SequenceGap(gap.key)));
        assert_eq!(peer.next_turn(), TurnNo(0));
        assert_eq!(peer.next_sequences(), &[OrderNo(0); 2]);
        peer.receive(turn(0, vec![a.clone(), b])).unwrap();
        peer.pop().unwrap().unwrap();
        let mut resumed = Replica::resume(peer.next_turn(), peer.next_sequences()).unwrap();
        resumed.receive(turn(1, vec![a.clone()])).unwrap();
        assert_eq!(resumed.pop(), Err(Error::SequenceGap(a.key)));
        assert_eq!(resumed.next_sequences(), peer.next_sequences());
    }

    // "twice" and "own" in port/tests/turns/made_games.h. The new host
    // learns of a committed turn from a peer and an earlier pending report
    // from the command's owner. Both peers must play the command exactly once.
    #[test]
    fn twice() {
        let mut new_host = Replica::new(3).unwrap();
        let mut owner = Replica::new(3).unwrap();
        let first = order(2, 0, 1);
        let committed = turn(0, vec![first.clone()]);
        let report = [first.clone(), first.clone()];
        let mut host = new_host
            .promote(std::slice::from_ref(&committed), report)
            .unwrap();
        assert_eq!(new_host.next_turn(), TurnNo(0));
        assert_eq!(host.submit(first), Ok(false));
        host.submit(order(2, 1, 2)).unwrap();
        let next = host.seal().unwrap();
        assert_eq!(next, turn(1, vec![order(2, 1, 2)]));
        for peer in [&mut new_host, &mut owner] {
            peer.receive(next.clone()).unwrap();
            peer.receive(host.sent(TurnNo(0)).unwrap().clone()).unwrap();
            assert_eq!(peer.pop(), Ok(Some(committed.clone())));
            assert_eq!(peer.pop(), Ok(Some(next.clone())));
            assert_eq!(peer.pop(), Ok(None));
        }
    }

    // "numbers", "owner" and "place". Three orders issued at once survive
    // the change of host. A fourth in flight cannot pass the earlier ones.
    #[test]
    fn numbers() {
        let mut source = OrderSource::new(MachineId(2), OrderNo(0)).unwrap();
        let earlier: Vec<_> = (1..=3).map(|n| source.issue(n).unwrap()).collect();
        let mut speculative = vec![order(1, 0, 7)];
        speculative.extend_from_slice(&earlier);
        let mut peer = Replica::new(4).unwrap();
        peer.receive(turn(0, speculative)).unwrap();
        let mut pending = vec![source.issue(4).unwrap()];
        pending.extend(peer.take_back(MachineId(2)).unwrap());
        assert_eq!(peer.pop(), Ok(None));
        let mut host = peer.promote(&[], pending).unwrap();
        let mut expected = earlier;
        expected.push(order(2, 3, 4));
        assert_eq!(host.seal(), Ok(turn(0, expected)));
        host.submit(source.issue(5).unwrap()).unwrap();
        assert_eq!(host.seal(), Ok(turn(1, vec![order(2, 4, 5)])));
    }

    // "again". A bogus number must not discard another pending order of
    // the same player. The original report remains available for retry.
    #[test]
    fn again() {
        let peer = Replica::new(4).unwrap();
        let pending = [order(2, 0, 1), order(3, 0, 2)];
        let bogus = order(2, 9, 3);
        let rejected = peer.promote(&[turn(0, vec![bogus.clone()])], pending.clone());
        assert_eq!(rejected.err(), Some(Error::SequenceGap(bogus.key)));
        let mut host = peer.promote(&[], pending.clone()).unwrap();
        assert_eq!(host.seal(), Ok(turn(0, pending.to_vec())));
    }

    #[test]
    fn taking_back_two_turns_preserves_every_order_and_respects_turn_size() {
        let mut peer = Replica::new(1).unwrap();
        let batch = |n| {
            turn(
                n,
                (0..ORDERS_PER_MACHINE)
                    .map(|i| order(0, n * ORDERS_PER_MACHINE + i, 1))
                    .collect(),
            )
        };
        peer.receive(batch(1)).unwrap();
        peer.receive(batch(0)).unwrap();
        let pending = peer.take_back(MachineId(0)).unwrap();
        let mut host = peer.promote(&[], pending).unwrap();
        assert_eq!(host.seal(), Ok(batch(0)));
        assert_eq!(host.seal(), Ok(batch(1)));
        assert_eq!(host.seal(), Ok(turn(2, vec![])));
    }

    #[test]
    fn sealing_cannot_strand_a_gapped_order_at_the_turn_limit() {
        let last = u32::MAX - 1;
        let mut host = Host::resume(TurnNo(last - 1), &[OrderNo(0); 2]).unwrap();
        let tail = order(1, ORDERS_PER_MACHINE, 3);
        host.submit(order(0, 0, 1)).unwrap();
        host.submit(tail.clone()).unwrap();
        // Slot 1 must send at least one command this turn. A failed
        // seal must leave slot 0's command and both cursors untouched.
        assert_eq!(host.seal(), Err(Error::Exhausted));
        assert_eq!(host.submit(tail.clone()), Ok(false));
        assert_eq!(host.sent(TurnNo(last - 1)), None);
        host.submit(order(1, 0, 2)).unwrap();
        assert_eq!(
            host.seal(),
            Ok(turn(last - 1, vec![order(0, 0, 1), order(1, 0, 2)]))
        );
        assert_eq!(host.seal(), Err(Error::Exhausted));
        assert_eq!(host.submit(tail.clone()), Ok(false));
        let mut orders = Vec::new();
        for n in 1..ORDERS_PER_MACHINE {
            orders.push(order(1, n, 2));
            host.submit(order(1, n, 2)).unwrap();
        }
        orders.push(tail);
        assert_eq!(host.seal(), Ok(turn(last, orders)));
        assert_eq!(host.seal(), Err(Error::Exhausted));
    }

    #[test]
    fn last_turn_accepts_exactly_its_capacity_and_keeps_deduplicating() {
        let mut host = Host::resume(TurnNo(u32::MAX - 1), &[OrderNo(10)]).unwrap();
        let end = 10 + ORDERS_PER_MACHINE;
        assert_eq!(host.submit(order(0, end, 1)), Err(Error::Exhausted));
        for n in (10..end).rev() {
            assert_eq!(host.submit(order(0, n, 1)), Ok(true));
        }
        assert_eq!(
            host.seal().unwrap().orders.len(),
            ORDERS_PER_MACHINE as usize
        );
        assert_eq!(host.submit(order(0, end - 1, 1)), Ok(false));
        assert_eq!(host.submit(order(0, 0, 2)), Ok(false));
        assert_eq!(host.submit(order(0, end, 1)), Err(Error::Exhausted));
        assert_eq!(host.seal(), Err(Error::Exhausted));
    }

    #[test]
    fn bounds_and_counter_exhaustion_are_explicit() {
        assert_eq!(
            Replica::<u8>::resume(TurnNo(1), &[OrderNo(ORDERS_PER_MACHINE + 1)]).err(),
            Some(Error::InvalidCheckpoint)
        );
        for count in [0, 17, 255] {
            assert_eq!(Host::<u8>::new(count).err(), Some(Error::MachineCount));
            assert_eq!(Replica::<u8>::new(count).err(), Some(Error::MachineCount));
        }
        let mut peer = Replica::new(1).unwrap();
        assert_eq!(
            peer.receive(turn(TURN_WINDOW, vec![])),
            Err(Error::OutsideWindow)
        );
        let mut host = Host::new(1).unwrap();
        assert_eq!(
            host.submit(order(255, 0, 1)),
            Err(Error::UnknownMachine(MachineId(255)))
        );
        assert_eq!(
            host.submit(order(0, PENDING_PER_MACHINE, 1)),
            Err(Error::OutsideWindow)
        );

        let mut host = Host::resume(TurnNo(u32::MAX - 1), &[OrderNo(u32::MAX - 1)]).unwrap();
        let mut source = OrderSource::new(MachineId(0), OrderNo(u32::MAX - 1)).unwrap();
        host.submit(source.issue(1u8).unwrap()).unwrap();
        assert_eq!(source.issue(2u8), Err(Error::Exhausted));
        host.seal().unwrap();
        assert_eq!(host.submit(order(0, u32::MAX, 2)), Err(Error::Exhausted));
        assert_eq!(host.seal(), Err(Error::Exhausted));
    }
}
