//! LS_UCS_M03. States wake before the timer events and the object actions.
//! A loss changes the next state without interrupting its current sleep.
use super::{ENEMY, HUMAN};
use crate::session::{TICKS_PER_TURN, invalid, take};
use crate::world::{Building, Pos, UnitId, World};
use std::io;

const BRIEFING: u64 = 64;
const FIRST: u64 = 66;
const ATTACK: u64 = 600;
const TRANSFER: u64 = 15_000;

fn poll(t: u64) -> bool {
    t >= FIRST && (t - FIRST).is_multiple_of(101)
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Conquest {
    start: Pos,
    base: Pos,
    entry: Pos,
    contact: Pos,
    dormant: [UnitId; 3],
    briefed: bool,
    casualty: bool,
    eliminated: bool,
    // Zero until each transition occurs. These timestamps determine both
    // one-shot timers, including across a save immediately before firing.
    captured: u64,
    built: u64,
    contacted: u64,
    end: u64,
}

impl Conquest {
    pub(crate) fn new(
        w: &World,
        start: Pos,
        base: Pos,
        entry: Pos,
        contact: Pos,
        dormant: [UnitId; 3],
    ) -> io::Result<Self> {
        if w.tick() != 0 {
            return Err(invalid("expected a new UCS3 deployment"));
        }
        Self {
            start,
            base,
            entry,
            contact,
            dormant,
            briefed: false,
            casualty: false,
            eliminated: false,
            captured: 0,
            built: 0,
            contacted: 0,
            end: 0,
        }
        .validated(w)
    }

    pub fn outcome(self) -> Option<bool> {
        (self.end != 0).then_some(!self.eliminated)
    }

    pub fn result_tick(self) -> Option<u64> {
        (self.end != 0).then_some(self.end)
    }

    pub fn goals(self) -> [u8; 5] {
        let capture = u8::from(self.captured != 0);
        // The script marks goal 1 with state 2 on the capture route.
        [
            capture,
            2 * capture,
            u8::from(self.built != 0),
            u8::from(self.enemy_ai()),
            u8::from(self.outcome() == Some(true)),
        ]
    }

    pub fn enabled(self) -> [bool; 5] {
        [
            self.briefed,
            self.briefed,
            self.captured != 0,
            self.built != 0,
            self.enemy_ai(),
        ]
    }

    pub fn base(self) -> Pos {
        self.base
    }

    pub fn contact(self) -> Pos {
        self.contact
    }

    pub fn enemy_ai(self) -> bool {
        self.contacted != 0
    }

    pub(super) fn description(self) -> String {
        match self.outcome() {
            Some(true) => "UCS victory - enemy force destroyed".into(),
            Some(false) => "UCS defeat - no units or buildings left".into(),
            None if self.captured == 0 => {
                format!("UCS - scout the base at ({}, {})", self.base.x, self.base.y)
            }
            None if self.built == 0 => format!(
                "UCS - build five structures with the constructor near ({}, {})",
                self.start.x, self.start.y
            ),
            None if !self.enemy_ai() => format!(
                "UCS - intercept reinforcements near ({}, {})",
                self.contact.x, self.contact.y
            ),
            None => "UCS - destroy all enemy vehicles and buildings".into(),
        }
    }

    pub(super) fn step(&mut self, w: &mut World) {
        let Some(t) = w.tick().checked_add(1) else {
            return;
        };
        if self.end != 0 {
            return;
        }
        if self.eliminated && (matches!(t, 3 | BRIEFING) || poll(t)) {
            self.end = t;
        } else if t == BRIEFING {
            self.briefed = true;
        } else if poll(t) {
            self.check_goals(t, w);
        }
        if self.built != 0 && t.checked_sub(self.built) == Some(ATTACK) {
            w.send_wave(self.entry, self.contact, &[0, 1, 2, 0, 1, 2]);
        }
        if self.contacted != 0 && t.checked_sub(self.contacted) == Some(TRANSFER) {
            w.activate_outposts(self.dormant);
        }
    }

    fn check_goals(&mut self, t: u64, w: &mut World) {
        if self.captured == 0 {
            if w.explored(HUMAN, self.base) {
                self.captured = t;
                w.deploy_constructor(self.start);
            }
        } else if self.built == 0 {
            if w.conquest_counts(HUMAN).1 >= 5 {
                self.built = t;
            }
        } else {
            // Contact is the enemy's exploration of point 2. An earlier
            // casualty can win even before contact.
            if self.contacted == 0 && w.explored(ENEMY, self.contact) {
                self.contacted = t;
            }
            if std::mem::take(&mut self.casualty) && w.conquest_counts(ENEMY) == (0, 0) {
                self.end = t; // Accept the enabled end button immediately.
            }
        }
    }

    pub(super) fn after_step(&mut self, w: &World, loss: bool) {
        if self.end == 0 && loss {
            self.eliminated = w.conquest_counts(HUMAN) == (0, 0);
            self.casualty = !self.eliminated;
        }
    }

    pub(super) fn encode(self) -> Vec<u8> {
        let mut b = vec![
            6,
            u8::from(self.briefed),
            u8::from(self.casualty),
            u8::from(self.eliminated),
        ];
        for pos in [self.start, self.base, self.entry, self.contact] {
            b.extend(pos.x.to_le_bytes());
            b.extend(pos.y.to_le_bytes());
        }
        for id in self.dormant {
            b.extend(id.get().to_le_bytes());
        }
        for t in [self.captured, self.built, self.contacted, self.end] {
            b.extend(t.to_le_bytes());
        }
        b
    }

    pub(super) fn decode(mut data: &[u8], w: &World) -> io::Result<Self> {
        let mut flag = || match take(&mut data)? {
            [0] => Ok(false),
            [1] => Ok(true),
            _ => Err(invalid("invalid UCS3 flag")),
        };
        let briefed = flag()?;
        let casualty = flag()?;
        let eliminated = flag()?;
        let mut point = || -> io::Result<Pos> {
            Ok(Pos {
                x: u16::from_le_bytes(take(&mut data)?),
                y: u16::from_le_bytes(take(&mut data)?),
            })
        };
        let (start, base, entry, contact) = (point()?, point()?, point()?, point()?);
        let mut unit = || {
            UnitId::new(u32::from_le_bytes(take(&mut data)?))
                .ok_or_else(|| invalid("zero UCS3 outpost ID"))
        };
        let dormant = [unit()?, unit()?, unit()?];
        let mut time = || take(&mut data).map(u64::from_le_bytes);
        let (captured, built, contacted, end) = (time()?, time()?, time()?, time()?);
        if !data.is_empty() {
            return Err(invalid("trailing UCS3 data"));
        }
        Self {
            start,
            base,
            entry,
            contact,
            dormant,
            briefed,
            casualty,
            eliminated,
            captured,
            built,
            contacted,
            end,
        }
        .validated(w)
    }

    fn validated(self, w: &World) -> io::Result<Self> {
        let tick = w.tick();
        let now = self.result_tick().unwrap_or(tick);
        if !w.valid_conquest_wave(
            (self.built != 0)
                .then(|| self.built.checked_add(ATTACK))
                .flatten(),
        ) || !w.players().eq([ENEMY, HUMAN])
            || !w.tracks_exploration()
            || [self.start, self.base, self.entry, self.contact]
                .into_iter()
                .any(|pos| !w.standable(pos))
        {
            return Err(invalid("invalid UCS3 deployment"));
        }

        // Check historical timing and permanent exploration. Structures that
        // passed the five-building check can subsequently be destroyed.
        let progress = if self.outcome() == Some(false) {
            now - 1
        } else {
            now
        };
        if self.briefed != (progress >= BRIEFING)
            || self.captured == 0 && w.has_constructor()
            || self.captured != 0
                && (!poll(self.captured)
                    || self.captured > progress
                    || !w.explored(HUMAN, self.base))
            || self.built != 0
                && (!poll(self.built)
                    || self.captured == 0
                    || self.built <= self.captured
                    || self.built > progress
                    || !completed_base(w))
            || self.contacted != 0
                && (!poll(self.contacted)
                    || self.built == 0
                    || self.contacted <= self.built
                    || self.contacted > progress
                    || !w.explored(ENEMY, self.contact))
        {
            return Err(invalid("invalid UCS3 goal progression"));
        }

        let activated = self.contacted != 0 && now - self.contacted >= TRANSFER;
        for (i, &id) in self.dormant.iter().enumerate() {
            if self.dormant[..i].contains(&id)
                || !w.has_issued(id)
                || w.unit(id).map_or(tick == 0, |u| {
                    u.player() != ENEMY || !u.is_outpost() || u.is_dormant() == activated
                })
            {
                return Err(invalid("invalid UCS3 outpost"));
            }
        }
        if w.units()
            .any(|u| u.is_dormant() && !self.dormant.contains(&u.id()))
        {
            return Err(invalid("untracked UCS3 outpost"));
        }

        let enemies = w.conquest_counts(ENEMY);
        if self.eliminated != (w.conquest_counts(HUMAN) == (0, 0))
            || w.lost_units() == 0 && (self.eliminated || self.casualty || self.end != 0)
            || self.casualty && (self.eliminated || self.end != 0)
            || self.end != 0
                && (tick
                    .checked_sub(self.end)
                    .is_none_or(|age| age >= TICKS_PER_TURN as u64)
                    || !(matches!(self.end, 3 | BRIEFING) || poll(self.end)))
            || self.outcome() == Some(true)
                && (self.built == 0 || self.built >= self.end || enemies != (0, 0))
            || self.end == 0 && !self.eliminated && !self.casualty && enemies == (0, 0)
        {
            return Err(invalid("inconsistent UCS3 outcome"));
        }
        Ok(self)
    }
}

fn completed_base(w: &World) -> bool {
    let plant = w.completed_buildings(HUMAN, Building::PowerPlant);
    let factory = w.completed_buildings(HUMAN, Building::Factory);
    plant
        .zip(factory)
        .zip(w.completed_buildings(HUMAN, Building::LandingZone))
        .is_some_and(|((a, b), c)| u64::from(a) + u64::from(b) + u64::from(c) >= 5)
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::land::Land;
    use crate::world::{Combat, Command, ConquestKit, Plan, Product, Weapon};

    fn setup() -> (World, Conquest, UnitId, UnitId) {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
        let plain = Combat {
            travel: crate::world::Travel::Instant,
            max_hp: 1,
            armor: 0,
            sight: 1,
            max_temperature: 0,
            electronics: None,
            shield: None,
            weapon: None,
        };
        let armed = |damage| Combat {
            weapon: Some(Weapon {
                rounds: 1,
                effect: crate::world::Effect::Direct,
                burst_hold: None,
                magazine: None,
                damage,
                range: 5.into(),
                delay: 1,
                harm: 0,
            }),
            ..plain
        };
        let plan = |demand| Plan {
            footprint: crate::mesh::Footprint::SINGLE,
            combat: plain,
            price: 10,
            ticks: 1,
            demand,
        };
        let kit = ConquestKit {
            plant: plan(0),
            factory: plan(1),
            capacity: 5,
            reach: 8,
            builder: plain,
            vehicle: Product {
                combat: armed(1),
                price: 10,
                ticks: 1,
            },
        };
        let human = w.spawn(HUMAN, Pos { x: 6, y: 8 }).unwrap();
        let enemy = w.spawn(ENEMY, Pos { x: 5, y: 8 }).unwrap();
        for id in [human, enemy] {
            w.set_initial_profile(id, armed(1), 100).unwrap();
        }
        let dormant = [2, 3, 4].map(|x| {
            w.outpost(Pos { x, y: 2 }, true, crate::mesh::Footprint::SINGLE)
                .unwrap()
        });
        let planes = [2, 3, 4].map(|n| Combat {
            travel: crate::world::Travel::Vehicle { straight: 2 },
            ..armed(n)
        });
        w.set_conquest(kit, planes).unwrap();
        let c = Conquest::new(
            &w,
            Pos { x: 8, y: 8 },
            Pos { x: 8, y: 9 },
            Pos { x: 23, y: 24 },
            Pos { x: 25, y: 25 },
            dormant,
        )
        .unwrap();
        (w, c, human, enemy)
    }

    fn resume(w: &mut World, c: &mut Conquest) {
        let bytes = w.snapshot();
        *w = World::restore(w.land().clone(), &bytes).unwrap();
        assert_eq!(w.snapshot(), bytes);
        let restored = Conquest::decode(&c.encode()[1..], w).unwrap();
        assert_eq!(*c, restored);
        *c = restored;
    }

    // The only object actions in these fixtures are explicit commands.
    // Run the state and timer checks even on otherwise idle ticks.
    fn until(w: &mut World, c: &mut Conquest, tick: u64) {
        while w.tick() < tick {
            c.step(w);
            w.advance_clock().unwrap();
            c.after_step(w, false);
        }
    }

    fn act(w: &mut World, c: &mut Conquest, player: crate::world::Player, command: Command) {
        w.issue(player, command).unwrap();
        let before = w.lost_units();
        c.step(w);
        w.step().unwrap();
        c.after_step(w, w.lost_units() > before);
    }

    fn build_base(w: &mut World, c: &mut Conquest) {
        until(w, c, 64);
        assert_eq!(c.enabled(), [true, true, false, false, false]);
        until(w, c, 66);
        assert_eq!(c.goals(), [1, 2, 0, 0, 0]);
        let unit = w.units().find(|u| u.is_builder()).unwrap().id();
        for (x, y) in [(7, 7), (8, 7), (9, 7), (9, 8), (9, 9)] {
            let building = if x == 7 {
                Building::PowerPlant
            } else {
                Building::Factory
            };
            act(
                w,
                c,
                HUMAN,
                Command::Construct {
                    unit,
                    at: Pos { x, y },
                    building,
                },
            );
        }
        until(w, c, 167);
        assert_eq!(c.goals(), [1, 2, 1, 0, 0]);
    }

    #[test]
    fn early_elimination_survives_build_phase_and_skips_contact() {
        let (mut w, mut c, human, enemy) = setup();
        act(
            &mut w,
            &mut c,
            HUMAN,
            Command::Attack {
                unit: human,
                target: enemy,
            },
        );
        build_base(&mut w, &mut c);
        until(&mut w, &mut c, 265);
        resume(&mut w, &mut c);
        until(&mut w, &mut c, 270);
        assert_eq!(c.result_tick(), Some(268));
        assert_eq!(c.goals(), [1, 2, 1, 0, 1]);
        assert!(!c.enemy_ai());
        resume(&mut w, &mut c);
    }

    #[test]
    fn a_destroyed_factory_does_not_cancel_the_wave_or_transfer() {
        let (mut w, mut c, _, enemy) = setup();
        build_base(&mut w, &mut c);
        let target = w.units().find(|u| u.is_factory()).unwrap().id();
        act(
            &mut w,
            &mut c,
            ENEMY,
            Command::Attack {
                unit: enemy,
                target,
            },
        );
        assert_eq!(w.conquest_counts(HUMAN).1, 4);
        until(&mut w, &mut c, 765);
        resume(&mut w, &mut c);
        assert_eq!(w.conquest_counts(ENEMY), (1, 0));
        until(&mut w, &mut c, 767);
        let weapons: Vec<_> = w
            .units()
            .filter(|u| u.player() == ENEMY && !u.is_dormant() && u.id() != enemy)
            .map(|u| u.weapon_damage().unwrap())
            .collect();
        assert_eq!(weapons, [2, 3, 4, 2, 3, 4]);
        until(&mut w, &mut c, 772);
        assert!(!c.enemy_ai());
        until(&mut w, &mut c, 773);
        assert!(c.enemy_ai());
        until(&mut w, &mut c, 15770);
        resume(&mut w, &mut c);
        assert_eq!(w.conquest_counts(ENEMY), (7, 0));
        until(&mut w, &mut c, 15775);
        assert_eq!(w.conquest_counts(ENEMY), (7, 3));
        resume(&mut w, &mut c);
    }

    #[test]
    fn intro_loss_and_rejected_forged_checkpoints() {
        let (mut w, mut c, human, enemy) = setup();
        w.enable_fog().unwrap();
        resume(&mut w, &mut c);
        let bytes = c.encode();
        assert_eq!(bytes[0], 6);
        for end in 1..bytes.len() {
            assert!(Conquest::decode(&bytes[1..end], &w).is_err());
        }
        let mut duplicate = c;
        duplicate.dormant[1] = duplicate.dormant[0];
        assert!(Conquest::decode(&duplicate.encode()[1..], &w).is_err());
        act(
            &mut w,
            &mut c,
            ENEMY,
            Command::Attack {
                unit: enemy,
                target: human,
            },
        );
        until(&mut w, &mut c, 5);
        assert_eq!(c.result_tick(), Some(3));
        assert_eq!(c.outcome(), Some(false));
        assert_eq!(c.enabled(), [false; 5]);
        resume(&mut w, &mut c);
        until(&mut w, &mut c, 10);
        assert!(Conquest::decode(&c.encode()[1..], &w).is_err());
    }
}
