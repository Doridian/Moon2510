mod ore;
mod refund;
mod takeover;
use super::*;
use crate::session::Session;
use crate::turns::{Host, MachineId, OrderSource};

const LC: Player = Player(0);
const EXIT: Pos = Pos { x: 3, y: 3 };
const DEPOT: Pos = Pos { x: 0, y: 1 };
const TOWER: Pos = Pos { x: 5, y: 1 };
const TARGET: Pos = Pos { x: 8, y: 1 };

fn opening(delivery: bool) -> (World, UnitId, UnitId) {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let shape = crate::parameters::placed_factory_shape("LCBBF", 64).unwrap();
    let first = w
        .spawn_placed_factory(LC, Pos { x: 3, y: 4 }, shape)
        .unwrap();
    let second = w
        .spawn_placed_factory(LC, Pos { x: 10, y: 4 }, shape)
        .unwrap();
    let controller = LcSite {
        footprint: Footprint::decode(0xc000).unwrap(),
        kind: 2,
        panels: 1,
        generation: 0,
        demand: 0,
        guns: 0,
        battery_room: 0,
        loading_ticks: 0,
        sale_ticks: 0,
    };
    let panel = LcSite {
        footprint: Footprint::SINGLE,
        kind: 23,
        panels: 0,
        generation: if delivery { 265 } else { 200 },
        ..controller
    };
    w.spawn_lc_site(LC, Pos { x: 2, y: 12 }, controller, Combat::STOCK, 100)
        .unwrap();
    w.spawn_lc_site(LC, Pos { x: 5, y: 12 }, panel, Combat::STOCK, 100)
        .unwrap();
    let combat = Combat {
        weapon: Some(Weapon::test_gun()),
        travel: Travel::vehicle(2),
        ..Combat::STOCK
    };
    if delivery {
        // The depot anchor is three tiles away, but its right edge is
        // two from the exit. The tower is also in reach, diagonally.
        let depot = LcSite {
            footprint: Footprint::decode(0xccc0).unwrap(),
            kind: 8,
            panels: 0,
            demand: 50,
            ..controller
        };
        let tower = LcSite {
            footprint: Footprint::SINGLE,
            kind: 0,
            guns: 2,
            demand: 15,
            ..depot
        };
        let defense = Combat {
            weapon: Some(Weapon {
                effect: Effect::Traced,
                burst_hold: Some(0),
                delay: 20,
                ..Weapon::test_gun()
            }),
            ..Combat::STOCK
        };
        w.spawn_lc_site(LC, DEPOT, depot, Combat::STOCK, 100)
            .unwrap();
        w.spawn_lc_site(LC, TOWER, tower, defense, 100).unwrap();
        w.spawn_profile(
            Player(1),
            TARGET,
            Combat {
                max_hp: 2000,
                ..combat
            },
            100,
        )
        .unwrap();
    } else {
        w.spawn_profile(Player(1), Pos { x: 14, y: 14 }, combat, 100)
            .unwrap();
    }
    let ground = PlacedProduct {
        capacity: None,
        side: 3,
        ids: [0x30001, 0x40001],
        product: Product {
            combat,
            price: 150,
            ticks: 10,
        },
        dual: false,
        repair: 0,
    };
    w.set_placed_products([(LC.0, ground)].into()).unwrap();
    let design = CourierDesign::stock(3, false);
    w.set_placed_couriers([(first, design), (second, design)].into())
        .unwrap();
    assert!(w.powered(first) && w.powered(second));
    assert_eq!(w.courier_terms(first), Some((400, 300)));
    (w, first, second)
}

fn resume(game: &Session) -> Session {
    let save = game.save();
    let copy = Session::restore(game.world().land().clone(), &save).unwrap();
    assert_eq!(copy.save(), save);
    copy
}

fn reject(mut w: World, change: impl FnOnce(&mut PlacedProducts)) {
    change(w.placed_products.as_mut().unwrap());
    assert!(matches!(
        World::restore(w.land().clone(), &w.snapshot()),
        Err(Error::InvalidSnapshot)
    ));
}

