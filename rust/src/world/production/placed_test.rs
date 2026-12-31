use crate::parameters::placed_factory_shape;
use crate::world::*;
use std::collections::BTreeMap;

const ED: Player = Player(0);
const LC: Player = Player(1);

fn product(owner: Player) -> PlacedProduct {
    let hover = owner == LC;
    let travel = if hover {
        Travel::Amphibious {
            straight: 2,
            rough: 3,
            paved: 0,
            shore: 0,
            shallow: 3,
            deep: 4,
        }
    } else {
        Travel::vehicle(3)
    };
    PlacedProduct {
        capacity: None,
        side: if hover { 3 } else { 2 },
        ids: if hover {
            [0x30001, 0x40001]
        } else {
            [0x10001, 0x20001]
        },
        product: Product {
            combat: Combat {
                travel,
                max_hp: if hover { 120 } else { 200 },
                weapon: Some(Weapon {
                    damage: if hover { 12 } else { 35 },
                    ..Weapon::test_gun()
                }),
                ..Combat::STOCK
            },
            price: if hover { 359 } else { 211 },
            ticks: if hover { 7 } else { 4 },
        },
        dual: hover,
        repair: if hover { 3 } else { 0 },
    }
}

fn corner_factories(w: &mut World) -> (UnitId, UnitId) {
    // Both anchors lie in the southeast corner. The first exit is north
    // of the northwest tile, outside the anchor's immediate neighbors.
    let red = w
        .spawn_placed_factory(
            ED,
            Pos { x: 3, y: 4 },
            placed_factory_shape("EDBFA", 192).unwrap(),
        )
        .unwrap();
    let blue = w
        .spawn_placed_factory(
            LC,
            Pos { x: 12, y: 4 },
            placed_factory_shape("LCBBF", 192).unwrap(),
        )
        .unwrap();
    (red, blue)
}

fn install(w: &mut World) {
    let plant = GridSite {
        kind: GridKind::EdPlant,
        footprint: GridKind::EdPlant.footprint(64).unwrap(),
        parent: None,
    };
    w.spawn_grid_site(ED, Pos { x: 1, y: 12 }, plant, Combat::STOCK, 100)
        .unwrap();
    let controller = LcSite {
        footprint: Footprint::decode(0xc000).unwrap(),
        kind: 2,
        panels: 10,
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
        generation: 100,
        ..controller
    };
    w.spawn_lc_site(LC, Pos { x: 11, y: 11 }, controller, Combat::STOCK, 100)
        .unwrap();
    w.spawn_lc_site(LC, Pos { x: 14, y: 11 }, panel, Combat::STOCK, 100)
        .unwrap();
    w.set_placed_products(BTreeMap::from([(ED.0, product(ED)), (LC.0, product(LC))]))
        .unwrap();
    for u in w.units().filter(|u| u.building().is_some()) {
        assert_eq!(w.can_switch_power(u.id()), u.is_factory());
        assert!(w.powered(u.id()));
    }
}

fn restore(w: &World) -> World {
    let save = w.snapshot();
    let copy = World::restore(w.land().clone(), &save).unwrap();
    assert_eq!(copy.snapshot(), save);
    copy
}

