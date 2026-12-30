//! Recovery after a stopped network turn, independent of the match view.
use super::{
    Canvas,
    scene::{GOLD, INK, MUTED, PAPER},
};

const WIDTH: f32 = 1040.;
const PANEL: u32 = 0x142432;
const CORAL: u32 = 0xff9980;
const MINT: u32 = 0x8be9b4;
const CYAN: u32 = 0x79d6f1;
const COLUMNS: usize = 64;

// The canvas font is ASCII. Keep diagnostics readable even for unbroken
// paths and bound the amount of text processed on every redraw.
fn lines(message: &str, limit: usize) -> Vec<String> {
    let clean: String = message
        .chars()
        .take(COLUMNS * limit + 1)
        .map(|ch| match ch {
            c if c.is_ascii_graphic() => c,
            c if c.is_whitespace() => ' ',
            _ => '?',
        })
        .collect();
    let mut text = clean.trim();
    let mut result = Vec::new();
    for i in 0..limit {
        if text.is_empty() {
            break;
        }
        if text.len() <= COLUMNS {
            result.push(text.to_owned());
            break;
        }
        if i + 1 == limit {
            result.push(format!("{}...", &text[..COLUMNS - 3]));
            break;
        }
        let end = text[..=COLUMNS].rfind(' ').unwrap_or(COLUMNS);
        result.push(text[..end].trim_end().to_owned());
        text = text[end..].trim_start();
    }
    result
}

// Return the visible export button in physical cursor coordinates. The
// panel shifts vertically with the number of diagnostic lines.
pub(super) fn draw(
    c: &mut Canvas,
    player: u8,
    tick: u64,
    error: &str,
    status: Option<&str>,
    saved: bool,
) -> Option<[f32; 4]> {
    let mut reason = lines(error, 4);
    if reason.is_empty() {
        reason.push("The network turn could not finish.".into());
    }
    let mut feedback = lines(status.unwrap_or_default(), 2);
    if saved && feedback.is_empty() {
        feedback.push("Recovery file saved in the working directory.".into());
    }
    let diagnostic_height = 28. + reason.len() as f32 * 25.;
    let height = 438. + diagnostic_height;
    let x = (c.w - WIDTH) * 0.5;
    let y = (c.h - height) * 0.5;
    let left = x + 36.;
    c.rect(0., 0., c.w, c.h, INK);
    c.rect(x + 6., y + 8., WIDTH, height, 0x050a10);
    c.rect(x, y, WIDTH, height, PANEL);
    c.rect(x, y, WIDTH, 5., CORAL);
    c.text(left, y + 34., "NETWORK TURN STOPPED", 3.55, PAPER);
    c.text(left, y + 82., &format!("PLAYER {player}"), 1.8, CYAN);
    c.text(
        left + 224.,
        y + 82.,
        &format!("LOCAL TICK {tick}"),
        1.8,
        MUTED,
    );
    c.rect(left, y + 122., WIDTH - 72., diagnostic_height, INK);
    c.rect(left, y + 122., 4., diagnostic_height, CORAL);
    for (i, row) in reason.iter().enumerate() {
        c.text(left + 20., y + 142. + 25. * i as f32, row, 1.6, PAPER);
    }

    // Keep the recovery instructions stationary across retries and success.
    let action = y + 154. + diagnostic_height;
    let button = if saved {
        c.text(left, action + 9., "RECOVERY FILE", 1.95, MINT);
        None
    } else {
        let width = 208.;
        let height = 40.;
        c.rect(left, action, width, height, GOLD);
        c.text(left + 15., action + 12., "EXPORT  F7", 2., INK);
        c.text(
            left + width + 20.,
            action + 13.,
            "Save .resume in the working directory.",
            1.85,
            PAPER,
        );
        Some([left, action, left + width, action + height].map(|v| v * c.scale))
    };
    for (i, row) in feedback.iter().enumerate() {
        c.text(
            left,
            action + 52. + 24. * i as f32,
            row,
            1.65,
            if saved { MINT } else { CORAL },
        );
    }
    c.rect(left, action + 112., WIDTH - 72., 2., 0x304653);
    c.text(left, action + 141., "RECONNECT", 1.7, CYAN);
    c.text(
        left,
        action + 173.,
        "Each player uses --recover FILE with their own .resume file",
        1.75,
        PAPER,
    );
    c.text(
        left,
        action + 201.,
        "and the same map. Play may roll back one turn.",
        1.75,
        PAPER,
    );
    c.rect(left, action + 236., 76., 32., 0x294153);
    c.text(left + 14., action + 245., "ESC", 1.8, PAPER);
    c.text(left + 92., action + 245., "Close", 1.8, MUTED);
    button
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn diagnostics_fit_the_font_and_elide_long_paths() {
        assert_eq!(lines("Lost\ncontact\twith Ω", 4), ["Lost contact with ?"]);
        assert_eq!(lines(r"C:\games\file", 4), [r"C:\games\file"]);
        let rows = lines(&"z".repeat(5000), 4);
        assert_eq!(rows.len(), 4);
        assert!(rows.iter().all(|row| row.len() == COLUMNS));
        assert!(rows[3].ends_with("..."));
    }

    #[test]
    fn export_prompt_is_replaced_by_confirmation_inside_the_panel() {
        let long = "socket error ".repeat(500);
        for (w, h) in [(800, 500), (900, 1440), (2560, 1080)] {
            for (status, saved) in [
                (None, false),
                (Some(long.as_str()), false),
                (Some("Saved moon-p15-t35.resume"), true),
                (None, true),
            ] {
                let mut c = Canvas::new(w, h);
                let button = draw(&mut c, 15, u64::MAX, &long, status, saved);
                assert_eq!(button.is_some(), !saved);
                let mut sample = Canvas::new(w, h);
                sample.rect(0., 0., 1., 1., if saved { MINT } else { GOLD });
                let foreground = &c.vertices[6..];
                assert!(
                    foreground
                        .iter()
                        .any(|v| v.color == sample.vertices[0].color)
                );
                if saved {
                    sample.rect(0., 0., 1., 1., GOLD);
                    assert!(
                        foreground
                            .iter()
                            .all(|v| v.color != sample.vertices[6].color)
                    );
                }
                assert!(foreground.iter().all(|v| {
                    let px = v.pos[0] * c.w * 0.5;
                    let py = v.pos[1] * c.h * 0.5;
                    px.abs() <= WIDTH * 0.5 + 7. && py.abs() < c.h * 0.5
                }));
            }
        }
    }
}
