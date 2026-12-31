//! Ground, anti-air and guided shots. Capture the launch geometry once, then test the
//! occupied cell after movement on each subsequent simulation tick.
use super::*;

#[cfg(test)]
mod builder_test;
mod guided;
#[cfg(test)]
mod guided_exchange;
#[cfg(test)]
mod guided_invalid;
#[cfg(test)]
mod guided_test;
#[cfg(test)]
mod plasma_test;
#[cfg(test)]
mod rank_test;
#[cfg(test)]
mod rocket_air_test;
#[cfg(test)]
mod rocket_exchange;
#[cfg(test)]
mod rocket_test;
#[cfg(test)]
mod sky_test;
mod split;
#[cfg(test)]
mod tests;

/// Visible projectile type. A twin plasma volley shares one trail.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum ProjectileKind {
    Ion,
    Plasma,
    Rocket,
}

/// One hit on a tile. The airborne flag distinguishes two occupants of
/// a stack without exposing a source, target identity or damage amount.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct ProjectileImpact {
    pub layer: Layer,
    pub tile: Pos,
    pub kind: ProjectileKind,
    pub airborne: bool,
}

/// Fixed-point position within the same tile used for collision checks.
/// Each fraction counts 1/65536 of a tile from its northwest corner.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct ProjectilePoint {
    pub tile: Pos,
    pub fraction: [u16; 2],
}

/// Two confirmed positions. Neither the launch origin nor future aim
/// is needed by the renderer. Check visibility at both endpoints.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct ProjectileSegment {
    pub layer: Layer,
    pub previous: ProjectilePoint,
    pub current: ProjectilePoint,
    pub kind: ProjectileKind,
    /// Number of rockets sharing this visible path. This says nothing
    /// about the launcher's remaining ammunition or its current location.
    pub rockets: u8,
}

// The target slot determines what the projectile can hit. Only a
// separate mount has its own ammunition and firing interval.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum RocketPath {
    Ground,
    SharedAir,
    SeparateAir,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Payload {
    Ion(IonSpeed),
    Plasma,
    TwinPlasma,
    Ufo,
    AntiAir,
    TwinAntiAir,
    Guided,
    Rocket(RocketKind, RocketPath, u8),
}

impl Payload {
    fn kind(self) -> ProjectileKind {
        match self {
            Self::Rocket(..) | Self::Guided => ProjectileKind::Rocket,
            Self::Ion(_) => ProjectileKind::Ion,
            Self::Plasma | Self::TwinPlasma | Self::Ufo | Self::AntiAir | Self::TwinAntiAir => {
                ProjectileKind::Plasma
            }
        }
    }

    fn of(gun: Weapon, unit: &Unit, air: bool) -> Option<Self> {
        match (gun.effect, gun.rounds) {
            (Effect::PointRocket(kind), rounds) if kind.accepts(rounds, air) => {
                let path = if air {
                    match unit.air.weapon {
                        AirWeapon::Shared => RocketPath::SharedAir,
                        AirWeapon::Separate(_) => RocketPath::SeparateAir,
                        AirWeapon::None => return None,
                    }
                } else {
                    RocketPath::Ground
                };
                Some(Self::Rocket(kind, path, rounds as u8))
            }
            (Effect::GuidedAir, 1) if air && unit.air.separate().is_some() => Some(Self::Guided),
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
            Self::Guided => guided::SPEED,
            Self::Rocket(kind, ..) => kind.speed(),
            Self::Ion(speed) => speed.units(),
            Self::Plasma | Self::TwinPlasma => 120,
            Self::Ufo => 64,
            Self::AntiAir | Self::TwinAntiAir => 170,
        }
    }

    fn rounds(self) -> u16 {
        match self {
            Self::Rocket(_, _, rounds) => u16::from(rounds),
            Self::TwinPlasma | Self::TwinAntiAir | Self::Ufo => 2,
            Self::Plasma | Self::AntiAir | Self::Ion(_) | Self::Guided => 1,
        }
    }

