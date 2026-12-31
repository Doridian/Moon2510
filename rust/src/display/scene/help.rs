//! Local skirmish reference. The overlay never inspects the match.
use super::{Canvas, GOLD, INK, MUTED, PAPER};
use crate::display::interface;

const WIDTH: f32 = 1152.;
const HEIGHT: f32 = 690.;
const SINGLE_ROW_HEIGHT: f32 = 403.;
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
            ("DOUBLE LMB", "Same type here"),
            ("LMB DRAG", "Box select"),
            ("SHIFT+LMB", "Toggle / add box"),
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
            ("HOLD ALT", "Range / grid"),
        ],
    },
    Card {
        title: "CAMERA & MINIMAP",
        accent: 0xc7afff,
        rows: [
            ("ARROWS/MID", "Pan / drag map"),
            ("WHEEL / +/-", "Zoom or pinch"),
            ("CTRL+[ / ]", "Save view"),
            ("[ / ]", "Recall view"),
            ("HOME", "Center on side"),
            ("F2 / F3", "Follow / combat"),
            ("MAP LMB/RMB", "Pan / give order"),
            ("BACKQUOTE", "Perspective view"),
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
            ("D", "Switch design"),
            ("B / C", "Unit / courier"),
            ("V / X", "Auto / cancel"),
            ("U", "Pause all queues"),
            ("RMB", "Set rally point"),
            ("T/G/SHIFT+G", "Ally/give/amount"),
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
            ("F7 / F8", "Save As / Quick"),
        ],
    },
];

const TOWER_CARDS: [Card; 6] = {
    let mut cards = CARDS;
    cards[3].rows[3] = ("F / K", "Factory / tower");
    cards
};

fn basics(tower: bool, network: bool, from_home: bool) -> [Card; 6] {
    let mut cards = if tower { TOWER_CARDS } else { CARDS };
    if network {
        let recovery = if from_home {
            [
                ("R AFTER F7", "Recovery setup"),
                ("H ON BOTH", "Swap if offered"),
                ("ENTER", "Host first"),
            ]
        } else {
            [
                ("ESC ON LOSS", "Exit match"),
                ("RESTART", "--recover FILE"),
                ("MAP", "Match original"),
            ]
        };
        cards[5] = Card {
            title: "NETWORK & RECOVERY",
            accent: CYAN,
            rows: [
                ("SPACE", "Send one turn"),
                ("ENTER", "Auto turns"),
                ("BACKSPACE", "Cancel or undo"),
                ("F8", "Quicksave"),
                ("F7 ON LOSS", "Export recovery"),
                recovery[0],
                recovery[1],
                recovery[2],
            ],
        };
    }
    cards
}

const MORE: [Card; 6] = [
    Card {
        title: "VEHICLES IN VIEW",
        accent: CYAN,
        rows: [
            ("CTRL+A", "All vehicles"),
            ("CTRL+G", "Ground"),
            ("CTRL+F", "Aircraft"),
            ("CTRL+M", "Armed"),
            ("CTRL+C", "Unarmed"),
            ("HOLD SHIFT", "Add matches"),
            ("N / SHIFT+N", "Next / previous"),
            ("CTRL+HOME", "Center selection"),
        ],
    },
    Card {
        title: "CAMERA POSITIONS",
        accent: 0xc7afff,
        rows: [
            ("CTRL+ALT+#", "Save view 0-9"),
            ("ALT+#", "Recall view 0-9"),
            ("SHIFT+MID", "Drag to rotate"),
            ("BACKSLASH", "North up"),
            ("SHIFT+F3", "Earlier combat"),
            ("R ON SITE", "Show rally"),
            ("R ON HAUL", "Show source"),
            ("SHIFT+R", "Show delivery"),
        ],
    },
    Card {
        title: "DISPLAY",
        accent: MINT,
        rows: [
            ("CTRL+O", "Order markers"),
            ("L", "Surface / tunnel"),
            ("F4", "Results"),
            ("F10", "Models / symbols"),
            ("F11", "Fullscreen"),
            ("F12", "PNG screenshot"),
            ("WHEEL", "Zoom at pointer"),
            ("PINCH", "Zoom at pointer"),
        ],
    },
    Card {
        title: "MATCH MENU",
        accent: GOLD,
        rows: [
            ("TAB", "Next tab"),
            ("SHIFT+TAB", "Previous tab"),
            ("PGUP / PGDN", "Change page"),
            ("WHEEL", "Page over list"),
            ("CLICK ROW", "Find unit"),
            ("O", "Options"),
            ("END", "Leave prompt"),
            ("ESC", "Back to game"),
        ],
    },
    Card {
        title: "SELECTION PANEL",
        accent: CYAN,
        rows: [
            ("CLICK UNIT", "Select one"),
            ("SHIFT+LMB", "Remove member"),
            ("PREV / NEXT", "Page members"),
            ("HOLD CTRL", "Show all groups"),
            ("CTRL+LMB", "Assign group"),
            ("LMB GROUP", "Recall group"),
            ("SHIFT+LMB", "Add group"),
            ("SLASH", "Diagnostic HUD"),
        ],
    },
    Card {
        title: "PRODUCTION PANEL",
        accent: MINT,
        rows: [
            ("PRODUCTION", "Find queues"),
            ("HOVER COST", "Check purchase"),
            ("RMB ON B", "Refund unit"),
            ("RMB ON C", "Refund courier"),
            ("HOVER ALT", "Compare design"),
            ("HOVER CASH", "Planned balance"),
            ("SHIFT+G", "Gift amount"),
            ("G", "Give credits"),
        ],
    },
];

