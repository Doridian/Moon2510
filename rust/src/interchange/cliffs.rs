//! Imported dry cells affect placement, movement orders and pathfinding.
use crate::{
    land::Land,
    session::Session,
    turns::Host,
    world::{Command, Error, Player, Pos, World},
};

fn at(x: u16, y: u16) -> Pos {
    Pos { x, y }
}

pub(super) fn level(rise: u16, kind: u8) -> Land {
    // Loose v4 grid. A single high point at (8, 6) touches four cells.
    const AREA: usize = 16 * 16;
    const PEAK: usize = 32 + 2 * (6 * 16 + 8);
    let mut bytes = vec![0; 32 + 7 * AREA + 4];
    bytes[0] = 16;
    bytes[4] = 16;
    bytes[PEAK..PEAK + 2].copy_from_slice(&rise.to_le_bytes());
    bytes[32 + 3 * AREA..32 + 4 * AREA].fill(kind);
    Land::parse(&bytes, None).unwrap()
}

#[test]
fn dry_cliffs_reject_placement_at_the_first_blocked_rise_or_on_solid_rock() {
    for (rise, kind, open) in [(0, 3, true), (179, 3, true), (180, 3, false), (0, 1, false)] {
        let mut world = World::new(level(rise, kind), 12);
        for cell in [at(7, 5), at(8, 5), at(7, 6), at(8, 6)] {
            assert_eq!(world.standable(cell), open, "{rise} {kind} {cell:?}");
        }
        let spawn = world.spawn(Player(0), at(7, 5));
        if open {
            spawn.unwrap();
        } else {
            assert_eq!(spawn, Err(Error::Blocked));
        }
    }
}

#[test]
fn timed_movement_interchange_cliffs() {
    let mut world = World::new(level(180, 3), 12);
    let unit = world.spawn(Player(0), at(2, 5)).unwrap();
    world.spawn(Player(1), at(13, 12)).unwrap();
    let goal = at(9, 5);
    let order = |to| Command::Move { unit, to };
    world.issue(Player(0), order(goal)).unwrap();
    // An invalid replacement leaves the original destination in force.
    assert_eq!(world.issue(Player(0), order(at(8, 5))), Err(Error::Blocked));
    let mut game = Session::new(world, 2).unwrap();
    let replayed = super::mission(game.fork(), "cliffs", 5);
    assert_eq!(replayed.world().unit(unit).unwrap().pos(), goal);
    let mut host = Host::new(2).unwrap();
    game.advance(host.seal().unwrap()).unwrap();
    assert_eq!(game.world().unit(unit).unwrap().pos(), at(7, 4));

    let mut resumed = Session::restore(level(180, 3), &game.save()).unwrap();
    resumed.capture_frames();
    let turn = host.seal().unwrap();
    let expected = game.advance(turn.clone()).unwrap();
    assert_eq!(resumed.advance(turn).unwrap(), expected);
    // Jumping from (8, 4) to the goal would cross the blocked (8, 5).
    for (tick, pos) in [at(8, 4), at(9, 4), goal].into_iter().enumerate() {
        assert_eq!(resumed.frame(tick).unit(unit).unwrap().pos(), pos);
    }
    assert_eq!(resumed.save(), game.save());
}

#[test]
fn a_raw_campaign_roster_cannot_disable_cliffs_in_a_skirmish_save() {
    let land = level(180, 3);
    let mut regular = World::new(land.clone(), 12);
    let mut scripted = World::for_script(land.clone(), 12);
    for w in [&mut regular, &mut scripted] {
        w.spawn(Player(0), at(2, 5)).unwrap();
        w.spawn(Player(1), at(13, 12)).unwrap();
    }
    let mut save = Session::new(regular, 2).unwrap().save();
    let raw = scripted.snapshot();
    let offset = save.len() - raw.len();
    assert!(Session::restore(land.clone(), &save).is_ok());
    assert!(World::restore(land.clone(), &raw).is_ok());
    save[offset..].copy_from_slice(&raw);
    assert!(Session::restore(land, &save).is_err());
}
