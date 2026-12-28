//! Installed LC campaign opening (slot 0). Observe the scripted requests
//! before each surface tick. The host does not place units, play film or
//! implement AI. It accepts the end button immediately on success.
use super::{
    Instance, Natives, Script,
    startup::{self, Spawn},
};
use crate::mission::{Layer, Location, Mission};
use crate::session::invalid;
use std::io;

const OWNER: i32 = 17;
const PLAYER: i32 = 256;
const ED: i32 = PLAYER + 2;
const LC: i32 = PLAYER + 3;

#[derive(Clone, Default, Debug, PartialEq, Eq)]
pub struct Effects {
    pub funding: Option<u32>,
    pub view_mouse: Option<bool>,
    pub map_clicks: Option<bool>,
    pub film: bool,
    pub enemy_ai: Option<bool>,
    pub preferred_kind: Option<u32>,
    pub attack: Option<Location>,
    pub wave: Option<u32>,
    pub spawns: Vec<Spawn>,
    pub random: Option<u32>,
    pub clear_enemy: bool,
}

#[derive(Clone)]
pub struct Defense<'s> {
    instance: Instance<'s>,
    host: Host<'s>,
}

#[derive(Clone)]
struct Host<'s> {
    script: &'s Script,
    mission: &'s Mission,
    research: i32,
    enemies: i32,
    random: u32,
    effects: Effects,
    tick: u32,
    timers: [u32; 2],
    goals: [u8; 2],
    enabled: [bool; 2],
    message: Option<(i32, i32)>,
    outcome: Option<bool>,
    balance: Option<i32>,
    payout: Option<[i32; 4]>,
}

fn word(n: u32) -> io::Result<i32> {
    i32::try_from(n).map_err(|_| invalid("LC mission value exceeds signed word"))
}

impl Host<'_> {
    fn point(&self, n: u32) -> io::Result<Location> {
        self.mission
            .point(n)
            .filter(|p| p.layer == Layer::Surface)
            .ok_or_else(|| invalid("missing LC surface point"))
    }
}

impl Natives for Host<'_> {
    fn call(&mut self, native: u32, args: &[i32], _: &mut [i32]) -> io::Result<i32> {
        match (native, args) {
            (404, []) => return Ok(1),
            (1110, [OWNER, slot @ 1..=3]) => return Ok(PLAYER + slot),
            (1111, [OWNER]) => return word(self.tick),
            (1113, [OWNER, id @ 0..=1, period]) if *period >= 0 => {
                self.timers[*id as usize] = *period as u32
            }
            (1072, [OWNER, 0..=1, key]) => {
                startup::text(self.script, *key)?;
            }
            (1108, [OWNER, i @ 0..=1, result @ 0..=2]) => self.goals[*i as usize] = *result as u8,
            (1109, [OWNER, i @ 0..=1, on @ 0..=1]) => self.enabled[*i as usize] = *on == 1,
            (1114, [0, result @ 1..=2]) if self.message.is_none() => {
                self.message = Some((0, *result))
            }
            (1112, [OWNER, 0]) if self.outcome.is_none() => self.outcome = Some(false),
            (1088, [OWNER, 1]) if self.outcome.is_none() => self.outcome = Some(true),
            (556, [LC]) => {
                return self
                    .balance
                    .ok_or_else(|| invalid("LC balance unavailable before teardown"));
            }
            (557, [LC, cash])
                if (self.tick == 1 && *cash >= 0) || (self.balance.is_some() && *cash == 0) =>
            {
                self.effects.funding = Some(*cash as u32)
            }
            (403, [0, 3, cash, 0, 0]) if self.balance == Some(*cash) && self.payout.is_none() => {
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
                    .ok_or_else(|| invalid("missing LC start"))?;
                return Ok(if native == 532 { start.y } else { start.x }.into());
            }
            (1080 | 1081, [OWNER, n @ 0..=4]) => {
                let p = self.point(*n as u32)?;
                return Ok(if native == 1080 { p.y } else { p.x }.into());
            }
            (1089, [OWNER]) => return Ok(self.mission.height().into()),
            (1091, [OWNER]) => return Ok(self.mission.width().into()),
            (512, [ED]) => return Ok(4),
            (1099, [OWNER, 4, x, y, 0, 200])
                if *x == i32::from(self.mission.width() / 2)
                    && *y == i32::from(self.mission.height() / 2) =>
            {
                self.effects.clear_enemy = true
            }
            (538, [LC, 12]) => return Ok(self.research),
            (542, [ED]) => return Ok(self.enemies),
            // The final wave queries land movement alone. GetNumberOfUnits_541
            // in src/natives_count.cpp requires a class bit as well (original
            // 0x589950 tests class before 0x589977 tests movement). No unit
            // matches mask 1, even when tanks are still on the map.
            (541, [ED, 1]) => return Ok(0),
            (536, [ED, on @ 0..=1]) => self.effects.enemy_ai = Some(*on == 1),
            (474, [ED]) => self.effects.preferred_kind = None,
            (475, [ED, kind @ (2 | 9 | 12 | 23)]) => {
                self.effects.preferred_kind = Some(*kind as u32)
            }
            (462 | 463, [ED, _, _, 0, 0, _, _, 0, 0, 0, ..]) if self.effects.spawns.len() < 72 => {
                let spawn = startup::decode_spawn(self.script, self.mission, args)?;
                if spawn.at != self.point(3)? && spawn.at != self.point(4)? {
                    return Err(invalid("unexpected LC wave origin"));
                }
                self.effects.spawns.push(spawn);
                // Handles are used for reference bookkeeping only.
                return Ok(4095 + self.effects.spawns.len() as i32);
            }
            (494, [ED, x, y, 0]) if self.effects.attack.is_none() => {
                for n in 0..=2 {
                    let p = self.point(n)?;
                    if i32::from(p.x) == *x && i32::from(p.y) == *y {
                        self.effects.attack = Some(p);
                        return Ok(0);
                    }
                }
                return Err(invalid("unexpected LC attack point"));
            }
            (5, [3]) if self.effects.random.is_none() => {
                let r = self.random.wrapping_mul(214013).wrapping_add(2531011);
                self.effects.random = Some(r);
                return Ok(((r >> 16) & 0x7fff) as i32 % 3);
            }
            (813, [OWNER, key, n @ 1..=6]) => {
                startup::text(self.script, *key)?;
                self.effects.wave = Some(*n as u32);
            }
            (524, [LC]) => return Ok(42), // Name token for presentation.
            // AI settings, permissions, camera, text and reference bookkeeping.
            (473 | 479 | 480 | 483 | 486 | 489 | 506 | 508 | 526 | 527 | 535, _)
            | (560 | 561 | 938 | 1070 | 1084 | 1243 | 1244, _) => {}
            _ => {
                return Err(invalid(format!(
                    "unsupported LC call #{native} at tick {}",
                    self.tick
                )));
            }
        }
        Ok(0)
    }
}

