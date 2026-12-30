use super::*;
use moon2510::{land::Land, skirmish};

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
