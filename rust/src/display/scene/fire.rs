//! A blocked attack keeps its target reticle. Put the warning at the
//! obstruction and count affected shooters independently of shared tiles.
use super::{BLOCKED_ORDER, BTreeSet, Canvas, GOLD, INK, Pos, UnitId, View};
use moon2510::world::FireObstruction::{self, Friendly, Terrain};

#[derive(Default)]
pub(super) struct Warnings {
    shots: Vec<(UnitId, FireObstruction)>,
}

impl Warnings {
    pub(super) fn add(&mut self, unit: UnitId, obstruction: FireObstruction) {
        self.shots.push((unit, obstruction));
    }

    // Pending orders stay on the board after deselection. The status line
    // describes only the current selection, including partially blocked groups.
    pub(super) fn status(&self, selected: &BTreeSet<UnitId>) -> Option<String> {
        let mut allies = 0;
        let mut terrain = 0;
        for &(unit, obstruction) in &self.shots {
            if selected.contains(&unit) {
                match obstruction {
                    Friendly(_) => allies += 1,
                    Terrain(_) => terrain += 1,
                }
            }
        }
        Some(match (allies, terrain) {
            (0, 0) => return None,
            (1, 0) if selected.len() == 1 => "ALLY BLOCKS FIRE".into(),
            (0, 1) if selected.len() == 1 => "TERRAIN BLOCKS FIRE".into(),
            (_, 0) => format!("FIRE BLOCKED BY ALLY  {allies}"),
            (0, _) => format!("FIRE BLOCKED BY TERRAIN  {terrain}"),
            _ => format!("FIRE BLOCKED   ALLY {allies}   TERRAIN {terrain}"),
        })
    }

    pub(super) fn draw(&self, view: &View, c: &mut Canvas) {
        let mut marked = BTreeSet::new();
        for &(_, obstruction) in &self.shots {
            let (Friendly(tile) | Terrain(tile)) = obstruction;
            if !marked.insert(tile) || !view.on_board(c, view.center(tile)) {
                continue;
            }
            match obstruction {
                Friendly(_) => view.warning_cross(c, tile, GOLD),
                Terrain(_) => ridge(view, c, tile),
            }
        }
    }
}

// The ridge outline and the ally cross remain distinct without color.
fn ridge(view: &View, c: &mut Canvas, tile: Pos) {
    let [x, y] = view.center(tile);
    let r = (view.size * 0.32).clamp(4.5, 12.);
    let top = [x, y - r];
    let left = [x - r, y + r * 0.7];
    let right = [x + r, y + r * 0.7];
    for (width, color) in [(4., INK), (2., BLOCKED_ORDER)] {
        c.line(left, top, width, color);
        c.line(top, right, width, color);
        c.line(right, left, width, color);
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::scene::Camera;
    use moon2510::{
        land::Land,
        world::{Player, World},
    };

    #[test]
    fn mixed_group_counts_shooters_but_marks_each_obstruction_once() -> crate::Result<()> {
        let w = World::new(Land::flat(16, 16)?, 12);
        let mut c = Canvas::new(800, 500);
        let view = Camera::new(&w, Player(0)).view(&c, &w);
        let [a, b, d, clear] = [1, 2, 3, 4].map(|id| UnitId::new(id).unwrap());
        let peak = Pos { x: 4, y: 6 };
        let guard = Pos { x: 8, y: 4 };
        let mut warnings = Warnings::default();
        warnings.add(a, Terrain(peak));
        warnings.add(b, Friendly(guard));
        warnings.add(d, Terrain(peak));
        assert_eq!(warnings.status(&[clear].into()), None);
        assert_eq!(
            warnings.status(&[a].into()).as_deref(),
            Some("TERRAIN BLOCKS FIRE")
        );
        assert_eq!(
            warnings.status(&[b].into()).as_deref(),
            Some("ALLY BLOCKS FIRE")
        );
        assert_eq!(
            warnings.status(&[b, clear].into()).as_deref(),
            Some("FIRE BLOCKED BY ALLY  1")
        );
        assert_eq!(
            warnings.status(&[a, b, d, clear].into()).as_deref(),
            Some("FIRE BLOCKED   ALLY 1   TERRAIN 2")
        );
        warnings.draw(&view, &mut c);
        // Three outlined edges and two outlined cross strokes.
        assert_eq!(c.vertices.len(), (3 + 2) * 2 * 6);
        for (vertices, tile, rgb) in [
            (&c.vertices[18..36], peak, [255., 121., 100.]),
            (&c.vertices[48..], guard, [255., 204., 89.]),
        ] {
            let [x, y] = view.center(tile);
            for vertex in vertices {
                assert_eq!(vertex.color[..3], rgb.map(|v| v / 255.));
                assert!(((1. + vertex.pos[0]) * c.w * 0.5 - x).abs() < 14.);
                assert!(((1. - vertex.pos[1]) * c.h * 0.5 - y).abs() < 14.);
            }
        }
        Ok(())
    }
}
