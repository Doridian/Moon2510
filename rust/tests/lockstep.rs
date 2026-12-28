use moon2510::land::Land;
use moon2510::replay::{self, Recorder};
use moon2510::session::{Session, TICKS_PER_TURN, checksum};
use moon2510::turns::{Host, MachineId, OrderNo, OrderSource, Turn, TurnNo};
use moon2510::world::{Command, Player, Pos, World};

fn flat() -> Land {
    Land::flat(16, 16).unwrap()
}

fn battle() -> (Session, Vec<Turn<Command>>) {
    let mut world = World::new(flat(), 2510);
    let left = world.spawn(Player(0), Pos { x: 1, y: 2 }).unwrap();
    let right = world.spawn(Player(1), Pos { x: 14, y: 12 }).unwrap();
    let mut host = Host::new(2).unwrap();
    let mut a = OrderSource::new(MachineId(0), OrderNo(0)).unwrap();
    let mut b = OrderSource::new(MachineId(1), OrderNo(0)).unwrap();
    host.submit(
        b.issue(Command::Move {
            unit: right,
            to: Pos { x: 14, y: 6 },
        })
        .unwrap(),
    )
    .unwrap();
    host.submit(
        a.issue(Command::Attack {
            unit: left,
            target: right,
        })
        .unwrap(),
    )
    .unwrap();
    let mut turns = vec![host.seal().unwrap()];
    // A late stop sent by the other machine cannot cancel the attack.
    host.submit(b.issue(Command::Stop { unit: left }).unwrap())
        .unwrap();
    for _ in 0..9 {
        turns.push(host.seal().unwrap());
    }
    (Session::new(world, 2).unwrap(), turns)
}

#[test]
fn presentation_frames_match_every_tick_across_resume() {
    let (mut game, turns) = battle();
    let mut visible = Session::restore(flat(), &game.save()).unwrap();
    for turn in turns {
        if turn.number == TurnNo(4) {
            visible = Session::restore(flat(), &visible.save()).unwrap();
        }
        visible.capture_frames();
        let ticks = game.advance(turn.clone()).unwrap();
        assert_eq!(visible.advance(turn).unwrap(), ticks);
        for (i, tick) in ticks.iter().enumerate() {
            let frame = visible.frame(i);
            assert_eq!(frame.tick(), tick.number);
            assert_eq!(checksum(&frame.snapshot()), tick.world);
        }
        assert_eq!(visible.save(), game.save());
    }
}

#[test]
fn tutorial_waits_for_goal_event_after_resume_and_during_replay() {
    let mut world = World::new(flat(), 12);
    let target = world.spawn(Player(0), Pos { x: 8, y: 7 }).unwrap();
    let unit = world.spawn(Player(1), Pos { x: 7, y: 7 }).unwrap();
    let mut game = Session::new(world, 2)
        .unwrap()
        .with_ed_tutorial(&[1, 2])
        .unwrap();
    assert_eq!(game.world().credits(Player(0)), 0);
    assert_eq!(game.world().credits(Player(1)), 20_000);
    let mut host = Host::new(2).unwrap();
    let mut source = OrderSource::new(MachineId(1), OrderNo(0)).unwrap();
    host.submit(source.issue(Command::Attack { unit, target }).unwrap())
        .unwrap();
    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    let mut trace = Vec::new();
    for turn in 0..20 {
        if turn == 19 {
            assert!(game.world().finished());
            assert!(!game.finished());
            let save = game.save();
            game = Session::restore(flat(), &save).unwrap();
            game.capture_frames();
        }
        let orders = host.seal().unwrap();
        let ticks = game.advance(orders.clone()).unwrap();
        tape.record(&orders, &ticks).unwrap();
        trace.extend(ticks);
    }
    assert!(!game.frame_finished(3));
    assert!(game.frame_finished(4));
    assert!(game.objective().complete());
    let save = game.save();
    assert!(game.advance(host.seal().unwrap()).is_err());
    assert_eq!(game.save(), save);
    assert!(Session::restore(flat(), &save).unwrap().finished());
    let mut actual = Vec::new();
    let replay = replay::play(flat(), tape.finish().unwrap().as_slice(), |tick| {
        actual.push(tick)
    })
    .unwrap();
    assert_eq!(trace, actual);
    assert_eq!(replay.save(), save);
}

