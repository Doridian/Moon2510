//! Local deck coordinates are in sixty-fourths of a tile. Use the
//! same projected headings as the model and tactical symbol paths.
use super::{Canvas, FOAM, Facing, INK, OrientedPart, projected_step, shade};

pub(super) const DETAIL: f32 = 36.;
const PIVOT: i32 = 8;
const BARREL: i32 = 22;
const STEEL: u32 = 0x8ba1a9;
const HIGHLIGHT: u32 = 0xe1f2f4;

pub(in crate::display) fn ship_muzzle(
    center: [f32; 2],
    size: f32,
    facing: Facing,
) -> Option<[f32; 2]> {
    if size < 16. {
        return None;
    }
    let length = if size >= DETAIL { BARREL } else { 14 };
    let pivot = projected_step(size * PIVOT as f32 / 64., facing.hull);
    let tip = projected_step(size * length as f32 / 64., facing.turret);
    Some(std::array::from_fn(|i| center[i] + pivot[i] + tip[i]))
}

// Recenter OrientedPart's local (16,16) at the deck origin.
struct Deck<'a>(OrientedPart<'a>);

impl Deck<'_> {
    fn patch(&mut self, x: i32, y: i32, w: i32, h: i32, paint: u32) {
        self.0.box_at(x + 16, y + 16, w, h, paint);
    }

    fn facet(&mut self, a: [i32; 2], b: [i32; 2], c: [i32; 2], paint: u32) {
        let p = |xy: [i32; 2]| xy.map(|v| v + 16);
        self.0.face(p(a), p(b), p(c), paint);
    }

    fn cabin(&mut self, x: i32, color: u32) {
        self.patch(x, -9, 14, 18, INK);
        self.patch(x + 1, -8, 11, 15, STEEL);
        self.patch(x + 1, -8, 11, 3, HIGHLIGHT);
        self.patch(x + 2, -4, 6, 8, 0x485b65);
        self.patch(x + 3, -3, 4, 6, color);
        // Paired windscreens and a narrow center mullion.
        for y in [-6, 1] {
            self.patch(x + 9, y, 4, 5, 0x102733);
            self.patch(x + 10, y, 2, 4, 0x81c7d4);
        }
    }
}

pub(super) fn draw(
    c: &mut Canvas,
    center: [f32; 2],
    scale: f32,
    color: u32,
    armed: bool,
    facing: Facing,
) {
    let mut hull = Deck(OrientedPart::new(c, center, scale * 0.5, facing.hull));
    let shadow = shade(color, -83);
    let edge = shade(color, 47);
    // The pilot boat has a low, blunt foredeck and its wheelhouse
    // farther forward. The gunboat has angular shoulders and a long bow.
    let shoulder = if armed { 10 } else { 17 };
    for s in [-1, 1] {
        hull.facet([-27, s * 15], [-23, s * 8], [-8, s * 11], FOAM);
    }
    hull.patch(-24, -14, 24 + shoulder, 28, INK);
    hull.facet([shoulder, -14], [32, 0], [shoulder, 14], INK);
    hull.patch(-22, -12, 22 + shoulder, 24, color);
    hull.facet([shoulder, -12], [28, 0], [shoulder, 12], color);
    hull.patch(-22, -12, 22 + shoulder, 2, edge);
    hull.facet([shoulder, -12], [28, 0], [shoulder, -10], edge);
    hull.patch(-22, 9, 22 + shoulder, 3, shadow);
    hull.facet([shoulder, 9], [28, 0], [shoulder, 12], shadow);
    // Twin drives and a dark inset well at the stern.
    hull.patch(-23, -8, 4, 16, INK);
    for y in [-7, 3] {
        hull.patch(-24, y, 4, 4, STEEL);
        hull.patch(-25, y, 2, 4, 0x425867);
    }
    if !armed {
        hull.cabin(2, color);
        hull.patch(-18, -8, 18, 16, INK);
        // Two rows of recessed hatches distinguish an unarmed deck.
        for y in [-6, 1] {
            hull.patch(-16, y, 14, 5, 0x435765);
            hull.patch(-16, y, 14, 1, 0x82939a);
            for x in [-14, -9, -4] {
                hull.patch(x, y, 1, 5, 0x1c3039);
            }
        }
        hull.facet([18, -5], [24, 0], [18, 5], HIGHLIGHT);
        return;
    }
    hull.cabin(-15, color);
    hull.patch(-19, -7, 3, 14, 0x354c5a);
    hull.patch(0, -7, 14, 14, shadow);
    let pivot = hull.0.at([16 + PIVOT, 16]);
    let mut gun = Deck(OrientedPart::new(c, pivot, scale * 0.5, facing.turret));
    gun.patch(3, -4, BARREL - 3, 8, INK);
    gun.patch(5, -2, BARREL - 6, 4, STEEL);
    gun.patch(6, -2, BARREL - 7, 2, HIGHLIGHT);
    gun.patch(BARREL - 5, -3, 2, 6, 0x405465);
    gun.patch(-7, -7, 15, 14, INK);
    gun.patch(-5, -5, 11, 10, STEEL);
    gun.patch(-5, -5, 11, 2, HIGHLIGHT);
    gun.patch(-5, 3, 11, 2, 0x526575);
    gun.patch(-3, -2, 5, 4, INK);
    gun.patch(-2, -2, 3, 3, color);
}
