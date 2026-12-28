//! LC campaign slot 1. Run the installed ECO before unit actions and accept
//! the victory button immediately. The oracle observes the setup of ED's
//! container routes and attack groups without moving objects or running AI.
use super::{Instance, Natives, Script, startup};
use crate::mission::{Layer, Location, Mission};
use crate::session::invalid;
use std::io;

const OWNER: i32 = 17;
const PLAYER: i32 = 256;
const ED: i32 = PLAYER + 2;
const LC: i32 = PLAYER + 3;

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub enum Difficulty {
    Easy,
    #[default]
    Normal,
    Hard,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Route {
    pub carrier: Location,
    pub source: Location,
    pub destination: Location,
}

#[derive(Clone, Default, Debug, PartialEq, Eq)]
pub struct Effects {
    /// SetMoney at startup, distinct from later AddMoney calls.
    pub funding: Option<u32>,
    pub enemy_funding: Option<u32>,
    pub enemy_grant: Option<u32>,
    pub military_limit: Option<u32>,
    pub view_mouse: Option<bool>,
    pub map_clicks: Option<bool>,
    pub film: bool,
    pub enemy_ai: Option<bool>,
    pub routes: Vec<Route>,
    /// Enemy KillArea calls on easy, with radius in cells.
    pub clear: Vec<(Location, u32)>,
    pub attack: Option<Location>,
    /// RNG state after this tick's draw, if any.
    pub random: Option<u32>,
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
    difficulty: Difficulty,
    buildings: [i32; 2],
    ed_cash: i32,
    random: u32,
    effects: Effects,
    // Source can be assigned repeatedly before the destination is set.
    source: Option<(Location, Location)>,
    tick: u32,
    timers: [u32; 1],
    goal: u8,
    enabled: bool,
    enemy_ai: bool,
    message: Option<(i32, i32)>,
    outcome: Option<bool>,
    balance: Option<i32>,
    payout: Option<[i32; 4]>,
}

fn word(n: u32) -> io::Result<i32> {
    i32::try_from(n).map_err(|_| invalid("LC2 input exceeds signed word"))
}

impl Host<'_> {
    fn point(&self, n: u32) -> io::Result<Location> {
        // GetPointX/Y/Z in src/natives_mission.cpp: easy mode references
        // two absent points. The engine reports each and uses map center.
        let fallback =
            (matches!(n, 2 | 3) && self.difficulty == Difficulty::Easy).then_some(Location {
                x: self.mission.width() / 2,
                y: self.mission.height() / 2,
                layer: Layer::Surface,
            });
        self.mission
            .point(n)
            .or(fallback)
            .filter(|p| p.layer == Layer::Surface)
            .ok_or_else(|| invalid("missing LC2 surface point"))
    }

    fn match_point(&self, range: std::ops::RangeInclusive<u32>, x: i32, y: i32) -> io::Result<u32> {
        for n in range {
            let p = self.point(n)?;
            if (i32::from(p.x), i32::from(p.y)) == (x, y) {
                return Ok(n);
            }
        }
        Err(invalid("unexpected LC2 target"))
    }
}

