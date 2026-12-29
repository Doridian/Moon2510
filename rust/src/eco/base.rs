//! Run installed auxiliary mission scripts from the campaign clock and broadcasts.
//! All loaded levels tick, even when their participation bit is clear. Each
//! campaign tick and its end events precede mission ticks in src/levels.cpp.
//! These balances include only script grants. The base economy, unit actions,
//! research effects and transport between maps are outside this interpreter.

use super::campaign::{CampaignRuntime, Entry, Level, MissionMessage};
use super::{Instance, Natives, Script, startup};
use crate::archive::Archive;
use crate::mission::{Layer, Mission};
use crate::session::invalid;
use std::{io, rc::Rc};

mod labs;
mod research;
mod transport;
pub use labs::BaseLab;
pub use research::{BaseResearch, ResearchEffect, ResearchEvent};
pub use transport::{ConstructedTransport, Ed4Transport, HomeCarrier, TransportRoute};

const OWNER: i32 = 17;
const PLAYER: i32 = 256;
const MAX_CALLS: u32 = 2048;
// Even the shortest repeating base wait (ten ticks) fits the full
// campaign clock. Scripts waking every tick exhaust this limit earlier.
const MAX_WAKES: u32 = 100_000;

/// Requested player changes in script order. C++ applies research and
/// military limits to the shared player and building permissions per level.
#[derive(Clone, Debug, PartialEq, Eq)]
pub enum Permission {
    Command { id: i32, enabled: bool },
    Building { key: String, enabled: bool },
    Research { key: String, enabled: bool },
    AddResearch { player: u8, key: String },
    AiFeatures { mask: i32, enabled: bool },
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Base {
    pub level: u8,
    pub slot: u32,
    pub player: u8,
    pub active: bool,
    pub ticks: u32,
    pub cash: u32,
    pub military_limit: Option<u32>,
    pub enabled: [bool; 3],
    pub goals: [u8; 3],
    pub delivered: u32,
    pub handled: u32,
    pub state: u32,
    pub wait: u32,
    pub grants: Vec<u32>,
    pub permissions: Vec<Permission>,
    pub view_mouse: Option<bool>,
    pub map_clicks: Option<bool>,
}

// Campaign scripts use the same basenames in different directories. Bind
// the full set, including the two foreign bases, before opening any maps.
fn supports(entry: &Entry, level: Level, home: u8) -> bool {
    let faction = |id| match id {
        1 => "UCS",
        2 => "ED",
        _ => "LC",
    };
    let prefix = if home == 3 { "DS" } else { "LS" };
    let suffix = if level.level == home { "" } else { "script" };
    let variant = if level.level != home {
        "2"
    } else if home == 3 {
        "1"
    } else {
        ""
    };
    let owner = faction(level.level);
    let script = format!("{}\\Missions\\{prefix}_base{owner}{suffix}", faction(home));
    let map = format!("!ds_{owner}mainbase{variant}");
    level.slot == 29 + u32::from(level.level)
        && level.player == Some(level.level)
        && entry.script_name.eq_ignore_ascii_case(&script)
        && entry.mission_name.eq_ignore_ascii_case(&map)
}

impl CampaignRuntime<'_> {
    /// Player and level number of the supported campaign's home base.
    pub fn base_home(&self) -> Option<u8> {
        (1..=3).find(|&home| {
            (1..=3).all(|id| {
                self.campaign()
                    .initial_levels()
                    .iter()
                    .find(|l| l.level == id)
                    .is_some_and(|l| {
                        self.campaign()
                            .mission(l.slot)
                            .is_some_and(|e| supports(e, *l, home))
                    })
            })
        })
    }
    pub fn supports_bases(&self) -> bool {
        self.base_home().is_some()
    }

    /// Reconstruct the three auxiliary VMs from the installed scripts. No VM
    /// bytes or dispatch timestamps are stored in the campaign checkpoint.
    pub fn bases(&self, archive: &Archive) -> io::Result<Vec<Base>> {
        Ok(self.replay_bases(archive, None)?.0)
    }