#[test]
fn tower_interchange_courierflight() {
    let (opening, unit, other) = opening(false);
    let plane = UnitId::new(opening.last_issued() + 1).unwrap();
    let game = Session::new(opening.clone(), 2)
        .unwrap()
        .with_fog()
        .unwrap();
    let end = crate::interchange::mission_with_orders(game, "courierflight", 295, |game| {
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        let w = game.world();
        assert!(w.matches_skirmish_placements(&opening));
        let order = match w.tick() {
            0 => Some(Command::ProduceCourier { unit }),
            295 => {
                // The interchange checkpoint holds the last five paid ticks.
                assert!(w.courier_queued(unit));
                assert_eq!(w.credits(LC), 200);
                assert_eq!(w.units[&unit].production(), Some((1, 5)));
                assert!(w.unit(plane).is_none());
                None
            }
            300 => {
                let restored = resume(game);
                let w = restored.world();
                assert!(!w.courier_queued(unit));
                assert_eq!(w.units[&unit].production(), Some((0, 0)));
                assert!(w.placed_courier(plane));
                let craft = &w.units[&plane];
                assert_eq!(craft.pos(), EXIT);
                assert_eq!(craft.flight_phase(), Some(FlightPhase::Grounded));
                assert_eq!(
                    (craft.weapon_damage(), craft.anti_air_damage()),
                    (None, None)
                );
                assert_eq!((craft.hp(), craft.self_repair()), (900, 1));
                for birth in [299, 301] {
                    reject(w.clone(), |p| {
                        p.couriers.insert(plane, (unit, birth));
                    });
                }
                Some(Command::Move {
                    unit: plane,
                    to: Pos { x: 13, y: 3 },
                })
            }
            305 => {
                assert_eq!(w.units[&plane].flight_phase(), Some(FlightPhase::Rising));
                // The same producer is now free to make a ground unit.
                Some(Command::Produce { unit })
            }
            310 => {
                let restored = resume(game);
                let w = restored.world();
                assert!(w.units[&plane].in_flight());
                assert!(!w.courier_queued(unit));
                assert_eq!(w.units[&unit].production(), Some((1, 5)));
                None
            }
            _ => None,
        };
        if let Some(order) = order {
            let mut source = OrderSource::new(MachineId(LC.0), game.next_sequences()[0]).unwrap();
            assert!(host.submit(source.issue(order).unwrap()).unwrap());
        }
        host.seal().unwrap()
    });
    let end = resume(&end);
    let w = end.world();
    assert_eq!(w.credits(LC), 50);
    assert!(w.units[&plane].in_flight());
    assert_ne!(w.units[&plane].pos(), EXIT);
    let tank = w.unit_at(EXIT).unwrap();
    assert!(tank.can_attack_ground() && !w.placed_courier(tank.id()));
    // Both factories have the same owner and design. Only one paid for
    // this aircraft, and its recorded age must cover the takeoff.
    for source in [(other, 300), (unit, 319)] {
        reject(w.clone(), |p| {
            p.couriers.insert(plane, source);
        });
    }
    reject(w.clone(), |p| {
        p.orders.get_mut(&unit).unwrap().courier_paid = 0
    });
}

