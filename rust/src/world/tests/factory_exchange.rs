//! A checkpoint taken with the alternate tank on the map must permit
//! switching the line back without changing that tank's equipment.
use super::*;
use crate::session::Session;
use crate::turns::{Host, MachineId, OrderNo, OrderSource};

fn opening() -> Session {
    let mut w = world();
    for (slot, x) in [(RED, 3), (BLUE, 8), (Player(2), 13)] {
        w.spawn(slot, pos(x, 6)).unwrap();
    }
    let mut original = builder_recipe();
    original.vehicle.combat.travel = Travel::vehicle(2);
    w.set_installed_builders(original).unwrap();
    let mut alternate = original.vehicle;
    alternate.price = 600;
    alternate.ticks = 8;
    alternate.combat.weapon.as_mut().unwrap().damage = 120;
    w.select_factory_design([9 << 16, (13 << 16) + 1], alternate, false)
        .unwrap();
    w.split = Some(Box::new(Split::new(0b001, original)));
    Session::new(w, 3).unwrap().with_fog().unwrap()
}

fn tanks(w: &World) -> Vec<(UnitId, bool, u16)> {
    w.units()
        .filter(|u| u.player() == BLUE)
        .filter_map(|u| Some((u.id(), w.alternate_vehicle(u.id()), u.weapon_damage()?)))
        .collect()
}

#[test]
fn switched_factory_design_interchange() {
    let game = opening();
    let builder = game.world().unit_at(pos(8, 6)).unwrap().id();
    // Three initial builders, one plant and one factory precede the tanks.
    let first = UnitId::new(6).unwrap();
    let second = UnitId::new(7).unwrap();
    let end = crate::interchange::mission_with_orders(game, "factoryexchange", 20, |game| {
        let w = game.world();
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        let mut source = OrderSource::new(MachineId(BLUE.0), game.next_sequences()[1]).unwrap();
        let mut issue = |cmd| assert!(host.submit(source.issue(cmd).unwrap()).unwrap());
        assert_eq!(w.factory_slots(), 0b001);
        assert_eq!(w.factory_choice(RED), Some(true));
        assert_eq!(w.factory_choice(Player(2)), Some(false));
        match w.tick() {
            0 => issue(Command::Construct {
                unit: builder,
                building: Building::PowerPlant,
                at: pos(8, 5),
            }),
            5 => issue(Command::Construct {
                unit: builder,
                building: Building::Factory,
                at: pos(8, 7),
            }),
            t @ (10 | 20) => {
                let site = w.unit_at(pos(8, 7)).unwrap();
                assert_eq!(site.production(), Some((0, 0)));
                let unit = site.id();
                let alternate = t == 10;
                assert_eq!(w.factory_choice(BLUE), Some(!alternate));
                if t == 20 {
                    assert_eq!(tanks(w), [(first, true, 120)]);
                }
                // Both commands are committed in the same turn. The purchase
                // must use the newly selected price and launch delay.
                issue(Command::FactoryDesign { unit, alternate });
                issue(Command::Produce { unit });
            }
            15 => {
                assert_eq!(w.factory_choice(BLUE), Some(true));
                assert_eq!(w.credits(BLUE), 19_200);
                assert_eq!(w.unit_at(pos(8, 7)).unwrap().production(), Some((1, 3)));
                assert!(tanks(w).is_empty());
                let saved = game.save();
                let paid = Session::restore(w.land().clone(), &saved).unwrap();
                assert_eq!(paid.save(), saved);
            }
            _ => {}
        }
        host.seal().unwrap()
    });
    let saved = end.save();
    let restored = Session::restore(end.world().land().clone(), &saved).unwrap();
    assert_eq!(restored.save(), saved);
    assert_eq!(
        restored.next_sequences(),
        &[OrderNo(0), OrderNo(6), OrderNo(0)]
    );
    let w = restored.world();
    assert_eq!(w.factory_choice(BLUE), Some(false));
    assert_eq!(w.credits(BLUE), 18_150);
    assert_eq!(tanks(w), [(first, true, 120), (second, false, 200)]);
}