    fn replay_bases(
        &self,
        archive: &Archive,
        observe: Option<u8>,
    ) -> io::Result<(Vec<Base>, Vec<ResearchEvent>)> {
        let mut events = Vec::new();
        if self.levels().iter().all(|l| l.level == 0) {
            return Ok((Vec::new(), events));
        }
        let home = self
            .base_home()
            .ok_or_else(|| invalid("unsupported auxiliary base layout"))?;
        let mut bases = Vec::new();
        for id in 1..=3 {
            let level = self
                .levels()
                .iter()
                .find(|l| l.level == id)
                .ok_or_else(|| invalid("missing auxiliary level"))?;
            let entry = self
                .campaign()
                .mission(level.slot)
                .ok_or_else(|| invalid("missing base registration"))?;
            let script = archive.script(&format!("Scripts/Campaigns/{}", entry.script_name))?;
            let (mission, _) = archive.mission(&entry.mission_name)?;
            let mut runner = Runner::new(&script, &mission, *level, id == home)?;
            runner.host.trace.player = observe;
            for (t, msg) in self.timed_messages().filter(|(_, msg)| msg.level == id) {
                // Dispatch immediately, before the level's tick. Several
                // messages can arrive during one campaign teardown.
                runner.advance(t.saturating_sub(1))?;
                runner.deliver(t, msg)?;
            }
            runner.advance(self.ticks())?;
            let (base, trace) = runner.finish();
            bases.push(base);
            events.extend(trace);
        }
        // Base runs are appended in ascending level order. A stable sort
        // preserves that ordering, including each VM's order within a tick.
        events.sort_by_key(|e| e.tick);
        Ok((bases, events))
    }
}

#[derive(Clone)]
struct Host<'s> {
    script: &'s Script,
    mission: &'s Mission,
    base: Base,
    // Most wakes touch neither permissions nor their resource names.
    permissions: Rc<Vec<Permission>>,
    calls: u32,
    trace: research::Trace,
}

impl Natives for Host<'_> {
    fn call(&mut self, n: u32, args: &[i32], _: &mut [i32]) -> io::Result<i32> {
        if self.calls >= MAX_CALLS {
            return Err(invalid("base native limit reached"));
        }
        self.calls += 1;
        let b = &mut self.base;
        let p = PLAYER + i32::from(b.player);
        let id = |k: i32| startup::text(self.script, k);
        let mut record = |effect| {
            self.trace.permission(b.player, &effect);
            Rc::make_mut(&mut self.permissions).push(effect);
        };
        match (n, args) {
            (1110, [OWNER, slot @ 1..=3]) => return Ok(PLAYER + slot),
            (557, [player, cash @ 0..=i32::MAX]) if *player == p => {
                b.cash = *cash as u32;
                self.trace.record(b.player, ResearchEffect::SetCash(b.cash));
            }
            (558, [player, cash @ 0..=i32::MAX]) if *player == p => {
                b.cash = (b.cash as i32)
                    .checked_add(*cash)
                    .ok_or_else(|| invalid("base balance exceeds signed word"))?
                    as u32;
                b.grants.push(*cash as u32);
                self.trace
                    .record(b.player, ResearchEffect::AddCash(*cash as u32));
            }
            (518, [player, limit @ 0..=i32::MAX]) if *player == p => {
                b.military_limit = Some(*limit as u32)
            }
            (505, [player, command, on @ 0..=1]) if *player == p => record(Permission::Command {
                id: *command,
                enabled: *on == 1,
            }),
            (506, [player, key, on @ 0..=1]) if *player == p => record(Permission::Building {
                key: id(*key)?,
                enabled: *on == 1,
            }),
            // DS_baseLC grants research to other persistent players too.
            (507, [player @ 257..=259, key]) => record(Permission::AddResearch {
                player: (*player - PLAYER) as u8,
                key: id(*key)?,
            }),
            (508, [player, key, on @ 0..=1]) if *player == p => record(Permission::Research {
                key: id(*key)?,
                enabled: *on == 1,
            }),
            (535, [player, mask, on @ 0..=1]) if *player == p => record(Permission::AiFeatures {
                mask: *mask,
                enabled: *on == 1,
            }),
            (1072, [OWNER, 0..=2, key]) => {
                id(*key)?;
            }
            (1108, [OWNER, k @ 0..=2, state @ 0..=2]) => b.goals[*k as usize] = *state as u8,
            (1109, [OWNER, k @ 0..=2, on @ 0..=1]) => b.enabled[*k as usize] = *on == 1,
            (411, [on @ 0..=1]) => b.view_mouse = Some(*on == 1),
            (412, [on @ 0..=1]) => b.map_clicks = Some(*on == 1),
            (532 | 533, [player]) if *player == p => {
                let start = self
                    .mission
                    .starts()
                    .iter()
                    .find(|s| s.slot == b.player)
                    .ok_or_else(|| invalid("missing base player"))?;
                return Ok(if n == 532 { start.y } else { start.x }.into());
            }
            (1080 | 1081, [OWNER, k @ 0..=i32::MAX]) => {
                let point = self
                    .mission
                    .point(*k as u32)
                    .filter(|p| p.layer == Layer::Surface)
                    .ok_or_else(|| invalid("missing base point"))?;
                return Ok(if n == 1080 { point.y } else { point.x }.into());
            }
            (524, [player]) if *player == p => return Ok(42), // Name token for briefings.
            (526 | 527, [player, ..]) if *player == p => {}
            (560 | 561, _) | (1084, [OWNER]) => {} // Player references and camera.
            (938 | 1070, [OWNER, key, ..]) => {
                id(*key)?;
            }
            _ => {
                return Err(invalid(format!(
                    "unsupported auxiliary call #{n} or invalid arguments"
                )));
            }
        }
        Ok(0)
    }
}