#[test]
fn tower_interchange_resupply() {
    let (opening, unit, _) = opening(true);
    let depot = opening.unit_at(DEPOT).unwrap().id();
    let gun = opening.unit_at(TOWER).unwrap().id();
    let plane = UnitId::new(opening.last_issued() + 1).unwrap();
    let game = Session::new(opening.clone(), 2)
        .unwrap()
        .with_fog()
        .unwrap();
    let end = crate::interchange::mission_with_orders(game, "resupply", 365, |game| {
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        let w = game.world();
        assert!(w.matches_skirmish_placements(&opening));
        match w.tick() {
            0 => {
                let mut source =
                    OrderSource::new(MachineId(LC.0), game.next_sequences()[0]).unwrap();
                let order = source.issue(Command::ProduceCourier { unit }).unwrap();
                assert!(host.submit(order).unwrap());
            }
            300 => {
                assert_eq!(w.units[&plane].pos(), EXIT);
                assert_eq!(w.courier_load(plane), Some(0));
                assert_eq!(w.courier_service(plane), None);
            }
            t @ 301..=339 => {
                assert_eq!(w.courier_load(plane), Some(0));
                assert_eq!(w.courier_service(plane), Some((depot, (t - 300) as u8, 40)));
            }
            340 => assert_eq!(resume(game).world().courier_load(plane), Some(500)),
            t @ 341..=369 => {
                assert_eq!(w.courier_load(plane), Some(500));
                assert_eq!(w.courier_service(plane), Some((gun, (t - 340) as u8, 30)));
            }
            370 => {
                let restored = resume(game);
                let w = restored.world();
                // Both barrels fired on ticks 1, 23, ... 353. The
                // seventeenth volley occurred while unloading.
                assert_eq!(w.unit_at(TARGET).unwrap().hp(), 2000 - 17 * 50);
                assert_eq!(w.courier_load(plane), Some(500 - 17 * 2));
                assert_eq!(w.units[&gun].placed_ammo(), Some((200, 200)));
                assert_eq!(w.units[&gun].reload_ticks(), 3);
            }
            375 => {
                assert_eq!(w.units[&gun].placed_ammo(), Some((199, 200)));
                assert_eq!(w.unit_at(TARGET).unwrap().hp(), 2000 - 18 * 50);
                // Service precedes combat. The gun was still full when
                // the courier chose to continue topping up at the depot.
                assert_eq!(w.courier_service(plane), Some((depot, 5, 40)));
            }
            380 => {
                // A new deficit takes priority even with the earlier
                // depot in reach and space left for supplies.
                assert_eq!(w.courier_service(plane), Some((gun, 5, 30)));
            }
            _ => {}
        }
        host.seal().unwrap()
    });
    let end = resume(&end);
    assert_eq!(end.world().courier_load(plane), Some(466));
    assert_eq!(
        end.world().units[&plane].flight_phase(),
        Some(FlightPhase::Grounded)
    );
}

fn restored_world(w: &World) -> World {
    let save = w.snapshot();
    let copy = World::restore(w.land().clone(), &save).unwrap();
    assert_eq!(copy.snapshot(), save);
    copy
}

fn takeover_turn(w: &mut World) -> Vec<Command> {
    assert!(w.fog_enabled());
    let orders = crate::skirmish::bot(w, LC);
    *w = restored_world(w);
    assert_eq!(crate::skirmish::bot(w, LC), orders);
    for &command in &orders {
        w.issue(LC, command).unwrap();
    }
    for _ in 0..crate::session::TICKS_PER_TURN {
        w.step().unwrap();
    }
    orders
}

#[test]
fn takeover_restores_depot_power_before_departure() {
    let (mut w, _, unit) = opening(true);
    // No ground purchase is affordable after the courier.
    w.placed_products
        .as_mut()
        .unwrap()
        .by_slot
        .get_mut(&LC.0)
        .unwrap()
        .product
        .price = 250;
    let plane = UnitId::new(w.last_issued() + 1).unwrap();
    let depot = w.unit_at(DEPOT).unwrap().id();
    let switch = |enabled| Command::Power {
        unit: depot,
        enabled,
    };
    w.enable_fog().unwrap();
    w.issue(LC, switch(false)).unwrap();
    w.issue(LC, Command::ProduceCourier { unit }).unwrap();
    while w.tick() < 300 {
        w.step().unwrap();
    }
    assert_eq!(w.courier_load(plane), Some(0));
    assert_eq!(w.supply_landing(LC, plane, depot), None);
    assert_eq!(takeover_turn(&mut w), [switch(true)]);
    assert!(w.powered(depot));
    let to = w.supply_landing(LC, plane, depot).unwrap();
    assert_ne!(to, w.units[&plane].pos());
    assert!(w.visible(LC, to));
    assert_eq!(takeover_turn(&mut w), [Command::Move { unit: plane, to }]);
    assert_eq!(w.units[&plane].flight_phase(), Some(FlightPhase::Rising));
}

