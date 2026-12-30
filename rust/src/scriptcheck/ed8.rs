//! Drive the supplied LS_ED_M08 script from the same pre-battle observations
//! as the typed mission. The script reads owner bits on the capture poll.
use super::{Archive, Player, Result, automatic_orders, local_turn};
use crate::{Command, Objective, Pos, Session};
use moon2510::{
    eco::{
        Instance, Natives, Script, TEXTS_AT,
        startup::{self, Call},
    },
    mission::Mission,
    world::World,
};
use std::{
    io::{self, Write},
    path::Path,
};

const HUMAN: Player = Player(1);
fn invalid() -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, "unexpected ED8 native call")
}

#[derive(Clone)]
struct Run<'a> {
    startup: &'a [Call],
    map: &'a Mission,
    script: &'a Script,
    t: u32,
    random: u32,
    buildings: [i32; 2],
    armed: i32,
    centers: [i32; 4],
    ai: bool,
    controls: bool,
    flags: [bool; 3],
    goals: [u8; 3],
    timers: [u32; 5],
    arrivals: usize,
    rally: Option<Pos>,
    result: Option<bool>,
    message: Option<i32>,
    balance: Option<i32>,
    returned: Option<i32>,
}
impl<'a> Run<'a> {
    fn new(map: &'a Mission, script: &'a Script, startup: &'a [Call]) -> Self {
        Self {
            startup,
            map,
            script,
            t: 0,
            random: 0,
            buildings: [604, 23],
            armed: 0,
            centers: [16384; 4],
            ai: false,
            controls: false,
            flags: [false; 3],
            goals: [0; 3],
            timers: [0; 5],
            arrivals: 0,
            rally: None,
            result: None,
            message: None,
            balance: None,
            returned: None,
        }
    }
    fn observe(&mut self, w: &World) {
        self.buildings = [0; 2];
        self.armed = 0;
        for u in w.units() {
            if u.building().is_some() {
                if let Some(n) = self.buildings.get_mut(usize::from(u.player().0)) {
                    *n += 1;
                }
            } else if u.player() == HUMAN && u.weapon_damage().is_some() {
                self.armed += 1;
            }
        }
        self.centers = w.ed8_centers().map(|id| {
            id.and_then(|i| w.unit(i))
                .map_or(0, |u| if u.player() == HUMAN { 4 } else { 16384 })
        });
    }
    fn step(&mut self, vm: &mut Instance<'_>) -> io::Result<()> {
        self.t += 1;
        self.arrivals = 0;
        self.rally = None;
        vm.tick(self)?;
        for i in 0..5 {
            let period = self.timers[i];
            if period != 0 && self.t.is_multiple_of(period) && vm.event(i, &[], self)? == 9 {
                self.result = Some(false);
            }
        }
        Ok(())
    }
}
impl Natives for Run<'_> {
    fn call(&mut self, n: u32, a: &[i32], _: &mut [i32]) -> io::Result<i32> {
        if self.t == 1 {
            let (call, rest) = self.startup.split_first().ok_or_else(invalid)?;
            if (n, a) != (call.native, call.args.as_slice()) {
                return Err(invalid());
            }
            self.startup = rest;
            return call.result.ok_or_else(invalid);
        }
        match (n, a) {
            (1111, [17]) => return Ok(self.t as i32),
            (1113, [17, i @ 0..=4, v]) if *v >= 0 => self.timers[*i as usize] = *v as u32,
            (1108, [17, i @ 0..=2, v @ 0..=2]) => self.goals[*i as usize] = *v as u8,
            (1109, [17, i @ 0..=2, v @ 0..=1]) => self.flags[*i as usize] = *v == 1,
            (411, [v @ 0..=1]) => self.controls = *v == 1,
            (536, [256, v @ 0..=1]) => self.ai = *v == 1,
            (536, [270, 0]) | (553, [256, 270] | [270, 256]) | (554, [258, 270] | [270, 258]) => {}
            (539, [256]) => return Ok(self.buildings[0]),
            (539, [258]) => return Ok(self.buildings[1]),
            (541, [258, 8207]) => return Ok(self.armed),
            (524, [258]) => return Ok(34),
            (512, [258]) => return Ok(4),
            (1080 | 1081, [17, i @ 0..=18]) => {
                let p = self.map.point(*i as u32).ok_or_else(invalid)?;
                return Ok(if n == 1080 { p.y } else { p.x }.into());
            }
            (532 | 533, [258]) => {
                let p = self
                    .map
                    .starts()
                    .iter()
                    .find(|s| s.slot == 2)
                    .ok_or_else(invalid)?;
                return Ok(if n == 532 { p.y } else { p.x }.into());
            }
            (1094, [17, x, y]) => {
                let i = (10..=13)
                    .find(|i| {
                        self.map
                            .point(*i)
                            .is_some_and(|p| (p.x as i32, p.y as i32) == (*x, *y))
                    })
                    .ok_or_else(invalid)?;
                return Ok(if self.centers[i as usize - 10] != 0 {
                    4000 + i as i32
                } else {
                    0
                });
            }
            (112, [4010..=4013]) => return Ok(0),
            (125, [id @ 4010..=4013]) => return Ok(self.centers[(*id - 4010) as usize]),
            (5, [4]) => {
                self.random = self.random.wrapping_mul(214013).wrapping_add(2531011);
                return Ok(((self.random >> 16) % 4) as i32);
            }
            (462, [256, x, y, 0, 0, parts @ .., 3]) if parts.len() == 5 && self.arrivals < 48 => {
                let at = self.map.point(5).ok_or_else(invalid)?;
                if (at.x as i32, at.y as i32) != (*x, *y) {
                    return Err(invalid());
                }
                let keys = if self.arrivals.is_multiple_of(2) {
                    ["EDUBT2", "EDWHL3", "EDWHL3", "EDWSI2", "EDBANNER"]
                } else {
                    ["EDUA41", "EDWAMR2", "", "", ""]
                };
                for (&addr, key) in parts.iter().zip(keys) {
                    if addr == 0 && key.is_empty() {
                        continue;
                    }
                    let offset = addr.checked_sub(TEXTS_AT).ok_or_else(invalid)?;
                    if self.script.string(offset as u32)? != key.as_bytes() {
                        return Err(invalid());
                    }
                }
                self.arrivals += 1;
                return Ok(5000 + self.arrivals as i32);
            }
            (493, [256, x, y, 0]) => {
                self.rally = Some(Pos {
                    x: (*x).try_into().map_err(|_| invalid())?,
                    y: (*y).try_into().map_err(|_| invalid())?,
                })
            }
            (556, [258]) => return self.balance.ok_or_else(invalid),
            (557, [258, 0]) if self.balance.is_some() => self.returned = self.balance.take(),
            (403, [0, 3, cash, 0, 0]) if self.returned == Some(*cash) => self.returned = None,
            (1114, [8, v @ 1..=2]) => self.message = Some(*v),
            (1088, [17, 1]) if self.message == Some(1) => self.result = Some(true),
            (1112, [17, 0]) if self.message == Some(2) => self.result = Some(false),
            (
                410 | 412 | 473 | 483 | 484 | 486 | 488 | 489 | 526 | 527 | 535 | 811 | 938 | 1070
                | 1084 | 1096 | 1243 | 1244,
                _,
            ) => {}
            _ => {
                return Err(io::Error::new(
                    io::ErrorKind::InvalidData,
                    format!("ED8 t{} native #{n} {a:?}", self.t),
                ));
            }
        }
        Ok(0)
    }
}

