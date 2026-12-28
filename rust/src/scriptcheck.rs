//! Compare the installed mission script with the Rust simulation without
//! adding the player's script bytes to any save, recording or network turn.
pub(crate) mod conquest;
pub(crate) mod defense;
mod ed3;
pub(crate) use ed3::verify_ed3;
mod lc;
mod lc2;
pub(crate) use lc2::verify_lc2;
mod lc3;
pub(crate) use lc3::verify_lc3;
mod raid;
use super::{Archive, Deployment, Player, Result, automatic_orders, local_turn};
pub(crate) use lc::lc;
use moon2510::eco::{ed::Lesson, ucs::Route};
use moon2510::objective::EdLesson;
pub(crate) use raid::{assault, raid};
use std::path::Path;

pub(super) fn list(data: &Archive) -> Result<()> {
    let mut count = 0;
    for name in data.scripts() {
        let script = data.script(name)?;
        let active = |entries: &[u32]| entries.iter().filter(|&&pc| pc != 0).count();
        println!(
            "{} states, {} events, {} handlers, {} calls   {}",
            script.states().len(),
            active(script.events()),
            active(script.handlers()),
            script.links().len(),
            name.replace('\\', "/").escape_default()
        );
        count += 1;
    }
    eprintln!("{count} scripts validated");
    Ok(())
}

pub(super) fn ucs(dir: &Path) -> Result<()> {
    let data = Archive::open(dir)?;
    let (mission, land) = data.mission("!ds_ucsmission1")?;
    let script = data.script("ls_ucs_m01")?;
    let mut route = Route::new(&script, &mission)?;
    let mut game = Deployment::ucs(land, &mission, &data.parameters()?, 12)?.with_fog()?;
    let (unit, _) = game
        .objective()
        .destination()
        .ok_or("missing command vehicle")?;
    game.capture_frames();
    let mut position = game.world().unit(unit).map(|u| u.pos());
    while !game.finished() && game.world().tick() < 20000 {
        let player = Player(1);
        let turn = local_turn(&game, player, automatic_orders(&game, player))?;
        for (i, tick) in game.advance(turn)?.iter().enumerate() {
            route.step(position)?;
            if game.frame_destination(i).map(|(_, p)| p) != route.destination()
                || game.frame_finished(i) != route.outcome().is_some()
                || game.frame_complete(i) != (route.outcome() == Some(true))
            {
                return Err(format!("UCS route mismatch at tick {}", tick.number).into());
            }
            position = game.frame(i).unit(unit).map(|u| u.pos());
        }
    }
    if route.outcome() != Some(true) || route.goals() != [true; 3] {
        return Err("UCS demonstration did not finish".into());
    }
    println!(
        "All three UCS goals complete. Route and outcome matched on all {} ticks",
        game.world().tick()
    );
    Ok(())
}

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
                    println!("Tick {}   script completed goal {index}", tick.number);
                    *done = true;
                }
            }
        }
    }
    if !game.objective().complete() || !completed.into_iter().all(|done| done) {
        return Err("ED demonstration did not finish".into());
    }
    println!(
        "All ten ED goals matched on all {} ticks",
        game.world().tick()
    );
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