#[test]
fn takeover_sends_the_load_past_a_partial_tower_to_a_dry_tank() {
    let (mut w, first, second) = opening(true);
    let gun = w.unit_at(TOWER).unwrap().id();
    let target = w.unit_at(TARGET).unwrap().id();
    // Keep the opponent alive while the distant tank spends all 100 shots.
    w.units
        .get_mut(&gun)
        .unwrap()
        .combat
        .weapon
        .as_mut()
        .unwrap()
        .delay = 100;
    let ground = w
        .placed_products
        .as_mut()
        .unwrap()
        .by_slot
        .get_mut(&LC.0)
        .unwrap();
    ground.capacity = Some(100);
    ground.product.combat.weapon = Some(Weapon {
        effect: Effect::Traced,
        burst_hold: Some(0),
        damage: 1,
        ..Weapon::test_gun()
    });
    w.enable_fog().unwrap();
    let tank = UnitId::new(w.last_issued() + 1).unwrap();
    let plane = UnitId::new(w.last_issued() + 2).unwrap();
    let attack = Command::Attack { unit: tank, target };
    w.issue(LC, Command::Produce { unit: second }).unwrap();
    while w.tick() < 1140 {
        match w.tick() {
            10 => w.issue(LC, attack).unwrap(),
            800 => w
                .issue(LC, Command::ProduceCourier { unit: first })
                .unwrap(),
            _ => {}
        }
        w.step().unwrap();
    }
    assert_eq!(w.courier_load(plane), Some(500));
    assert_eq!(w.supply_landing(LC, plane, gun), Some(EXIT));
    assert!(!w.units[&gun].belt_empty());
    assert!(w.units[&tank].belt_empty());
    let to = w.supply_landing(LC, plane, tank).unwrap();
    assert_ne!(to, EXIT);
    assert!(w.visible(LC, to));
    let orders = takeover_turn(&mut w);
    assert!(orders.contains(&Command::Move { unit: plane, to }));
    while w.tick() < 1300 && w.courier_load(plane) == Some(500) {
        assert!(takeover_turn(&mut w).iter().all(|&cmd| cmd == attack));
    }
    assert_eq!(w.courier_load(plane), Some(400));
    assert_eq!(w.units[&plane].pos(), to);
    assert!(!w.units[&tank].belt_empty());
    assert_eq!(w.units[&tank].command(), Some(attack));
}

#[test]
fn landing_uses_the_depot_edge_and_the_same_priority_as_service() {
    let (mut w, unit, _) = opening(true);
    let depot = w.unit_at(DEPOT).unwrap().id();
    let gun = w.unit_at(TOWER).unwrap().id();
    let enemy = w.unit_at(TARGET).unwrap().id();
    let plane = UnitId::new(w.last_issued() + 1).unwrap();
    w.issue(LC, Command::ProduceCourier { unit }).unwrap();
    while w.tick() < 300 {
        w.step().unwrap();
    }
    assert_eq!(w.supply_landing(LC, plane, depot), Some(EXIT));
    assert_eq!(w.supply_landing(LC, plane, gun), None);
    assert_eq!(w.supply_landing(Player(1), plane, depot), None);
    assert_eq!(w.supply_landing(LC, unit, depot), None);
    while w.tick() < 340 {
        w.step().unwrap();
    }
    assert_eq!(w.supply_landing(LC, plane, depot), None);
    assert_eq!(w.supply_landing(LC, plane, enemy), None);
    assert_eq!(w.supply_landing(LC, plane, gun), Some(EXIT));
    while w.tick() < 370 {
        w.step().unwrap();
    }
    // Now there's room to top up. If the gun is short too, that
    // request takes precedence at EXIT, so choose another clear tile.
    while w.tick() < 391 && !w.unit(gun).unwrap().can_receive_ammo(World::COURIER_ROOM) {
        w.step().unwrap();
    }
    let alt = w.supply_landing(LC, plane, depot).unwrap();
    assert_ne!(alt, EXIT);
    assert!(w.unit_at(alt).is_none());
    assert!(w.visible(LC, alt));
    assert!(alt.distance(TOWER) > 2);
}

