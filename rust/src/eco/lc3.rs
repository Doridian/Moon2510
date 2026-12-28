//! LC campaign slot 2 on normal difficulty. Run the installed script
//! before actions, then deliver destruction events from the same tick.
//! The script checks occupied tiles independently of the death flags.
use super::lc2::Route;
use super::{Instance, Natives, Script, startup};
use crate::mission::{Layer, Location, Mission};
use crate::session::invalid;
use std::io;

const OWNER: i32 = 17;
const PLAYER: i32 = 256;
const ED: i32 = PLAYER + 2;
const LC: i32 = PLAYER + 3;

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Inputs {
    pub lc_units: u32,
    pub lc_buildings: u32,
    pub ed_buildings: u32,
    pub ed_cash: u32,
    /// Bit i marks any live unit on the tile at mission point 30 + i.
    pub occupied: u16,
}

#[derive(Clone, Default, Debug, PartialEq, Eq)]
pub struct Effects {
    /// SetMoney at startup, distinct from later AddMoney calls.
    pub funding: Option<u32>,
    pub enemy_funding: Option<u32>,
    pub enemy_grant: Option<u32>,
    pub view_mouse: Option<bool>,
    pub map_clicks: Option<bool>,
    pub film: bool,
    pub enemy_ai: Option<bool>,
    pub routes: Vec<Route>,
    /// ShowArea with radius 10 and kinds 3 (scenery and buildings).
    pub reveal: Vec<Location>,
    pub spawns: Vec<startup::Spawn>,
}

#[derive(Clone)]
pub struct Assault<'s> {
    instance: Instance<'s>,
    host: Host<'s>,
}

#[derive(Clone)]
struct Host<'s> {
    script: &'s Script,
    mission: &'s Mission,
    inputs: Inputs,
    effects: Effects,
    // Source can be assigned repeatedly before the destination is set.
    source: Option<(Location, Location)>,
    tick: u32,
    goals: [u8; 2],
    enabled: [bool; 2],
    enemy_ai: bool,
    message: Option<(i32, i32)>,
    outcome: Option<bool>,
    balance: Option<i32>,
    payout: Option<[i32; 4]>,
}

fn word(n: u32) -> io::Result<i32> {
    i32::try_from(n).map_err(|_| invalid("LC3 input exceeds signed word"))
}

impl Host<'_> {
    fn point(&self, n: u32) -> io::Result<Location> {
        // The script sets up a fourth pair of delivery routes to absent
        // points. GetPointX/Y uses the map center in natives_mission.cpp.
        let fallback = (24..=28).contains(&n).then_some(Location {
            x: self.mission.width() / 2,
            y: self.mission.height() / 2,
            layer: Layer::Surface,
        });
        self.mission
            .point(n)
            .or(fallback)
            .filter(|p| p.layer == Layer::Surface)
            .ok_or_else(|| invalid("missing LC3 surface point"))
    }

    fn match_point(&self, range: std::ops::RangeInclusive<u32>, x: i32, y: i32) -> io::Result<u32> {
        for n in range {
            let p = self.point(n)?;
            if (i32::from(p.x), i32::from(p.y)) == (x, y) {
                return Ok(n);
            }
        }
        Err(invalid("unexpected LC3 target"))
    }
}

