//! Queue checkpoints use fixed-width little endian fields. Project costs
//! and dependency lists come from the same validated PAR table on restore.
//! The wallet is external. The four debits per project govern future refunds.
use super::{Entry, Error, Mode, Queue, Research, count, item, rate, scale};
use crate::session::{checksum, invalid, take};
use std::{collections::BTreeSet, io};

const MAGIC: &[u8; 4] = b"RES\x01";
const NONE: u32 = u32::MAX;
const HEADER: usize = 38;
const ENTRY: usize = 29;
const SUM: usize = 8;

fn bad() -> io::Error {
    invalid("invalid research queue")
}

// IDs are local to a particular update. Bind retired grants and locks too,
// not just active entries whose duration and price can be compared.
fn catalog(items: &[Research]) -> Result<u64, Error> {
    if items.len() > usize::from(u16::MAX) {
        return Err(Error::InvalidCatalog);
    }
    // Stream the same FNV-1a update as session::checksum to avoid a
    // second allocation proportional to the entire dependency graph.
    let mut digest = checksum(&[]);
    let mut feed = |bytes: &[u8]| {
        for &b in bytes {
            digest = (digest ^ u64::from(b)).wrapping_mul(0x100000001b3);
        }
    };
    for (index, r) in items.iter().enumerate() {
        if r.id as usize != index {
            return Err(Error::InvalidCatalog);
        }
        feed(&[r.race, r.kind]);
        for n in [
            r.id,
            r.campaign_cost,
            r.campaign_ticks,
            r.skirmish_cost,
            r.skirmish_ticks,
        ] {
            feed(&n.to_le_bytes());
        }
        feed(&(r.name.len() as u64).to_le_bytes());
        feed(r.name.as_bytes());
        feed(&(r.prerequisites.len() as u64).to_le_bytes());
        for id in &r.prerequisites {
            feed(&id.to_le_bytes())
        }
    }
    Ok(digest)
}

impl Queue {
    fn unbound(&self) -> bool {
        self.entries.is_empty() && self.granted.is_empty() && self.disabled.is_empty()
    }
    pub(crate) fn matches_catalog(&self, items: &[Research]) -> bool {
        catalog(items).is_ok_and(|fingerprint| self.unbound() || self.catalog == fingerprint)
    }

    pub(super) fn bind(&mut self, items: &[Research]) -> Result<(), Error> {
        let fingerprint = catalog(items)?;
        if !self.unbound() && self.catalog != fingerprint {
            return Err(Error::InvalidCatalog);
        }
        self.catalog = fingerprint;
        Ok(())
    }
    pub(super) fn unbind_if_empty(&mut self) {
        if self.unbound() {
            self.catalog = 0
        }
    }

    /// Grants and pending entries are disjoint. Every ID can also be locked.
    pub const MAX_ENCODED_LEN: usize = HEADER + SUM + u16::MAX as usize * (ENTRY + 4);

    /// Snapshot all scheduling, pause, installment and cancellation state.
    pub fn encode(&self) -> Vec<u8> {
        let mut b = MAGIC.to_vec();
        let flags = u8::from(self.paused) | u8::from(self.first) << 1 | u8::from(self.short) << 2;
        b.extend([
            self.race,
            u8::from(self.mode == Mode::Skirmish),
            flags,
            self.countdown,
        ]);
        for n in self.labs {
            b.extend(n.to_le_bytes())
        }
        b.extend(self.catalog.to_le_bytes());
        b.extend(self.current.unwrap_or(NONE).to_le_bytes());
        b.extend(self.payment.to_le_bytes());
        for n in [self.granted.len(), self.disabled.len(), self.entries.len()] {
            b.extend((n as u16).to_le_bytes())
        }
        for id in self.granted.iter().chain(&self.disabled) {
            b.extend(id.to_le_bytes())
        }
        for e in &self.entries {
            for n in [e.id, e.whole_time, e.time_left]
                .into_iter()
                .chain(e.paid_by_level)
            {
                b.extend(n.to_le_bytes())
            }
            b.push(u8::from(e.held));
        }
        b.extend(checksum(&b).to_le_bytes());
        b
    }

