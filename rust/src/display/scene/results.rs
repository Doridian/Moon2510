//! Final skirmish standings. Slot order and colors match the tactical map.
use super::{Canvas, GOLD, INK, MUTED, PAPER, Player, World, art};
use moon2510::world::SkirmishResult;

const WIDTH: f32 = 1152.;
const FIRST: f32 = 124.;
const FOOTER: f32 = 68.;
const CYAN: u32 = 0x79d6f1;
const MINT: u32 = 0x8be9b4;
const CORAL: u32 = 0xff9980;
const RULE: u32 = 0x304653;

// Right edges leave space for all ten decimal digits and the gift sign.
const COLUMNS: [(&str, f32); 8] = [
    ("TEAM", 238.),
    ("VEHICLES", 354.),
    ("BUILDINGS", 474.),
    ("QUEUED", 590.),
    ("ORE", 728.),
    ("NET GIFTS", 870.),
    ("NET SPENT", 996.),
    ("CREDITS", 1126.),
];

fn outcome(rows: &[SkirmishResult]) -> String {
    // An eliminated teammate still wins, even before the surviving player
    // in slot order. Name the entire team whenever one is configured.
    match rows.iter().find(|r| r.won) {
        Some(r) => match r.team {
            Some(team) => format!("TEAM {team} WINS"),
            None => format!("PLAYER {} WINS", r.player.0),
        },
        None => "DRAW".into(),
    }
}

fn cells(row: &SkirmishResult) -> [String; 8] {
    [
        row.team.map_or_else(|| "-".into(), |id| format!("T{id}")),
        row.vehicles.to_string(),
        row.buildings.to_string(),
        row.queued.to_string(),
        row.income.to_string(),
        if row.gifts == 0 {
            "0".into()
        } else {
            format!("{:+}", row.gifts)
        },
        row.spent.to_string(),
        row.credits.to_string(),
    ]
}

fn right(c: &mut Canvas, edge: f32, y: f32, text: &str, size: f32, color: u32) {
    c.text(edge - 9. * text.len() as f32 * size, y, text, size, color);
}

fn cell_size(i: usize, text: &str) -> f32 {
    let left = if i == 0 { 178. } else { COLUMNS[i - 1].1 };
    ((COLUMNS[i].1 - left - 12.) / (9. * text.len() as f32)).min(1.55)
}

fn row(
    c: &mut Canvas,
    r: &SkirmishResult,
    viewer: Player,
    [x, y]: [f32; 2],
    height: f32,
    odd: bool,
) {
    let local = viewer == r.player;
    let bg = if local {
        0x254354
    } else if odd {
        0x172833
    } else {
        0x111f2b
    };
    let color = art::team(r.player);
    c.rect(x + 12., y, WIDTH - 24., height - 1., bg);
    let middle = y + height * 0.5;
    c.rect(x + 22., middle - 9., 6., 18., color);
    c.text(
        x + 38.,
        middle - 6.,
        &format!("P{}", r.player.0),
        1.55,
        color,
    );
    for (visible, at, text, accent) in [(local, 88., "YOU", CYAN), (r.won, 136., "WIN", GOLD)] {
        if visible {
            c.rect(x + at, middle - 10., 42., 19., accent);
            c.text(x + at + 5., middle - 5., text, 1.2, INK);
        }
    }
    for (i, ((_, edge), text)) in COLUMNS.into_iter().zip(cells(r)).enumerate() {
        let color = match i {
            5 if r.gifts > 0 => MINT,
            5 if r.gifts < 0 => CORAL,
            7 => GOLD,
            _ => PAPER,
        };
        let scale = cell_size(i, &text);
        right(c, x + edge, middle - 4. * scale, &text, scale, color);
    }
}

