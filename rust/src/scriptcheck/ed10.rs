//! Drive the supplied LS_ED_M10 script from the same pre-battle observations
//! as the typed mission. Check the final status 4 independently of EndMission(0).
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
    io::Error::new(io::ErrorKind::InvalidData, "unexpected ED10 native call")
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
    vehicles: [i32; 2],
    ai: bool,
    controls: bool,
    flags: [bool; 1],
    goals: [u8; 1],
    timers: [u32; 2],
    arrivals: usize,
    rally: Option<Pos>,
    result: Option<bool>,
    message: Option<i32>,
}
impl<'a> Run<'a> {
    fn new(map: &'a Mission, script: &'a Script, startup: &'a [Call]) -> Self {
        Self {
            startup,
            map,
            script,
            t: 0,
            random: 0,
            buildings: [0; 2],
            armed: 0,
            vehicles: [0; 2],
            ai: false,
            controls: false,
            flags: [false; 1],
            goals: [0; 1],
            timers: [0; 2],
            arrivals: 0,
            rally: None,
            result: None,
            message: None,
        }
    }
    fn observe(&mut self, w: &World) {
        self.buildings = [0; 2];
        self.armed = 0;
        self.vehicles = [0; 2];
        for u in w.units() {
            if u.building().is_some() {
                if let Some(n) = self.buildings.get_mut(usize::from(u.player().0)) {
                    *n += 1;
                }
            } else {
                self.vehicles[usize::from(u.player().0)] += 1;
                self.armed += i32::from(u.player() == HUMAN && u.weapon_damage().is_some());
            }
        }
    }
    fn step(&mut self, vm: &mut Instance<'_>) -> io::Result<()> {
        self.t += 1;
        self.arrivals = 0;
        self.rally = None;
        vm.tick(self)?;
        for i in 0..2 {
            let period = self.timers[i];
            if period != 0 && self.t.is_multiple_of(period) {
                vm.event(i, &[], self)?;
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
            (1113, [17, i @ 0..=1, v]) if *v >= 0 => self.timers[*i as usize] = *v as u32,
            (1108, [17, 0, v @ 0..=2]) => self.goals[0] = *v as u8,
            (1109, [17, 0, v @ 0..=1]) => self.flags[0] = *v == 1,
            (411, [v @ 0..=1]) => self.controls = *v == 1,
            (536, [259, v @ 0..=1]) => self.ai = *v == 1,
            (539, [259]) => return Ok(self.buildings[0]),
            (539, [258]) => return Ok(self.buildings[1]),
            (541, [258, 8207]) => return Ok(self.armed),
            (524, [258]) => return Ok(34),
            (512, [258]) => return Ok(4),
            (1080 | 1081, [17, i @ 0..=19]) => {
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

            (542, [259]) => return Ok(self.vehicles[0]),
            (542, [258]) => return Ok(self.vehicles[1]),
            (5, [6]) => {
                self.random = self.random.wrapping_mul(214013).wrapping_add(2531011);
                return Ok(((self.random >> 16) & 0x7fff) as i32 % 6);
            }
            (462, [259, x, y, 0, 0, parts @ .., 3]) if parts.len() == 5 && self.arrivals < 48 => {
                let at = self
                    .map
                    .point(if self.arrivals % 3 == 2 { 12 } else { 13 })
                    .ok_or_else(invalid)?;
                if (at.x as i32, at.y as i32) != (*x, *y) {
                    return Err(invalid());
                }

                let keys = match self.arrivals % 3 {
                    0 => ["LCUCU3", "LCWHL2", "LCWHL2", "LCWSL2", "LCBANNER"],
                    1 => ["LCUHT1", "LCWHC1", "", "", ""],
                    _ => ["LCUBO2", "LCWAS2", "", "", ""],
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
            (493, [259, x, y, 0]) => {
                self.rally = Some(Pos {
                    x: (*x).try_into().map_err(|_| invalid())?,
                    y: (*y).try_into().map_err(|_| invalid())?,
                })
            }
            (1114, [10, v @ (2 | 4)]) => self.message = Some(*v),
            (1112, [17, 0]) if self.message == Some(4) => self.result = Some(true),
            (1112, [17, 0]) if self.message == Some(2) => self.result = Some(false),
            (
                410 | 412 | 473 | 483 | 484 | 486 | 488 | 489 | 526 | 527 | 535 | 811 | 938 | 1070
                | 1084 | 1096 | 1243 | 1244,
                _,
            ) => {}
            _ => {
                return Err(io::Error::new(
                    io::ErrorKind::InvalidData,
                    format!("ED10 t{} native #{n} {a:?}", self.t),
                ));
            }
        }
        Ok(0)
    }
}

pub(crate) fn verify_ed10(dir: &Path) -> Result<()> {
    compare(dir, true)
}

fn compare(dir: &Path, assault: bool) -> Result<()> {
    let data = Archive::open(dir)?;
    let params = data.parameters()?;
    let (map, land) = data.mission("!ds_edmission10")?;
    let script = data.script("ls_ed_m10")?;
    let report = startup::audit_with_assets(&script, &map, &params, &data)?;
    let mut vm = Instance::new(&script, 17)?;
    let mut host = Run::new(&map, &script, &report.calls);
    let mut game = Session::ed10(land.clone(), &map, &params, &data, 12)?.with_fog()?;
    let mut last = game.world().last_issued();
    let mut lost = 0;
    host.random = game.world().random_state();
    host.observe(game.world());
    game.capture_frames();
    let mut result = None;
    let mut waves = 0;
    let limit = if assault { 82000 } else { 15835 };
    while !game.finished() && game.world().tick() < limit {
        let orders = if assault {
            automatic_orders(&game, HUMAN)
        } else {
            Vec::new()
        };
        let turn = local_turn(&game, HUMAN, orders)?;
        let mut checkpoint = false;
        game.advance(turn)?;
        for i in 0..moon2510::session::TICKS_PER_TURN {
            let w = game.frame(i);
            let Objective::Ed10(g) = game.frame_objective(i) else {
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
            host.step(&mut vm)?;
            let arrivals = w
                .units()
                .filter(|u| u.id().get() > last && u.player() == Player(0))
                .collect::<Vec<_>>();
            if host.arrivals != arrivals.len() {
                return Err(format!(
                    "ED10 tick {} wave size {} expected {} armed {} roll {:?} ids {} -> {}",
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
                if w.ed10_arrival(u) != Some(index % 3)
                    || u.is_aircraft() != (index % 3 == 2)
                    || !matches!(u.command(),Some(Command::Move{to,..}) if Some(to)==host.rally)
                {
                    return Err(format!("ED10 arrival order at tick {}", w.tick()).into());
                }
            }
            if host.rally.is_some() {
                waves += 1;
                checkpoint = true;
            }
            let previous_total = lost;
            lost = w.last_issued() - w.units().count() as u32;
            host.observe(w);
            if host.result.is_none() && previous_total < lost {
                if before[0] > host.buildings[0] || before[1] > host.buildings[1] {
                    vm.event(12, &[4000], &mut host)?;
                } else {
                    vm.event(11, &[4000], &mut host)?;
                }
            }
            if host.result.is_some() {
                result = Some(w.tick());
            }
            if host.goals != g.goals()
                || host.flags != [g.controls()]
                || host.controls != g.controls()
                || host.ai != g.enemy_ai()
                || host.timers != g.timers()
                || host.random != w.random_state()
                || host.result != g.outcome()
                || result != g.result_tick()
            {
                return Err(format!("ED10 tick {} ECO goals {:?} enabled {:?} timers {:?} result {:?} differs from {g:?}",w.tick(),host.goals,host.flags,host.timers,host.result).into());
            }
            if old != (host.goals, host.flags, host.controls) || host.rally.is_some() {
                writeln!(
                    io::stdout(),
                    "Tick {}   ED10 goals {:?}   {} buildings   {} waves",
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
                return Err("ED10 restore changed state".into());
            }
        }
    }
    if !assault {
        let w = game.world();
        let bombers = w
            .units()
            .filter(|u| w.ed10_arrival(u) == Some(2) && u.in_flight())
            .count();
        if w.tick() != limit || waves != 1 || bombers != 7 || host.result.is_some() {
            return Err(format!(
                "ED10 expected first wave with seven airborne bombers, got {bombers}"
            )
            .into());
        }
    } else if host.result != Some(true) || host.message != Some(4) {
        return Err("ED10 did not reach victory".into());
    }
    Ok(())
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_ed10() -> Result<()> {
    let dir = std::env::var_os("MOON_WD").expect("set MOON_WD");
    verify_ed10(Path::new(&dir))
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_ed10_wait_for_first_wave() -> Result<()> {
    // A fast assault can destroy enough LC buildings to cancel all waves.
    // Hold the 20 initial tanks back and restore mid-takeoff instead.
    let dir = std::env::var_os("MOON_WD").expect("set MOON_WD");
    compare(Path::new(&dir), false)
}
