//! Selection follows the interpolated symbol. Forced movement still uses
//! the terrain beneath it, and presentation never changes a confirmed turn.
use super::tests::client;
use super::*;
use moon2510::world::Pos;

const SIZE: PhysicalSize<u32> = PhysicalSize::new(2400, 1480);

struct Points {
    sprite: [f32; 2],
    previous: [f32; 2],
    current: [f32; 2],
}

fn points(app: &App, id: UnitId, from: Pos) -> Points {
    let state = app.state.as_ref().unwrap();
    let w = app.visible_world(state);
    let unit = w.unit(id).unwrap();
    assert_ne!(from, unit.pos());
    assert!(w.unit_at(from).is_none());
    let c = Canvas::new(SIZE.width, SIZE.height);
    let view = app.board_view(&c, w);
    let stacks = view.stacks(w, state.player);
    let sprite = view.placement(unit, &stacks).0;
    let previous = view.center(from);
    let current = view.center(unit.pos());
    // The unit has crossed a tile boundary in the simulation. At 20%
    // the symbol is still over the old tile, away from either center.
    assert_eq!(view.pick(&c, w, sprite), Some(from));
    for i in 0..2 {
        let expected = previous[i] + (current[i] - previous[i]) * 0.2;
        assert!((sprite[i] - expected).abs() < 0.001);
    }
    let physical = |p: [f32; 2]| p.map(|v| v * c.scale);
    Points {
        sprite: physical(sprite),
        previous: physical(previous),
        current: physical(current),
    }
}

fn drag(app: &mut App, center: [f32; 2]) -> Result<()> {
    // Six logical pixels across, large enough to count as a drag but
    // narrow enough to exclude the center of the previous tile.
    app.cursor = center.map(|p| p + 6.);
    app.select_button(SIZE, ElementState::Pressed)?;
    app.cursor = center.map(|p| p - 6.);
    assert!(
        app.selection_box(&Canvas::new(SIZE.width, SIZE.height))
            .is_some()
    );
    app.select_button(SIZE, ElementState::Released)
}

#[test]
fn click_and_box_select_the_drawn_vehicle_once_per_presented_step() -> Result<()> {
    let mut app = client();
    let unit = app.single().unwrap();
    let mut from = app
        .state
        .as_ref()
        .unwrap()
        .game
        .world()
        .unit(unit)
        .unwrap()
        .pos();
    app.queue(&[Command::Move {
        unit,
        to: Pos {
            x: from.x + 6,
            ..from
        },
    }])?;
    app.submit()?;
    let confirmed = app.state.as_ref().unwrap().game.save();
    for index in 0..2 {
        if index != 0 {
            app.show_frame(index);
        }
        app.phase = 0.2;
        let at = points(&app, unit, from);
        app.selected.clear();
        app.cursor = at.sprite;
        app.click(SIZE, MouseButton::Left)?;
        assert_eq!(app.single(), Some(unit));
        app.cursor = at.current;
        app.click(SIZE, MouseButton::Left)?;
        assert!(app.selected.is_empty());
        drag(&mut app, at.sprite)?;
        assert_eq!(app.single(), Some(unit));
        drag(&mut app, at.current)?;
        assert!(app.selected.is_empty());
        drag(&mut app, at.previous)?;
        assert!(app.selected.is_empty());

        app.phase = 1.;
        app.cursor = at.current;
        app.click(SIZE, MouseButton::Left)?;
        assert_eq!(app.single(), Some(unit));
        app.cursor = at.previous;
        app.click(SIZE, MouseButton::Left)?;
        assert!(app.selected.is_empty());
        let state = app.state.as_ref().unwrap();
        assert_eq!(state.game.save(), confirmed);
        assert!(app.inputs.is_empty());
        from = app.visible_world(state).unit(unit).unwrap().pos();
    }
    Ok(())
}

#[test]
fn right_click_tracks_the_enemy_but_shift_targets_the_underlying_tile() -> Result<()> {
    let mut app = client();
    let unit = app.single().unwrap();
    let state = app.state.as_ref().unwrap();
    let enemy = state
        .game
        .world()
        .units()
        .find(|u| u.player() != state.player && u.building().is_none())
        .unwrap();
    let target = enemy.id();
    let from = enemy.pos();
    app.submit()?;
    let state = app.state.as_ref().unwrap();
    let confirmed = state.game.save();
    let to = app.visible_world(state).unit(target).unwrap().pos();
    app.phase = 0.2;
    let at = points(&app, target, from);
    app.cursor = at.sprite;
    app.click(SIZE, MouseButton::Right)?;
    assert_eq!(app.inputs, [Command::Attack { unit, target }]);
    app.key(KeyCode::Backspace)?;

    app.cursor = at.current;
    app.click(SIZE, MouseButton::Right)?;
    assert_eq!(app.inputs, [Command::Move { unit, to }]);
    app.key(KeyCode::Backspace)?;

    app.cursor = at.sprite;
    app.shift = true;
    app.click(SIZE, MouseButton::Right)?;
    assert_eq!(app.inputs, [Command::Move { unit, to: from }]);
    assert_eq!(app.state.as_ref().unwrap().game.save(), confirmed);
    Ok(())
}

#[test]
fn samples_settle_before_the_network_barrier_without_advancing_the_turn() -> Result<()> {
    let mut app = client();
    let unit = app.single().unwrap();
    let from = app
        .state
        .as_ref()
        .unwrap()
        .game
        .world()
        .unit(unit)
        .unwrap()
        .pos();
    app.queue(&[Command::Move {
        unit,
        to: Pos {
            x: from.x + 6,
            ..from
        },
    }])?;
    app.submit()?;
    let tick = app.next;
    let frame = app.frame_time();
    let saved = app.state.as_ref().unwrap().game.save();
    let (start, first) = app.motion_sample(tick - frame);
    let (middle, last) = app.motion_sample(first);
    assert_eq!((start, middle), (1. / 3., 2. / 3.));
    assert!(tick - frame < first && first < last && last < tick);
    assert_eq!(app.motion_sample(last), (1., tick));
    assert_eq!(app.motion_sample(tick + frame), (1., tick));
    app.present(last)?;
    assert_eq!(app.frame_index, 0);
    assert_eq!(app.next, tick);
    assert_eq!(app.state.as_ref().unwrap().game.save(), saved);
    app.set_speed(Speed::Fast);
    assert_eq!(
        app.motion_sample(app.next - app.frame_time()),
        (1., app.next)
    );
    app.set_speed(Speed::Normal);
    assert_eq!(app.motion_sample(app.next - frame), (1., app.next));
    for index in 1..=TICKS_PER_TURN {
        app.show_frame(index);
    }
    assert_eq!(app.motion_sample(app.next - frame), (1., app.next));
    Ok(())
}
