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
fn diagonal_enemy_motion_cannot_turn_a_fogged_corner_click_into_an_attack() -> Result<()> {
    use moon2510::{
        land::Land,
        turns::{Host, MachineId, OrderNo, OrderSource},
        world::Player,
    };
    let viewer = Player(0);
    let from = Pos { x: 12, y: 7 };
    let to = Pos { x: 11, y: 8 };
    let corner = Pos { x: 12, y: 8 };
    for (start, end) in [(4, 3), (3, 4), (4, 4)] {
        let mut world = World::new(Land::flat(32, 16)?, 1);
        let unit = world.spawn(viewer, Pos { x: 4, y: 4 })?;
        let spotter = world.spawn(viewer, Pos { x: 8, y: start })?;
        let target = world.spawn(Player(1), from)?;
        let mut state = client().state.unwrap();
        state.game = crate::Session::new(world, 2)?.with_fog()?;
        assert_eq!(state.game.world().visible(viewer, corner), start == 4);
        let mut app = App::new(state);
        app.selected = [unit].into();
        let mut host = Host::new(2)?;
        let mut enemy = OrderSource::new(MachineId(1), OrderNo(0))?;
        host.submit(enemy.issue(Command::Move { unit: target, to })?)?;
        if start != end {
            let mut local = OrderSource::new(MachineId(0), OrderNo(0))?;
            host.submit(local.issue(Command::Move {
                unit: spotter,
                to: Pos { x: 8, y: end },
            })?)?;
        }
        app.state.as_mut().unwrap().game.advance(host.seal()?)?;
        app.show_frame(0);
        app.phase = 1. / 3.;
        let state = app.state.as_ref().unwrap();
        let w = app.visible_world(state);
        assert_eq!(w.unit(target).unwrap().pos(), to);
        assert!(w.visible(viewer, from) && w.visible(viewer, to));
        assert_eq!(w.visible(viewer, corner), end == 4);

        // At one third of the step, the moving symbol would overlap the
        // top-left of the empty corner. Its final position does not.
        let c = Canvas::new(SIZE.width, SIZE.height);
        let view = app.board_view(&c, w);
        let (_, size) = view.unit_symbol(w.unit(target).unwrap());
        let point = view.center(corner).map(|v| v - 0.4 * size);
        assert_eq!(view.pick(&c, w, point), Some(corner));
        app.cursor = point.map(|v| v * c.scale);
        app.click(SIZE, MouseButton::Right)?;
        let expected = if start == 4 && end == 4 {
            Command::Attack { unit, target }
        } else {
            Command::Move { unit, to: corner }
        };
        assert_eq!(app.inputs, [expected], "spotter y {start} -> {end}");
    }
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

#[test]
fn stationary_ships_keep_animating_rockets_inside_one_tile() -> Result<()> {
    use moon2510::turns::{Host, MachineId, OrderNo, OrderSource};
    use moon2510::world::{Command, Pos};
    let mut state = super::tests::client().state.unwrap();
    state.game = crate::terminal::ship_fixture()?;
    let mut app = super::App::new(state);
    app.camera.following = None;
    app.camera.focus = [16., 8.];
    app.camera.zoom = 2.35;
    let mut host = Host::new(2)?;
    let game = &app.state.as_ref().unwrap().game;
    let [left, right] = [12, 19].map(|x| game.world().unit_at(Pos { x, y: 7 }).unwrap().id());
    for (slot, unit, target) in [(0, left, right), (1, right, left)] {
        let mut source = OrderSource::new(MachineId(slot), OrderNo(0))?;
        host.submit(source.issue(Command::Attack { unit, target })?)?;
    }
    for _ in 0..6 {
        app.state.as_mut().unwrap().game.advance(host.seal()?)?;
        let confirmed = app.state.as_ref().unwrap().game.save();
        for index in 0..TICKS_PER_TURN {
            app.show_frame(index);
            let world = app.visible_world(app.state.as_ref().unwrap());
            assert_eq!(world.unit(left).unwrap().pos(), Pos { x: 12, y: 7 });
            assert_eq!(world.unit(right).unwrap().pos(), Pos { x: 19, y: 7 });
            if !world.projectile_segments().any(|s| {
                s.current.tile == s.previous.tile && s.current.fraction != s.previous.fraction
            }) {
                continue;
            }
            assert!(app.headings.moving());
            // The opposing gun only turns from the visible flight, since
            // enemy orders are unavailable to this player.
            assert!((app.headings.get(right).turret + std::f32::consts::FRAC_PI_2).abs() < 0.001);
            let [early, middle, end] = [0.3333, 0.6667, 1.].map(|phase| {
                app.phase = phase;
                let mut c = Canvas::new(1280, 768);
                app.frame(&mut c, app.state.as_ref().unwrap());
                c.vertices
                    .into_iter()
                    .map(|v| v.pos.map(f32::to_bits))
                    .collect::<Vec<_>>()
            });
            assert!(early != middle && middle != end);
            assert_eq!(app.state.as_ref().unwrap().game.save(), confirmed);
            return Ok(());
        }
    }
    panic!("no sub-tile flight between stationary ships")
}

// Reuse the native interchange recording, including its real in-flight
// checkpoint. The expected saves come from the headless test process.
#[test]
#[ignore = "generate guided_interchange in MOON_TEST_OUTPUT first"]
fn guided_recording_keeps_the_air_hit_above_the_ground_unit() -> Result<()> {
    check_guided("guided", true)?;
    check_guided("guidedkill", false)
}

fn check_guided(name: &str, survives: bool) -> Result<()> {
    use moon2510::{land::Land, replay::Replay};
    use std::{fs, path::PathBuf};

    let dir =
        PathBuf::from(std::env::var_os("MOON_TEST_OUTPUT").ok_or("missing interchange directory")?);
    let tape = fs::File::open(dir.join(format!("{name}.rec")))?;
    let (game, mut replay) = Replay::open(Land::flat(32, 32)?, tape)?;
    let mut state = client().state.unwrap();
    state.game = game;
    let mut app = App::new(state);
    app.camera.following = None;
    app.camera.focus = [9.5, 13.5];
    app.camera.zoom = 4.25;
    let mut launches = 0;
    let mut hits = 0;
    let mut burst_ticks = 0;
    let mut checked_mid = false;
    while replay
        .advance(&mut app.state.as_mut().unwrap().game)?
        .is_some()
    {
        for index in 0..TICKS_PER_TURN {
            app.show_frame(index);
            let state = app.state.as_ref().unwrap();
            let w = app.visible_world(state);
            launches += w.visible_departures(state.player, app.camera.layer).count();
            for hit in app.headings.impacts().iter().filter(|hit| hit.age == 0) {
                hits += 1;
                let tile = Pos { x: 12, y: 14 };
                assert_eq!(hit.tile, tile);
                let c = Canvas::new(1280, 768);
                let view = app.board_view(&c, w);
                let stacks = view.stacks(w, state.player);
                let plane = w.visible_aircraft_at(state.player, tile);
                let ground = w.visible_unit_at(state.player, tile).unwrap();
                let spark = view.impact_symbol(hit);
                assert_eq!(plane.is_some(), survives);
                assert_eq!((hit.offset, hit.scale), (-0.25, 0.5));
                if let Some(plane) = plane {
                    assert_eq!(spark, view.placement(plane, &stacks));
                    assert!(app.headings.bursts().is_empty());
                } else {
                    let [burst] = app.headings.bursts() else {
                        panic!("expected one airborne destruction")
                    };
                    assert_eq!(view.impact_symbol(burst), spark);
                    assert!(stacks.is_empty());
                    assert_eq!(burst.kind.survivor, Some(ground.id()));
                }
                let ([_, top], upper) = spark;
                let ([_, bottom], lower) = view.placement(ground, &stacks);
                assert!((bottom - top - (upper + lower) * 0.5).abs() < 0.001);
            }
            if !survives && hits == 1 {
                let c = Canvas::new(1280, 768);
                let view = app.board_view(&c, w);
                let tile = Pos { x: 12, y: 14 };
                let tank = w.visible_unit_at(state.player, tile).unwrap();
                let placement = view.placement(tank, &view.stacks(w, state.player));
                if let [burst] = app.headings.bursts() {
                    assert_eq!(burst.age, burst_ticks);
                    burst_ticks += 1;
                    let ([_, y], size) = view.impact_symbol(burst);
                    assert_eq!(placement.1, size);
                    assert!((placement.0[1] - y - size).abs() < 0.001);
                } else {
                    assert_eq!(placement, view.unit_symbol(tank));
                }
            }
            for phase in [1. / 3., 2. / 3., 1.] {
                app.phase = phase;
                app.frame(&mut Canvas::new(1280, 768), state);
            }
        }
        let confirmed = &app.state.as_ref().unwrap().game;
        if confirmed.world().tick() == 35 {
            assert!(confirmed.save() == fs::read(dir.join(format!("{name}-mid.save")))?);
            checked_mid = true;
        }
    }
    assert!(checked_mid);
    assert_eq!((launches, hits), (1, 1));
    assert_eq!(burst_ticks, if survives { 0 } else { 10 });
    assert!(app.state.as_ref().unwrap().game.save() == fs::read(dir.join(format!("{name}.save")))?);
    Ok(())
}

#[test]
fn a_visible_tank_tracer_starts_at_the_rotated_barrel() -> Result<()> {
    use moon2510::land::Land;
    use moon2510::turns::{Host, MachineId, OrderNo, OrderSource};
    use moon2510::world::Player;
    let mut state = client().state.unwrap();
    let mut w = World::new(Land::flat(32, 16)?, 17);
    let from = Pos { x: 15, y: 9 };
    let to = Pos { x: 17, y: 7 };
    let unit = w.spawn(Player(0), from)?;
    let target = w.spawn(Player(1), to)?;
    state.game = crate::Session::new(w, 2)?;
    let mut app = App::new(state);
    let mut host = Host::new(2)?;
    let mut source = OrderSource::new(MachineId(0), OrderNo(0))?;
    host.submit(source.issue(Command::Attack { unit, target })?)?;
    for _ in 0..4 {
        app.state.as_mut().unwrap().game.advance(host.seal()?)?;
        for index in 0..TICKS_PER_TURN {
            app.show_frame(index);
            let state = app.state.as_ref().unwrap();
            let w = app.visible_world(state);
            if w.shots_on(app.camera.layer).is_empty() {
                continue;
            }
            assert_eq!(w.shots_on(app.camera.layer), &[(from, to)]);
            for phase in [1. / 3., 2. / 3., 1.] {
                app.phase = phase;
                assert_eq!(
                    app.headings.sample(unit, phase).turret,
                    app.headings.get(unit).turret
                );
                for zoom in [0.5, 2.] {
                    app.camera.zoom = zoom;
                    let mut canvas = Canvas::new(1280, 768);
                    app.frame(&mut canvas, state);
                    let view = app.board_view(&canvas, w);
                    let (center, size) = view.unit_symbol(w.unit(unit).unwrap());
                    let facing = view.facing(app.headings.get(unit));
                    let [x, y] = art::vehicle_muzzle(center, size, facing);
                    assert!(x > center[0] && y < center[1]);
                    // The first and fifth vertices straddle the start of a line.
                    let mut color = Canvas::new(1280, 768);
                    color.rect(0., 0., 1., 1., 0xef7128);
                    let line: Vec<_> = canvas
                        .vertices
                        .iter()
                        .filter(|v| v.color == color.vertices[0].color)
                        .collect();
                    assert_eq!(line.len(), 6);
                    let midpoint = |axis: usize| (line[0].pos[axis] + line[4].pos[axis]) * 0.5;
                    assert!(((1. + midpoint(0)) * canvas.w * 0.5 - x).abs() < 0.001);
                    assert!(((1. - midpoint(1)) * canvas.h * 0.5 - y).abs() < 0.001);
                }
            }
            return Ok(());
        }
    }
    panic!("no direct fire in range")
}
