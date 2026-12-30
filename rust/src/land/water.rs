use super::Land;

/// Ground types 8 and 9/10 select the two water traversal times in PAR.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(crate) enum WaterDepth {
    Shallow,
    Deep,
}

impl Land {
    /// Complete cells with one to three submerged corners are shoreline.
    pub(crate) fn wet_corners(&self, x: u16, y: u16) -> Option<u8> {
        if x >= self.width - 1 || y >= self.height - 1 {
            return None;
        }
        let mut wet = 0;
        for (x, y) in [(x, y), (x + 1, y), (x, y + 1), (x + 1, y + 1)] {
            let p = self.point(x, y)?;
            wet += u8::from(p.water > p.height);
        }
        Some(wet)
    }

    /// Classify surface cells for amphibious travel. The caller checks
    /// the vehicle's speed for the returned depth.
    pub(crate) fn water_depth(&self, x: u16, y: u16) -> Option<WaterDepth> {
        // Keep dry anchors on the existing land path. Wet shore anchors use
        // the shallow time, equal to the shore time for LC hovercraft.
        self.classify_water(x, y, Some(WaterDepth::Shallow))
    }

    /// Boats can stand only on water kinds 8, 9 and 10. Mixed cells count
    /// as shore (kind 6), even when three corners are deeply submerged.
    pub(crate) fn ship_depth(&self, x: u16, y: u16) -> Option<WaterDepth> {
        self.classify_water(x, y, None)
    }

    fn classify_water(&self, x: u16, y: u16, shore: Option<WaterDepth>) -> Option<WaterDepth> {
        if self.is_lava()
            || !(self.border..self.width - self.border).contains(&x)
            || !(self.border..self.height - self.border).contains(&y)
        {
            return None;
        }
        let anchor = self.point(x, y)?;
        if anchor.height >= anchor.water || self.bridge(x, y).is_some() {
            return None;
        }

        // The valid anchor is within a grid of at most 256 × 256 points.
        let corners = [
            anchor,
            self.point(x + 1, y)?,
            self.point(x, y + 1)?,
            self.point(x + 1, y + 1)?,
        ];
        // groundtiles.cpp takes the deepest corner of a fully wet tile.
        let depths = corners.map(|p| p.water.saturating_sub(p.height));
        const DEEP_WATER_DEPTH: u16 = 256;
        if depths.contains(&0) {
            shore
        } else if depths.iter().any(|&d| d >= DEEP_WATER_DEPTH) {
            Some(WaterDepth::Deep)
        } else {
            Some(WaterDepth::Shallow)
        }
    }
}

#[cfg(test)]
mod tests {
    use super::{Land, WaterDepth::*};
    use crate::mission::Bridge;

    fn submerged(depth: u16) -> Land {
        let mut land = Land::flat(32, 16).unwrap();
        for point in &mut land.points {
            point.water = point.height + depth;
        }
        land
    }

    #[test]
    fn lava_blocks_water_travel_and_binds_saves_to_the_mission() {
        use crate::{
            session::{Session, terrain_id},
            world::{Player, Pos, World},
        };
        let water = Land::arena();
        let lava = water.clone().with_lava(true);
        assert!(!water.is_lava());
        assert!(lava.is_lava());
        assert_eq!(water.points(), lava.points());
        assert_ne!(terrain_id(&water), terrain_id(&lava));
        for y in 0..lava.height() {
            for x in 0..lava.width() {
                assert_eq!(lava.water_depth(x, y), None);
                assert_eq!(lava.ship_depth(x, y), None);
            }
        }
        assert!(water.water_depth(10, 3).is_some());
        let mut world = World::new(water.clone(), 0);
        world.spawn(Player(0), Pos { x: 1, y: 1 }).unwrap();
        world.spawn(Player(1), Pos { x: 30, y: 14 }).unwrap();
        let save = Session::new(world, 2).unwrap().save();
        assert!(Session::restore(lava, &save).is_err());
        assert!(Session::restore(water, &save).is_ok());
    }

