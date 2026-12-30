//! Local skirmish reference. The overlay never inspects the match.
use super::{Canvas, GOLD, INK, MUTED, PAPER};

const WIDTH: f32 = 1152.;
const HEIGHT: f32 = 690.;
const CARD_WIDTH: f32 = 364.;
const CARD_HEIGHT: f32 = 273.;
const LABEL: f32 = 150.;
const KEY_SIZE: f32 = 1.25;
const TEXT_SIZE: f32 = 1.35;
const CYAN: u32 = 0x79d6f1;
const MINT: u32 = 0x8be9b4;
const RULE: u32 = 0x304653;

struct Card {
    title: &'static str,
    accent: u32,
    rows: [(&'static str, &'static str); 8],
}

const CARDS: [Card; 6] = [
    Card {
        title: "SELECTION & GROUPS",
        accent: CYAN,
        rows: [
            ("LMB", "Select one unit"),
            ("LMB DRAG", "Box select"),
            ("SHIFT+LMB", "Toggle vehicle"),
            ("SHIFT+DRAG", "Add vehicles"),
            ("CTRL+0-9", "Assign group"),
            ("0-9", "Recall + center"),
            ("SHIFT+0-9", "Add group"),
            ("I / SHIFT+I", "Next / prev idle"),
        ],
    },
    Card {
        title: "FIELD ORDERS",
        accent: 0xff9980,
        rows: [
            ("RMB", "Move or attack"),
            ("RMB ON ORE", "Harvest"),
            ("SHIFT+RMB", "Move only"),
            ("CTRL+RMB", "Add waypoint"),
            ("A THEN RMB", "Attack-move"),
            ("Q THEN RMB", "Patrol"),
            ("W / S", "Hold / stop"),
            ("HOLD ALT", "Weapon range"),
        ],
    },
    Card {
        title: "CAMERA & MINIMAP",
        accent: 0xc7afff,
        rows: [
            ("ARROWS", "Pan view"),
            ("MIDDLE DRAG", "Drag map"),
            ("WHEEL/PINCH", "Zoom at pointer"),
            ("+ / -", "Zoom at focus"),
            ("HOME", "Center on side"),
            ("F2 / F3", "Follow / combat"),
            ("MAP LMB/RMB", "Pan / give order"),
            ("F10", "Models / symbols"),
        ],
    },
    Card {
        title: "CONSTRUCTION",
        accent: GOLD,
        rows: [
            ("1", "Select builder"),
            ("P / H", "Power plant/base"),
            ("M / R", "Mine / refinery"),
            ("F", "Factory"),
            ("RMB", "Place building"),
            ("X", "Cancel build"),
            ("O", "Toggle power"),
            ("Y", "Sell / cancel"),
        ],
    },
    Card {
        title: "PRODUCTION & AID",
        accent: MINT,
        rows: [
            ("2 / 3", "Base / factory"),
            ("4", "Cycle carriers"),
            ("B", "Queue vehicle"),
            ("X", "Cancel last item"),
            ("V", "Auto production"),
            ("U", "Pause all queues"),
            ("RMB", "Set rally point"),
            ("T / G", "Pick ally / give"),
        ],
    },
    Card {
        title: "TURNS & SAVES",
        accent: CYAN,
        rows: [
            ("SPACE", "One turn + pause"),
            ("ENTER", "Run / pause"),
            ("BACKSPACE", "Cancel or undo"),
            ("TAB", "Local speed 8x"),
            ("SHIFT+TAB", "Local speed 64x"),
            ("F6", "Local bookmarks"),
            ("F5 / F9", "Save / load mark"),
            ("F8", "Save to file"),
        ],
    },
];