#[test]
fn losing_power_restarts_loading_and_takeoff_cancels_delivery() {
    let (mut w, unit, _) = opening(true);
    let depot = w.unit_at(DEPOT).unwrap().id();
    let gun = w.unit_at(TOWER).unwrap().id();
    let plane = UnitId::new(w.last_issued() + 1).unwrap();
    w.issue(LC, Command::ProduceCourier { unit }).unwrap();
    while w.tick() < 301 {
        w.step().unwrap();
    }
    assert_eq!(w.courier_service(plane), Some((depot, 1, 40)));
    while w.tick() < 339 {
        w.step().unwrap();
    }
    let mut w = restored_world(&w);
    assert_eq!(w.courier_service(plane), Some((depot, 39, 40)));
    let power = |enabled| Command::Power {
        unit: depot,
        enabled,
    };
    w.issue(LC, power(false)).unwrap();
    w.step().unwrap();
    assert_eq!(w.courier_load(plane), Some(0));
    assert_eq!(w.courier_service(plane), None);
    let mut takeover = restored_world(&w);
    let orders = crate::skirmish::bot(&takeover, LC);
    assert!(orders.contains(&power(true)));
    for command in orders {
        takeover.issue(LC, command).unwrap();
    }
    takeover.step().unwrap();
    assert_eq!(takeover.courier_service(plane), Some((depot, 1, 40)));
    w.issue(LC, power(true)).unwrap();
    w.step().unwrap();
    assert_eq!(w.courier_service(plane), Some((depot, 1, 40)));
    while w.tick() < 409 {
        w.step().unwrap();
    }
    let mut w = restored_world(&w);
    assert_eq!(w.courier_service(plane), Some((gun, 29, 30)));
    let mut uninterrupted = w.clone();
    uninterrupted.step().unwrap();
    assert_eq!(uninterrupted.units[&gun].placed_ammo(), Some((200, 200)));
    assert_eq!(uninterrupted.courier_load(plane), Some(500 - 19 * 2));
    w.issue(
        LC,
        Command::Move {
            unit: plane,
            to: Pos { x: 13, y: 3 },
        },
    )
    .unwrap();
    w.step().unwrap();
    let w = restored_world(&w);
    assert!(w.units[&plane].airborne());
    assert_eq!(w.courier_service(plane), None);
    assert_eq!(w.courier_load(plane), Some(500));
    assert_eq!(w.units[&gun].placed_ammo(), Some((181, 200)));
}

#[test]
fn courier_history_checks_depot_time_both_barrels_and_rearm_potential() {
    let (mut world, unit, other) = opening(true);
    let depot = world.unit_at(DEPOT).unwrap().id();
    let gun = world.unit_at(TOWER).unwrap().id();
    let plane = UnitId::new(world.last_issued() + 1).unwrap();
    world.issue(LC, Command::ProduceCourier { unit }).unwrap();
    for _ in 0..339 {
        world.step().unwrap();
    }
    assert_eq!(world.courier_load(plane), Some(0));
    reject(world.clone(), |p| p.deliveries.alter_hold(plane, 500, None));
    reject(world.clone(), |p| {
        p.deliveries.alter_hold(plane, 0, Some((depot, 40)))
    });
    reject(world.clone(), |p| {
        p.deliveries.alter_hold(plane, 0, Some((gun, 1)))
    });
    reject(world.clone(), |p| {
        p.deliveries.alter_hold(unit, 0, Some((depot, 1)))
    });
    world.step().unwrap();
    let mut full = restored_world(&world);
    assert_eq!(full.courier_load(plane), Some(500));
    for _ in 0..30 {
        world.step().unwrap();
    }
    let delivered = restored_world(&world);
    assert_eq!(delivered.courier_load(plane), Some(466));
    reject(delivered.clone(), |p| {
        p.deliveries.alter_hold(plane, 467, None)
    });
    reject(delivered.clone(), |p| {
        p.deliveries.alter_hold(plane, 501, None)
    });
    reject(delivered.clone(), |p| p.deliveries.alter_refill(gun, 16, 1));
    reject(delivered.clone(), |p| {
        p.deliveries.alter_refill(gun, u64::MAX, 0)
    });
    reject(delivered.clone(), |p| {
        p.deliveries.alter_refill(other, 1, 0)
    });

    // Even after losing the depot and factories, a full aircraft can
    // bring an otherwise dry defense back into the fight.
    for id in [depot, unit, other] {
        full.units.remove(&id);
    }
    full.units
        .get_mut(&gun)
        .unwrap()
        .belt
        .as_mut()
        .unwrap()
        .remaining = 0;
    let enemy = full.unit_at(TARGET).unwrap().id;
    full.units.get_mut(&enemy).unwrap().combat.weapon = None;
    assert!(!full.aviation_stalemate());
    full.placed_products
        .as_mut()
        .unwrap()
        .deliveries
        .alter_hold(plane, 1, None);
    assert!(full.aviation_stalemate());
}

