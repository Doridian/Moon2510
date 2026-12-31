//! Dialog frames use the piece order from src/windowframe.cpp. Each
//! piece can be a separate subrectangle of a different texture frame.
use super::{Interface, SCALE, Sprite, dialogs::State};
use crate::display::Canvas;

// Center, top, bottom, left, right, then the four corners in row order.
const CELLS: [(usize, usize); 9] = [
    (1, 1),
    (1, 0),
    (1, 2),
    (0, 1),
    (2, 1),
    (0, 0),
    (2, 0),
    (0, 2),
    (2, 2),
];

// A narrow label can be smaller than its two caps. Shrink the caps
// together so they meet without crossing or bleeding outside the box.
fn cuts(start: f32, span: f32, first: u32, last: u32) -> [f32; 4] {
    let (a, b) = (first as f32 * SCALE, last as f32 * SCALE);
    let end = start + span;
    if a + b >= span {
        let split = start + span * (a / (a + b));
        [start, split, split, end]
    } else {
        [start, start + a, end - b, end]
    }
}

// The last repeat samples only the part that fits. Alignment 2 is
// randomized in src/windowimages.cpp. Use a stable origin for the HUD.
fn spans(
    cuts: [f32; 4],
    cell: usize,
    pixels: u32,
    stretch: bool,
    align: u32,
) -> impl ExactSizeIterator<Item = (f32, f32, u16, u16)> + Clone {
    let start = cuts[cell];
    let span = cuts[cell + 1] - start;
    let step = if stretch { span } else { pixels as f32 * SCALE };
    let count = if step > 0. {
        (span / step).ceil() as usize
    } else {
        0
    };
    (0..count).map(move |i| {
        let offset = i as f32 * step;
        let len = step.min(span - offset);
        let used = if stretch {
            pixels
        } else {
            ((len / SCALE).ceil() as u32).min(pixels)
        };
        let skip = match align & 3 {
            1 => (pixels - used) / 2,
            3 => pixels - used,
            _ => 0,
        };
        (start + offset, len, skip as u16, (skip + used) as u16)
    })
}

impl Interface {
    pub(in crate::display) fn frame(
        &self,
        c: &mut Canvas,
        look: u8,
        state: u16,
        dst: [f32; 4],
    ) -> bool {
        let Some(style) = self
            .dialogs
            .state(look, state)
            .or_else(|| self.dialogs.state(look, 0))
        else {
            return false;
        };
        let first = c.vertices.len();
        if self.draw_frame(c, style, dst).is_none() {
            // A missing page must leave a clean slate for the fallback.
            c.vertices.truncate(first);
            return false;
        }
        c.vertices.len() > first
    }

    fn draw_frame(&self, c: &mut Canvas, style: &State, [x, y, w, h]: [f32; 4]) -> Option<()> {
        if w <= 0. || h <= 0. || ![x, y, x + w, y + h].into_iter().all(f32::is_finite) {
            return None;
        }
        let mut images = [None; 9];
        for (image, piece) in images.iter_mut().zip(style.pieces) {
            if let Some(p) = piece {
                let source = self.textures.get(p.texture)?.get(p.frame)?;
                *image = Some(source.crop([p.left, p.top, p.right, p.bottom])?);
            }
        }
        let size = |i: usize| images[i].map_or([0, 0], |s: Sprite| s.size);
        let cols = cuts(x, w, size(3)[0], size(4)[0]);
        let rows = cuts(y, h, size(1)[1], size(2)[1]);
        // Bound work even for malformed one-pixel patterns on wide screens.
        let mut budget = 4096usize;
        for ((col, row), image) in CELLS.into_iter().zip(images) {
            let Some(image) = image else { continue };
            let flags = style.flags;
            let across = spans(
                cols,
                col,
                image.size[0],
                col != 1 || flags & 4 != 0,
                flags >> 4,
            );
            let down = spans(
                rows,
                row,
                image.size[1],
                row != 1 || flags & 8 != 0,
                flags >> 6,
            );
            let tiles = across.len().checked_mul(down.len())?;
            if tiles == 0 {
                continue;
            }
            budget = budget.checked_sub(tiles)?;
            for (y, h, top, bottom) in down {
                for (x, w, left, right) in across.clone() {
                    image
                        .crop([left, top, right, bottom])?
                        .draw(c, [x, y, w, h]);
                }
            }
        }
        Some(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn thin_caps_meet_and_repeated_centers_clip_the_last_piece() {
        assert_eq!(cuts(5., 9., 2, 4), [5., 8., 8., 14.]);
        assert_eq!(cuts(5., 6., 2, 4), [5., 7., 7., 11.]);
        let bounds = cuts(0., 75., 6, 6);
        assert!(spans(bounds, 1, 32, false, 0).eq([(9., 48., 0, 32), (57., 9., 0, 6)]));
        assert!(spans(bounds, 1, 32, false, 3).eq([(9., 48., 0, 32), (57., 9., 26, 32)]));
        assert!(spans(bounds, 1, 32, true, 0).eq([(9., 57., 0, 32)]));
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_skirmish_frames_cover_their_boxes_and_change_button_state() -> crate::Result<()> {
        let data = crate::archive(std::env::var("MOON_WD")?)?;
        for scheme in ["EDsolid", "UCSsolid", "LC"] {
            let skin = Interface::load(&data, scheme)?;
            let mut c = Canvas::new(1200, 740);
            for (look, w, h) in [
                (35, 177., 182.),
                (23, 1123., 24.),
                (3, 133., 26.),
                (35, 8., 6.),
            ] {
                c.vertices.clear();
                assert!(skin.frame(&mut c, look, 0, [24., 38., w, h]));
                let mut area = 0.;
                for tri in c.vertices.as_chunks::<3>().0 {
                    let [[x, y], [u, v], [a, b]] = std::array::from_fn(|i| {
                        let [x, y] = tri[i].pos;
                        let point = [(x + 1.) * 0.5 * c.w, (1. - y) * 0.5 * c.h];
                        assert!((23.999..=24.001 + w).contains(&point[0]));
                        assert!((37.999..=38.001 + h).contains(&point[1]));
                        point
                    });
                    area += ((u - x) * (b - y) - (a - x) * (v - y)).abs() * 0.5;
                }
                assert!((area - w * h).abs() < 1., "{scheme} look {look}");
            }
            let button = |state| {
                let mut c = Canvas::new(1200, 740);
                assert!(skin.frame(&mut c, 3, state, [12., 24., 96., 24.]));
                c.vertices.into_iter().map(|v| v.uv).collect::<Vec<_>>()
            };
            assert_ne!(button(0), button(4));
            assert_eq!(button(4), button(8));
            assert_eq!(button(0), button(u16::MAX));
            let before = c.vertices.len();
            assert!(!skin.frame(&mut c, 35, 0, [0., 0., 1e8, 1e8]));
            assert_eq!(c.vertices.len(), before);
        }
        Ok(())
    }
}
