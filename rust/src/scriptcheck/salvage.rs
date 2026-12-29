//! Compare pre-movement counts, exact team transfers and goals with
//! TutorialED2mis. The mission issues no independent attack or loss events.
use super::{Archive, Player, Result, automatic_orders, local_turn};
use crate::{Objective, Session};
use moon2510::eco::{
    Instance, Natives,
    startup::{self, Call},
};
use std::{io, path::Path};
fn invalid() -> io::Error {
    io::Error::new(
        io::ErrorKind::InvalidData,
        "unexpected tutorial ED2 native call",
    )
}
#[derive(Clone, Default)]
struct Lesson<'a> {
    calls: &'a [Call],
    counts: [usize; 2],
    enabled: [bool; 5],
    goals: [u8; 5],
    transfers: Vec<(u32, i32, i32)>,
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
            (1107, [17, k]) => {
                return Ok((*self.goals.get(*k as usize).ok_or_else(invalid)?).into());
            }
            (542 | 539, [258]) => return Ok(self.counts[usize::from(n == 539)] as i32),
            (545 | 547, [from, to]) => self.transfers.push((n, *from, *to)),
            (1080 | 1081, [17, k]) => {
                let p = [(56, 61), (34, 50)].get(*k as usize).ok_or_else(invalid)?;
                return Ok(if n == 1080 { p.1 } else { p.0 });
            }
            (1093, [17, 56, 61, 0]) => return Ok(10),
            (1093, [17, 55, 61, 0]) => return Ok(9),
            (1093, [17, 34, 50, 0]) => return Ok(8),
            (416 | 505 | 1071 | 1215 | 1243 | 1244, _) => (),
            _ => return Err(invalid()),
        }
        Ok(0)
    }
}
pub(crate) fn verify_salvage(dir: &Path) -> Result<()> {
    let data = Archive::open(dir)?;
    let (m, l) = data.mission("!TutorialED2")?;
    let params = data.parameters()?;
    let s = data.script("TutorialED2mis")?;
    let setup = startup::audit_with_assets(&s, &m, &params, &data)?;
    let mut host = Lesson {
        calls: &setup.calls,
        counts: [3, 2],
        ..Lesson::default()
    };
    let mut game = Session::tutorial_ed2(l.clone(), &m, &params, &data, 12)?.with_fog()?;
    let mut vm = Instance::new(&s, 17)?;
    let mut stage = 0;
    game.capture_frames();
    while !game.finished() && game.world().tick() < 6000 {
        let p = Player(1);
        game.advance(local_turn(&game, p, automatic_orders(&game, p))?)?;
        for i in 0..moon2510::session::TICKS_PER_TURN {
            let w = game.frame(i);
            let Objective::Salvage(g) = game.frame_objective(i) else {
                return Err(invalid().into());
            };
            host.transfers.clear();
            vm.tick(&mut host)?;
            let expected: &[_] = match (stage, w.salvage_stage()) {
                (1, 2) => &[(547, 259, 258)],
                (2, 3) => &[(547, 258, 259), (545, 258, 259), (547, 260, 258)],
                _ => &[],
            };
            if !host.calls.is_empty()
                || host.transfers != expected
                || g.goals() != host.goals
                || g.enabled() != host.enabled
            {
                return Err(format!("ED2 lesson mismatch at tick {}", w.tick()).into());
            }
            stage = w.salvage_stage();
            host.counts = w.salvage_counts();
        }
        let save = game.save();
        game = Session::restore(l.clone(), &save)
            .map_err(|e| format!("salvage checkpoint at {}: {e}", game.world().tick()))?;
        if save != game.save() {
            return Err("noncanonical ED2 lesson".into());
        }
        game.capture_frames()
    }
    if host.goals != [1; 5] {
        return Err("incomplete ED2 training".into());
    }
    println!(
        "TutorialED2mis matched through tick {}, 5/5 goals, both transfers verified",
        game.world().tick()
    );
    Ok(())
}
#[cfg(test)]
#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_salvage() -> Result<()> {
    verify_salvage(Path::new(&std::env::var_os("MOON_WD").unwrap()))
}