impl Natives for Host<'_> {
    fn call(&mut self, native: u32, args: &[i32], _: &mut [i32]) -> io::Result<i32> {
        match (native, args) {
            (404, []) => return Ok(1),
            (1110, [OWNER, slot @ 1..=3]) => return Ok(PLAYER + slot),
            (1072, [OWNER, 0..=1, key]) => {
                startup::text(self.script, *key)?;
            }
            (1108, [OWNER, i @ 0..=1, goal @ 1..=2]) => self.goals[*i as usize] = *goal as u8,
            (1109, [OWNER, i @ 0..=1, on @ 0..=1]) => self.enabled[*i as usize] = *on == 1,
            (1114, [2, result @ 1..=2]) if self.message.is_none() => {
                self.message = Some((2, *result))
            }
            (1112, [OWNER, 0]) if self.outcome.is_none() => self.outcome = Some(false),
            (1088, [OWNER, 1]) if self.outcome.is_none() => self.outcome = Some(true),
            (542, [LC]) => return word(self.inputs.lc_units),
            (539, [LC]) => return word(self.inputs.lc_buildings),
            (539, [ED]) => return word(self.inputs.ed_buildings),
            (556, [ED]) => return word(self.inputs.ed_cash),
            (557, [LC, cash @ 0..=i32::MAX]) if self.tick == 1 => {
                self.effects.funding = Some(*cash as u32)
            }
            (557, [ED, cash @ 0..=i32::MAX]) if self.tick == 1 => {
                self.effects.enemy_funding = Some(*cash as u32)
            }
            (558, [ED, cash @ 1..=i32::MAX]) if self.effects.enemy_grant.is_none() => {
                self.effects.enemy_grant = Some(*cash as u32)
            }
            (462, [LC, ..]) if self.tick == 1 && self.effects.spawns.len() < 4 => {
                let spawn = startup::decode_spawn(self.script, self.mission, args)?;
                let handle = 0x1000 + self.effects.spawns.len() as i32;
                self.effects.spawns.push(spawn);
                return Ok(handle);
            }
            (556, [LC]) => return self.balance.ok_or_else(|| invalid("missing LC3 balance")),
            (557, [LC, 0]) if self.balance.is_some() => self.effects.funding = Some(0),
            (403, [0, 3, cash, 0, 0])
                if self.balance == Some(*cash)
                    && self.effects.funding == Some(0)
                    && self.payout.is_none() =>
            {
                self.payout = Some([3, *cash, 0, 0])
            }
            (410, [film]) => {
                startup::text(self.script, *film)?;
                self.effects.film = true;
            }
            (411, [on @ 0..=1]) => self.effects.view_mouse = Some(*on == 1),
            (412, [on @ 0..=1]) => self.effects.map_clicks = Some(*on == 1),
            (532 | 533, [LC]) => {
                let start = self
                    .mission
                    .starts()
                    .iter()
                    .find(|s| s.slot == 3)
                    .ok_or_else(|| invalid("missing LC3 start"))?;
                return Ok(if native == 532 { start.y } else { start.x }.into());
            }
            (1080..=1081, [OWNER, n @ 0..=45]) => {
                let p = self.point(*n as u32)?;
                return Ok(match native {
                    1080 => p.y.into(),
                    _ => p.x.into(),
                });
            }
            (512, [LC]) => return Ok(8),
            (1096, [OWNER, 8, x, y, 0, 10, 3]) if self.effects.reveal.len() < 4 => {
                self.effects
                    .reveal
                    .push(self.point(self.match_point(1..=4, *x, *y)?)?);
            }
            (536, [ED, on @ 0..=1]) => {
                self.enemy_ai = *on == 1;
                self.effects.enemy_ai = Some(self.enemy_ai);
            }
            // Handles are symbolic. The absent route points resolve to
            // the empty center, so their source/destination calls do nothing.
            (1094, [OWNER, x, y]) if self.tick == 3 => {
                let n = self.match_point(9..=28, *x, *y)?;
                return Ok(if self.mission.point(n).is_none() {
                    0
                } else {
                    n as i32
                });
            }
            (1199 | 1201, [0, 0]) if self.tick == 3 => {}
            (1094, [OWNER, x, y]) => {
                let n = self.match_point(30..=45, *x, *y)?;
                return Ok(if self.inputs.occupied & (1 << (n - 30)) != 0 {
                    0x1800 + n as i32
                } else {
                    0
                });
            }
            (1201, [vehicle @ 9..=28, mine @ 9..=28]) if self.tick == 3 => {
                let pair = (self.point(*vehicle as u32)?, self.point(*mine as u32)?);
                if self.source.is_some_and(|last| last != pair) {
                    return Err(invalid("conflicting LC3 route source"));
                }
                self.source = Some(pair);
            }
            (1199, [vehicle @ 9..=28, refinery @ 9..=28])
                if self.tick == 3 && self.effects.routes.len() < 8 =>
            {
                let carrier = self.point(*vehicle as u32)?;
                let (_, source) = self
                    .source
                    .take()
                    .filter(|(at, _)| *at == carrier)
                    .ok_or_else(|| invalid("missing LC3 route source"))?;
                let destination = self.point(*refinery as u32)?;
                self.effects.routes.push(Route {
                    carrier,
                    source,
                    destination,
                });
            }
            (524, [LC]) => return Ok(42), // Name token for presentation.
            // AI tuning, permissions, camera, text and script references.
            (479..=481 | 483 | 484 | 486 | 488 | 489 | 505..=508 | 526 | 527 | 535, _)
            | (560 | 561 | 938 | 1070 | 1084 | 1243 | 1244, _) => {}
            _ => {
                return Err(invalid(format!(
                    "unsupported LC3 call #{native} at tick {}",
                    self.tick
                )));
            }
        }
        Ok(0)
    }
}