const REPLAY_CARDS: [Card; 3] = [
    Card {
        title: "PLAYBACK & REVIEW",
        accent: CYAN,
        rows: [
            ("ENTER", "Play / pause"),
            ("SPACE", "One turn + pause"),
            (", / .", "Prev / next tick"),
            ("PGUP / PGDN", "Prev / next turn"),
            ("TAB", "Toggle 8x"),
            ("SHIFT+TAB", "Toggle 64x"),
            ("F1", "Show / hide help"),
            ("ESC", "Exit replay"),
        ],
    },
    Card {
        title: "CAMERA",
        accent: 0xc7afff,
        rows: [
            ("ARROWS", "Pan view"),
            ("MIDDLE DRAG", "Drag map"),
            ("MINIMAP", "Click or drag"),
            ("WHEEL/PINCH", "Zoom at pointer"),
            ("+ / -", "Zoom at focus"),
            ("HOME", "Center on side"),
            ("F2 / F3", "Follow / combat"),
            ("BACKQUOTE", "Perspective view"),
        ],
    },
    Card {
        title: "VIEW & CAPTURE",
        accent: MINT,
        rows: [
            ("[ / ]", "Prev / next side"),
            ("LEFT CLICK", "Pick own vehicle"),
            ("HOLD ALT", "Range / grid"),
            ("L", "Surface / tunnel"),
            ("H", "Hide / show HUD"),
            ("F10", "Models / symbols"),
            ("F11", "Fullscreen"),
            ("F12", "PNG screenshot"),
        ],
    },
];