#[test]
fn restore_at_every_boundary() {
    let (mut game, turns) = battle();
    let mut peers = Vec::new();
    for turn in turns {
        let save = game.save();
        let restored = Session::restore(flat(), &save).unwrap();
        assert_eq!(restored.save(), save);
        peers.push(restored);
        let ticks = game.advance(turn.clone()).unwrap();
        for peer in &mut peers {
            assert_eq!(peer.advance(turn.clone()).unwrap(), ticks);
            assert_eq!(peer.save(), game.save());
        }
    }
    assert_eq!(game.world().winner(), Some(Player(0)));
}

#[test]
fn damaged_inputs_do_not_commit() {
    let (mut game, turns) = battle();
    let save = game.save();
    assert!(Session::restore(Land::flat(16, 32).unwrap(), &save).is_err());
    for n in 0..save.len() {
        assert!(Session::restore(flat(), &save[..n]).is_err());
    }
    for offset in [4, 6, 10, 18, 22] {
        let mut edited = save[..save.len() - 8].to_vec();
        edited[offset] ^= 1;
        edited.extend(checksum(&edited).to_le_bytes());
        assert!(Session::restore(flat(), &edited).is_err());
    }
    assert!(game.advance(turns[1].clone()).is_err());
    let mut gap = turns[0].clone();
    gap.orders[0].key.sequence = OrderNo(1);
    assert!(game.advance(gap).is_err());
    assert_eq!(game.save(), save);
    game.advance(turns[0].clone()).unwrap();
    assert_eq!(game.next_turn(), TurnNo(1));
}

#[test]
fn replay_reports_the_exact_tick_and_component() {
    let (mut game, turns) = battle();
    let mut recording = Recorder::start(Vec::new(), &game).unwrap();
    let mut expected = Vec::new();
    for turn in turns {
        let ticks = game.advance(turn.clone()).unwrap();
        recording.record(&turn, &ticks).unwrap();
        expected.extend(ticks);
    }
    let mut bytes = recording.finish().unwrap();
    let mut actual = Vec::new();
    let replayed = replay::play(flat(), bytes.as_slice(), |tick| actual.push(tick)).unwrap();
    assert_eq!(actual, expected);
    assert_eq!(replayed.save(), game.save());
    assert!(replay::play(flat(), &bytes[..bytes.len() - 4], |_| {}).is_err());
    let index = bytes.len() - 4 - 16 * TICKS_PER_TURN;
    bytes[index] ^= 1;
    let err = replay::play(flat(), bytes.as_slice(), |_| {})
        .err()
        .unwrap();
    assert!(err.to_string().contains("tick 46 world diverged"), "{err}");
}

#[test]
fn distinct_stale_commands_are_visible_even_when_worlds_match() {
    let (mut left, turns) = battle();
    let mut right = Session::restore(flat(), &left.save()).unwrap();
    let mut first = turns[0].clone();
    let mut second = first.clone();
    first.orders[0].command = Command::Stop {
        unit: moon2510::world::UnitId::new(99).unwrap(),
    };
    second.orders[0].command = Command::Stop {
        unit: moon2510::world::UnitId::new(100).unwrap(),
    };
    let a = left.advance(first).unwrap();
    let b = right.advance(second).unwrap();
    assert_eq!(left.save(), right.save());
    assert_ne!(a[0].orders, b[0].orders);
}

#[test]
fn a_bad_replay_frame_is_terminal_and_keeps_the_verified_prefix() {
    let (mut game, turns) = battle();
    let mut writer = Recorder::start(Vec::new(), &game).unwrap();
    for turn in &turns[..2] {
        let ticks = game.advance(turn.clone()).unwrap();
        writer.record(turn, &ticks).unwrap();
    }
    let mut bytes = writer.finish().unwrap();
    // Damage just the final orders hash. The next four bytes are a
    // perfectly valid terminator that a retry could otherwise accept.
    let at = bytes.len() - 5;
    bytes[at] ^= 0xff;
    let (mut state, mut replay) = replay::Replay::open(flat(), bytes.as_slice()).unwrap();
    replay.advance(&mut state).unwrap().unwrap();
    let before = state.save();
    let err = replay.advance(&mut state).unwrap_err();
    assert!(err.to_string().contains("tick 10 orders diverged"));
    assert!(replay.advance(&mut state).is_err());
    assert_eq!(state.save(), before);
}
