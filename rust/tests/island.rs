//! The last hostile vehicle on the west bank falls one tick after a save.
use moon2510::land::Land;
use moon2510::replay::{self, Recorder, Replay};
use moon2510::session::{Session, TICKS_PER_TURN};
use moon2510::skirmish::start_match;
use moon2510::turns::{Host, MachineId, OrderNo, OrderSource};
use moon2510::world::{Command, Error, Player, Pos};
use std::fs;
use std::path::PathBuf;

#[path = "support/native.rs"]
mod native;

const STARTS: [Pos; 2] = [Pos { x: 3, y: 5 }, Pos { x: 24, y: 5 }];
const MID_TURNS: usize = 3;

fn channel() -> Land {
    // A five-tile channel on a loose v4 map leaves the nearest dry tiles
    // six steps apart, beyond the range of either side's stock vehicles.
    const AREA: usize = 32 * 32;
    const WATER: usize = 32 + 5 * AREA + 4;
    let mut bytes = vec![0; WATER + 2 * AREA];
    bytes[0] = 32;
    bytes[4] = 32;
    for y in 0..32 {
        for x in 10..=14 {
            bytes[WATER + 2 * (y * 32 + x)] = 100;
        }
    }
    Land::parse(&bytes, None).unwrap()
}

fn check_draw(game: &Session) {
    let mut w = game.world().clone();
    assert_eq!(w.tick(), 20);
    assert!(game.finished());
    assert_eq!(w.winner(), None);
    assert_eq!(w.winning_team(), None);
    assert_eq!(w.units().count(), 4);
    // Both players still have weapons and could afford another launch.
    // Even a successful launch would leave the banks out of contact.
    for (slot, at) in STARTS.into_iter().enumerate() {
        let player = Player(slot as u8);
        let factory = w.unit_at(at).unwrap();
        assert!(factory.is_factory());
        assert_eq!(factory.player(), player);
        let unit = factory.id();
        assert!(w.credits(player) >= w.vehicle_cost(unit));
        assert!(
            w.units()
                .any(|u| u.player() == player && u.can_attack_ground())
        );
        assert_eq!(
            w.issue(player, Command::Produce { unit }),
            Err(Error::Finished)
        );
    }
    assert_eq!(w.snapshot(), game.world().snapshot());
}

fn verify(recording: &[u8], mid: &[u8], expected: &[u8]) {
    let uninterrupted = replay::play(channel(), recording, |_| {}).unwrap();
    check_draw(&uninterrupted);
    assert_eq!(uninterrupted.save(), expected);
    let (mut game, mut replay) = Replay::open(channel(), recording).unwrap();
    for _ in 0..MID_TURNS {
        assert!(replay.advance(&mut game).unwrap().is_some());
    }
    assert_eq!(game.save(), mid);
    let mut resumed = Session::restore(channel(), mid).unwrap();
    assert!(!resumed.finished());
    assert!(replay.advance(&mut resumed).unwrap().is_some());
    assert!(replay.advance(&mut resumed).unwrap().is_none());
    check_draw(&resumed);
    assert_eq!(resumed.save(), expected);
    let terminal = Session::restore(channel(), expected).unwrap();
    check_draw(&terminal);
    assert_eq!(terminal.save(), expected);
}

#[test]
fn interchange_island_draw_after_the_last_enemy_on_one_bank_dies() {
    let opening = start_match(channel(), 2, Some(&STARTS), 12).unwrap();
    assert!(opening.finished());
    let mut w = opening.world().clone();
    let from = Pos { x: 4, y: 5 };
    let contact = Pos { x: 5, y: 5 };
    let unit = w.unit_at(from).unwrap().id();
    let target = w.spawn(Player(1), contact).unwrap();
    let mut game = Session::new(w, 2).unwrap().with_fog().unwrap();
    assert!(!game.finished());
    assert!(!game.world().visible(Player(0), STARTS[1]));

    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    let mut host = Host::new(2).unwrap();
    let mut source = OrderSource::new(MachineId(0), OrderNo(0)).unwrap();
    let attack = Command::Attack { unit, target };
    assert!(host.submit(source.issue(attack).unwrap()).unwrap());
    for _ in 0..MID_TURNS {
        let turn = host.seal().unwrap();
        let ticks = game.advance(turn.clone()).unwrap();
        tape.record(&turn, &ticks).unwrap();
        assert!(!game.finished());
    }
    assert_eq!(game.world().tick(), 15);
    assert_eq!(game.world().unit(target).unwrap().hp(), 19);
    assert_eq!(game.world().unit(unit).unwrap().command(), Some(attack));
    let mid = game.save();

    game = Session::restore(channel(), &mid).unwrap();
    game.capture_frames();
    let turn = host.seal().unwrap();
    let ticks = game.advance(turn.clone()).unwrap();
    tape.record(&turn, &ticks).unwrap();
    assert_eq!(game.frame(0).tick(), 16);
    assert_eq!(game.frame(0).shots(), &[(from, contact)]);
    for i in 0..TICKS_PER_TURN {
        assert!(game.frame(i).unit(target).is_none());
        assert!(game.frame_finished(i));
    }
    check_draw(&game);

    let recording = tape.finish().unwrap();
    let saved = game.save();
    verify(&recording, &mid, &saved);
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let dir = PathBuf::from(dir);
        fs::write(dir.join("island.rec"), &recording).unwrap();
        fs::write(dir.join("island-mid.save"), &mid).unwrap();
        fs::write(dir.join("island.save"), &saved).unwrap();
    }
    if let Some(paths) = native::native_outputs() {
        let [source, checkpoint, reference] = native::roles(&paths);
        let input = fs::read(source.join("island.rec")).unwrap();
        let resume = fs::read(checkpoint.join("island-mid.save")).unwrap();
        let expected = fs::read(reference.join("island.save")).unwrap();
        assert_eq!(input, recording);
        assert_eq!(resume, mid);
        assert_eq!(expected, saved);
        verify(&input, &resume, &expected);
    }
}
