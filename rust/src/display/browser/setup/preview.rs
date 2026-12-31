//! Pregame terrain and the starts actually chosen by the placement rules.
use super::super::super::{
    Canvas, art,
    scene::{GOLD, INK, MUTED, PAPER, minimap},
};
use super::super::{ACTIVE, CYAN, PANEL};
use crate::display::interface;
use moon2510::{session::Session, world::Player};

struct Start {
    slot: Player,
    at: [f32; 2],
    label: [f32; 2],
}

fn starts(game: &Session, center: [f32; 2], extent: f32) -> Vec<Start> {
    let world = game.world();
    let land = world.land();
    let scale = extent / f32::from(land.width().max(land.height()));
    let project = |p: u16, span: u16| (f32::from(p) + 0.5 - f32::from(span) / 2.) * scale;
    let mut starts: Vec<_> = world
        .players()
        .filter_map(|slot| {
            world
                .units()
                .find(|u| u.player() == slot && (u.is_factory() || u.is_builder()))
                // A placement slot can consist entirely of mobile units.
                .or_else(|| world.units().find(|u| u.player() == slot))
        })
        .map(|u| Start {
            slot: u.player(),
            at: [
                center[0] + project(u.pos().x, land.width()),
                center[1] + project(u.pos().y, land.height()),
            ],
            label: center,
        })
        .collect();

    // Reserve every pin first. Nearby starts can share a small patch of dry
    // ground, so place their numbers on distinct cells and connect them.
    let mut cells: Vec<_> = (-7..=7)
        .flat_map(|row| {
            (-5..=5).map(move |col| [center[0] + 36. * col as f32, center[1] + 22. * row as f32])
        })
        .filter(|&[x, y]| {
            starts
                .iter()
                .all(|s| (x - s.at[0]).abs() >= 22. || (y - s.at[1]).abs() >= 16.)
        })
        .collect();
    for start in &mut starts {
        let [x, y] = start.at;
        // Each pin excludes at most four of 165 cells, with at most 16 pins.
        let i = cells
            .iter()
            .enumerate()
            .min_by_key(|(_, p)| ((x - p[0]).powi(2) + (y - p[1]).powi(2)) as u32)
            .expect("a free cell for each start")
            .0;
        start.label = cells.swap_remove(i);
    }
    starts
}

fn legend_top(count: usize) -> f32 {
    505. - 25. * count.div_ceil(4) as f32
}

fn slot_box(count: usize, i: usize) -> [f32; 4] {
    [
        13. + (i % 4) as f32 * 102.,
        legend_top(count) + 21. + (i / 4) as f32 * 25.,
        98.,
        21.,
    ]
}

// The setup picker has already removed screen scaling and letterboxing.
pub(super) fn hit(slot_count: usize, [x, y]: [f32; 2]) -> Option<usize> {
    let (x, y) = (x - 730., y - 86.);
    if slot_count > 0
        && (260.0..416.0).contains(&x)
        && (legend_top(slot_count)..legend_top(slot_count) + 17.).contains(&y)
    {
        return Some(0);
    }
    (0..slot_count).find(|&i| {
        let [l, t, w, h] = slot_box(slot_count, i);
        (l..l + w).contains(&x) && (t..t + h).contains(&y)
    })
}