impl Natives for Host<'_> {
    fn call(&mut self, native: u32, args: &[i32], _: &mut [i32]) -> io::Result<i32> {
        match (native, args) {
            (404, []) => return Ok(self.difficulty as i32),
            (1110, [OWNER, slot @ 1..=3]) => return Ok(PLAYER + slot),
            (1111, [OWNER]) => return word(self.tick),
            (1113, [OWNER, 0, period @ 1..=i32::MAX]) => self.timers[0] = *period as u32,
            (1072, [OWNER, 0, key]) => {
                startup::text(self.script, *key)?;
            }
            (1108, [OWNER, 0, goal @ 1..=2]) => self.goal = *goal as u8,
            (1109, [OWNER, 0, on @ 0..=1]) => self.enabled = *on == 1,
            (1114, [1, result @ 1..=2]) if self.message.is_none() => {
                self.message = Some((1, *result))
            }
            (1112, [OWNER, 0]) if self.outcome.is_none() => self.outcome = Some(false),
            (1088, [OWNER, 1]) if self.outcome.is_none() => self.outcome = Some(true),
            (539, [LC]) => return Ok(self.buildings[0]),
            (539, [ED]) => return Ok(self.buildings[1]),
            (556, [ED]) => return Ok(self.ed_cash),
            (557, [LC, cash @ 0..=i32::MAX]) if self.tick == 1 => {
                self.effects.funding = Some(*cash as u32)
            }
            (557, [ED, cash @ 0..=i32::MAX]) if self.tick == 1 => {
                self.effects.enemy_funding = Some(*cash as u32)
            }
            (558, [ED, cash @ 1..=i32::MAX]) if self.effects.enemy_grant.is_none() => {
                self.effects.enemy_grant = Some(*cash as u32)
            }
            (518, [LC, limit @ 0..=i32::MAX]) => self.effects.military_limit = Some(*limit as u32),
            (556, [LC]) => return self.balance.ok_or_else(|| invalid("missing LC2 balance")),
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
                    .ok_or_else(|| invalid("missing LC2 start"))?;
                return Ok(if native == 532 { start.y } else { start.x }.into());
            }
            (1079..=1081, [OWNER, n @ 0..=28]) => {
                let p = self.point(*n as u32)?;
                return Ok(match native {
                    1079 => 0,
                    1080 => p.y.into(),
                    _ => p.x.into(),
                });
            }
            (512, [ED]) => return Ok(4),
            (1099, [OWNER, 4, x, y, 0, 6])
                if self.difficulty == Difficulty::Easy && self.effects.clear.len() < 2 =>
            {
                let at = self.point(self.match_point(2..=3, *x, *y)?)?;
                self.effects.clear.push((at, 6));
            }
            (536, [ED, on @ 0..=1]) => {
                self.enemy_ai = *on == 1;
                self.effects.enemy_ai = Some(self.enemy_ai);
            }
            // GetUnit results are used exclusively as route endpoints at
            // setup. Keep handles symbolic, identified by numbered tile.
            (1094, [OWNER, x, y]) if self.tick == 3 => {
                return Ok(self.match_point(9..=28, *x, *y)? as i32);
            }
            (1201, [vehicle @ 9..=28, mine @ 9..=28]) => {
                let pair = (self.point(*vehicle as u32)?, self.point(*mine as u32)?);
                if self.source.is_some_and(|last| last != pair) {
                    return Err(invalid("conflicting LC2 route source"));
                }
                self.source = Some(pair);
            }
            (1199, [vehicle @ 9..=28, refinery @ 9..=28]) if self.effects.routes.len() < 8 => {
                let carrier = self.point(*vehicle as u32)?;
                let (_, source) = self
                    .source
                    .take()
                    .filter(|(at, _)| *at == carrier)
                    .ok_or_else(|| invalid("missing LC2 route source"))?;
                let destination = self.point(*refinery as u32)?;
                self.effects.routes.push(Route {
                    carrier,
                    source,
                    destination,
                });
            }
            (5, [2]) if self.effects.random.is_none() => {
                let r = self.random.wrapping_mul(214013).wrapping_add(2531011);
                self.effects.random = Some(r);
                return Ok(((r >> 16) & 1) as i32);
            }
            (493, [ED, x, y, 0]) if self.effects.attack.is_none() => {
                self.effects.attack = Some(self.point(self.match_point(0..=1, *x, *y)?)?);
            }
            (524, [LC]) => return Ok(42), // Name token for presentation.
            // AI tuning, permissions, camera, text and script references.
            (479 | 480 | 483 | 484 | 486 | 488 | 489 | 506..=508 | 526 | 527 | 535, _)
            | (560 | 561 | 938 | 1070 | 1084 | 1243 | 1244, _) => {}
            _ => {
                return Err(invalid(format!(
                    "unsupported LC2 call #{native} at tick {}",
                    self.tick
                )));
            }
        }
        Ok(0)
    }
}

impl<'s> Assault<'s> {
    pub fn new(script: &'s Script, mission: &'s Mission) -> io::Result<Self> {
        Self::with_difficulty(script, mission, Difficulty::Normal)
    }

    pub fn with_difficulty(
        script: &'s Script,
        mission: &'s Mission,
        difficulty: Difficulty,
    ) -> io::Result<Self> {
        if script.states().len() != 6
            || script.events().len() != 22
            || script.events()[0] == 0
            || script.events()[13] == 0
        {
            return Err(invalid("unexpected LC2 script"));
        }
        Ok(Self {
            instance: Instance::new(script, OWNER)?,
            host: Host {
                script,
                mission,
                difficulty,
                buildings: [0; 2],
                ed_cash: 0,
                random: 0,
                effects: Effects::default(),
                source: None,
                tick: 0,
                timers: [0],
                goal: 0,
                enabled: false,
                enemy_ai: false,
                message: None,
                outcome: None,
                balance: None,
                payout: None,
            },
        })
    }

