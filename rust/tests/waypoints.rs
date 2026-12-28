//! Synthetic UCS mission. No installed files or map coordinates needed.
use moon2510::land::Land;
use moon2510::replay::{self, Recorder};
use moon2510::session::{Session, checksum};
use moon2510::turns::{Host, MachineId, OrderNo, OrderSource};
use moon2510::world::{Command, Player, Pos, UnitId, World};
use std::io::Write;

const FIRST: Pos = Pos { x: 12, y: 8 };
const EXIT: Pos = Pos { x: 24, y: 23 };

fn land() -> Land {
    Land::flat(32, 32).unwrap()
}

fn setup() -> (Session, UnitId, UnitId) {
    let mut w = World::new(land(), 12);
    let enemy = w.spawn(Player(0), Pos { x: 4, y: 5 }).unwrap();
    let unit = w.spawn(Player(1), Pos { x: 5, y: 5 }).unwrap();
    let game = Session::new(w, 2)
        .unwrap()
        .with_ucs(unit, FIRST, EXIT)
        .unwrap();
    (game, unit, enemy)
}

fn artifact(name: &str, data: &[u8]) {
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        std::fs::File::create_new(std::path::PathBuf::from(dir).join(name))
            .unwrap()
            .write_all(data)
            .unwrap();
    }
}

#[test]
fn elimination_cannot_end_the_route_and_every_checkpoint_replays() {
    let (mut game, unit, target) = setup();
    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    let mut host = Host::new(2).unwrap();
    let mut source = OrderSource::new(MachineId(1), OrderNo(0)).unwrap();
    let mut events = Vec::new();
    let mut trace = Vec::new();
    game.capture_frames();
    for _ in 0..40 {
        let mut resumed = Session::restore(land(), &game.save()).unwrap();
        let command = match game.world().tick() {
            0 => Some(Command::Attack { unit, target }),
            40 => {
                assert!(game.world().unit(target).is_none());
                assert!(!game.world().finished());
                Some(Command::Move { unit, to: FIRST })
            }
            90 => Some(Command::Move { unit, to: EXIT }),
            195 => {
                artifact("route-mid.save", &game.save());
                // Move two tiles before the final check. After success, any
                // padding ticks must leave the unit at the accepted position.
                Some(Command::Move {
                    unit,
                    to: Pos { x: 30, y: 23 },
                })
            }
            _ => None,
        };
        if let Some(c) = command {
            host.submit(source.issue(c).unwrap()).unwrap();
        }
        let turn = host.seal().unwrap();
        let ticks = game.advance(turn.clone()).unwrap();
        assert_eq!(ticks, resumed.advance(turn.clone()).unwrap());
        assert_eq!(game.save(), resumed.save());
        tape.record(&turn, &ticks).unwrap();
        trace.extend(ticks);
        for (i, tick) in ticks.iter().enumerate() {
            if tick.number == 86 || tick.number == 198 {
                events.push((
                    tick.number,
                    game.frame_destination(i),
                    game.frame_complete(i),
                ));
            }
            assert_eq!(game.frame_finished(i), tick.number >= 198);
            if tick.number >= 198 {
                assert_eq!(
                    game.frame(i).unit(unit).unwrap().pos(),
                    Pos { x: 26, y: 23 }
                );
            }
        }
    }
    assert_eq!(events, [(86, Some((unit, EXIT)), false), (198, None, true)]);
    let final_save = game.save();
    assert!(
        Session::restore(land(), &final_save)
            .unwrap()
            .objective()
            .complete()
    );
    assert!(game.advance(host.seal().unwrap()).is_err());
    assert_eq!(game.save(), final_save);
    let mut playback = Vec::new();
    let bytes = tape.finish().unwrap();
    let replay = replay::play(land(), &bytes[..], |tick| playback.push(tick)).unwrap();
    assert_eq!(playback, trace);
    assert_eq!(replay.save(), final_save);
    artifact("route.rec", &bytes);
    artifact("route.save", &final_save);
}

#[test]
fn removing_the_objective_or_corrupting_its_length_is_rejected() {
    let (game, _, _) = setup();
    let bytes = game.save();
    // Magic, save version, rules, terrain, next turn, two order counters.
    let start = 4 + 2 + 4 + 8 + 4 + 1 + 2 * 4;
    let end = start + 4 + game.objective().encode().len();
    for len in [0u32, 1, 255, u32::MAX] {
        let mut edited = bytes[..start].to_vec();
        edited.extend(len.to_le_bytes());
        edited.push(0);
        edited.extend(&bytes[end..bytes.len() - 8]);
        edited.extend(checksum(&edited).to_le_bytes());
        assert!(Session::restore(land(), &edited).is_err());
    }
}