#[test]
fn orders_refunds_and_repeat_use_the_factory_owners_product() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let first = w.spawn_factory(ED, Pos { x: 3, y: 4 }).unwrap();
    let second = w.spawn_factory(LC, Pos { x: 12, y: 4 }).unwrap();
    install(&mut w);
    assert_eq!(
        w.spawn_factory(ED, Pos { x: 3, y: 10 }),
        Err(Error::WrongUnitType)
    );
    for (owner, enemy, unit) in [(ED, LC, first), (LC, ED, second)] {
        let plan = product(owner).product;
        assert_eq!(w.credits(owner), 600);
        assert_eq!(w.vehicle_ticks(unit), plan.ticks);
        assert_eq!(w.vehicle_cost(unit), plan.price);
        assert_eq!(
            w.factory_profile(owner, unit).unwrap().hp,
            plan.combat.max_hp
        );
        assert_eq!(w.factory_profile(enemy, unit), None);
        assert_eq!(
            w.issue(enemy, Command::Produce { unit }),
            Err(Error::WrongOwner)
        );
        w.issue(
            owner,
            Command::RepeatProduction {
                unit,
                enabled: true,
            },
        )
        .unwrap();
    }
    for _ in 0..2 {
        w.issue(ED, Command::Produce { unit: first }).unwrap();
    }
    w.step().unwrap();
    assert_eq!(w.credits(ED), 178);
    assert_eq!(w.credits(LC), 241);
    assert_eq!(w.unit(second).unwrap().production(), Some((1, 6)));
    assert_eq!(
        w.issue(LC, Command::Produce { unit: second }),
        Err(Error::InsufficientCredits)
    );
    w.issue(ED, Command::CancelProduction { unit: first })
        .unwrap();
    assert_eq!(w.unit(first).unwrap().production(), Some((1, 3)));
    assert_eq!(w.credits(ED), 389);
    assert_eq!(w.potential_credits(ED), 600);
    assert_eq!(w.potential_credits(LC), 600);
    let mut resumed = restore(&w);
    for _ in 1..10 {
        w.step().unwrap();
        resumed.step().unwrap();
        assert_eq!(resumed.snapshot(), w.snapshot());
        if w.tick() == 4 {
            let reject = |mutate: fn(&mut Unit)| {
                let mut early = w.clone();
                mutate(
                    early
                        .units
                        .values_mut()
                        .find(|u| u.building().is_none())
                        .unwrap(),
                );
                assert!(World::restore(w.land().clone(), &early.snapshot()).is_err());
            };
            reject(|u| {
                let Role::Vehicle { reload, .. } = &mut u.role else {
                    unreachable!()
                };
                *reload = 1;
            });
            reject(|u| u.hp = 1);
            reject(|u| u.pos = Pos { x: 14, y: 14 });
        }
    }
    // ED can afford one repeat. LC must wait for more credits.
    assert_eq!(w.credits(ED), 178);
    assert_eq!(w.credits(LC), 241);
    for (owner, factory, count) in [(ED, first, 2), (LC, second, 1)] {
        assert_eq!(w.unit(factory).unwrap().production(), Some((0, 0)));
        assert!(w.repeat_production(factory));
        let vehicles: Vec<_> = w
            .units()
            .filter(|u| u.player() == owner && u.building().is_none())
            .collect();
        assert_eq!(vehicles.len(), count);
        let placed = product(owner);
        for vehicle in vehicles {
            assert_eq!(vehicle.combat, placed.product.combat);
            assert_eq!(vehicle.hp(), placed.product.combat.max_hp);
            assert_eq!(vehicle.shared_anti_air(), placed.dual);
            assert_eq!(vehicle.self_repair(), placed.repair);
            assert!(!vehicle.arena_gun());
            assert_eq!(w.factory_profile(owner, vehicle.id()), None);
        }
    }
    restore(&w);
}

#[test]
fn a_factory_can_produce_a_hovercraft_across_a_stock_island_draw() {
    // A four-tile-wide channel splits a 16x16 map from edge to edge.
    const AREA: usize = 16 * 16;
    let mut bytes = vec![0; 32 + 7 * AREA + 4];
    bytes[0] = 16;
    bytes[4] = 16;
    for y in 0..16 {
        for x in 6..10 {
            let i = 32 + 5 * AREA + 4 + 2 * (y * 16 + x);
            bytes[i] = 100;
        }
    }
    let mut w = World::new(Land::parse(&bytes, None).unwrap(), 12);
    let first = w.spawn_factory(ED, Pos { x: 2, y: 7 }).unwrap();
    let second = w.spawn_factory(LC, Pos { x: 13, y: 7 }).unwrap();
    let water = Pos { x: 8, y: 6 };
    assert!(w.separated_by_water());
    install(&mut w);
    assert!(!w.stock_skirmish());
    assert!(!w.stock_skirmish_art());
    assert!(!w.finished());
    let rally = |unit| Command::Rally {
        unit,
        to: Some(water),
    };
    assert_eq!(w.issue(ED, rally(first)), Err(Error::Blocked));
    w.issue(LC, rally(second)).unwrap();
    w.issue(LC, Command::Produce { unit: second }).unwrap();
    let mut w = restore(&w);
    assert!(!w.finished());
    for _ in 0..32 {
        w.step().unwrap();
    }
    let craft = w.unit_at(water).unwrap();
    assert_eq!(craft.player(), LC);
    assert_eq!(craft.combat, product(LC).product.combat);
    assert!(!w.standable(water));
    assert!(w.can_stand(craft, water));
    restore(&w);
}

