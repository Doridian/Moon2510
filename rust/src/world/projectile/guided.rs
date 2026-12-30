//! Dedicated AA launchers reacquire their aircraft every tick. The
//! guidance calculation uses map units (256 per tile), never GPU floats.
use super::*;

pub(super) const SPEED: u32 = 40;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) struct Track {
    target: Option<UnitId>,
    position: [u16; 2],
    velocity: [i16; 2],
}

fn center(tile: Pos) -> [u16; 2] {
    [tile.x, tile.y].map(|n| n * 256 + 128)
}

fn velocity(from: [u16; 2], to: Pos) -> [i16; 2] {
    let goal = center(to);
    let delta = [0, 1].map(|i| i64::from(goal[i]) - i64::from(from[i]));
    let [x, y] = delta;
    // Keep eight fractional bits in the divisor. Rounding magnitudes
    // before restoring signs makes reflected flights identical.
    let distance = ((x * x + y * y) << 16).isqrt();
    let speed = i64::from(SPEED) << 8;
    if distance <= speed {
        return delta.map(|n| n as i16);
    }
    delta.map(|n| (n.signum() * ((n.abs() * speed + distance / 2) / distance)) as i16)
}

impl Track {
    pub(super) fn launch(from: Pos, aim: Pos, target: UnitId) -> Self {
        let position = center(from);
        Self {
            target: Some(target),
            position,
            velocity: velocity(position, aim),
        }
    }

    pub(super) fn advance(&mut self, w: &World) -> Option<()> {
        if let Some(plane) = self
            .target
            .and_then(|id| w.unit(id))
            .filter(|u| u.airborne())
        {
            self.velocity = velocity(self.position, plane.pos());
        } else {
            // Once the lock breaks, coast without acquiring a replacement.
            self.target = None;
        }
        for (p, v) in self.position.iter_mut().zip(self.velocity) {
            *p = p.checked_add_signed(v)?;
        }
        Some(())
    }

    fn previous(self) -> Option<[u16; 2]> {
        let mut pos = self.position;
        for (p, v) in pos.iter_mut().zip(self.velocity) {
            *p = p.checked_add_signed(v.checked_neg()?)?;
        }
        Some(pos)
    }

    pub(super) fn point(self, previous: bool) -> Option<ProjectilePoint> {
        let pos = if previous {
            self.previous()?
        } else {
            self.position
        };
        let [x, y] = pos;
        Some(ProjectilePoint {
            tile: Pos {
                x: x >> 8,
                y: y >> 8,
            },
            fraction: pos.map(|n| n << 8),
        })
    }

    pub(super) fn write(self, bytes: &mut Vec<u8>) {
        bytes.extend(self.target.map_or(0, UnitId::get).to_le_bytes());
        for n in self.position {
            bytes.extend(n.to_le_bytes());
        }
        for v in self.velocity {
            bytes.extend(v.to_le_bytes());
        }
    }

    pub(super) fn read(r: &mut snapshot::Reader<'_>) -> Result<Self, Error> {
        Ok(Self {
            target: UnitId::new(u32::from_le_bytes(r.take()?)),
            position: [u16::from_le_bytes(r.take()?), u16::from_le_bytes(r.take()?)],
            velocity: [i16::from_le_bytes(r.take()?), i16::from_le_bytes(r.take()?)],
        })
    }

    pub(super) fn valid(self, shot: Shot, world: &World) -> bool {
        // Movement completes before guidance. A live lock must agree
        // with the aircraft's final position, including at launch. The
        // aircraft may also have died later in this same firing phase.
        if let Some(id) = self.target {
            if id == shot.source || id.get() > world.last_id {
                return false;
            }
            if let Some(u) = world.unit(id) {
                let at = u.pos();
                if !u.airborne()
                    || !world.hostile(shot.owner, u.player())
                    || world.land().point(at.x, at.y).is_none()
                    || if shot.age == 0 {
                        at != shot.aim
                    } else {
                        !self
                            .previous()
                            .is_some_and(|p| velocity(p, at) == self.velocity)
                            || self.point(false).is_some_and(|p| p.tile == at)
                    }
                {
                    return false;
                }
            }
        }
        if shot.age == 0 {
            return self
                .target
                .is_some_and(|id| self == Self::launch(shot.from, shot.aim, id));
        }
        if shot.age == 1
            && self.target.is_none()
            && self.velocity != velocity(center(shot.from), shot.aim)
        {
            return false;
        }
        let [x, y] = self.velocity.map(i64::from);
        let speed = i64::from(SPEED);
        let norm = x * x + y * y;
        if !((speed - 1).pow(2)..=(speed + 1).pow(2)).contains(&norm)
            && !(norm == 0 && shot.from == shot.aim && self.target.is_none())
        {
            return false;
        }
        let start = center(shot.from);
        let [dx, dy] = [0, 1].map(|i| i64::from(self.position[i]) - i64::from(start[i]));
        let reach = |n: u16| ((speed + 1) * i64::from(n)).pow(2);
        dx * dx + dy * dy <= reach(shot.age)
            && (dx - x).pow(2) + (dy - y).pow(2) <= reach(shot.age - 1)
            && self
                .point(true)
                .is_some_and(|p| world.land().point(p.tile.x, p.tile.y).is_some())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn mirrored_flight_uses_the_same_speed_in_all_quadrants() {
        let from = center(Pos { x: 128, y: 128 });
        for (dx, dy) in [(0, 1), (1, 1), (1, 2), (3, 7), (99, 100), (127, 1)] {
            let [x, y] = velocity(
                from,
                Pos {
                    x: 128 + dx,
                    y: 128 + dy,
                },
            );
            assert_eq!(
                velocity(
                    from,
                    Pos {
                        x: 128 - dx,
                        y: 128 - dy
                    }
                ),
                [-x, -y]
            );
            assert_eq!(
                velocity(
                    from,
                    Pos {
                        x: 128 + dy,
                        y: 128 + dx
                    }
                ),
                [y, x]
            );
            assert!((39 * 39..=41 * 41).contains(&(x * x + y * y)));
        }
    }
}
