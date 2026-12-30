//! Surface obstruction for the intervening cells of a traced shot.
use super::{Pos, World};

// C++ Weapon::trace_shot adds 0x50 for kinds 3–5. Use that clearance
// at both ends for every traced weapon instead of local mesh heights.
const CLEARANCE: u64 = 0x50;

fn surface(w: &World, at: Pos) -> Option<u64> {
    let land = w.land();
    let p = land.point(at.x, at.y)?;
    let height = land
        .bridge(at.x, at.y)
        .map_or(p.height.max(p.water), |deck| deck.height);
    Some(u64::from(height))
}

pub(super) struct Ray {
    from: Pos,
    dx: u64,
    dy: u64,
    length_squared: u64,
    start_z: u64,
    end_z: u64,
}

impl Ray {
    pub(super) fn new(w: &World, from: Pos, end: Pos) -> Option<Self> {
        if !w.enforces_relief() || !w.land().screens_fire() || from == end {
            return None;
        }
        let dx = u64::from(from.x.abs_diff(end.x));
        let dy = u64::from(from.y.abs_diff(end.y));
        Some(Self {
            from,
            dx,
            dy,
            length_squared: dx * dx + dy * dy,
            start_z: surface(w, from)? + CLEARANCE,
            end_z: surface(w, end)? + CLEARANCE,
        })
    }

    /// Project a crossed cell's centre onto the line. The grid walk is
    /// monotone in both axes, so absolute deltas give the same dot product.
    /// Compare before division to keep the strict height test symmetric.
    pub(super) fn blocks(&self, w: &World, at: Pos) -> bool {
        let t = u64::from(self.from.x.abs_diff(at.x)) * self.dx
            + u64::from(self.from.y.abs_diff(at.y)) * self.dy;
        let d = self.length_squared;
        t > 0
            && t < d
            && surface(w, at).is_some_and(|z| z * d > self.start_z * (d - t) + self.end_z * t)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{land::Land, mission::Bridge};

    fn p(x: u16, y: u16) -> Pos {
        Pos { x, y }
    }

    // Loose v4 grids with explicit ground and water elevations.
    fn level(size: u16, samples: &[(Pos, u16, u16)]) -> Land {
        let width = usize::from(size);
        let area = width * width;
        let water = 32 + 5 * area + 4;
        let mut bytes = vec![0; water + 2 * area];
        for offset in [0, 4] {
            bytes[offset..offset + 2].copy_from_slice(&size.to_le_bytes());
        }
        for &(at, ground, liquid) in samples {
            let i = 2 * (usize::from(at.y) * width + usize::from(at.x));
            for (base, z) in [(32, ground), (water, liquid)] {
                bytes[base + i..base + i + 2].copy_from_slice(&z.to_le_bytes());
            }
        }
        Land::parse(&bytes, None).unwrap()
    }

    fn check(land: Land, a: Pos, b: Pos, at: Pos, blocked: bool) {
        let w = World::new(land, 12);
        for (from, end) in [(a, b), (b, a)] {
            let ray = Ray::new(&w, from, end).unwrap();
            assert_eq!(ray.blocks(&w, at), blocked, "{from:?} to {end:?}");
        }
    }

    #[test]
    fn touching_the_line_is_clear_even_between_unequal_elevations() {
        let (a, b, mid) = (p(2, 6), p(10, 6), p(6, 6));
        for (end, limit) in [(0x800, 0x850), (0x900, 0x8d0)] {
            for z in [limit, limit + 1] {
                let land = level(16, &[(a, 0x800, 0), (b, end, 0), (mid, z, 0)]);
                check(land, a, b, mid, z > limit);
            }
        }
    }

    #[test]
    fn off_axis_projection_retains_fractional_height_in_both_directions() {
        let (a, b, at) = (p(2, 3), p(10, 7), p(3, 3));
        // Projection is 8/80 of the way, giving a height of 582.5.
        for z in [582, 583] {
            let land = level(16, &[(a, 500, 0), (b, 525, 0), (at, z, 0)]);
            check(land, a, b, at, z == 583);
        }
    }

    #[test]
    fn a_single_low_ridge_or_water_surface_can_screen_fire_without_cliffs() {
        let (a, b, mid) = (p(2, 6), p(10, 6), p(6, 6));
        check(level(16, &[(mid, 80, 0)]), a, b, mid, false);
        for (ground, water) in [(81, 0), (0, 81)] {
            let land = level(16, &[(mid, ground, water)]);
            assert!(!land.has_relief());
            check(land, a, b, mid, true);
        }
    }

    #[test]
    fn water_and_decks_set_both_aim_and_obstruction_height() {
        let (a, b, mid) = (p(2, 6), p(10, 6), p(6, 6));
        let land = level(16, &[(a, 0, 0x800), (b, 0x800, 0), (mid, 0, 0x851)]);
        check(land.clone(), a, b, mid, true);
        let deck = |at: Pos, height| Bridge {
            entry: "span".into(),
            x: at.x,
            y: at.y,
            facing: 0,
            height,
            kind: 255,
        };
        check(
            level(16, &[]).with_bridges(&[deck(mid, 81)]),
            a,
            b,
            mid,
            true,
        );
        check(
            land.clone().with_bridges(&[deck(mid, 0x850)]),
            a,
            b,
            mid,
            false,
        );
        check(
            land.clone().with_bridges(&[deck(a, 0x802)]),
            a,
            b,
            mid,
            false,
        );
        check(
            land.with_bridges(&[deck(a, 0x802), deck(mid, 0x852)]),
            a,
            b,
            mid,
            true,
        );
    }

    #[test]
    fn longest_diagonal_and_highest_surface_keep_the_extra_clearance() {
        let (a, b) = (p(0, 0), p(255, 255));
        let land = level(
            256,
            &[(a, 0x1fff, 0), (p(2, 2), 0x1fff, 0), (p(3, 3), 0x1fff, 0)],
        );
        check(land.clone(), a, b, p(2, 2), false);
        check(land, a, b, p(3, 3), true);
    }

    #[test]
    fn only_distinct_in_bounds_endpoints_on_enforced_relief_get_a_ray() {
        let (a, b) = (p(2, 6), p(10, 6));
        for land in [Land::arena(), Land::basin(), level(16, &[])] {
            assert!(Ray::new(&World::new(land, 12), a, b).is_none());
        }
        let land = level(16, &[(p(6, 6), 180, 0)]);
        assert!(Ray::new(&World::for_script(land.clone(), 12), a, b).is_none());
        let w = World::new(land, 12);
        assert!(Ray::new(&w, a, a).is_none());
        assert!(Ray::new(&w, a, p(16, 6)).is_none());
        assert!(Ray::new(&w, p(u16::MAX, 6), b).is_none());
        let ray = Ray::new(&w, a, b).unwrap();
        for at in [a, b, p(u16::MAX, u16::MAX)] {
            assert!(!ray.blocks(&w, at));
        }
    }
}