pub(super) fn draw(
    c: &mut Canvas,
    game: &Session,
    [x, y]: [f32; 2],
    draft: Option<(&[u8], usize)>,
) {
    let world = game.world();
    let land = world.land();
    let count = world.players().count();
    let legend = y + legend_top(count);
    let height = legend - y - 48.;
    let center = [x + 215., y + 38. + height / 2.];
    let extent = (height - 16.).min(394.);
    let dimensions = format!("{} x {}", land.width(), land.height());
    let skinned = c.interface.is_some();
    if skinned {
        interface::frame(c, 35, 0, [x, y, 430., 530.]);
        interface::frame(c, 23, 0, [x + 10., y + 7., 410., 28.]);
        interface::label(c, [x + 12., y + 7., 228., 28.], "START POSITIONS", GOLD);
        interface::label(c, [x + 279., y + 7., 132., 28.], &dimensions, PAPER);
    } else {
        c.rect(x, y, 430., 530., PANEL);
        c.text(x + 14., y + 13., "START POSITIONS", 1.65, CYAN);
        c.text(
            x + 416. - dimensions.len() as f32 * 13.5,
            y + 14.,
            &dimensions,
            1.5,
            MUTED,
        );
    }
    c.rect(x + 10., y + 38., 410., height, INK);
    minimap::preview(c, land, center, extent);
    let pins = starts(game, center, extent);
    for pin in &pins {
        c.line(pin.at, pin.label, 3., INK);
        c.line(pin.at, pin.label, 1.5, art::team(pin.slot));
    }
    for pin in &pins {
        let color = art::team(pin.slot);
        let [px, py] = pin.at;
        let r = pins
            .iter()
            .filter(|other| other.slot != pin.slot)
            .map(|other| (px - other.at[0]).abs().max((py - other.at[1]).abs()) * 0.48)
            .fold(6., f32::min);
        c.rect(px - r, py - r, r * 2., r * 2., INK);
        let r = (r * 0.7).max(0.6);
        c.rect(px - r, py - r, r * 2., r * 2., color);
        let [lx, ly] = pin.label;
        let id = pin.slot.0.to_string();
        c.rect(lx - 15., ly - 9., 30., 18., INK);
        c.text(lx - 6.3 * id.len() as f32, ly - 5., &id, 1.4, color);
    }

    let title = if draft.is_some() {
        "EDIT TEAMS"
    } else if world.team(Player(0)).is_some() {
        "PLAYERS AND TEAMS"
    } else {
        "FREE FOR ALL"
    };
    let hint = if draft.is_some() {
        "CLICK A PLAYER"
    } else {
        "T  EDIT TEAMS"
    };
    if skinned {
        interface::label(c, [x + 10., legend, 240., 17.], title, GOLD);
        interface::button(c, [x + 260., legend, 156., 17.], [f32::NAN; 2], hint, false);
    } else {
        c.text(x + 14., legend, title, 1.5, CYAN);
        c.text(
            x + 416. - 11.7 * hint.len() as f32,
            legend + 1.,
            hint,
            1.3,
            GOLD,
        );
    }
    for (i, slot) in world.players().enumerate() {
        let [l, t, w, h] = slot_box(count, i);
        let (left, top) = (x + l, y + t);
        let color = art::team(slot);
        let active = draft.is_some_and(|(_, focus)| i == focus);
        if active {
            c.rect(left - 2., top - 2., w + 4., h + 4., GOLD);
        }
        let team = draft
            .and_then(|(ids, _)| ids.get(i).copied())
            .or_else(|| world.team(slot));
        if skinned {
            interface::frame(c, 3, if active { 4 } else { 0 }, [left, top, w, h]);
            c.rect(left + 3., top + 3., 4., h - 6., color);
            let text = format!("P{}", slot.0);
            if let Some(team) = team {
                interface::label(c, [left + 8., top, 43., h], &text, color);
                interface::label(c, [left + 51., top, 43., h], &format!("T{team}"), PAPER);
            } else {
                interface::label(c, [left, top, w, h], &text, color);
            }
            continue;
        }
        c.rect(left, top, w, h, if active { INK } else { ACTIVE });
        c.rect(left, top, 4., h, color);
        c.text(left + 10., top + 5., &format!("P{}", slot.0), 1.4, color);
        if let Some(team) = team {
            c.text(left + 55., top + 5., &format!("T{team}"), 1.4, PAPER);
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use moon2510::{land::Land, skirmish, world::Pos};

    #[test]
    fn legend_hits_only_occupied_slots_and_excludes_gutters() {
        assert_eq!(hit(0, [743., 587.]), None);
        for count in 2usize..=16 {
            let first = 587. - 25. * ((count - 1) / 4) as f32;
            assert_eq!(hit(count, [750., first - 20.]), None);
            for i in 0..16 {
                let x = 743. + 102. * (i % 4) as f32;
                let y = first + 25. * (i / 4) as f32;
                let slot = (i < count).then_some(i);
                assert_eq!(hit(count, [x, y]), slot);
                assert_eq!(hit(count, [x + 97., y + 20.]), slot);
                assert_eq!(hit(count, [x + 98., y + 10.]), None);
                assert_eq!(hit(count, [x + 50., y + 21.]), None);
            }
        }
    }

    #[test]
    fn draft_substitutes_team_labels_and_marks_the_selected_slot_only() -> crate::Result<()> {
        let game = skirmish::start_match(Land::flat(64, 64)?, 16, None, 12)?
            .with_teams(&[0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1])?;
        let mut plain = Canvas::new(1200, 740);
        let mut edit = Canvas::new(1200, 740);
        let ids = [15; 16];
        draw(&mut plain, &game, [730., 86.], None);
        draw(&mut edit, &game, [730., 86.], Some((&ids, 15)));
        assert_eq!(game.world().team(Player(15)), Some(1));
        let map = |c: &Canvas| {
            c.vertices
                .iter()
                .filter(|v| v.pos[1] > 1. - 2. * 491. / c.h)
                .map(|v| (v.pos, v.color))
                .collect::<Vec<_>>()
        };
        assert!(map(&plain) == map(&edit));
        let mut expected = Canvas::new(1200, 740);
        expected.rect(1047., 585., 102., 25., GOLD);
        expected.rect(1049., 587., 98., 21., INK);
        expected.rect(1049., 587., 4., 21., art::team(Player(15)));
        expected.text(1059., 592., "P15", 1.4, art::team(Player(15)));
        expected.text(1104., 592., "T15", 1.4, PAPER);
        let tail = &edit.vertices[edit.vertices.len() - expected.vertices.len()..];
        assert!(
            tail.iter()
                .zip(expected.vertices)
                .all(|(a, b)| a.pos == b.pos && a.color == b.color)
        );
        Ok(())
    }

    #[test]
    fn crowded_factory_starts_follow_relocations_and_keep_labels_clear() -> crate::Result<()> {
        let preferred = [Pos { x: 128, y: 8 }; 16];
        let game = skirmish::start_match(Land::flat(256, 16)?, 16, Some(&preferred), 12)?;
        // With one unit per tile on this projection the anchor is exact
        // even for a start which was moved away from a duplicate.
        let pins = starts(&game, [128., 8.], 256.);
        assert_eq!(pins.len(), 16);
        for pin in &pins {
            let pos = game
                .world()
                .units()
                .find(|u| u.player() == pin.slot && u.is_factory())
                .unwrap()
                .pos();
            assert_eq!(pin.at, [f32::from(pos.x) + 0.5, f32::from(pos.y) + 0.5]);
            for other in &pins {
                if other.slot != pin.slot {
                    assert_ne!(other.label, pin.label);
                }
                assert!(
                    (pin.label[0] - other.at[0]).abs() >= 22.
                        || (pin.label[1] - other.at[1]).abs() >= 16.
                );
            }
        }
        Ok(())
    }

    #[test]
    fn preview_fits_and_shows_only_configured_teams() -> crate::Result<()> {
        let duel = skirmish::start(Land::flat(32, 16)?, None, 12)?;
        let builders = skirmish::builders(4, 12)?.with_fog()?;
        let full = skirmish::start_match(Land::flat(64, 64)?, 16, None, 12)?
            .with_teams(&[0, 0, 15, 15, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7])?;
        for game in [duel, builders, full, crate::terminal::ship_fixture()?] {
            let world = game.world();
            assert_eq!(starts(&game, [0., 0.], 256.).len(), world.players().count());
            let mut c = Canvas::new(800, 500);
            draw(&mut c, &game, [700., 115.], None);
            assert!(c.vertices.iter().all(|v| {
                let x = (1. + v.pos[0]) * c.w / 2.;
                let y = (1. - v.pos[1]) * c.h / 2.;
                (699.99..=1130.01).contains(&x) && (114.99..=645.01).contains(&y)
            }));
            let mut expected = Canvas::new(800, 500);
            for (i, slot) in world.players().enumerate() {
                if let Some(team) = world.team(slot) {
                    expected.text(
                        768. + 102. * (i % 4) as f32,
                        546. + 25. * (i / 4) as f32,
                        &format!("T{team}"),
                        1.4,
                        PAPER,
                    );
                }
            }
            let mut swatch = Canvas::new(800, 500);
            swatch.rect(0., 0., 1., 1., PAPER);
            let ink = swatch.vertices[0].color;
            assert!(
                c.vertices
                    .iter()
                    .filter(|v| v.color == ink)
                    .map(|v| v.pos)
                    .eq(expected.vertices.iter().map(|v| v.pos))
            );
        }
        Ok(())
    }
}
