use super::{Campaign, Entry, Instance, Level, MissionMessage, Script, Setup};
use crate::session::{checksum, invalid, take};
use std::collections::BTreeMap;
use std::io;

// src/missionflags.h and mission_state in src/missionwindow.cpp.
const OPEN: i32 = 0x10;
const OFFERED: i32 = 0x20;
const OUTCOME: i32 = 0xf;

#[derive(Clone)]
struct Slot {
    groups: i32,
    flags: i32,
    next: [i32; 4],
}

impl Slot {
    fn set(&mut self, bit: i32, enable: i32) {
        if enable != 0 {
            self.flags |= bit;
        } else {
            self.flags &= !bit;
        }
    }
}

#[derive(Clone, Default)]
pub(super) struct Menu {
    slots: BTreeMap<u32, Slot>,
    enabled: bool,
}

impl Menu {
    pub(super) fn register(&mut self, id: u32, groups: i32, links: &[i32]) {
        let mut next = [-1; 4];
        next[..links.len()].copy_from_slice(links);
        self.slots.insert(
            id,
            Slot {
                groups,
                flags: 0,
                next,
            },
        );
    }

    fn slot(&mut self, id: i32) -> io::Result<&mut Slot> {
        self.slots
            .get_mut(&(id as u32))
            .ok_or_else(|| invalid("unregistered campaign slot"))
    }

    // src/natives_mission.cpp. Individual tests return the masked bits,
    // group queries return a boolean. Masked equality differs from any bit.
    pub(super) fn call(&mut self, native: u32, args: &[i32]) -> io::Result<i32> {
        match (native, args) {
            (421, [id]) => return Ok(self.slot(*id)?.flags & OUTCOME),
            (422, [id, result @ 0..=15]) => {
                let entry = self.slot(*id)?;
                entry.flags = (entry.flags & !OUTCOME) | result;
            }
            (429, [enabled]) => self.enabled = *enabled != 0,
            (438, [id, index @ 0..=3]) => return Ok(self.slot(*id)?.next[*index as usize]),
            (439..=442, [mask, rest @ ..]) => {
                let bit = if native % 2 == 0 { OFFERED } else { OPEN };
                return Ok(i32::from(self.slots.values().any(|s| {
                    let group = s.groups & mask;
                    s.flags & bit != 0 && rest.first().map_or(group != 0, |&bits| group == bits)
                })));
            }
            (443, [id]) => return Ok(self.slot(*id)?.flags & OPEN),
            (444, [id]) => return Ok(self.slot(*id)?.flags & OFFERED),
            (445..=448, [mask, bits @ .., set]) => {
                let bit = if native < 447 { OPEN } else { OFFERED };
                for slot in self.slots.values_mut() {
                    let group = slot.groups & mask;
                    if bits.first().map_or(group != 0, |&bits| group == bits) {
                        slot.set(bit, *set);
                    }
                }
            }
            (449, [id, set]) => self.slot(*id)?.set(OPEN, *set),
            (450, [id, set]) => self.slot(*id)?.set(OFFERED, *set),
            _ => return Err(invalid("invalid campaign menu call")),
        }
        Ok(0)
    }
}

// Bound replay while leaving room for cumulative multi-mission runs,
// including the timed defenses and any time spent awaiting a choice.
const MAX_TICKS: u32 = 1_048_576;
const MAX_EVENTS: usize = 256;

#[derive(Clone, Copy)]
enum Input {
    Select(u32),
    Tell(i32, i32),
    Finish(bool),
    Ucs3Payout(u32),
    Ed1Payout,
    Ed2Payout(u32),
    Ed3Payout(u32),
    LcPayout(u32),
    Lc2Payout(u32),
    Lc3Payout(u32),
}

// ED1 and LC2 both use slot one but have different teardown protocols.
#[derive(Clone, Copy, PartialEq, Eq)]
enum Payout {
    Ucs3,
    Ed1,
    Ed2,
    Ed3,
    Lc,
    Lc2,
    Lc3,
}

/// Live campaign interpreter. The caller runs the surface mission and
/// supplies its actual messages and outcome. Custom timers are unsupported.
#[derive(Clone)]
pub struct CampaignRuntime<'s> {
    vm: Instance<'s>,
    host: Setup<'s>,
    ticks: u32,
    /// Campaign time immediately before each external input.
    history: Vec<(u32, Input)>,
    // Derived from the clock and external inputs on every replay. Keep
    // dispatch times independent of the existing campaign save format.
    message_ticks: Vec<u32>,
}

