use super::*;
use crate::interchange::timing;
use crate::land::Land;
use crate::world::{Combat, Command, Travel, Weapon};

const OWNER: Player = Player(1);

fn p(x: u16, y: u16) -> Pos {
    Pos { x, y }
}

#[test]
fn preview_matches_the_ships_actual_shallow_detour_from_rest() {
    let mut w = World::new(timing::land(), 12);
    let ship = Combat {
        travel: Travel::Ship {
            shallow: 6,
            deep: 10,
        },
        weapon: Some(Weapon::test_gun()),
        ..Combat::STOCK
    };
    let unit = w.spawn_profile(OWNER, p(2, 6), ship, 100).unwrap();
    w.spawn_profile(Player(0), p(11, 4), ship, 100).unwrap();
    let to = p(8, 6);
    let route = w.known_route(OWNER, unit, to).unwrap();
    assert_eq!(
        route.steps,
        [p(3, 5), p(4, 5), p(5, 5), p(6, 5), p(7, 5), to]
    );
    // The two diagonals leave different depths.
    assert_eq!(route.ticks, 13 + 4 * 6 + 8);
    w.issue(OWNER, Command::Move { unit, to }).unwrap();
    let mut actual = Vec::new();
    for _ in 0..route.ticks {
        let before = w.unit(unit).unwrap().pos();
        w.step().unwrap();
        let after = w.unit(unit).unwrap().pos();
        if after != before {
            actual.push(after);
        }
    }
    assert_eq!(actual, route.steps);
}

fn road(sight: u8) -> (World, UnitId) {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let tank = Combat {
        sight,
        travel: Travel::vehicle(4),
        weapon: Some(Weapon::test_gun()),
        ..Combat::STOCK
    };
    let unit = w.spawn_profile(OWNER, p(2, 5), tank, 100).unwrap();
    w.spawn(Player(0), p(4, 5)).unwrap();
    w.enable_fog().unwrap();
    (w, unit)
}

#[test]
fn fixed_speed_ties_go_north_only_when_the_guard_is_visible() {
    let guard = p(4, 5);
    let to = p(6, 5);
    let (w, unit) = road(1);
    assert!(w.visible(OWNER, guard));
    assert!(w.known_route(OWNER, unit, guard).is_none());
    assert!(w.known_route(OWNER, unit, p(2, 5)).is_none());
    assert!(w.known_route(Player(0), unit, to).is_none());
    let detour = w.known_route(OWNER, unit, to).unwrap();
    assert_eq!(detour.steps, [p(3, 4), p(4, 4), p(5, 4), to]);
    assert_eq!(detour.ticks, 5 + 4 + 4 + 5);

    let (mut w, unit) = road(0);
    w.show_player_area(guard, 0);
    assert!(!w.visible(OWNER, guard));
    let direct = w.known_route(OWNER, unit, to).unwrap();
    assert_eq!(direct.steps, [p(3, 5), guard, p(5, 5), to]);
    assert_eq!(direct.ticks, 16);
    assert_eq!(w.known_route(OWNER, unit, guard).unwrap().ticks, 8);
}

#[test]
fn explored_endpoints_do_not_reveal_a_gap_or_an_unknown_corner() {
    let (mut w, unit) = road(0);
    let far = p(10, 5);
    w.show_player_area(far, 0);
    assert!(w.explored(OWNER, far));
    assert!(!w.explored(OWNER, p(5, 5)));
    assert!(w.known_route(OWNER, unit, far).is_none());

    let to = p(3, 7);
    w.show_player_area(p(4, 7), 0);
    w.show_player_area(p(3, 8), 0);
    assert!(w.explored(OWNER, to));
    assert!(!w.explored(OWNER, p(4, 8)));
    assert!(w.known_route(OWNER, unit, to).is_none());
    w.show_player_area(p(4, 8), 0);
    assert_eq!(w.known_route(OWNER, unit, to).unwrap().ticks, 9);
}

#[test]
fn unarmed_vehicles_have_terrain_costs_but_no_combat_route() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let unit = w.spawn_profile(OWNER, p(2, 5), Combat::STOCK, 100).unwrap();
    let to = p(3, 5);
    assert!(w.known_travel(OWNER, unit, to).unwrap().ticks.is_some());
    assert!(w.known_route(OWNER, unit, to).is_none());
}
