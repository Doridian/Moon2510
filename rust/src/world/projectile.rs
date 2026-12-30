//! Straight ground and anti-air shots. Capture the launch geometry once, then test the
//! occupied cell after movement on each subsequent simulation tick.
use super::*;

#[cfg(test)]
mod plasma_test;
#[cfg(test)]
mod sky_test;
#[cfg(test)]
mod tests;

/// Visible projectile type. A twin plasma volley shares one trail.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum ProjectileKind {
    Ion,
    Plasma,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Payload {
    Ion(IonSpeed),
    Plasma,
    TwinPlasma,
    Ufo,
    AntiAir,
    TwinAntiAir,
}

impl Payload {
    fn kind(self) -> ProjectileKind {
        match self {
            Self::Ion(_) => ProjectileKind::Ion,
            Self::Plasma | Self::TwinPlasma | Self::Ufo | Self::AntiAir | Self::TwinAntiAir => {
                ProjectileKind::Plasma
            }
        }
    }

    fn of(gun: Weapon) -> Option<Self> {
        match (gun.effect, gun.rounds) {
            (Effect::Ion(speed), 1) => Some(Self::Ion(speed)),
            (Effect::Plasma, 1) => Some(Self::Plasma),
            (Effect::Plasma, 2) => Some(Self::TwinPlasma),
            (Effect::UfoPlasma, 2) => Some(Self::Ufo),
            (Effect::AirPlasma, 1) => Some(Self::AntiAir),
            (Effect::AirPlasma, 2) => Some(Self::TwinAntiAir),
            _ => None,
        }
    }

    fn speed(self) -> u32 {
        match self {
            Self::Ion(speed) => speed.units(),
            Self::Plasma | Self::TwinPlasma => 120,
            Self::Ufo => 64,
            Self::AntiAir | Self::TwinAntiAir => 170,
        }
    }

    fn rounds(self) -> u16 {
        match self {
            Self::TwinPlasma | Self::TwinAntiAir | Self::Ufo => 2,
            Self::Plasma | Self::AntiAir | Self::Ion(_) => 1,
        }
    }

    fn anti_air(self) -> bool {
        matches!(self, Self::AntiAir | Self::TwinAntiAir)
    }

    fn mount(self, unit: &Unit) -> Option<Weapon> {
        if self.anti_air() {
            unit.air.separate()
        } else {
            unit.combat.weapon
        }
    }

    fn effect(self) -> Effect {
        match self {
            Self::Ion(speed) => Effect::Ion(speed),
            Self::Plasma | Self::TwinPlasma => Effect::Plasma,
            Self::Ufo => Effect::UfoPlasma,
            Self::AntiAir | Self::TwinAntiAir => Effect::AirPlasma,
        }
    }
}

#[derive(Clone, Copy, Debug)]
pub(super) struct Shot {
    source: UnitId,
    owner: Player,
    layer: Layer,
    from: Pos,
    aim: Pos,
    range: WeaponRange,
    damage: u16,
    age: u16,
    payload: Payload,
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
            age: 0,
            payload: Payload::of(gun).expect("validated projectile"),
        }
    }

    pub(super) fn lethal(&self) -> bool {
        !matches!(self.payload, Payload::Ion(_))
    }

    pub(super) fn threatens(&self, side: u16) -> bool {
        self.lethal() && self.owner.bit().is_ok_and(|owner| side & owner == 0)
    }

    fn lifetime(self) -> u32 {
        let distance = u32::from(self.range.half_tiles()) * HALF_TILE;
        (distance + distance / 3) / self.payload.speed()
    }

    // Shot::begin_straight uses the truncated time to the aim point to
    // calculate velocity. Keep signed fractional coordinates past that
    // point so a miss can strike another hull before the shot expires.
    fn at(self, age: u16) -> Option<Pos> {
        let distance = WeaponRange::half_distance(self.from, self.aim) * HALF_TILE;
        let steps = i64::from((distance / self.payload.speed()).max(1));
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
            || !self.damage.is_multiple_of(self.payload.rounds())
            || !self.owner.bit().is_ok_and(|bit| w.participants & bit != 0)
            || self.layer == Layer::Tunnel && (self.payload.anti_air() || !w.tunnels_enabled())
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
        let Some(gun) = self.payload.mount(unit) else {
            return false;
        };
        let (reload, rounds, timer) = if self.payload.anti_air() {
            (unit.air.reload, unit.air.rounds, unit.air.ammo_ticks)
        } else {
            (unit.reload_ticks(), unit.rounds, unit.ammo_ticks)
        };
        unit.player == self.owner
            && Payload::of(gun) == Some(self.payload)
            && gun.range == self.range
            && gun.damage == self.damage
            && launch >= w.first_vehicle_fire_tick(unit)
            && u16::from(reload) + self.age >= u16::from(gun.delay)
            && (self.age != 0
                || unit.layer == self.layer
                    && (!unit.is_aircraft() || unit.in_flight())
                    && unit.occupies(self.from)
                    && gun
                        .magazine
                        .is_none_or(|m| m.covers_burst(rounds, timer, 0)))
    }
}