impl<'s> Defense<'s> {
    pub fn new(script: &'s Script, mission: &'s Mission) -> io::Result<Self> {
        if script.states().len() != 7
            || script.events().len() != 22
            || [0, 1, 13].iter().any(|&n| script.events()[n] == 0)
        {
            return Err(invalid("unexpected LC defense script"));
        }
        Ok(Self {
            instance: Instance::new(script, OWNER)?,
            host: Host {
                mission,
                script,
                research: 0,
                enemies: 0,
                random: 0,
                effects: Effects::default(),
                tick: 0,
                timers: [0; 2],
                goals: [0; 2],
                enabled: [false; 2],
                message: None,
                outcome: None,
                balance: None,
                payout: None,
            },
        })
    }

    /// Supply surviving LC research centers (building purpose 12), all
    /// surviving ED vehicles, and the generator state before unit actions.
    pub fn step(&mut self, research: u32, enemies: u32, random: u32) -> io::Result<Effects> {
        if self.outcome().is_some() {
            return Ok(Effects::default());
        }
        let mut next = self.clone();
        let host = &mut next.host;
        host.research = word(research)?;
        host.enemies = word(enemies)?;
        host.random = random;
        host.tick = host
            .tick
            .checked_add(1)
            .ok_or_else(|| invalid("LC clock overflow"))?;
        next.instance.tick(host)?;
        next.instance
            .mission_timers(host, host.tick.into(), |h| &h.timers)?;
        let effects = std::mem::take(&mut host.effects);
        *self = next;
        Ok(effects)
    }