    fn anti_air(self) -> bool {
        self.separate() || matches!(self, Self::Rocket(_, RocketPath::SharedAir, _))
    }

    fn separate(self) -> bool {
        matches!(
            self,
            Self::Guided
                | Self::AntiAir
                | Self::TwinAntiAir
                | Self::Rocket(_, RocketPath::SeparateAir, _)
        )
    }

    fn mount(self, unit: &Unit) -> Option<Weapon> {
        if self.separate() {
            unit.air.separate()
        } else {
            unit.combat.weapon
        }
    }

    fn primary_rocket(self) -> bool {
        matches!(
            self,
            Self::Rocket(_, RocketPath::Ground | RocketPath::SharedAir, _)
        )
    }

    fn guns(self, unit: &Unit) -> u8 {
        if self.primary_rocket() {
            unit.lc_guns().max(unit.linked_guns())
        } else {
            1
        }
    }

    fn effect(self) -> Effect {
        match self {
            Self::Rocket(kind, ..) => Effect::PointRocket(kind),
            Self::Guided => Effect::GuidedAir,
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
    rank: u8,
    layer: Layer,
    from: Pos,
    aim: Pos,
    range: WeaponRange,
    damage: u16,
    guns: u8,
    age: u16,
    payload: Payload,
    track: Option<guided::Track>,
}

const HALF_TILE: u32 = 128;

impl Shot {
    fn segment(&self) -> Option<ProjectileSegment> {
        Some(ProjectileSegment {
            layer: self.layer,
            previous: self.point(self.age.saturating_sub(1))?,
            current: self.point(self.age)?,
            kind: self.payload.kind(),
            rockets: match self.payload {
                Payload::Rocket(_, _, rounds) => self.guns * rounds,
                Payload::Guided => 1,
                _ => 0,
            },
        })
    }

    pub(super) fn launch(unit: &Unit, from: Pos, aim: Pos, gun: Weapon, enemy: &Unit) -> Self {
        let payload = Payload::of(gun, unit, enemy.airborne()).expect("validated projectile");
        Self {
            source: unit.id,
            owner: unit.player,
            rank: unit.rank(),
            layer: unit.layer,
            from,
            aim,
            range: gun.range,
            damage: gun.damage,
            guns: payload.guns(unit),
            age: 0,
            payload,
            track: (gun.effect == Effect::GuidedAir)
                .then(|| guided::Track::launch(from, aim, enemy.id())),
        }
    }

    pub(super) fn lethal(&self) -> bool {
        !matches!(self.payload, Payload::Ion(_))
    }

    pub(super) fn threatens(&self, side: u16) -> bool {
        self.lethal() && self.owner.bit().is_ok_and(|owner| side & owner == 0)
    }

    fn lifetime(self) -> u32 {
        // Store the base profile for launcher checks. Shot::set_shooter
        // adds the launch bonus before extending a rocket's travel.
        let range = self.range.at_rank(self.rank);
        let distance = if matches!(self.payload, Payload::Rocket(..) | Payload::Guided) {
            // Rocket travel extends beyond firing range. The C++ table
            // rounds the extra half range down in whole tiles first.
            let tiles = u32::from(range.tiles());
            (tiles + tiles / 2) * (2 * HALF_TILE)
        } else {
            u32::from(range.half_tiles()) * HALF_TILE
        };
        (distance + distance / 3) / self.payload.speed()
    }

    // Shot::begin_straight uses the truncated time to the aim point to
    // calculate velocity. Keep signed fractional coordinates past that
    // point so a miss can strike another hull before the shot expires.
    fn point(self, age: u16) -> Option<ProjectilePoint> {
        if let Some(track) = self.track {
            return track.point(age < self.age);
        }
        let distance = WeaponRange::half_distance(self.from, self.aim) * HALF_TILE;
        let steps = i64::from((distance / self.payload.speed()).max(1));
        let axis = |start: u16, goal: u16| {
            let origin = i64::from(start) << 16;
            let velocity = ((i64::from(goal) << 16) - origin) / steps;
            let here = origin + (1 << 15) + i64::from(age) * velocity;
            Some((u16::try_from(here >> 16).ok()?, (here & 0xffff) as u16))
        };
        let (x, u) = axis(self.from.x, self.aim.x)?;
        let (y, v) = axis(self.from.y, self.aim.y)?;
        Some(ProjectilePoint {
            tile: Pos { x, y },
            fraction: [u, v],
        })
    }

    fn at(self, age: u16) -> Option<Pos> {
        self.point(age).map(|p| p.tile)
    }

    // In installed builder matches only factory vehicles fire. Even after
    // a casualty, the launch ID still identifies the original ground gun.
    fn builder_gun(self, w: &World) -> Option<(Weapon, u64)> {
        if w.scenario != Scenario::InstalledBuilders || self.payload.anti_air() {
            return None;
        }
        let recipe = match &w.split {
            Some(split) => match split.vehicles.get(&self.source) {
                Some(&owner) if owner != self.owner => return None,
                None => &split.original,
                _ => w.recipe.as_ref()?,
            },
            None => w.recipe.as_ref()?,
        };
        // The builder must finish two sites before the first vehicle.
        // Repeat can count the plant's completion tick as production,
        // but fire runs before production on the launch tick.
        let earliest = u64::from(recipe.plan(Building::PowerPlant).ticks)
            + u64::from(recipe.plan(Building::Factory).ticks)
            + u64::from(recipe.vehicle.ticks);
        if self.source.get() <= w.participants.count_ones() + 2 {
            return None;
        }
        Some((recipe.vehicle.combat.weapon?, earliest))
    }

    fn placed_launch(self, w: &World) -> bool {
        w.placed_products
            .as_ref()
            .is_some_and(|p| self.source.get() > p.opening)
    }

    // A lost post-opening vehicle still has a known primary. No second
    // launcher, independent flak mount or earlier build can explain it.
    fn factory_gun(self, w: &World) -> Option<(Weapon, u64)> {
        if !self.placed_launch(w) {
            return self.builder_gun(w);
        }
        let design = w.placed_product(self.owner)?;
        if self.guns != 1 || self.payload.separate() || self.payload.anti_air() && !design.dual {
            return None;
        }
        Some((
            design.product.combat.weapon?,
            u64::from(design.product.ticks) + 1,
        ))
    }

    fn valid(self, w: &World, older: u64, minimum_kills: u16) -> bool {
        let on_map = |p: Pos| w.land().point(p.x, p.y).is_some();
        let Some(launch) = w.tick.checked_sub(u64::from(self.age)) else {
            return false;
        };
        let skirmish = w.generic_skirmish() || w.builder_skirmish();
        if !self.payload.effect().projectile(skirmish)
            || self.rank != 0 && !skirmish
            || self.guns > 1 && !(w.generic_skirmish() && self.payload.primary_rocket())
            || matches!(self.payload, Payload::Rocket(..) | Payload::Guided)
                && !self.range.half_tiles().is_multiple_of(2)
            || launch == 0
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
            || !self.range.at_rank(self.rank).includes(self.from, self.aim)
            || self.track.is_some() != (self.payload == Payload::Guided)
            || self.track.is_some_and(|t| !t.valid(self, w))
        {
            return false;
        }
        // A launch precedes the tick's promotions. No shot still in
        // flight can have earned a kill, even from the other mount.
        let factory = self.factory_gun(w);
        if (w.scenario == Scenario::InstalledBuilders || self.placed_launch(w)) && factory.is_none()
        {
            return false;
        }
        let source = w.unit(self.source);
        let first = factory.map_or_else(
            || source.map_or(1, |u| w.first_vehicle_fire_tick(u)),
            |(_, earliest)| earliest,
        );
        if launch < first + older + u64::from(minimum_kills) {
            return false;
        }
        // Retargeting, loss of vision and even a dead launcher leave
        // the path unchanged. A surviving launcher must match the gun.
        let Some(unit) = source else {
            return factory.is_none_or(|(gun, _)| {
                gun.effect == self.payload.effect()
                    && gun.rounds == self.payload.rounds()
                    && gun.range == self.range
                    && gun.damage == self.damage
            });
        };
        let Some(gun) = self.payload.mount(unit) else {
            return false;
        };
        let reload = if self.payload.separate() {
            unit.air.reload
        } else {
            unit.reload_ticks()
        };
        unit.player == self.owner
            && Payload::of(gun, unit, self.payload.anti_air()) == Some(self.payload)
            && self.guns == self.payload.guns(unit)
            && gun.range == self.range
            && gun.damage == self.damage
            && self.rank <= unit.rank()
            && w.tick >= first + older + u64::from(unit.kills())
            && u32::from(reload) + u32::from(self.age) >= u32::from(gun.at_rank(self.rank).delay)
            // Vehicles may move after firing. A surviving fixed gun
            // must still occupy the original launch tile on every tick.
            && (self.age != 0 && unit.lc_guns() == 0
                || unit.layer == self.layer
                    && (!unit.is_aircraft() || unit.in_flight())
                    && unit.occupies(self.from))
    }
}

impl World {
    /// One collision per launch that hit on the last tick, in launch order.
    /// Apply fog at the impact cell. Snapshots omit these presentation events.
    pub fn projectile_impacts(&self) -> &[ProjectileImpact] {
        &self.projectile_impacts
    }

    /// Layer, previous cell, current cell and kind. Apply fog to each cell.
    pub fn projectile_trails(
        &self,
    ) -> impl Iterator<Item = (Layer, Pos, Pos, ProjectileKind)> + '_ {
        self.projectile_segments()
            .map(|s| (s.layer, s.previous.tile, s.current.tile, s.kind))
    }

    /// Fractional endpoints, in the same order as the collision tiles.
    pub fn projectile_segments(&self) -> impl Iterator<Item = ProjectileSegment> + '_ {
        self.projectiles.iter().filter_map(Shot::segment)
    }

