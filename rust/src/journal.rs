//! Replay original victory checkpoints through the same campaign events
//! as --after. Never persist external paths or derived balances.
use crate::{Archive, Result, Session, Surface, read_file};
use moon2510::eco::{Script, campaign::CampaignRuntime};
use moon2510::{replay::MAX_SAVE, session::checksum, world::World};
use std::fs::File;
use std::io::{Read, Write};
use std::path::{Path, PathBuf};
use std::sync::Arc;

mod funding;
pub(super) use funding::{Action, Funding};
use funding::{Flight, Flights, Order, Stock};
const FUNDED: &[u8; 6] = b"M25J\x02\0";
const FORMAT: &[u8; 6] = b"M25J\x01\0";
const LIMIT: usize = 16;
const MAX_BYTES: usize =
    FORMAT.len() + 8 + 1 + LIMIT * (8 + MAX_SAVE) + 8 + 10 + 6 * funding::LIMIT;

#[derive(Clone, Default)]
pub(super) struct Journal {
    // Legacy --after imports acquire their identity and slots on replay.
    campaign: Option<u64>,
    wins: Vec<Win>,
    orders: Vec<Order>,
    expected: u64,
}

struct History<'a> {
    run: CampaignRuntime<'a>,
    boundaries: Vec<u32>,
    flights: Flights,
    funding: Option<Funding>,
}

#[derive(Clone)]
struct Win {
    slot: Option<u32>,
    save: Arc<[u8]>,
}

fn shipment(world: &World) -> (u32, u32) {
    if world.ucs7() {
        (world.ucs7_cargo(), world.ucs7_in_transit())
    } else if world.ed4() {
        (world.ed4_cargo(), world.ed4_in_transit())
    } else {
        (world.pad_cargo(), world.pad_in_transit())
    }
}

impl Journal {
    pub(super) fn open(after: &[PathBuf], journal: Option<&Path>) -> Result<Self> {
        if let Some(path) = journal {
            if !after.is_empty() {
                return Err("choose --journal or --after".into());
            }
            return Self::decode(&read_file(path, MAX_BYTES)?);
        }
        if after.len() > LIMIT {
            return Err("too many campaign results".into());
        }
        let mut history = Self::default();
        for path in after {
            history.wins.push(Win {
                slot: None,
                save: read_file(path, MAX_SAVE)?.into(),
            });
        }
        Ok(history)
    }

    /// Replay every checkpoint before reporting any result. A completed
    /// campaign retains its last surface in the VM, so test ended first.
    pub(super) fn inspect(mut self, data: &Archive, name: &str, mut out: impl Write) -> Result<()> {
        let script = data.script(name)?;
        let History { run, funding, .. } = self.replay(data, &script)?;
        if let Some(state) = funding {
            state.describe(&data.parameters()?, &mut out)?;
        }
        writeln!(
            out,
            "{}   {} victories   {} campaign ticks",
            name.escape_default(),
            self.len(),
            run.ticks()
        )?;
        for win in &self.wins {
            let slot = win.slot.ok_or("missing mission slot")?;
            let entry = run.campaign().mission(slot).ok_or("unregistered mission")?;
            writeln!(
                out,
                "  Won slot {slot}   {}",
                entry.mission_name.escape_default()
            )?;
        }
        if run.ended() {
            writeln!(out, "Campaign complete")?;
        } else if run.can_choose() {
            for entry in run.choices() {
                writeln!(
                    out,
                    "  Offered slot {}   {}",
                    entry.slot,
                    entry.mission_name.escape_default()
                )?;
            }
        } else if let Some(level) = run.levels().iter().find(|l| l.level == 0 && l.active) {
            writeln!(out, "  Active slot {}", level.slot)?;
        }
        Ok(())
    }

    pub(super) fn len(&self) -> usize {
        self.wins.len()
    }

