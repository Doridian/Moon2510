use super::{Combat, Player, Pos, TileTravel, Travel, World};
use crate::{land::Land, mission::Bridge};

const CELL: Pos = Pos { x: 7, y: 5 };

fn level(rise: u16, shore: bool) -> Land {
    // Loose v4 grid. Leave all terrain paint at zero. The offset tests
    // relative rise even when the whole map is above the cliff threshold.
    const AREA: usize = 16 * 16;
    const WATER: usize = 32 + 5 * AREA + 4;
    let mut bytes = vec![0; WATER + 2 * AREA];
    bytes[0] = 16;
    bytes[4] = 16;
    for i in 0..AREA {
        let height = 1024 + if i == 6 * 16 + 8 { rise } else { 0 };
        let p = 32 + 2 * i;
        bytes[p..p + 2].copy_from_slice(&height.to_le_bytes());
    }
    if shore {
        let p = WATER + 2 * (5 * 16 + 8);
        bytes[p..p + 2].copy_from_slice(&1088u16.to_le_bytes());
    }
    Land::parse(&bytes, None).unwrap()
}

fn inspect(land: Land) -> impl Fn(Pos) -> TileTravel {
    let mut world = World::new(land, 12);
    let profile = Combat {
        travel: Travel::Vehicle {
            straight: 8,
            rough: 14,
            paved: 0,
            shore: 0,
        },
        ..Combat::STOCK
    };
    let id = world
        .spawn_profile(Player(0), Pos { x: 2, y: 2 }, profile, 100)
        .unwrap();
    move |at| world.known_travel(Player(0), id, at).unwrap()
}

#[test]
fn unpainted_imported_rises_change_both_label_and_departure_time() {
    for rise in 0..=180 {
        let expected = match rise {
            0..=93 => ("GROUND", Some([8, 11])),
            94..=179 => ("SLOPE", Some([14, 19])),
            _ => ("CLIFF", None),
        };
        let travel = inspect(level(rise, false));
        for at in [
            CELL,
            Pos { x: 8, y: 5 },
            Pos { x: 7, y: 6 },
            Pos { x: 8, y: 6 },
        ] {
            let info = travel(at);
            assert_eq!(
                (info.terrain.label(), info.ticks),
                expected,
                "rise {rise} at {at:?}"
            );
        }
    }
}

#[test]
fn bridge_decks_and_dry_shore_anchors_skip_slope_timing() {
    let deck = Bridge {
        entry: "test".into(),
        x: CELL.x,
        y: CELL.y,
        facing: 0,
        height: 1280,
        kind: 255,
    };
    let bridge = level(179, false).with_bridges(&[deck]);
    for (land, label) in [(bridge, "BRIDGE"), (level(179, true), "SHORE")] {
        let info = inspect(land)(CELL);
        assert_eq!(info.terrain.label(), label);
        assert_eq!(info.ticks, Some([8, 11]));
    }
}

#[test]
fn a_slope_alone_needs_the_scenario_tag_to_restore_travel() {
    let land = level(94, false);
    let profile = Combat {
        travel: Travel::Vehicle {
            straight: 8,
            rough: 14,
            paved: 0,
            shore: 0,
        },
        ..Combat::STOCK
    };
    let mut script = World::for_script(land.clone(), 12);
    let mut game = World::new(land.clone(), 12);
    for (w, ticks) in [(&mut script, 8), (&mut game, 14)] {
        let id = w.spawn_profile(Player(0), CELL, profile, 100).unwrap();
        let loaded = World::restore(land.clone(), &w.snapshot()).unwrap();
        assert_eq!(loaded.step_ticks(loaded.unit(id).unwrap()), ticks);
    }
    assert_ne!(script.snapshot(), game.snapshot());
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_every_army_slope() -> Result<(), Box<dyn std::error::Error>> {
    use super::Command;
    use crate::archive::Archive;
    let dir = std::env::var_os("MOON_WD").ok_or("missing MOON_WD")?;
    let data = Archive::open(std::path::Path::new(&dir))?;
    let (_, land) = data.mission("Every Army")?;
    let from = Pos { x: 53, y: 39 };
    let to = Pos { x: 53, y: 40 };
    assert!(land.slope(from.x, from.y));
    assert!(!land.rough_ground(from.x, from.y));
    let tank = data.parameters()?.combat("EDUST1", &[])?;
    let mut world = World::new(land.clone(), 12);
    let unit = world.spawn_profile(Player(0), from, tank, 100)?;
    assert_eq!(world.unit(unit).unwrap().travel_ticks(), 12);
    world.issue(Player(0), Command::Move { unit, to })?;
    for tick in 1..14 {
        world.step()?;
        let mover = world.unit(unit).unwrap();
        assert_eq!((mover.pos(), mover.travel_progress()), (from, tick));
    }
    let mut restored = World::restore(land, &world.snapshot())?;
    restored.step()?;
    world.step()?;
    assert_eq!(restored.snapshot(), world.snapshot());
    assert_eq!(world.unit(unit).unwrap().pos(), to);
    Ok(())
}
