//! Restore an attack-move during a firefight, then defend the destination.
use moon2510::land::Land;
use moon2510::replay::{self, Recorder, Replay};
use moon2510::session::{Session, TICKS_PER_TURN};
use moon2510::turns::{Host, MachineId, OrderSource};
use moon2510::world::{Command, Player, Pos, World};
use std::fs;
use std::path::PathBuf;

#[path = "support/native.rs"]
mod native;

const MID_TURNS: usize = 3;

fn pos(x: u16, y: u16) -> Pos {
    Pos { x, y }
}

fn turn(game: &mut Session, tape: &mut Recorder<Vec<u8>>, input: Option<(Player, Command)>) {
    let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
    if let Some((player, command)) = input {
        let next = game.next_sequences()[usize::from(player.0)];
        let mut source = OrderSource::new(MachineId(player.0), next).unwrap();
        assert!(host.submit(source.issue(command).unwrap()).unwrap());
    }
    let turn = host.seal().unwrap();
    let ticks = game.advance(turn.clone()).unwrap();
    tape.record(&turn, &ticks).unwrap();
}

fn verify(recording: &[u8], mid: &[u8], expected: &[u8]) {
    let uninterrupted = replay::play(Land::arena(), recording, |_| {}).unwrap();
    assert_eq!(uninterrupted.save(), expected);
    let (mut game, mut replay) = Replay::open(Land::arena(), recording).unwrap();
    for _ in 0..MID_TURNS {
        assert!(replay.advance(&mut game).unwrap().is_some());
    }
    assert_eq!(game.save(), mid);
    let mut resumed = Session::restore(Land::arena(), mid).unwrap();
    while replay.advance(&mut resumed).unwrap().is_some() {}
    assert_eq!(resumed.save(), expected);
}

#[test]
fn interchange_advance_resumes_after_combat_and_guards_the_destination() {
    let mut w = World::new(Land::arena(), 12);
    let owner = Player(0);
    let enemy = Player(2);
    let ally = w.spawn(Player(1), pos(3, 1)).unwrap();
    let unit = w.spawn(owner, pos(1, 0)).unwrap();
    let contact = w.spawn(enemy, pos(13, 1)).unwrap();
    let reserve = w.spawn(enemy, pos(31, 0)).unwrap();
    let mut game = Session::new(w, 3)
        .unwrap()
        .with_teams(&[0, 0, 1])
        .unwrap()
        .with_fog()
        .unwrap();
    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    let to = pos(18, 0);
    let order = Command::AttackMove { unit, to };
    assert!(!game.world().visible(owner, pos(13, 1)));

    // The nearby ally is in range from the outset. The first hostile
    // becomes visible across the dry northern lane before it is in range.
    turn(&mut game, &mut tape, Some((owner, order)));
    let w = game.world();
    assert_eq!(w.unit(unit).unwrap().pos(), pos(6, 0));
    assert!(w.visible(owner, pos(13, 1)));
    assert_eq!(w.unit(ally).unwrap().hp(), 100);
    assert_eq!(w.unit(contact).unwrap().hp(), 100);
    for _ in 1..MID_TURNS {
        turn(&mut game, &mut tape, None);
    }
    let w = game.world();
    let halt = w.unit(unit).unwrap().pos();
    assert_eq!(halt, pos(10, 0));
    assert!(w.unit(contact).unwrap().hp() < 100);
    assert!(w.unit(unit).unwrap().reload_ticks() > 0);
    assert_eq!(w.unit(unit).unwrap().command(), Some(order));
    let mid = game.save();

    game = Session::restore(Land::arena(), &mid).unwrap();
    game.capture_frames();
    for _ in 0..9 {
        turn(&mut game, &mut tape, None);
        for i in 0..TICKS_PER_TURN {
            let frame = game.frame(i);
            if frame.unit(contact).is_some() {
                assert_eq!(frame.unit(unit).unwrap().pos(), halt);
            }
        }
    }
    let w = game.world();
    assert!(w.unit(contact).is_none());
    assert_eq!(w.unit(unit).unwrap().pos(), to);
    assert_eq!(w.unit(unit).unwrap().command(), Some(order));
    assert_eq!(w.unit(ally).unwrap().hp(), 100);
    assert!(!w.visible(owner, pos(31, 0)));
    assert!(!w.finished());

    // No new input from the advancing slot. A later enemy walks into
    // range of the guard, which must fire without leaving the goal.
    let approach = Command::Move {
        unit: reserve,
        to: pos(20, 0),
    };
    for i in 0..3 {
        turn(&mut game, &mut tape, (i == 0).then_some((enemy, approach)));
        for j in 0..TICKS_PER_TURN {
            assert_eq!(game.frame(j).unit(unit).unwrap().pos(), to);
        }
    }
    let w = game.world();
    let hp = w.unit(reserve).unwrap().hp();
    assert!(hp < 100);
    assert_eq!(w.unit(reserve).unwrap().pos(), pos(20, 0));
    assert!(!w.finished());

    let recording = tape.finish().unwrap();
    let saved = game.save();
    verify(&recording, &mid, &saved);
    let mut released = Session::restore(Land::arena(), &saved)
        .unwrap()
        .world()
        .clone();
    let mut guarding = released.clone();
    released.issue(owner, Command::Stop { unit }).unwrap();
    for _ in 0..=w.unit(unit).unwrap().fire_delay() {
        released.step().unwrap();
        guarding.step().unwrap();
    }
    assert_eq!(released.unit(reserve).unwrap().hp(), hp);
    assert!(guarding.unit(reserve).unwrap().hp() < hp);

    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let dir = PathBuf::from(dir);
        fs::write(dir.join("advance.rec"), &recording).unwrap();
        fs::write(dir.join("advance-mid.save"), &mid).unwrap();
        fs::write(dir.join("advance.save"), &saved).unwrap();
    }
    if let Some(paths) = native::native_outputs() {
        let [source, checkpoint, reference] = native::roles(&paths);
        let input = fs::read(source.join("advance.rec")).unwrap();
        let resume = fs::read(checkpoint.join("advance-mid.save")).unwrap();
        let expected = fs::read(reference.join("advance.save")).unwrap();
        assert_eq!(input, recording);
        assert_eq!(resume, mid);
        assert_eq!(expected, saved);
        verify(&input, &resume, &expected);
    }
}
