//! Compare installed skirmish factory products before changing the preview.
use super::{
    ACTIVE, CYAN, Canvas, GOLD, INK, MUTED, PANEL, PAPER, interface,
    maps::{self, List, ROWS},
    products::Product,
};

pub(super) const STATS: [(f32, &str); 6] = [
    (725., "CREDITS"),
    (808., "TICKS"),
    (891., "HP"),
    (974., "ARMOR"),
    (1057., "RANGE"),
    (1140., "VOLLEY"),
];

fn right(c: &mut Canvas, [x, y]: [f32; 2], text: &str, size: f32, color: u32) {
    c.text(x - text.len() as f32 * 9. * size, y, text, size, color);
}

// Preserve variant suffixes without shrinking long IDs to unreadable text.
pub(super) fn label(name: &str) -> String {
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

fn values(entry: &Product) -> [String; 6] {
    let profile = entry.profile;
    [
        entry.price.to_string(),
        entry.ticks.to_string(),
        profile.hp.to_string(),
        profile.armor.to_string(),
        profile.range_text(),
        profile.damage.to_string(),
    ]
}

fn detail(entry: &Product) -> String {
    let profile = entry.profile;
    format!(
        "#{:03}   {}   SHOTS {}   NOMINAL DELAY {} TICKS   VOLLEY BEFORE ARMOR",
        entry.number, profile.effect, profile.rounds, profile.delay
    )
}

// The sortable cells share the click boundaries in sort::Order::click.
// Keep each caption and value centered over the same interval.
fn columns(x: f32, y: f32, h: f32) -> [[f32; 4]; 10] {
    let mut left = 40.;
    std::array::from_fn(|i| {
        let right = match i {
            0 => 124.,
            1 => 306.,
            2 => 488.,
            3 => 600.,
            9 => 1160.,
            _ => STATS[i - 4].0 + 4.,
        };
        let rect = [x + left, y, right - left, h];
        left = right;
        rect
    })
}

pub(super) fn draw(
    c: &mut Canvas,
    [x, y]: [f32; 2],
    list: &List<Product>,
    error: Option<&str>,
    current: Option<&[String; 2]>,
) {
    let total = list.entries.len();
    let info = format!(
        "{total} DESIGNS    PAGE {}/{}",
        list.cursor / ROWS + 1,
        total.div_ceil(ROWS)
    );
    let skinned = c.interface.is_some();
    let names = ["NO.", "HULL", "WEAPON", "SETUP"];
    if skinned {
        interface::frame(c, 35, 0, [x + 40., y + 8., 1120., 62.]);
        interface::heading(c, [x + 60., y + 12., 510., 30.], "FACTORY VEHICLES", GOLD);
        interface::label(c, [x + 590., y + 12., 550., 30.], &info, PAPER);
        if let Some(entry) = list.entries.get(list.cursor) {
            interface::label(c, [x + 60., y + 41., 1080., 24.], &detail(entry), GOLD);
        }
        interface::frame(c, 23, 0, [x + 124., y + 74., 476., 36.]);
        let headings = names.into_iter().chain(STATS.map(|(_, name)| name));
        for (i, (rect, name)) in columns(x, y + 74., 36.)
            .into_iter()
            .zip(headings)
            .enumerate()
        {
            if (1..=3).contains(&i) {
                interface::label(c, rect, name, GOLD);
            } else {
                interface::button(c, rect, [f32::NAN; 2], name, false);
            }
        }
    } else {
        c.text(x + 40., y + 18., "FACTORY VEHICLES", 3.4, PAPER);
        right(c, [x + 1160., y + 26.], &info, 1.7, CYAN);
        if let Some(entry) = list.entries.get(list.cursor) {
            c.text(x + 40., y + 55., &detail(entry), 1.6, GOLD);
        }
        for (left, title) in [60., 134., 313., 495.].into_iter().zip(names) {
            c.text(x + left, y + 84., title, 1.4, MUTED);
        }
        for (end, title) in STATS {
            right(c, [x + end, y + 84.], title, 1.4, MUTED);
        }
    }
    for (i, entry) in list.page() {
        let [l, top, w, h] = maps::row(i % ROWS);
        let focused = i == list.cursor;
        let ink = if focused { GOLD } else { PAPER };
        let selected = current.map_or(entry.default, |pair| {
            entry
                .name
                .iter()
                .zip(pair)
                .all(|(a, b)| a.eq_ignore_ascii_case(b))
        });
        let offset = if entry.default && selected { 8. } else { 0. };
        let number = format!("{:03}", entry.number);
        let number_color = if focused { GOLD } else { MUTED };
        if skinned {
            interface::frame(c, 3, if focused { 4 } else { 0 }, [x + l, y + top, w, h]);
            if focused {
                c.rect(x + l + 5., y + top + 6., 4., h - 12., GOLD);
            }
            let cells = columns(x, y + top, h);
            interface::label(c, cells[0], &number, number_color);
            for (&rect, name) in cells[1..3].iter().zip(&entry.name) {
                interface::label(c, rect, &label(name), ink);
            }
            let [left, t, width, height] = cells[3];
            let marker = |dy| [left, t + (height - 16.) * 0.5 + dy, width, 16.];
            if selected {
                interface::label(c, marker(-offset), "CURRENT", CYAN);
            }
            if entry.default {
                interface::label(c, marker(offset), "DEFAULT", MUTED);
            }
            for (&rect, value) in cells[4..].iter().zip(values(entry)) {
                interface::label(c, rect, &value, ink);
            }
            continue;
        }
        c.rect(x + l, y + top, w, h, if focused { ACTIVE } else { PANEL });
        if focused {
            c.rect(x + l, y + top, 5., h, GOLD);
        }
        c.rect(x + 598., y + top + 7., 2., h - 14., INK);
        let mid = y + top + 15.;
        c.text(x + 60., mid, &number, 1.55, number_color);
        for (left, name) in [134., 313.].into_iter().zip(&entry.name) {
            let text = label(name);
            let size = (164. / (9. * text.len().max(1) as f32)).min(1.7);
            c.text(x + left, mid, &text, size, ink);
        }
        if selected {
            c.text(x + 495., mid + 1. - offset, "CURRENT", 1.35, CYAN);
        }
        if entry.default {
            c.text(x + 495., mid + 1. + offset, "DEFAULT", 1.35, MUTED);
        }
        let mut start = 609.;
        for ((end, _), text) in STATS.into_iter().zip(values(entry)) {
            let size = ((end - start) / (9. * text.len() as f32)).min(1.6);
            right(c, [x + end, mid], &text, size, ink);
            start = end + 9.;
        }
    }
    list.footer(
        c,
        [x, y],
        "ENTER  USE DESIGN",
        "UP/DOWN SELECT   S SORT   R REVERSE   0 RESET   CLICK A HEADING TO SORT",
        error,
    );
}

#[cfg(test)]
mod tests {
    use super::*;
    use moon2510::world::FactoryProfile;

    fn product(number: usize) -> Product {
        Product {
            number,
            name: [
                format!("VeryLongHullName{:05}", number - 1),
                "ÜberLongCannonVariant".into(),
            ],
            default: number == 1,
            price: u32::MAX,
            ticks: u16::MAX,
            profile: FactoryProfile {
                hp: u16::MAX,
                armor: u16::MAX,
                range_half_tiles: u16::MAX,
                damage: u16::MAX,
                rounds: u16::MAX,
                delay: u8::MAX,
                effect: "ELECTRIC",
            },
        }
    }

    #[test]
    fn product_headings_match_the_sortable_regions() {
        use super::super::sort::{Column, Order};
        let expected = [
            Some(Column::Number),
            None,
            None,
            None,
            Some(Column::Credits),
            Some(Column::Ticks),
            Some(Column::Hp),
            Some(Column::Armor),
            Some(Column::Range),
            Some(Column::Volley),
        ];
        for ([x, y, w, h], column) in columns(0., 74., 36.).into_iter().zip(expected) {
            assert_eq!(Order::click([x, y]), column);
            assert_eq!(Order::click([x + w - 0.5, y + h - 0.5]), column);
        }
    }

    #[test]
    fn focused_weapon_preserves_half_tiles_and_total_volley() {
        let mut entry = product(34);
        entry.profile.range_half_tiles = 21;
        entry.profile.damage = 71;
        entry.profile.rounds = 3;
        entry.profile.delay = 12;
        assert_eq!(&values(&entry)[4..], ["10.5", "71"]);
        assert_eq!(
            detail(&entry),
            "#034   ELECTRIC   SHOTS 3   NOMINAL DELAY 12 TICKS   VOLLEY BEFORE ARMOR"
        );
    }

    #[test]
    fn current_marker_follows_the_committed_design_across_pages() {
        let mut list = List {
            entries: (1..=4097).map(product).collect(),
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
            draw(&mut c, origin, &list, Some("Terrain changed"), choice);
            assert!(
                c.vertices
                    .iter()
                    .all(|v| v.pos.iter().all(|n| n.abs() <= 1.))
            );
            let mut swatches = Canvas::new(1, 1);
            let [cyan, muted, gold] = [CYAN, MUTED, GOLD].map(|ink| {
                swatches.rect(0., 0., 1., 1., ink);
                swatches.vertices.last().unwrap().color
            });
            // The focused weapon and the preview error remain visible together.
            for top in [55., 597.] {
                assert!(c.vertices.iter().any(|v| {
                    let y = (1. - v.pos[1]) * c.h * 0.5 - origin[1];
                    v.color == gold && (top..top + 13.).contains(&y)
                }));
            }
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