    #[test]
    fn deepest_corner_determines_fully_submerged_depth() {
        for offset in [0, 1, 32, 33] {
            let mut land = submerged(255);
            assert_eq!(land.water_depth(20, 3), Some(Shallow));
            assert_eq!(land.ship_depth(20, 3), Some(Shallow));
            land.points[3 * 32 + 20 + offset].height -= 1;
            assert_eq!(land.water_depth(20, 3), Some(Deep));
            assert_eq!(land.ship_depth(20, 3), Some(Deep));
        }
    }

    #[test]
    fn shore_keeps_dry_anchors_and_allows_hovercraft_to_cross_wet_anchors() {
        let mut land = submerged(300);
        let corner = &mut land.points[33];
        corner.water = corner.height;
        assert_eq!(land.water_depth(1, 1), None);
        assert_eq!(land.ship_depth(1, 1), None);
        for (x, y) in [(0, 0), (0, 1), (1, 0)] {
            assert_eq!(land.water_depth(x, y), Some(Shallow));
            assert_eq!(land.ship_depth(x, y), None);
        }
        assert_eq!(land.water_depth(2, 1), Some(Deep));
    }

    #[test]
    fn only_the_bridge_cell_uses_land_travel() {
        let land = submerged(300).with_bridges(&[Bridge {
            entry: "span".into(),
            x: 4,
            y: 5,
            facing: 0,
            height: 0xa00,
            kind: 0,
        }]);
        assert_eq!(land.water_depth(4, 5), None);
        assert_eq!(land.water_depth(3, 5), Some(Deep));
        assert_eq!(land.ship_depth(4, 5), None);
        assert_eq!(land.ship_depth(3, 5), Some(Deep));
    }

    #[test]
    fn borders_and_incomplete_cells_are_excluded() {
        let mut land = submerged(1);
        assert_eq!(land.water_depth(30, 14), Some(Shallow));
        for (x, y) in [(31, 14), (30, 15), (u16::MAX, 0), (0, u16::MAX)] {
            assert_eq!(land.water_depth(x, y), None);
            assert_eq!(land.ship_depth(x, y), None);
        }
        land.border = 2;
        for (x, y) in [(1, 2), (2, 1), (30, 13), (29, 14)] {
            assert_eq!(land.water_depth(x, y), None);
            assert_eq!(land.ship_depth(x, y), None);
        }
        assert_eq!(land.water_depth(2, 2), Some(Shallow));
        assert_eq!(land.water_depth(29, 13), Some(Shallow));
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_mission_water_excludes_ground_bridges_and_lava() -> std::io::Result<()> {
        use crate::archive::Archive;
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        for name in data.missions() {
            let (mission, land) = data.mission(name)?;
            assert_eq!(land.is_lava(), mission.is_lava());
            let b = land.border();
            let (mut ground, mut shallow, mut deep) = (0, 0, 0);
            for y in b..land.height() - b {
                for x in b..land.width() - b {
                    // A dry cliff blocks ground vehicles without becoming water.
                    let anchor = land.point(x, y).unwrap();
                    let dry = anchor.height >= anchor.water || land.bridge(x, y).is_some();
                    let depth = land.water_depth(x, y);
                    let complete = x + 1 < land.width() && y + 1 < land.height();
                    assert_eq!(
                        depth.is_some(),
                        !dry && complete && !mission.is_lava(),
                        "{name} ({x}, {y})"
                    );
                    let sea = depth.filter(|_| {
                        [(x + 1, y), (x, y + 1), (x + 1, y + 1)]
                            .into_iter()
                            .all(|(a, b)| land.point(a, b).is_some_and(|p| p.water > p.height))
                    });
                    assert_eq!(land.ship_depth(x, y), sea, "{name} ({x}, {y})");
                    match depth {
                        Some(Shallow) => shallow += 1,
                        Some(Deep) => deep += 1,
                        None if dry => ground += 1,
                        None => (),
                    }
                }
            }
            println!("{name} {ground} {shallow} {deep} lava={}", land.is_lava());
        }
        Ok(())
    }
}
