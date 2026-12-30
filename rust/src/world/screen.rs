use super::Pos;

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