#[test]
fn sunlight_interrupts_a_paid_queue_without_changing_the_owner_switch() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let red = w.spawn_factory(ED, Pos { x: 3, y: 4 }).unwrap();
    let blue = w.spawn_factory(LC, Pos { x: 12, y: 4 }).unwrap();
    install(&mut w);
    // One panel just covers the factory at full daylight. Production
    // sees the new phase on the fourth tick, leaving four ticks to go.
    w.tick = 85 * 64 - 4;
    w.issue(LC, Command::Produce { unit: blue }).unwrap();
    for _ in 0..4 {
        w.step().unwrap();
    }
    assert_eq!(w.solar_percent(), 96);
    assert!(w.powered(red));
    assert!(w.power_enabled(blue));
    assert!(!w.powered(blue));
    assert_eq!(w.unit(blue).unwrap().production(), Some((1, 4)));
    assert_eq!(
        w.issue(LC, Command::Produce { unit: blue }),
        Err(Error::NoPower)
    );
    let mut w = restore(&w);
    // No storage or other loads. Skip to one tick before full sunlight.
    w.tick = 255 * 64 - 2;
    w.step().unwrap();
    assert!(w.power_enabled(blue));
    assert!(!w.powered(blue));
    assert_eq!(w.unit(blue).unwrap().production(), Some((1, 4)));
    for _ in 0..4 {
        w.step().unwrap();
    }
    assert!(w.powered(blue));
    assert_eq!(w.unit(blue).unwrap().production(), Some((0, 0)));
    assert!(w.units().any(|u| product(LC).matches(u)));
    assert_eq!(w.credits(LC), 241);
    restore(&w);
}

#[test]
fn an_occupied_factory_corner_can_be_hit_beyond_anchor_range() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let (_, target) = corner_factories(&mut w);
    let corner = Pos { x: 10, y: 2 };
    let from = Pos { x: 7, y: 2 };
    let gun = product(ED).product.combat;
    assert_eq!(w.spawn_profile(ED, corner, gun, 100), Err(Error::Occupied));
    let unit = w.spawn_profile(ED, from, gun, 100).unwrap();
    install(&mut w);
    let mut w = restore(&w);
    let factory = w.unit_at(corner).unwrap();
    assert_eq!(factory.id(), target);
    assert!(!gun.weapon.unwrap().range.includes(from, factory.pos()));
    let hp = factory.hp();
    w.issue(ED, Command::Attack { unit, target }).unwrap();
    w.step().unwrap();
    assert_eq!(w.shots(), &[(from, corner)]);
    assert!(w.unit(target).unwrap().hp() < hp);
    restore(&w);
}

#[test]
fn placed_factory_design_interchange() {
    use crate::session::Session;
    use crate::turns::{Host, MachineId, OrderSource};
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let (red, blue) = corner_factories(&mut w);
    install(&mut w);
    assert!(w.spawn(ED, Pos { x: 7, y: 5 }).is_err());
    assert!(w.spawn_factory(ED, Pos { x: 8, y: 5 }).is_err());
    let initial = w.clone();
    let session = Session::new(w, 2).unwrap().with_fog().unwrap();
    let end = crate::interchange::mission_with_orders(session, "placedfactory", 10, |game| {
        let world = game.world();
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        let mut submit = |owner: Player, command| {
            let mut source = OrderSource::new(
                MachineId(owner.0),
                game.next_sequences()[usize::from(owner.0)],
            )
            .unwrap();
            assert!(host.submit(source.issue(command).unwrap()).unwrap());
        };
        if world.tick() == 0 {
            for (owner, unit) in [(ED, red), (LC, blue)] {
                submit(owner, Command::Produce { unit });
            }
        } else {
            assert!(world.matches_skirmish_placements(&initial));
            assert_eq!(world.credits(ED), 389);
            assert_eq!(world.credits(LC), 241);
            assert_eq!(world.power_enabled(blue), world.tick() != 10);
            assert_eq!(world.powered(blue), world.tick() != 10);
            if matches!(world.tick(), 5 | 10) {
                assert_eq!(world.unit(blue).unwrap().production(), Some((1, 2)));
                assert_eq!(world.units().count(), initial.units().count() + 1);
                submit(
                    LC,
                    Command::Power {
                        unit: blue,
                        enabled: world.tick() == 10,
                    },
                );
            } else {
                assert_eq!(world.unit(blue).unwrap().production(), Some((0, 0)));
                assert_eq!(world.units().count(), initial.units().count() + 2);
            }
        }
        host.seal().unwrap()
    });
    let world = restore(end.world());
    for (owner, id, cells, exit) in [
        (ED, red, 4, Pos { x: 2, y: 2 }),
        (LC, blue, 9, Pos { x: 10, y: 1 }),
    ] {
        let factory = world.unit(id).unwrap();
        assert_eq!(factory.tiles().count(), cells);
        let corner = factory.tiles().next().unwrap();
        assert_eq!(world.unit_at(corner).unwrap().id(), id);
        assert!(!factory.occupies(exit));
        let launched = world
            .units()
            .find(|u| u.player == owner && u.building().is_none())
            .unwrap();
        assert!(product(owner).matches(launched));
        assert_eq!(launched.pos(), exit);
        let mut overlap = world.clone();
        overlap.units.get_mut(&launched.id).unwrap().pos = corner;
        assert!(World::restore(world.land().clone(), &overlap.snapshot()).is_err());
        let mut forged = world.clone();
        forged.units.get_mut(&launched.id).unwrap().self_repair ^= 1;
        assert!(World::restore(world.land().clone(), &forged.snapshot()).is_err());
    }
}

