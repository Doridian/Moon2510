use crate::land::Land;
use crate::world::*;

const US: Player = Player(0);

fn lane(x: u16) -> Pos {
    Pos { x, y: 4 }
}

fn corridor(bay: Option<u16>) -> World {
    // A single dry row, optionally with a one-cell passing place.
    let mut bytes = vec![0; 32 + 7 * 256 + 4];
    bytes[0] = 16;
    bytes[4] = 16;
    for y in 0..16 {
        for x in 0..16 {
            if y != 4 && !(y == 3 && Some(x) == bay) {
                bytes[32 + 256 * 5 + 4 + 2 * (y * 16 + usize::from(x))] = 1;
            }
        }
    }
    World::new(Land::parse(&bytes, None).unwrap(), 12)
}

fn mover(w: &mut World, x: u16, straight: u16) -> UnitId {
    let id = w.spawn(US, lane(x)).unwrap();
    let mut c = w.unit(id).unwrap().combat;
    c.travel = Travel::vehicle(straight);
    w.set_initial_profile(id, c, 100).unwrap();
    id
}

fn go(w: &mut World, unit: UnitId, x: u16) {
    w.issue(US, Command::Move { unit, to: lane(x) }).unwrap();
}

#[test]
fn idle_ally_makes_one_normal_step_and_preserves_mid_step_save() {
    let mut w = corridor(Some(5));
    let a = mover(&mut w, 4, 3);
    let b = mover(&mut w, 5, 6);
    w.enable_fog().unwrap();
    for t in 1u16..=24 {
        go(&mut w, a, 7);
        let mut restored = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        w.step().unwrap();
        restored.step().unwrap();
        assert_eq!(w.snapshot(), restored.snapshot());
        let blocker = w.unit(b).unwrap();
        if t < 9 {
            assert_eq!(blocker.pos(), lane(5));
            assert_eq!(blocker.travel_progress(), t.saturating_sub(3));
        } else {
            assert_eq!(blocker.pos(), Pos { x: 5, y: 3 });
        }
    }
    assert_eq!(w.unit(a).unwrap().pos(), lane(7));
}

#[test]
fn mutual_exchange_uses_free_side_without_crossing_or_shortening_steps() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 1);
    let a = mover(&mut w, 4, 4);
    let b = mover(&mut w, 5, 7);
    let mut last = [0, 0];
    for t in 1..=45 {
        // A side step does not replace the player's destination.
        for (unit, x) in [(b, 4), (a, 5)] {
            if w.unit(unit).unwrap().pos() != lane(x) {
                go(&mut w, unit, x);
            }
        }
        let old = [a, b].map(|u| w.unit(u).unwrap().pos());
        w.step().unwrap();
        let now = [a, b].map(|u| w.unit(u).unwrap().pos());
        for i in 0..2 {
            assert_ne!(now[i], old[1 - i]);
            if now[i] != old[i] {
                assert_eq!(now[i].distance(old[i]), 1);
                assert!(t - last[i] >= [4, 7][i]);
                last[i] = t;
            }
        }
        if t == 7 {
            assert_eq!(now, [lane(4), Pos { x: 5, y: 3 }]);
            assert_eq!(
                w.unit(b).unwrap().command(),
                Some(Command::Move {
                    unit: b,
                    to: lane(4)
                })
            );
        }
    }
    assert_eq!(w.unit(a).unwrap().pos(), lane(5));
    assert_eq!(w.unit(b).unwrap().pos(), lane(4));
}

#[test]
fn opposing_traffic_passes_only_if_a_free_bay_exists() {
    for bay in [Some(4), Some(5), None] {
        let mut w = corridor(bay);
        let a = mover(&mut w, 3, 1);
        let b = mover(&mut w, 6, 1);
        go(&mut w, a, 8);
        go(&mut w, b, 1);
        for _ in 0..30 {
            let before = [a, b].map(|u| w.unit(u).unwrap().pos());
            w.step().unwrap();
            let after = [a, b].map(|u| w.unit(u).unwrap().pos());
            assert_ne!(after[0], before[1]);
            assert_ne!(after[1], before[0]);
            if bay.is_none() {
                assert!(after[0].x < after[1].x);
            }
        }
        if bay.is_some() {
            assert_eq!(w.unit(a).unwrap().pos(), lane(8));
            assert_eq!(w.unit(b).unwrap().pos(), lane(1));
        }
    }
}

