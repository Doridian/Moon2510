//! A tower on an empty grid fires automatically, stops during sale and
//! leaves a free tile for a new gun with its own reload and aim timers.
use super::*;
use crate::session::Session;
use crate::turns::{Host, MachineId, OrderNo, OrderSource};

fn opening() -> (World, UnitId, UnitId) {
    let owner = Player(0);
    let mut world = World::new(Land::flat(16, 16).unwrap(), 12);
    let builder = world.spawn(owner, Pos { x: 4, y: 4 }).unwrap();
    let enemy = world.spawn(Player(1), Pos { x: 7, y: 4 }).unwrap();
    world
        .set_installed_builders(tests::builder_recipe())
        .unwrap();
    world
        .set_tower(Some(Plan {
            footprint: Footprint::SINGLE,
            combat: Combat {
                weapon: Some(Weapon {
                    effect: Effect::Traced,
                    burst_hold: Some(0),
                    damage: 15,
                    range: 8.into(),
                    delay: 20,
                    ..Weapon::test_gun()
                }),
                ..Combat::STOCK
            },
            price: 200,
            ticks: 5,
            demand: 0,
        }))
        .unwrap();
    (world, builder, enemy)
}

#[test]
fn tower_interchange() {
    let (world, builder, enemy) = opening();
    let owner = Player(0);
    let at = Pos { x: 5, y: 4 };
    let build = Command::Construct {
        unit: builder,
        building: Building::Tower,
        at,
    };
    let game = Session::new(world, 2).unwrap();
    let end = crate::interchange::mission_with_orders(game, "tower", 120, |game| {
        let w = game.world();
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        let mut orders = OrderSource::new(MachineId(owner.0), game.next_sequences()[0]).unwrap();
        let mut issue = |cmd| assert!(host.submit(orders.issue(cmd).unwrap()).unwrap());
        let hp = w.unit(enemy).unwrap().hp();
        match w.tick() {
            0 => issue(build),
            5 => {
                assert_eq!(w.credits(owner), 19_800);
                assert_eq!(w.unit_at(at).unwrap().building(), Some(Building::Tower));
                assert_eq!(hp, 100);
            }
            10 => {
                let unit = w.unit_at(at).unwrap().id();
                assert_eq!(hp, 85);
                assert_eq!(w.sale_price(unit), Some(100));
                issue(Command::Sell {
                    unit,
                    enabled: true,
                });
            }
            105 => {
                let restored = Session::restore(w.land().clone(), &game.save()).unwrap();
                assert_eq!(restored.world().unit_at(at).unwrap().sale_ticks(), Some(5));
                assert_eq!(w.credits(owner), 19_800);
                assert_eq!(hp, 85);
            }
            110 => {
                assert!(w.unit_at(at).is_none());
                assert_eq!(w.credits(owner), 19_900);
                issue(build);
            }
            120 => {
                // The new gun fires at 116. Both targeting modes share its reload.
                let tower = w.unit_at(at).unwrap();
                assert_eq!(w.spare_power(owner), Some(0));
                assert!(w.powered(tower.id()));
                assert_eq!(w.credits(owner), 19_700);
                assert_eq!(hp, 70);
                assert_eq!(tower.reload_ticks(), 16);
                assert_eq!(tower.anti_air_reload(), Some(16));
                assert_eq!(tower.fire_check_ticks(), 6);
            }
            // The failed check at 127 delays the next volley until 138.
            135 => assert_eq!(hp, 70),
            140 => assert_eq!(hp, 55),
            _ => {}
        }
        host.seal().unwrap()
    });
    assert_eq!(end.next_sequences(), &[OrderNo(3), OrderNo(0)]);
    assert_eq!(end.world().unit(enemy).unwrap().hp(), 55);
    assert_eq!(end.world().unit_at(at).unwrap().reload_ticks(), 13);
}

#[test]
fn tower_cost_sets_the_last_affordable_defense() {
    let (mut w, unit, _) = opening();
    let player = Player(0);
    w.credits.fill(0);
    w.credits[0] = 199;
    assert!(w.finished());
    w.credits[0] += 1;
    assert!(!w.finished());
    w.issue(
        player,
        Command::Construct {
            unit,
            building: Building::Tower,
            at: Pos { x: 5, y: 4 },
        },
    )
    .unwrap();
    assert_eq!(w.credits(player), 0);
    assert!(!w.finished());
    for _ in 0..5 {
        w.step().unwrap();
        assert!(!w.finished());
    }
}

