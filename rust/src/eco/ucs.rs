//! LS_UCS_M01 route oracle. The installed script decides when to
//! poll, complete goals and end the mission. A caller supplies observations
//! of the command vehicle that Deployment::ucs already placed at point 0.
//! The AI timer reports its group attack target. Reinforcement spawns at
//! tick 54000 remain unsupported and stop the comparison.
use super::{Instance, Natives, Script};
use crate::mission::{Layer, Location, Mission};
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
    targets: [Option<Pos>; 4],
    random: Option<u32>,
    draw: Option<u32>,
    attack: Option<Pos>,
    tracked: Option<Pos>,
    layer: Layer,
    explored: bool,
    discovered: bool,
    spawned: bool,
    timers: [u32; 8],
    tick: u32,
    goals: [bool; 3],
    enabled: [bool; 3],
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
            (1080..=1081, [OWNER, n @ 10..=13]) => {
                let p = self.targets[*n as usize - 10]
                    .ok_or_else(|| invalid("missing UCS attack point"))?;
                return Ok(if index == 1080 { p.y } else { p.x }.into());
            }
            (5, [2]) if self.draw.is_none() => {
                let r = self
                    .random
                    .ok_or_else(|| invalid("missing UCS random state"))?
                    .wrapping_mul(214013)
                    .wrapping_add(2531011);
                self.draw = Some(r);
                return Ok(((r >> 16) & 1) as i32);
            }
            (493, [3, x, y, 0]) if self.attack.is_none() => {
                self.attack = Some(
                    self.targets
                        .iter()
                        .flatten()
                        .copied()
                        .find(|&p| matches(p, *x, *y))
                        .ok_or_else(|| invalid("unknown UCS attack target"))?,
                );
            }
            (531, [1, x, y, 1]) if matches(self.points[2], *x, *y) => {
                self.discovered |= self.explored;
                return Ok(i32::from(self.explored));
            }
            (462, [1, x, y, 0, ..]) if !self.spawned && matches(self.points[0], *x, *y) => {
                self.spawned = true;
                return Ok(VEHICLE);
            }
            (65..=67, [VEHICLE]) if self.spawned => {
                let p = self.tracked.ok_or_else(|| invalid("missing UCS vehicle"))?;
                return Ok(match index {
                    65 => i32::from(self.layer == Layer::Tunnel),
                    66 => p.y.into(),
                    _ => p.x.into(),
                });
            }
            (0, [x, y, a, b]) => {
                let (dx, dy) = (x.abs_diff(*a), y.abs_diff(*b));
                let d = u64::from(dx.max(dy)) + u64::from(dx.min(dy)) / 2;
                return i32::try_from(d).map_err(|_| invalid("invalid UCS distance"));
            }
            (1072, [OWNER, 0..=2, _]) => {}
            (1109, [OWNER, n @ 0..=2, 1]) => self.enabled[*n as usize] = true,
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
                targets: [10, 11, 12, 13].map(|n| point(n, Layer::Surface).ok()),
                random: None,
                draw: None,
                attack: None,
                tracked: Some(points[0]),
                layer: Layer::Surface,
                explored: false,
                discovered: false,
                spawned: false,
                timers: [0; 8],
                tick: 0,
                goals: [false; 3],
                enabled: [false; 3],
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
        self.step_on(
            tracked.map(|p| Location {
                x: p.x,
                y: p.y,
                layer: Layer::Surface,
            }),
            false,
        )
    }

    /// Observe both the command vehicle and the player's permanent exploration
    /// of tunnel point 2. The script polls the latter separately from position.
    pub fn step_on(&mut self, vehicle: Option<Location>, explored: bool) -> io::Result<()> {
        self.step_with_random(vehicle, explored, None)
    }

    /// The periodic AI event needs the world RNG immediately before this
    /// tick. Missing inputs reject the tick without consuming the script wait.
    pub fn step_with_random(
        &mut self,
        vehicle: Option<Location>,
        explored: bool,
        random: Option<u32>,
    ) -> io::Result<()> {
        if self.outcome().is_some() {
            return Ok(());
        }
        let tracked = vehicle.map(|p| Pos { x: p.x, y: p.y });
        let layer = vehicle.map_or(self.host.layer, |p| p.layer);
        if (self.host.tick == 0 && (tracked != self.host.tracked || layer != Layer::Surface))
            || (self.host.explored && !explored)
            || (self.host.tracked.is_none() && tracked.is_some())
            || tracked.is_some_and(|p| p.x >= self.width || p.y >= self.height)
        {
            return Err(invalid("invalid UCS command vehicle observation"));
        }
        let mut host = self.host.clone();
        host.random = random;
        host.draw = None;
        host.attack = None;
        let mut instance = self.instance.clone();
        if host.tracked.is_some() && tracked.is_none() {
            instance.event(11, &[VEHICLE], &mut host)?;
        }
        host.tracked = tracked;
        host.layer = layer;
        host.explored = explored;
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
        if host.draw.is_some() != host.attack.is_some() {
            return Err(invalid("incomplete UCS group attack"));
        }
        self.instance = instance;
        self.host = host;
        Ok(())
    }

    pub fn goals(&self) -> [bool; 3] {
        self.host.goals
    }

    pub fn enabled(&self) -> [bool; 3] {
        self.host.enabled
    }

    /// Updated RNG state and destination of the latest tick's AI group order.
    pub fn attack(&self) -> Option<(u32, Pos)> {
        self.host.draw.zip(self.host.attack)
    }

    /// True once the script itself observed point 2 via IsPointLocated.
    pub fn discovered(&self) -> bool {
        self.host.discovered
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
                targets: [None; 4],
                random: None,
                draw: None,
                attack: None,
                tracked: Some(start),
                layer: Layer::Surface,
                explored: false,
                discovered: false,
                spawned: true,
                timers: [0; 8],
                tick: 1,
                goals: [false; 3],
                enabled: [false; 3],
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
    fn installed_ucs_group_timer_switches_points_after_waypoint() -> io::Result<()> {
        let wd = env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&wd))?;
        let script = data.script("ls_ucs_m01")?;
        let (mission, _) = data.mission("!ds_ucsmission1")?;
        let mut route = Route::new(&script, &mission)?;
        for tick in 1..=12000 {
            let at = mission.point(u32::from(tick > 6000));
            if tick == 6000 {
                assert!(route.step_on(at, false).is_err());
                assert_eq!(route.ticks(), 5999);
            }
            route.step_with_random(at, false, Some(0))?;
            let target = match tick {
                6000 => mission.point(10),
                12000 => mission.point(12),
                _ => None,
            };
            assert_eq!(
                route.attack(),
                target.map(|p| (2531011, Pos { x: p.x, y: p.y }))
            );
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_ucs_route_observes_tunnel_and_requires_surface_exit() -> io::Result<()> {
        let wd = env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&wd))?;
        let script = data.script("ls_ucs_m01")?;
        let (mission, _) = data.mission("!ds_ucsmission1")?;
        let mut route = Route::new(&script, &mission)?;
        let mut exit = mission.point(3).unwrap();
        exit.layer = Layer::Tunnel;
        assert!(route.step_on(Some(exit), false).is_err());
        for tick in 1..=186 {
            route.step_on(mission.point(u32::from(tick > 1)), false)?;
            assert_eq!(route.enabled(), [tick >= 84, tick >= 86, tick >= 84]);
        }
        // When both are true on one poll, distance takes precedence over
        // IsPointLocated. The second check after eleven ticks requires layer 0.
        let mut shortcut = route.clone();
        for tick in 187..=299 {
            shortcut.step_on(
                if tick < 299 {
                    Some(exit)
                } else {
                    mission.point(3)
                },
                true,
            )?;
            assert!(!shortcut.discovered());
            assert_eq!(shortcut.outcome(), (tick == 299).then_some(true));
        }
        for tick in 187..=591 {
            let at = match tick {
                187 => mission.point(1),
                188..=288 => mission.point(2),
                289..=490 => Some(exit),
                _ => mission.point(3),
            };
            route.step_on(at, tick >= 188)?;
            assert_eq!(route.discovered(), tick >= 288);
            assert_eq!(route.outcome(), (tick == 591).then_some(true));
            if tick == 288 {
                assert!(route.step_on(at, false).is_err());
                assert_eq!(route.ticks(), 288);
            }
        }
        assert_eq!(route.goals(), [true; 3]);
        assert_eq!(route.message(), Some((1, 1)));
        Ok(())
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
