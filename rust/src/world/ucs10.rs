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
    world
        .spawn_profile(human, Pos { x: 6, y: 12 }, armed, 100)
        .unwrap();
    world
        .spawn_profile(human, Pos { x: 9, y: 12 }, kit.builder, 100)
        .unwrap();
    let points = [(3, 27), (26, 27), (6, 3), (21, 3), (16, 14)].map(|(x, y)| Pos { x, y });
    let game = crate::session::Session::start_ucs10(world, kit, [armed; 4], points)
        .unwrap()
        .with_fog()
        .unwrap();
    let end = crate::interchange::mission(game, "coalitionfinal", 5995);
    assert_eq!(end.next_sequences().len(), 4);
    assert_eq!(
        end.world()
            .units()
            .filter(|u| end.world().ucs9_arrival(u).is_some())
            .count(),
        4
    );
}