    fn decode(bytes: &[u8]) -> Result<Self> {
        fn read<const N: usize>(bytes: &mut &[u8]) -> Result<[u8; N]> {
            let mut out = [0; N];
            bytes.read_exact(&mut out)?;
            Ok(out)
        }
        let (mut bytes, sum) = bytes.split_last_chunk::<8>().ok_or("short journal")?;
        let ok = checksum(bytes) == u64::from_le_bytes(*sum);
        let header = read(&mut bytes)?;
        let funded = &header == FUNDED;
        if !ok || (!funded && &header != FORMAT) {
            return Err("damaged or incompatible campaign journal".into());
        }
        let campaign = u64::from_le_bytes(read(&mut bytes)?);
        let [count] = read(&mut bytes)?;
        if (!funded && count == 0) || usize::from(count) > LIMIT {
            return Err("invalid journal result count".into());
        }
        let mut wins = Vec::new();
        for _ in 0..count {
            let slot = u32::from_le_bytes(read(&mut bytes)?);
            let len = u32::from_le_bytes(read(&mut bytes)?) as usize;
            if !(1..=MAX_SAVE).contains(&len) {
                return Err("invalid victory checkpoint length".into());
            }
            let save = bytes.split_off(..len).ok_or("short victory checkpoint")?;
            wins.push(Win {
                slot: Some(slot),
                save: save.into(),
            });
        }
        let mut orders = vec![];
        let mut expected = 0;
        if funded {
            let total = usize::from(u16::from_le_bytes(read(&mut bytes)?));
            if !(1..=funding::LIMIT).contains(&total) {
                return Err("invalid research order count".into());
            }
            let mut after = 0;
            for _ in 0..total {
                let order = Order::read(read(&mut bytes)?)?;
                if !(after..=count).contains(&order.after) {
                    return Err("out-of-order research action".into());
                }
                after = order.after;
                orders.push(order);
            }
            expected = u64::from_le_bytes(read(&mut bytes)?);
        }
        if !bytes.is_empty() {
            return Err("trailing journal data".into());
        }
        Ok(Self {
            campaign: Some(campaign),
            wins,
            orders,
            expected,
        })
    }

    fn encode(&self) -> Result<Vec<u8>> {
        if (self.orders.is_empty() && self.len() == 0)
            || self.len() > LIMIT
            || self.orders.len() > funding::LIMIT
        {
            return Err("invalid journal result count".into());
        }
        let mut bytes = if self.orders.is_empty() {
            FORMAT
        } else {
            FUNDED
        }
        .to_vec();
        bytes.extend(self.campaign.ok_or("missing campaign id")?.to_le_bytes());
        bytes.push(self.len() as u8);
        for win in &self.wins {
            if !(1..=MAX_SAVE).contains(&win.save.len()) {
                return Err("invalid victory checkpoint length".into());
            }
            bytes.extend(win.slot.ok_or("missing mission slot")?.to_le_bytes());
            bytes.extend((win.save.len() as u32).to_le_bytes());
            bytes.extend(&*win.save);
        }
        if !self.orders.is_empty() {
            bytes.extend((self.orders.len() as u16).to_le_bytes());
            for order in &self.orders {
                order.write(&mut bytes);
            }
            bytes.extend(self.expected.to_le_bytes());
        }
        bytes.extend(checksum(&bytes).to_le_bytes());
        Ok(bytes)
    }