impl<'s> CampaignRuntime<'s> {
    /// Run start_campaign's single setup tick. Subsequent campaign ticks
    /// count from zero and can enable the chooser after an initial delay.
    pub fn start(script: &'s Script) -> io::Result<Self> {
        if script.handlers().len() != 3 || script.events().len() != 20 {
            return Err(invalid("expected a campaign script"));
        }
        let mut host = Setup {
            script,
            participating: 0,
            campaign: Campaign {
                entries: BTreeMap::new(),
                levels: Vec::new(),
                selection_event: script.events()[0] != 0,
            },
            levels: Vec::new(),
            menu: Menu::default(),
            registering: true,
            last_surface: None,
            ended: false,
            broadcasts: 0,
            depth: 0,
            messages: Vec::new(),
        };
        let mut vm = Instance::new(script, 0)?;
        vm.tick(&mut host)?;
        host.registering = false;
        host.campaign.levels.clone_from(&host.levels);
        Ok(Self {
            vm,
            message_ticks: vec![0; host.messages.len()],
            host,
            ticks: 0,
            history: Vec::new(),
        })
    }

    pub fn campaign(&self) -> &Campaign {
        &self.host.campaign
    }

    pub fn levels(&self) -> &[Level] {
        &self.host.levels
    }

    /// All outgoing mission events in dispatch order, regenerated by restore.
    /// These are delivery requests, not evidence of a mission-side effect.
    pub fn messages(&self) -> &[MissionMessage] {
        &self.host.messages
    }

    pub(in crate::eco) fn timed_messages(&self) -> impl Iterator<Item = (u32, MissionMessage)> {
        self.message_ticks
            .iter()
            .copied()
            .zip(self.messages().iter().copied())
    }

    pub fn ticks(&self) -> u32 {
        self.ticks
    }

    pub fn ended(&self) -> bool {
        self.host.ended
    }

    /// The campaign's outcome bits. Registered but unresolved slots start
    /// at zero. The script normally writes one for victory or two for loss.
    pub fn outcome(&self, slot: u32) -> Option<u8> {
        self.host
            .menu
            .slots
            .get(&slot)
            .map(|s| (s.flags & OUTCOME) as u8)
    }

    pub fn tick(&mut self) -> io::Result<()> {
        if self.pending_payout().is_some() {
            return Err(invalid("missing mission payout"));
        }
        self.advance_clock()
    }

    fn advance_clock(&mut self) -> io::Result<()> {
        if self.ended() {
            return Err(invalid("campaign has ended"));
        }
        if self.ticks >= MAX_TICKS {
            return Err(invalid("campaign replay limit reached"));
        }
        self.vm.tick(&mut self.host)?;
        self.ticks += 1;
        self.message_ticks
            .resize(self.host.messages.len(), self.ticks);
        Ok(())
    }

    /// Wait at most max_ticks for a selectable mission or a loaded surface.
    /// Returns elapsed campaign ticks, including zero for an immediate start.
    pub fn advance_to_choice(&mut self, max_ticks: u32) -> io::Result<u32> {
        let start = self.ticks;
        while self.ticks - start < max_ticks
            && !self.ended()
            && !self.can_choose()
            && !self.levels().iter().any(|l| l.level == 0 && l.active)
        {
            self.tick()?;
        }
        Ok(self.ticks - start)
    }

    pub fn choices(&self) -> impl Iterator<Item = &Entry> {
        let enabled = self.host.menu.enabled
            && self.campaign().has_selection_event()
            && !self.ended()
            && !self.levels().iter().any(|l| l.level == 0);
        self.campaign().missions().filter(move |entry| {
            enabled
                && self
                    .host
                    .menu
                    .slots
                    .get(&entry.slot)
                    .is_some_and(|s| s.flags & (OPEN | OFFERED | OUTCOME) == (OPEN | OFFERED))
        })
    }

    pub fn can_choose(&self) -> bool {
        self.choices().next().is_some()
    }

    /// start_chosen_mission disables the chooser. tick_campaign runs the
    /// next ordinary state tick before dispatching event zero. Commit both
    /// or neither, including host effects and any VM variable updates.
    pub fn select(&mut self, slot: u32) -> io::Result<()> {
        if !self.choices().any(|e| e.slot == slot) {
            return Err(invalid("mission is not selectable"));
        }
        self.apply(Input::Select(slot))
    }

