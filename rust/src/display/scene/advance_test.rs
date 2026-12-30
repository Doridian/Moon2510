use super::{Advance, Command, Player, Pos, World};
use crate::display::{App, tests::client};
use moon2510::{
    land::Land,
    session::{Session, TICKS_PER_TURN},
    turns::Host,
};

#[test]
fn advance_warning_is_for_one_armed_vehicle_and_ignores_occupants() -> crate::Result<()> {
    let mut world = World::new(Land::arena(), 12);
    let player = Player(0);
    let start = Pos { x: 2, y: 4 };
    let occupied = Pos { x: 4, y: 4 };
    let lake = Pos { x: 11, y: 4 };
    let unit = world.spawn(player, start)?;
    let other = world.spawn(player, occupied)?;
    world.spawn(Player(1), Pos { x: 27, y: 4 })?;
    assert!(world.can_attack_move(unit) && world.can_attack_move(other));
    assert!(!world.standable(lake));
    let mut state = client().state.unwrap();
    state.game = Session::new(world, 2)?;
    let mut app = App::new(state);
    let state = app.state.as_ref().unwrap();
    let before = state.game.save();
    app.selected = [unit].into();
    assert!(app.blocked_advance(state, lake).is_none());
    for mode in [Advance::AttackMove, Advance::Patrol] {
        app.advance = Some(mode);
        assert!(app.blocked_advance(state, lake).is_some());
        assert!(app.blocked_advance(state, occupied).is_none());
        assert_eq!(
            app.blocked_advance(state, start).is_some(),
            mode == Advance::Patrol
        );
        // Groups can use a formation around an inaccessible target.
        app.selected.insert(other);
        assert!(app.blocked_advance(state, lake).is_none());
        app.selected.remove(&other);
    }
    assert_eq!(state.game.save(), before);
    Ok(())
}

#[test]
fn advance_waits_for_displayed_sight_and_patrol_origin() -> crate::Result<()> {
    // A high point in the next vision cell blocks the last visible tile.
    const AREA: usize = 32 * 16;
    const PEAK: usize = 32 + 2 * (4 * 32 + 12);
    let mut bytes = vec![0; 32 + 7 * AREA + 4];
    bytes[0] = 32;
    bytes[4] = 16;
    bytes[PEAK..PEAK + 2].copy_from_slice(&180u16.to_le_bytes());
    let mut world = World::new(Land::parse(&bytes, None)?, 12);
    let player = Player(0);
    let unit = world.spawn(player, Pos { x: 1, y: 4 })?;
    world.spawn(Player(1), Pos { x: 29, y: 4 })?;
    let to = Pos { x: 6, y: 4 };
    world.issue(player, Command::Move { unit, to })?;
    let mut state = client().state.unwrap();
    state.game = Session::new(world, 2)?.with_fog()?;
    let mut app = App::new(state);
    let game = &mut app.state.as_mut().unwrap().game;
    game.advance(Host::new(2)?.seal()?)?;
    let state = app.state.as_ref().unwrap();
    app.selected = [unit].into();
    app.advance = Some(Advance::Patrol);
    app.frame_index = 0;
    let shown = app.visible_world(state);
    let edge = Pos { x: 11, y: 4 };
    let peak = Pos { x: 12, y: 4 };
    assert!(!shown.standable(edge) && !shown.standable(peak));
    assert!(shown.explored(player, edge) && !shown.explored(player, peak));
    assert!(app.blocked_advance(state, edge).is_none());
    assert!(app.blocked_advance(state, peak).is_none());
    let previous = shown.unit(unit).unwrap().pos();
    assert_ne!(previous, to);
    assert_eq!(state.game.world().unit(unit).unwrap().pos(), to);
    assert!(app.blocked_advance(state, previous).is_none());
    assert!(app.blocked_advance(state, to).is_none());
    app.frame_index = TICKS_PER_TURN;
    assert!(app.blocked_advance(state, to).is_some());
    assert!(app.blocked_advance(state, previous).is_none());
    assert!(app.blocked_advance(state, edge).is_some());
    assert!(app.blocked_advance(state, peak).is_some());
    Ok(())
}