impl<'s> Assault<'s> {
    pub fn new(script: &'s Script, mission: &'s Mission) -> io::Result<Self> {
        if script.states().len() != 7
            || script.events().len() != 22
            || script.events()[11..=13].contains(&0)
        {
            return Err(invalid("unexpected LC3 script"));
        }
        Ok(Self {
            instance: Instance::new(script, OWNER)?,
            host: Host {
                script,
                mission,
                inputs: Inputs::default(),
                effects: Effects::default(),
                source: None,
                tick: 0,
                goals: [0; 2],
                enabled: [false; 2],
                enemy_ai: false,
                message: None,
                outcome: None,
                balance: None,
                payout: None,
            },
        })
    }

    pub fn step(&mut self, inputs: Inputs) -> io::Result<Effects> {
        if self.outcome().is_some() {
            return Ok(Effects::default());
        }
        let mut next = self.clone();
        let host = &mut next.host;
        for n in [
            inputs.lc_units,
            inputs.lc_buildings,
            inputs.ed_buildings,
            inputs.ed_cash,
        ] {
            word(n)?;
        }
        host.inputs = inputs;
        host.tick = host
            .tick
            .checked_add(1)
            .ok_or_else(|| invalid("LC3 clock overflow"))?;
        next.instance.tick(host)?;
        if host.source.is_some() {
            return Err(invalid("unfinished LC3 route"));
        }
        let effects = std::mem::take(&mut host.effects);
        *self = next;
        Ok(effects)
    }

    /// These callbacks only set flags. Counts are read at the next poll.
    pub fn lost(&mut self, building: bool) -> io::Result<()> {
        if self.outcome().is_some() {
            return Ok(());
        }
        if self.host.tick == 0 {
            return Err(invalid("LC3 loss before startup"));
        }
        let mut next = self.clone();
        next.instance
            .event(if building { 12 } else { 11 }, &[0x1800], &mut next.host)?;
        *self = next;
        Ok(())
    }

    pub fn finish(&mut self, cash: u32) -> io::Result<[i32; 4]> {
        if self.outcome().is_none() || self.host.balance.is_some() {
            return Err(invalid("unexpected LC3 teardown"));
        }
        let mut next = self.clone();
        next.host.balance = Some(word(cash)?);
        next.instance.event(13, &[], &mut next.host)?;
        let message = next
            .host
            .payout
            .ok_or_else(|| invalid("missing LC3 payout"))?;
        *self = next;
        Ok(message)
    }