#[test]
fn tower_sales_overlap_but_neither_can_start_before_its_site_finishes() {
    let (mut w, unit, _) = opening();
    let player = Player(0);
    let balance = w.credits(player);
    for at in [Pos { x: 5, y: 4 }, Pos { x: 4, y: 5 }] {
        w.issue(
            player,
            Command::Construct {
                unit,
                building: Building::Tower,
                at,
            },
        )
        .unwrap();
        for _ in 0..5 {
            w.step().unwrap();
        }
        let tower = w.unit_at(at).unwrap().id();
        w.issue(
            player,
            Command::Sell {
                unit: tower,
                enabled: true,
            },
        )
        .unwrap();
    }
    let restore = |w: &World| World::restore(w.land().clone(), &w.snapshot());
    let mut forged = w.clone();
    let second = forged.unit_at(Pos { x: 4, y: 5 }).unwrap().id();
    let first = forged.unit_at(Pos { x: 5, y: 4 }).unwrap().id();
    // Swapping these timers keeps the aggregate correct, but the
    // newer tower could not have been on sale for five ticks already.
    forged.units.get_mut(&first).unwrap().sell_ticks = 100;
    forged.units.get_mut(&second).unwrap().sell_ticks = 95;
    assert!(restore(&forged).is_err());
    let mut forged = w.clone();
    forged.units.get_mut(&second).unwrap().tower_reload = 20;
    assert!(restore(&forged).is_err());
    forged.units.get_mut(&second).unwrap().tower_reload = 0;
    forged.units.get_mut(&first).unwrap().tower_reload = 20;
    assert!(restore(&forged).is_err());
    for _ in 0..100 {
        w.step().unwrap();
        let copy = restore(&w).unwrap();
        assert_eq!(copy.snapshot(), w.snapshot());
    }
    assert_eq!(w.credits(player), balance - 200);
    assert_eq!(w.units().count(), 2);
    assert_eq!(w.accounts[0].sold[Building::Tower as usize], 2);
}

#[test]
fn placed_tower_interchange() {
    let combat = opening().0.tower.unwrap().combat;
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let a = w
        .spawn_tower(Player(0), Pos { x: 4, y: 6 }, combat, 100)
        .unwrap();
    let b = w
        .spawn_tower(Player(1), Pos { x: 8, y: 6 }, combat, 45)
        .unwrap();
    let initial = w.clone();
    assert!(w.powered(a));
    assert!(!w.can_switch_power(a));
    assert_eq!(w.sale_price(a), None);
    assert_eq!(w.construction_cost(Building::Tower), None);
    let end = crate::interchange::mission(
        Session::new(w, 2).unwrap().with_fog().unwrap(),
        "sentries",
        20,
    );
    let w = end.world();
    assert_eq!(w.tick(), 45);
    assert_eq!(w.winner(), Some(Player(0)));
    assert_eq!(w.unit(a).unwrap().hp(), 55);
    assert!(w.unit(b).is_none());
    assert!(w.matches_skirmish_placements(&initial));
    assert_eq!(
        Session::restore(w.land().clone(), &end.save())
            .unwrap()
            .save(),
        end.save()
    );
    let mut displaced = w.clone();
    displaced.units.get_mut(&a).unwrap().pos.x += 1;
    assert!(!displaced.matches_skirmish_placements(&initial));
    let mut forged = w.clone();
    forged.units.get_mut(&a).unwrap().power_off = true;
    assert!(World::restore(w.land().clone(), &forged.snapshot()).is_err());
}

#[test]
fn placed_towers_without_a_lane_do_not_keep_a_match_alive() {
    let combat = opening().0.tower.unwrap().combat;
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    w.spawn_tower(Player(0), Pos { x: 2, y: 6 }, combat, 100)
        .unwrap();
    w.spawn_tower(Player(1), Pos { x: 13, y: 6 }, combat, 100)
        .unwrap();
    assert!(w.finished());
    assert_eq!(w.winner(), None);
}

#[test]
fn every_opening_balance_survives_a_save_and_cannot_change_later() {
    for credits in BUILDER_FUNDS {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
        for (slot, x) in [(0, 6), (1, 26)] {
            w.spawn(Player(slot), Pos { x, y: 6 }).unwrap();
        }
        assert!(w.set_builder_funds(credits).is_err());
        w.set_installed_builders(tests::builder_recipe()).unwrap();
        assert_eq!(w.builder_funds(), Some(20_000));
        assert!(w.set_builder_funds(credits + 1).is_err());
        w.set_builder_funds(credits).unwrap();
        for _ in 0..3 {
            assert_eq!(w.builder_funds(), Some(credits));
            assert_eq!([0, 1].map(|p| w.credits(Player(p))), [credits; 2]);
            let saved = w.snapshot();
            let restored = World::restore(w.land().clone(), &saved).unwrap();
            assert_eq!(restored.snapshot(), saved);
            assert_eq!(restored.builder_funds(), Some(credits));
            w = restored;
            w.step().unwrap();
        }
        assert!(w.set_builder_funds(5_000).is_err());
        // Nobody can hold money that was never there at the start.
        w.credits[0] += 1;
        assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
    }
}