pub(crate) fn verify_ed8(dir: &Path) -> Result<()> {
    let data = Archive::open(dir)?;
    let params = data.parameters()?;
    let (map, land) = data.mission("!ds_edmission8")?;
    let script = data.script("ls_ed_m08")?;
    let report = startup::audit_with_assets(&script, &map, &params, &data)?;
    let mut vm = Instance::new(&script, 17)?;
    let mut host = Run::new(&map, &script, &report.calls);
    let mut game = Session::ed8(land.clone(), &map, &params, &data, 12)?.with_fog()?;
    let mut last = game.world().last_issued();
    let mut lost = 0;
    host.random = game.world().random_state();
    host.observe(game.world());
    game.capture_frames();
    let mut result = None;
    let mut waves = 0;
    while !game.finished() && game.world().tick() < 82000 {
        let turn = local_turn(&game, HUMAN, automatic_orders(&game, HUMAN))?;
        let mut checkpoint = false;
        game.advance(turn)?;
        for i in 0..moon2510::session::TICKS_PER_TURN {
            let w = game.frame(i);
            let Objective::Ed8(g) = game.frame_objective(i) else {
                return Err(invalid().into());
            };
            if host.result.is_some() {
                continue;
            }
            let old = (host.goals, host.flags, host.controls);
            let before = host.buildings;
            if w.tick() != u64::from(host.t) + 1 {
                return Err(invalid().into());
            }
            // Capture by parked support occurs just before GetUnit reads ownership.
            let previous_centers = host.centers;
            let next = w.ed8_centers().map(|id| {
                id.and_then(|id| w.unit(id))
                    .map_or(0, |u| if u.player() == HUMAN { 4 } else { 16384 })
            });
            let captures = (0..4)
                .filter(|&n| previous_centers[n] != 4 && next[n] == 4)
                .count() as i32;
            if captures > 0 {
                println!(
                    "Tick {}   ED8 command centers captured this tick   {captures}",
                    w.tick()
                );
            }
            for (old, new) in host.centers.iter_mut().zip(next) {
                if new == 4 {
                    *old = 4;
                }
            }
            host.step(&mut vm)?;
            let arrivals = w
                .units()
                .filter(|u| u.id().get() > last && u.player() == Player(0))
                .collect::<Vec<_>>();
            if host.arrivals != arrivals.len() {
                return Err(format!(
                    "ED8 tick {} wave size {} expected {} armed {} roll {:?} ids {} -> {}",
                    w.tick(),
                    arrivals.len(),
                    host.arrivals,
                    host.armed,
                    host.rally,
                    last,
                    w.last_issued()
                )
                .into());
            }
            for (index, u) in arrivals.iter().enumerate() {
                if w.ed8_arrival(u) != Some(index % 2)
                    || u.is_aircraft() != (index % 2 != 0)
                    || u.anti_air_damage()
                        != if index % 2 == 0 {
                            None
                        } else {
                            u.weapon_damage()
                        }
                    || !matches!(u.command(),Some(Command::Move{to,..}) if Some(to)==host.rally)
                {
                    return Err(format!("ED8 arrival order at tick {}", w.tick()).into());
                }
            }
            if host.rally.is_some() {
                waves += 1;
                checkpoint = true;
            }
            let previous_total = lost;
            lost = w.last_issued() - w.units().count() as u32;
            host.observe(w);
            let dead = before[0] + before[1] + captures > host.buildings[0] + host.buildings[1]
                || host.centers.contains(&0);
            if host.result.is_none() {
                if dead {
                    if vm.event(12, &[4000], &mut host)? == 9 {
                        host.result = Some(false);
                    }
                } else if previous_total < lost {
                    vm.event(11, &[4000], &mut host)?;
                }
            }
            if host.result.is_some() {
                result = Some(w.tick());
            }
            if host.goals != g.goals()
                || host.flags != g.enabled()
                || host.controls != g.controls()
                || host.ai != g.enemy_ai()
                || host.timers != g.timers()
                || host.random != w.random_state()
                || host.result != g.outcome()
                || result != g.result_tick()
            {
                return Err(format!("ED8 tick {} ECO goals {:?} enabled {:?} timers {:?} result {:?} differs from {g:?}",w.tick(),host.goals,host.flags,host.timers,host.result).into());
            }
            if old != (host.goals, host.flags, host.controls) || host.rally.is_some() {
                writeln!(
                    io::stdout(),
                    "Tick {}   ED8 goals {:?}   {} buildings   {} waves",
                    w.tick(),
                    host.goals,
                    host.buildings[0],
                    waves
                )?;
                checkpoint = true;
            }
            last = w.last_issued();
        }
        if checkpoint || game.finished() {
            let save = game.save();
            game = Session::restore(land.clone(), &save)?;
            game.capture_frames();
            if save != game.save() {
                return Err("ED8 restore changed state".into());
            }
        }
    }
    if host.result != Some(true) || host.message != Some(1) {
        return Err("ED8 did not reach victory".into());
    }
    host.balance = Some(i32::try_from(game.world().credits(HUMAN))?);
    vm.event(13, &[], &mut host)?;
    if host.balance.is_some() || host.returned.is_some() {
        return Err("ED8 failed to return the final balance".into());
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_verify_ed8() -> Result<()> {
    verify_ed8(Path::new(&std::env::var_os("MOON_WD").unwrap()))
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_ed8_loss_handlers_return_without_changing_state() -> Result<()> {
    let data = Archive::open(Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
    let (map, _) = data.mission("!ds_edmission8")?;
    let script = data.script("ls_ed_m08")?;
    let report = startup::audit_with_assets(&script, &map, &data.parameters()?, &data)?;
    let mut vm = Instance::new(&script, 17)?;
    let mut host = Run::new(&map, &script, &report.calls);
    while host.t < 662 {
        host.step(&mut vm)?;
    }
    assert_eq!(vm.variables()[0], 6);
    for (event, t, goal) in [(12, 662, 1), (3, 72000, 0), (4, 82000, 2)] {
        let mut script = vm.clone();
        let mut g = host.clone();
        g.t = t;
        if event == 12 {
            g.centers[0] = 0;
        }
        assert_eq!(
            script.event(event, if event == 12 { &[4000] } else { &[] }, &mut g)?,
            9
        );
        assert_eq!(g.goals[goal], 2);
        assert_eq!(script.variables()[0], 6);
        assert!(g.result.is_none());
    }
    Ok(())
}
