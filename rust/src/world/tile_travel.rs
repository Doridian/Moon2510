//! Inspect static movement costs without revealing occupancy or hidden terrain.
use super::{Layer, Player, Pos, UnitId, World, travel::diagonal};
use crate::land::WaterDepth;

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum TileTerrain {
    Ground,
    Rough,
    Slope,
    Cliff,
    Bridge,
    Shore,
    Shallow,
    Deep,
    Lava,
}

impl TileTerrain {
    pub fn label(self) -> &'static str {
        match self {
            Self::Ground => "GROUND",
            Self::Rough => "ROUGH",
            Self::Slope => "SLOPE",
            Self::Cliff => "CLIFF",
            Self::Bridge => "BRIDGE",
            Self::Shore => "SHORE",
            Self::Shallow => "SHALLOW",
            Self::Deep => "DEEP",
            Self::Lava => "LAVA",
        }
    }
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct TileTravel {
    pub terrain: TileTerrain,
    /// Straight and diagonal ticks to leave this cell. None if the hull
    /// cannot stand here, regardless of traffic or orders.
    pub ticks: Option<[u16; 2]>,
}

impl World {
    /// Whether all four points that determine the surface cell are known.
    /// Borderless maps can have a valid anchor without four points.
    pub fn explored_corners(&self, viewer: Player, Pos { x, y }: Pos) -> bool {
        if x >= self.land.width() - 1 || y >= self.land.height() - 1 {
            return false;
        }
        [(x, y), (x + 1, y), (x, y + 1), (x + 1, y + 1)]
            .into_iter()
            .all(|(x, y)| self.explored(viewer, Pos { x, y }))
    }

    /// Dry barriers known to the viewer. A deck can span a steep cell.
    pub fn known_cliff(&self, viewer: Player, at: Pos) -> bool {
        let b = self.land.border();
        (b..self.land.width() - b).contains(&at.x)
            && (b..self.land.height() - b).contains(&at.y)
            && self.enforces_relief()
            && self.land.cliff(at.x, at.y)
            && !self.standable(at)
            && self.explored_corners(viewer, at)
    }

    /// Terrain the viewer already explored, for one of their surface units.
    pub fn known_travel(&self, viewer: Player, unit: UnitId, at: Pos) -> Option<TileTravel> {
        let u = self.unit(unit)?;
        let Pos { x, y } = at;
        let b = self.land.border();
        if u.player != viewer
            || u.layer != Layer::Surface
            || u.is_aircraft()
            || u.building().is_some()
            || !(self.generic_skirmish() || self.builder_skirmish())
            || !(b..self.land.width() - b).contains(&x)
            || !(b..self.land.height() - b).contains(&y)
            || !self.explored_corners(viewer, at)
        {
            return None;
        }
        let wet = self.land.wet_corners(x, y)?;
        let terrain = if self.land.bridge(x, y).is_some() {
            TileTerrain::Bridge
        } else if wet == 4 {
            match self.land.water_depth(x, y) {
                Some(WaterDepth::Shallow) => TileTerrain::Shallow,
                Some(WaterDepth::Deep) => TileTerrain::Deep,
                None => TileTerrain::Lava,
            }
        } else if wet > 0 {
            TileTerrain::Shore
        } else if !self.standable(at) {
            TileTerrain::Cliff
        } else if self.enforces_relief() && self.land.slope(x, y) {
            TileTerrain::Slope
        } else if self.enforces_relief() && self.land.rough_ground(x, y) {
            TileTerrain::Rough
        } else {
            TileTerrain::Ground
        };
        let ticks = self.can_stand(u, at).then(|| {
            let straight = self.step_ticks_at(u, at);
            [straight, diagonal(straight)]
        });
        Some(TileTravel { terrain, ticks })
    }
}
