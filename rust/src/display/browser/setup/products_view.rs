//! Compare installed skirmish factory products before changing the preview.
use super::{
    ACTIVE, CYAN, Canvas, GOLD, INK, MUTED, PANEL, PAPER,
    maps::{self, List, ROWS},
    products::Product,
};

const STATS: [(f32, &str); 6] = [
    (725., "CREDITS"),
    (808., "TICKS"),
    (891., "HP"),
    (974., "ARMOR"),
    (1057., "RANGE"),
    (1140., "DAMAGE"),
];

fn right(c: &mut Canvas, [x, y]: [f32; 2], text: &str, size: f32, color: u32) {
    c.text(x - text.len() as f32 * 9. * size, y, text, size, color);
}

// Preserve variant suffixes without shrinking long IDs to unreadable text.
fn label(name: &str) -> String {
    let mut text: String = name
        .chars()
        .map(|ch| {
            if ch.is_ascii_graphic() || ch == ' ' {
                ch
            } else {
                '?'
            }
        })
        .collect();
    if text.len() > 14 {
        text.replace_range(6..text.len() - 5, "...");
    }
    text
}

pub(super) fn draw(
    c: &mut Canvas,
    [x, y]: [f32; 2],
    list: &List<Product>,
    error: Option<&str>,
    current: Option<&[String; 2]>,
) {
    c.text(x + 40., y + 30., "FACTORY VEHICLES", 3.4, PAPER);
    let total = list.entries.len();
    let info = format!(
        "{total} DESIGNS    PAGE {}/{}",
        list.cursor / ROWS + 1,
        total.div_ceil(ROWS)
    );
    right(c, [x + 1160., y + 38.], &info, 1.7, CYAN);
    for (left, title) in [
        (60., "NO."),
        (134., "HULL"),
        (313., "WEAPON"),
        (495., "SETUP"),
    ] {
        c.text(x + left, y + 84., title, 1.4, MUTED);
    }
    for (end, title) in STATS {
        right(c, [x + end, y + 84.], title, 1.4, MUTED);
    }
    for (i, entry) in list.page() {
        let [l, top, w, h] = maps::row(i % ROWS);
        let focused = i == list.cursor;
        let ink = if focused { GOLD } else { PAPER };
        c.rect(x + l, y + top, w, h, if focused { ACTIVE } else { PANEL });
        if focused {
            c.rect(x + l, y + top, 5., h, GOLD);
        }
        c.rect(x + 598., y + top + 7., 2., h - 14., INK);
        let mid = y + top + 15.;
        c.text(
            x + 60.,
            mid,
            &format!("{:03}", i + 1),
            1.55,
            if focused { GOLD } else { MUTED },
        );
        for (left, name) in [134., 313.].into_iter().zip(&entry.name) {
            let text = label(name);
            let size = (164. / (9. * text.len().max(1) as f32)).min(1.7);
            c.text(x + left, mid, &text, size, ink);
        }
        let selected = current.map_or(entry.default, |pair| {
            entry
                .name
                .iter()
                .zip(pair)
                .all(|(a, b)| a.eq_ignore_ascii_case(b))
        });
        let offset = if entry.default && selected { 8. } else { 0. };
        if selected {
            c.text(x + 495., mid + 1. - offset, "CURRENT", 1.35, CYAN);
        }
        if entry.default {
            c.text(x + 495., mid + 1. + offset, "DEFAULT", 1.35, MUTED);
        }
        let values = [
            entry.price,
            u32::from(entry.ticks),
            u32::from(entry.hp),
            u32::from(entry.armor),
            u32::from(entry.range),
            u32::from(entry.damage),
        ];
        for ((end, _), value) in STATS.into_iter().zip(values) {
            let text = value.to_string();
            let size = (116. / (9. * text.len() as f32)).min(1.6);
            right(c, [x + end, mid], &text, size, ink);
        }
    }
    list.footer(
        c,
        [x, y],
        "ENTER  USE DESIGN",
        "UP/DOWN SELECT   HOME/END FIRST/LAST   CLICK A DESIGN TO USE IT IN SETUP",
        error,
    );
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn current_marker_follows_the_committed_design_across_pages() {
        let mut list = List {
            entries: (0..4097)
                .map(|i| Product {
                    name: [
                        format!("VeryLongHullName{i:05}"),
                        "ÜberLongCannonVariant".into(),
                    ],
                    default: i == 0,
                    price: u32::MAX,
                    ticks: u16::MAX,
                    hp: u16::MAX,
                    armor: u8::MAX,
                    range: u16::MAX,
                    damage: u16::MAX,
                })
                .collect(),
            cursor: 1,
        };
        let current = list.entries[4096]
            .name
            .clone()
            .map(|s| s.to_ascii_uppercase());
        assert_eq!(label(&current[0]), "VERYLO...04096");
        for (cursor, choice, marked) in [
            (1, None, Some(0)),
            (1, Some(&current), None),
            (4096, Some(&current), Some(6)),
        ] {
            list.cursor = cursor;
            let mut c = Canvas::new(720, 560);
            let origin = [(c.w - 1200.) * 0.5, (c.h - 740.) * 0.5];
            draw(&mut c, origin, &list, None, choice);
            assert!(
                c.vertices
                    .iter()
                    .all(|v| v.pos.iter().all(|n| n.abs() <= 1.))
            );
            let mut swatches = Canvas::new(1, 1);
            let [cyan, muted] = [CYAN, MUTED].map(|ink| {
                swatches.rect(0., 0., 1., 1., ink);
                swatches.vertices.last().unwrap().color
            });
            for row in 0..ROWS {
                let [_, top, _, h] = maps::row(row);
                let marker = |color| {
                    c.vertices.iter().any(|v| {
                        let x = (1. + v.pos[0]) * c.w * 0.5 - origin[0];
                        let y = (1. - v.pos[1]) * c.h * 0.5 - origin[1];
                        v.color == color
                            && (490. ..590.).contains(&x)
                            && (top..top + h).contains(&y)
                    })
                };
                assert_eq!(marker(cyan), Some(row) == marked);
                assert_eq!(marker(muted), cursor < ROWS && row == 0);
            }
        }
    }
}
