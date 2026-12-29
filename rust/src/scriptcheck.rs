//! Compare the installed mission script with the Rust simulation without
//! adding the player's script bytes to any save, recording or network turn.
pub(crate) mod conquest;
pub(crate) mod defense;
mod ed10;
mod ed3;
pub(crate) mod ed4;
pub(crate) mod ed5;
mod ed6;
mod ed7;
mod ed8;
mod ed9;
mod passage;
mod salvage;
pub(crate) use ed6::verify_ed6;
pub(crate) use ed7::verify_ed7;
pub(crate) use ed8::verify_ed8;
pub(crate) use ed9::verify_ed9;
pub(crate) use ed10::verify_ed10;
pub(crate) use passage::verify_passage;
pub(crate) use salvage::verify_salvage;
pub(crate) mod siege;
mod tutorial_ed3;
mod tutorial_ucs;
mod ucs10;
pub(crate) mod ucs5;
pub(crate) mod ucs6;
mod ucs7;
mod ucs8;
mod ucs9;
pub(crate) use ed3::verify_ed3;
pub(crate) use tutorial_ed3::verify_tutorial_ed3;
pub(crate) use tutorial_ucs::verify_tutorial_ucs;
pub(crate) use ucs7::verify_ucs7;
pub(crate) use ucs8::verify_ucs8;
pub(crate) use ucs9::verify_ucs9;
pub(crate) use ucs10::verify_ucs10;
mod lc;
mod lc2;
pub(crate) use lc2::verify_lc2;
mod lc3;
pub(crate) use lc3::verify_lc3;
mod lc10;
mod lc4;
mod lc5;
mod lc6;
mod lc7;
mod tutorial_lc;
pub(crate) use tutorial_lc::verify_tutorial_lc;
mod lc8;
mod lc9;
pub(crate) use lc4::verify_lc4;
pub(crate) use lc5::verify_lc5;
pub(crate) use lc6::verify_lc6;
pub(crate) use lc7::verify_lc7;
pub(crate) use lc8::verify_lc8;
pub(crate) use lc9::verify_lc9;
pub(crate) use lc10::verify_lc10;
mod raid;
use super::{Archive, Deployment, Player, Result, automatic_orders, local_turn};
pub(crate) use lc::lc;
use moon2510::eco::ed::Lesson;
use moon2510::objective::EdLesson;
pub(crate) use raid::{assault, raid};
use std::io::{Write, stderr, stdout};
use std::path::Path;

pub(super) fn list(data: &Archive) -> Result<()> {
    let mut count = 0;
    for name in data.scripts() {
        let script = data.script(name)?;
        let active = |entries: &[u32]| entries.iter().filter(|&&pc| pc != 0).count();
        writeln!(
            stdout(),
            "{} states, {} events, {} handlers, {} calls   {}",
            script.states().len(),
            active(script.events()),
            active(script.handlers()),
            script.links().len(),
            name.replace('\\', "/").escape_default()
        )?;
        count += 1;
    }
    let _ = writeln!(stderr(), "{count} scripts validated");
    Ok(())
}

mod route;
pub(super) use route::{ucs, ucs_tunnels};

pub(super) fn ed(dir: &Path) -> Result<()> {
    let data = Archive::open(dir)?;
    let (mission, land) = data.mission("Levels/!TutorialED.mis")?;
    let params = data.parameters()?;
    let script = data.script("Scripts/Campaigns/ED/Missions/TutorialEDmis.ecoMP")?;
    let mut lesson = Lesson::new(&script, &mission)?;
    let mut game = Deployment::read(land, &mission, &params, 12)?
        .start_ed_tutorial(&params)?
        .with_fog()?;
    game.capture_frames();
    let player = Player(1);
    let mut completed = [false; 10];
    while !game.finished() && game.world().tick() < 20000 {
        let turn = local_turn(&game, player, automatic_orders(&game, player))?;
        // The first script poll of each turn sees all committed orders,
        // including their up-front charges, before any object can move.
        let mut start = game.world().clone();
        for order in &turn.orders {
            start
                .issue(Player(order.key.machine.0), order.command)
                .map_err(|e| format!("invalid demo order at tick {}: {e}", start.tick()))?;
        }
        lesson.step(&start)?;
        let ticks = game.advance(turn)?;
        for (i, tick) in ticks.iter().enumerate() {
            if i > 0 {
                lesson.step(game.frame(i - 1))?;
            }
            let actual = game.frame_objective(i);
            let goals = lesson.goals();
            for (index, &status) in goals[..8].iter().enumerate() {
                let expected = if status == 1 {
                    EdLesson::Complete
                } else if lesson.enabled()[index] {
                    EdLesson::Active
                } else {
                    EdLesson::Waiting
                };
                let observed = actual.ed_lesson(index);
                if observed != Some(expected) {
                    return Err(format!(
                        "ED goal {index} at tick {} expected {expected:?}, got {observed:?}",
                        tick.number
                    )
                    .into());
                }
            }
            if actual.found_base() != (goals[8] == 1) || actual.complete() != (goals[9] == 1) {
                return Err(format!("ED goal mismatch at tick {}", tick.number).into());
            }
            for (index, done) in completed.iter_mut().enumerate() {
                if !*done && goals[index] == 1 {
                    writeln!(
                        stdout(),
                        "Tick {}   script completed goal {index}",
                        tick.number
                    )?;
                    *done = true;
                }
            }
        }
    }
    if !game.objective().complete() || !completed.into_iter().all(|done| done) {
        return Err("ED demonstration did not finish".into());
    }
    writeln!(
        stdout(),
        "All ten ED goals matched on all {} ticks",
        game.world().tick()
    )?;
    Ok(())
}

#[cfg(test)]
mod tests {
    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed_script_matches_rust_timers() {
        super::ed(std::path::Path::new(&std::env::var_os("MOON_WD").unwrap())).unwrap();
    }
}
