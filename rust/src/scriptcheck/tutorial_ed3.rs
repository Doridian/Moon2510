//! Execute both installed training scripts against the exact order stream.
use super::{Archive, Path, Player, Result, Write, automatic_orders, local_turn, stdout};
use crate::{Objective, Session};
use moon2510::eco::tutorial_ed3::Transport;
pub(crate) fn verify_tutorial_ed3(dir: &Path) -> Result<()> {
    let data = Archive::open(dir)?;
    let campaign = data.script("TutorialED3")?;
    let base = data.script("TutorialED3base1")?;
    let mission = data.script("TutorialED3mis")?;
    let mut oracle = Transport::new(&campaign, &base, &mission)?;
    let (m, land) = data.mission("!TutorialEDBase1")?;
    let mut game = Session::tutorial_ed3(land, &m, &data.parameters()?, &data, 12)?.with_fog()?;
    let player = Player(1);
    let mut last = [0; 5];
    while !game.finished() && game.world().tick() < 4000 {
        game.capture_frames();
        let turn = local_turn(&game, player, automatic_orders(&game, player))?;
        let mut start = game.world().clone();
        for order in &turn.orders {
            start
                .issue(Player(order.key.machine.0), order.command)
                .map_err(|e| format!("invalid dispatch order at tick {}: {e}", start.tick()))?;
        }
        let ticks = game.advance(turn)?;
        for (i, tick) in ticks.iter().enumerate() {
            let previous = if i == 0 { &start } else { game.frame(i - 1) };
            oracle.step(previous)?;
            let Objective::TutorialEd3(state) = game.frame_objective(i) else {
                return Err("missing transport lesson".into());
            };
            if state.goals() != oracle.goals() || state.enabled() != oracle.enabled() {
                return Err(format!(
                    "ED transport drift at {}: expected {:?} {:?}, got {:?} {:?}",
                    tick.number,
                    oracle.goals(),
                    oracle.enabled(),
                    state.goals(),
                    state.enabled()
                )
                .into());
            }
            if last != state.goals() {
                last = state.goals();
                writeln!(stdout(), "ED transport t{} {last:?}", tick.number)?;
            }
        }
        let bytes = game.save();
        let restored = Session::restore(game.world().land().clone(), &bytes)
            .map_err(|e| format!("restore at {}: {e}", game.world().tick()))?;
        if restored.save() != bytes {
            return Err("non-canonical transport snapshot".into());
        }
        game = restored;
    }
    if !game.objective().complete() || last != [1; 5] {
        return Err(format!("transport tutorial incomplete: {last:?}").into());
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_tutorial_ed3() {
    verify_tutorial_ed3(Path::new(&std::env::var_os("MOON_WD").unwrap())).unwrap();
}
