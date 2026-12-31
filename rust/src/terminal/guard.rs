use super::*;
use crate::Result;
use moon2510::land::Land;

const ON: Command = Command::GuardIdle { enabled: true };
const OFF: Command = Command::GuardIdle { enabled: false };

fn turn(w: &World, viewer: Player, line: &str) -> Result<(Vec<Command>, String)> {
    let mut out = Vec::new();
    let orders = read_turn(w, viewer, line.as_bytes(), &mut out)?.unwrap();
    Ok((orders, String::from_utf8(out)?))
}

#[test]
fn only_a_valid_batch_announces_the_final_guard_setting() -> Result<()> {
    let w = tunnel_fixture();
    let owner = Player(0);
    for invalid in ["guard", "guard yes", "guard 1 on", "guard off 2"] {
        assert_eq!(
            parse_command(invalid, |_| None, |_, _| None),
            Err("expected guard on or guard off")
        );
    }
    let before = w.snapshot();
    let (orders, text) = turn(&w, owner, "guard on, hold 2\n\n")?;
    assert!(orders.is_empty());
    assert!(text.contains("Command 2, unknown player unit"));
    assert!(!text.contains("Queued idle guard"));

    let (orders, text) = turn(&w, owner, "layer\nguard off, guard on, stop 2\n")?;
    assert_eq!(
        orders,
        [
            OFF,
            ON,
            Command::Stop {
                unit: UnitId::new(2).unwrap()
            }
        ]
    );
    assert_eq!(text.matches("Idle guard OFF").count(), 2);
    assert_eq!(text.matches("Queued idle guard").count(), 1);
    assert!(text.contains("Queued idle guard ON for the next turn"));
    assert_eq!(w.snapshot(), before);
    Ok(())
}

#[test]
fn guard_is_private_and_leaves_explicit_holds_distinct() -> Result<()> {
    let mut w = team_fixture()?.world().clone();
    let owner = Player(0);
    let (orders, text) = turn(&w, owner, "guard on, hold 1\n")?;
    assert!(text.contains("guard on") && text.contains("guard off"));
    assert!(text.contains("Idle guard OFF"));
    assert!(!text.contains("Guarding while idle"));
    for order in orders {
        w.issue(owner, order)?;
    }
    for viewer in [owner, Player(1), Player(2)] {
        let (_, view) = turn(&w, viewer, "\n")?;
        assert_eq!(view.contains("Idle guard ON"), viewer == owner);
        assert_eq!(view.contains("Idle guard OFF"), viewer != owner);
        assert_eq!(view.contains("Guard 3,3"), viewer == owner);
        assert_eq!(
            view.matches("Guarding while idle").count(),
            usize::from(viewer == owner)
        );
        assert!(!view.contains("Queued idle guard"));
    }
    let (orders, text) = turn(&w, owner, "guard off\n")?;
    assert!(text.contains("Idle guard ON") && text.contains("Queued idle guard OFF"));
    assert_eq!(orders, [OFF]);
    w.issue(owner, orders[0])?;
    let (_, view) = turn(&w, owner, "\n")?;
    assert!(view.contains("Idle guard OFF") && view.contains("Guard 3,3"));
    assert!(!view.contains("Guarding while idle"));
    Ok(())
}

#[test]
fn guard_can_precede_a_builder_army_but_is_unavailable_in_missions() -> Result<()> {
    let game = moon2510::skirmish::builders(2, 12)?;
    let (orders, text) = turn(game.world(), Player(0), "guard on\n")?;
    assert_eq!(orders, [ON]);
    assert!(text.contains("Idle guard OFF") && text.contains("guard on"));

    let mut w = World::new(Land::flat(16, 16)?, 12);
    w.spawn(Player(0), Pos { x: 1, y: 1 })?;
    let human = Player(1);
    let tracked = w.spawn(human, Pos { x: 10, y: 12 })?;
    let game =
        crate::Session::new(w, 2)?.with_ucs(tracked, Pos { x: 10, y: 8 }, Pos { x: 10, y: 2 })?;
    let (orders, text) = turn(game.world(), human, "guard on\n\n")?;
    assert!(orders.is_empty());
    assert!(text.contains("idle guard is available only in skirmishes"));
    assert!(!text.contains("Idle guard") && !text.contains("guard on"));
    Ok(())
}