    // A selection can activate a surface or the previous result can load
    // it directly. In both cases the actual active slot must match.
    fn report(
        data: &Archive,
        run: &mut CampaignRuntime<'_>,
        slot: u32,
        save: &[u8],
        boundaries: &[u32],
        orders: &[Order],
        flights: &mut Flights,
    ) -> Result<()> {
        if run.ended() {
            return Err("unexpected victory after campaign completion".into());
        }
        if run.can_choose() {
            run.select(slot)?;
        }
        let entry = run
            .levels()
            .iter()
            .find(|l| l.active && l.level == 0 && l.slot == slot)
            .and_then(|l| run.campaign().mission(l.slot))
            .ok_or("no matching active mission for campaign result")?;
        let surface = Surface::lookup(data, entry)?;
        let (mission, land) = data.mission(surface.name())?;
        let previous = Session::restore(land, save)?;
        if !surface.accepts(&previous) {
            return Err("result does not match the installed mission".into());
        }
        surface.check_deployment(data, &mission, &previous)?;
        // Match the paid design against research available when the
        // mission opened. Later orders and grants cannot change that.
        let world = previous.world();
        if world.factory_race().is_some() {
            let params = data.parameters()?;
            if let Some(ids) = world.factory_design() {
                let mut times = boundaries.to_vec();
                let count = orders.partition_point(|order| usize::from(order.after) < times.len());
                times.push(run.ticks());
                let state = Funding::settled(data, run, &times, &orders[..count], flights)?;
                let design = params.ground_design_by_id(&state.queue, ids)?;
                if !world.matches_factory_economy(&params)?
                    || !world.matches_factory_design(&design)
                {
                    return Err("campaign factory design differs from research".into());
                }
            } else if !world.matches_default_factory_design(&params)? {
                return Err("mission factory design differs from installed data".into());
            }
        }
        let amount = shipment(world).0;
        let launch = run.ticks();
        let carriers = world.ed4_carriers() + world.pad_carriers();
        if amount != 0 || carriers != 0 {
            Self::check_route(data, run, world, flights.stock)?;
        }
        surface.report(run, slot, &previous)?;
        if amount != 0 || carriers != 0 {
            flights.push(Flight {
                slot,
                launch,
                amount,
                end: run.ticks(),
                pending: shipment(world).1,
                carriers,
                aboard: world.ed4_carriers_in_transit() + world.pad_carriers_in_transit(),
            })?;
        }
        Ok(())
    }

