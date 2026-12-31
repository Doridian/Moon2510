//! Close-zoom refinery. The same front arc bends the steel shell, paint
//! and safety stripes, with the GPU interpolating highlights between ribs.
use super::{INK, Sprite};
use crate::display::{Vertex, light::Light};

type Rgb = [f32; 3];
type Point = [f32; 2];

const ARC: [Point; 7] = [
    [-1., 0.],
    [-0.866, 0.5],
    [-0.5, 0.866],
    [0., 1.],
    [0.5, 0.866],
    [0.866, 0.5],
    [1., 0.],
];

fn facet<const N: usize>(s: &mut Sprite<'_>, corners: [(Point, Rgb); N]) {
    let [left, top] = s.origin;
    let canvas = &mut s.canvas;
    let points = corners.map(|([x, y], [r, g, b])| {
        let x = left + x * s.scale;
        let y = top + y * s.scale;
        (
            [2. * x / canvas.w - 1., 1. - 2. * y / canvas.h],
            [r, g, b, 1.],
        )
    });
    for end in 2..N {
        for i in [0, end - 1, end] {
            let (pos, color) = points[i];
            canvas.vertices.push(Vertex {
                depth_ratio: 1.,
                pos,
                color,
                uv: [-1.; 2],
            });
        }
    }
}

// The narrow reflection travels along the wall as the light changes.
// Retain a cool steel edge on the far side even at night.
fn steel(light: Light, [x, depth]: Point) -> Rgb {
    let [east, south, _] = light.direction;
    let diffuse = (east * x + south * depth).max(0.);
    let gloss = (1. - (x - east * 0.52).abs() * 1.8).max(0.).powi(2);
    let base = [0.58, 0.69, 0.77];
    std::array::from_fn(|i| {
        let fill = light.ambient[i] * (0.53 + 0.47 * depth);
        let direct = light.sun[i] * (0.14 + 0.5 * diffuse);
        (base[i] * (fill + direct) + light.sun[i] * 0.57 * gloss).min(1.)
    })
}

fn vessel(s: &mut Sprite<'_>, x: i32, top: i32, paint: Rgb) {
    s.box_at(x - 6, top, 12, 24 - top, INK);
    let light = s.canvas.placements.light;
    let (cx, cy) = (x as f32, top as f32);
    let metal = ARC.map(|normal| steel(light, normal));
    let stripe = ARC.map(|[u, _]| {
        if u.abs() <= 0.5 {
            paint
        } else {
            paint.map(|v| v * (1.68 - 1.15 * u.abs()))
        }
    });
    let safety = ARC.map(|[u, _]| [1., 0.76, 0.34].map(|v| v * (1. - 0.3 * u.abs())));
    for i in 0..ARC.len() - 1 {
        let j = i + 1;
        let side = |k: usize, y: f32| [cx + 5.5 * ARC[k][0], y + 2. * ARC[k][1]];
        let foot = |c: Rgb| c.map(|v| 0.68 * v);
        facet(
            s,
            [
                (side(i, cy), metal[i]),
                (side(j, cy), metal[j]),
                (side(j, 23.7), foot(metal[j])),
                (side(i, 23.7), foot(metal[i])),
            ],
        );
        let mut band = |y: f32, h: f32, left, right| {
            facet(
                s,
                [
                    (side(i, y), left),
                    (side(j, y), right),
                    (side(j, y + h), right),
                    (side(i, y + h), left),
                ],
            );
        };
        band(cy + 1.5, 3.6, stripe[i], stripe[j]);
        band(cy + 5.1, 0.52, [0.1, 0.17, 0.2], [0.1, 0.17, 0.2]);
        band(21.5, 0.85, safety[i], safety[j]);
    }

    // A rolled rim catches the sun on one side of the recessed lid.
    let lid = [0.62, 0.72, 0.78];
    let roof: Rgb =
        std::array::from_fn(|i| lid[i] * (light.ambient[i] + light.sun[i] * light.direction[2]));
    for (rx, ry, base, shine) in [(6., 2.5, 1.1, 0.82), (5., 1.72, 0.72, -0.24)] {
        for sign in [-1., 1.] {
            let edge = ARC.map(|[u, d]| {
                let v = sign * d;
                let facing = light.direction[0] * u + light.direction[1] * v;
                let color = roof.map(|ch| (ch * (base + shine * facing)).min(1.));
                ([cx + rx * u, cy + ry * v], color)
            });
            for pair in edge.windows(2) {
                facet(s, [([cx, cy], roof), pair[0], pair[1]]);
            }
        }
    }
}

