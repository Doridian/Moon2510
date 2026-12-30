//! An unexplored corner must not change click feedback or pending formation slots.
use super::{Canvas, Command, Player, Pos, World};
use crate::display::{App, KeyCode, MouseButton, PhysicalSize, tests::client};
use moon2510::{land::Land, session::Session};

const PLAYER: Player = Player(0);
const EDGE: Pos = Pos { x: 11, y: 4 };
const PEAK: Pos = Pos { x: 12, y: 5 };

#[derive(Clone, Copy, Debug)]
enum Gesture {
    Move,
    AttackMove,
    Patrol,
    Waypoint,
}

const GESTURES: [Gesture; 4] = [
    Gesture::Move,
    Gesture::AttackMove,
    Gesture::Patrol,
    Gesture::Waypoint,
];

fn setup(height: u16, x: u16, count: u16) -> crate::Result<App> {
    // One high point blocks both vertically adjacent destination cells.
    let mut bytes = vec![0; 32 + 7 * 32 * 16 + 4];
    bytes[0] = 32;
    bytes[4] = 16;
    let offset = 32 + 2 * usize::from(PEAK.y * 32 + PEAK.x);
    bytes[offset..offset + 2].copy_from_slice(&height.to_le_bytes());
    let mut world = World::new(Land::parse(&bytes, None)?, 12);
    let mut selected = Vec::new();
    for y in EDGE.y..EDGE.y + count {
        selected.push(world.spawn(PLAYER, Pos { x, y })?);
    }
    world.spawn(Player(1), Pos { x: 29, y: 4 })?;
    for &unit in &selected {
        let y = world.unit(unit).unwrap().pos().y;
        world.issue(
            PLAYER,
            Command::Move {
                unit,
                to: Pos { x: 9, y },
            },
        )?;
        assert_eq!(world.standable(Pos { x: EDGE.x, y }), height == 0);
    }
    let mut state = client().state.unwrap();
    state.game = Session::new(world, 2)?.with_fog()?;
    let mut app = App::new(state);
    app.selected = selected.into_iter().collect();
    Ok(app)
}

fn click(app: &mut App, gesture: Gesture) -> crate::Result<()> {
    match gesture {
        Gesture::Move => {}
        Gesture::AttackMove => app.key(KeyCode::KeyA)?,
        Gesture::Patrol => app.key(KeyCode::KeyQ)?,
        Gesture::Waypoint => app.assign_group = true,
    }
    let c = Canvas::new(1200, 740);
    let world = app.visible_world(app.state.as_ref().unwrap());
    app.cursor = app.board_view(&c, world).center(EDGE);
    app.click(PhysicalSize::new(1200, 740), MouseButton::Right)
}

#[test]
fn blind_orders_match_flat_ground_until_confirmation() -> crate::Result<()> {
    for count in [1, 2] {
        let mut unchanged = setup(180, 1, count)?;
        unchanged.submit()?;
        let expected = unchanged.state.as_ref().unwrap().game.world().snapshot();
        for gesture in GESTURES {
            let mut flat = setup(0, 1, count)?;
            let mut cliff = setup(180, 1, count)?;
            for app in [&mut flat, &mut cliff] {
                let game = &app.state.as_ref().unwrap().game;
                assert!(game.world().visible(PLAYER, EDGE));
                assert!(!game.world().explored(PLAYER, PEAK));
                let before = game.save();
                click(app, gesture)?;
                assert!(app.advance.is_none());
                assert_eq!(app.inputs.len(), usize::from(count));
                assert_eq!(before, app.state.as_ref().unwrap().game.save());
            }
            let orders: Vec<_> = flat
                .selected
                .iter()
                .enumerate()
                .map(|(i, &unit)| {
                    let to = Pos {
                        x: EDGE.x,
                        y: EDGE.y + i as u16,
                    };
                    match gesture {
                        Gesture::Move => Command::Move { unit, to },
                        Gesture::AttackMove => Command::AttackMove { unit, to },
                        Gesture::Patrol => Command::Patrol { unit, to },
                        Gesture::Waypoint => Command::Waypoint { unit, to },
                    }
                })
                .collect();
            assert_eq!(flat.inputs, orders);
            assert_eq!(cliff.inputs, flat.inputs, "{gesture:?}");
            cliff.submit()?;
            // Rejected inputs consume sequence numbers, but the original
            // moves must continue exactly as they did in the empty turn.
            let game = &cliff.state.as_ref().unwrap().game;
            assert_eq!(game.next_sequences()[0].0, u32::from(count));
            assert_eq!(game.world().snapshot(), expected, "{gesture:?}");
            let save = game.save();
            let restored = Session::restore(game.world().land().clone(), &save)?;
            assert_eq!(restored.save(), save);
        }
    }
    Ok(())
}

#[test]
fn known_cliffs_reject_exact_orders_and_redirect_formations() -> crate::Result<()> {
    for gesture in GESTURES {
        let mut single = setup(180, 5, 1)?;
        let world = single.state.as_ref().unwrap().game.world();
        assert!(world.explored_corners(PLAYER, EDGE));
        assert!(click(&mut single, gesture).is_err(), "{gesture:?}");
        assert!(single.inputs.is_empty());

        let mut group = setup(180, 5, 2)?;
        click(&mut group, gesture)?;
        assert_eq!(group.inputs.len(), 2);
        let world = group.state.as_ref().unwrap().game.world();
        for &order in &group.inputs {
            let to = match order {
                Command::Move { to, .. }
                | Command::AttackMove { to, .. }
                | Command::Patrol { to, .. }
                | Command::Waypoint { to, .. } => to,
                _ => panic!("unexpected formation order {order:?}"),
            };
            assert!(world.standable(to), "{order:?}");
        }
    }
    Ok(())
}
