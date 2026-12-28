//! Exercise changes to a running economy across multiple turns. A save
//! accepted from one peer must remain portable as production advances.
use moon2510::land::Land;
use moon2510::session::Session;
use moon2510::skirmish;
use moon2510::turns::{Host, MachineId, OrderSource};
use moon2510::world::World;

fn advance(game: &mut Session) {
    let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
    for (slot, &sequence) in game.next_sequences().iter().enumerate() {
        let mut source = OrderSource::new(MachineId(slot as u8), sequence).unwrap();
        for cmd in skirmish::bot(game.world(), moon2510::world::Player(slot as u8)) {
            host.submit(source.issue(cmd).unwrap()).unwrap();
        }
    }
    game.advance(host.seal().unwrap()).unwrap();
}

#[test]
fn every_four_player_turn_resumes_to_the_same_outcome() {
    let land = Land::basin();
    let mut first = skirmish::builders(4, 12).unwrap().with_fog().unwrap();
    let mut second = Session::restore(land.clone(), &first.save()).unwrap();
    for _ in 0..500 {
        if first.finished() {
            break;
        }
        advance(&mut first);
        advance(&mut second);
        let state = second.save();
        assert_eq!(state, first.save());
        second = Session::restore(land.clone(), &state).unwrap();
    }
    assert!(first.finished());
    assert!(first.world().winner().is_some());
    assert_eq!(first.save(), second.save());
}

#[test]
#[ignore = "broader checkpoint fault sweep, run in release mode"]
fn changed_economy_still_round_trips() {
    let land = Land::basin();
    let mut game = skirmish::builders(3, 12).unwrap().with_fog().unwrap();
    for tick in [85, 145, 400] {
        while game.world().tick() < tick {
            advance(&mut game);
        }
        let mut bytes = game.world().snapshot();
        let mut accepted = 0;
        let mut checked = 0;
        for offset in 0..bytes.len() {
            let old = bytes[offset];
            for value in std::collections::BTreeSet::from([0, 1, old ^ 0x80, old ^ 1, 255]) {
                if old == value {
                    continue;
                }
                bytes[offset] = value;
                checked += 1;
                let Ok(mut altered) = World::restore(land.clone(), &bytes) else {
                    continue;
                };
                assert_eq!(altered.snapshot(), bytes);
                accepted += 1;
                for _ in 0..3 {
                    if altered.finished() {
                        break;
                    }
                    for _ in 0..5 {
                        altered.step().unwrap();
                    }
                    let state = altered.snapshot();
                    let restored = World::restore(land.clone(), &state).unwrap_or_else(|e| {
                        panic!(
                            "tick {tick}, byte {offset}, {old} -> {value}, failed at {}: {e}",
                            altered.tick()
                        )
                    });
                    assert_eq!(restored.snapshot(), state);
                }
            }
            bytes[offset] = old;
        }
        assert!(accepted > 0 && accepted < checked);
        eprintln!("Tick {tick}, {accepted} of {checked} changed checkpoints accepted");
    }
}