    #[cfg(test)]
    pub(super) fn apply<'a>(
        &self,
        data: &Archive,
        script: &'a Script,
    ) -> Result<CampaignRuntime<'a>> {
        Ok(self.funded(data, script)?.0)
    }
    #[cfg(test)]
    pub(super) fn funded<'a>(
        &self,
        data: &Archive,
        script: &'a Script,
    ) -> Result<(CampaignRuntime<'a>, Option<Funding>)> {
        self.selected(data, script, None)
    }
    pub(super) fn selected<'a>(
        &self,
        data: &Archive,
        script: &'a Script,
        slot: Option<u32>,
    ) -> Result<(CampaignRuntime<'a>, Option<Funding>)> {
        let History {
            mut run,
            mut boundaries,
            mut funding,
            flights,
        } = self.clone().replay(data, script)?;
        if let Some(slot) = slot {
            if run.ended() {
                return Err("campaign complete, no more missions to launch".into());
            }
            if !run.can_choose() || !run.choices().any(|m| m.slot == slot) {
                return Err(format!("campaign does not currently offer slot {slot}").into());
            }
            run.select(slot)?;
            // Selection advances the script. Anchor preceding orders
            // to the original victory times.
            if funding.is_some() {
                boundaries.push(run.ticks());
                funding = Some(Funding::settled(
                    data,
                    &run,
                    &boundaries,
                    &self.orders,
                    &flights,
                )?);
            }
        }
        Ok((run, funding))
    }
    pub(super) fn has_orders(&self) -> bool {
        !self.orders.is_empty()
    }

    // Check each loaded identity against the remaining home placements.
    // Surface deaths retain their issued IDs. Newly produced carriers
    // cannot restock the home inventory.
    fn check_route(
        data: &Archive,
        run: &CampaignRuntime<'_>,
        world: &World,
        stock: Stock,
    ) -> Result<()> {
        let built = world.pad_cargo() != 0 || world.pad_carriers() != 0;
        let ed4 = world.ed4_cargo() != 0 || world.ed4_carriers() != 0;
        let ucs7 = world.ucs7_cargo() != 0;
        if [built, ed4, ucs7].into_iter().filter(|v| *v).count() != 1 {
            return Err("expected a single shipment route".into());
        }
        if ucs7 {
            if world.ucs7_cargo() > run.ucs7_transport(data)?.cap {
                return Err("invalid UCS7 shipment".into());
            }
            return Ok(());
        }
        let (count, home) = if built {
            let slot = run
                .levels()
                .iter()
                .find(|l| l.active && l.level == 0)
                .ok_or("missing surface for pad shipment")?
                .slot;
            if world.pad_cargo() > run.constructed_transport(data, slot)?.cap {
                return Err("invalid pad shipment".into());
            }
            if world.pad_carriers() == 0 {
                return Ok(());
            }
            (
                world.pad_carriers(),
                run.constructed_home_carriers(data, slot)?,
            )
        } else {
            if world.ed4_cargo() > run.ed4_transport(data)?.cap {
                return Err("invalid ED4 shipment amount".into());
            }
            if world.ed4_carriers() == 0 {
                return Ok(());
            }
            (world.ed4_carriers(), run.ed4_home_carriers(data)?)
        };
        let mut available = stock.available();
        for index in 0..usize::from(count) {
            let source = home[available
                .next()
                .ok_or("insufficient home carriers for shipment")?];
            let issued = if built {
                world.pad_carrier_id(index)
            } else {
                world.ed4_carrier_id(index)
            };
            if !source.matches_recipe(world)
                || issued
                    .and_then(|id| world.unit(id))
                    .is_some_and(|unit| !source.matches(unit))
            {
                return Err("ED carrier differs from home inventory".into());
            }
        }
        Ok(())
    }

    pub(super) fn check_manifest(
        &self,
        data: &Archive,
        name: &str,
        slot: Option<u32>,
        world: &World,
    ) -> Result<()> {
        let script = data.script(name)?;
        let (run, funding) = self.selected(data, &script, slot)?;
        Self::check_route(
            data,
            &run,
            world,
            funding.as_ref().map_or_else(Stock::default, |f| f.stock),
        )?;
        let amount = shipment(world).0;
        if amount == 0 {
            return Ok(());
        }
        let cash = match funding {
            Some(funds) => funds.cash(),
            None => Funding::preview(data, &run)?.cash(),
        };
        if amount > cash {
            return Err("insufficient home credits for shipment".into());
        }
        Ok(())
    }

    pub(super) fn factory_research(
        &self,
        data: &Archive,
        name: &str,
        slot: Option<u32>,
    ) -> Result<Funding> {
        let script = data.script(name)?;
        let (run, funding) = self.selected(data, &script, slot)?;
        if !run.supports_bases() {
            return Err("factory selection requires a campaign home base".into());
        }
        match funding {
            Some(value) => Ok(value),
            None => Funding::preview(data, &run),
        }
    }

    #[cfg(feature = "graphics")]
    pub(super) fn research(&self, data: &Archive, script: &Script) -> Result<Funding> {
        let History {
            run,
            boundaries,
            funding,
            ..
        } = self.clone().replay(data, script)?;
        if run.ended() {
            return Err("campaign complete".into());
        }
        match funding {
            Some(state) => Ok(state),
            None => Funding::rebuild(data, &run, &boundaries, &[]),
        }
    }

    pub(super) fn order(
        &self,
        data: &Archive,
        script: &Script,
        action: Action,
        path: &Path,
    ) -> Result<Funding> {
        let (next, state) = self.with_order(data, script, action)?;
        next.write(path)?;
        Ok(state)
    }

    /// Keep changes on a private branch until the caller saves it.
    pub(super) fn with_order(
        &self,
        data: &Archive,
        script: &Script,
        action: Action,
    ) -> Result<(Self, Funding)> {
        let mut next = self.clone();
        let History {
            run,
            boundaries,
            funding,
            ..
        } = next.replay(data, script)?;
        if run.ended() || next.orders.len() >= funding::LIMIT {
            return Err("cannot add more research orders".into());
        }
        let mut state = match funding {
            Some(value) => value,
            None => Funding::rebuild(data, &run, &boundaries, &[])?,
        };
        action.apply(&mut state, data.parameters()?.research_items())?;
        next.orders.push(Order {
            after: next.len() as u8,
            action,
        });
        next.expected = state.digest();
        Ok((next, state))
    }

    fn replay<'a>(&mut self, data: &Archive, script: &'a Script) -> Result<History<'a>> {
        let id = script.id();
        if self.campaign.is_some_and(|saved| saved != id) {
            return Err("journal belongs to a different campaign".into());
        }
        self.campaign = Some(id);
        let mut run = CampaignRuntime::start(script)?;
        run.advance_to_choice(200)?;
        let mut boundaries = vec![run.ticks().max(1)];
        // Legacy --after files are in mission order. LC starts at zero.
        let first = u32::from(
            !run.campaign()
                .mission(0)
                .is_some_and(|entry| entry.mission_name.eq_ignore_ascii_case("!ds_lcmission1")),
        );
        let mut flights = Flights::default();
        for (i, win) in self.wins.iter_mut().enumerate() {
            let slot = *win.slot.get_or_insert(first + i as u32);
            Self::report(
                data,
                &mut run,
                slot,
                &win.save,
                &boundaries,
                &self.orders,
                &mut flights,
            )?;
            boundaries.push(run.ticks());
        }
        let funding = if self.orders.is_empty() && flights.is_empty() {
            None
        } else {
            let state = Funding::settled(data, &run, &boundaries, &self.orders, &flights)?;
            if !self.orders.is_empty() && state.digest() != self.expected {
                return Err("research state differs from journal".into());
            }
            Some(state)
        };
        Ok(History {
            run,
            boundaries,
            funding,
            flights,
        })
    }

    /// Validate the appended result on an independent branch before
    /// creating a file. Never reopen a journal or an --after path.
    pub(super) fn save_victory(
        &self,
        dir: &Path,
        name: &str,
        game: &Session,
        path: &Path,
    ) -> Result<()> {
        if !game.objective().complete() {
            return Err("--save-journal requires a campaign victory".into());
        }
        if self.len() >= LIMIT {
            return Err("campaign journal is full".into());
        }
        let data = Archive::open(dir)?;
        let script = data.script(name)?;
        let mut next = self.clone();
        let History {
            mut run,
            mut boundaries,
            mut flights,
            ..
        } = next.replay(&data, &script)?;
        let slot = if run.can_choose() {
            let surface = Surface::ALL
                .into_iter()
                .find(|s| s.accepts(game))
                .ok_or("unsupported campaign objective")?;
            let mut offered = run
                .choices()
                .filter(|entry| entry.mission_name.eq_ignore_ascii_case(surface.name()));
            let slot = offered.next().ok_or("victory is not offered")?.slot;
            if offered.next().is_some() {
                return Err("ambiguous campaign victory".into());
            }
            slot
        } else {
            run.levels()
                .iter()
                .find(|l| l.active && l.level == 0)
                .ok_or("no active campaign mission")?
                .slot
        };
        let save = game.save();
        Self::report(
            &data,
            &mut run,
            slot,
            &save,
            &boundaries,
            &next.orders,
            &mut flights,
        )?;
        let complete = run.ended();
        if !next.orders.is_empty() || !flights.is_empty() {
            boundaries.push(run.ticks());
            let state = Funding::settled(&data, &run, &boundaries, &next.orders, &flights)?;
            if !next.orders.is_empty() {
                next.expected = state.digest();
            }
        }
        next.wins.push(Win {
            slot: Some(slot),
            save: save.into(),
        });
        next.write(path)?;
        if complete {
            let _ = writeln!(std::io::stderr(), "Campaign complete");
        }
        Ok(())
    }

    fn write(&self, path: &Path) -> Result<()> {
        let bytes = self.encode()?;
        let mut file = File::create_new(path)?;
        file.write_all(&bytes)?;
        file.sync_all()?;
        Ok(())
    }
}

