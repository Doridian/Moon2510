//! ED timer 1 polls exploration and elimination independently, before movement.
use moon2510::land::Land;
use moon2510::objective::Objective;
use moon2510::replay::{self, Recorder};
use moon2510::session::Session;
use moon2510::turns::{Host, MachineId, OrderNo, OrderSource};
use moon2510::world::{Command, Player, Pos, UnitId, World};

const HUMAN: Player = Player(1);
const HOME: Pos = Pos { x: 3, y: 4 };
const START: Pos = Pos { x: 16, y: 4 };

fn land() -> Land {
    Land::flat(32, 16).unwrap()
}

fn setup(start: Pos, fog: bool) -> (Session, UnitId, UnitId) {
    let mut world = World::new(land(), 7);
    let target = world.spawn(Player(0), Pos { x: 4, y: 5 }).unwrap();
    let unit = world.spawn(HUMAN, HOME).unwrap();
    if fog {
        world.enable_fog().unwrap();
    }
    let game = Session::new(world, 2)
        .unwrap()
        .with_ed_scout(&[1, 2], start)
        .unwrap();
    (game, unit, target)
}

#[test]
fn last_tick_discovery_is_remembered_until_the_next_poll_even_after_retreat() {
    for fog in [false, true] {
        let (mut game, unit, target) = setup(START, fog);
        let mut host = Host::new(2).unwrap();
        let mut source = OrderSource::new(MachineId(1), OrderNo(0)).unwrap();
        let mut tape = Recorder::start(Vec::new(), &game).unwrap();
        let mut trace = Vec::new();
        assert!(game.objective().is_scout());
        assert_eq!(game.objective().scout_target(), Some(START));
        assert!(!game.world().explored(HUMAN, START));
        for _ in 0..60 {
            let command = match game.world().tick() {
                // Five steps put the start cell exactly two cells away.
                95 => {
                    assert!(!game.world().explored(HUMAN, START));
                    Some(Command::Move {
                        unit,
                        to: Pos { x: 8, y: 4 },
                    })
                }
                100 => {
                    assert!(game.world().explored(HUMAN, START));
                    assert!(!game.objective().found_base());
                    Some(Command::Move { unit, to: HOME })
                }
                105 => {
                    assert_eq!(game.world().visible(HUMAN, START), !fog);
                    game = Session::restore(land(), &game.save()).unwrap();
                    assert!(game.world().explored(HUMAN, START));
                    assert_eq!(game.objective().scout_target(), Some(START));
                    None
                }
                200 => {
                    assert!(game.objective().found_base());
                    assert_eq!(game.objective().scout_target(), None);
                    assert!(!game.finished());
                    Some(Command::Attack { unit, target })
                }
                _ => None,
            };
            if let Some(command) = command {
                host.submit(source.issue(command).unwrap()).unwrap();
            }
            let turn = host.seal().unwrap();
            let ticks = game.advance(turn.clone()).unwrap();
            tape.record(&turn, &ticks).unwrap();
            trace.extend(ticks);
            assert_eq!(game.objective().found_base(), game.world().tick() >= 200);
        }
        assert!(game.objective().complete());
        let mut replayed = Vec::new();
        let playback = replay::play(land(), &tape.finish().unwrap()[..], |tick| {
            replayed.push(tick)
        })
        .unwrap();
        assert_eq!(replayed, trace);
        assert_eq!(playback.save(), game.save());
    }
}

#[test]
fn elimination_works_with_or_without_discovery_on_the_same_poll() {
    for (start, found) in [(HOME, true), (START, false)] {
        let (mut game, unit, target) = setup(start, false);
        let mut host = Host::new(2).unwrap();
        let mut source = OrderSource::new(MachineId(1), OrderNo(0)).unwrap();
        host.submit(source.issue(Command::Attack { unit, target }).unwrap())
            .unwrap();
        for _ in 0..20 {
            assert!(!game.objective().found_base());
            game.advance(host.seal().unwrap()).unwrap();
        }
        let restored = Session::restore(land(), &game.save()).unwrap();
        assert!(restored.finished() && restored.objective().complete());
        assert_eq!(restored.objective().found_base(), found);
        let mut forged = restored.objective().encode();
        forged[1] ^= 1;
        assert!(Objective::decode(&forged, restored.world()).is_err());
    }
}

#[test]
fn reject_invalid_scout_state() {
    let (game, _, _) = setup(START, false);
    let w = game.world();
    assert!(Objective::ed_scout(&[2, 1], w, START).is_err());
    let mut bytes = game.objective().encode();
    assert!(Objective::decode(&bytes[..bytes.len() - 1], w).is_err());
    for (i, bad) in [(1, 1), (1, 2), (1, 4), (2, 255), (4, 255)] {
        let mut invalid = bytes.clone();
        invalid[i] = bad;
        assert!(Objective::decode(&invalid, w).is_err());
    }
    bytes.push(0);
    assert!(Objective::decode(&bytes, w).is_err());
}
