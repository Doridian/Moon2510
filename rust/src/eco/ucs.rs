//! LS_UCS_M01 surface route oracle. The installed script decides when to
//! poll, complete goals and end the mission. A caller supplies observations
//! of the command vehicle that Deployment::ucs already placed at point 0.
//! Tunnels stay unexplored. AI attacks and reinforcement spawns are unsupported
//! and stop the comparison when requested by a timer.
use super::{Instance, Natives, Script};
use crate::mission::{Layer, Mission};
use crate::session::invalid;
use crate::world::Pos;
use std::io;

// Unique opaque handles in the mission's namespace. Players use slot numbers.
const OWNER: i32 = 17;
const VEHICLE: i32 = 18;

#[derive(Clone)]
struct Host {
    start: Pos,
    points: [Pos; 4],
    tracked: Option<Pos>,
    spawned: bool,
    timers: [u32; 8],
    tick: u32,
    goals: [bool; 3],
    outcome: Option<bool>,
    message: Option<(i32, i32)>,
}

impl Natives for Host {
    fn call(&mut self, index: u32, args: &[i32], _: &mut [i32]) -> io::Result<i32> {
        let matches = |p: Pos, x: i32, y: i32| i32::from(p.x) == x && i32::from(p.y) == y;
        match (index, args) {
            (1110, [OWNER, player @ (1 | 2 | 3 | 6)]) => return Ok(*player),
            (532, [1]) => return Ok(self.start.y.into()),
            (533, [1]) => return Ok(self.start.x.into()),
            (1079..=1081, [OWNER, n @ 0..=3]) => {
                let p = self.points[*n as usize];
                return Ok(match index {
                    1079 => i32::from(*n == 2),
                    1080 => p.y.into(),
                    _ => p.x.into(),
                });
            }
            (531, [1, x, y, 1]) if matches(self.points[2], *x, *y) => return Ok(0),
            (462, [1, x, y, 0, ..]) if !self.spawned && matches(self.points[0], *x, *y) => {
                self.spawned = true;
                return Ok(VEHICLE);
            }
            (65..=67, [VEHICLE]) if self.spawned => {
                let p = self.tracked.ok_or_else(|| invalid("missing UCS vehicle"))?;
                return Ok(match index {
                    65 => 0,
                    66 => p.y.into(),
                    _ => p.x.into(),
                });
            }
            (0, [x, y, a, b]) => {
                let (dx, dy) = (x.abs_diff(*a), y.abs_diff(*b));
                let d = u64::from(dx.max(dy)) + u64::from(dx.min(dy)) / 2;
                return i32::try_from(d).map_err(|_| invalid("invalid UCS distance"));
            }
            (1072, [OWNER, 0..=2, _]) | (1109, [OWNER, 0..=2, 1]) => {}
            (1108, [OWNER, n @ 0..=2, 1]) => self.goals[*n as usize] = true,
            (1111, [OWNER]) => return Ok(self.tick as i32),
            (1112, [OWNER, result @ (0 | 1)]) if self.outcome.is_none() => {
                self.outcome = Some(*result == 1);
            }
            (1113, [OWNER, slot @ 0..=7, period]) if *period >= 0 => {
                self.timers[*slot as usize] = *period as u32;
            }
            (1114, [first, second]) if self.message.is_none() => {
                self.message = Some((*first, *second));
            }
            // Camera, film, input, AI configuration, names, diplomacy, build
            // permissions, money, text and reference counts
            // have no side effects on this route's observed positions.
            (88 | 410..=412 | 473 | 479 | 480 | 483 | 484 | 486 | 488 | 489, _)
            | (505 | 506 | 524 | 526 | 527 | 535 | 536 | 554 | 557 | 560 | 561, _)
            | (811 | 938 | 1070 | 1084 | 1243 | 1244, _) => {}
            _ => {
                return Err(invalid(format!(
                    "unsupported UCS call {index} at tick {}",
                    self.tick
                )));
            }
        }
        Ok(0)
    }
}

#[derive(Clone)]
pub struct Route<'s> {
    instance: Instance<'s>,
    host: Host,
    width: u16,
    height: u16,
}

