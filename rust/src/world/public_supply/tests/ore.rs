use super::*;
use crate::skirmish::bot;

#[test]
fn tower_interchange_orehaul() {
    let (mut w, factory, _) = opening(false);
    let at = Pos { x: 1, y: 0 };
    w.land = w.land().clone().with_deposit(at.x, at.y, 100).into();
    let unit = w
        .spawn_profile(
            LC,
            Pos { x: 1, y: 2 },
            Combat {
                travel: Travel::vehicle(5),
                ..Combat::STOCK
            },
            100,
        )
        .unwrap();
    // Include the worker in the opening roster. The first combat unit
    // costs exactly the starting balance plus one full delivery.
    let table = w.placed_products.as_mut().unwrap();
    table.opening = unit.get();
    table.by_slot.get_mut(&LC.0).unwrap().product.price = 700;
    let harvest = Command::Harvest { unit, at };
    let game = Session::new(w, 2).unwrap().with_fog().unwrap();
    let end = crate::interchange::mission_with_orders(game, "orehaul", 15, |game| {
        let w = game.world();
        let worker = &w.units[&unit];
        let orders = bot(w, LC);
        assert_eq!(orders, bot(resume(game).world(), LC));
        assert_eq!(orders.contains(&harvest), w.tick() == 0);
        match w.tick() {
            0 => {
                assert!(w.fog_enabled() && w.visible(LC, at));
                assert_eq!(w.resources(at), 100);
                assert_eq!(w.credits(LC), 600);
            }
            10 | 15 => {
                // The deposit is already empty at the checkpoint, but
                // the inherited route still has a full load to deliver.
                assert_eq!(worker.command(), Some(harvest));
                assert_eq!(worker.cargo(), 100);
                assert_eq!(w.resources(at), 0);
                assert_eq!(w.income(LC), 0);
            }
            30 => {
                assert_eq!(worker.cargo(), 0);
                assert_eq!(w.income(LC), 100);
                assert_eq!(w.credits(LC), 700);
                assert!(orders.contains(&Command::Produce { unit: factory }));
            }
            _ => {}
        }
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        let mut source = OrderSource::new(MachineId(LC.0), game.next_sequences()[0]).unwrap();
        for order in orders {
            assert!(host.submit(source.issue(order).unwrap()).unwrap());
        }
        host.seal().unwrap()
    });
    let restored = resume(&end);
    let w = restored.world();
    assert_eq!((w.credits(LC), w.income(LC)), (0, 100));
    let tank = w.unit(UnitId::new(unit.get() + 1).unwrap()).unwrap();
    assert_eq!(tank.player(), LC);
    assert!(tank.can_attack_ground());
}