    /// Supply all live buildings per faction, ED credits and RNG state before
    /// unit actions. Timer events fire after the script state even during waits.
    pub fn step(
        &mut self,
        lc_buildings: u32,
        ed_buildings: u32,
        ed_cash: u32,
        random: u32,
    ) -> io::Result<Effects> {
        if self.outcome().is_some() {
            return Ok(Effects::default());
        }
        let mut next = self.clone();
        let host = &mut next.host;
        host.buildings = [word(lc_buildings)?, word(ed_buildings)?];
        host.ed_cash = word(ed_cash)?;
        host.random = random;
        host.tick = host
            .tick
            .checked_add(1)
            .ok_or_else(|| invalid("LC2 clock overflow"))?;
        next.instance.tick(host)?;
        next.instance
            .mission_timers(host, host.tick.into(), |h| &h.timers)?;
        if host.source.is_some() {
            return Err(invalid("unfinished LC2 route"));
        }
        let effects = std::mem::take(&mut host.effects);
        *self = next;
        Ok(effects)
    }

    pub fn finish(&mut self, cash: u32) -> io::Result<[i32; 4]> {
        if self.outcome().is_none() || self.host.balance.is_some() {
            return Err(invalid("unexpected LC2 teardown"));
        }
        let mut next = self.clone();
        next.host.balance = Some(word(cash)?);
        next.instance.event(13, &[], &mut next.host)?;
        let message = next
            .host
            .payout
            .ok_or_else(|| invalid("missing LC2 payout"))?;
        *self = next;
        Ok(message)
    }