impl World {
    /// Layer, previous cell, current cell and kind. Apply fog to each cell.
    pub fn projectile_trails(
        &self,
    ) -> impl Iterator<Item = (Layer, Pos, Pos, ProjectileKind)> + '_ {
        self.projectiles.iter().filter_map(|s| {
            Some((
                s.layer,
                s.at(s.age.saturating_sub(1))?,
                s.at(s.age)?,
                s.payload.kind(),
            ))
        })
    }

    pub(super) fn advance_projectiles(&mut self, hits: &mut Vec<Volley>) {
        if self.projectiles.is_empty() {
            return;
        }
        // Process earlier launches first. A single tick's launches are
        // already in ascending shooter order from the unit map.
        let mut shots = std::mem::take(&mut self.projectiles);
        shots.retain_mut(|shot| {
            shot.age += 1;
            let Some(at) = shot.at(shot.age) else {
                return false;
            };
            if self.land().point(at.x, at.y).is_none() {
                return false;
            }
            // A landing before this step removes the aircraft from the
            // air slot. The ground slot at the same tile is independent.
            let occupant = if shot.payload.anti_air() {
                self.units()
                    .find(|u| u.airborne() && u.pos == at && u.layer == shot.layer)
            } else {
                self.unit_at_on(shot.layer, at)
            };
            if let Some(unit) = occupant
                && unit.id != shot.source
                && self.hostile(shot.owner, unit.player)
            {
                hits.push(Volley {
                    effect: shot.payload.effect(),
                    target: unit.id,
                    damage: shot.damage,
                    rounds: shot.payload.rounds(),
                    harm: if shot.payload == Payload::Ufo { 3 } else { 5 },
                });
                return false;
            }
            u32::from(shot.age) < shot.lifetime()
        });
        self.projectiles = shots;
    }

    pub(super) fn write_projectiles(&self, bytes: &mut Vec<u8>) {
        if self.projectiles.is_empty() {
            return;
        }
        bytes.extend((self.projectiles.len() as u32).to_le_bytes());
        for s in &self.projectiles {
            bytes.push(match s.payload {
                Payload::Ion(IonSpeed::Updated) => 0,
                Payload::Ion(IonSpeed::Original) => 3,
                Payload::Plasma => 1,
                Payload::TwinPlasma => 2,
                Payload::Ufo => 4,
                Payload::AntiAir => 5,
                Payload::TwinAntiAir => 6,
            });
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

    pub(super) fn read_projectiles(&mut self, r: &mut snapshot::Reader<'_>) -> Result<(), Error> {
        let count = u32::from_le_bytes(r.take()?);
        if count == 0 || self.tutorial_ed2() || self.participants.count_ones() < 2 {
            return Err(Error::InvalidSnapshot);
        }
        let mut previous = None;
        let mut last_launch = BTreeMap::<(UnitId, bool), Shot>::new();
        for _ in 0..count {
            let shot = Shot {
                payload: match r.take()? {
                    [0] => Payload::Ion(IonSpeed::Updated),
                    [3] => Payload::Ion(IonSpeed::Original),
                    [1] => Payload::Plasma,
                    [2] => Payload::TwinPlasma,
                    [4] => Payload::Ufo,
                    [5] => Payload::AntiAir,
                    [6] => Payload::TwinAntiAir,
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
            // One order can launch only one volley a tick. A separate
            // anti-air mount has its own cooldown between those launches.
            let mount = (shot.source, shot.payload.anti_air());
            if let Some(older) = last_launch.insert(mount, shot) {
                let delay = self
                    .unit(shot.source)
                    .and_then(|u| shot.payload.mount(u))
                    .map_or(1, |gun| gun.delay);
                if older.age - shot.age < u16::from(delay)
                    || older.owner != shot.owner
                    || older.payload != shot.payload
                    || older.range != shot.range
                    || older.damage != shot.damage
                {
                    return Err(Error::InvalidSnapshot);
                }
            }
            previous = Some(key);
            self.projectiles.push(shot);
        }
        if self.finished() {
            return Err(Error::InvalidSnapshot);
        }
        Ok(())
    }
}