#[test]
fn idle_guard_applies_to_reinforcements_only_after_the_launch_tick() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let (factory, _) = corner_factories(&mut w);
    let target = w
        .spawn_profile(LC, Pos { x: 4, y: 2 }, Combat::STOCK, 100)
        .unwrap();
    install(&mut w);
    w.issue(ED, Command::GuardIdle { enabled: true }).unwrap();
    w.issue(ED, Command::Produce { unit: factory }).unwrap();
    let mut w = restore(&w);
    let full = w.unit(target).unwrap().hp();
    for _ in 0..4 {
        w.step().unwrap();
        assert!(w.shots().is_empty());
        assert_eq!(w.unit(target).unwrap().hp(), full);
    }
    let exit = Pos { x: 2, y: 2 };
    let vehicle = w.unit_at(exit).unwrap().id();
    let mut w = restore(&w);
    w.step().unwrap();
    assert_eq!(w.shots(), [(exit, Pos { x: 4, y: 2 })]);
    assert_eq!(w.unit(target).unwrap().hp(), full - 35);
    assert_eq!(restore(&w).unit(vehicle).unwrap().pos(), exit);
}

#[test]
fn sixty_paid_cannon_shots_then_empty_orders_survive_restore() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let (factory, _) = corner_factories(&mut w);
    let target = w
        .spawn_profile(
            LC,
            Pos { x: 4, y: 2 },
            Combat {
                max_hp: 3000,
                ..Combat::STOCK
            },
            100,
        )
        .unwrap();
    install(&mut w);
    let ed = w
        .placed_products
        .as_mut()
        .unwrap()
        .by_slot
        .get_mut(&ED.0)
        .unwrap();
    ed.capacity = Some(60);
    let gun = ed.product.combat.weapon.as_mut().unwrap();
    gun.effect = Effect::Traced;
    gun.burst_hold = Some(0);
    gun.delay = 5;
    let tank = UnitId::new(w.last_issued() + 1).unwrap();
    w.issue(ED, Command::Produce { unit: factory }).unwrap();
    for _ in 0..4 {
        w.step().unwrap();
    }
    let mut w = restore(&w);
    assert_eq!(w.units[&tank].placed_ammo(), Some((60, 60)));
    let bad = |mut copy: World, change: fn(&mut Unit)| {
        change(copy.units.get_mut(&tank).unwrap());
        assert!(matches!(
            World::restore(copy.land().clone(), &copy.snapshot()),
            Err(Error::InvalidSnapshot)
        ));
    };
    bad(w.clone(), |u| u.belt = None);
    bad(w.clone(), |u| u.belt = Some(Belt::full(100)));
    bad(w.clone(), |u| u.belt.as_mut().unwrap().remaining = 59);
    w.issue(ED, Command::Attack { unit: tank, target }).unwrap();
    w.step().unwrap();
    assert_eq!(w.units[&tank].placed_ammo(), Some((59, 60)));
    bad(w.clone(), |u| u.kills = 2);
    for _ in 0..680 {
        w.step().unwrap();
    }
    let mut w = restore(&w);
    assert_eq!(w.units[&tank].placed_ammo(), Some((0, 60)));
    assert_eq!(w.units[&target].hp(), 900);
    let to = Pos { x: 1, y: 1 };
    w.issue(ED, Command::Move { unit: tank, to }).unwrap();
    for _ in 0..12 {
        w.step().unwrap();
    }
    let resumed = restore(&w);
    assert_eq!(resumed.units[&tank].pos(), to);
    assert_eq!(resumed.units[&target].hp(), 900);
}