impl<'s> Route<'s> {
    pub fn new(script: &'s Script, mission: &Mission) -> io::Result<Self> {
        if script.states().len() != 8 || script.events().len() != 22 {
            return Err(invalid("expected UCS mission 1 script"));
        }
        let start = mission
            .starts()
            .iter()
            .find(|s| s.slot == 1)
            .ok_or_else(|| invalid("missing UCS start"))?;
        let point = |n, layer| {
            mission
                .point(n)
                .filter(|p| p.layer == layer)
                .map(|p| Pos { x: p.x, y: p.y })
                .ok_or_else(|| invalid(format!("invalid UCS mission point {n}")))
        };
        let points = [
            point(0, Layer::Surface)?,
            point(1, Layer::Surface)?,
            point(2, Layer::Tunnel)?,
            point(3, Layer::Surface)?,
        ];
        Ok(Self {
            instance: Instance::new(script, OWNER)?,
            host: Host {
                start: Pos {
                    x: start.x,
                    y: start.y,
                },
                points,
                tracked: Some(points[0]),
                spawned: false,
                timers: [0; 8],
                tick: 0,
                goals: [false; 3],
                outcome: None,
                message: None,
            },
            width: mission.width(),
            height: mission.height(),
        })
    }

    /// Supply the position before each movement tick, or None after death.
    /// The destruction event changes the pending state without waking it.
    pub fn step(&mut self, tracked: Option<Pos>) -> io::Result<()> {
        if self.outcome().is_some() {
            return Ok(());
        }
        if (self.host.tick == 0 && tracked != self.host.tracked)
            || (self.host.tracked.is_none() && tracked.is_some())
            || tracked.is_some_and(|p| p.x >= self.width || p.y >= self.height)
        {
            return Err(invalid("invalid UCS command vehicle observation"));
        }
        let mut host = self.host.clone();
        let mut instance = self.instance.clone();
        if host.tracked.is_some() && tracked.is_none() {
            instance.event(11, &[VEHICLE], &mut host)?;
        }
        host.tracked = tracked;
        host.tick = host
            .tick
            .checked_add(1)
            .ok_or_else(|| invalid("UCS clock exhausted"))?;
        instance.tick(&mut host)?;
        if !host.spawned {
            return Err(invalid("expected UCS command vehicle spawn"));
        }
        let tick = host.tick;
        instance.mission_timers(&mut host, tick.into(), |h| &h.timers)?;
        self.instance = instance;
        self.host = host;
        Ok(())
    }

    pub fn goals(&self) -> [bool; 3] {
        self.host.goals
    }

    /// EndMission reports true on victory and false on defeat.
    pub fn outcome(&self) -> Option<bool> {
        self.host.outcome
    }

    /// The script's TellCampaign arguments. EndMission is a separate call.
    pub fn message(&self) -> Option<(i32, i32)> {
        self.host.message
    }

    pub fn ticks(&self) -> u32 {
        self.host.tick
    }