    /// The first moving segment of a visible launch. The observer also
    /// needs a sighting of the launcher on the preceding frame to animate
    /// its gun. Never use an intended target as an aiming hint.
    pub fn visible_departures(
        &self,
        viewer: Player,
        layer: Layer,
    ) -> impl Iterator<Item = (UnitId, ProjectileSegment)> + '_ {
        self.projectiles
            .iter()
            .filter(move |s| {
                s.age == 1 && s.layer == layer && self.visible_on(viewer, layer, s.from)
            })
            .filter_map(move |s| {
                let segment = s.segment()?;
                let unit = self.unit(s.source)?;
                (unit.layer() == layer
                    && self.visible_unit(viewer, unit)
                    && self.visible_on(viewer, layer, segment.current.tile))
                .then_some((s.source, segment))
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
            if let Some(track) = &mut shot.track
                && track.advance(self).is_none()
            {
                return false;
            }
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
                // Identical rockets follow one path. Resolve each gun's
                // rounds separately, including armor rounding and shields.
                let rounds = shot.payload.rounds();
                let damage = veterancy::ranked_damage(shot.damage, rounds, shot.rank);
                for _ in 0..shot.guns {
                    hits.push(Volley {
                        source: shot.source,
                        effect: shot.payload.effect(),
                        target: unit.id,
                        damage,
                        rounds,
                        harm: match shot.payload {
                            Payload::Ufo => 3,
                            Payload::Guided => 2,
                            Payload::Rocket(kind, ..) => kind.harm(),
                            _ => 5,
                        },
                    });
                }
                self.projectile_impacts.push(ProjectileImpact {
                    layer: shot.layer,
                    tile: at,
                    kind: shot.payload.kind(),
                    airborne: shot.payload.anti_air(),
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
            let tag = match s.payload {
                Payload::Ion(IonSpeed::Updated) => 0,
                Payload::Ion(IonSpeed::Original) => 3,
                Payload::Plasma => 1,
                Payload::TwinPlasma => 2,
                Payload::Ufo => 4,
                Payload::AntiAir => 5,
                Payload::TwinAntiAir => 6,
                Payload::Guided => 33,
                // Keep the one-byte payload. Four possible volley sizes
                // per path, encoded as the low two bits plus one.
                Payload::Rocket(kind, path, count) => {
                    let base = match kind {
                        RocketKind::Updated => 8,
                        RocketKind::Original => 20,
                        RocketKind::Heavy => 32,
                    };
                    let offset = match path {
                        RocketPath::Ground => 0,
                        RocketPath::SharedAir => 4,
                        RocketPath::SeparateAir => 8,
                    };
                    base + offset + (count - 1)
                }
            };
            // The low six bits retain the original payload tag. A single
            // gun leaves the existing encoding unchanged.
            bytes.push(tag | ((s.guns - 1) << 6));
            bytes.extend(s.source.get().to_le_bytes());
            // Low nibble is the player slot. Capture rank separately from
            // base damage so the gun can still be checked after promotion.
            bytes.extend([s.owner.0 | s.rank << 4, u8::from(s.layer == Layer::Tunnel)]);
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
            if let Some(track) = s.track {
                track.write(bytes);
            }
        }
    }

    pub(super) fn read_projectiles(&mut self, r: &mut snapshot::Reader<'_>) -> Result<(), Error> {
        struct Launcher {
            owner: Player,
            outstanding: u64,
            minimum_kills: u16,
            separate_air: Option<bool>,
            last_launch: [Option<(Shot, u64)>; 2],
        }
        let count = u32::from_le_bytes(r.take()?);
        if count == 0 || self.tutorial_ed2() || self.participants.count_ones() < 2 {
            return Err(Error::InvalidSnapshot);
        }
        let mut previous = None;
        let mut launchers = BTreeMap::new();
        for _ in 0..count {
            let [tag] = r.take()?;
            let payload = match tag & 0x3f {
                0 => Payload::Ion(IonSpeed::Updated),
                3 => Payload::Ion(IonSpeed::Original),
                1 => Payload::Plasma,
                2 => Payload::TwinPlasma,
                4 => Payload::Ufo,
                5 => Payload::AntiAir,
                6 => Payload::TwinAntiAir,
                tag @ 8..=31 => {
                    let (kind, offset) = if tag < 20 {
                        (RocketKind::Updated, tag - 8)
                    } else {
                        (RocketKind::Original, tag - 20)
                    };
                    let path = match offset {
                        0..=3 => RocketPath::Ground,
                        4..=7 => RocketPath::SharedAir,
                        _ => RocketPath::SeparateAir,
                    };
                    Payload::Rocket(kind, path, (tag & 3) + 1)
                }
                // LCHC has only a single ground round. Reject all
                // other combinations even when the launcher is gone.
                32 => Payload::Rocket(RocketKind::Heavy, RocketPath::Ground, 1),
                33 => Payload::Guided,
                _ => return Err(Error::InvalidSnapshot),
            };
            let source = r.id()?;
            let [owner] = r.take()?;
            let shot = Shot {
                payload,
                guns: (tag >> 6) + 1,
                source,
                owner: Player(owner & 15),
                rank: owner >> 4,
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
                track: (payload == Payload::Guided)
                    .then(|| guided::Track::read(r))
                    .transpose()?,
            };
            let key = (std::cmp::Reverse(shot.age), shot.source);
            if previous.is_some_and(|p| p >= key) {
                return Err(Error::InvalidSnapshot);
            }
            // Even after a casualty, all volleys must agree on the owner
            // and AA configuration. Ground fire alone reveals no AA mount.
            let launcher = launchers.entry(shot.source).or_insert(Launcher {
                owner: shot.owner,
                outstanding: 0,
                minimum_kills: 0,
                separate_air: None,
                last_launch: [None; 2],
            });
            let separate = shot.payload.separate();
            let minimum_kills =
                veterancy::earliest_kills(shot.rank).ok_or(Error::InvalidSnapshot)?;
            if launcher.owner != shot.owner
                || minimum_kills < launcher.minimum_kills
                || !shot.valid(self, launcher.outstanding, minimum_kills)
                || shot.payload.anti_air()
                    && *launcher.separate_air.get_or_insert(separate) != separate
            {
                return Err(Error::InvalidSnapshot);
            }
            launcher.minimum_kills = minimum_kills;
            launcher.outstanding += 1;
            // One order can launch only one volley a tick. A separate
            // anti-air mount has its own cooldown between those launches.
            let previous_launch = &mut launcher.last_launch[usize::from(separate)];
            let source = self.unit(shot.source);
            // Each live rocket path represents a paid volley, including
            // paired launchers and ground/air switches on the same mount.
            // A linked volley hits one occupant. A rocket still in
            // flight cannot already have earned a kill for its vehicle.
            if let Some(unit) = source
                && let Some(shots) = self.primary_shots(unit)
                && shots < launcher.outstanding + u64::from(unit.kills())
            {
                return Err(Error::InvalidSnapshot);
            }
            let gun = source
                .and_then(|unit| shot.payload.mount(unit))
                .or_else(|| shot.factory_gun(self).map(|(gun, _)| gun));
            let mut minimum = 0;
            if let Some((older, debt)) = *previous_launch {
                let delay = gun.map_or(1, |gun| gun.at_rank(older.rank).delay);
                if older.age - shot.age < u16::from(delay)
                    || older.payload.effect() != shot.payload.effect()
                    || older.payload.rounds() != shot.payload.rounds()
                    || older.guns != shot.guns
                    || older.range != shot.range
                    || older.damage != shot.damage
                {
                    return Err(Error::InvalidSnapshot);
                }
                // Launches are oldest first. Even uninterrupted refill
                // can retire only one tick of work per simulation step.
                minimum = debt.saturating_sub(u64::from(older.age - shot.age));
            }
            if let Some(magazine) = gun.and_then(|weapon| weapon.magazine) {
                minimum += magazine.launch_refill();
                // Even a lost launcher can have a known factory profile.
                if minimum > magazine.maximum_refill() {
                    return Err(Error::InvalidSnapshot);
                }
                if let Some(unit) = source {
                    let (rounds, timer) = if separate {
                        (unit.air.rounds, unit.air.ammo_ticks)
                    } else {
                        (unit.rounds, unit.ammo_ticks)
                    };
                    if !magazine.covers_launches(rounds, timer, shot.age, minimum) {
                        return Err(Error::InvalidSnapshot);
                    }
                }
            }
            *previous_launch = Some((shot, minimum));
            previous = Some(key);
            self.projectiles.push(shot);
        }
        // Living units include their earlier ranks. Count a lost
        // launcher's highest observed rank only once across both mounts.
        let living: u64 = self.units().map(|u| u64::from(u.kills())).sum();
        let lost: u64 = launchers
            .into_iter()
            .filter(|(id, _)| !self.units.contains_key(id))
            .map(|(_, launcher)| u64::from(launcher.minimum_kills))
            .sum();
        // The last lost shooter cannot have earned a kill for its own
        // death. A surviving opponent may already have that credit.
        let deaths = u64::from(self.last_id) - self.units.len() as u64;
        if living + lost > deaths || lost != 0 && lost == deaths || self.finished() {
            return Err(Error::InvalidSnapshot);
        }
        Ok(())
    }
}
