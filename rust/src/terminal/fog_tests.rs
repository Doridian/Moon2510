use super::*;
use moon2510::{land::Land, skirmish};

const VIEWER: Player = Player(0);
const START: Pos = Pos { x: 1, y: 4 };
const EDGE: Pos = Pos { x: 11, y: 4 };
const PEAK: Pos = Pos { x: 12, y: 4 };

fn terrain(height: u16) -> crate::Result<World> {
    let mut bytes = vec![0; 32 + 7 * 32 * 16 + 4];
    bytes[0] = 32;
    bytes[4] = 16;
    let offset = 32 + 2 * usize::from(PEAK.y * 32 + PEAK.x);
    bytes[offset..offset + 2].copy_from_slice(&height.to_le_bytes());
    let mut w = World::new(Land::parse(&bytes, None)?, 12);
    w.spawn(VIEWER, START)?;
    w.spawn(Player(1), Pos { x: 29, y: 4 })?;
    w.enable_fog()?;
    Ok(w)
}

#[test]
fn hidden_peak_changes_the_terminal_map_only_after_scouting() -> crate::Result<()> {
    fn screen(w: &World) -> crate::Result<Vec<u8>> {
        let mut out = Vec::new();
        draw_on(w, VIEWER, Layer::Surface, Some(EDGE), &mut out)?;
        Ok(out)
    }

    fn edge_symbol(out: &[u8]) -> &str {
        // Focus at the edge keeps column zero on screen.
        let row = format!("{:>4} ", EDGE.y);
        std::str::from_utf8(out)
            .unwrap()
            .lines()
            .find(|line| line.starts_with(&row))
            .unwrap()
            .split_whitespace()
            .nth(1 + usize::from(EDGE.x))
            .unwrap()
    }

    let flat = terrain(0)?;
    let mut cliff = terrain(180)?;
    assert!(flat.standable(EDGE) && !cliff.standable(EDGE));
    assert!(cliff.visible(VIEWER, EDGE) && !cliff.explored(VIEWER, PEAK));
    let before = screen(&cliff)?;
    assert_eq!(before, screen(&flat)?);
    assert_eq!(edge_symbol(&before), ".");

    let unit = cliff.unit_at(START).unwrap().id();
    for to in [Pos { x: 6, y: 4 }, START] {
        cliff.issue(VIEWER, Command::Move { unit, to })?;
        for _ in 0..6 {
            cliff.step()?;
        }
        assert_eq!(cliff.visible(VIEWER, PEAK), to != START);
        assert!(cliff.explored_corners(VIEWER, EDGE));
        assert_eq!(edge_symbol(&screen(&cliff)?), "#");
    }
    Ok(())
}

pub(crate) fn partial_plant() -> crate::Result<(World, Pos, Pos)> {
    // Extend the synthetic power plant one cell north, as in the GUI
    // foundations test. Only this cell will be in P0's sight.
    let mut bytes = skirmish::builders(2, 12)?.world().snapshot();
    // Price, duration, demand and footprint at the end of the plan.
    let plan = [100, 0, 0, 0, 20, 0, 0, 0, 0, 128, 0, 0];
    let offset = bytes.windows(plan.len()).position(|v| v == plan).unwrap() + 8;
    bytes[offset..offset + 4].copy_from_slice(&0x3000_0088u32.to_le_bytes());
    let mut w = World::restore(Land::flat(64, 64)?, &bytes)?;
    w.enable_fog()?;
    let owner = Player(1);
    let unit = w.units().find(|u| u.player() == owner).unwrap().id();
    let to = Pos { x: 9, y: 21 };
    w.issue(owner, Command::Move { unit, to })?;
    for _ in 0..64 {
        w.step()?;
    }
    assert_eq!(w.unit(unit).unwrap().pos(), to);
    let at = Pos { x: 9, y: 20 };
    let tip = Pos { x: 9, y: 19 };
    let building = Building::PowerPlant;
    w.issue(owner, Command::Construct { unit, at, building })?;
    for _ in 0..w.construction_ticks(building).unwrap() {
        w.step()?;
    }
    let plant = w.unit_at(at).unwrap();
    assert!(plant.occupies(tip));
    assert!(w.visible(Player(0), tip) && !w.visible(Player(0), at));
    Ok((w, at, tip))
}

