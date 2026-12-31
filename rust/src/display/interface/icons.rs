//! make_top_bar (src/panels.cpp) uses dedicated checkbox looks for the
//! map, tunnel layer, selection panel and alternate views.
use super::{Canvas, GOLD, SCALE, button, inside};

fn draw(c: &mut Canvas, [x, y, w, h]: [f32; 4], title: &str, checked: bool) -> Option<()> {
    let look = match title {
        "LAYER" => 26,
        "MAP" => 27,
        "PANEL" => 28,
        "VIEWS" => 29,
        _ => return None,
    };
    let ui = c.interface.clone()?;
    // Button::set_checked sets bit 8. Bit 4 is a held mouse press, not
    // pointer hover. Do not substitute the unchecked art for a missing state.
    let state = u16::from(checked) * 8;
    let pieces = &ui.dialogs.state(look, state)?.pieces;
    let center = pieces[0]?;
    // The 16px square has fixed side caps on ED and LC, none on UCS.
    // Preserve the glyph's aspect ratio inside the larger text hit target.
    let caps: f32 = [pieces[3], pieces[4]]
        .into_iter()
        .flatten()
        .map(|p| f32::from(p.right - p.left) * SCALE)
        .sum();
    let width = f32::from(center.right - center.left);
    let height = f32::from(center.bottom - center.top);
    let scale = SCALE.min(h / height).min((w - caps) / width);
    if scale <= 0. {
        return None;
    }
    let (iw, ih) = (width * scale + caps, height * scale);
    let dst = [x + (w - iw) * 0.5, y + (h - ih) * 0.5, iw, ih];
    ui.frame(c, look, state, dst).then_some(())
}

pub(super) fn toggle(
    c: &mut Canvas,
    rect: [f32; 4],
    cursor: [f32; 2],
    title: &str,
    pressed: bool,
) -> bool {
    if draw(c, rect, title, pressed).is_none() {
        return button(c, rect, cursor, title, pressed);
    }
    let hover = inside(rect, c.menu_cursor.unwrap_or(cursor));
    if hover {
        let [x, y, w, h] = rect;
        c.rect(x, y + h - 2., w, 2., GOLD);
    }
    hover
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::interface::Interface;
    use std::sync::Arc;

    const RECT: [f32; 4] = [94., 710., 66., 28.];

    #[test]
    fn missing_toggle_uses_the_same_button_and_hit_box() {
        for title in ["MAP", "PANEL", "MENU", "HOME", "VIEWS", "LAYER"] {
            for point in [[94., 710.], [159., 737.], [160., 738.]] {
                let mut icon = Canvas::new(1200, 740);
                let mut text = Canvas::new(1200, 740);
                assert_eq!(
                    toggle(&mut icon, RECT, point, title, true),
                    button(&mut text, RECT, point, title, true)
                );
                assert!(!icon.vertices.is_empty());
                assert_eq!(icon.vertices.len(), text.vertices.len());
            }
        }
    }

    #[test]
    #[ignore = "set MOON_WD to the game's installed WDFiles directory"]
    fn installed_bar_toggles_use_checked_looks_and_keep_square_glyphs() -> crate::Result<()> {
        let data = crate::archive(std::env::var("MOON_WD")?)?;
        for scheme in ["EDsolid", "UCSsolid", "LC"] {
            let ui = Arc::new(Interface::load(&data, scheme)?);
            let mut c = Canvas::new(1200, 740);
            c.attach_interface(&ui);
            assert!(draw(&mut c, RECT, "HOME", false).is_none());
            assert!(c.vertices.is_empty());
            for (title, look) in [("LAYER", 26), ("MAP", 27), ("PANEL", 28), ("VIEWS", 29)] {
                for (checked, state) in [(true, 8), (false, 0)] {
                    c.vertices.clear();
                    assert!(!toggle(&mut c, RECT, [0., 0.], title, checked));
                    let width = if scheme == "UCSsolid" { 24. } else { 36. };
                    let dst = [127. - width * 0.5, 712., width, 24.];
                    let mut expected = Canvas::new(1200, 740);
                    assert!(ui.frame(&mut expected, look, state, dst));
                    assert!(
                        c.vertices
                            .iter()
                            .map(|v| (v.pos, v.uv))
                            .eq(expected.vertices.iter().map(|v| (v.pos, v.uv)))
                    );
                    // A click on the old text margin still operates the toggle.
                    assert!(toggle(&mut c, RECT, [95., 711.], title, checked));
                }
            }
        }
        Ok(())
    }
}