#[test]
fn a_hidden_enemy_in_an_unseen_bay_changes_no_orders() {
    let mut observed = vec![];
    for hidden in [true, false] {
        let mut w = corridor(Some(5));
        let a = mover(&mut w, 4, 1);
        let b = mover(&mut w, 5, 1);
        for u in [a, b] {
            w.units.get_mut(&u).unwrap().combat.sight = 0;
        }
        let enemy = if hidden { Pos { x: 5, y: 3 } } else { lane(14) };
        let id = w.spawn(Player(1), enemy).unwrap();
        w.enable_fog().unwrap();
        go(&mut w, a, 7);
        for _ in 0..5 {
            w.step().unwrap();
        }
        assert_eq!(w.unit(id).unwrap().pos(), enemy);
        assert_eq!(w.unit(id).unwrap().command(), None);
        observed.push([a, b].map(|u| (w.unit(u).unwrap().pos(), w.unit(u).unwrap().command())));
    }
    assert_eq!(observed[0], observed[1]);
    assert_eq!(observed[0][1], (lane(5), None));
}

#[test]
fn opposing_waypoints_use_the_bay_and_keep_both_remaining_legs() {
    for bay in [4, 5] {
        let mut w = corridor(Some(bay));
        let a = mover(&mut w, 3, 1);
        let b = mover(&mut w, 6, 1);
        go(&mut w, a, 8);
        go(&mut w, b, 2);
        for (unit, end) in [(a, 9), (b, 1)] {
            w.issue(
                US,
                Command::Waypoint {
                    unit,
                    to: lane(end),
                },
            )
            .unwrap();
        }
        let mut yielded = false;
        for _ in 0..30 {
            let before = [a, b].map(|u| w.unit(u).unwrap().pos());
            w.step().unwrap();
            let after = [a, b].map(|u| w.unit(u).unwrap().pos());
            assert_ne!(after[0], before[1]);
            assert_ne!(after[1], before[0]);
            if after.contains(&Pos { x: bay, y: 3 }) {
                yielded = true;
                w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
            }
        }
        assert!(yielded);
        assert_eq!(w.unit(a).unwrap().pos(), lane(9));
        assert_eq!(w.unit(b).unwrap().pos(), lane(1));
    }
}

// Making room is a changed order like any other. Only lost sight or range
// keeps the firing time a beam has paid for in advance.
#[test]
fn making_room_interrupts_a_beam_like_an_order_from_the_player() {
    let mut w = corridor(Some(5));
    let a = mover(&mut w, 4, 3);
    let b = mover(&mut w, 5, 6);
    let mut gun = w.unit(b).unwrap().combat;
    gun.sight = 8;
    gun.weapon = Some(Weapon {
        effect: Effect::Beam(Beam::Electric),
        damage: 100,
        rounds: 2,
        range: 8.into(),
        delay: 21,
        burst_hold: Some(9),
        harm: 5,
        magazine: None,
    });
    w.set_initial_profile(b, gun, 100).unwrap();
    let enemy = Combat {
        max_hp: 12000,
        weapon: None,
        ..Combat::STOCK
    };
    w.spawn_profile(Player(1), lane(12), enemy, 100).unwrap();
    w.issue(US, Command::GuardIdle { enabled: true }).unwrap();
    for _ in 0..100 {
        if w.unit(b).unwrap().sustaining_beam() {
            break;
        }
        w.step().unwrap();
    }
    go(&mut w, a, 7);
    for _ in 0..9 {
        assert!(w.unit(b).unwrap().sustaining_beam());
        let mut told = w.clone();
        w.step().unwrap();
        if let Some(order @ Command::Move { .. }) = w.unit(b).unwrap().command() {
            told.issue(US, order).unwrap();
            told.step().unwrap();
            assert_eq!(
                w.unit(b).unwrap().reload_ticks(),
                told.unit(b).unwrap().reload_ticks()
            );
            return;
        }
    }
    panic!("the guard was never asked to make room");
}