impl Sprite<'_> {
    pub(super) fn storage(&mut self, color: u32) {
        let paint = [16u32, 8, 0].map(|shift| ((color >> shift) & 255) as f32 / 255.);
        // Raised plinth and drain slots.
        self.box_at(2, 23, 28, 5, INK);
        self.box_at(3, 26, 26, 1, 0x546776);
        for x in [5, 10, 15, 20, 25] {
            self.box_at(x, 26, 2, 1, 0x1e303b);
        }
        vessel(self, 23, 14, paint);

        // An elbow runs behind the tall tank and into the near lid.
        self.box_at(12, 7, 13, 4, INK);
        self.box_at(21, 8, 4, 7, INK);
        self.box_at(13, 8, 11, 2, 0x7693a3);
        self.box_at(22, 9, 2, 5, 0x78909d);
        self.box_at(13, 8, 10, 1, 0xc7d8db);
        self.box_at(22, 9, 1, 4, 0xb6c9ce);
        self.box_at(20, 13, 6, 2, 0x263942);
        self.box_at(21, 13, 4, 1, 0xa8b9bb);
        self.box_at(17, 7, 2, 4, 0x263942);
        self.box_at(17, 7, 1, 3, 0x95abb3);

        vessel(self, 9, 7, paint);
        self.box_at(7, 6, 4, 2, 0x263942);
        self.box_at(7, 6, 4, 1, 0xb3c7ce);

        // Slim access ladder along the outer wall, clear of the center band.
        let [x, y] = self.at([3, 8]);
        let step = self.scale;
        for offset in [0., 2.6] {
            let left = x + offset * step;
            self.canvas.rect(left, y, 0.8 * step, 16. * step, INK);
            self.canvas.rect(left, y, 0.36 * step, 16. * step, 0xadc0c3);
        }
        for i in 0..7 {
            let top = y + (1. + 2.3 * i as f32) * step;
            self.canvas.rect(x, top, 2.8 * step, 0.48 * step, 0x9db0b2);
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{Canvas, art::team};
    use moon2510::world::Player;

    fn render(scale: f32, light: Light, color: u32) -> Vec<(Point, [f32; 4])> {
        let mut c = Canvas::new(1200, 740);
        c.placements.light = light;
        Sprite {
            canvas: &mut c,
            origin: [600., 370.],
            scale,
        }
        .storage(color);
        c.vertices
            .into_iter()
            .map(|v| ([v.pos[0] * 600. / scale, -v.pos[1] * 370. / scale], v.color))
            .collect()
    }

    #[test]
    fn refinery_bounds_and_ownership_hold_across_the_light_cycle() {
        for player in 0..16 {
            let paint = team(Player(player));
            let mut c = Canvas::new(1200, 740);
            c.rect(0., 0., 1., 1., paint);
            let exact = c.vertices[0].color;
            for scale in [1.5, 3., 6.] {
                let vertices = render(scale, Light::phase(player * 16), paint);
                assert!(vertices.len() < 650);
                let mut painted = [false; 2];
                for ([x, y], rgba) in vertices {
                    assert!((0.999..=31.001).contains(&x));
                    assert!((2.999..=28.001).contains(&y));
                    assert!(rgba.iter().all(|v| (0.0..=1.0).contains(v)));
                    if rgba == exact {
                        painted[usize::from(x > 16.)] = true;
                    }
                }
                assert_eq!(painted, [true; 2]);
            }
        }
    }

    #[test]
    fn moving_the_light_moves_the_reflection_without_moving_the_tanks() {
        let lamp = |east| Light {
            direction: [east, 0., 0.],
            ..Light::default()
        };
        let draw = |east| render(3., lamp(east), team(Player(0)));
        let west = draw(-1.);
        let east = draw(1.);
        assert!(west.iter().map(|v| v.0).eq(east.iter().map(|v| v.0)));
        for x in [9., 23.] {
            let shine = |pixels: &[(Point, [f32; 4])], side: f32| {
                let (_, tint) = pixels
                    .iter()
                    .find(|([u, v], _)| {
                        (*u - (x + 2.75 * side)).abs() < 0.001 && (*v - 25.432).abs() < 0.001
                    })
                    .unwrap();
                tint[1]
            };
            assert!(shine(&west, -1.) > shine(&west, 1.));
            assert!(shine(&east, 1.) > shine(&east, -1.));
        }
    }
}