#[cfg(test)]
mod legacy_tests {
    use super::*;
    use std::fs;

    fn sample() -> Journal {
        Journal {
            campaign: Some(123),
            orders: vec![],
            expected: 0,
            wins: vec![Win {
                slot: Some(7),
                save: Arc::from([6, 7, 8]),
            }],
        }
    }

    #[test]
    fn corrupt_short_and_out_of_bounds_journal() -> Result<()> {
        let valid = sample().encode()?;
        assert_eq!(Journal::decode(&valid)?.encode()?, valid);
        for i in 0..valid.len() {
            assert!(Journal::decode(&valid[..i]).is_err());
            let mut corrupt = valid.clone();
            corrupt[i] ^= 1;
            assert!(Journal::decode(&corrupt).is_err());
        }
        let count = FORMAT.len() + 8;
        let size = count + 1 + 4;
        let check = |mut body: Vec<u8>| {
            body.extend(checksum(&body).to_le_bytes());
            assert!(Journal::decode(&body).is_err());
        };
        let body = &valid[..valid.len() - 8];
        for n in [0, LIMIT as u8 + 1] {
            let mut bytes = body.to_vec();
            bytes[count] = n;
            check(bytes);
        }
        for n in [0, 2, 4, MAX_SAVE as u32 + 1, u32::MAX] {
            let mut bytes = body.to_vec();
            bytes[size..size + 4].copy_from_slice(&n.to_le_bytes());
            check(bytes);
        }
        let mut future = body.to_vec();
        future[4] += 1;
        check(future);
        Ok(())
    }