#[test]
fn reloading_twin_rockets_does_not_erase_the_last_volley_in_flight() {
    let (mut w, unit, _) = opening(true);
    let gun = w.unit_at(TOWER).unwrap().id();
    let depot = w.unit_at(DEPOT).unwrap().id();
    let tower = w.units.get_mut(&gun).unwrap();
    let weapon = tower.combat.weapon.as_mut().unwrap();
    weapon.effect = Effect::PointRocket(RocketKind::Updated);
    weapon.delay = 5;
    tower.load_placed_belt();
    let plane = UnitId::new(w.last_issued() + 1).unwrap();
    w.issue(LC, Command::ProduceCourier { unit }).unwrap();
    // Let the aircraft start loading on tick 307. The tower fires on
    // ticks 1, 12, ..., 375, one tick before the completed handoff.
    w.issue(
        LC,
        Command::Power {
            unit: depot,
            enabled: false,
        },
    )
    .unwrap();
    for _ in 0..306 {
        w.step().unwrap();
    }
    w.issue(
        LC,
        Command::Power {
            unit: depot,
            enabled: true,
        },
    )
    .unwrap();
    for _ in 0..70 {
        w.step().unwrap();
    }
    assert_eq!(w.tick(), 376);
    assert_eq!(w.courier_load(plane), Some(430));
    assert_eq!(w.units[&gun].placed_ammo(), Some((90, 90)));
    assert_eq!(w.projectile_trails().count(), 1);
    let mut copy = restored_world(&w);
    for _ in 0..10 {
        copy.step().unwrap();
        w.step().unwrap();
        assert_eq!(copy.snapshot(), w.snapshot());
    }
}

fn interrupt_tank_service(w: &World, tank: UnitId, plane: UnitId) {
    assert_eq!(
        w.supply_landing(LC, plane, tank),
        Some(w.unit(plane).unwrap().pos())
    );
    let mut moving = w.clone();
    let to = Pos { x: 4, y: 2 };
    moving.issue(LC, Command::Move { unit: tank, to }).unwrap();
    // Even this single step stays within reach. Neither paying for the
    // step nor arriving should count toward the interrupted transfer.
    for _ in 0..2 {
        moving.step().unwrap();
        assert!(
            moving
                .courier_service(plane)
                .is_none_or(|(id, _, _)| id != tank)
        );
    }
    let mut moving = restored_world(&moving);
    assert_eq!(moving.units[&tank].pos(), to);
    for _ in 0..3 {
        moving.step().unwrap();
    }
    assert_eq!(moving.courier_load(plane), Some(500));
    assert_eq!(moving.units[&tank].placed_ammo(), Some((97, 100)));
}

