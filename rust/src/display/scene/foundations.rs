//! Ground-level concrete and curb details for installed surface terrain.
use super::{Canvas, Footprint, Player, Pos, View, World, art};

impl View {
    pub(super) fn concrete_foundations(&self, c: &mut Canvas, world: &World, player: Player) {
        let start = c.vertices.len();
        for unit in world
            .visible_units_on(player, self.layer)
            .filter(|u| u.building().is_some())
        {
            for tile in unit.tiles() {
                let center = self.center(tile);
                if self.intersects(c, center) {
                    pad(
                        c,
                        center,
                        self.size,
                        tile,
                        exposed(unit.footprint(), unit.pos(), tile),
                        art::unit_color(unit),
                    );
                }
            }
        }
        // Terrain has already set the light for this visible frame.
        for v in &mut c.vertices[start..] {
            for (channel, light) in v.color[..3].iter_mut().zip(c.placements.light.ground) {
                *channel *= light;
            }
        }
    }
}

fn exposed(shape: Footprint, anchor: Pos, tile: Pos) -> [bool; 4] {
    [(0, -1), (1, 0), (0, 1), (-1, 0)].map(|(dx, dy)| {
        let (Some(x), Some(y)) = (tile.x.checked_add_signed(dx), tile.y.checked_add_signed(dy))
        else {
            return true;
        };
        !shape.contains(anchor, Pos { x, y })
    })
}

fn pad(c: &mut Canvas, [cx, cy]: [f32; 2], size: f32, tile: Pos, edges: [bool; 4], team: u32) {
    let [north, east, south, west] = edges;
    let gap = (size * 0.025).min(1.8);
    let inset = |outer| if outer { gap } else { 0. };
    let left = cx - size * 0.5 + inset(west);
    let top = cy - size * 0.5 + inset(north);
    let w = cx + size * 0.5 - inset(east) - left;
    let h = cy + size * 0.5 - inset(south) - top;

    // Let a little of the original surface texture show through the
    // weathered slab. Keep the variation fixed to the tile during pans.
    let key = u32::from(tile.x) | u32::from(tile.y) << 16;
    let noise = (key ^ key.rotate_left(9)).wrapping_mul(0x9e37_79b9);
    let stone = [0x827e71, 0x79786d, 0x838073, 0x7e7b70][(noise >> 30) as usize];
    let slab = c.vertices.len();
    c.rect(left, top, w, h, stone);
    for v in &mut c.vertices[slab..] {
        v.color[3] = 0.79;
    }

    // Only one tile draws a shared joint. At high zoom each slab is
    // divided into four smaller cast panels with a recessed seam.
    let seam = (size * 0.018).clamp(0.75, 1.4);
    if !north {
        c.rect(left, top, w, seam, 0x565549);
    }
    if !west {
        c.rect(left, top, seam, h, 0x565549);
    }
    if size >= 36. {
        c.rect(left, cy - seam, w, seam, 0x615f54);
        c.rect(left, cy, w, seam, 0x8b877b);
        c.rect(cx - seam, top, seam, h, 0x615f54);
        c.rect(cx, top, seam, h, 0x8b877b);
        // Recessed drain cover, inset on an alternating side of the slab.
        if noise & 1 == 0 {
            let u = size / 64.;
            let x = cx + if noise & 2 == 0 { -20. } else { 8. } * u;
            let y = cy + if noise & 4 == 0 { -22. } else { 16. } * u;
            c.rect(x, y, 12. * u, 7. * u, 0x939083);
            c.rect(x, y, 12. * u, 6. * u, 0x494b45);
            for i in [2., 5., 8.] {
                c.rect(x + i * u, y + u, 1.5 * u, 4. * u, 0x76786d);
            }
        }
    }

    // Each exposed edge has a dark foot and a sloped lip. Paint only
    // the ends that meet another exposed edge, including around gaps.
    let curb = (size * 0.065).clamp(1., 4.5);
    for (side, outer) in edges.into_iter().enumerate() {
        if !outer {
            continue;
        }
        let length = if side % 2 == 0 { w } else { h };
        let mut strip = |a: f32, span: f32, depth: f32, thickness: f32, color| {
            let (x, y, width, height) = match side {
                0 => (left + a, top + depth, span, thickness),
                1 => (left + w - depth - thickness, top + a, thickness, span),
                2 => (
                    left + w - a - span,
                    top + h - depth - thickness,
                    span,
                    thickness,
                ),
                _ => (left + depth, top + h - a - span, thickness, span),
            };
            c.rect(x, y, width, height, color);
        };
        let lip = if side == 0 || side == 3 {
            0xa39e8e
        } else {
            0x68665a
        };
        strip(0., length, 0., curb, 0x44423a);
        strip(0., length, curb * 0.32, curb * 0.56, lip);
        let tab = size * 0.14;
        let start = if size >= 28. { curb } else { 0. };
        if edges[(side + 3) % 4] {
            strip(start, tab, curb * 0.3, curb * 0.64, team);
        }
        if edges[(side + 1) % 4] {
            strip(length - start - tab, tab, curb * 0.3, curb * 0.64, team);
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{light::Light, scene::Camera};
    use moon2510::{land::Land, mission::Layer};

    #[test]
    fn curbs_follow_the_walkable_corner_without_crossing_tile_boundaries() -> crate::Result<()> {
        let shape = Footprint::decode(0xc800)?;
        let anchor = Pos { x: 5, y: 5 };
        let right = Pos { x: 6, y: 5 };
        let below = Pos { x: 5, y: 6 };
        assert_eq!(exposed(shape, anchor, anchor), [true, false, false, true]);
        assert_eq!(exposed(shape, anchor, right), [true, true, true, false]);
        assert_eq!(exposed(shape, anchor, below), [false, true, true, true]);
        let mut c = Canvas::new(1200, 740);
        for tile in [anchor, right, below] {
            for size in [8., 22., 36., 64., 160.] {
                c.vertices.clear();
                pad(
                    &mut c,
                    [600., 370.],
                    size,
                    tile,
                    exposed(shape, anchor, tile),
                    0x48e6f4,
                );
                assert!(!c.vertices.is_empty());
                assert!(c.vertices.iter().all(|v| {
                    v.pos[0].abs() * c.w <= size + 0.001 && v.pos[1].abs() * c.h <= size + 0.001
                }));
            }
        }
        Ok(())
    }

    #[test]
    fn concrete_follows_visibility_layer_and_daylight() -> crate::Result<()> {
        let mut w = World::new(Land::flat(32, 16)?, 4);
        w.spawn(Player(0), Pos { x: 3, y: 4 })?;
        w.spawn_factory(Player(1), Pos { x: 26, y: 4 })?;
        w.enable_fog()?;
        let mut c = Canvas::new(1200, 740);
        let mut view = Camera::new(&w, Player(1)).view(&c, &w);
        view.concrete_foundations(&mut c, &w, Player(0));
        assert!(c.vertices.is_empty());
        let mut sample = |view: &View, phase| {
            c.vertices.clear();
            c.placements.light = Light::phase(phase);
            view.concrete_foundations(&mut c, &w, Player(1));
            c.vertices.first().map(|v| v.color)
        };
        let day = sample(&view, 128).unwrap();
        let night = sample(&view, 0).unwrap();
        assert!(day[0] > day[2] && day[0] > night[0] && night[2] > night[0]);
        view.layer = Layer::Tunnel;
        assert!(sample(&view, 128).is_none());
        Ok(())
    }
}