    pub fn tick(&self) -> u32 {
        self.host.tick
    }
    pub fn goal(&self) -> u8 {
        self.host.goal
    }
    pub fn enabled(&self) -> bool {
        self.host.enabled
    }
    pub fn timer(&self) -> u32 {
        self.host.timers[0]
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
            states: vec![0; 6],
            events: vec![0; 22],
            ..Script::default()
        };
        assert!(Assault::new(&script, &map).is_err());
        script.events[0] = 1;
        script.events[13] = 1;
        let mut game = Assault::new(&script, &map)?;
        assert!(game.step(1, u32::MAX, 1, 0).is_err());
        assert!(game.step(1, 1, 1, 0).is_err());
        assert_eq!(game.tick(), 0);
        assert_eq!(game.host.call(5, &[2], &mut [])?, 0);
        assert!(game.host.call(5, &[2], &mut []).is_err());
        assert!(game.host.call(1094, &[OWNER, 0, 0], &mut []).is_err());
        assert!(game.finish(0).is_err());
        Ok(())
    }

    fn installed() -> io::Result<(Archive, Script, Mission)> {
        let root = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
        let archive = Archive::open(&root)?;
        let (map, _) = archive.mission("!ds_lcmission2")?;
        let script = archive.script("ds_lc_M0201")?;
        Ok((archive, script, map))
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc2_setup_and_grants() -> io::Result<()> {
        let (_, script, map) = installed()?;
        for (difficulty, cash, grant) in [
            (Difficulty::Easy, Some(5000), 1500),
            (Difficulty::Normal, Some(2000), 3000),
            (Difficulty::Hard, None, 5000),
        ] {
            let mut game = Assault::with_difficulty(&script, &map, difficulty)?;
            for tick in 1..=396 {
                let effects = game.step(1, 1, if tick < 396 { 1000 } else { 999 }, 0)?;
                let controls = match tick {
                    1 => Some(false),
                    94 => Some(true),
                    _ => None,
                };
                assert_eq!(effects.view_mouse, controls);
                assert_eq!(effects.map_clicks, controls);
                assert_eq!(effects.funding, cash.filter(|_| tick == 1));
                assert_eq!(effects.enemy_funding, (tick == 1).then_some(20_000));
                assert_eq!(effects.military_limit, (tick == 1).then_some(35_000));
                assert_eq!(effects.enemy_ai, (tick == 3).then_some(true));
                assert_eq!(effects.film, tick == 3);
                assert_eq!(game.enemy_ai(), tick >= 3);
                assert_eq!(game.enabled(), tick >= 94);
                assert_eq!(game.timer(), if tick >= 94 { 6094 } else { 0 });
                assert_eq!(effects.enemy_grant, (tick == 396).then_some(grant));
                assert_eq!(game.goal(), 0);
                if tick == 3 {
                    assert_eq!(effects.routes.len(), 8);
                    for (i, route) in effects.routes.iter().enumerate() {
                        let base = 9 + 5 * (i as u32 / 2);
                        let side = 1 - i as u32 % 2;
                        assert_eq!(Some(route.carrier), map.point(base + side));
                        assert_eq!(Some(route.source), map.point(base + 3 + side));
                        assert_eq!(Some(route.destination), map.point(base + 2));
                    }
                } else {
                    assert!(effects.routes.is_empty());
                }
                if tick == 94 && difficulty == Difficulty::Easy {
                    let center = Location {
                        x: map.width() / 2,
                        y: map.height() / 2,
                        layer: Layer::Surface,
                    };
                    assert_eq!(effects.clear, [(center, 6); 2]);
                } else {
                    assert!(effects.clear.is_empty());
                }
            }
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc2_timers_and_results() -> io::Result<()> {
        let (archive, script, map) = installed()?;
        let mut game = Assault::new(&script, &map)?;
        let mut random = 12u32;
        // The tenth attack lands inside the defeat delay. Both armies
        // lose their buildings on the same poll, so LC's defeat wins.
        let mut targets = [false; 2];
        for tick in 1..=60948 {
            let buildings = u32::from(tick < 60897);
            let effects = game.step(buildings, buildings, 20_000, random)?;
            if tick % 6094 == 0 {
                random = random.wrapping_mul(214013).wrapping_add(2531011);
                let id = (random >> 16) & 1;
                assert_eq!(effects.random, Some(random));
                assert_eq!(effects.attack, map.point(id));
                targets[id as usize] = true;
            } else {
                assert!(effects.random.is_none() && effects.attack.is_none());
            }
            assert_eq!(game.goal(), if tick >= 60897 { 2 } else { 0 });
            assert_eq!(game.campaign_message(), (tick == 60948).then_some((1, 2)));
            assert_eq!(game.outcome(), (tick == 60948).then_some(false));
        }
        assert_eq!(targets, [true; 2]);
        assert_eq!(game.result_tick(), Some(60948));
        assert_eq!(game.finish(300)?, [3, 300, 0, 0]);

        let mut win = Assault::new(&script, &map)?;
        for tick in 1..=396 {
            let effects = win.step(
                1,
                u32::from(tick <= 195),
                if tick > 195 { 0 } else { 20_000 },
                12,
            )?;
            assert_eq!(effects.enemy_grant, None);
            assert_eq!(win.outcome(), (tick == 396).then_some(true));
        }
        assert_eq!(win.goal(), 1);
        assert_eq!(win.instance.wait(), 20);
        assert_eq!(win.result_tick(), Some(396));
        assert!(win.finish(u32::MAX).is_err());
        let payout = win.finish(1350)?;
        assert_eq!(payout, [3, 1350, 0, 0]);
        assert!(win.finish(1350).is_err());

        let campaign = archive.script("campaignlc_ds")?;
        let mut state = CampaignRuntime::start(&campaign)?;
        state.advance_to_choice(200)?;
        state.select(0)?;
        state.tell_campaign(0, 1)?;
        state.finish_lc(500)?;
        state.advance_to_choice(200)?;
        state.select(1)?;
        let mut lost = state.clone();
        lost.tell_campaign(1, 2)?;
        assert!(lost.ended() && lost.finish_lc2(300).is_err());
        let (slot, result) = win.campaign_message().unwrap();
        state.tell_campaign(slot, result)?;
        let mut state = CampaignRuntime::restore(&campaign, &state.save())?;
        assert!(state.finish_ed1().is_err());
        assert!(state.finish_lc(1350).is_err());
        assert!(state.finish_surface(true).is_err());
        assert!(state.tick().is_err());
        state.finish_lc2(1350)?;
        assert_eq!(state.outcome(1), Some(1));
        assert_eq!(state.messages().len(), 8);
        for m in &state.messages()[4..] {
            assert_eq!(m.args, payout);
        }
        state.advance_to_choice(200)?;
        assert_eq!(
            state.choices().map(|entry| entry.slot).collect::<Vec<_>>(),
            vec![2]
        );
        let resumed = CampaignRuntime::restore(&campaign, &state.save())?;
        assert_eq!(resumed.messages(), state.messages());
        Ok(())
    }
}