fn card(c: &mut Canvas, [x, y]: [f32; 2], card: &Card) {
    if c.interface.is_some() {
        interface::frame(c, 35, 0, [x, y, CARD_WIDTH, CARD_HEIGHT]);
        let head = [x + 6., y + 6., CARD_WIDTH - 12., 32.];
        interface::frame(c, 23, 0, head);
        interface::label(c, head, card.title, card.accent);
        for (i, (key, text)) in card.rows.iter().enumerate() {
            let top = y + 42. + 28. * i as f32;
            let keys = [x + 10., top + 1., LABEL - 14., 26.];
            interface::frame(c, 23, 0, keys);
            interface::label(c, keys, key, card.accent);
            interface::label(
                c,
                [x + LABEL, top, CARD_WIDTH - LABEL - 8., 28.],
                text,
                PAPER,
            );
        }
        return;
    }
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

fn panel(c: &mut Canvas, height: f32, title: &str, subtitle: &str, cards: &[Card]) -> [f32; 2] {
    // Canvas guarantees at least 1200 x 740 logical pixels. Center the
    // reference on wider or taller windows without stretching the font.
    let start = c.vertices.len();
    c.rect(0., 0., c.w, c.h, INK);
    for v in &mut c.vertices[start..] {
        v.color[3] = 0.74;
    }
    let x = (c.w - WIDTH) * 0.5;
    let y = (c.h - height) * 0.5;
    if c.interface.is_some() {
        interface::frame(c, 0, 0, [x, y, WIDTH, height]);
        let head = [x + 18., y + 10., WIDTH - 590., 36.];
        interface::frame(c, 23, 0, head);
        interface::heading(c, head, title, GOLD);
        interface::button(
            c,
            [x + WIDTH - 316., y + 10., 296., 36.],
            [f32::NAN; 2],
            "F1, ESC OR CLICK TO CLOSE",
            false,
        );
        interface::label(c, [x + 18., y + 47., WIDTH - 36., 28.], subtitle, PAPER);
    } else {
        c.rect(x - 2., y - 2., WIDTH + 4., height + 4., RULE);
        c.rect(x, y, WIDTH, height, INK);
        c.rect(x, y, WIDTH, 3., CYAN);
        c.text(x + 20., y + 17., title, 2.6, PAPER);
        c.text(x + 21., y + 49., subtitle, 1.32, MUTED);
        c.rect(x + WIDTH - 316., y + 10., 296., 36., GOLD);
        c.text(x + WIDTH - 298., y + 23., "F1 OR CLICK TO CLOSE", 1.45, INK);
    }

    for (i, group) in cards.iter().enumerate() {
        let left = x + 18. + (i % 3) as f32 * (CARD_WIDTH + 12.);
        let top = y + 76. + (i / 3) as f32 * (CARD_HEIGHT + 14.);
        card(c, [left, top], group);
    }
    if c.interface.is_none() {
        c.rect(x + 18., y + height - 40., WIDTH - 36., 1., RULE);
    }
    [x, y]
}

fn rotation_help(c: &mut Canvas, x: f32, top: f32) {
    c.text(x + 636., top, "; / '", TEXT_SIZE, CYAN);
    c.text(x + 710., top, "Rotate map L/R", TEXT_SIZE, PAPER);
    c.text(x + 900., top, "BACKSLASH", TEXT_SIZE, CYAN);
    c.text(x + 1024., top, "North up", TEXT_SIZE, PAPER);
}

pub(super) fn draw_replay(c: &mut Canvas) {
    let [x, y] = panel(
        c,
        SINGLE_ROW_HEIGHT,
        "REPLAY CONTROLS",
        "20 ticks per second   /   5 ticks per turn   /   Up to 8 earlier turns",
        &REPLAY_CARDS,
    );
    let top = y + SINGLE_ROW_HEIGHT - 24.;
    c.text(x + 20., top, "IN REVIEW", TEXT_SIZE, GOLD);
    c.text(
        x + 150.,
        top,
        "Space to latest. Enter plays from here.",
        TEXT_SIZE,
        PAPER,
    );
    rotation_help(c, x, top);
}

fn height(c: &Canvas, more: bool) -> f32 {
    if more && c.interface.is_none() {
        SINGLE_ROW_HEIGHT
    } else {
        HEIGHT
    }
}

fn page_button(c: &Canvas, more: bool) -> [f32; 4] {
    [
        (c.w + WIDTH) * 0.5 - 558.,
        (c.h - height(c, more)) * 0.5 + 10.,
        232.,
        36.,
    ]
}

pub(in crate::display) fn page_hit(c: &Canvas, more: bool, cursor: [f32; 2]) -> bool {
    interface::inside(page_button(c, more), cursor)
}

pub(super) fn draw(c: &mut Canvas, tower: bool, network: bool, more: bool, cursor: [f32; 2]) {
    let cards = basics(tower, network, c.from_home);
    let subtitle = if network && !more {
        "Help does not pause network play. If the link fails, export on each computer."
    } else if more && c.interface.is_some() {
        "The bottom row covers the installed interface. Camera slots remember position, zoom and rotation on each layer."
    } else if more {
        "Save position, zoom and rotation per layer. Filters select your vehicles in view."
    } else if c.interface.is_some() {
        "MENU lists units. N / Shift+N cycles vehicles. Ctrl+Home centers. Backslash resets north. Slash toggles HUD. F4 shows results."
    } else {
        "Groups override 8 AA, 9 aircraft, 0 ships. F10 models/symbols, F11 fullscreen, F12 PNG."
    };
    let compact = more && c.interface.is_none();
    let [x, y] = panel(
        c,
        height(c, more),
        if more {
            "MORE SHORTCUTS"
        } else {
            "SKIRMISH SHORTCUTS"
        },
        subtitle,
        if compact {
            &MORE[..3]
        } else if more {
            &MORE
        } else {
            &cards
        },
    );
    interface::button(
        c,
        page_button(c, more),
        cursor,
        if more {
            "TAB   BASICS"
        } else {
            "TAB   MORE CONTROLS"
        },
        false,
    );
    if c.interface.is_some() {
        for (i, (first, second)) in [
            (
                "Groups override 8 AA, 9 aircraft, 0 ships",
                "LMB / RMB    Left / right mouse buttons",
            ),
            (
                "J    Guard idle vehicles and ships",
                "Mac    Cmd for Ctrl, Option for Alt",
            ),
            (
                "; / ' or Shift+middle drag    Rotate map",
                "F10 models   F11 fullscreen   F12 PNG",
            ),
        ]
        .into_iter()
        .enumerate()
        {
            let left = x + 18. + i as f32 * (CARD_WIDTH + 12.);
            interface::label(c, [left, y + 638., CARD_WIDTH, 22.], first, GOLD);
            interface::label(c, [left, y + 660., CARD_WIDTH, 22.], second, PAPER);
        }
        return;
    }
    let y = y + height(c, more) - HEIGHT;
    c.text(x + 20., y + 655., "J", TEXT_SIZE, MINT);
    c.text(
        x + 68.,
        y + 655.,
        "Idle guard for ground vehicles and ships",
        TEXT_SIZE,
        PAPER,
    );
    rotation_help(c, x, y + 655.);
    c.text(x + 20., y + 674., "LMB", TEXT_SIZE, CYAN);
    c.text(x + 68., y + 674., "Left mouse button", TEXT_SIZE, PAPER);
    c.text(x + 312., y + 674., "RMB", TEXT_SIZE, CYAN);
    c.text(x + 360., y + 674., "Right mouse button", TEXT_SIZE, PAPER);
    c.text(
        x + 616.,
        y + 674.,
        "On Mac use Cmd for Ctrl and Option for Alt.",
        1.30,
        MUTED,
    );
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn both_pages_consume_tab_and_scaled_clicks_without_submitting() -> crate::Result<()> {
        use crate::display::{ElementState, KeyCode, PhysicalSize, tests::client};
        for size in [
            PhysicalSize::new(600, 370),
            PhysicalSize::new(2560, 1080),
            PhysicalSize::new(900, 1400),
        ] {
            let mut app = client();
            let c = Canvas::new(size.width, size.height);
            app.key(KeyCode::KeyW)?;
            let before = app.state.as_ref().unwrap().game.save();
            let orders = app.inputs.clone();
            app.key(KeyCode::F1)?;
            for more in [false, true] {
                let [x, y, w, h] = page_button(&c, more);
                app.cursor = [x + w * 0.5, y + h * 0.5].map(|p| p * c.scale);
                app.select_button(size, ElementState::Pressed)?;
                app.select_button(size, ElementState::Released)?;
                assert!(app.help_open && app.help_more != more);
            }
            app.keyboard_action(KeyCode::Tab, size)?;
            assert!(app.help_open && app.help_more && !app.running);
            app.key(KeyCode::Enter)?;
            app.key(KeyCode::Escape)?;
            app.key(KeyCode::F1)?;
            assert!(app.help_open && !app.help_more && !app.running);
            assert_eq!(orders, app.inputs);
            assert_eq!(before, app.state.as_ref().unwrap().game.save());
        }
        Ok(())
    }

    #[test]
    fn network_help_only_offers_available_recovery_controls() {
        for tower in [false, true] {
            let local = basics(tower, false, true);
            let home = basics(tower, true, true);
            let direct = basics(tower, true, false);
            assert_eq!(local[3].rows, home[3].rows);
            assert_eq!(local[3].rows, direct[3].rows);
            for card in [&direct[5], &home[5]] {
                assert!(
                    !card
                        .rows
                        .iter()
                        .any(|(key, _)| matches!(*key, "TAB" | "F6" | "F7 / F8"))
                );
                assert!(card.rows.contains(&("F7 ON LOSS", "Export recovery")));
            }
            assert!(home[5].rows.contains(&("R AFTER F7", "Recovery setup")));
            assert!(direct[5].rows.contains(&("RESTART", "--recover FILE")));
            assert!(local[5].rows.contains(&("F6", "Local bookmarks")));
        }
    }

    #[test]
    fn labels_fit_without_shrinking_the_type() {
        for group in CARDS
            .iter()
            .chain(&TOWER_CARDS)
            .chain(&basics(false, true, true))
            .chain(&basics(true, true, false))
            .chain(&MORE)
            .chain(&REPLAY_CARDS)
        {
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
        check_bounds(|c| draw(c, false, false, false, [f32::NAN; 2]), HEIGHT);
        check_bounds(|c| draw(c, true, false, false, [f32::NAN; 2]), HEIGHT);
        check_bounds(|c| draw(c, true, true, false, [f32::NAN; 2]), HEIGHT);
        check_bounds(
            |c| draw(c, true, false, true, [f32::NAN; 2]),
            SINGLE_ROW_HEIGHT,
        );
        check_bounds(draw_replay, SINGLE_ROW_HEIGHT);
    }

    fn check_bounds(render: fn(&mut Canvas), panel_height: f32) {
        for (width, height) in [(1200, 740), (600, 370), (2560, 1080), (900, 1400)] {
            let mut c = Canvas::new(width, height);
            c.rect(0., 0., c.w, c.h, PAPER);
            let start = c.vertices.len();
            render(&mut c);
            assert!(c.vertices[..start].iter().all(|v| v.color[3] == 1.));
            assert!(
                c.vertices[start..start + 6]
                    .iter()
                    .all(|v| v.color[3] == 0.74)
            );
            for v in &c.vertices[start + 6..] {
                assert!(v.pos[0].abs() * c.w <= WIDTH + 4.01);
                assert!(v.pos[1].abs() * c.h <= panel_height + 4.01);
                assert!(v.pos.iter().all(|p| p.abs() < 1.));
            }
        }
    }
}