pub(super) fn draw(c: &mut Canvas, world: &World, viewer: Player, rows: &[SkirmishResult]) {
    let row_height = (480. / rows.len().max(1) as f32).min(46.);
    let bottom = FIRST + row_height * rows.len() as f32;
    let height = bottom + FOOTER;
    let x = (c.w - WIDTH) * 0.5;
    let y = (c.h - height) * 0.5;

    c.rect(x + 6., y + 8., WIDTH, height, 0x050a10);
    c.rect(x - 2., y - 2., WIDTH + 4., height + 4., RULE);
    c.rect(x, y, WIDTH, height, INK);
    c.rect(x, y, WIDTH, 4., CYAN);
    c.text(x + 24., y + 20., "SKIRMISH REPORT", 1.55, CYAN);
    c.text(x + 24., y + 48., &outcome(rows), 3.1, GOLD);
    let edge = x + WIDTH - 26.;
    right(
        c,
        edge,
        y + 20.,
        &format!("TICK {}", world.tick()),
        1.55,
        MUTED,
    );
    let mode = if rows.iter().any(|r| r.team.is_some()) {
        "TEAMS"
    } else {
        "FREE FOR ALL"
    };
    right(
        c,
        edge,
        y + 54.,
        &format!("{} PLAYERS   {mode}", rows.len()),
        1.65,
        PAPER,
    );

    c.rect(x + 12., y + 90., WIDTH - 24., 32., 0x1b303f);
    c.text(x + 24., y + 101., "PLAYER", 1.3, MUTED);
    for (label, end) in COLUMNS {
        right(c, x + end, y + 101., label, 1.3, MUTED);
    }
    for (i, result) in rows.iter().enumerate() {
        let top = y + FIRST + i as f32 * row_height;
        row(c, result, viewer, [x, top], row_height, i % 2 == 1);
    }
    c.rect(x + 596., y + 97., 1., bottom - 97., RULE);
    let foot = y + bottom;
    c.text(
        x + 24.,
        foot + 15.,
        "Vehicles and buildings still in play. Queue counts paid orders.",
        1.3,
        MUTED,
    );
    c.text(
        x + 24.,
        foot + 38.,
        "Ore shows credits earned. Spending is net of refunds.",
        1.3,
        PAPER,
    );
    c.rect(edge - 286., foot + 13., 286., 40., 0x1b303f);
    c.text(edge - 270., foot + 27., "F4  View battlefield", 1.4, CYAN);
}

#[cfg(test)]
mod tests {
    use super::*;
    use moon2510::land::Land;

    fn extreme(slot: u8) -> SkirmishResult {
        SkirmishResult {
            player: Player(slot),
            team: Some(15 - slot % 2),
            won: slot % 2 == 1,
            vehicles: u32::MAX,
            buildings: u32::MAX,
            queued: u32::MAX,
            income: u32::MAX,
            gifts: if slot % 2 == 1 { i32::MIN } else { i32::MAX },
            spent: u32::MAX,
            credits: u32::MAX,
        }
    }

    #[test]
    fn title_keeps_eliminated_winners_on_their_team() {
        let mut rows = [extreme(1), extreme(2), extreme(3)];
        rows[0].vehicles = 0;
        rows[0].buildings = 0;
        assert_eq!(outcome(&rows), "TEAM 14 WINS");
        rows[0].won = false;
        for row in &mut rows {
            row.team = None;
        }
        assert_eq!(outcome(&rows), "PLAYER 3 WINS");
        rows[2].won = false;
        assert_eq!(outcome(&rows), "DRAW");
    }

    #[test]
    fn full_precision_values_leave_gutters_at_both_roster_limits() -> crate::Result<()> {
        let rows: Vec<_> = (0..16).map(extreme).collect();
        assert_eq!(cells(&rows[0])[5], "+2147483647");
        assert_eq!(cells(&rows[1])[5], "-2147483648");
        for row in &rows {
            let mut left = 178.;
            for (i, ((header, end), text)) in COLUMNS.into_iter().zip(cells(row)).enumerate() {
                let size = cell_size(i, &text);
                assert!(size >= 1.1);
                assert!(end - 9. * header.len() as f32 * 1.3 >= left + 10.);
                assert!(end - 9. * text.len() as f32 * size >= left + 10.);
                left = end;
            }
        }
        let world = World::new(Land::flat(16, 16)?, 1);
        for n in [2, 16] {
            for (w, h) in [(1200, 740), (800, 1200), (3000, 1350)] {
                let mut c = Canvas::new(w, h);
                draw(&mut c, &world, rows[n - 1].player, &rows[..n]);
                assert!(!c.vertices.is_empty());
                assert!(
                    c.vertices
                        .iter()
                        .all(|v| v.pos.iter().all(|p| p.abs() < 1.))
                );
            }
        }
        Ok(())
    }
}