#[test]
fn partial_plant_reports_only_the_sighted_cell_on_map_and_roster() -> crate::Result<()> {
    let (w, at, tip) = partial_plant()?;
    let plant = w.unit_at(at).unwrap();
    let owner = plant.player();
    let id = plant.id().get();
    let label = format!("B{id}");
    for (viewer, contact) in [(Player(0), tip), (owner, at)] {
        let mut out = Vec::new();
        draw_on(&w, viewer, Layer::Surface, Some(at), &mut out)?;
        let text = String::from_utf8(out)?;
        let (map, roster) = text.split_once("  ID Side").unwrap();
        for tile in [tip, at] {
            let row = format!("{:>4} ", tile.y);
            let line = map.lines().find(|line| line.starts_with(&row)).unwrap();
            assert_eq!(
                line.split_whitespace().any(|s| s == label),
                viewer == owner || tile == tip
            );
        }
        let row = format!("{id:>4}  P1  {:>3} {:>3} ", contact.x, contact.y);
        assert!(
            roster.lines().any(|line| line.starts_with(&row)),
            "{roster}"
        );
    }
    Ok(())
}

#[test]
fn pending_routes_do_not_probe_the_unseen_corner_of_a_visible_tile() -> crate::Result<()> {
    let flat = terrain(0)?;
    let cliff = terrain(180)?;
    let unit = flat.unit_at(START).unwrap().id();
    assert!(flat.standable(EDGE) && !cliff.standable(EDGE));
    for w in [&flat, &cliff] {
        assert!(w.visible(VIEWER, EDGE) && !w.explored(VIEWER, PEAK));
        let queue = |line| commands_on(w, VIEWER, Layer::Surface, line);
        let to = EDGE;
        for (line, order) in [
            ("move 1 11 4", Command::Move { unit, to }),
            ("waypoint 1 11 4", Command::Waypoint { unit, to }),
            ("advance 1 11 4", Command::AttackMove { unit, to }),
            ("patrol 1 11 4", Command::Patrol { unit, to }),
        ] {
            assert_eq!(queue(line).unwrap(), [order], "{line}");
        }
        let route = "move 1 5 4, waypoint 1 11 4, waypoint 1 6 4";
        assert_eq!(queue(route).unwrap().len(), 3);
        assert_eq!(w.unit(unit).unwrap().command(), None);
    }
    Ok(())
}

#[test]
fn harvest_on_a_visible_empty_tile_does_not_reveal_an_unexplored_cliff() -> crate::Result<()> {
    use moon2510::world::Error;

    let mut flat = terrain(0)?;
    let mut cliff = terrain(180)?;
    let probe = |w: &World| commands_on(w, VIEWER, Layer::Surface, "harvest 1 11 4").unwrap_err();
    assert!(flat.standable(EDGE) && !cliff.standable(EDGE));
    for w in [&flat, &cliff] {
        assert!(w.visible(VIEWER, EDGE) && !w.explored(VIEWER, PEAK));
    }
    assert_eq!(probe(&cliff), probe(&flat));

    for w in [&mut flat, &mut cliff] {
        let unit = w.unit_at(START).unwrap().id();
        w.issue(
            VIEWER,
            Command::Move {
                unit,
                to: Pos { x: 6, y: 4 },
            },
        )?;
        for _ in 0..6 {
            w.step()?;
        }
        assert!(w.explored_corners(VIEWER, EDGE));
    }
    assert_eq!(probe(&flat), format!("Command 1, {}", Error::NoResources));
    assert_eq!(probe(&cliff), format!("Command 1, {}", Error::Blocked));
    Ok(())
}

#[test]
fn pending_routes_still_reject_duplicate_stops_and_zero_length_patrols() -> crate::Result<()> {
    let flat = terrain(0)?;
    let cliff = terrain(180)?;
    for (line, index) in [
        ("move 1 11 4, waypoint 1 11 4", 2),
        ("move 1 5 4, waypoint 1 11 4, waypoint 1 11 4", 3),
        ("waypoint 1 1 4", 1),
        ("patrol 1 1 4", 1),
    ] {
        let error = |w| commands_on(w, VIEWER, Layer::Surface, line).unwrap_err();
        let expected = error(&flat);
        assert!(
            expected.starts_with(&format!("Command {index}, ")),
            "{line}"
        );
        assert_eq!(error(&cliff), expected, "{line}");
    }
    Ok(())
}
