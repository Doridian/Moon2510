//! Per-player research. The caller supplies the same PAR definitions for
//! each command, then the four maps' live budgets and lab counts each tick.
//! Entries store IDs and the selected price and duration, never references
//! to a map, UI command or PAR buffer. Only one project runs at a time.
mod snapshot;

use crate::parameters::Research;
use std::{collections::BTreeSet, fmt};

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Mode {
    Campaign,
    Skirmish,
}

impl Mode {
    fn terms(self, it: &Research) -> (u32, u32) {
        match self {
            Self::Campaign => (it.campaign_cost, it.campaign_ticks),
            Self::Skirmish => (it.skirmish_cost, it.skirmish_ticks),
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Error {
    InvalidRace,
    Unknown(u32),
    Disabled(u32),
    Cycle(u32),
    RefundOverflow,
    InvalidCatalog,
}

impl fmt::Display for Error {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::InvalidCatalog => f.write_str("oversized or changed research definitions"),
            Self::InvalidRace => f.write_str("invalid research faction"),
            Self::Unknown(id) => write!(f, "unknown research item {id}"),
            Self::Disabled(id) => write!(f, "research item {id} is unavailable"),
            Self::Cycle(id) => write!(f, "research prerequisite cycle at {id}"),
            Self::RefundOverflow => f.write_str("research refund exceeds credit limit"),
        }
    }
}
impl std::error::Error for Error {}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Entry {
    pub id: u32,
    pub cost: u32,
    pub whole_time: u32,
    pub time_left: u32,
    pub paid_by_level: [u32; 4],
    pub held: bool,
    prerequisites: Vec<u32>,
}

impl Entry {
    pub fn paid(&self) -> u32 {
        self.paid_by_level.iter().sum()
    }
    pub fn prerequisites(&self) -> &[u32] {
        &self.prerequisites
    }