    /// Forward the two arguments of the mission's TellCampaign immediately,
    /// without advancing the world clock. This can end the campaign before
    /// EndMission is processed.
    pub fn tell_campaign(&mut self, first: i32, second: i32) -> io::Result<()> {
        self.apply(Input::Tell(first, second))
    }

    /// Process a pending EndMission on the next campaign tick. Supply the
    /// result after the mission's own end handler (event 13). The campaign
    /// decides how to record it and whether to open more missions.
    pub fn finish_surface(&mut self, won: bool) -> io::Result<()> {
        self.apply(Input::Finish(won))
    }

    /// Complete a victorious UCS3 surface. The mission's event 13 forwards
    /// its remaining credits with CallEventInAllScripts(0, 3, cash, 0, 0).
    /// This must follow TellCampaign(3, 1) without an intervening tick.
    pub fn finish_ucs3(&mut self, cash: u32) -> io::Result<()> {
        self.apply(Input::Ucs3Payout(cash))
    }

    /// ED1 always sends the same credit message, regardless of how much
    /// the mine produced between the last two goal polls.
    pub fn finish_ed1(&mut self) -> io::Result<()> {
        self.apply(Input::Ed1Payout)
    }

    /// ED2 forwards the balance left when the victory button is accepted.
    pub fn finish_ed2(&mut self, cash: u32) -> io::Result<()> {
        self.apply(Input::Ed2Payout(cash))
    }

    /// ED3 returns the remaining balance after the convoy reaches safety.
    pub fn finish_ed3(&mut self, cash: u32) -> io::Result<()> {
        self.apply(Input::Ed3Payout(cash))
    }

    /// Slot zero is the opening LC defense, with its own end handler.
    pub fn finish_lc(&mut self, cash: u32) -> io::Result<()> {
        self.apply(Input::LcPayout(cash))
    }

    /// Slot one forwards the LC balance through event 13.
    pub fn finish_lc2(&mut self, cash: u32) -> io::Result<()> {
        self.apply(Input::Lc2Payout(cash))
    }

    /// Slot two forwards the remaining balance after the artillery mission.
    pub fn finish_lc3(&mut self, cash: u32) -> io::Result<()> {
        self.apply(Input::Lc3Payout(cash))
    }

    fn victory_payout(&self, slot: u32) -> Option<Payout> {
        let mission = self.campaign().mission(slot)?;
        let key = mission.script_name.rsplit(['/', '\\']).next()?;
        [
            (0, "!ds_lcmission1", "ds_lc_M0101", Payout::Lc),
            (1, "!ds_lcmission2", "ds_lc_M0201", Payout::Lc2),
            (2, "!ds_lcmission3", "ds_lc_M0301", Payout::Lc3),
            (1, "!ds_edmission1", "ls_ed_m01", Payout::Ed1),
            (2, "!ds_edmission2", "ls_ed_m02", Payout::Ed2),
            (3, "!ds_edmission3", "ls_ed_m03", Payout::Ed3),
            (3, "!ds_ucsmission3", "ls_ucs_m03", Payout::Ucs3),
        ]
        .into_iter()
        .find_map(|(id, level, script, payout)| {
            (slot == id
                && mission.mission_name.eq_ignore_ascii_case(level)
                && key.eq_ignore_ascii_case(script))
            .then_some(payout)
        })
    }

    fn pending_payout(&self) -> Option<Payout> {
        let (_, Input::Tell(slot, 1)) = self.history.last()? else {
            return None;
        };
        let slot = u32::try_from(*slot).ok()?;
        self.victory_payout(slot)
    }

