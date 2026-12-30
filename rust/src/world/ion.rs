//! Straight ion shots. Capture the launch geometry once, then test the
//! occupied cell after movement on each subsequent simulation tick.
use super::*;

#[cfg(test)]
mod tests;

#[derive(Clone, Copy, Debug)]
pub(super) struct Shot {
    source: UnitId,
    owner: Player,
    layer: Layer,
    from: Pos,
    aim: Pos,
    range: WeaponRange,
    damage: u16,
    speed: IonSpeed,
    age: u16,
}

const HALF_TILE: u32 = 128;

impl Shot {
    pub(super) fn launch(unit: &Unit, from: Pos, aim: Pos, gun: Weapon) -> Self {
        Self {
            source: unit.id,
            owner: unit.player,
            layer: unit.layer,
            from,
            aim,
            range: gun.range,
            damage: gun.damage,
            speed: match gun.effect {
                Effect::Ion(speed) => speed,
                _ => unreachable!("ion gun"),
            },
            age: 0,
        }
    }

    fn lifetime(self) -> u32 {
        let distance = u32::from(self.range.half_tiles()) * HALF_TILE;
        (distance + distance / 3) / self.speed.units()
    }

    // Shot::begin_straight uses the truncated time to the aim point to
    // calculate velocity. Keep signed fractional coordinates past that
    // point so a miss can strike another hull before the shot expires.
    fn at(self, age: u16) -> Option<Pos> {
        let distance = WeaponRange::half_distance(self.from, self.aim) * HALF_TILE;
        let steps = i64::from((distance / self.speed.units()).max(1));
        let axis = |start: u16, goal: u16| {
            let origin = i64::from(start) << 16;
            let velocity = ((i64::from(goal) << 16) - origin) / steps;
            let here = origin + (1 << 15) + i64::from(age) * velocity;
            u16::try_from(here >> 16).ok()
        };
        Some(Pos {
            x: axis(self.from.x, self.aim.x)?,
            y: axis(self.from.y, self.aim.y)?,
        })
    }

    fn valid(self, w: &World) -> bool {
        let on_map = |p: Pos| w.land().point(p.x, p.y).is_some();
        let Some(launch) = w.tick.checked_sub(u64::from(self.age)) else {
            return false;
        };
        if launch == 0
            || w.lc9_is_ion(self.source)
            || self.source.get() > w.last_id
            || self.damage == 0
            || !self.owner.bit().is_ok_and(|bit| w.participants & bit != 0)
            || self.layer == Layer::Tunnel && !w.tunnels_enabled()
            || u32::from(self.age) >= self.lifetime()
            || !on_map(self.from)
            || !on_map(self.aim)
            || !self.at(self.age).is_some_and(on_map)
            || !self.range.includes(self.from, self.aim)
        {
            return false;
        }
        // Retargeting, loss of vision and even a dead launcher leave
        // the path unchanged. A surviving launcher must match the gun.
        let Some(unit) = w.unit(self.source) else {
            return true;
        };
        let Some(gun) = unit.combat.weapon else {
            return false;
        };
        unit.player == self.owner
            && gun.effect == Effect::Ion(self.speed)
            && gun.range == self.range
            && gun.damage == self.damage
            && launch >= w.first_vehicle_fire_tick(unit)
            && u16::from(unit.reload_ticks()) + self.age >= u16::from(gun.delay)
            && (self.age != 0
                || unit.layer == self.layer
                    && unit.occupies(self.from)
                    && gun
                        .magazine
                        .is_none_or(|m| m.covers_burst(unit.rounds, unit.ammo_ticks, 0)))
    }
}

impl World {
    /// Previous and current cell only. Renderers must apply fog to each.
    pub fn ion_trails(&self) -> impl Iterator<Item = (Layer, Pos, Pos)> + '_ {
        self.ion_shots
            .iter()
            .filter_map(|s| Some((s.layer, s.at(s.age.saturating_sub(1))?, s.at(s.age)?)))
    }

    pub(super) fn advance_ions(&mut self, hits: &mut Vec<Volley>) {
        if self.ion_shots.is_empty() {
            return;
        }
        // Process earlier launches first. A single tick's launches are
        // already in ascending shooter order from the unit map.
        let mut shots = std::mem::take(&mut self.ion_shots);
        shots.retain_mut(|shot| {
            shot.age += 1;
            let Some(at) = shot.at(shot.age) else {
                return false;
            };
            if self.land().point(at.x, at.y).is_none() {
                return false;
            }
            if let Some(unit) = self.unit_at_on(shot.layer, at)
                && unit.id != shot.source
                && self.hostile(shot.owner, unit.player)
            {
                hits.push(Volley {
                    effect: Effect::Ion(shot.speed),
                    target: unit.id,
                    damage: shot.damage,
                    rounds: 1,
                    harm: 5,
                });
                return false;
            }
            u32::from(shot.age) < shot.lifetime()
        });
        self.ion_shots = shots;
    }

    pub(super) fn write_ions(&self, bytes: &mut Vec<u8>) {
        if self.ion_shots.is_empty() {
            return;
        }
        bytes.extend((self.ion_shots.len() as u32).to_le_bytes());
        for s in &self.ion_shots {
            bytes.push(s.speed.units() as u8);
            bytes.extend(s.source.get().to_le_bytes());
            bytes.extend([s.owner.0, u8::from(s.layer == Layer::Tunnel)]);
            for n in [
                s.from.x,
                s.from.y,
                s.aim.x,
                s.aim.y,
                s.range.half_tiles(),
                s.damage,
                s.age,
            ] {
                bytes.extend(n.to_le_bytes());
            }
        }
    }

    pub(super) fn read_ions(&mut self, r: &mut snapshot::Reader<'_>) -> Result<(), Error> {
        let count = u32::from_le_bytes(r.take()?);
        if count == 0
            || self.tutorial_ed2()
            || self.participants.count_ones() < 2
            || self.finished()
        {
            return Err(Error::InvalidSnapshot);
        }
        let mut previous = None;
        let mut last_launch = BTreeMap::<UnitId, Shot>::new();
        for _ in 0..count {
            let shot = Shot {
                speed: match r.take()? {
                    [64] => IonSpeed::Original,
                    [80] => IonSpeed::Updated,
                    _ => return Err(Error::InvalidSnapshot),
                },
                source: r.id()?,
                owner: Player(r.take::<1>()?[0]),
                layer: if r.flag()? {
                    Layer::Tunnel
                } else {
                    Layer::Surface
                },
                from: r.pos()?,
                aim: r.pos()?,
                range: WeaponRange::from_half_tiles(u16::from_le_bytes(r.take()?))
                    .ok_or(Error::InvalidSnapshot)?,
                damage: u16::from_le_bytes(r.take()?),
                age: u16::from_le_bytes(r.take()?),
            };
            let key = (std::cmp::Reverse(shot.age), shot.source);
            if previous.is_some_and(|p| p >= key) || !shot.valid(self) {
                return Err(Error::InvalidSnapshot);
            }
            if let Some(older) = last_launch.insert(shot.source, shot) {
                let delay = self.unit(shot.source).map_or(1, Unit::fire_delay);
                if older.age - shot.age < u16::from(delay)
                    || older.owner != shot.owner
                    || older.speed != shot.speed
                    || older.range != shot.range
                    || older.damage != shot.damage
                {
                    return Err(Error::InvalidSnapshot);
                }
            }
            previous = Some(key);
            self.ion_shots.push(shot);
        }
        Ok(())
    }
}
