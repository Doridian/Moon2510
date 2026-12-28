use super::{Campaign, Entry, Instance, Level, Script, Setup};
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

// Keep checkpoint reconstruction bounded. The chooser runs only up to the
// first surface mission. Mission outcomes require a separate simulation.
const MAX_TICKS: u32 = 4096;

/// A live campaign interpreter through the first player selection. It runs
/// no level scripts, combat, timers set by custom scripts or mission endings.
#[derive(Clone)]
pub struct CampaignRuntime<'s> {
    vm: Instance<'s>,
    host: Setup<'s>,
    ticks: u32,
    /// One-based dispatch tick and the player's slot, if selected.
    selection: Option<(u32, u32)>,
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
        };
        let mut vm = Instance::new(script, 0)?;
        vm.tick(&mut host)?;
        host.registering = false;
        host.campaign.levels.clone_from(&host.levels);
        Ok(Self {
            vm,
            host,
            ticks: 0,
            selection: None,
        })
    }

    pub fn campaign(&self) -> &Campaign {
        &self.host.campaign
    }

    pub fn levels(&self) -> &[Level] {
        &self.host.levels
    }

    pub fn ticks(&self) -> u32 {
        self.ticks
    }

    pub fn tick(&mut self) -> io::Result<()> {
        if self.ticks >= MAX_TICKS {
            return Err(invalid("campaign selection tick limit reached"));
        }
        self.vm.tick(&mut self.host)?;
        self.ticks += 1;
        Ok(())
    }

    /// Wait at most max_ticks for a selectable mission or a loaded surface.
    /// Returns elapsed campaign ticks, including zero for an immediate start.
    pub fn advance_to_choice(&mut self, max_ticks: u32) -> io::Result<u32> {
        let start = self.ticks;
        while self.ticks - start < max_ticks
            && !self.can_choose()
            && !self.levels().iter().any(|l| l.level == 0)
        {
            self.tick()?;
        }
        Ok(self.ticks - start)
    }

    pub fn choices(&self) -> impl Iterator<Item = &Entry> {
        let enabled = self.host.menu.enabled
            && self.campaign().has_selection_event()
            && self.selection.is_none()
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
        let mut next = self.clone();
        next.host.menu.enabled = false;
        next.tick()?;
        next.vm.event(0, &[slot as i32], &mut next.host)?;
        if !next.levels().iter().any(|l| l.level == 0 && l.active) {
            return Err(invalid("selection did not activate a surface mission"));
        }
        next.selection = Some((next.ticks, slot));
        *self = next;
        Ok(())
    }

    /// The checkpoint contains only the script identity, clock, choice,
    /// and checksums. Replaying that input reconstructs the VM and menu
    /// from the same installed script without trusting serialized flags.
    pub fn save(&self) -> Vec<u8> {
        let mut bytes = Vec::from(*b"M25C\x01");
        bytes.extend(self.host.script.id().to_le_bytes());
        let (when, slot) = self.selection.unwrap_or_default();
        for n in [self.ticks, when, slot] {
            bytes.extend(n.to_le_bytes());
        }
        bytes.extend(checksum(&self.vm.save()).to_le_bytes());
        bytes.extend(checksum(&bytes).to_le_bytes());
        bytes
    }

    pub fn restore(script: &'s Script, bytes: &[u8]) -> io::Result<Self> {
        let (mut data, sum) = bytes
            .split_last_chunk::<8>()
            .ok_or_else(|| invalid("short campaign checkpoint"))?;
        if data.len() != 33
            || checksum(data) != u64::from_le_bytes(*sum)
            || &take(&mut data)? != b"M25C\x01"
            || u64::from_le_bytes(take(&mut data)?) != script.id()
        {
            return Err(invalid("damaged or mismatched campaign checkpoint"));
        }
        let ticks = u32::from_le_bytes(take(&mut data)?);
        let when = u32::from_le_bytes(take(&mut data)?);
        let slot = u32::from_le_bytes(take(&mut data)?);
        if ticks > MAX_TICKS || when > ticks || when == 0 && slot != 0 {
            return Err(invalid("invalid campaign selection path"));
        }
        let mut game = Self::start(script)?;
        for tick in 1..=ticks {
            if tick == when {
                game.select(slot)?;
            } else {
                game.tick()?;
            }
        }
        if game.save() != bytes {
            return Err(invalid("campaign checkpoint replay mismatch"));
        }
        Ok(game)
    }
}
