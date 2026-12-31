use super::*;

fn opening() -> (World, UnitId, UnitId) {
    let mut world = World::new(Land::flat(16, 16).unwrap(), 12);
    let combat = Combat {
        weapon: Some(Weapon {
            effect: Effect::Traced,
            burst_hold: Some(0),
            range: 8.into(),
            delay: 20,
            ..Weapon::test_gun()
        }),
        ..Combat::STOCK
    };
    let tower = world
        .spawn_tower(Player(0), Pos { x: 4, y: 6 }, combat, 100)
        .unwrap();
    let site = GridSite {
        kind: GridKind::EdTower,
        footprint: Footprint::SINGLE,
        parent: None,
    };
    let idle = world
        .spawn_grid_site(Player(1), Pos { x: 8, y: 6 }, site, combat, 100)
        .unwrap();
    (world, tower, idle)
}

fn belt(capacity: u8, remaining: u8) -> Belt {
    Belt {
        capacity,
        remaining,
    }
}

#[test]
fn placed_belt_restores_a_launch_and_rejects_forged_counts() {
    let (opening, tower, idle) = opening();
    let restore = |w: &World| World::restore(w.land().clone(), &w.snapshot());
    let mut world = restore(&opening).unwrap();
    world.step().unwrap();
    let resumed = restore(&world).unwrap();
    assert_eq!(resumed.snapshot(), world.snapshot());
    assert!(resumed.matches_skirmish_placements(&opening));
    assert_eq!(resumed.unit(tower).unwrap().belt.unwrap().remaining, 199);
    assert_eq!(resumed.unit(idle).unwrap().belt.unwrap().remaining, 100);

    for (id, state) in [
        (tower, None),
        (tower, Some(belt(100, 100))),
        (idle, Some(belt(200, 200))),
        (tower, Some(belt(200, 201))),
        (tower, Some(belt(200, 199))),
    ] {
        let mut forged = opening.clone();
        forged.units.get_mut(&id).unwrap().belt = state;
        assert!(restore(&forged).is_err());
    }
    for remaining in [198, 200] {
        let mut forged = resumed.clone();
        forged.units.get_mut(&tower).unwrap().belt = Some(belt(200, remaining));
        assert!(restore(&forged).is_err());
    }
}

#[test]
fn exhausted_belt_and_unlimited_gun_are_distinct() {
    let (mut world, id, _) = opening();
    let unit = world.units.get_mut(&id).unwrap();
    unit.belt = Some(belt(200, 0));
    let mut bytes = Vec::new();
    unit.write_belt(&mut bytes);
    assert_eq!(bytes, [200, 0]);
    let mut reader = Reader(&bytes);
    assert_eq!(reader.belt(unit.combat).unwrap().unwrap().remaining, 0);
    assert!(reader.0.is_empty());
    assert!(Reader(&bytes[..1]).belt(unit.combat).is_err());

    bytes.clear();
    unit.belt = None;
    unit.write_belt(&mut bytes);
    assert_eq!(bytes, [0]);
    assert!(Reader(&bytes).belt(unit.combat).unwrap().is_none());
}

#[test]
fn lc_rocket_capacity_must_match_the_opening_even_when_both_sizes_are_valid() {
    let mut opening = World::new(Land::flat(16, 16).unwrap(), 12);
    let site = crate::world::LcSite {
        footprint: Footprint::SINGLE,
        kind: 0,
        guns: 2,
        generation: 0,
        demand: 0,
        panels: 0,
        battery_room: 0,
        loading_ticks: 0,
        sale_ticks: 0,
    };
    let combat = Combat {
        weapon: Some(Weapon {
            effect: Effect::PointRocket(RocketKind::Original),
            burst_hold: Some(0),
            range: 8.into(),
            delay: 20,
            ..Weapon::test_gun()
        }),
        ..Combat::STOCK
    };
    let id = opening
        .spawn_lc_site(Player(0), Pos { x: 4, y: 4 }, site, combat, 100)
        .unwrap();
    let mut other = opening.clone();
    opening.set_placed_belt(id, 90).unwrap();
    other.set_placed_belt(id, 100).unwrap();
    for (world, different) in [(&opening, &other), (&other, &opening)] {
        let copy = World::restore(world.land().clone(), &world.snapshot()).unwrap();
        assert!(copy.matches_skirmish_placements(world));
        assert!(!copy.matches_skirmish_placements(different));
    }
}