    #[test]
    fn imported_results_are_read_once_and_branches_never_overwrite() -> Result<()> {
        let dir = std::env::temp_dir().join(format!("moon-journal-{}", std::process::id()));
        fs::create_dir(&dir)?;
        let first = dir.join("first");
        let second = dir.join("second");
        sample().write(&first)?;
        let original = Journal::open(&[], Some(&first))?;
        let mut branch = original.clone();
        branch.wins.push(Win {
            slot: Some(1),
            save: Arc::from([1, 2, 3]),
        });
        assert!(branch.write(&first).is_err());
        branch.write(&second)?;
        assert_eq!(fs::read(&first)?, original.encode()?);
        let branch = Journal::open(&[], Some(&second))?;
        fs::remove_file(&second)?;
        assert_eq!(branch.wins[0].slot, Some(7));
        assert_eq!(branch.wins[1].slot, Some(1));
        assert_eq!(original.len(), 1);
        assert!(Journal::open(std::slice::from_ref(&first), Some(&first)).is_err());
        let legacy = Journal::open(&[first], None)?;
        fs::remove_dir_all(dir)?;
        assert_eq!(&*legacy.wins[0].save, original.encode()?);
        assert!(legacy.encode().is_err());
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_journal_replays_and_validates_each_result() -> Result<()> {
        let root = PathBuf::from(std::env::var_os("MOON_WD").unwrap());
        let data = Archive::open(&root)?;
        let name = "campaignUCS_LS";
        let script = data.script(name)?;
        let (mission, land) = data.mission(Surface::Ucs1.name())?;
        let mut game = Surface::Ucs1.start(&data, land, &mission, 12)?.with_fog()?;
        let empty = Journal::default();
        let path = std::env::temp_dir().join(format!("moon-ucs-journal-{}", std::process::id()));
        let start = game.save();
        assert!(empty.save_victory(&root, name, &game, &path).is_err());
        assert!(!path.exists());
        let player = crate::Player(1);
        while !game.finished() && game.world().tick() < 20_000 {
            let cmd = crate::automatic_orders(&game, player);
            game.advance(crate::local_turn(&game, player, cmd)?)?;
        }
        empty.save_victory(&root, name, &game, &path)?;
        let journal = Journal::open(&[], Some(&path))?;
        fs::remove_file(&path)?;
        let run = journal.apply(&data, &script)?;
        assert_eq!(run.outcome(1), Some(1));
        let mut legacy = journal.clone();
        legacy.campaign = None;
        legacy.wins[0].slot = None;
        assert_eq!(legacy.apply(&data, &script)?.save(), run.save());
        assert!(
            journal
                .apply(&data, &data.script("campaignED_LS")?)
                .is_err()
        );
        assert!(journal.save_victory(&root, name, &game, &path).is_err());
        assert!(!path.exists());
        for (slot, save) in [(1, start), (2, game.save()), (1, vec![1, 2, 3])] {
            let mut forged = journal.clone();
            forged.wins[0] = Win {
                slot: Some(slot),
                save: save.into(),
            };
            let parsed = Journal::decode(&forged.encode()?)?;
            assert!(parsed.apply(&data, &script).is_err());
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests;
