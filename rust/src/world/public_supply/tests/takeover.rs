use super::*;
use crate::skirmish::bot;

#[test]
fn tower_interchange_takeover() {
    let (opening, unit, _) = opening(true);
    let depot = opening.unit_at(DEPOT).unwrap().id();
    let plane = UnitId::new(opening.last_issued() + 1).unwrap();
    let away = Pos { x: 5, y: 3 };
    let game = Session::new(opening, 2).unwrap().with_fog().unwrap();
    let end = crate::interchange::mission_with_orders(game, "takeover", 390, |game| {
        let w = game.world();
        let orders = match w.tick() {
            0 => vec![Command::ProduceCourier { unit }],
            // Leave before the first loading tick at the factory exit.
            300 => vec![Command::Move {
                unit: plane,
                to: away,
            }],
            335.. => bot(w, LC),
            _ => Vec::new(),
        };
        match w.tick() {
            315 | 350 => assert!(w.units[&plane].in_flight()),
            335 => {
                let craft = &w.units[&plane];
                assert_eq!(craft.pos(), away);
                assert_eq!(craft.flight_phase(), Some(FlightPhase::Grounded));
                assert_eq!(craft.command(), None);
                assert_eq!(w.courier_load(plane), Some(0));
                assert_eq!(w.courier_service(plane), None);
                let to = w.supply_landing(LC, plane, depot).unwrap();
                assert_ne!(to, away);
                assert!(orders.contains(&Command::Move { unit: plane, to }));
                assert_eq!(orders, bot(resume(game).world(), LC));
            }
            390 => {
                // The restored bot must leave the ongoing transfer alone.
                let (site, elapsed, needed) = w.courier_service(plane).unwrap();
                assert_eq!((site, needed), (depot, 40));
                assert!((1..needed).contains(&elapsed));
                assert_eq!(w.courier_load(plane), Some(0));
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
    assert_eq!(resume(&end).world().courier_load(plane), Some(500));
}