    // Player::pay_for_research. Each round uses the amount at its start.
    // Give each participating map at least one credit of the bill, capped
    // by the unpaid balance even if rounding would overcharge the last map.
    fn pay(
        &mut self,
        mut amount: u32,
        labs: [u16; 4],
        credits: &mut [u32; 4],
        first: bool,
    ) -> bool {
        let total = u64::from(count(labs));
        for _ in 0..10 {
            let round = u64::from(amount);
            let mut full = false;
            for i in 0..4 {
                let level = if first { i } else { 3 - i };
                if labs[level] == 0 {
                    continue;
                }
                let share = ((u64::from(labs[level]) * round / total) as u32).clamp(1, amount);
                let paid = share.min(credits[level]);
                credits[level] -= paid;
                self.paid_by_level[level] += paid;
                full |= paid == share;
                amount -= paid;
                if amount == 0 {
                    return true;
                }
            }
            if !full {
                break;
            }
        }
        false
    }
}

fn count(labs: [u16; 4]) -> u32 {
    labs.into_iter().map(u32::from).sum()
}
// g_research_rates, expressed in hundredths. Each rate change truncates.
fn rate(labs: [u16; 4]) -> u32 {
    match count(labs) {
        0 | 1 => 100,
        2 => 85,
        _ => 70,
    }
}
fn scale(t: u32, old: u32, new: u32) -> u32 {
    (u64::from(t) * u64::from(new) / u64::from(old)) as u32
}

fn item(items: &[Research], id: u32) -> Result<&Research, Error> {
    items
        .get(id as usize)
        .filter(|it| it.id == id)
        .ok_or(Error::Unknown(id))
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Queue {
    catalog: u64,
    race: u8,
    mode: Mode,
    granted: BTreeSet<u32>,
    disabled: BTreeSet<u32>,
    entries: Vec<Entry>,
    current: Option<u32>,
    paused: bool,
    labs: [u16; 4],
    payment: u32,
    countdown: u8,
    first: bool,
    short: bool,
}

impl Queue {
    pub fn new(race: u8, mode: Mode) -> Result<Self, Error> {
        if !(1..=3).contains(&race) {
            return Err(Error::InvalidRace);
        }
        Ok(Self {
            catalog: 0,
            race,
            mode,
            granted: BTreeSet::new(),
            disabled: BTreeSet::new(),
            entries: vec![],
            current: None,
            paused: false,
            labs: [0; 4],
            payment: 0,
            countdown: 0,
            first: false,
            short: false,
        })
    }
    pub fn race(&self) -> u8 {
        self.race
    }
    pub fn mode(&self) -> Mode {
        self.mode
    }
    pub fn labs(&self) -> [u16; 4] {
        self.labs
    }
    pub fn entries(&self) -> &[Entry] {
        &self.entries
    }
    pub fn current(&self) -> Option<&Entry> {
        let id = self.current?;
        self.entries.iter().find(|e| e.id == id)
    }
    pub fn granted(&self) -> impl Iterator<Item = u32> + '_ {
        self.granted.iter().copied()
    }
    pub fn has(&self, id: u32) -> bool {
        self.granted.contains(&id)
    }
    pub fn payment_short(&self) -> bool {
        self.short
    }
    pub fn paused(&self) -> bool {
        self.paused
    }
    pub fn set_paused(&mut self, value: bool) {
        self.paused = value;
    }

    /// Direct eligibility. An enabled item can still require prerequisites.
    pub fn is_enabled(&self, items: &[Research], id: u32) -> bool {
        item(items, id).is_ok_and(|it| {
            (it.race == 0 || it.race == self.race)
                && !it.script_only()
                && !self.has(id)
                && !self.disabled.contains(&id)
        })
    }
    pub fn ready(&self, items: &[Research], id: u32) -> bool {
        self.is_enabled(items, id)
            && items[id as usize]
                .prerequisites
                .iter()
                .all(|&i| self.has(i))
    }

    /// EnableResearch affects future requests. Existing work stays queued.
    pub fn set_enabled(
        &mut self,
        items: &[Research],
        id: u32,
        enabled: bool,
    ) -> Result<bool, Error> {
        item(items, id)?;
        self.bind(items)?;
        if enabled {
            let removed = self.disabled.remove(&id);
            self.unbind_if_empty();
            Ok(removed)
        } else {
            Ok(self.disabled.insert(id))
        }
    }

    /// Explicit AddResearch bypasses prerequisites and faction/mission locks.
    /// Already paid amounts remain spent. Other queued items are unaffected.
    pub fn grant(&mut self, items: &[Research], id: u32) -> Result<bool, Error> {
        item(items, id)?;
        self.bind(items)?;
        if !self.granted.insert(id) {
            return Ok(false);
        }
        self.entries.retain(|e| e.id != id);
        if self.current == Some(id) || self.current.is_none() {
            self.begin();
        }
        Ok(true)
    }

    /// Resolve the entire dependency chain before inserting any of it,
    /// including on malformed cyclic data. Return the number of new entries.
    pub fn enqueue(&mut self, items: &[Research], id: u32) -> Result<usize, Error> {
        let mut scheduled: BTreeSet<_> = self.entries.iter().map(|e| e.id).collect();
        let mut visiting = BTreeSet::new();
        let mut stack = vec![(id, 0)];
        let mut add = vec![];
        while let Some((id, next)) = stack.pop() {
            if self.has(id) || scheduled.contains(&id) {
                continue;
            }
            let it = item(items, id)?;
            if next == 0 {
                if !self.is_enabled(items, id) {
                    return Err(Error::Disabled(id));
                }
                if !visiting.insert(id) {
                    return Err(Error::Cycle(id));
                }
            }
            if let Some(&need) = it.prerequisites.get(next) {
                stack.push((id, next + 1));
                stack.push((need, 0));
                continue;
            }
            visiting.remove(&id);
            scheduled.insert(id);
            let (cost, ticks) = self.mode.terms(it);
            let whole_time = scale(ticks, 100, rate(self.labs));
            add.push(Entry {
                id,
                cost,
                whole_time,
                time_left: whole_time,
                paid_by_level: [0; 4],
                prerequisites: it.prerequisites.clone(),
                held: false,
            });
        }
        let n = add.len();
        self.bind(items)?;
        self.entries.extend(add);
        if self.current.is_none() {
            self.begin();
        }
        Ok(n)
    }

    /// Also cancel dependent entries. Prerequisites always precede their
    /// dependents. Check every refund before changing the queue or a balance.
    pub fn cancel(&mut self, id: u32, credits: &mut [u32; 4]) -> Result<usize, Error> {
        let Some(start) = self.entries.iter().position(|e| e.id == id) else {
            return Ok(0);
        };
        let mut refund = *credits;
        let mut removed = BTreeSet::new();
        for entry in &self.entries[start..] {
            if entry.id == id || entry.prerequisites.iter().any(|n| removed.contains(n)) {
                removed.insert(entry.id);
                for (sum, paid) in refund.iter_mut().zip(entry.paid_by_level) {
                    *sum = sum.checked_add(paid).ok_or(Error::RefundOverflow)?;
                }
            }
        }
        *credits = refund;
        self.entries.retain(|e| !removed.contains(&e.id));
        if self.current.is_some_and(|n| removed.contains(&n)) {
            self.begin();
        }
        self.unbind_if_empty();
        Ok(removed.len())
    }

    /// Holding a prerequisite skips its dependents. Resuming an earlier
    /// eligible entry can preempt the active one without losing its progress.
    pub fn hold(&mut self, id: u32, held: bool) -> bool {
        let Some(index) = self.entries.iter().position(|e| e.id == id) else {
            return false;
        };
        if self.entries[index].held == held {
            return false;
        }
        self.entries[index].held = held;
        if self.current == Some(id)
            || !held
                && self
                    .current
                    .is_none_or(|active| self.entries[index + 1..].iter().any(|e| e.id == active))
        {
            self.begin();
        }
        true
    }

    fn begin(&mut self) {
        self.current = None;
        self.countdown = 0;
        self.payment = 0;
        self.short = false;
        if count(self.labs) == 0 {
            return;
        }
        if let Some(e) = self
            .entries
            .iter()
            .find(|e| !e.held && e.prerequisites.iter().all(|&id| self.has(id)))
        {
            self.current = Some(e.id);
            self.payment = (e.cost - e.paid()).div_ceil((e.time_left / 20).max(1));
        }
    }

    /// A lab change rescales queued and held work too. Use a separate
    /// call for each change if multiple labs open or close in one tick.
    pub fn set_labs(&mut self, labs: [u16; 4]) {
        if labs == self.labs {
            return;
        }
        let old = rate(self.labs);
        self.labs = labs;
        for e in &mut self.entries {
            e.whole_time = scale(e.whole_time, old, rate(labs));
            e.time_left = scale(e.time_left, old, rate(labs));
        }
        self.begin();
    }

    /// Advance one research tick and report a completed item, if any.
    /// The native post-decrement tests zero before decrementing, so the
    /// countdown reset to 20 schedules attempts on ticks 1, 22, 43, ...
    pub fn tick(&mut self, labs: [u16; 4], credits: &mut [u32; 4]) -> Option<u32> {
        self.set_labs(labs);
        if self.paused {
            return None;
        }
        let active = self.current?;
        let index = self.entries.iter().position(|e| e.id == active)?;
        let e = &mut self.entries[index];
        if self.countdown == 0 {
            self.first = !self.first;
            self.countdown = 20;
            self.short = false;
            let due = self.payment.min(e.cost - e.paid());
            if due > 0 {
                self.short = !e.pay(due, labs, credits, self.first);
                if !self.short && e.time_left < 19 && e.paid() < e.cost {
                    self.short = !e.pay(e.cost - e.paid(), labs, credits, self.first);
                }
            }
        } else {
            self.countdown -= 1;
        }
        // Allow two installments of credit. Cap before multiplying to
        // support every u32 duration and cost with deterministic u64 math.
        let paid = e.paid();
        if paid < e.cost {
            let time = u64::from(e.whole_time);
            let cost = u64::from(e.cost);
            let covered = (u64::from(paid) + 2 * u64::from(self.payment)).min(cost);
            if time - covered * time / cost > u64::from(e.time_left) {
                return None;
            }
        }
        e.time_left = e.time_left.saturating_sub(1);
        if e.time_left != 0 || paid != e.cost {
            return None;
        }
        self.entries.remove(index);
        self.granted.insert(active);
        self.begin();
        Some(active)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    pub(super) fn project(id: u32, prerequisites: &[u32]) -> Research {
        Research {
            id,
            race: 1,
            name: id.to_string(),
            kind: 0,
            prerequisites: prerequisites.to_vec(),
            campaign_cost: 100,
            skirmish_cost: 20,
            campaign_ticks: 100,
            skirmish_ticks: 20,
        }
    }
    fn player() -> Queue {
        Queue::new(1, Mode::Campaign).unwrap()
    }
    const LAB: [u16; 4] = [1, 0, 0, 0];

    #[test]
    fn forward_references_share_one_prerequisite_and_cancel_transitively() {
        let mut q = player();
        let items = [
            project(0, &[2, 1]),
            project(1, &[3]),
            project(2, &[3]),
            project(3, &[]),
            project(4, &[]),
        ];
        assert_eq!(q.enqueue(&items, 0), Ok(4));
        assert_eq!(q.enqueue(&items, 2), Ok(0));
        q.enqueue(&items, 4).unwrap();
        assert!(q.entries().iter().map(|e| e.id).eq([3, 2, 1, 0, 4]));
        let mut credits = [100; 4];
        q.tick(LAB, &mut credits);
        assert_eq!(q.current().unwrap().paid_by_level, [20, 0, 0, 0]);
        assert_eq!(q.cancel(3, &mut credits), Ok(4));
        assert_eq!(credits, [100; 4]);
        assert_eq!(q.current().unwrap().id, 4);
    }

    #[test]
    fn disabled_items_self_markers_and_explicit_unlocks() {
        let mut items = [
            project(0, &[1, 2]),
            project(1, &[]),
            project(2, &[2]),
            project(3, &[]),
        ];
        items[1].race = 0;
        items[3].race = 2;
        let mut q = player();
        assert!(!q.is_enabled(&items, 3));
        assert_eq!(q.enqueue(&items, 3), Err(Error::Disabled(3)));
        assert!(!q.is_enabled(&items, 2));
        assert_eq!(q.enqueue(&items, 0), Err(Error::Disabled(2)));
        assert!(q.entries().is_empty());
        q.set_enabled(&items, 1, false).unwrap();
        q.grant(&items, 2).unwrap();
        assert_eq!(q.enqueue(&items, 0), Err(Error::Disabled(1)));
        q.set_enabled(&items, 1, true).unwrap();
        assert_eq!(q.enqueue(&items, 0), Ok(2));
        let mut credits = [100; 4];
        q.tick(LAB, &mut credits);
        assert_eq!(q.grant(&items, 1), Ok(true));
        assert_eq!(q.grant(&items, 1), Ok(false));
        assert_eq!(credits[0], 80);
        assert!(q.granted().eq([1, 2]));
        assert!(q.ready(&items, 0));
        assert_eq!(q.current().unwrap().id, 0);
        assert!(!q.is_enabled(&items, 1));
    }

    #[test]
    fn cycles_and_missing_items_rejected_before_insertion() {
        let mut q = player();
        let items = [
            project(0, &[1, 2]),
            project(1, &[]),
            project(2, &[0]),
            project(3, &[4]),
        ];
        assert_eq!(q.enqueue(&items, 0), Err(Error::Cycle(0)));
        assert_eq!(q.enqueue(&items, 3), Err(Error::Unknown(4)));
        assert_eq!(q, player());
    }

    #[test]
    fn research_interchange() {
        use std::fmt::Write as _;
        let items = [project(0, &[1]), project(1, &[]), project(2, &[])];
        let mut q = player();
        let mut funds = [140, 0, 160, 0];
        let mut trace = String::new();
        q.enqueue(&items, 2).unwrap();
        q.enqueue(&items, 0).unwrap();
        let mut mid = Vec::new();
        for tick in 1..=300 {
            match tick {
                24 => {
                    q.cancel(2, &mut funds).unwrap();
                    assert_eq!(funds, [140, 0, 160, 0]);
                }
                60 => q.set_paused(true),
                73 => q.set_paused(false),
                _ => {}
            }
            let labs = match tick {
                1..=80 => [1, 0, 1, 0],
                81..=120 => [0, 0, 1, 0],
                _ => [2, 0, 1, 0],
            };
            let completed = q.tick(labs, &mut funds);
            if tick == 65 {
                // Pause mid-project with a payment from each map. Continue
                // from a different native writer during the comparison job.
                for value in funds {
                    mid.extend(value.to_le_bytes());
                }
                mid.extend(q.encode());
                if let Some(builds) = crate::interchange::native_outputs() {
                    for build in builds {
                        let bytes = std::fs::read(build.join("research-mid.save")).unwrap();
                        assert_eq!(bytes, mid);
                        for (slot, word) in funds.iter_mut().zip(bytes[..16].as_chunks::<4>().0) {
                            *slot = u32::from_le_bytes(*word);
                        }
                        q = Queue::decode(&bytes[16..], &items).unwrap();
                    }
                }
            }
            if matches!(tick, 1 | 21 | 65 | 81 | 130) {
                q = Queue::decode(&q.encode(), &items).unwrap();
            }
            let active = q.current().map(|e| (e.id, e.time_left, e.paid_by_level));
            writeln!(
                &mut trace,
                "{tick} {funds:?} {active:?} {completed:?} {:016x}",
                crate::session::checksum(&q.encode())
            )
            .unwrap();
        }
        assert!(q.granted().eq([0, 1]));
        assert_eq!(funds.iter().sum::<u32>(), 100);
        if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
            use std::io::Write as _;
            std::fs::File::create_new(std::path::PathBuf::from(&dir).join("research-mid.save"))
                .unwrap()
                .write_all(&mid)
                .unwrap();
            std::fs::File::create_new(std::path::PathBuf::from(dir).join("research.txt"))
                .unwrap()
                .write_all(trace.as_bytes())
                .unwrap();
        }
    }
    #[test]
    fn alternating_rounds_and_refunds_survive_clone() {
        let labs = [1, 0, 1, 0];
        let mut q = player();
        let mut credits = [100; 4];
        q.enqueue(&[project(0, &[])], 0).unwrap();
        for _ in 1..=21 {
            q.tick(labs, &mut credits);
        }
        assert_eq!(credits, [87, 100, 88, 100]);
        let mut copy = q.clone();
        let mut funds = credits;
        for (queue, money) in [(&mut q, &mut credits), (&mut copy, &mut funds)] {
            queue.tick(labs, money);
            assert_eq!(*money, [75, 100, 75, 100]);
            for _ in 0..21 {
                queue.tick(labs, money);
            }
            assert_eq!(queue.current().unwrap().paid_by_level, [38, 0, 37, 0]);
            let snapshot = queue.clone();
            let mut full = [u32::MAX; 4];
            assert_eq!(queue.cancel(0, &mut full), Err(Error::RefundOverflow));
            assert_eq!(full, [u32::MAX; 4]);
            assert_eq!(snapshot, *queue);
            assert_eq!(queue.cancel(0, money), Ok(1));
        }
        assert_eq!(credits, [100; 4]);
        assert_eq!(credits, funds);
        assert_eq!(q, copy);
    }

    #[test]
    fn hold_preempts_while_global_pause_freezes_payment_clock() {
        let items = [project(0, &[]), project(1, &[0]), project(2, &[])];
        let mut q = player();
        q.enqueue(&items, 1).unwrap();
        q.enqueue(&items, 2).unwrap();
        let mut money = [200; 4];
        q.tick(LAB, &mut money);
        assert!(q.hold(0, true));
        assert_eq!(q.current().unwrap().id, 2);
        q.tick(LAB, &mut money);
        q.set_paused(true);
        let same = q.clone();
        for _ in 0..30 {
            q.tick(LAB, &mut money);
        }
        assert_eq!(q, same);
        assert_eq!(money[0], 160);
        q.set_paused(false);
        assert!(q.hold(0, false));
        assert_eq!(q.current().unwrap().id, 0);
        assert_eq!(q.current().unwrap().time_left, 99);
        assert_eq!(q.cancel(0, &mut money), Ok(2));
        assert_eq!(money[0], 180);
        assert_eq!(q.current().unwrap().id, 2);
        assert_eq!(q.current().unwrap().time_left, 99);
    }

    #[test]
    fn short_payments_credit_limit_and_recovery() {
        let mut q = player();
        q.enqueue(&[project(0, &[])], 0).unwrap();
        let mut empty = [0; 4];
        for _ in 0..105 {
            q.tick(LAB, &mut empty);
        }
        // The native check permits the step at equality.
        assert!(q.payment_short());
        assert_eq!(q.current().unwrap().time_left, 59);
        let mut money = [100, 0, 0, 0];
        for _ in 0..63 {
            assert_eq!(q.tick(LAB, &mut money), None);
        }
        assert_eq!(q.current().unwrap().time_left, 0);
        // The payment at 19 ticks left took one share. At zero it takes the balance.
        assert_eq!(money[0], 40);
        assert_eq!(q.tick(LAB, &mut money), Some(0));
        assert!(q.has(0));
        assert_eq!(money, [0; 4]);
    }

    #[test]
    fn zero_labs_pause_and_rate_changes_are_integer_truncation() {
        let mut q = player();
        q.enqueue(&[project(0, &[])], 0).unwrap();
        let mut money = [200; 4];
        q.tick([0; 4], &mut money);
        assert!(q.current().is_none());
        q.tick(LAB, &mut money);
        q.set_labs([2, 0, 0, 0]);
        assert_eq!(q.entries()[0].time_left, 84);
        q.set_labs([3, 0, 0, 0]);
        assert_eq!(q.entries()[0].time_left, 69);
        q.set_labs([u16::MAX; 4]);
        assert_eq!(q.entries()[0].whole_time, 70);
        q.set_labs([0; 4]);
        assert!(q.current().is_none());
        assert_eq!(q.entries()[0].time_left, 98);
        assert_eq!(money[0], 180);
    }

    #[test]
    fn partial_rounds_never_charge_more_than_the_cost() {
        let mut q = Queue::new(1, Mode::Skirmish).unwrap();
        let mut p = project(0, &[]);
        p.skirmish_cost = 3;
        q.enqueue(&[p], 0).unwrap();
        let mut money = [100; 4];
        for _ in 0..14 {
            q.tick([1, 1, 100, 0], &mut money);
        }
        assert!(q.has(0));
        assert_eq!(money, [99, 99, 99, 100]);
    }

    #[test]
    fn huge_costs_and_free_projects() {
        let mut q = player();
        let mut items = [project(0, &[]), project(1, &[])];
        items[0].campaign_ticks = 0;
        items[0].campaign_cost = 0;
        items[1].campaign_ticks = u32::MAX;
        items[1].campaign_cost = u32::MAX;
        q.enqueue(&items, 0).unwrap();
        q.enqueue(&items, 1).unwrap();
        let mut money = [u32::MAX; 4];
        assert_eq!(q.tick(LAB, &mut money), Some(0));
        assert_eq!(q.tick(LAB, &mut money), None);
        assert_eq!(money[0], u32::MAX - 21);
        assert_eq!(q.current().unwrap().time_left, u32::MAX - 1);
    }

    #[test]
    fn exhausted_map_yields_the_rest_to_the_other_lab() {
        let mut q = player();
        q.enqueue(&[project(0, &[])], 0).unwrap();
        let mut money = [1, 100, 100, 100];
        q.tick([1, 1, 0, 0], &mut money);
        assert_eq!(money, [0, 76, 100, 100]);
        assert!(!q.payment_short());
        assert_eq!(q.cancel(0, &mut money), Ok(1));
        assert_eq!(money, [1, 100, 100, 100]);
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_research_chains() -> std::io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = crate::archive::Archive::open(std::path::Path::new(&dir))?;
        let params = data.parameters()?;
        let items = params.research_items();
        assert!(!items.is_empty());
        for race in 1..=3 {
            let mut q = Queue::new(race, Mode::Campaign).unwrap();
            for it in items.iter().filter(|it| it.script_only()) {
                assert!(!q.is_enabled(items, it.id));
                q.grant(items, it.id).unwrap();
            }
            for it in items.iter().filter(|it| it.race == 0 || it.race == race) {
                q.enqueue(items, it.id).unwrap();
            }
            let mut finished = q.granted().collect::<BTreeSet<_>>();
            for e in q.entries() {
                assert!(e.prerequisites().iter().all(|id| finished.contains(id)));
                assert!(finished.insert(e.id));
            }
            assert!(!q.entries().is_empty());
            let labs = [1, 1, 0, 0];
            let mut money = [10_000; 4];
            q.tick(labs, &mut money);
            let mut copy = Queue::decode(&q.encode(), items)?;
            assert_eq!(copy, q);
            let mut wallet = money;
            for n in 0..100 {
                let active = if n < 40 { labs } else { [1, 1, 1, 0] };
                assert_eq!(copy.tick(active, &mut wallet), q.tick(active, &mut money));
            }
            assert_eq!(wallet, money);
            assert_eq!(copy, q);
            assert_eq!(Queue::decode(&q.encode(), items)?, q);
        }
        Ok(())
    }
}
