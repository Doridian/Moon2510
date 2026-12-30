use super::Land;

impl Land {
    /// Painted rough ground for dry surface movement. This does not change
    /// passability or apply groundtiles.cpp's slope and cliff-neighbour rules.
    pub(crate) fn rough_ground(&self, x: u16, y: u16) -> bool {
        if !(self.border..self.width - self.border).contains(&x)
            || !(self.border..self.height - self.border).contains(&y)
            || self.bridge(x, y).is_some()
        {
            return false;
        }
        // The anchor is in a grid of at most 256 × 256 points. A borderless
        // map can still have a playable anchor without four corners.
        let mut counts = [0u8; 8];
        for (cx, cy) in [(x, y), (x + 1, y), (x + 1, y + 1), (x, y + 1)] {
            let Some(point) = self.point(cx, cy) else {
                return false;
            };
            if point.water > point.height {
                return false;
            }
            // src/editor.h kind_at excludes texture and orientation flags.
            counts[usize::from(point.terrain & 7)] += 1;
        }

        // src/editorland.cpp corners_kind: the first pass keeps the lowest
        // kind on ties. Exactly two matches trigger a second pass, even in
        // a 2+1+1 split, this time preferring the higher tied alternative.
        let mut most = 0;
        for i in 1..counts.len() {
            if counts[i] > counts[most] {
                most = i;
            }
        }
        if counts[most] == 2 {
            let mut other = 0;
            for i in 1..counts.len() {
                if i != most && counts[i] >= counts[other] {
                    other = i;
                }
            }
            most = if most.min(other) > 2 {
                most.max(other)
            } else {
                most.min(other)
            };
        }
        matches!(most, 5 | 6)
    }
}

#[cfg(test)]
mod tests {
    use super::Land;
    use crate::mission::Bridge;

    #[test]
    fn roughness_uses_all_four_low_kinds_with_native_ties() {
        let mut land = Land::flat(32, 16).unwrap();
        for (kinds, expected) in [
            ([1; 4], false),
            ([3; 4], false),
            ([5; 4], true),
            ([6; 4], true),
            ([7; 4], false),
            ([5, 6, 7, 3], false),
            ([6, 2, 6, 6], true),
            ([5, 5, 2, 2], false),
            ([3, 6, 3, 6], true),
            ([7, 5, 7, 5], false),
            ([5, 5, 1, 3], true),
            ([5, 5, 1, 2], false),
            ([6, 6, 5, 7], false),
        ] {
            for (i, kind) in [0, 1, 33, 32].into_iter().zip(kinds) {
                land.points[i].terrain = kind | 0xf8;
            }
            assert_eq!(land.rough_ground(0, 0), expected, "{kinds:?}");
        }
    }

    #[test]
    fn only_complete_dry_cells_outside_bridge_decks_pay_rough_time() {
        let mut land = Land::flat(32, 16).unwrap().with_bridges(&[Bridge {
            entry: "span".into(),
            x: 4,
            y: 5,
            facing: 0,
            height: 0xa00,
            kind: 0,
        }]);
        for point in &mut land.points {
            point.terrain = 5;
            point.water = point.height;
        }
        assert!(land.rough_ground(3, 5));
        assert!(!land.rough_ground(4, 5));
        assert!(land.rough_ground(30, 14));
        for (x, y) in [(31, 14), (30, 15), (u16::MAX, 0), (0, u16::MAX)] {
            assert!(!land.rough_ground(x, y));
        }
        land.points[33].water += 1;
        assert!(!land.rough_ground(0, 0));
        assert!(!land.rough_ground(1, 1));
        land.border = 2;
        assert!(!land.rough_ground(1, 2));
        assert!(land.rough_ground(2, 2));
    }
}
