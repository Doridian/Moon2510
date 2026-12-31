use super::*;
use crate::session::Session;
use crate::turns::{Host, MachineId, OrderSource};

const LC: Player = Player(0);
const EXIT: Pos = Pos { x: 3, y: 3 };

fn opening() -> (World, UnitId, UnitId) {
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
        generation: 200,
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
    w.spawn_profile(Player(1), Pos { x: 14, y: 14 }, combat, 100)
        .unwrap();
    let ground = PlacedProduct {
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
    let (opening, unit, other) = opening();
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
