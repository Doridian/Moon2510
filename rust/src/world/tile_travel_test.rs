use super::*;
use crate::mission::Bridge;

const OWNER: Player = Player(0);

fn p(x: u16, y: u16) -> Pos {
    Pos { x, y }
}

fn check(w: &World, id: UnitId, at: Pos, label: &str, ticks: Option<[u16; 2]>) {
    let info = w.known_travel(OWNER, id, at).unwrap();
    assert_eq!((info.terrain.label(), info.ticks), (label, ticks), "{at:?}");
}

#[test]
fn costs_follow_the_selected_hull_and_ignore_traffic() {
    let land = Land::arena().with_bridges(&[Bridge {
        entry: "deck".into(),
        x: 11,
        y: 4,
        facing: 0,
        height: 0x800,
        kind: 0,
    }]);
    let mut w = World::new(land, 12);
    let profile = Combat {
        travel: Travel::Amphibious {
            straight: 6,
            rough: 9,
            shallow: 8,
            deep: 13,
            paved: 0,
            shore: 0,
        },
        ..Combat::STOCK
    };
    let hover = w.spawn_profile(OWNER, p(16, 2), profile, 100).unwrap();
    let tank = w.spawn(OWNER, p(2, 2)).unwrap();
    check(&w, hover, p(16, 2), "GROUND", Some([6, 8]));
    check(&w, hover, p(15, 3), "ROUGH", Some([9, 12]));
    w.spawn(Player(1), p(15, 3)).unwrap();
    check(&w, hover, p(15, 3), "ROUGH", Some([9, 12]));
    check(&w, hover, p(8, 4), "SHORE", Some([8, 11]));
    check(&w, hover, p(9, 4), "SHALLOW", Some([8, 11]));
    check(&w, hover, p(10, 4), "DEEP", Some([13, 17]));
    check(&w, tank, p(10, 4), "DEEP", None);
    check(&w, hover, p(11, 4), "BRIDGE", Some([6, 8]));

    let mut lava = World::new(Land::arena().with_lava(true), 12);
    let hover = lava.spawn_profile(OWNER, p(16, 2), profile, 100).unwrap();
    check(&lava, hover, p(9, 4), "LAVA", None);
}

#[test]
fn cliff_requires_all_four_explored_corners_even_across_sight_cells() {
    // The only high point is in a fourth 4x4 sight cell.
    let mut bytes = vec![0; 32 + 7 * 256 + 4];
    bytes[0] = 16;
    bytes[4] = 16;
    bytes[32 + 2 * (4 * 16 + 4)] = 180;
    let mut w = World::new(Land::parse(&bytes, None).unwrap(), 12);
    let profile = Combat {
        sight: 0,
        ..Combat::STOCK
    };
    let tank = w.spawn_profile(OWNER, p(2, 3), profile, 100).unwrap();
    let scout = w.spawn_profile(OWNER, p(5, 3), profile, 100).unwrap();
    w.spawn_profile(OWNER, p(2, 4), profile, 100).unwrap();
    w.spawn(Player(1), p(12, 12)).unwrap();
    w.enable_fog().unwrap();
    for at in [p(3, 3), p(4, 3), p(3, 4)] {
        assert!(w.explored(OWNER, at));
    }
    assert!(!w.explored(OWNER, p(4, 4)));
    assert!(w.known_travel(OWNER, tank, p(3, 3)).is_none());
    w.issue(
        OWNER,
        Command::Move {
            unit: scout,
            to: p(5, 4),
        },
    )
    .unwrap();
    w.step().unwrap();
    assert!(!w.visible(OWNER, p(4, 3)));
    check(&w, tank, p(3, 3), "CLIFF", None);
}

