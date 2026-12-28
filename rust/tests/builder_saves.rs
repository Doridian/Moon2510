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

#[test]
#[ignore = "set MOON_WD to local WDFiles for every installed builder start"]
fn installed_builder_openings() {
    let dir = std::env::var_os("MOON_WD").expect("set MOON_WD");
    let data = moon2510::archive::Archive::open(std::path::Path::new(&dir)).unwrap();
    let params = data.parameters().unwrap();
    let mut counts = [0; 3];
    for name in data.missions() {
        let (mission, land) = data.mission(name).unwrap();
        for players in 2..=4 {
            let mut game = match skirmish::installed_builders(
                land.clone(),
                &mission,
                &params,
                players,
                2510,
            ) {
                Ok(game) => game,
                Err(error) if error.kind() == std::io::ErrorKind::Unsupported => {
                    continue;
                }
                Err(error) => panic!("{name}, {players} players, {error}"),
            };
            counts[usize::from(players - 2)] += 1;
            while game.world().tick() < 2500 {
                advance(&mut game);
            }
            let state = game.save();
            let restored = Session::restore(land.clone(), &state).unwrap();
            assert_eq!(restored.save(), state);
            let w = restored.world();
            for p in w.players() {
                assert!(w.income(p) > 0, "{name} P{} has no income", p.0);
                assert_eq!(
                    w.units()
                        .filter(|u| u.player() == p && u.building().is_some() && w.powered(u.id()))
                        .count(),
                    5,
                    "{name} P{}",
                    p.0
                );
            }
        }
    }
    eprintln!("Installed builder openings for 2, 3 and 4 players: {counts:?}");
    assert!(counts.iter().all(|&n| n > 0));
}
