//! Replay the installed tutorial against every pre-movement frame.
use super::{Archive, Player, Result, automatic_orders, local_turn};
use crate::{Objective, Session};
use moon2510::eco::tutorial_lc::Lesson;
use std::{
    io::{Write, stdout},
    path::Path,
};

fn check(dir: &Path, fog: bool) -> Result<u64> {
    let data = Archive::open(dir)?;
    let (m, l) = data.mission("!TutorialLC")?;
    let script = data.script("TutorialLCmis")?;
    let mut vm = Lesson::new(&script, &m)?;
    let mut game = Session::tutorial_lc(l, &m, &data.parameters()?, &data, 12)?;
    if fog {
        game = game.with_fog()?;
    }
    game.capture_frames();
    let p = Player(1);
    let mut seen = [0; 8];
    while !game.finished() && game.world().tick() < 40000 {
        let turn = local_turn(&game, p, automatic_orders(&game, p))?;
        let start = game.world().clone();
        let mut before = &start;
        let mut checkpoint = false;
        for (i, tick) in game.advance(turn)?.iter().enumerate() {
            let Objective::TutorialLc(g) = game.frame_objective(i) else {
                return Err("missing LC lesson".into());
            };
            let w = game.frame(i);
            let t = tick.number;
            vm.step(before)?;
            if vm.goals() != &g.goals()
                || vm.enabled() != &g.enabled(t)
                || vm.enemy_ai() != g.enemy_ai()
                || vm.grants() != w.training_grants()
                || (vm.goals()[7] == 1) != game.frame_finished(i)
            {
                return Err(format!(
                    "LC tutorial diverged at {t}, game {g:?} ECO {:?} {:?}",
                    vm.goals(),
                    vm.enabled()
                )
                .into());
            }
            if g.goals() != seen || w.orbiting().count() != before.orbiting().count() {
                checkpoint = true;
                seen = g.goals();
            }
            before = w;
        }
        if checkpoint {
            let bytes = game.save();
            game = Session::restore(game.world().land().clone(), &bytes)?;
            if game.save() != bytes {
                return Err("LC tutorial changed on reload".into());
            }
            game.capture_frames();
        }
    }
    if seen != [1; 8] || !game.finished() {
        return Err(format!("LC tutorial incomplete, goals {seen:?}").into());
    }
    Ok(game.world().tick())
}
pub(crate) fn verify_tutorial_lc(dir: &Path) -> Result<()> {
    let t = check(dir, true)?;
    writeln!(
        stdout(),
        "LC tutorial victory at tick {t}. All eight goals matched the installed script."
    )?;
    Ok(())
}
#[test]
#[ignore = "set MOON_WD to installed WDFiles"]
fn installed_verify_tutorial_lc() -> Result<()> {
    let data = std::env::var_os("MOON_WD").unwrap();
    verify_tutorial_lc(Path::new(&data))?;
    check(Path::new(&data), false)?;
    Ok(())
}
