//! Run the installed lesson against the constructor before movement. The
//! script queries its carried flag before querying its final position.
use super::{Archive, Player, Result, automatic_orders, local_turn};
use crate::{Objective, Pos, Session};
use moon2510::{
    eco::{
        Instance, Natives, Script, TEXTS_AT,
        startup::{self, Call},
    },
    mission::Layer,
    world::World,
};
use std::{io, path::Path};
fn invalid() -> io::Error {
    io::Error::new(
        io::ErrorKind::InvalidData,
        "unexpected tutorial ED1 native call",
    )
}
#[derive(Clone)]
struct Lesson<'a> {
    script: &'a Script,
    calls: &'a [Call],
    points: [Pos; 5],
    gruz: i32,
    layer: Layer,
    at: Pos,
    aboard: bool,
    goals: [u8; 5],
    enabled: [bool; 5],
    transport: bool,
}
impl Lesson<'_> {
    fn observe(&mut self, w: &World) {
        self.aboard = w.passage_aboard();
        if let Some(u) = w.gruz().or_else(|| w.transporter()) {
            self.layer = u.layer();
            self.at = u.pos()
        }
    }
}
impl Natives for Lesson<'_> {
    fn call(&mut self, n: u32, a: &[i32], _: &mut [i32]) -> io::Result<i32> {
        if let Some((call, rest)) = self.calls.split_first() {
            if (n, a) != (call.native, call.args.as_slice()) {
                return Err(invalid());
            }
            self.calls = rest;
            return call.result.ok_or_else(invalid);
        }
        match (n, a) {
            (1109, [17, k, 1]) => *self.enabled.get_mut(*k as usize).ok_or_else(invalid)? = true,
            (1108, [17, k, 1]) => *self.goals.get_mut(*k as usize).ok_or_else(invalid)? = 1,
            (1080 | 1081, [17, k]) => {
                let at = self.points.get(*k as usize).ok_or_else(invalid)?;
                return Ok(if n == 1080 { at.y.into() } else { at.x.into() });
            }
            (65, [u]) if *u == self.gruz => return Ok(i32::from(self.layer == Layer::Tunnel)),
            (66, [u]) if *u == self.gruz => return Ok(self.at.y.into()),
            (91, [u]) if *u == self.gruz => return Ok(self.aboard.into()),
            (93, [u, x, y]) if *u == self.gruz => {
                let dx = (i32::from(self.at.x) - x).abs();
                let dy = (i32::from(self.at.y) - y).abs();
                return Ok(dx.max(dy) + dx.min(dy) / 2);
            }
            (463, [258, x, y, 0, 0, h, p, 0, 0, 0])
                if !self.transport
                    && self.script.string((*h - TEXTS_AT) as u32)? == b"EDUUT"
                    && self.script.string((*p - TEXTS_AT) as u32)? == b"EDSUT"
                    && *x == i32::from(self.points[3].x)
                    && *y == i32::from(self.points[3].y) =>
            {
                self.transport = true;
                return Ok(7001);
            }
            (505 | 506 | 1071 | 1075 | 1077 | 1243 | 1244, _) => (),
            _ => return Err(invalid()),
        }
        Ok(0)
    }
}
pub(crate) fn verify_passage(dir: &Path) -> Result<()> {
    let data = Archive::open(dir)?;
    let params = data.parameters()?;
    let (map, land) = data.mission("!TutorialED1")?;
    let s = data.script("TutorialED1mis")?;
    let setup = startup::audit_with_assets(&s, &map, &params, &data)?;
    let gruz = setup
        .calls
        .iter()
        .find(|c| c.native == 1093)
        .and_then(|c| c.result)
        .filter(|&id| id != 0)
        .ok_or_else(invalid)?;
    let mut game = Session::tutorial_ed1(land.clone(), &map, &params, 12)?.with_fog()?;
    let mut host = Lesson {
        script: &s,
        calls: &setup.calls,
        points: game.world().passage_points().ok_or_else(invalid)?,
        gruz,
        layer: Layer::Surface,
        at: Pos { x: 0, y: 0 },
        aboard: false,
        goals: [0; 5],
        enabled: [false; 5],
        transport: false,
    };
    let mut vm = Instance::new(&s, 17)?;
    host.observe(game.world());
    game.capture_frames();
    let mut carried = false;
    while !game.finished() && game.world().tick() < 8000 {
        let p = Player(1);
        game.advance(local_turn(&game, p, automatic_orders(&game, p))?)?;
        for i in 0..moon2510::session::TICKS_PER_TURN {
            let w = game.frame(i);
            let Objective::Passage(g) = game.frame_objective(i) else {
                return Err(invalid().into());
            };
            vm.tick(&mut host)?;
            if !host.calls.is_empty()
                || host.goals != g.goals()
                || host.enabled != g.enabled()
                || host.transport != w.transporter().is_some()
            {
                return Err(format!("ED1 lesson mismatch at tick {}", w.tick()).into());
            }
            host.observe(w);
            carried |= host.aboard;
        }
        if !game.finished() && (game.world().tick().is_multiple_of(100) || host.aboard) {
            let save = game.save();
            game = Session::restore(land.clone(), &save)?;
            if save != game.save() {
                return Err("noncanonical transport save".into());
            }
            game.capture_frames()
        }
    }
    if host.goals != [1; 5] || !carried {
        return Err("ED1 transport lesson incomplete".into());
    }
    println!(
        "TutorialED1mis matched through tick {}, 5/5 goals, constructor delivered",
        game.world().tick()
    );
    Ok(())
}

#[cfg(test)]
#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_passage() -> Result<()> {
    verify_passage(Path::new(&std::env::var_os("MOON_WD").unwrap()))
}
