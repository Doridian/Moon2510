use super::*;

#[test]
fn grid_kind_tags_are_unique_and_closed() {
    for kind in [
        GridKind::EdPlant,
        GridKind::EdTower,
        GridKind::UcsPlant,
        GridKind::UcsReactor,
        GridKind::UcsRelay,
        GridKind::UcsTower,
        GridKind::UcsTriple,
        GridKind::UcsQuad,
        GridKind::EdHeavy,
        GridKind::EdSupply,
        GridKind::UcsSupply,
    ] {
        assert_eq!(GridKind::decode(kind as u8), Some(kind));
    }
    assert!((11..=u8::MAX).all(|tag| GridKind::decode(tag).is_none()));
}

#[test]
fn grid_site_binds_the_opening_and_rejects_impossible_plant_state() {
    let land = Land::flat(16, 16).unwrap();
    let mut world = World::new(land.clone(), 12);
    let site = GridSite {
        kind: GridKind::EdPlant,
        footprint: GridKind::EdPlant.footprint(0).unwrap(),
        parent: None,
    };
    let id = world
        .spawn_grid_site(Player(0), Pos { x: 4, y: 4 }, site, Combat::STOCK, 100)
        .unwrap();
    let bytes = world.snapshot();
    let restored = World::restore(land.clone(), &bytes).unwrap();
    assert_eq!(restored.snapshot(), bytes);
    assert!(restored.matches_skirmish_placements(&world));

    for (changed, reload) in [
        (site, 1),
        (
            GridSite {
                parent: Some(Pos { x: 4, y: 5 }),
                ..site
            },
            0,
        ),
        (
            GridSite {
                kind: GridKind::UcsTower,
                ..site
            },
            0,
        ),
    ] {
        let mut forged = world.clone();
        forged.units.get_mut(&id).unwrap().role = Role::Grid(changed, reload);
        assert!(World::restore(land.clone(), &forged.snapshot()).is_err());
    }

    // A valid left-facing mask can still extend past the west edge.
    let unit = world.units.get_mut(&id).unwrap();
    unit.pos.x = 0;
    unit.role = Role::Grid(
        GridSite {
            footprint: GridKind::EdPlant.footprint(192).unwrap(),
            ..site
        },
        0,
    );
    assert!(World::restore(land, &world.snapshot()).is_err());
}

#[test]
fn grid_reactor_cannot_migrate_between_nearby_plants_on_resume() {
    let land = Land::flat(16, 16).unwrap();
    let mut opening = World::new(land.clone(), 12);
    let a = Pos { x: 6, y: 7 };
    let b = Pos { x: 10, y: 9 };
    for (at, angle) in [(a, 192), (b, 64)] {
        let plant = GridSite {
            kind: GridKind::UcsPlant,
            footprint: GridKind::UcsPlant.footprint(angle).unwrap(),
            parent: None,
        };
        opening
            .spawn_grid_site(Player(0), at, plant, Combat::STOCK, 100)
            .unwrap();
    }
    let reactor = GridSite {
        kind: GridKind::UcsReactor,
        footprint: GridKind::UcsReactor.footprint(0).unwrap(),
        parent: Some(a),
    };
    let id = opening
        .spawn_grid_site(Player(0), Pos { x: 8, y: 8 }, reactor, Combat::STOCK, 100)
        .unwrap();
    let mut restored = World::restore(land, &opening.snapshot()).unwrap();
    assert_eq!(restored.unit(id).unwrap().grid_site(), Some(reactor));
    assert!(restored.matches_skirmish_placements(&opening));

    // Both anchors are legal. Only the original one matches the map.
    let Role::Grid(site, _) = &mut restored.units.get_mut(&id).unwrap().role else {
        unreachable!()
    };
    site.parent = Some(b);
    assert!(restored.placed_grid_site(restored.unit(id).unwrap()));
    assert!(!restored.matches_skirmish_placements(&opening));
    assert!(!opening.matches_skirmish_placements(&restored));
}
