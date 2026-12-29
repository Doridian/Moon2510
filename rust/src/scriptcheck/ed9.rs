//! Drive the supplied LS_ED_M09 script from the same pre-battle observations
//! as the typed mission. The script reads owner bits on the capture poll.
use super::{Archive, Player, Result, automatic_orders, local_turn};
use crate::{Command, Objective, Pos, Session};
use moon2510::{
    deployment::Roster,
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
    io::Error::new(io::ErrorKind::InvalidData, "unexpected ED9 native call")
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
    flak: Vec<u32>,
    hq: i32,
    radars: [Option<Pos>; 2],
    vehicles: i32,
    builder: bool,
    ai: bool,
    controls: bool,
    flags: [bool; 4],
    goals: [u8; 4],
    timers: [u32; 4],
    arrivals: usize,
    rally: Option<Pos>,
    result: Option<bool>,
    message: Option<i32>,
    balance: Option<i32>,
    returned: Option<i32>,
}
impl<'a> Run<'a> {
    fn new(map: &'a Mission, script: &'a Script, startup: &'a [Call], roster: &Roster) -> Self {
        Self {
            startup,
            map,
            script,
            t: 0,
            random: 0,
            buildings: [313, 0],
            armed: 0,
            // Read the actual anti-air escorts, independently of their ID order.
            flak: roster
                .iter()
                .filter(|(_, side, design)| {
                    *side == HUMAN && design.parts.iter().flatten().any(|part| part == "EDCAA1")
                })
                .map(|(id, _, _)| id.get())
                .collect(),
            hq: 1024,
            radars: [None; 2],
            vehicles: 22,
            builder: false,
            ai: false,
            controls: false,
            flags: [false; 4],
            goals: [0; 4],
            timers: [0; 4],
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
            } else if u.player() == HUMAN
                && (u.weapon_damage().is_some() || self.flak.contains(&u.id().get()))
            {
                self.armed += 1;
            }
        }
        self.radars = w
            .ed9_radars()
            .map(|id| id.and_then(|i| w.unit(i)).map(|u| u.pos()));
        self.hq = if w.ed9_captured() {
            4
        } else if w.ed9_hq().is_some() {
            1024
        } else {
            0
        };
        self.vehicles = w
            .units()
            .filter(|u| u.player() == HUMAN && u.building().is_none())
            .count() as i32;
    }
    fn step(&mut self, vm: &mut Instance<'_>) -> io::Result<()> {
        self.t += 1;
        self.arrivals = 0;
        self.builder = false;
        self.rally = None;
        vm.tick(self)?;
        for i in 0..4 {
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
            (1113, [17, i @ 0..=3, v]) if *v >= 0 => self.timers[*i as usize] = *v as u32,
            (1108, [17, i @ 0..=3, v @ 0..=2]) => self.goals[*i as usize] = *v as u8,
            (1109, [17, i @ 0..=3, v @ 0..=1]) => self.flags[*i as usize] = *v == 1,
            (411, [v @ 0..=1]) => self.controls = *v == 1,
            (536, [259, v @ 0..=1]) => self.ai = *v == 1,
            (536, [266, 0]) | (553, [259, 266] | [266, 259]) | (554, [258, 266] | [266, 258]) => {}
            (539, [259]) => return Ok(self.buildings[0]),
            (539, [258]) => return Ok(self.buildings[1]),
            (541, [258, 8207]) => return Ok(self.armed),
            (524, [258]) => return Ok(34),
            (512, [258]) => return Ok(4),
            (1080 | 1081, [17, i @ 0..=31]) => {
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
            (542, [258]) => return Ok(self.vehicles),
            (548, [258, i @ 0..=1]) => {
                return Ok(if self.radars[*i as usize].is_some() {
                    4096 + i
                } else {
                    0
                });
            }
            (66 | 67, [id @ 4096..=4097]) => {
                let p = self.radars[(*id - 4096) as usize].ok_or_else(invalid)?;
                return Ok(if n == 66 { p.y } else { p.x }.into());
            }
            (0, [x, y, u, v]) => {
                let (a, b) = ((x - u).abs(), (y - v).abs());
                return Ok(a.max(b) + a.min(b) / 2);
            }
            (1094, [17, x, y])
                if self
                    .map
                    .point(2)
                    .is_some_and(|p| p.x as i32 == *x && p.y as i32 == *y) =>
            {
                return Ok(if self.hq == 0 { 0 } else { 4000 });
            }
            (112, [4000]) => return Ok(0),
            (125, [4000]) => return Ok(self.hq),
            (5, [5]) => {
                self.random = self.random.wrapping_mul(214013).wrapping_add(2531011);
                return Ok(((self.random >> 16) & 0x7fff) as i32 % 5);
            }
            (462, [258, x, y, 0, 0, h, 0, 0, 0, 0, 3])
                if self
                    .map
                    .starts()
                    .iter()
                    .any(|p| p.slot == 2 && p.x as i32 == *x && p.y as i32 == *y)
                    && self
                        .script
                        .string(h.checked_sub(TEXTS_AT).ok_or_else(invalid)? as u32)?
                        == b"EDUBU1" =>
            {
                self.builder = true;
                return Ok(4118);
            }
            (462, [259, x, y, 0, 0, parts @ .., 3]) if parts.len() == 5 && self.arrivals < 48 => {
                let at = self.map.point(3).ok_or_else(invalid)?;
                if (at.x as i32, at.y as i32) != (*x, *y) {
                    return Err(invalid());
                }
                let keys = if self.arrivals.is_multiple_of(2) {
                    ["LCUCU3", "LCWHL2", "LCWHL2", "LCWSL2", "LCBANNER"]
                } else {
                    ["LCUHT1", "LCWHC1", "", "", ""]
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
            (556, [258]) => return self.balance.ok_or_else(invalid),
            (557, [258, 0]) if self.balance.is_some() => self.returned = self.balance.take(),
            (403, [0, 3, cash, 0, 0]) if self.returned == Some(*cash) => self.returned = None,
            (1114, [9, v @ 1..=2]) => self.message = Some(*v),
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
                    format!("ED9 t{} native #{n} {a:?}", self.t),
                ));
            }
        }
        Ok(0)
    }
}