struct Runner<'s> {
    vm: Instance<'s>,
    host: Host<'s>,
    wakes: u32,
}

impl<'s> Runner<'s> {
    fn new(script: &'s Script, mission: &'s Mission, l: Level, home: bool) -> io::Result<Self> {
        if script.events().len() != 22
            || script
                .events()
                .iter()
                .enumerate()
                .any(|(i, &pc)| (pc != 0) != (home && i == 14))
        {
            return Err(invalid("unsupported base event layout"));
        }
        let base = Base {
            level: l.level,
            slot: l.slot,
            player: l.player.ok_or_else(|| invalid("missing base owner"))?,
            active: l.active,
            ticks: 0,
            cash: 0,
            military_limit: None,
            enabled: [false; 3],
            goals: [0; 3],
            delivered: 0,
            handled: 0,
            state: 0,
            wait: 0,
            grants: Vec::new(),
            permissions: Vec::new(),
            view_mouse: None,
            map_clicks: None,
        };
        Ok(Self {
            vm: Instance::new(script, OWNER)?,
            host: Host {
                script,
                mission,
                base,
                permissions: Rc::default(),
                calls: 0,
                trace: research::Trace::default(),
            },
            wakes: 0,
        })
    }

    fn advance(&mut self, until: u32) -> io::Result<()> {
        if until < self.host.base.ticks {
            return Err(invalid("out-of-order base delivery"));
        }
        // The campaign's replay ceiling bounds the total number of ticks.
        while self.host.base.ticks < until {
            if self.vm.wait() == 0 {
                if self.wakes >= MAX_WAKES {
                    return Err(invalid("base state limit reached"));
                }
                self.wakes += 1;
            }
            self.host.trace.tick = self.host.base.ticks + 1;
            self.vm.tick(&mut self.host)?;
            self.host.base.ticks += 1;
        }
        Ok(())
    }