    pub fn finish(&mut self, cash: u32) -> io::Result<[i32; 4]> {
        if self.outcome().is_none() || self.host.balance.is_some() {
            return Err(invalid("unexpected LC defense teardown"));
        }
        let mut next = self.clone();
        next.host.balance = Some(word(cash)?);
        next.instance.event(13, &[], &mut next.host)?;
        if next.host.effects.funding != Some(0) {
            return Err(invalid("missing LC balance reset"));
        }
        let payout = next
            .host
            .payout
            .ok_or_else(|| invalid("missing LC payout"))?;
        *self = next;
        Ok(payout)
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
    pub fn timers(&self) -> [u32; 2] {
        self.host.timers
    }
    pub fn outcome(&self) -> Option<bool> {
        self.host.outcome
    }
    pub fn campaign_message(&self) -> Option<(i32, i32)> {
        self.host.message
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::archive::Archive;
    use crate::mission::tests::fixture;

    #[test]
    fn land_bit_alone_never_matches_a_unit_class() -> io::Result<()> {
        let map = Mission::parse(&fixture(true), None)?;
        let script = Script {
            variables_size: 8,
            states: vec![0; 7],
            events: vec![1; 22],
            ..Script::default()
        };
        let mut game = Defense::new(&script, &map)?;
        game.host.enemies = 72;
        assert_eq!(game.host.call(542, &[ED], &mut [])?, 72);
        assert_eq!(game.host.call(541, &[ED, 1], &mut [])?, 0);
        assert!(game.host.call(541, &[ED, 0x2001], &mut []).is_err());
        assert!(game.step(u32::MAX, 0, 0).is_err());
        assert_eq!(game.tick(), 0);
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc_defense() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let archive = Archive::open(std::path::Path::new(&dir))?;
        let (map, _) = archive.mission("!ds_lcmission1")?;
        let script = archive.script("ds_lc_M0101")?;
        let mut game = Defense::new(&script, &map)?;
        assert!(game.finish(0).is_err());
        for tick in 1..=194 {
            let effects = game.step(3, 28, 12)?;
            let controls = match tick {
                1 => Some(false),
                94 => Some(true),
                _ => None,
            };
            assert_eq!(effects.funding, (tick == 1).then_some(3000));
            assert_eq!(effects.film, tick == 3);
            assert_eq!(effects.view_mouse, controls);
            assert_eq!(effects.map_clicks, controls);
            assert_eq!(effects.enemy_ai, (tick == 94).then_some(true));
            assert_eq!(effects.preferred_kind, (tick == 94).then_some(2));
            assert_eq!(effects.attack, map.point(2).filter(|_| tick == 94));
            assert_eq!(game.enabled(), [tick >= 94, false]);
        }
        // The research loss takes priority even on the initial wipe tick.
        let mut lost = game.clone();
        for tick in 195..=246 {
            lost.step(2, 0, 12)?;
            assert_eq!(lost.goals(), [2, 0]);
            assert_eq!(lost.outcome(), (tick == 246).then_some(false));
        }
        assert_eq!(lost.campaign_message(), Some((0, 2)));
        assert_eq!(lost.finish(0)?, [3, 0, 0, 0]);

        // Miss the first poll and move both the wave and poll clocks.
        game.step(3, 1, 12)?;
        assert_eq!(game.goals(), [0, 0]);
        while game.tick() < 396 {
            game.step(3, 0, 12)?;
        }
        assert_eq!(game.goals(), [1, 0]);
        assert_eq!(game.enabled(), [true, true]);
        assert_eq!(game.timers(), [7396, 0]);
        for count in [2, 4] {
            let mut lost = game.clone();
            while lost.tick() < 648 {
                lost.step(count, 0, 12)?;
            }
            assert_eq!(lost.goals(), [1, 2]);
            assert_eq!(lost.outcome(), Some(false));
        }
        let mut rng = 12u32;
        let mut enemies = 0;
        for tick in 397..=42_405 {
            let effects = game.step(3, enemies, rng)?;
            let elapsed = tick - 396;
            if elapsed % 7000 == 0 {
                let wave = elapsed / 7000;
                let count = if wave % 3 == 0 { 72 } else { 36 };
                assert_eq!(effects.wave, Some(wave));
                assert_eq!(effects.spawns.len(), count);
                assert_eq!(game.timers(), [tick + 7000, tick + 2000]);
                for (index, unit) in effects.spawns.iter().enumerate() {
                    assert_eq!(unit.player, 2);
                    assert_eq!(Some(unit.at), map.point(3 + (index as u32 / 6) % 2));
                    assert_eq!(unit.shield, if index % 6 < 2 { 2 } else { -1 });
                }
                rng = rng.wrapping_mul(214013).wrapping_add(2531011);
                assert_eq!(effects.random, Some(rng));
                let target = ((rng >> 16) & 0x7fff) % 3;
                assert_eq!(effects.attack, map.point(target));
                assert_eq!(effects.preferred_kind, Some([9, 12, 23][target as usize]));
                enemies += count as u32;
            } else {
                assert_eq!(effects.wave, None);
                assert!(effects.spawns.is_empty());
                assert_eq!(effects.random, None);
            }
            if elapsed % 7000 == 2000 {
                assert_eq!(game.timers()[1], 0);
            }
            assert_eq!(effects.clear_enemy, tick == 42_405);
            assert_eq!(game.outcome(), (tick == 42_405).then_some(true));
        }
        assert_eq!(enemies, 288);
        assert_eq!(game.goals(), [1, 1]);
        assert_eq!(game.campaign_message(), Some((0, 1)));
        assert!(game.finish(u32::MAX).is_err());
        assert_eq!(game.finish(1275)?, [3, 1275, 0, 0]);
        assert!(game.finish(1275).is_err());
        Ok(())
    }
}
