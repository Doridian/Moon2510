//! A traced volley can hit cover without changing the gunner's order.
use super::*;

const RED: Player = Player(0);
const BLUE: Player = Player(1);
const FROM: Pos = Pos { x: 2, y: 6 };
const AIM: Pos = Pos { x: 10, y: 6 };
const COVER: Pos = Pos { x: 5, y: 6 };

fn duel() -> (World, UnitId, UnitId) {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let gun = Combat {
        weapon: Some(Weapon {
            effect: Effect::Traced,
            burst_hold: Some(0),
            range: 9.into(),
            magazine: Some(Magazine {
                capacity: 4,
                cost: 1,
                period: 40,
            }),
            ..Weapon::test_gun()
        }),
        ..Combat::STOCK
    };
    let unit = w.spawn_profile(RED, FROM, gun, 100).unwrap();
    let target = w.spawn(BLUE, AIM).unwrap();
    (w, unit, target)
}

#[test]
fn friendly_cover_holds_fire_without_spending_ammo_or_starting_reload() {
    for owner in [RED, Player(2)] {
        let (mut w, unit, target) = duel();
        let guard = w.spawn(owner, COVER).unwrap();
        if owner != RED {
            w.set_teams(&[0, 1, 0]).unwrap();
        }
        let order = Command::Attack { unit, target };
        w.issue(RED, order).unwrap();
        w.step().unwrap();
        assert!(w.shots().is_empty());
        assert_eq!(w.unit(guard).unwrap().hp(), 100);
        assert_eq!(w.unit(target).unwrap().hp(), 100);
        let shooter = w.unit(unit).unwrap();
        assert_eq!(shooter.command(), Some(order));
        assert_eq!(shooter.ammo(), Some((4, 4)));
        assert_eq!((shooter.ammo_timer(), shooter.reload_ticks()), (0, 0));
        assert_eq!(shooter.fire_check_ticks(), 10);

        // Clearing the line after restore leaves the original check due
        // at tick 12. The gunner needs no new attack order.
        let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        w.issue(
            owner,
            Command::Move {
                unit: guard,
                to: Pos { x: 5, y: 7 },
            },
        )
        .unwrap();
        for _ in 0..10 {
            w.step().unwrap();
            assert!(w.shots().is_empty());
        }
        w.step().unwrap();
        assert_eq!(w.shots(), &[(FROM, AIM)]);
        assert_eq!(w.unit(target).unwrap().hp(), 75);
    }
}

#[test]
fn nearest_enemy_intercepts_even_when_spawned_last() {
    let (mut w, unit, target) = duel();
    let far = w.spawn(BLUE, Pos { x: 8, y: 6 }).unwrap();
    let near = w.spawn(BLUE, COVER).unwrap();
    let order = Command::Attack { unit, target };
    w.issue(RED, order).unwrap();
    w.step().unwrap();
    assert_eq!(w.shots(), &[(FROM, COVER)]);
    assert_eq!(w.unit(near).unwrap().hp(), 75);
    for id in [far, target] {
        assert_eq!(w.unit(id).unwrap().hp(), 100);
    }
    let shooter = w.unit(unit).unwrap();
    assert_eq!(shooter.ammo(), Some((3, 4)));
    assert_eq!((shooter.ammo_timer(), shooter.reload_ticks()), (40, 5));
    assert_eq!(shooter.command(), Some(order));
    // The firing check and the saved order must still agree on the target.
    let restored = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    assert_eq!(restored.unit(unit).unwrap().command(), Some(order));
    assert_eq!(restored.snapshot(), w.snapshot());
}

#[test]
fn volley_hits_the_intersected_outpost_cell_off_the_anchor_row() {
    let (mut w, unit, target) = duel();
    let post = w
        .hostile_outpost(
            BLUE,
            Pos { x: 5, y: 5 },
            false,
            Footprint::decode(0xc800).unwrap(),
        )
        .unwrap();
    w.issue(RED, Command::Attack { unit, target }).unwrap();
    w.step().unwrap();
    assert_eq!(w.shots(), &[(FROM, COVER)]);
    assert_eq!(w.unit(post).unwrap().hp(), 175);
    assert_eq!(w.unit(target).unwrap().hp(), 100);
}

#[test]
fn traced_fire_interchange() {
    use crate::{
        interchange::mission_with_orders,
        session::Session,
        turns::{Host, MachineId, OrderSource},
    };
    let (mut w, unit, target) = duel();
    let ally = w.spawn(Player(2), COVER).unwrap();
    let guard = w.spawn(BLUE, Pos { x: 7, y: 6 }).unwrap();
    let game = Session::new(w, 3).unwrap().with_teams(&[0, 1, 0]).unwrap();
    let game = mission_with_orders(game, "screen", 5, |g| {
        let mut host = Host::resume(g.next_turn(), g.next_sequences()).unwrap();
        let mut submit = |slot: u8, order| {
            let mut source =
                OrderSource::new(MachineId(slot), g.next_sequences()[usize::from(slot)]).unwrap();
            assert!(host.submit(source.issue(order).unwrap()).unwrap());
        };
        match g.world().tick() {
            0 => submit(0, Command::Attack { unit, target }),
            5 => {
                assert_eq!(g.world().unit(unit).unwrap().ammo(), Some((4, 4)));
                submit(
                    2,
                    Command::Move {
                        unit: ally,
                        to: Pos { x: 5, y: 7 },
                    },
                );
            }
            15 => {
                assert_eq!(g.world().unit(guard).unwrap().hp(), 75);
                submit(
                    1,
                    Command::Move {
                        unit: guard,
                        to: Pos { x: 7, y: 5 },
                    },
                );
            }
            _ => {}
        }
        host.seal().unwrap()
    });
    assert_eq!(game.world().unit(target).unwrap().hp(), 75);
    assert_eq!(game.world().unit(guard).unwrap().hp(), 75);
    assert_eq!(game.world().unit(ally).unwrap().hp(), 100);
}
