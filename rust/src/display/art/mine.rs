//! Close-zoom mine. The gold facets identify the building at any ore level.
use super::{INK, Sprite, shade};

impl Sprite<'_> {
    pub(super) fn headframe(&mut self, color: u32) {
        self.box_at(2, 22, 28, 6, INK);
        self.box_at(3, 24, 26, 3, 0x435865);
        self.box_at(3, 24, 26, 1, 0x9db2b2);
        self.face([2, 24], [16, 3], [30, 24], INK);

        // Splayed steel trusses with painted outer flanges and bolted feet.
        for side in [-1, 1] {
            let p = |offset: i32, y| [16 + side * offset, y];
            let edge = if side < 0 { 0xc4d9dc } else { 0x829da7 };
            self.face(p(5, 10), p(12, 22), p(6, 22), 0x354856);
            self.face(p(5, 10), p(6, 22), p(2, 10), 0x354856);
            self.stroke(p(3, 11), p(8, 16), 0x718895);
            self.stroke(p(8, 16), p(6, 22), 0x718895);
            self.stroke(p(5, 11), p(4, 16), edge);
            self.stroke(p(4, 16), p(11, 22), edge);
            self.stroke(p(2, 10), p(6, 22), edge);
            self.face(p(5, 10), p(12, 22), p(9, 22), color);
            self.face(p(5, 10), p(9, 22), p(3, 10), color);
            self.stroke(p(5, 10), p(12, 22), shade(color, 52));
            let x = 13 + side * 10;
            self.box_at(x - 1, 21, 8, 5, INK);
            self.box_at(x, 22, 6, 3, shade(color, -70));
            self.box_at(x, 22, 6, 1, color);
            for dx in [1, 4] {
                self.box_at(x + dx, 23, 1, 1, 0xc4d9dc);
            }
        }

        // Hoist housing, recessed vents and suspended auger.
        self.box_at(13, 3, 6, 3, INK);
        self.box_at(14, 4, 4, 1, 0x91aeb8);
        self.box_at(9, 5, 14, 6, INK);
        self.box_at(10, 6, 12, 4, shade(color, -67));
        self.box_at(10, 6, 12, 3, color);
        self.face([10, 6], [20, 6], [10, 8], shade(color, 52));
        for x in [16, 18, 20] {
            self.box_at(x, 7, 1, 2, INK);
        }
        self.box_at(15, 11, 2, 8, 0x6e8997);
        self.box_at(15, 11, 1, 8, 0xe2f4ef);
        self.box_at(14, 12, 4, 3, 0x496270);
        self.box_at(14, 12, 4, 1, 0xb1c9ce);
        for y in [16, 18] {
            self.stroke([14, y + 1], [18, y - 1], 0xa2bbc4);
        }

        // A broken crest with pale upper faces and amber fracture planes.
        self.face([8, 26], [16, 18], [24, 26], 0x7b421e);
        self.face([11, 23], [16, 18], [14, 24], 0xffed9a);
        self.face([16, 18], [19, 21], [14, 24], 0xffc453);
        self.face([14, 24], [19, 21], [18, 26], 0xe38121);
        self.face([9, 25], [12, 22], [15, 25], 0xffb633);
        self.face([9, 25], [12, 22], [11, 25], 0xffdf70);
        self.face([17, 25], [20, 21], [23, 25], 0xffdc66);
        self.face([20, 21], [24, 25], [21, 25], 0xd37620);
    }
}

#[test]
fn headframe_preserves_team_paint_and_clears_status_strips() {
    use super::{Canvas, Player, team};
    for slot in 0..16 {
        let paint = team(Player(slot));
        let rgb = [16, 8, 0].map(|s| ((paint >> s) & 255u32) as f32 / 255.);
        for scale in [1.5, 3., 6.] {
            let mut c = Canvas::new(1200, 740);
            Sprite {
                canvas: &mut c,
                origin: [600., 370.],
                scale,
            }
            .headframe(paint);
            assert!(c.vertices.len() < 550);
            let mut legs = [false; 2];
            for v in c.vertices {
                let x = v.pos[0] * 600. / scale;
                let y = -v.pos[1] * 370. / scale;
                assert!((0.999..=31.001).contains(&x));
                assert!((2.999..=28.001).contains(&y));
                if v.color[..3] == rgb && y > 15. {
                    legs[usize::from(x > 16.)] = true;
                }
            }
            assert_eq!(legs, [true; 2]);
        }
    }
}
