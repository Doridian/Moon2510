//! Recovery after a stopped network turn, independent of the match view.
use super::{
    Canvas,
    interface::{button, frame, heading, label},
    scene::{GOLD, INK, PAPER},
};

const WIDTH: f32 = 1040.;
const HEIGHT: f32 = 566.;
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

fn escape_hint(from_home: bool) -> &'static str {
    if from_home {
        "Esc returns to network setup."
    } else {
        "Esc exits Moon2510."
    }
}

fn setup_rect(c: &Canvas) -> [f32; 4] {
    [c.w * 0.5 + 80., (c.h - HEIGHT) * 0.5 + 503., 320., 46.]
}

fn physical_bounds(c: &Canvas, [x, y, w, h]: [f32; 4]) -> [f32; 4] {
    [x, y, x + w, y + h].map(|v| v * c.scale)
}

// Only active on the saved Home screen. A second press on Export must
// never open setup when the confirmation replaces that button.
pub(super) fn setup_bounds(c: &Canvas) -> [f32; 4] {
    physical_bounds(c, setup_rect(c))
}

fn action_button(c: &mut Canvas, rect: [f32; 4], cursor: [f32; 2], action: &str) {
    if c.interface.is_some() {
        button(c, rect, cursor, action, false);
    } else {
        let [l, t, w, h] = rect;
        c.rect(l, t, w, h, GOLD);
        // The flat fallback has a bright face. Use dark ink without a shadow.
        let scale = 1.65;
        c.text(
            l + (w - 9. * scale * action.len() as f32) * 0.5,
            t + 16.,
            action,
            scale,
            INK,
        );
    }
}

// Reserve the full diagnostic and feedback areas even for one line.
// Return only Export's bounds in physical pixels.
pub(super) fn draw(
    c: &mut Canvas,
    player: u8,
    tick: u64,
    error: &str,
    status: Option<&str>,
    saved: bool,
    cursor: [f32; 2],
) -> Option<[f32; 4]> {
    let mut reason = lines(error, 4);
    if reason.is_empty() {
        reason.push("The network turn could not finish.".into());
    }
    let mut feedback = lines(status.unwrap_or_default(), 2);
    if saved && feedback.is_empty() {
        feedback.push("Recovery file saved in the working directory.".into());
    }
    let x = (c.w - WIDTH) * 0.5;
    let y = (c.h - HEIGHT) * 0.5;
    let row = |offset, height| [x + 26., y + offset, WIDTH - 52., height];
    c.rect(0., 0., c.w, c.h, INK);
    c.rect(x + 6., y + 8., WIDTH, HEIGHT, 0x050a10);
    frame(c, 0, 0, [x, y, WIDTH, HEIGHT]);
    let title = row(18., 42.);
    let text = "NETWORK TURN STOPPED";
    if c.interface.is_some() {
        frame(c, 23, 0, title);
        heading(c, title, text, CORAL);
    } else {
        let scale = 2.8;
        c.text(
            (c.w - 9. * scale * text.len() as f32) * 0.5,
            y + 28.,
            text,
            scale,
            CORAL,
        );
    }
    label(
        c,
        row(66., 25.),
        &format!("PLAYER {player}       LOCAL TICK {tick}"),
        CYAN,
    );
    let [left, top, width, height] = row(102., 128.);
    c.rect(left, top, width, height, INK);
    label(c, row(109., 21.), "REASON", CORAL);
    let start = 132. + (4 - reason.len()) as f32 * 11.;
    for (i, message) in reason.iter().enumerate() {
        label(
            c,
            [left + 14., y + start + 22. * i as f32, width - 28., 22.],
            message,
            PAPER,
        );
    }

    let export = [x + (WIDTH - 320.) * 0.5, y + 248., 320., 46.];
    let hitbox = if saved {
        heading(c, export, "RECOVERY EXPORTED", MINT);
        None
    } else {
        let action = if status.is_some() {
            "F7  RETRY EXPORT"
        } else {
            "F7  EXPORT RECOVERY"
        };
        action_button(c, export, cursor, action);
        Some(physical_bounds(c, export))
    };
    if saved && status.is_some_and(|s| !s.is_empty()) {
        label(
            c,
            row(302., 24.),
            "Check the working directory for your recovery file.",
            PAPER,
        );
    } else if !saved {
        label(
            c,
            row(302., 24.),
            "Save your .resume file in the working directory before leaving.",
            PAPER,
        );
    }
    for (i, message) in feedback.iter().enumerate() {
        label(
            c,
            row(332. + 24. * i as f32, 24.),
            message,
            if saved { MINT } else { CORAL },
        );
    }
    frame(c, 35, 0, row(392., 102.));
    label(c, row(400., 24.), "RECONNECT", CYAN);
    label(
        c,
        row(430., 24.),
        "Each player needs their own .resume file and the same map.",
        PAPER,
    );
    let can_review = saved && c.from_home;
    let reconnect = if can_review {
        "R opens a preview before connecting. Play may roll back one turn."
    } else if c.from_home {
        "Use Resume or --recover FILE. Play may roll back one turn."
    } else {
        "Use --recover FILE. Play may roll back one turn."
    };
    label(c, row(456., 24.), reconnect, PAPER);

    // Esc returns without carrying the recovery file into setup.
    let hint = escape_hint(c.from_home);
    let color = if c.from_home { CYAN } else { CORAL };
    if can_review {
        label(c, [x + 26., y + 510., 508., 32.], hint, color);
        action_button(c, setup_rect(c), cursor, "R  RECOVERY SETUP");
    } else {
        label(c, row(510., 32.), hint, color);
    }
    hitbox
}