fn card(c: &mut Canvas, [x, y]: [f32; 2], card: &Card) {
    c.rect(x, y, CARD_WIDTH, CARD_HEIGHT, 0x14242e);
    c.rect(x, y, CARD_WIDTH, 36., 0x203442);
    c.rect(x, y, 4., 36., card.accent);
    c.text(x + 15., y + 12., card.title, 1.65, card.accent);
    for (i, (key, label)) in card.rows.iter().enumerate() {
        let top = y + 42. + i as f32 * 28.;
        if i.is_multiple_of(2) {
            c.rect(x + 6., top, CARD_WIDTH - 12., 28., 0x192e39);
        }
        c.text(x + 13., top + 9., key, KEY_SIZE, card.accent);
        c.text(x + LABEL, top + 9., label, TEXT_SIZE, PAPER);
    }
}

pub(in crate::display) fn draw(c: &mut Canvas) {
    // Canvas guarantees at least 1200 x 740 logical pixels. Center the
    // reference on wider or taller windows without stretching the font.
    let start = c.vertices.len();
    c.rect(0., 0., c.w, c.h, INK);
    for v in &mut c.vertices[start..] {
        v.color[3] = 0.74;
    }
    let x = (c.w - WIDTH) * 0.5;
    let y = (c.h - HEIGHT) * 0.5;
    c.rect(x - 2., y - 2., WIDTH + 4., HEIGHT + 4., RULE);
    c.rect(x, y, WIDTH, HEIGHT, INK);
    c.rect(x, y, WIDTH, 3., CYAN);
    c.text(x + 20., y + 17., "SKIRMISH SHORTCUTS", 2.6, PAPER);
    c.text(
        x + 21.,
        y + 49.,
        "Groups override keys. 8 AA, 9 aircraft, 0 ships. F11 fullscreen. F12 screenshot.",
        1.32,
        MUTED,
    );
    c.rect(x + WIDTH - 316., y + 19., 296., 36., GOLD);
    c.text(x + WIDTH - 298., y + 32., "F1 OR CLICK TO CLOSE", 1.45, INK);

    for (i, group) in CARDS.iter().enumerate() {
        let left = x + 18. + (i % 3) as f32 * (CARD_WIDTH + 12.);
        let top = y + 76. + (i / 3) as f32 * (CARD_HEIGHT + 14.);
        card(c, [left, top], group);
    }
    c.rect(x + 18., y + 650., WIDTH - 36., 1., RULE);
    c.text(x + 20., y + 666., "LMB", TEXT_SIZE, CYAN);
    c.text(x + 68., y + 666., "Left mouse button", TEXT_SIZE, PAPER);
    c.text(x + 312., y + 666., "RMB", TEXT_SIZE, CYAN);
    c.text(x + 360., y + 666., "Right mouse button", TEXT_SIZE, PAPER);
    c.text(
        x + 616.,
        y + 666.,
        "On Mac use Cmd for Ctrl and Option for Alt.",
        1.30,
        MUTED,
    );
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn labels_fit_without_shrinking_the_type() {
        for group in &CARDS {
            assert!(15. + 9. * 1.65 * group.title.len() as f32 <= CARD_WIDTH - 12.);
            for (key, label) in group.rows {
                assert!(
                    13. + 9. * KEY_SIZE * key.len() as f32 <= LABEL - 10.,
                    "{key}"
                );
                assert!(
                    LABEL + 9. * TEXT_SIZE * label.len() as f32 <= CARD_WIDTH - 12.,
                    "{label}"
                );
            }
        }
    }

    #[test]
    fn overlay_fits_scaled_wide_and_tall_views_and_preserves_the_frame() {
        for (width, height) in [(1200, 740), (600, 370), (2560, 1080), (900, 1400)] {
            let mut c = Canvas::new(width, height);
            c.rect(0., 0., c.w, c.h, PAPER);
            let start = c.vertices.len();
            draw(&mut c);
            assert!(c.vertices[..start].iter().all(|v| v.color[3] == 1.));
            assert!(
                c.vertices[start..start + 6]
                    .iter()
                    .all(|v| v.color[3] == 0.74)
            );
            for v in &c.vertices[start + 6..] {
                assert!(v.pos[0].abs() * c.w <= WIDTH + 4.01);
                assert!(v.pos[1].abs() * c.h <= HEIGHT + 4.01);
                assert!(v.pos.iter().all(|p| p.abs() < 1.));
            }
        }
    }
}