    /// Use the same Parameters::research_items() as the sender. No sorting,
    /// rate adjustment, selection or payment is performed during restore.
    pub fn decode(bytes: &[u8], items: &[Research]) -> io::Result<Self> {
        if !(HEADER + SUM..=Self::MAX_ENCODED_LEN).contains(&bytes.len())
            || !bytes.starts_with(MAGIC)
        {
            return Err(bad());
        }
        let (body, sum) = bytes.split_at(bytes.len() - SUM);
        if checksum(body).to_le_bytes() != sum {
            return Err(bad());
        }
        let mut b = &body[MAGIC.len()..];
        let [race, m, flags, countdown] = take(&mut b)?;
        if m > 1 || flags > 7 || countdown > 20 {
            return Err(bad());
        }
        let mut q = Self::new(
            race,
            if m == 0 {
                Mode::Campaign
            } else {
                Mode::Skirmish
            },
        )
        .map_err(|_| bad())?;
        q.paused = flags & 1 != 0;
        q.first = flags & 2 != 0;
        q.short = flags & 4 != 0;
        q.countdown = countdown;
        for n in &mut q.labs {
            *n = u16::from_le_bytes(take(&mut b)?)
        }
        q.catalog = u64::from_le_bytes(take(&mut b)?);
        let active = word(&mut b)?;
        q.current = (active != NONE).then_some(active);
        q.payment = word(&mut b)?;
        let mut size = || take(&mut b).map(|v| usize::from(u16::from_le_bytes(v)));
        let (grants, locks, entries) = (size()?, size()?, size()?);
        if grants + entries > items.len()
            || locks > items.len()
            || b.len() != 4 * (grants + locks) + entries * ENTRY
        {
            return Err(bad());
        }
        let expected = if b.is_empty() {
            0
        } else {
            catalog(items).map_err(|_| bad())?
        };
        if q.catalog != expected {
            return Err(invalid("incompatible research definitions"));
        }
        for (set, n) in [(&mut q.granted, grants), (&mut q.disabled, locks)] {
            for _ in 0..n {
                let id = word(&mut b)?;
                if id as usize >= items.len() || set.last().is_some_and(|&last| last >= id) {
                    return Err(bad());
                }
                set.insert(id);
            }
        }
        let mut queued = BTreeSet::new();
        let mut eligible = false;
        for _ in 0..entries {
            let id = word(&mut b)?;
            let r = item(items, id).map_err(|_| bad())?;
            // EnableResearch controls future requests. A lock on existing
            // work (or on a direct grant) is valid and survives a checkpoint.
            if q.has(id)
                || r.script_only()
                || r.race != 0 && r.race != race
                || r.prerequisites
                    .iter()
                    .any(|n| !q.has(*n) && !queued.contains(n))
                || !queued.insert(id)
            {
                return Err(bad());
            }
            let (cost, ticks) = q.mode.terms(r);
            let whole_time = word(&mut b)?;
            let time_left = word(&mut b)?;
            let mut paid_by_level = [0; 4];
            for n in &mut paid_by_level {
                *n = word(&mut b)?
            }
            let [held] = take(&mut b)?;
            let paid = paid_by_level
                .iter()
                .try_fold(0u32, |n, &p| n.checked_add(p))
                .ok_or_else(bad)?;
            let ready = r.prerequisites.iter().all(|&n| q.has(n));
            let selectable = ready && held == 0;
            if held > 1
                || paid > cost
                || time_left > whole_time
                || !duration_possible(ticks, rate(q.labs), whole_time)
                || !ready && (paid != 0 || time_left != whole_time)
                || paid > 0 && ticks != 0 && ticks.is_multiple_of(20) && time_left == whole_time
                || q.current == Some(id) && !selectable
            {
                return Err(bad());
            }
            eligible |= selectable;
            q.entries.push(Entry {
                id,
                cost,
                whole_time,
                time_left,
                paid_by_level,
                held: held == 1,
                prerequisites: r.prerequisites.clone(),
            });
        }
        // Granting a held prerequisite can unlock an earlier project while
        // the later one continues. Calling begin() here could change the turn.
        if q.current.is_some() != (eligible && count(q.labs) > 0) || !q.valid_payment() {
            return Err(bad());
        }
        Ok(q)
    }
    fn valid_payment(&self) -> bool {
        let Some(e) = self.current() else {
            return self.current.is_none()
                && self.payment == 0
                && self.countdown == 0
                && !self.short;
        };
        let paid = e.paid();
        // begin() prices the installment once, before countdown and progress.
        // Since then, both the outstanding debt and the time can only fall.
        if self.short && paid == e.cost {
            return false;
        }
        if self.countdown > 0 {
            let elapsed = u32::from(21 - self.countdown);
            if !self.short && paid < self.payment
                || e.time_left == e.whole_time && e.whole_time != 0
                || paid == e.cost && (e.time_left == 0 || e.whole_time - e.time_left < elapsed)
            {
                return false;
            }
        }
        if self.payment == 0 {
            return paid == e.cost;
        }
        // For payment p there must be a possible number of installments k
        // with (p-1)*k < initial debt <= p*k. No products can overflow here.
        let k = (e.time_left / 20)
            .max(1)
            .max((e.cost - paid).div_ceil(self.payment));
        k <= (e.whole_time / 20).max(1)
            && (self.payment - 1) <= e.cost.saturating_sub(1) / k
            && e.cost != 0
    }
}

fn word(bytes: &mut &[u8]) -> io::Result<u32> {
    Ok(u32::from_le_bytes(take(bytes)?))
}

// Installed durations are multiples of 1200, so the three lab rates are
// exact. Synthetic durations can lose ticks at each change. Multiples of
// 20 remain exact through all three rates, leaving at most 19 residual ticks.
fn duration_possible(ticks: u32, at: u32, whole: u32) -> bool {
    let expected = scale(ticks, 100, at);
    if whole == expected {
        return true;
    }
    let base = scale(ticks / 20 * 20, 100, at);
    if whole < base || whole > expected {
        return false;
    }
    // At most 3 rates x 20 remainders. Some remainders are unreachable
    // even after repeated truncation. Explore only on non-integral inputs.
    let mut seen = BTreeSet::new();
    let mut pending = vec![(100, ticks % 20)];
    while let Some((old, remaining)) = pending.pop() {
        if seen.insert((old, remaining)) {
            for r in [70, 85, 100] {
                let n = scale(remaining, old, r);
                if r == at && n == whole - base {
                    return true;
                }
                pending.push((r, n))
            }
        }
    }
    false
}

#[cfg(test)]
mod tests;