#[cfg(test)]
mod tests {
    use super::*;

    // Check the shortcut and face actually drawn, in both the fallback
    // and installed interface. Compare in clip space after scaling.
    fn has_setup_button(c: &Canvas, w: u32, h: u32, cursor: [f32; 2]) -> bool {
        let mut sample = Canvas::new(w, h);
        if let Some(ui) = &c.interface {
            sample.attach_interface(ui);
        }
        action_button(&mut sample, setup_rect(c), cursor, "R  RECOVERY SETUP");
        c.vertices.windows(sample.vertices.len()).any(|slice| {
            slice
                .iter()
                .zip(&sample.vertices)
                .all(|(a, b)| a.pos == b.pos && a.color == b.color && a.uv == b.uv)
        })
    }

    #[test]
    fn recovery_setup_needs_a_home_export_and_has_a_separate_scaled_target() {
        for (w, h) in [(800, 500), (900, 1440), (2560, 1080)] {
            let mut plain = Canvas::new(w, h);
            let export = draw(&mut plain, 0, 0, "", None, false, [0.; 2]).unwrap();
            let [left, top, right, bottom] = setup_bounds(&plain);
            assert!(left > 0. && right > left && right < w as f32);
            assert!(top > export[3] && bottom > top && bottom < h as f32);
            let cursor = [(left + right) * 0.5, (top + bottom) * 0.5].map(|v| v / plain.scale);
            let [x, y, width, height] = setup_rect(&plain);
            assert!((x..x + width).contains(&cursor[0]));
            assert!((y..y + height).contains(&cursor[1]));
            for from_home in [false, true] {
                for saved in [false, true] {
                    let mut c = Canvas::new(w, h);
                    c.from_home = from_home;
                    let status = if saved {
                        "Saved match.resume"
                    } else {
                        "Export failed"
                    };
                    let target = draw(&mut c, 1, 10, "Disconnected", Some(status), saved, cursor);
                    assert_eq!(target, (!saved).then_some(export));
                    assert_eq!(has_setup_button(&c, w, h, cursor), saved && from_home);
                }
            }
        }
    }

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
                let button = draw(&mut c, 15, u64::MAX, &long, status, saved, [f32::NAN; 2]);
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
                    px.abs() <= WIDTH * 0.5 + 7. && py.abs() <= HEIGHT * 0.5 + 9.
                }));
            }
        }
    }

    #[test]
    fn escape_destination_and_diagnostics_do_not_move_the_export_target() {
        assert_eq!(escape_hint(false), "Esc exits Moon2510.");
        assert_eq!(escape_hint(true), "Esc returns to network setup.");
        for (w, h) in [(800, 500), (900, 1440), (2560, 1080)] {
            let mut c = Canvas::new(w, h);
            let initial = draw(&mut c, 0, 0, "", None, false, [f32::NAN; 2]).unwrap();
            let [left, top, right, bottom] = initial;
            assert!(0. < left && left < right && right < w as f32);
            assert!(0. < top && top < bottom && bottom < h as f32);
            let mut retry = Canvas::new(w, h);
            retry.from_home = true;
            let cursor = [
                (left + right) / (2. * c.scale),
                (top + bottom) / (2. * c.scale),
            ];
            let error = "x".repeat(5000);
            assert_eq!(
                draw(
                    &mut retry,
                    15,
                    u64::MAX,
                    &error,
                    Some(&error),
                    false,
                    cursor
                ),
                Some(initial)
            );
            let footer = (c.h - HEIGHT) * 0.5 + 510.;
            assert!(bottom < footer * c.scale);
            for (shown, color) in [(&c, CORAL), (&retry, CYAN)] {
                let mut sample = Canvas::new(w, h);
                sample.rect(0., 0., 1., 1., color);
                assert!(
                    shown
                        .vertices
                        .iter()
                        .any(|v| v.color == sample.vertices[0].color
                            && (1. - v.pos[1]) * c.h * 0.5 >= footer)
                );
            }
        }
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_recovery_skin_preserves_export_bounds_and_saved_state() -> crate::Result<()> {
        let data = crate::archive(std::env::var("MOON_WD")?)?;
        let state = crate::display::tests::client().state.unwrap();
        let ui = crate::display::interface::load(&data, &state).unwrap();
        let mut plain = Canvas::new(800, 500);
        let target = draw(&mut plain, 0, 5, "Disconnected", None, false, [0.; 2]);
        assert!(target.is_some());
        for saved in [false, true] {
            let mut c = Canvas::new(800, 500);
            c.from_home = true;
            c.attach_interface(&ui);
            let status = saved.then_some("Saved moon-p0-t5.resume");
            let [left, top, right, bottom] = setup_bounds(&c);
            let cursor = [(left + right) * 0.5, (top + bottom) * 0.5].map(|v| v / c.scale);
            let hitbox = draw(&mut c, 0, 5, "Disconnected", status, saved, cursor);
            assert_eq!(hitbox, if saved { None } else { target });
            assert_eq!(has_setup_button(&c, 800, 500, cursor), saved);
            assert!(c.vertices.iter().any(|v| v.uv[1] >= 2.));
            assert!(
                c.vertices
                    .iter()
                    .all(|v| v.pos.iter().all(|p| p.abs() <= 1.))
            );
        }
        Ok(())
    }
}