    fn apply(&mut self, input: Input) -> io::Result<()> {
        if self.ended() || self.history.len() >= MAX_EVENTS {
            return Err(invalid("campaign ended or event limit reached"));
        }
        let payout = match input {
            Input::Ucs3Payout(_) => Some(Payout::Ucs3),
            Input::Ed1Payout => Some(Payout::Ed1),
            Input::Ed2Payout(_) => Some(Payout::Ed2),
            Input::Ed3Payout(_) => Some(Payout::Ed3),
            Input::LcPayout(_) => Some(Payout::Lc),
            Input::Lc2Payout(_) => Some(Payout::Lc2),
            Input::Lc3Payout(_) => Some(Payout::Lc3),
            _ => None,
        };
        if self.pending_payout() != payout {
            return Err(invalid("out-of-order mission payout"));
        }
        let mut next = self.clone();
        match input {
            Input::Select(slot) => {
                next.host.menu.enabled = false;
                next.tick()?;
                next.vm.event(0, &[slot as i32], &mut next.host)?;
                if !next.levels().iter().any(|l| l.level == 0 && l.active) {
                    return Err(invalid("selection did not activate a surface mission"));
                }
            }
            Input::Tell(first, second) => {
                if self.victory_payout(first as u32).is_some()
                    && (!matches!(second, 1 | 2)
                        || !self
                            .levels()
                            .iter()
                            .any(|l| l.level == 0 && l.active && l.slot == first as u32))
                {
                    return Err(invalid("unexpected campaign result"));
                }
                // A loaded auxiliary level may talk to the campaign before
                // a surface is loaded. g_first_level_mission starts at -1.
                let slot = next.host.last_surface.map_or(-1, |slot| slot as i32);
                next.vm.event(3, &[slot, first, second], &mut next.host)?;
            }
            Input::Finish(won) => next.finish(won, None)?,
            Input::Ucs3Payout(cash)
            | Input::Ed2Payout(cash)
            | Input::Ed3Payout(cash)
            | Input::LcPayout(cash)
            | Input::Lc2Payout(cash)
            | Input::Lc3Payout(cash) => next.finish(true, Some(cash))?,
            Input::Ed1Payout => next.finish(true, Some(10_000))?,
        }
        next.message_ticks
            .resize(next.host.messages.len(), next.ticks);
        next.history.push((self.ticks, input));
        *self = next;
        Ok(())
    }

    // Called on the staged clone so a failing event rolls back the clock,
    // all broadcasts, level destruction and campaign variables together.
    fn finish(&mut self, won: bool, payout: Option<u32>) -> io::Result<()> {
        let slot = self
            .levels()
            .iter()
            .find(|l| l.level == 0 && l.active)
            .ok_or_else(|| invalid("no active campaign surface"))?
            .slot;
        if (won && self.victory_payout(slot).is_some()) != payout.is_some() {
            return Err(invalid("missing or unexpected mission payout"));
        }
        self.advance_clock()?;
        if self.levels().len() == 1 {
            if payout.is_some() {
                return Err(invalid("missing auxiliary levels"));
            }
            // tick_campaign ends a single-level game directly.
            self.host.ended = true;
            return Ok(());
        }
        if let Some(cash) = payout {
            // tick_campaign invokes mission event 13 while the surface
            // still exists, before campaign events 1 and 2.
            let cash = i32::try_from(cash).map_err(|_| invalid("invalid mission balance"))?;
            let args = [3, cash, 0, 0];
            self.host.begin_broadcast()?;
            self.vm.event(12, &args, &mut self.host)?;
            self.host.send_to_levels(0, args);
        }
        let args = [slot as i32, i32::from(won)];
        self.vm.event(1, &args, &mut self.host)?;
        self.host.levels.retain(|l| l.level != 0);
        self.vm.event(2, &args, &mut self.host)?;
        Ok(())
    }

    /// Replay the clock and inputs against the same installed script.
    /// No script bytes, resource names or editable menu flags are stored.
    pub fn save(&self) -> Vec<u8> {
        // Keep the original single-choice checkpoint canonical when possible.
        let legacy = match self.history.as_slice() {
            [] => Some((0, 0)),
            [(at, Input::Select(slot))] => Some((at + 1, *slot)),
            _ => None,
        };
        let mut bytes = Vec::from(*b"M25C");
        bytes.push(if legacy.is_some() { 1 } else { 2 });
        bytes.extend(self.host.script.id().to_le_bytes());
        bytes.extend(self.ticks.to_le_bytes());
        if let Some((when, slot)) = legacy {
            bytes.extend(when.to_le_bytes());
            bytes.extend(slot.to_le_bytes());
        } else {
            for &(tick, input) in &self.history {
                bytes.extend(tick.to_le_bytes());
                match input {
                    Input::Select(slot) => {
                        bytes.push(0);
                        bytes.extend(slot.to_le_bytes());
                    }
                    Input::Tell(first, second) => {
                        bytes.push(1);
                        bytes.extend(first.to_le_bytes());
                        bytes.extend(second.to_le_bytes());
                    }
                    Input::Finish(won) => bytes.extend([2, u8::from(won)]),
                    Input::Ed1Payout => bytes.push(4),
                    Input::Ed3Payout(cash) => {
                        bytes.push(9);
                        bytes.extend(cash.to_le_bytes());
                    }
                    Input::Lc3Payout(cash) => {
                        bytes.push(8);
                        bytes.extend(cash.to_le_bytes());
                    }
                    Input::LcPayout(cash) | Input::Lc2Payout(cash) => {
                        bytes.push(if matches!(input, Input::LcPayout(_)) {
                            6
                        } else {
                            7
                        });
                        bytes.extend(cash.to_le_bytes());
                    }
                    Input::Ucs3Payout(cash) | Input::Ed2Payout(cash) => {
                        bytes.push(if matches!(input, Input::Ucs3Payout(_)) {
                            3
                        } else {
                            5
                        });
                        bytes.extend(cash.to_le_bytes());
                    }
                }
            }
        }
        let mut state = self.vm.save();
        // The campaign can forward the balance without storing it in the
        // VM. Bind its generated recipients and amounts to newer saves.
        if self.history.iter().any(|(_, input)| {
            matches!(
                input,
                Input::Ucs3Payout(_)
                    | Input::Ed1Payout
                    | Input::Ed2Payout(_)
                    | Input::Ed3Payout(_)
                    | Input::LcPayout(_)
                    | Input::Lc2Payout(_)
                    | Input::Lc3Payout(_)
            )
        }) {
            for m in self.messages() {
                state.extend([m.level, m.event as u8]);
                state.extend(m.slot.to_le_bytes());
                for arg in m.args {
                    state.extend(arg.to_le_bytes());
                }
            }
        }
        bytes.extend(checksum(&state).to_le_bytes());
        bytes.extend(checksum(&bytes).to_le_bytes());
        bytes
    }

