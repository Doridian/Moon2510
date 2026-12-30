//! Dry slopes and cliffs on imported levels. The synthetic arenas use hand-authored
//! routes, where the relief and painted kinds are decorative.
use super::{Land, Point};

// src/groundtiles.cpp set_passable and src/editorland.cpp corners_kind.
// Restrict this pass to complete dry cells. Mixed shore, depth and lava
// retain their existing movement rules.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub(super) enum Grade {
    Flat,
    Slope,
    Cliff,
}

pub(super) fn classify(width: u16, points: &[Point]) -> Vec<Grade> {
    const MAX_FLAT_RISE: u16 = 93;
    const MAX_RISE: u16 = 179;
    let stride = usize::from(width);
    let mut grades = vec![Grade::Flat; points.len()];
    for (i, cell) in points.windows(stride + 2).enumerate() {
        if (i + 1).is_multiple_of(stride) {
            continue;
        }
        let corners = [cell[0], cell[1], cell[stride], cell[stride + 1]];
        if corners.iter().any(|p| p.height < p.water) {
            continue;
        }
        let h = corners.map(|p| p.height);
        let low = h[0].min(h[1]).min(h[2]).min(h[3]);
        let high = h[0].max(h[1]).max(h[2]).max(h[3]);
        let rise = high - low;
        grades[i] = if rise > MAX_RISE || corners.iter().all(|p| p.terrain & 7 == 1) {
            Grade::Cliff
        } else if rise > MAX_FLAT_RISE {
            Grade::Slope
        } else {
            Grade::Flat
        };
    }
    if grades.iter().any(|&g| g != Grade::Flat) {
        grades
    } else {
        Vec::new()
    }
}

impl Land {
    // Presence is hashed alongside the raw points. An imported copy of an
    // arena with the same elevations may have a different movement costs or collisions.
    pub(crate) fn has_relief(&self) -> bool {
        !self.grades.is_empty()
    }

    fn grade(&self, x: u16, y: u16) -> Grade {
        self.grades
            .get(usize::from(y) * usize::from(self.width) + usize::from(x))
            .copied()
            .unwrap_or(Grade::Flat)
    }

    pub(crate) fn cliff(&self, x: u16, y: u16) -> bool {
        self.grade(x, y) == Grade::Cliff
    }

    pub(crate) fn slope(&self, x: u16, y: u16) -> bool {
        self.grade(x, y) == Grade::Slope && self.bridge(x, y).is_none()
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{
        mission::Bridge,
        session::terrain_id,
        world::{Player, Pos, World},
    };

    #[test]
    fn cliffs_bind_terrain_but_deck_and_script_exceptions_survive_restore() {
        let mut generated = Land::flat(16, 16).unwrap();
        generated.points[8 * 16 + 8].height += 180;
        let mut land = generated.clone();
        land.grades = classify(land.width, &land.points);
        let at = Pos { x: 7, y: 7 };
        assert_ne!(terrain_id(&generated), terrain_id(&land));

        let mut placed = World::for_script(land.clone(), 12);
        placed.spawn(Player(0), at).unwrap();
        let save = placed.snapshot();
        let loaded = World::restore(land.clone(), &save).unwrap();
        assert_eq!(loaded.snapshot(), save);
        assert!(loaded.standable(at));
        assert!(!loaded.known_cliff(Player(0), at));
        assert!(crate::session::Session::new(loaded, 2).is_err());

        // A normal skirmish snapshot must satisfy placement again after
        // the decoder learns which scenario owns the units.
        let mut regular = World::new(generated, 12);
        regular.spawn(Player(0), at).unwrap();
        assert!(World::restore(land.clone(), &regular.snapshot()).is_err());

        let deck = Bridge {
            entry: "test".into(),
            x: at.x,
            y: at.y,
            facing: 0,
            height: 0xa00,
            kind: 255,
        };
        let bridged = land.with_bridges(&[deck]);
        let loaded = World::restore(bridged, &regular.snapshot()).unwrap();
        assert!(loaded.standable(at));
        assert!(!loaded.standable(Pos { x: 8, y: 7 }));
        assert!(!loaded.known_cliff(Player(0), at));
        assert!(loaded.known_cliff(Player(0), Pos { x: 8, y: 7 }));
    }
}