    pub fn destination(&self) -> Option<Pos> {
        (self.host.tracked.is_some() && self.outcome().is_none())
            .then_some(self.host.points[if self.host.goals[0] { 3 } else { 1 }])
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::archive::Archive;
    use crate::deployment::Deployment;
    use crate::eco::campaign::CampaignRuntime;
    use crate::turns::{Host as Queue, MachineId, OrderNo, OrderSource};
    use crate::world::Command;
    use std::{env, fs, path::PathBuf};

    #[test]
    fn unsupported_timer_rolls_back_observation_and_wait() {
        // One state returns a wait of two. Timer 0 requests Random(7).
        let mut script = Script {
            code: vec![
                0xb8, 2, 0, 0, 0, 0xc3, 0xb8, 7, 0, 0, 0, 0x50, 0xe8, 0, 0, 0, 0, 0xc3,
            ],
            variables_size: 8,
            states: vec![0],
            events: vec![0; 22],
            links: [(13, 5)].into(),
            ..Script::default()
        };
        script.events[0] = 6;
        let start = Pos { x: 1, y: 1 };
        let mut route = Route {
            instance: Instance::new(&script, OWNER).unwrap(),
            host: Host {
                start,
                points: [start; 4],
                tracked: Some(start),
                spawned: true,
                timers: [0; 8],
                tick: 1,
                goals: [false; 3],
                outcome: None,
                message: None,
            },
            width: 8,
            height: 8,
        };
        route.host.timers[0] = 2;
        let next = Some(Pos { x: 2, y: 1 });
        let error = route.step(next).unwrap_err();
        assert!(
            error
                .to_string()
                .contains("unsupported UCS call 5 at tick 2")
        );
        assert_eq!(route.host.tick, 1);
        assert_eq!(route.host.tracked, Some(start));
        assert_eq!(route.instance.wait(), 0);
        route.host.timers[0] = 0;
        route.step(next).unwrap();
        assert_eq!(route.host.tracked, next);
        assert_eq!(route.instance.wait(), 2);
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_ucs_surface_route() -> Result<(), Box<dyn std::error::Error>> {
        let wd = PathBuf::from(env::var("MOON_WD")?);
        let update = Archive::parse(fs::read(wd.join("update002.wd"))?)?;
        let script = update.script("ls_ucs_m01")?;
        let (mission, land) = update.mission("!ds_ucsmission1")?;
        let params = Archive::parse(fs::read(wd.join("Parameters.wd"))?)?.parameters()?;
        let mut game = Deployment::ucs(land, &mission, &params, 1)?;
        game.capture_frames();
        let mut route = Route::new(&script, &mission)?;
        let unit = game.objective().destination().unwrap().0;
        let start = game.world().unit(unit).unwrap().pos();
        let mut tracked = Some(start);
        let mut source = OrderSource::new(MachineId(1), OrderNo(0))?;
        let mut queue = Queue::new(2)?;
        // Allow the same turn budget as the client. Repeated orders must
        // preserve progress toward the next step on the installed chassis.
        for _ in 0..4000 {
            let to = route.destination().unwrap();
            queue.submit(source.issue(Command::Move { unit, to })?)?;
            for (i, _) in game.advance(queue.seal()?)?.iter().enumerate() {
                route.step(tracked)?;
                assert_eq!(
                    game.frame_destination(i).map(|(_, p)| p),
                    route.destination()
                );
                assert_eq!(game.frame_complete(i), route.outcome() == Some(true));
                assert_eq!(game.frame_finished(i), route.outcome().is_some());
                tracked = game.frame(i).unit(unit).map(|u| u.pos());
            }
            if game.finished() {
                break;
            }
        }
        assert_eq!(route.outcome(), Some(true));
        assert_eq!(route.goals(), [true; 3]);
        assert_eq!(route.message(), Some((1, 1)));

        let mut loss = Route::new(&script, &mission)?;
        for tick in 1..=84 {
            loss.step((tick <= 5).then_some(start))?;
            assert_eq!(loss.outcome(), (tick == 84).then_some(false));
        }
        assert_eq!(loss.goals(), [false; 3]);
        assert_eq!(loss.message(), Some((1, 2)));

        let library = Archive::open(&wd)?;
        let campaign = library.script("campaignUCS_LS")?;
        for mut mission in [loss, route] {
            let mut run = CampaignRuntime::start(&campaign)?;
            for _ in 0..mission.ticks() {
                run.tick()?;
            }
            let (first, second) = mission.message().unwrap();
            run.tell_campaign(first, second)?;
            let mut run = CampaignRuntime::restore(&campaign, &run.save())?;
            if mission.outcome() == Some(false) {
                assert!(run.ended());
                assert!(run.finish_surface(false).is_err());
                assert_eq!(run.advance_to_choice(200)?, 0);
                assert!(!run.levels().iter().any(|l| l.slot == 2));
                continue;
            }
            // In this mission event 13 does not alter the final result
            // or send any additional campaign messages.
            mission.instance.event(13, &[], &mut mission.host)?;
            assert_eq!(mission.outcome(), Some(true));
            assert_eq!(mission.message(), Some((first, second)));
            run.finish_surface(true)?;
            assert_eq!(run.outcome(1), Some(1));
            assert!(!run.levels().iter().any(|l| l.level == 0));
            assert!(run.finish_surface(true).is_err());
            let mut resumed = CampaignRuntime::restore(&campaign, &run.save())?;
            assert_eq!(resumed.advance_to_choice(200)?, run.advance_to_choice(200)?);
            assert_eq!(run.save(), resumed.save());
            assert!(!run.can_choose());
            assert!(
                run.levels()
                    .iter()
                    .any(|l| l.level == 0 && l.slot == 2 && l.active)
            );
            let entry = run.campaign().mission(2).unwrap();
            library.mission(&format!("Levels/{}", entry.mission_name))?;
            let next = library.script(&format!("Scripts/Campaigns/{}", entry.script_name))?;
            assert_eq!(next.id(), library.script("LS_UCS_M02")?.id());
            // The campaign keeps ticking while the next surface is active.
            for _ in 0..60_000 {
                run.tick()?;
            }
            let restored = CampaignRuntime::restore(&campaign, &run.save())?;
            assert_eq!(restored.levels(), resumed.levels());
            assert_eq!(restored.ticks(), resumed.ticks() + 60_000);
        }
        Ok(())
    }
}
