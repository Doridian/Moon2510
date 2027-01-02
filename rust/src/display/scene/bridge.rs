//! Static bridge decks. Draw the same walkable tiles over water and the
//! installed ground atlas, before applying the current light and sight.
use super::{Canvas, Player, Pos, Visibility, World};
use moon2510::mission::Bridge;

// src/bridge.cpp bridge_piece_at. Open the exit to the bank as well as
// adjoining spans at the same height. A hidden neighbour must not change
// the visible edge until its cell has been explored.
fn openings(world: &World, player: Player, deck: &Bridge) -> [bool; 4] {
    let mut sides = [false; 4];
    for (i, (dx, dy)) in [(0, -1), (0, 1), (-1, 0), (1, 0)].into_iter().enumerate() {
        let Some(x) = deck.x.checked_add_signed(dx) else {
            continue;
        };
        let Some(y) = deck.y.checked_add_signed(dy) else {
            continue;
        };
        sides[i] = usize::from(deck.kind) == i
            || Visibility::at(world, player, Pos { x, y }) != Visibility::Unseen
                && world
                    .land()
                    .bridge(x, y)
                    .is_some_and(|b| b.height == deck.height);
    }
    sides
}

pub(super) fn draw(
    c: &mut Canvas,
    world: &World,
    player: Player,
    deck: &Bridge,
    [x, y]: [f32; 2],
    size: f32,
) {
    let sides = openings(world, player, deck);
    let [north, south, west, east] = sides;
    // Prefer the continuous span for the ribs. Use the stored quarter
    // turn to break ties at intersections.
    let vertical = if (north && south) != (west && east) {
        north && south
    } else {
        deck.facing & 64 != 0
    };
    let s = size / 32.;
    let mut plate = |x0: f32, y0: f32, w: f32, h: f32, color| {
        c.rect(x + x0 * s, y + y0 * s, w * s, h * s, color);
    };
    plate(0., 0., 32., 32., 0x49535c);
    plate(0., 0., 31., 31., 0x76868b);
    if size >= 16. {
        for y in [4., 12., 20., 28.] {
            if vertical {
                plate(0., y, 31., 1., 0x5f707b);
                plate(0., y + 1., 31., 1., 0x8b9797);
            } else {
                plate(y, 0., 1., 31., 0x5f707b);
                plate(y + 1., 0., 1., 31., 0x8b9797);
            }
        }
    }
    // Narrow safety rails hug the outside of a crossing. No internal
    // rails divide the two lanes or block the approach on dry ground.
    for (edge, open) in sides.into_iter().enumerate() {
        if open {
            continue;
        }
        let high = edge % 2 == 1;
        let mut rail = |start: f32, length: f32, inset: f32, thickness: f32, rgb| {
            let offset = if high { 32. - inset - thickness } else { inset };
            if edge < 2 {
                plate(start, offset, length, thickness, rgb)
            } else {
                plate(offset, start, thickness, length, rgb)
            }
        };
        rail(0., 32., 0., 4., 0x273640);
        rail(0., 32., 1., 2., 0xd1b071);
        if size >= 16. {
            for i in [0., 16.] {
                rail(i, 5., 1., 2., 0x4a545a);
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{
        scene::{Camera, UNSEEN, fog},
        terrain::Terrain,
    };

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed3_bridge_is_visible_on_both_terrain_paths() -> crate::Result<()> {
        let data = crate::Archive::open(std::path::Path::new(&std::env::var("MOON_WD")?))?;
        let (_, land) = data.mission("!ds_edmission3")?;
        let terrain = Terrain::load(&data, &land)?;
        let p = Player(1);
        let mut w = World::new(land, 12);
        let mid = Pos { x: 22, y: 197 };
        w.spawn(p, mid)?;
        w.spawn(Player(0), Pos { x: 135, y: 97 })?;
        w.enable_fog()?;
        for y in 191..=202 {
            for x in 22..=23 {
                let tile = w.land().bridge(x, y).unwrap();
                assert_eq!(openings(&w, p, tile), [true, true, x == 23, x == 22]);
            }
        }

        let view = Camera::new(&w, p).view(&Canvas::new(1200, 740), &w);
        let origin = view.center(mid).map(|v| v - view.size * 0.5);
        for atlas in [None, Some(&terrain)] {
            for player in [p, Player(0)] {
                let mut c = Canvas::new(1200, 740);
                view.terrain(&mut c, &w, player, atlas);
                let mut expected = Canvas::new(1200, 740);
                let deck = if player == p {
                    0x49535c
                } else if atlas.is_some() {
                    fog::haze(c.placements.light.ground)
                } else {
                    UNSEEN
                };
                expected.rect(origin[0], origin[1], view.size, view.size, deck);
                let mut color = expected.vertices[0].color;
                if player == p {
                    for (ch, tint) in color[..3].iter_mut().zip(c.placements.light.ground) {
                        *ch *= tint;
                    }
                }
                let anchor = expected.vertices[0].pos;
                assert!(
                    c.vertices
                        .iter()
                        .any(|v| v.pos == anchor && v.color == color && v.uv == [-1.; 2])
                );
            }
        }
        Ok(())
    }
}
