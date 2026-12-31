//! Reference turns for tests/live_docker.py --guard, independent of the terminal parser.
use moon2510::land::Land;
use moon2510::session::Session;
use moon2510::skirmish;
use moon2510::turns::{Host, MachineId, OrderSource};
use moon2510::world::{Command, Player, Pos, World};
use std::{env, fs, path::PathBuf};

#[test]
fn guard_handoffs() -> Result<(), Box<dyn std::error::Error>> {
    let dir = env::var_os("MOON_GUARD_OUTPUT").map(PathBuf::from);
    let owner = Player(0);
    let mut w = World::new(Land::arena(), 12);
    let near = Pos { x: 2, y: 3 };
    let far = Pos { x: 14, y: 3 };
    let guard = w.spawn(owner, near)?;
    let watch = w.spawn(owner, far)?;
    let target = w.spawn_factory(Player(1), Pos { x: 4, y: 3 })?;
    let distant = w.spawn_factory(Player(2), Pos { x: 8, y: 3 })?;
    let hidden = w.spawn_factory(Player(3), Pos { x: 27, y: 12 })?;
    let mut game = Session::new(w, 4)?.with_fog()?;
    assert!(!game.world().guard_idle(owner));
    if let Some(dir) = &dir {
        fs::write(dir.join("guard-0.save"), game.save())?;
    }
    // The second host inherits a firing guard for one turn before switching
    // it off. The third host re-enables it. The bots launch at tick 20.
    for (tick, change, enabled, hp) in [
        (5, Some(true), true, 171),
        (10, None, true, 143),
        (15, Some(false), false, 143),
        (20, Some(true), true, 119),
    ] {
        let mut host = Host::resume(game.next_turn(), game.next_sequences())?;
        for (slot, &sequence) in game.next_sequences().iter().enumerate() {
            let player = Player(slot as u8);
            let mut source = OrderSource::new(MachineId(player.0), sequence)?;
            if player == owner {
                if let Some(enabled) = change {
                    assert!(host.submit(source.issue(Command::GuardIdle { enabled })?)?);
                }
            } else {
                for order in skirmish::bot(game.world(), player) {
                    assert!(host.submit(source.issue(order)?)?);
                }
            }
        }
        game.advance(host.seal()?)?;
        let bytes = game.save();
        game = Session::restore(Land::arena(), &bytes)?;
        assert_eq!(game.save(), bytes);
        let w = game.world();
        assert_eq!(w.tick(), tick);
        assert_eq!(w.guard_idle(owner), enabled);
        assert!((1..4).all(|slot| !w.guard_idle(Player(slot))));
        for (id, at) in [(guard, near), (watch, far)] {
            let unit = w.unit(id).unwrap();
            assert_eq!(unit.command(), None);
            assert_eq!(unit.pos(), at);
        }
        assert_eq!(w.unit(target).unwrap().hp(), hp);
        assert!(w.visible_unit(owner, w.unit(distant).unwrap()));
        assert_eq!(w.unit(distant).unwrap().hp(), 200);
        assert!(!w.visible_unit(owner, w.unit(hidden).unwrap()));
        if let Some(dir) = &dir {
            fs::write(dir.join(format!("guard-{tick}.save")), bytes)?;
        }
    }
    Ok(())
}