pub(crate) fn verify_ed9(dir: &Path) -> Result<()> {
    let data = Archive::open(dir)?;
    let params = data.parameters()?;
    let (map, land) = data.mission("!ds_edmission9")?;
    let script = data.script("ls_ed_m09")?;
    let report = startup::audit_with_assets(&script, &map, &params, &data)?;
    let mut vm = Instance::new(&script, 17)?;
    let (game, roster) = Session::ed9_with_roster(land.clone(), &map, &params, &data, 12)?;
    let mut host = Run::new(&map, &script, &report.calls, &roster);
    let mut game = game.with_fog()?;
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
            let Objective::Ed9(g) = game.frame_objective(i) else {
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
            if w.ed9_captured() {
                host.hq = 4;
            }
            host.step(&mut vm)?;
            if host.builder != w.units().any(|u| u.id().get() > last && u.is_builder()) {
                return Err("ED9 builder request mismatch".into());
            }
            let arrivals = w
                .units()
                .filter(|u| u.id().get() > last && u.player() == Player(0))
                .collect::<Vec<_>>();
            if host.arrivals != arrivals.len() {
                return Err(format!(
                    "ED9 tick {} wave size {} expected {} armed {} roll {:?} ids {} -> {}",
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
                if w.ed9_arrival(u) != Some(index % 2)
                    || !matches!(u.command(),Some(Command::Move{to,..}) if Some(to)==host.rally)
                {
                    return Err(format!("ED9 arrival order at tick {}", w.tick()).into());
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
                || host.flags != g.enabled()
                || host.controls != g.controls()
                || host.ai != g.enemy_ai()
                || host.timers != g.timers()
                || host.random != w.random_state()
                || host.result != g.outcome()
                || result != g.result_tick()
            {
                return Err(format!("ED9 tick {} ECO goals {:?} enabled {:?} timers {:?} result {:?} differs from {g:?}",w.tick(),host.goals,host.flags,host.timers,host.result).into());
            }
            if old != (host.goals, host.flags, host.controls) || host.rally.is_some() {
                writeln!(
                    io::stdout(),
                    "Tick {}   ED9 goals {:?}   {} buildings   {} waves",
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
                return Err("ED9 restore changed state".into());
            }
        }
    }
    if host.result != Some(true) || host.message != Some(1) {
        return Err("ED9 did not reach victory".into());
    }
    host.balance = Some(i32::try_from(game.world().credits(HUMAN))?);
    vm.event(13, &[], &mut host)?;
    if host.balance.is_some() || host.returned.is_some() {
        return Err("ED9 failed to return the final balance".into());
    }
    Ok(())
}
#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_verify_ed9() -> Result<()> {
    verify_ed9(Path::new(&std::env::var_os("MOON_WD").unwrap()))
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_ed9_first_wave_counts_anti_air_escorts() -> Result<()> {
    let data = Archive::open(Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
    let (map, land) = data.mission("!ds_edmission9")?;
    let script = data.script("ls_ed_m09")?;
    let params = data.parameters()?;
    let report = startup::audit_with_assets(&script, &map, &params, &data)?;
    let (mut game, roster) = Session::ed9_with_roster(land.clone(), &map, &params, &data, 12)?;
    let mut host = Run::new(&map, &script, &report.calls, &roster);
    let mut vm = Instance::new(&script, 17)?;
    host.observe(game.world());
    host.random = game.world().random_state();
    assert_eq!((host.flak.len(), host.armed), (10, 20));
    // Hold the two radar units back. The normal verifier wins before this timer.
    while game.world().tick() < 17700 {
        game.advance(local_turn(&game, HUMAN, Vec::new())?)?;
        while u64::from(host.t) < game.world().tick() {
            host.step(&mut vm)?;
        }
    }
    let w = game.world();
    assert_eq!(host.arrivals, 22);
    assert_eq!(host.random, w.random_state());
    assert_eq!(
        w.units().filter(|u| w.ed9_arrival(u).is_some()).count(),
        host.arrivals
    );
    assert_eq!(Session::restore(land, &game.save())?.save(), game.save());
    Ok(())
}
