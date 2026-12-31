use super::{Effect, FireObstruction, Layer, Player, Pos, Unit, UnitId, World};

mod terrain;

pub(super) enum Contact<'a> {
    Unit(&'a Unit, Pos),
    Terrain(Pos),
}

/// Cells crossed between two centres, excluding the source and target.
/// A line through a corner enters the diagonal cell directly.
pub(super) fn cells(from: Pos, to: Pos) -> impl Iterator<Item = Pos> {
    let dx = i32::from(from.x.abs_diff(to.x));
    let dy = i32::from(from.y.abs_diff(to.y));
    let mut at = from;
    // After i columns and j rows, compare the next boundary times
    // (2i + 1) / (2dx) and (2j + 1) / (2dy) by their cross difference.
    // Updating just the difference keeps it within [-2dx, 2dy] even for
    // full-width u16 coordinates. Zero-length axes never need division.
    let mut difference = dy - dx;
    std::iter::from_fn(move || {
        if at == to {
            return None;
        }
        let crossing = difference;
        if crossing <= 0 {
            at.x = if at.x < to.x { at.x + 1 } else { at.x - 1 };
            difference += 2 * dy;
        }
        if crossing >= 0 {
            at.y = if at.y < to.y { at.y + 1 } else { at.y - 1 };
            difference -= 2 * dx;
        }
        (at != to).then_some(at)
    })
}

impl World {
    /// Whether a friendly currently blocks an explicit attack from this
    /// position. Require sight of every intervening cell before checking
    /// occupants, so the hint cannot disclose a hidden intercept.
    pub fn friendly_cover(&self, viewer: Player, shooter: UnitId, target: UnitId) -> Option<Pos> {
        match self.fire_obstruction(viewer, shooter, target)? {
            FireObstruction::Friendly(at) => Some(at),
            FireObstruction::Terrain(_) => None,
        }
    }

    /// Visible reason a surface gun cannot open fire from its current tile.
    pub fn fire_obstruction(
        &self,
        viewer: Player,
        shooter: UnitId,
        target: UnitId,
    ) -> Option<FireObstruction> {
        let unit = self.unit(shooter)?;
        let enemy = self.unit(target)?;
        if unit.player != viewer
            || !self.hostile(viewer, enemy.player)
            || !unit.can_attack(enemy)
            || !unit.reaches_target_from(unit.pos, enemy)
        {
            return None;
        }
        self.visible_cover(unit, enemy)
    }

    // Automatic acquisition uses the same information as the owner's
    // warning. A gap in current sight leaves the shot undecided.
    pub(super) fn visible_cover(&self, unit: &Unit, enemy: &Unit) -> Option<FireObstruction> {
        let viewer = unit.player;
        if !self.traces_surface(unit, enemy) || !enemy.tiles().all(|at| self.visible(viewer, at)) {
            return None;
        }
        let from = unit.closest_tile(enemy.pos);
        let end = enemy.closest_tile(from);
        if !self.visible_lane(viewer, from, end) {
            return None;
        }
        match self.first_contact(unit, from, end)? {
            Contact::Unit(hit, at) => {
                (!self.hostile(viewer, hit.player)).then_some(FireObstruction::Friendly(at))
            }
            Contact::Terrain(at) => Some(FireObstruction::Terrain(at)),
        }
    }

    pub(super) fn visible_lane(&self, viewer: Player, from: Pos, end: Pos) -> bool {
        self.visible(viewer, from)
            && self.visible(viewer, end)
            && cells(from, end).all(|at| self.visible(viewer, at))
    }

    pub(super) fn traces_surface(&self, shooter: &Unit, target: &Unit) -> bool {
        (self.generic_skirmish() || self.builder_skirmish())
            && shooter.layer == Layer::Surface
            && target.layer == Layer::Surface
            && !shooter.airborne()
            && !target.airborne()
            && shooter
                .combat
                .weapon
                .is_some_and(|w| matches!(w.effect, Effect::Traced | Effect::Beam(_)))
    }

    pub(super) fn first_contact(&self, shooter: &Unit, from: Pos, end: Pos) -> Option<Contact<'_>> {
        self.contact_if(shooter, from, end, |_| true)
    }

    pub(super) fn contact_if(
        &self,
        shooter: &Unit,
        from: Pos,
        end: Pos,
        blocks: impl Fn(&Unit) -> bool,
    ) -> Option<Contact<'_>> {
        let ray = terrain::Ray::new(self, from, end);
        cells(from, end).find_map(|at| {
            if let Some(hit) = self.unit_at_on(shooter.layer, at)
                && hit.id != shooter.id
                && blocks(hit)
            {
                return Some(Contact::Unit(hit, at));
            }
            ray.as_ref()
                .is_some_and(|r| r.blocks(self, at))
                .then_some(Contact::Terrain(at))
        })
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn p(x: u16, y: u16) -> Pos {
        Pos { x, y }
    }

    fn check(a: Pos, b: Pos, expected: &[Pos]) {
        assert_eq!(cells(a, b).collect::<Vec<_>>(), expected);
        assert!(cells(b, a).eq(expected.iter().rev().copied()));
    }

    #[test]
    fn endpoints_never_screen_the_line() {
        check(p(0, 0), p(0, 0), &[]);
        check(p(0, 1), p(0, 0), &[]);
        check(p(1, 0), p(0, 1), &[]);
        check(p(0, 0), p(3, 0), &[p(1, 0), p(2, 0)]);
        check(p(2, 3), p(2, 0), &[p(2, 2), p(2, 1)]);
    }

    #[test]
    fn visits_narrow_crossings_but_skips_corner_only_contacts() {
        check(p(0, 0), p(3, 3), &[p(1, 1), p(2, 2)]);
        check(p(0, 0), p(3, 1), &[p(1, 0), p(2, 1)]);
        check(
            p(0, 0),
            p(4, 2),
            &[p(1, 0), p(1, 1), p(2, 1), p(3, 1), p(3, 2)],
        );
    }

    #[test]
    fn the_same_corner_tie_and_slopes_work_in_every_octant() {
        for swap in [false, true] {
            for sx in [-1, 1] {
                for sy in [-1, 1] {
                    let point = |x: i16, y: i16| {
                        let (x, y) = if swap { (y, x) } else { (x, y) };
                        p((5 + sx * x) as u16, (5 + sy * y) as u16)
                    };
                    let expected = [(1, 0), (1, 1), (2, 1), (3, 2), (4, 2), (4, 3)];
                    check(
                        point(0, 0),
                        point(5, 3),
                        &expected.map(|(x, y)| point(x, y)),
                    );
                }
            }
        }
    }

    #[test]
    fn nearly_diagonal_extreme_coordinates_do_not_overflow() {
        let high = u16::MAX;
        // Adjacent even and odd lengths have no common corner crossings.
        let line = cells(p(0, high - 1), p(high, 0));
        assert_eq!(line.count(), 2 * usize::from(high) - 2);
    }
}
