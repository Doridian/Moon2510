//! Check a four-machine recording across the first timed wave.
use super::*;

#[test]
#[ignore = "release cross-platform campaign replay"]
fn coalitionfinal_interchange() {
    let mut world = World::new(Land::flat(32, 32).unwrap(), 12);
    let r = crate::world::tests::builder_recipe();
    let kit = ConquestKit {
        plant: r.plan(Building::PowerPlant),
        factory: r.plan(Building::Factory),
        builder: r.carrier.combat,
        vehicle: r.vehicle,
        capacity: 500,
        reach: 12,
    };
    let armed = Combat {
        weapon: Some(Weapon::test_gun()),
        travel: Travel::Vehicle { straight: 5 },
        ..Combat::STOCK
    };
    let human = Player(1);
    for (p, x) in [(Player(0), 18), (Player(2), 4), (Player(3), 24)] {
        world
            .hostile_outpost(p, Pos { x, y: 3 }, false, Footprint::SINGLE)
            .unwrap();
    }
    for x in 3..10 {
        world
            .ucs7_facility(
                Pos { x, y: 5 },
                Building::PowerPlant,
                kit.plant.combat,
                Footprint::SINGLE,
            )
            .unwrap();
    }
    for x in 3..18 {
        world
            .ucs7_facility(
                Pos { x, y: 8 },
                Building::Factory,
                kit.factory.combat,
                Footprint::SINGLE,
            )
            .unwrap();
    }
    let plane = world
        .spawn_profile(
            human,
            Pos { x: 23, y: 27 },
            Combat {
                max_hp: 500,
                weapon: None,
                ..armed
            },
            100,
        )
        .unwrap();
    world
        .configure_aviation(plane, Some(false), AirWeapon::None)
        .unwrap();
    world
        .spawn_profile(human, Pos { x: 6, y: 12 }, armed, 100)
        .unwrap();
    world
        .spawn_profile(human, Pos { x: 9, y: 12 }, kit.builder, 100)
        .unwrap();
    let points = [(3, 27), (26, 27), (6, 3), (21, 3), (16, 14)].map(|(x, y)| Pos { x, y });
    let game =
        crate::session::Session::start_ucs10(world, kit, [armed; 4], points, Weapon::test_gun())
            .unwrap()
            .with_fog()
            .unwrap();
    // The aircraft crosses the second entry as the wave arrives and must
    // survive both the checkpoint and fire from the two missile launchers.
    let end = crate::interchange::mission_with_orders(game, "coalitionfinal", 5995, |g| {
        use crate::turns::{Host, MachineId, OrderSource};
        let mut host = Host::resume(g.next_turn(), g.next_sequences()).unwrap();
        match g.world().tick() {
            5975 => {
                let mut human = OrderSource::new(MachineId(1), g.next_sequences()[1]).unwrap();
                host.submit(
                    human
                        .issue(Command::Move {
                            unit: plane,
                            to: Pos { x: 31, y: 27 },
                        })
                        .unwrap(),
                )
                .unwrap();
            }
            5995 => assert!(g.world().unit(plane).unwrap().airborne()),
            6000 => {
                let w = g.world();
                let mut rebel = OrderSource::new(MachineId(0), g.next_sequences()[0]).unwrap();
                for u in w.units().filter(|u| w.ucs9_arrival(u).is_some()) {
                    assert_eq!(
                        u.can_attack(w.unit(plane).unwrap()),
                        w.ucs9_arrival(u).unwrap() >= 2
                    );
                    if u.anti_air_damage().is_some() {
                        host.submit(
                            rebel
                                .issue(Command::Attack {
                                    unit: u.id(),
                                    target: plane,
                                })
                                .unwrap(),
                        )
                        .unwrap();
                    }
                }
            }
            _ => {}
        }
        host.seal().unwrap()
    });
    assert!(end.world().unit(plane).unwrap().hp() < 500);
    let mut corrupt = end.world().clone();
    let launcher = corrupt
        .units()
        .find(|u| corrupt.ucs9_arrival(u) == Some(2))
        .unwrap()
        .id;
    corrupt.units.get_mut(&launcher).unwrap().air = Default::default();
    assert!(World::restore(corrupt.land().clone(), &corrupt.snapshot()).is_err());
    assert_eq!(end.next_sequences().len(), 4);
    assert_eq!(
        end.world()
            .units()
            .filter(|u| end.world().ucs9_arrival(u).is_some())
            .count(),
        4
    );
}