    fn deliver(&mut self, tick: u32, msg: MissionMessage) -> io::Result<()> {
        let b = &self.host.base;
        if msg.event != 14 || msg.level != b.level || msg.slot != b.slot {
            return Err(invalid("unexpected auxiliary message"));
        }
        self.host.trace.tick = tick;
        self.vm.event(msg.event, &msg.args, &mut self.host)?;
        self.host.base.delivered += 1;
        self.host.base.handled += u32::from(self.host.script.events()[msg.event] != 0);
        Ok(())
    }
    fn finish(self) -> (Base, Vec<ResearchEvent>) {
        let base = Base {
            state: self.vm.variables()[0] as u32,
            wait: self.vm.wait(),
            permissions: Rc::unwrap_or_clone(self.host.permissions),
            ..self.host.base
        };
        (base, Rc::unwrap_or_clone(self.host.trace.events))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::mission::tests::fixture;
    use std::path::PathBuf;

    fn installed() -> io::Result<Archive> {
        Archive::open(&PathBuf::from(std::env::var_os("MOON_WD").unwrap()))
    }

    #[test]
    fn validates_scripts_recipients_and_balances() -> io::Result<()> {
        let mission = Mission::parse(&fixture(true), None)?;
        let mut script = Script {
            variables_size: 8,
            states: vec![0],
            events: vec![0; 22],
            ..Script::default()
        };
        let level = Level {
            level: 2,
            slot: 31,
            player: Some(2),
            active: false,
        };
        let entry = Entry {
            slot: 31,
            mission_name: "!ds_edmainbase".into(),
            script_name: "ED\\Missions\\LS_baseED".into(),
        };
        assert!(supports(&entry, level, 2));
        assert!(!supports(&entry, level, 1));
        assert!(!supports(
            &entry,
            Level {
                player: Some(3),
                ..level
            },
            2
        ));
        assert!(Runner::new(&script, &mission, level, true).is_err());
        let mut runner = Runner::new(&script, &mission, level, false)?;
        let msg = MissionMessage {
            level: 2,
            slot: 31,
            event: 14,
            args: [3, 1000, 0, 0],
        };
        assert!(
            runner
                .deliver(0, MissionMessage { slot: 30, ..msg })
                .is_err()
        );
        assert!(
            runner
                .deliver(0, MissionMessage { event: 15, ..msg })
                .is_err()
        );
        runner.deliver(0, msg)?;
        assert_eq!(runner.host.base.delivered, 1);
        assert_eq!(runner.host.base.handled, 0);
        assert_eq!(runner.host.base.cash, 0);
        runner.host.call(557, &[258, 100], &mut [])?;
        assert!(runner.host.call(558, &[259, 100], &mut []).is_err());
        assert!(runner.host.call(558, &[258, -1], &mut []).is_err());
        assert!(runner.host.call(558, &[258, i32::MAX], &mut []).is_err());
        assert_eq!(runner.host.base.cash, 100);
        assert!(runner.host.call(1108, &[OWNER, 3, 0], &mut []).is_err());
        runner.wakes = MAX_WAKES;
        assert!(runner.advance(1).is_err());
        script.events[13] = 1;
        assert!(Runner::new(&script, &mission, level, false).is_err());
        Ok(())
    }

    fn restored(
        run: &CampaignRuntime<'_>,
        script: &Script,
        archive: &Archive,
    ) -> io::Result<Vec<Base>> {
        let before = run.bases(archive)?;
        let after = CampaignRuntime::restore(script, &run.save())?.bases(archive)?;
        assert_eq!(before, after);
        assert!(before.iter().all(|b| b.ticks == run.ticks()));
        Ok(before)
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc_grants_and_delayed_goal_change() -> io::Result<()> {
        let data = installed()?;
        let script = data.script("campaignlc_ds")?;
        let mut run = CampaignRuntime::start(&script)?;
        assert!(run.supports_bases());
        assert_eq!(run.base_home(), Some(3));
        run.advance_to_choice(200)?;
        let bases = restored(&run, &script, &data)?;
        assert_eq!(bases[2].military_limit, Some(20_000));
        assert_eq!(bases[2].cash, 5000);
        assert!(
            bases[2]
                .permissions
                .iter()
                .any(|p| matches!(p, Permission::AddResearch { player: 1, .. }))
        );
        let mut payouts = Vec::new();
        for slot in 0..=2 {
            run.advance_to_choice(200)?;
            run.select(slot)?;
            for _ in 0..1000 {
                run.tick()?;
            }
            run.tell_campaign(slot as i32, 1)?;
            match slot {
                0 => run.finish_lc(1000)?,
                1 => run.finish_lc2(2000)?,
                _ => run.finish_lc3(3000)?,
            }
            payouts.push(ResearchEvent {
                tick: run.ticks(),
                effect: ResearchEffect::AddCash((slot + 1) * 1000),
            });
        }
        let events = run.research_events(&data, 3)?;
        let replay = CampaignRuntime::restore(&script, &run.save())?;
        assert_eq!(events, replay.research_events(&data, 3)?);
        assert!(events.is_sorted_by_key(|e| e.tick));
        assert_eq!(
            events
                .into_iter()
                .filter(|e| matches!(e.effect, ResearchEffect::AddCash(_)))
                .collect::<Vec<_>>(),
            payouts
        );
        let bases = restored(&run, &script, &data)?;
        for b in &bases[..2] {
            assert_eq!((b.delivered, b.handled, b.cash), (4, 0, 10_000));
        }
        let b = &bases[2];
        assert_eq!((b.delivered, b.handled, b.cash), (4, 4, 11_000));
        assert_eq!(b.grants, [1000, 2000, 3000]);
        assert_eq!(b.state, 4);
        assert_eq!(b.goals, [0, 0, 0]);
        for _ in 0..b.wait {
            run.tick()?;
        }
        assert_eq!(run.bases(&data)?[2].state, 4);
        run.tick()?;
        let bases = restored(&run, &script, &data)?;
        assert_eq!(bases[2].goals, [1, 0, 0]);
        assert_eq!(bases[2].enabled, [true, true, false]);
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed_payouts_and_inactive_levels() -> io::Result<()> {
        let data = installed()?;
        let script = data.script("campaignED_LS")?;
        let mut run = CampaignRuntime::start(&script)?;
        assert_eq!(run.base_home(), Some(2));
        for slot in 1..=2 {
            run.advance_to_choice(200)?;
            run.select(slot)?;
            for _ in 0..1000 {
                run.tick()?;
            }
            run.tell_campaign(slot as i32, 1)?;
            if slot == 1 {
                run.finish_ed1()?;
            } else {
                run.finish_ed2(2300)?;
            }
        }
        let bases = restored(&run, &script, &data)?;
        assert_eq!(bases[1].grants, [10_000, 2300]);
        assert_eq!(bases[1].cash, 42_300);
        assert_eq!(bases[1].enabled, [true, false, false]);
        for b in [&bases[0], &bases[2]] {
            assert!(!b.active);
            assert_eq!((b.delivered, b.handled, b.cash), (2, 0, 10_000));
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ucs_activation_wait_and_grant() -> io::Result<()> {
        let data = installed()?;
        let script = data.script("campaignUCS_LS")?;
        let mut run = CampaignRuntime::start(&script)?;
        assert_eq!(run.base_home(), Some(1));
        assert!(
            run.bases(&data)?
                .iter()
                .all(|b| b.ticks == 0 && b.cash == 0 && !b.active)
        );
        for _ in 0..400 {
            run.tick()?;
        }
        run.tell_campaign(1, 1)?;
        run.finish_surface(true)?;
        run.advance_to_choice(200)?;
        for _ in 0..60_077 {
            run.tick()?;
        }
        run.tell_campaign(2, 1)?;
        run.finish_surface(true)?;
        let bases = restored(&run, &script, &data)?;
        let b = &bases[0];
        assert_eq!(b.state, 9);
        assert_eq!((b.delivered, b.handled, b.cash), (1, 1, 20_000));
        assert_eq!(b.military_limit, Some(200_000));
        for _ in 0..=b.wait {
            run.tick()?;
        }
        let b = &run.bases(&data)?[0];
        assert_eq!(
            (b.state, b.view_mouse, b.map_clicks),
            (1, Some(false), Some(false))
        );
        for _ in 0..153 {
            run.tick()?;
        }
        let b = &run.bases(&data)?[0];
        assert_eq!(
            (b.state, b.view_mouse, b.map_clicks),
            (7, Some(true), Some(true))
        );
        run.advance_to_choice(200)?;
        run.select(3)?;
        run.tell_campaign(3, 1)?;
        run.finish_ucs3(3000)?;
        let bases = restored(&run, &script, &data)?;
        assert!(bases[0].active);
        assert_eq!(bases[0].cash, 23_000);
        assert_eq!(bases[0].grants, [3000]);
        Ok(())
    }
}