    pub fn tick(&self) -> u32 {
        self.host.tick
    }
    pub fn goals(&self) -> [u8; 2] {
        self.host.goals
    }
    pub fn enabled(&self) -> [bool; 2] {
        self.host.enabled
    }
    pub fn enemy_ai(&self) -> bool {
        self.host.enemy_ai
    }
    pub fn outcome(&self) -> Option<bool> {
        self.host.outcome
    }
    pub fn result_tick(&self) -> Option<u32> {
        self.outcome().map(|_| self.tick())
    }
    pub fn campaign_message(&self) -> Option<(i32, i32)> {
        self.host.message
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{archive::Archive, eco::campaign::CampaignRuntime, mission::tests::fixture};

    #[test]
    fn script_bounds_and_failed_calls_are_atomic() -> io::Result<()> {
        let map = Mission::parse(&fixture(true), None)?;
        let mut script = Script {
            variables_size: 8,
            states: vec![0; 7],
            events: vec![0; 22],
            ..Script::default()
        };
        assert!(Assault::new(&script, &map).is_err());
        script.events[11..=12].fill(1);
        script.events[13] = 1;
        let mut game = Assault::new(&script, &map)?;
        assert!(
            game.step(Inputs {
                ed_cash: u32::MAX,
                ..Inputs::default()
            })
            .is_err()
        );
        assert!(game.step(Inputs::default()).is_err());
        assert_eq!(game.tick(), 0);
        assert!(game.lost(true).is_err());
        assert!(game.host.call(1094, &[OWNER, 0, 0], &mut []).is_err());
        assert!(game.finish(0).is_err());
        Ok(())
    }

    fn installed() -> io::Result<(Archive, Script, Mission)> {
        let root = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
        let archive = Archive::open(&root)?;
        let (map, _) = archive.mission("!ds_lcmission3")?;
        let script = archive.script("ds_lc_M0301")?;
        Ok((archive, script, map))
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc3_setup() -> io::Result<()> {
        let (_, script, map) = installed()?;
        let mut game = Assault::new(&script, &map)?;
        let points = (1..=4).map(|i| map.point(i).unwrap()).collect::<Vec<_>>();
        for t in 1..=496 {
            let effects = game.step(Inputs {
                lc_units: 17,
                occupied: if t < 496 { 1 << 15 } else { 0 },
                ..Inputs::default()
            })?;
            let controls = match t {
                1 => Some(false),
                94 => Some(true),
                _ => None,
            };
            assert_eq!(effects.view_mouse, controls);
            assert_eq!(effects.map_clicks, controls);
            assert_eq!(effects.funding, (t == 1).then_some(3_000));
            assert_eq!(effects.enemy_funding, (t == 1).then_some(20_000));
            assert_eq!(effects.film, t == 3);
            assert_eq!(effects.enemy_ai, (t == 3).then_some(true));
            assert_eq!(game.enemy_ai(), t >= 3);
            assert_eq!(game.enabled(), [t >= 94, t >= 496]);
            assert_eq!(game.goals(), [u8::from(t >= 496), 0]);
            assert_eq!(effects.routes.len(), if t == 3 { 6 } else { 0 });
            for (index, route) in effects.routes.iter().enumerate() {
                let i = index as u32;
                let base = 9 + 5 * (i / 2);
                let carrier = base + 3 * (i % 2);
                assert_eq!(Some(route.carrier), map.point(carrier));
                assert_eq!(Some(route.source), map.point(carrier + 1));
                assert_eq!(Some(route.destination), map.point(base + 2));
            }
            if matches!(t, 3 | 295) {
                assert_eq!(effects.reveal, points);
            } else {
                assert!(effects.reveal.is_empty());
            }
            assert_eq!(effects.spawns.len(), if t == 1 { 4 } else { 0 });
            for spawn in effects.spawns {
                assert_eq!(spawn.player, 3);
                assert_eq!(spawn.hull, "LCUMO3");
                assert_eq!(spawn.parts[0].as_deref(), Some("LCWSR3"));
                assert_eq!(spawn.shield, 2);
            }
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc3_death_events_and_checks() -> io::Result<()> {
        let (_, script, map) = installed()?;
        let mut start = Assault::new(&script, &map)?;
        let inputs = Inputs {
            lc_units: 1,
            ed_buildings: 1,
            ed_cash: 100,
            ..Inputs::default()
        };
        while start.tick() < 294 {
            start.step(inputs)?;
        }

        // Phase one requires vehicles even when LC still has buildings.
        let mut loss = start.clone();
        while loss.tick() < 346 {
            loss.step(Inputs {
                lc_buildings: 1,
                ..Inputs::default()
            })?;
            assert_eq!(loss.goals(), [2, 0]);
            assert_eq!(loss.outcome(), (loss.tick() == 346).then_some(false));
        }
        assert_eq!(loss.campaign_message(), Some((2, 2)));
        assert_eq!(loss.finish(300)?, [3, 300, 0, 0]);

        // Vehicle destruction during phase one persists to the first
        // phase two check. It cannot trigger the ED victory check.
        let mut loss = start.clone();
        loss.lost(false)?;
        loss.step(inputs)?;
        while loss.tick() < 547 {
            loss.step(Inputs::default())?;
            assert_eq!(loss.goals(), [1, if loss.tick() >= 496 { 2 } else { 0 }]);
            assert_eq!(loss.outcome(), (loss.tick() == 547).then_some(false));
        }
        assert_eq!(loss.campaign_message(), Some((2, 2)));

        // Both flags are consumed at the first poll, so empty counts
        // alone at the second poll cannot trigger a result.
        start.lost(true)?;
        while start.tick() < 496 {
            assert_eq!(start.step(inputs)?.enemy_grant, None);
        }
        while start.tick() < 517 {
            let effects = start.step(Inputs {
                ed_cash: 99,
                ..Inputs::default()
            })?;
            assert_eq!(effects.enemy_grant, (start.tick() == 517).then_some(3000));
        }
        assert_eq!(start.goals(), [1, 0]);
        assert_eq!(start.outcome(), None);
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc3_victory_payout_and_selection() -> io::Result<()> {
        let (archive, script, map) = installed()?;
        let mut game = Assault::new(&script, &map)?;
        // The ED building check precedes the LC loss check.
        for t in 1..=496 {
            let effects = game.step(Inputs {
                lc_units: u32::from(t <= 295),
                ..Inputs::default()
            })?;
            if t == 94 {
                game.lost(true)?;
            }
            assert_eq!(effects.enemy_grant, None);
            assert_eq!(game.outcome(), (t == 496).then_some(true));
        }
        assert_eq!(game.goals(), [1, 1]);
        assert_eq!(game.campaign_message(), Some((2, 1)));
        assert_eq!(game.result_tick(), Some(496));
        assert!(game.finish(u32::MAX).is_err());
        let payout = game.finish(1750)?;
        assert_eq!(payout, [3, 1750, 0, 0]);
        assert!(game.finish(1750).is_err());
        let campaign = archive.script("campaignlc_ds")?;
        let mut state = CampaignRuntime::start(&campaign)?;
        state.advance_to_choice(200)?;
        state.select(0)?;
        state.tell_campaign(0, 1)?;
        state.finish_lc(500)?;
        state.advance_to_choice(200)?;
        state.select(1)?;
        state.tell_campaign(1, 1)?;
        state.finish_lc2(750)?;
        state.advance_to_choice(200)?;
        state.select(2)?;
        let mut lost = state.clone();
        lost.tell_campaign(2, 2)?;
        assert!(lost.ended() && lost.finish_lc3(1750).is_err());
        state.tell_campaign(2, 1)?;
        let mut state = CampaignRuntime::restore(&campaign, &state.save())?;
        assert!(state.finish_ed2(1750).is_err());
        assert!(state.finish_lc2(1750).is_err());
        assert!(state.finish_surface(true).is_err());
        assert!(state.tick().is_err());
        state.finish_lc3(1750)?;
        assert_eq!(state.outcome(2), Some(1));
        assert_eq!(state.messages().len(), 15);
        for m in &state.messages()[8..12] {
            assert_eq!(m.args, payout);
        }
        state.advance_to_choice(200)?;
        assert_eq!(
            state.choices().map(|entry| entry.slot).collect::<Vec<_>>(),
            vec![3]
        );
        for m in &state.messages()[12..] {
            assert_eq!(m.args, [1, 0, 0, 0]);
        }
        let resumed = CampaignRuntime::restore(&campaign, &state.save())?;
        assert_eq!(resumed.messages(), state.messages());
        Ok(())
    }
}
