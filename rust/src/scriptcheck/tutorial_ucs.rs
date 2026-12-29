use super::{Archive, Lesson, Path, Player, Result, Write, automatic_orders, local_turn, stdout};
use crate::{Objective, Session};

pub(crate) fn verify_tutorial_ucs(dir: &Path) -> Result<()> {
    let data = Archive::open(dir)?;
    let (mission, land) = data.mission("!TutorialUCS")?;
    let script = data.script("TutorialUCSmis")?;
    let mut lesson = Lesson::ucs(&script, &mission)?;
    let mut game =
        Session::tutorial_ucs(land, &mission, &data.parameters()?, &data, 12)?.with_fog()?;
    let player = Player(1);
    let mut last = [0; 10];
    while !game.finished() && game.world().tick() < 40000 {
        game.capture_frames();
        let turn = local_turn(&game, player, automatic_orders(&game, player))?;
        let mut start = game.world().clone();
        for order in &turn.orders {
            start
                .issue(Player(order.key.machine.0), order.command)
                .map_err(|e| format!("invalid UCS order at tick {}: {e}", start.tick()))?;
        }
        let ticks = game.advance(turn)?;
        for (i, tick) in ticks.iter().enumerate() {
            let previous = if i == 0 { &start } else { game.frame(i - 1) };
            lesson.step(previous)?;
            let next = game.frame(i);
            let (grant, replaced) = lesson.assistance();
            let income = next.income(player) - previous.income(player);
            let gained_builder =
                !previous.units().any(|u| u.is_builder()) && next.units().any(|u| u.is_builder());
            if previous.credits(player) + income + grant != next.credits(player)
                || replaced != gained_builder
            {
                return Err(format!("UCS assistance drift at tick {}", tick.number).into());
            }
            let Objective::TutorialUcs(state) = game.frame_objective(i) else {
                return Err("lost UCS tutorial".into());
            };
            if &state.goals() != lesson.goals() || &state.enabled() != lesson.enabled() {
                return Err(format!(
                    "UCS lesson drift at {}: expected {:?} {:?}, got {:?} {:?}",
                    tick.number,
                    lesson.goals(),
                    lesson.enabled(),
                    state.goals(),
                    state.enabled()
                )
                .into());
            }
            if last != state.goals() {
                writeln!(
                    stdout(),
                    "UCS tutorial t{} {:?}",
                    tick.number,
                    state.goals()
                )?;
                last = state.goals();
            }
            if state.outcome().is_some() {
                break;
            }
        }
        if game.world().tick().is_multiple_of(1000) || game.finished() {
            let bytes = game.save();
            let restored = Session::restore(game.world().land().clone(), &bytes)
                .map_err(|e| format!("restore at {}: {e}", game.world().tick()))?;
            if restored.save() != bytes {
                return Err("non-canonical tutorial snapshot".into());
            }
            game = restored;
        }
    }
    if !game.objective().complete() || last != [1, 1, 0, 1, 1, 1, 1, 1, 1, 1] {
        return Err(format!("UCS tutorial incomplete: {last:?}").into());
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_tutorial_ucs() {
    verify_tutorial_ucs(Path::new(&std::env::var_os("MOON_WD").unwrap())).unwrap();
}
