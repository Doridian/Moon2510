use super::*;
use crate::{mission::Bridge, session::Session, skirmish::start_match};

const WEST: Player = Player(0);
const EAST: Player = Player(1);
const STARTS: [Pos; 2] = [Pos { x: 3, y: 5 }, Pos { x: 24, y: 5 }];

// Same north-south channel as skirmish::targeting. Both dry shores
// include the edge of the map, so there is no way around the water.
fn channel(east: u16) -> Land {
    const AREA: usize = 32 * 32;
    let mut bytes = vec![0; 32 + 7 * AREA + 4];
    bytes[0] = 32;
    bytes[4] = 32;
    for y in 0..32 {
        for x in 10..=usize::from(east) {
            let i = 32 + 5 * AREA + 4 + 2 * (y * 32 + x);
            let level: u16 = if y == 8 { 500 } else { 100 };
            bytes[i..i + 2].copy_from_slice(&level.to_le_bytes());
        }
    }
    Land::parse(&bytes, None).unwrap()
}

fn duel(land: Land) -> Session {
    start_match(land, 2, Some(&STARTS), 12).unwrap()
}

fn vehicle(w: &World, player: Player) -> UnitId {
    w.units()
        .find(|u| u.player() == player && u.arena_gun())
        .unwrap()
        .id()
}

fn check_save(game: &Session, draw: bool) {
    assert_eq!(game.finished(), draw);
    let save = game.save();
    let restored = Session::restore(game.world().land().clone(), &save).unwrap();
    assert_eq!(restored.save(), save);
    assert_eq!(restored.finished(), draw);
    assert_eq!(restored.world().winner(), None);
    assert_eq!(restored.world().winning_team(), None);
}

#[test]
fn isolated_stock_factories_and_vehicles_draw_at_tick_zero_even_in_fog() {
    for east in [12, 14] {
        let game = duel(channel(east));
        assert_eq!(game.world().tick(), 0);
        assert_eq!(game.world().units().filter(|u| u.is_factory()).count(), 2);
        assert_eq!(game.world().units().filter(|u| u.arena_gun()).count(), 2);
        check_save(&game, true);
        let game = game.with_fog().unwrap();
        assert!(!game.world().visible(WEST, STARTS[1]));
        assert!(!game.world().visible(EAST, STARTS[0]));
        check_save(&game, true);

        let mut w = game.world().clone();
        let unit = w.unit_at(STARTS[0]).unwrap().id();
        assert_eq!(
            w.issue(WEST, Command::Produce { unit }),
            Err(Error::Finished)
        );
    }
}

#[test]
fn both_vehicles_can_approach_the_banks_and_fire_across_a_narrow_channel() {
    // Neither vehicle can reach a stationary enemy from its own island.
    // Both can move, closing to two or exactly three tiles.
    for east in [10, 11] {
        let game = duel(channel(east)).with_fog().unwrap();
        check_save(&game, false);
        let mut w = game.world().clone();
        let unit = vehicle(&w, WEST);
        let target = vehicle(&w, EAST);
        let from = Pos { x: 9, y: 5 };
        let to = Pos { x: east + 1, y: 5 };
        w.issue(WEST, Command::Move { unit, to: from }).unwrap();
        w.issue(EAST, Command::Move { unit: target, to }).unwrap();
        for _ in 0..16 {
            w.step().unwrap();
        }
        assert_eq!(w.unit(unit).unwrap().pos(), from);
        assert_eq!(w.unit(target).unwrap().pos(), to);
        w.issue(WEST, Command::Attack { unit, target }).unwrap();
        w.step().unwrap();
        assert_eq!(w.shots(), &[(from, to)]);
        assert!(w.unit(target).unwrap().hp() < VEHICLE_HP);
    }
}

#[test]
fn only_hostile_neighbors_keep_a_bank_contested() {
    let starts = [
        STARTS[0],
        STARTS[1],
        Pos { x: 3, y: 25 },
        Pos { x: 24, y: 25 },
    ];
    for (teams, draw) in [([0, 1, 0, 1], true), ([0, 1, 1, 1], false)] {
        let game = start_match(channel(14), 4, Some(&starts), 12).unwrap();
        assert!(!game.finished());
        let game = game.with_teams(&teams).unwrap().with_fog().unwrap();
        check_save(&game, draw);
    }
}

#[test]
fn eliminating_the_last_enemy_on_one_bank_leaves_an_island_draw() {
    let mut w = duel(channel(14)).world().clone();
    assert!(w.finished());
    // Initial deployment is still open. A later unit can break the draw.
    let target = w.spawn(EAST, Pos { x: 5, y: 5 }).unwrap();
    let unit = vehicle(&w, WEST);
    w.issue(WEST, Command::Attack { unit, target }).unwrap();
    for _ in 0..30 {
        if w.unit(target).is_none() {
            break;
        }
        assert!(!w.finished());
        w.step().unwrap();
    }
    assert!(w.unit(target).is_none());
    assert!(w.finished());
    assert_eq!(w.winner(), None);
    let restored = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    assert!(restored.finished());
    assert_eq!(restored.winner(), None);
}

#[test]
fn a_bridge_reconnects_the_banks_even_when_the_water_grid_is_unchanged() {
    let deck: Vec<_> = (10..=14)
        .map(|x| Bridge {
            entry: "deck".into(),
            x,
            y: 5,
            facing: 0,
            height: 500,
            kind: 255,
        })
        .collect();
    let game = duel(channel(14).with_bridges(&deck));
    check_save(&game, false);
    let mut w = game.world().clone();
    let unit = vehicle(&w, WEST);
    let to = Pos { x: 15, y: 5 };
    w.issue(WEST, Command::Move { unit, to }).unwrap();
    for _ in 0..16 {
        w.step().unwrap();
    }
    assert_eq!(w.unit(unit).unwrap().pos(), to);
}