#[test]
fn tower_interchange_mobileammo() {
    let (mut w, first, second) = opening(true);
    let ground = w
        .placed_products
        .as_mut()
        .unwrap()
        .by_slot
        .get_mut(&LC.0)
        .unwrap();
    ground.capacity = Some(100);
    ground.dual = true;
    ground.product.combat.weapon = Some(Weapon {
        effect: Effect::Traced,
        burst_hold: Some(0),
        range: 8.into(),
        delay: 20,
        ..Weapon::test_gun()
    });
    let target = w.unit_at(TARGET).unwrap().id();
    w.configure_aviation(target, Some(false), AirWeapon::None)
        .unwrap();
    let tank = UnitId::new(w.last_issued() + 1).unwrap();
    let plane = UnitId::new(w.last_issued() + 2).unwrap();
    let parked = Pos { x: 4, y: 3 };
    let attack = Command::Attack { unit: tank, target };
    let game = Session::new(w.clone(), 2).unwrap().with_fog().unwrap();
    let end = crate::interchange::mission_with_orders(game, "mobileammo", 365, |game| {
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        let now = game.world();
        assert!(now.matches_skirmish_placements(&w));
        let order = match now.tick() {
            0 => Some((LC, Command::ProduceCourier { unit: first })),
            5 => Some((LC, Command::Produce { unit: second })),
            15 => {
                let game = resume(game);
                let u = &game.world().units[&tank];
                assert!(u.shared_anti_air());
                assert_eq!(u.placed_ammo(), Some((100, 100)));
                Some((
                    LC,
                    Command::Move {
                        unit: tank,
                        to: parked,
                    },
                ))
            }
            310 => {
                assert_eq!(now.units[&tank].pos(), parked);
                Some((LC, attack))
            }
            330 => Some((
                Player(1),
                Command::Move {
                    unit: target,
                    to: Pos { x: 9, y: 1 },
                },
            )),
            365 => {
                // The tank is closer than the depleted tower. It fires
                // again while standing still through the handoff.
                assert_eq!(now.units[&tank].command(), Some(attack));
                assert_eq!(now.units[&tank].placed_ammo(), Some((97, 100)));
                assert_eq!(now.courier_load(plane), Some(500));
                assert_eq!(now.courier_service(plane), Some((tank, 25, 30)));
                // A takeover on the last turn of service must preserve
                // both the transfer and the tank's active attack.
                let mut taken = now.clone();
                assert!(takeover_turn(&mut taken).iter().all(|&cmd| cmd == attack));
                assert_eq!(taken.units[&tank].command(), Some(attack));
                assert_eq!(taken.units[&tank].placed_ammo(), Some((100, 100)));
                assert_eq!(taken.units[&tank].reload_ticks(), 5);
                assert_eq!(taken.courier_load(plane), Some(497));
                interrupt_tank_service(now, tank, plane);
                None
            }
            370 => {
                let restored = resume(game);
                let u = &restored.world().units[&tank];
                assert_eq!(u.placed_ammo(), Some((100, 100)));
                assert_eq!(u.reload_ticks(), 5);
                assert_eq!(restored.world().courier_load(plane), Some(497));
                None
            }
            _ => None,
        };
        if let Some((owner, command)) = order {
            let next = game.next_sequences()[usize::from(owner.0)];
            let mut source = OrderSource::new(MachineId(owner.0), next).unwrap();
            assert!(host.submit(source.issue(command).unwrap()).unwrap());
        }
        let turn = host.seal().unwrap();
        // The same belt pays for the ground hit and the next shot after liftoff.
        if matches!(now.tick(), 310 | 330) {
            let air = now.tick() == 330;
            let mut probe = game.fork();
            probe.capture_frames();
            probe.advance(turn.clone()).unwrap();
            let hit = probe.frame(if air { 2 } else { 0 });
            assert_eq!(hit.units[&target].airborne(), air);
            assert!(hit.shots().contains(&(parked, TARGET)));
            assert_eq!(
                hit.units[&tank].placed_ammo(),
                Some((if air { 98 } else { 99 }, 100))
            );
        }
        turn
    });
    let end = resume(&end);
    assert_eq!(end.world().units[&tank].placed_ammo(), Some((99, 100)));
    assert_eq!(end.world().courier_load(plane), Some(497));
}