    pub fn restore(script: &'s Script, bytes: &[u8]) -> io::Result<Self> {
        let (mut data, sum) = bytes
            .split_last_chunk::<8>()
            .ok_or_else(|| invalid("short campaign checkpoint"))?;
        if data.len() > 25 + 13 * MAX_EVENTS
            || checksum(data) != u64::from_le_bytes(*sum)
            || &take(&mut data)? != b"M25C"
        {
            return Err(invalid("damaged campaign checkpoint"));
        }
        let [version] = take(&mut data)?;
        if !matches!(version, 1 | 2) || u64::from_le_bytes(take(&mut data)?) != script.id() {
            return Err(invalid("mismatched campaign checkpoint"));
        }
        let ticks = u32::from_le_bytes(take(&mut data)?);
        if ticks > MAX_TICKS {
            return Err(invalid("campaign checkpoint exceeds tick limit"));
        }
        let (mut path, _) = data
            .split_last_chunk::<8>()
            .ok_or_else(|| invalid("missing campaign VM checksum"))?;
        let mut game = Self::start(script)?;
        let advance = |run: &mut Self, target: u32| -> io::Result<()> {
            if target < run.ticks || target > ticks {
                return Err(invalid("invalid campaign event time"));
            }
            while run.ticks < target {
                run.tick()?;
            }
            Ok(())
        };
        if version == 1 {
            let when = u32::from_le_bytes(take(&mut path)?);
            let slot = u32::from_le_bytes(take(&mut path)?);
            if when != 0 {
                advance(&mut game, when - 1)?;
                game.select(slot)?;
            }
        } else {
            while !path.is_empty() {
                advance(&mut game, u32::from_le_bytes(take(&mut path)?))?;
                match take(&mut path)? {
                    [0] => game.select(u32::from_le_bytes(take(&mut path)?))?,
                    [1] => game.tell_campaign(
                        i32::from_le_bytes(take(&mut path)?),
                        i32::from_le_bytes(take(&mut path)?),
                    )?,
                    [2] => match take(&mut path)? {
                        [won @ 0..=1] => game.finish_surface(won != 0)?,
                        _ => return Err(invalid("invalid mission result")),
                    },
                    [4] => game.finish_ed1()?,
                    [6] => game.finish_lc(u32::from_le_bytes(take(&mut path)?))?,
                    [7] => game.finish_lc2(u32::from_le_bytes(take(&mut path)?))?,
                    [8] => game.finish_lc3(u32::from_le_bytes(take(&mut path)?))?,
                    [5] => game.finish_ed2(u32::from_le_bytes(take(&mut path)?))?,
                    [9] => game.finish_ed3(u32::from_le_bytes(take(&mut path)?))?,
                    [3] => game.finish_ucs3(u32::from_le_bytes(take(&mut path)?))?,
                    _ => return Err(invalid("unknown campaign input")),
                }
            }
        }
        advance(&mut game, ticks)?;
        if game.save() != bytes {
            return Err(invalid("campaign checkpoint replay mismatch"));
        }
        Ok(game)
    }
}