#[test]
fn only_the_owner_can_inspect_a_surface_vehicle_even_with_shared_sight() {
    let mut w = World::new(Land::flat(16, 16).unwrap().with_tunnel(5, 5), 12);
    w.setup_tunnels(&[p(5, 5)]).unwrap();
    let underground = w.spawn_tunnel(OWNER, p(5, 5)).unwrap();
    let factory = w.spawn_factory(OWNER, p(7, 2)).unwrap();
    let profile = Combat {
        travel: Travel::vehicle(2),
        ..Combat::STOCK
    };
    let plane = w.spawn_profile(OWNER, p(2, 3), profile, 100).unwrap();
    w.configure_aviation(plane, Some(true), AirWeapon::None)
        .unwrap();
    let at = p(2, 2);
    let tank = w.spawn(OWNER, at).unwrap();
    w.spawn(Player(1), p(1, 1)).unwrap();
    w.spawn(Player(2), p(12, 12)).unwrap();
    w.set_teams(&[0, 1, 0]).unwrap();
    w.enable_fog().unwrap();
    check(&w, tank, at, "GROUND", Some([1, 1]));
    for viewer in [Player(1), Player(2)] {
        assert!(w.visible(viewer, at));
        assert!(w.known_travel(viewer, tank, at).is_none());
    }
    for id in [underground, factory, plane] {
        assert!(w.known_travel(OWNER, id, at).is_none());
    }
}

#[test]
fn known_corner_query_handles_incomplete_cells_and_invalid_anchors() {
    let mut world = World::new(Land::flat(16, 16).unwrap(), 12);
    world.spawn(OWNER, p(2, 2)).unwrap();
    assert!(world.explored_corners(OWNER, p(14, 14)));
    for at in [p(14, 15), p(15, 14), p(u16::MAX, 0), p(1, u16::MAX)] {
        assert!(!world.explored_corners(OWNER, at));
    }
    assert!(!world.explored_corners(Player(20), p(5, 5)));
}

fn shore_fixture() -> (Land, Combat) {
    let land = crate::interchange::timing::land().with_bridges(&[Bridge {
        entry: "deck".into(),
        x: 6,
        y: 8,
        facing: 0,
        height: 512,
        kind: 0,
    }]);
    let profile = Combat {
        travel: Travel::Amphibious {
            straight: 6,
            rough: 6,
            paved: 4,
            shore: 9,
            shallow: 7,
            deep: 11,
        },
        ..Combat::STOCK
    };
    (land, profile)
}

#[test]
fn shore_timing_precedes_depth_and_deck_timing_precedes_both() {
    let (land, profile) = shore_fixture();
    let mut w = World::new(land.clone(), 12);
    let id = w.spawn_profile(OWNER, p(5, 2), profile, 100).unwrap();
    check(&w, id, p(5, 2), "GROUND", Some([6, 8]));
    check(&w, id, p(5, 3), "SHORE", Some([9, 12]));
    check(&w, id, p(5, 4), "SHALLOW", Some([7, 9]));
    check(&w, id, p(5, 7), "DEEP", Some([11, 15]));
    check(&w, id, p(5, 8), "SHORE", Some([9, 12]));
    check(&w, id, p(6, 8), "BRIDGE", Some([4, 5]));
    let mut scripted = World::for_script(land, 12);
    let id = scripted
        .spawn_profile(OWNER, p(5, 8), profile, 100)
        .unwrap();
    assert_eq!(scripted.step_ticks(scripted.unit(id).unwrap()), 7);
}

#[test]
fn raw_script_retains_shore_and_deck_timing_without_slopes_across_restore() {
    let (deck, profile) = shore_fixture();
    for (land, x, ticks) in [(crate::interchange::timing::land(), 5, 7), (deck, 6, 6)] {
        let mut world = World::for_script(land.clone(), 12);
        let unit = world.spawn_profile(OWNER, p(x, 8), profile, 100).unwrap();
        world.spawn(Player(1), p(14, 14)).unwrap();
        let to = p(x, 9);
        world.issue(OWNER, Command::Move { unit, to }).unwrap();
        assert_eq!(world.step_ticks(world.unit(unit).unwrap()), ticks);
        assert!(crate::session::Session::new(world.clone(), 2).is_err());

        // Five ticks of progress is legal on the scripted deck but already
        // reaches the skirmish deck's diagonal limit. Shore would slow down.
        for _ in 0..5 {
            world.step().unwrap();
        }
        let saved = world.snapshot();
        let mut restored = World::restore(land, &saved).unwrap();
        assert_eq!(restored.snapshot(), saved);
        let mover = restored.unit(unit).unwrap();
        assert_eq!(mover.travel_progress(), 5);
        assert_eq!(restored.step_ticks(mover), ticks);
        for _ in 5..ticks {
            world.step().unwrap();
            restored.step().unwrap();
            assert_eq!(restored.snapshot(), world.snapshot());
        }
        assert_eq!(restored.unit(unit).unwrap().pos(), to);
    }
}
