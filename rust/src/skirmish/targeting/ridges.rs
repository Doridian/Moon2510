use super::*;
use crate::world::{Building, FireObstruction, tests::builder_recipe};

fn ridges(peaks: impl IntoIterator<Item = Pos>) -> World {
    const AREA: usize = 16 * 16;
    let mut bytes = vec![0; 32 + 7 * AREA + 4];
    bytes[0] = 16;
    bytes[4] = 16;
    for p in peaks {
        let i = 32 + 2 * usize::from(p.y * 16 + p.x);
        bytes[i..i + 2].copy_from_slice(&180u16.to_le_bytes());
    }
    World::new(Land::parse(&bytes, None).unwrap(), 12)
}

fn traced() -> Weapon {
    Weapon {
        range: 9.into(),
        effect: Effect::Traced,
        burst_hold: Some(0),
        ..Weapon::test_gun()
    }
}

fn build_gun(w: &mut World) -> UnitId {
    let builder = w.spawn(US, pos(2, 8)).unwrap();
    let mut recipe = builder_recipe();
    recipe.vehicle.combat.weapon = Some(Weapon {
        effect: Effect::Beam(Beam::Electric),
        burst_hold: Some(9),
        delay: 21,
        harm: 5,
        damage: 50,
        ..traced()
    });
    w.set_builders(recipe).unwrap();
    let factory = pos(2, 7);
    for (building, at) in [
        (Building::PowerPlant, pos(3, 8)),
        (Building::Factory, factory),
    ] {
        w.issue(
            US,
            Command::Construct {
                unit: builder,
                building,
                at,
            },
        )
        .unwrap();
        for _ in 0..w.construction_ticks(building).unwrap() {
            w.step().unwrap();
        }
    }
    let unit = w.unit_at(factory).unwrap().id();
    w.issue(US, Command::Produce { unit }).unwrap();
    for _ in 0..w.vehicle_ticks(unit) {
        w.step().unwrap();
    }
    w.unit_at(pos(2, 6)).unwrap().id()
}

#[test]
fn both_skirmish_bots_take_two_steps_around_a_ridge_then_fire_after_restore() {
    let peak = pos(8, 6);
    for builders in [false, true] {
        let mut w = ridges([peak]);
        let target = w.spawn(THEM, pos(10, 6)).unwrap();
        let unit = if builders {
            build_gun(&mut w)
        } else {
            armed(&mut w, pos(2, 6), Travel::vehicle(1), traced())
        };
        assert_eq!(
            w.fire_obstruction(US, unit, target),
            Some(FireObstruction::Terrain(peak))
        );
        // North-east twice clears the peak by a corner. The symmetric
        // southern post loses the tie, and no single step opens the lane.
        let to = pos(4, 4);
        bot_turn(&mut w, Command::Move { unit, to });
        assert_eq!(w.unit(unit).unwrap().pos(), to);
        assert_eq!(w.unit(target).unwrap().hp(), 100);
        assert_eq!(w.fire_obstruction(US, unit, target), None);
        bot_turn(&mut w, Command::Attack { unit, target });
        assert_eq!(w.unit(target).unwrap().hp(), 75);
    }
}

#[test]
fn an_unreachable_firing_lane_does_not_pin_the_bot_to_the_nearest_enemy() {
    let mut w = ridges((0..16).map(|y| pos(8, y)));
    let unit = armed(&mut w, pos(2, 3), Travel::vehicle(1), traced());
    let near = w.spawn(THEM, pos(10, 3)).unwrap();
    let target = w.spawn(THEM, pos(2, 14)).unwrap();
    assert!(w.fire_obstruction(US, unit, near).is_some());
    assert!(w.unit(unit).unwrap().firing_gap(w.unit(target).unwrap()) > 0);
    bot_turn(&mut w, Command::Attack { unit, target });
    assert!(w.unit(target).unwrap().hp() < 100);
}

#[test]
fn a_visible_firing_post_needs_known_movement_corners() {
    let orders = |extra: Option<Pos>| {
        let mut w = ridges([pos(8, 5)].into_iter().chain(extra));
        let mut gun = builder_recipe().vehicle.combat;
        gun.weapon = Some(traced());
        gun.sight = 0;
        let unit = w.spawn_profile(US, pos(2, 5), gun, 100).unwrap();
        let target = w.spawn(THEM, pos(10, 5)).unwrap();
        for at in [pos(6, 7), pos(10, 7)] {
            w.spawn_profile(ALLY, at, gun, 100).unwrap();
        }
        w.set_teams(&[0, 1, 1]).unwrap();
        w.enable_fog().unwrap();
        // Only rows 4..=7 are visible. The nearest clear firing post
        // at (4,7) depends on an unseen corner, so take a longer route.
        let post = pos(4, 7);
        assert!(w.visible(US, post));
        assert!(!w.explored_corners(US, post));
        assert_eq!(w.standable(post), extra.is_none());
        assert!(w.fire_obstruction(US, unit, target).is_some());
        let orders = bot(&w, US);
        let [Command::Move { to, .. }] = orders.as_slice() else {
            panic!("expected a firing post, got {orders:?}");
        };
        assert!(w.known_route(US, unit, *to).unwrap().steps.len() > 2);
        orders
    };
    assert_eq!(orders(None), orders(Some(pos(5, 8))));
}

#[test]
fn a_slow_gun_can_leave_range_during_a_detour() {
    let mut w = ridges((5..=11).map(|y| pos(5, y)));
    let gun = Weapon {
        range: 8.into(),
        ..traced()
    };
    let unit = armed(&mut w, pos(3, 8), Travel::vehicle(5), gun);
    let target = w.spawn(THEM, pos(11, 8)).unwrap();
    assert!(w.fire_obstruction(US, unit, target).is_some());
    let mut outside = false;
    for _ in 0..20 {
        let actor = w.unit(unit).unwrap();
        let enemy = w.unit(target).unwrap();
        if enemy.hp() < 100 {
            assert!(outside);
            return;
        }
        if actor.firing_gap(enemy) > 0 {
            outside = true;
            assert!(matches!(actor.command(), Some(Command::Move { .. })));
            assert!(bot(&w, US).is_empty());
        }
        for cmd in bot(&w, US) {
            w.issue(US, cmd).unwrap();
        }
        for _ in 0..crate::session::TICKS_PER_TURN {
            w.step().unwrap();
        }
        w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    }
    panic!("did not reach a clear shot");
}
