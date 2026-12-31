//! Movement, bursts and headings come from presented frames only. No command,
//! save, replay or network packet carries this presentation history.
use moon2510::mission::Layer;
use moon2510::world::{
    Beam, Building, Command, Player, Pos, ProjectileImpact, ProjectileKind, ProjectileSegment,
    Unit, UnitId, World,
};
use std::{
    collections::{BTreeMap, BTreeSet, VecDeque},
    f32::consts::{FRAC_PI_4, PI, TAU},
};

// The tactical map looks down at 44.44 degrees. The original default mesh
// view points southwest. Positive headings turn clockwise from map north.
pub(super) const SIN: f32 = 0.70016196;
pub(super) const COS: f32 = 0.7139841;
const REST: f32 = -3. * FRAC_PI_4;
pub(super) const TRAIL_TICKS: u8 = 8;
const MAX_TRAILS: usize = 1024;
pub(super) const SCORCH_TICKS: u8 = 60;
const MAX_SCORCHES: usize = 256;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) struct Trail {
    pub from: Pos,
    pub to: Pos,
    pub age: u8,
    pub ship: bool,
    pub carrier: bool,
}

// Record sight before we know which way a unit or shot will go. A diagonal
// step needs all four cells in sight on both presented frames.
#[derive(Clone, Copy, Default)]
struct TrailSight([[bool; 3]; 3]);

impl TrailSight {
    fn sample(world: &World, viewer: Player, layer: Layer, at: Pos) -> Self {
        if !world.fog_enabled() {
            return Self([[true; 3]; 3]);
        }
        Self(std::array::from_fn(|row| {
            std::array::from_fn(|col| {
                let x = at.x.checked_add_signed(col as i16 - 1);
                let y = at.y.checked_add_signed(row as i16 - 1);
                x.zip(y)
                    .is_some_and(|(x, y)| world.visible_on(viewer, layer, Pos { x, y }))
            })
        }))
    }

    fn covers(self, from: Pos, to: Pos) -> bool {
        if from.x.abs_diff(to.x) > 1 || from.y.abs_diff(to.y) > 1 {
            return false;
        }
        let offset = |a: u16, b: u16| (i32::from(b) - i32::from(a) + 1) as usize;
        let x = offset(from.x, to.x);
        let y = offset(from.y, to.y);
        self.0[1][1] && self.0[1][x] && self.0[y][1] && self.0[y][x]
    }
}

#[derive(Clone, Copy, Debug, PartialEq)]
pub(super) struct Facing {
    pub hull: f32,
    pub turret: f32,
}

impl Facing {
    /// Angles are measured on the map. The overhead board draws square tiles
    /// under a pitched model, so undo the foreshortening of the model there
    /// to point a diagonal barrel at the right tile.
    pub fn overhead(self) -> Self {
        let square = |angle: f32| {
            let (east, north) = angle.sin_cos();
            // Whole turns don't matter to a pose, only its direction does.
            (east * SIN).atan2(north)
        };
        Self {
            hull: square(self.hull),
            turret: square(self.turret),
        }
    }
}

impl Default for Facing {
    fn default() -> Self {
        Self {
            hull: REST,
            turret: REST,
        }
    }
}

// Mission angles use 256ths of a turn clockwise from north (src/angles.h).
pub(super) fn placed_angle(angle: u8) -> f32 {
    f32::from(angle) * (TAU / 256.)
}

#[derive(Clone)]
struct Pose {
    pos: Pos,
    previous: Option<Pos>,
    trail_sight: TrailSight,
    ground_seen: bool,
    health: Option<Health>,
    // Owner and altitude, only when the symbol can move at full size.
    motion: Option<(Player, u8)>,
    course: f32,
    destination: Option<Pos>,
    facing: Facing,
    previous_facing: Option<Facing>,
}

#[derive(Clone, Copy)]
struct Health {
    owner: Player,
    hp: u16,
    shield: u16,
    hit_ticks: u8,
    // Age and depletion at impact. A recharge does not undo a break.
    shield_flash: Option<(u8, bool)>,
}

impl Health {
    fn observe(previous: Option<Self>, owner: Player, hp: u16, shield: u16) -> Self {
        let previous = previous.filter(|old| old.owner == owner);
        let shield_flash = previous.and_then(|old| {
            if shield < old.shield {
                return Some((0, shield == 0));
            }
            let (age, broken) = old.shield_flash?;
            (age < 5).then_some((age + 1, broken))
        });
        let hit_ticks = match previous {
            Some(old) if hp < old.hp || shield < old.shield => 60,
            Some(old) => old.hit_ticks.saturating_sub(1),
            None => 0,
        };
        Self {
            owner,
            hp,
            shield,
            hit_ticks,
            shield_flash,
        }
    }
}

// Capture the symbol layout on the hit frame. Subsequent movement, loss
// of altitude or a change in stack occupancy must not move the spark.
#[derive(Clone, Copy, Debug, PartialEq)]
pub(super) struct Flash<K> {
    pub tile: Pos,
    pub kind: K,
    pub age: u8,
    pub offset: f32,
    pub scale: f32,
}

pub(super) type Impact = Flash<ProjectileKind>;
#[derive(Clone, Copy, Debug, PartialEq)]
pub(super) struct Casualty {
    pub survivor: Option<UnitId>,
}

pub(super) type Burst = Flash<Casualty>;

impl Burst {
    fn casualty(world: &World, viewer: Player, layer: Layer, tile: Pos, airborne: bool) -> Self {
        // Only a survivor visible on this layer can put a destruction
        // effect in the other half of the tile. Freeze that layout now.
        let survivor = (layer == Layer::Surface)
            .then(|| {
                if airborne {
                    world.visible_unit_at_on(viewer, layer, tile)
                } else {
                    world.visible_aircraft_at(viewer, tile)
                }
            })
            .flatten();
        let (offset, scale) = match survivor {
            Some(u) if u.airborne() => (0.25, 0.5),
            Some(_) => (-0.25, 0.5),
            None => (0., 1.),
        };
        Self {
            tile,
            kind: Casualty {
                survivor: survivor.map(Unit::id),
            },
            age: 0,
            offset,
            scale,
        }
    }
}

impl Impact {
    fn observed(
        world: &World,
        viewer: Player,
        layer: Layer,
        hit: &ProjectileImpact,
    ) -> Option<Self> {
        if hit.layer != layer || !world.visible_on(viewer, layer, hit.tile) {
            return None;
        }
        // The hit identifies the struck slot even on a lethal tick, when
        // only the opposite occupant is left in the presented world.
        let air = world
            .visible_aircraft_at(viewer, hit.tile)
            .filter(|unit| unit.layer() == layer);
        let opposite = if hit.airborne {
            world.visible_unit_at_on(viewer, layer, hit.tile).is_some()
        } else {
            air.is_some()
        };
        let (offset, scale) = if opposite {
            (if hit.airborne { -0.25 } else { 0.25 }, 0.5)
        } else if let Some(unit) = air {
            let lift = f32::from(unit.altitude()) / 64.;
            (-lift, 1. - 2. * lift)
        } else {
            (0., 1.)
        };
        Some(Self {
            tile: hit.tile,
            kind: hit.kind,
            age: 0,
            offset,
            scale,
        })
    }
}

#[derive(Clone, Default)]
pub(super) struct Headings {
    last: Option<(Player, u64, Layer)>,
    units: BTreeMap<UnitId, Pose>,
    moving: bool,
    trails: VecDeque<Trail>,
    shot_sight: BTreeMap<Pos, TrailSight>,
    projectiles: Vec<ProjectileSegment>,
    bursts: Vec<Burst>,
    scorches: VecDeque<(Pos, u8)>,
    impacts: Vec<Impact>,
    direct_hits: BTreeMap<Pos, (u8, Option<Beam>)>,
    combat: VecDeque<(Pos, u64)>,
}

fn bearing(from: Pos, to: Pos) -> f32 {
    let dx = f32::from(to.x) - f32::from(from.x);
    let dy = f32::from(to.y) - f32::from(from.y);
    dx.atan2(-dy)
}

fn angle_delta(from: f32, to: f32) -> f32 {
    (to - from + PI).rem_euclid(TAU) - PI
}

fn turn(from: f32, to: f32, rate: f32) -> f32 {
    let delta = angle_delta(from, to);
    if delta.abs() <= rate {
        to
    } else {
        from + delta.signum() * rate
    }
}

pub(super) fn seen(world: &World, player: Player, layer: Layer, pos: Pos) -> bool {
    world.visible_on(player, layer, pos)
        || world
            .visible_unit_at_on(player, layer, pos)
            .is_some_and(|u| super::scene::structure_visible(world, player, u.player(), layer, pos))
}

// A hidden occupant must not affect a visible unit's size, aim or movement.
pub(super) fn stacks(world: &World, viewer: Player, layer: Layer) -> BTreeSet<Pos> {
    let air: BTreeSet<_> = world
        .visible_units_on(viewer, layer)
        .filter(|u| u.airborne())
        .map(Unit::pos)
        .collect();
    if air.is_empty() {
        return air;
    }
    world
        .visible_units_on(viewer, layer)
        .filter(|u| !u.airborne())
        .flat_map(Unit::tiles)
        .filter(|p| air.contains(p))
        .collect()
}

fn motion_of(unit: &Unit, stacks: &BTreeSet<Pos>) -> Option<(Player, u8)> {
    (unit.building().is_none()
        && (!unit.is_aircraft() || unit.in_flight())
        && !stacks.contains(&unit.pos()))
    .then_some((unit.player(), unit.altitude()))
}

// Do not infer the bearing from a fractional position on entry from
// fog. A diagonal segment can also cross either intervening cell.
pub(super) fn moving_shot(
    w: &World,
    viewer: Player,
    layer: Layer,
    shot: ProjectileSegment,
) -> bool {
    if shot.layer != layer || shot.previous == shot.current {
        return false;
    }
    segment_visible(w, viewer, layer, shot.previous.tile, shot.current.tile)
}

fn segment_visible(w: &World, viewer: Player, layer: Layer, a: Pos, b: Pos) -> bool {
    let visible = |tile| w.visible_on(viewer, layer, tile);
    visible(a)
        && visible(b)
        && (a.x == b.x
            || a.y == b.y
            || visible(Pos { x: a.x, y: b.y }) && visible(Pos { x: b.x, y: a.y }))
}

fn scorch_ground(w: &World, viewer: Player, layer: Layer, at: Pos) -> bool {
    layer == Layer::Surface
        && w.visible_on(viewer, layer, at)
        && w.land().bridge(at.x, at.y).is_none()
        && !w.passage_bridge(at)
        && w.land()
            .point(at.x, at.y)
            .is_some_and(|p| p.height >= p.water)
}

impl Headings {
    /// Only a decrease observed across consecutive ticks reveals a hit.
    /// Damage already present when a unit comes into sight is the baseline.
    pub(super) fn recently_hit(&self, id: UnitId) -> bool {
        self.units
            .get(&id)
            .and_then(|pose| pose.health)
            .is_some_and(|health| health.hit_ticks != 0)
    }

    pub(super) fn shield_flash(&self, id: UnitId) -> Option<(u8, bool)> {
        self.units.get(&id)?.health?.shield_flash
    }

    // Like bursts, a marker cannot return after a gap in sight. Keep
    // the original tile even if the target moves after the shot.
    pub fn combat(&self, w: &World, player: Player, layer: Layer) -> Option<(Pos, u64)> {
        self.combat_history(w, player, layer).next()
    }

    pub(super) fn combat_history<'a>(
        &'a self,
        w: &'a World,
        player: Player,
        layer: Layer,
    ) -> impl Iterator<Item = (Pos, u64)> + 'a {
        let current = self.last == Some((player, w.tick(), layer));
        self.combat.iter().filter_map(move |&(at, tick)| {
            let age = w.tick().checked_sub(tick)?;
            (current && age < 60 && w.visible_on(player, layer, at)).then_some((at, age))
        })
    }

    fn remember_alert(&mut self, at: Pos, tick: u64) {
        self.combat.retain(|&(tile, _)| tile != at);
        self.combat.truncate(2);
        self.combat.push_front((at, tick));
    }

    pub fn bursts(&self) -> &[Burst] {
        &self.bursts
    }

    pub fn scorches(
        &self,
        viewer: Player,
        tick: u64,
        layer: Layer,
    ) -> impl Iterator<Item = (Pos, u8)> + '_ {
        let current = self.last == Some((viewer, tick, layer));
        self.scorches.iter().copied().filter(move |_| current)
    }

    fn scorch(&mut self, tile: Pos) {
        self.scorches.retain(|&(at, _)| at != tile);
        if self.scorches.len() == MAX_SCORCHES {
            self.scorches.pop_front();
        }
        self.scorches.push_back((tile, 0));
    }

    /// Direct fire identifies a tile, never a particular occupant. The
    /// instantaneous tracer already draws the initial flash at age zero.
    pub fn afterglows(&self) -> impl Iterator<Item = (Pos, u8, Option<Beam>)> + '_ {
        self.direct_lights().filter(|&(_, age, _)| age > 0)
    }

    pub fn direct_lights(&self) -> impl Iterator<Item = (Pos, u8, Option<Beam>)> + '_ {
        self.direct_hits
            .iter()
            .map(|(&tile, &(age, beam))| (tile, age, beam))
    }

    fn observe_direct_hits(
        &mut self,
        shots: impl Iterator<Item = (Pos, Pos, Option<Beam>)>,
        visible: impl Fn(Pos) -> bool,
    ) -> Option<Pos> {
        self.direct_hits.retain(|&tile, (age, _)| {
            *age += 1;
            *age < 4 && visible(tile)
        });
        let mut first_hit = None;
        for (from, to, beam) in shots {
            if visible(from) && visible(to) {
                first_hit.get_or_insert(to);
                // Multiple rays can hit a stack. The last visible shot
                // colors one fading light, independent of survivor motion.
                self.direct_hits.insert(to, (0, beam));
            }
        }
        first_hit
    }

    pub fn impacts(&self) -> &[Impact] {
        &self.impacts
    }

    pub fn projectiles(&self, viewer: Player, tick: u64, layer: Layer) -> &[ProjectileSegment] {
        if self.last == Some((viewer, tick, layer)) {
            &self.projectiles
        } else {
            &[]
        }
    }

    pub fn trails(&self, viewer: Player, tick: u64, layer: Layer) -> &[Trail] {
        if self.last != Some((viewer, tick, layer)) {
            return &[];
        }
        // observe keeps the bounded queue contiguous between frames.
        self.trails.as_slices().0
    }

    // Changing speed restarts the tick deadline. Do not replay the
    // current step if the player returns to normal speed mid-turn.
    pub fn settle(&mut self) {
        self.moving = false;
        for pose in self.units.values_mut() {
            pose.previous = None;
            pose.previous_facing = None;
        }
    }

    /// Whether the last observed step has any visible motion to animate.
    pub fn moving(&self) -> bool {
        self.moving
    }

    /// Tile displacement from the current position. No extrapolation.
    pub fn offset(&self, id: UnitId, phase: f32) -> [f32; 2] {
        if phase >= 1. || !phase.is_finite() {
            return [0.; 2];
        }
        let Some(pose) = self.units.get(&id) else {
            return [0.; 2];
        };
        let Some(from) = pose.previous else {
            return [0.; 2];
        };
        let remaining = 1. - phase.max(0.);
        [
            (f32::from(from.x) - f32::from(pose.pos.x)) * remaining,
            (f32::from(from.y) - f32::from(pose.pos.y)) * remaining,
        ]
    }

    pub fn get(&self, id: UnitId) -> Facing {
        self.units
            .get(&id)
            .map_or_else(Facing::default, |p| p.facing)
    }

    /// Interpolate the last observed turn along the shorter arc. Both
    /// endpoints belong to presented frames, including when turning in place.
    pub fn sample(&self, id: UnitId, phase: f32) -> Facing {
        if phase >= 1. || !phase.is_finite() {
            return self.get(id);
        }
        let Some(pose) = self.units.get(&id) else {
            return Facing::default();
        };
        let Some(from) = pose.previous_facing else {
            return pose.facing;
        };
        let blend = |a, b| a + angle_delta(a, b) * phase.max(0.);
        Facing {
            hull: blend(from.hull, pose.facing.hull),
            turret: blend(from.turret, pose.facing.turret),
        }
    }

    pub fn observe(&mut self, world: &World, viewer: Player, layer: Layer) {
        self.observe_placed(world, viewer, layer, None);
    }

    pub(super) fn observe_placed(
        &mut self,
        world: &World,
        viewer: Player,
        layer: Layer,
        models: Option<&super::models::Models>,
    ) {
        let now = (viewer, world.tick(), layer);
        if self.last == Some(now) {
            return;
        }
        // Never infer motion across a save load, a seek or a visibility gap.
        let consecutive = self.last.is_some_and(|(who, t, z)| {
            z == layer && who == viewer && t.checked_add(1) == Some(now.1)
        });
        if !consecutive {
            self.units.clear();
            self.trails.clear();
            self.shot_sight.clear();
            self.bursts.clear();
            self.scorches.clear();
            self.impacts.clear();
            self.direct_hits.clear();
            self.combat.clear();
        }
        self.trails.retain_mut(|trail| {
            trail.age += 1;
            trail.age < TRAIL_TICKS && segment_visible(world, viewer, layer, trail.from, trail.to)
        });
        // A missing unit could have entered fog, changed layers or been
        // sold. Require both a combat event and a visible previous pose.
        // A burst that leaves sight cannot return when the tile reopens.
        self.bursts.retain_mut(|burst| {
            burst.age += 1;
            // A unit leaving the shared cell frees its half permanently.
            // A replacement or returning unit uses ordinary placement.
            burst.kind.survivor = burst.kind.survivor.filter(|&id| {
                world.unit(id).is_some_and(|u| {
                    u.layer() == layer
                        && u.occupies(burst.tile)
                        && u.airborne() == (burst.offset > 0.)
                })
            });
            burst.age < 10 && world.visible_on(viewer, layer, burst.tile)
        });
        self.scorches.retain_mut(|(tile, age)| {
            *age += 1;
            *age < SCORCH_TICKS && scorch_ground(world, viewer, layer, *tile)
        });
        for death in world.destructions() {
            if death.layer == layer
                && let Some(pose) = self.units.get(&death.id)
                && world.visible_on(viewer, layer, death.tile)
            {
                self.bursts.push(Burst::casualty(
                    world,
                    viewer,
                    layer,
                    death.tile,
                    death.airborne,
                ));
                // A unit can move before dying this tick. Its destination
                // must have been visible before the fatal step as well.
                if !death.airborne
                    && pose.ground_seen
                    && (pose.pos == death.tile || pose.trail_sight.covers(pose.pos, death.tile))
                    && scorch_ground(world, viewer, layer, death.tile)
                {
                    self.scorch(death.tile);
                }
            }
        }
        // An incoming shot may have crossed fog. Keep only the visible
        // hit tile, never a direction back toward a hidden launcher.
        let stacks = stacks(world, viewer, layer);
        self.impacts.retain_mut(|impact| {
            impact.age += 1;
            impact.age < 5 && world.visible_on(viewer, layer, impact.tile)
        });
        if consecutive {
            self.impacts.extend(
                world
                    .projectile_impacts()
                    .iter()
                    .filter_map(|hit| Impact::observed(world, viewer, layer, hit)),
            );
        }
        self.last = Some(now);
        let impact = self.impacts.last().filter(|p| p.age == 0).map(|p| p.tile);
        let first_hit = self.observe_direct_hits(world.visual_shots(layer), |tile| {
            world.visible_on(viewer, layer, tile)
        });
        // Record one minimap alert per tick. Expire every location even
        // while another battle is keeping the newest marker active.
        self.combat.retain(|&(tile, tick)| {
            world.tick() - tick < 60 && world.visible_on(viewer, layer, tile)
        });
        if let Some(at) = impact.or(first_hit) {
            self.remember_alert(at, world.tick());
        }
        // A spotter may have opened the whole cell just this tick. Current
        // visibility alone cannot justify drawing the previous fraction or
        // pointing a launcher along that path. Remember visible launches too.
        let previous = std::mem::take(&mut self.shot_sight);
        let tracked = |shot: ProjectileSegment| {
            let from = shot.previous.tile;
            moving_shot(world, viewer, layer, shot)
                && (!world.fog_enabled()
                    || previous
                        .get(&from)
                        .is_some_and(|s| s.covers(from, shot.current.tile)))
        };
        self.projectiles.clear();
        self.moving = !self.impacts.is_empty() || self.afterglows().next().is_some();
        for mut shot in world.projectile_segments() {
            let at = shot.current.tile;
            if shot.layer != layer || !world.visible_on(viewer, layer, at) {
                continue;
            }
            if world.fog_enabled() {
                self.shot_sight
                    .entry(at)
                    .or_insert_with(|| TrailSight::sample(world, viewer, layer, at));
            }
            if tracked(shot) {
                self.moving = true;
            } else {
                shot.previous = shot.current;
            }
            self.projectiles.push(shot);
        }
        let shots: BTreeMap<_, _> = world
            .visual_shots_with_source(layer)
            .filter(|&(_, from, to, _)| {
                from != to
                    && seen(world, viewer, layer, from)
                    && seen(world, viewer, layer, to)
                    && !stacks.contains(&from)
            })
            .map(|(id, from, to, _)| {
                // Defenses fire from the nearest occupied cell. A fully
                // visible model turns about the center of its foundation.
                let angle = if let Some(unit) = world.unit(id)
                    && crate::terminal::fixed_defense(unit)
                    && unit.occupies(from)
                    && super::scene::partial_contact(world, viewer, unit).is_none()
                    && !unit.tiles().any(|tile| stacks.contains(&tile))
                {
                    let ([x, y], _) = super::scene::symbol(unit);
                    (f32::from(to.x) + 0.5 - x).atan2(y - f32::from(to.y) - 0.5)
                } else {
                    bearing(from, to)
                };
                (id, angle)
            })
            .collect();
        // A visible rocket can be much slower than one tile per tick.
        // Take its direction from actual motion, without reading an
        // opponent's order or turning another unit stacked at the origin.
        let mut departures = BTreeMap::new();
        for (id, segment) in world.visible_departures(viewer, layer) {
            let from = segment.previous.tile;
            if let Some(pose) = self.units.get(&id)
                && (pose.pos == from
                    || world
                        .unit(id)
                        .is_some_and(|u| crate::terminal::fixed_defense(u) && u.occupies(from)))
                && tracked(segment)
            {
                let [x, y] = segment.current.fraction;
                let delta = |a: u16, b: u16, f: u16| {
                    f32::from(b) - f32::from(a) + f32::from(f) / 65536. - 0.5
                };
                let to = segment.current.tile;
                let dx = delta(from.x, to.x, x);
                let dy = delta(from.y, to.y, y);
                departures.insert(id, dx.atan2(-dy));
            }
        }
        self.units.retain(|&id, _| {
            world
                .unit(id)
                .is_some_and(|u| u.layer() == layer && world.visible_unit(viewer, u))
        });
        for u in world.visible_units_on(viewer, layer) {
            let pos = u.pos();
            let order = if u.player() == viewer {
                u.command()
            } else {
                None
            };
            let aim = if let Some(Command::Attack { target, .. }) = order {
                world
                    .unit(target)
                    .filter(|v| v.layer() == layer && world.visible_unit(viewer, v))
                    .map(|v| {
                        super::scene::partial_contact(world, viewer, v)
                            .unwrap_or_else(|| v.closest_tile(pos))
                    })
                    .filter(|&at| at != pos)
                    .map(|at| bearing(pos, at))
            } else {
                None
            };
            let shot = shots
                .get(&u.id())
                .copied()
                .or_else(|| departures.get(&u.id()).copied());
            let destination = match order {
                Some(
                    Command::Move { to, .. }
                    | Command::AttackMove { to, .. }
                    | Command::Patrol { to, .. }
                    | Command::Enter { to, .. },
                ) if pos != to => Some(to),
                _ => None,
            };
            let pose = self.units.entry(u.id()).or_insert_with(|| {
                // A vehicle first seen later may have moved. A fixed tower
                // can always start at its map bearing after a gap in sight.
                let hull = if let Some(to) = destination {
                    bearing(pos, to)
                } else if layer == Layer::Surface
                    && (u.building() == Some(Building::Tower)
                        || u.lc_kind().is_some()
                        || u.grid_kind().is_some()
                        || world.tick() == 0 && u.building().is_none())
                    && let Some(&angle) = models.and_then(|m| m.opening.get(&u.id()))
                {
                    placed_angle(angle)
                } else {
                    REST
                };
                Pose {
                    pos,
                    previous: None,
                    trail_sight: TrailSight::default(),
                    ground_seen: false,
                    health: None,
                    previous_facing: None,
                    motion: None,
                    course: hull,
                    destination,
                    facing: Facing {
                        hull,
                        turret: aim.unwrap_or(hull),
                    },
                }
            });
            // A remembered or partly visible structure can have a hidden
            // anchor even while its symbol is on screen.
            pose.ground_seen = !u.airborne() && scorch_ground(world, viewer, layer, pos);
            // A remembered LC3 emplacement can have a visible map symbol
            // even when none of its occupied cells is currently in sight.
            let in_sight = u.player() == viewer
                || u.building().is_none()
                || u.tiles().any(|at| world.visible_on(viewer, layer, at));
            pose.health = in_sight.then(|| {
                Health::observe(
                    pose.health,
                    u.player(),
                    u.hp(),
                    u.shield().map_or(0, |s| s.0),
                )
            });
            let moved = pose.pos != pos;
            let motion = motion_of(u, &stacks);
            let continuous = motion.is_some() && motion == pose.motion;
            // The interpolated symbol is also a click target. Its whole
            // step, including both corners of a diagonal, must stay in
            // sight on both frames. Otherwise draw only at the destination.
            let sight = motion.map(|_| TrailSight::sample(world, viewer, layer, pos));
            pose.previous = (moved
                && continuous
                && !stacks.contains(&pose.pos)
                && pose.trail_sight.covers(pose.pos, pos)
                && sight.is_some_and(|s| s.covers(pos, pose.pos)))
            .then_some(pose.pos);
            pose.trail_sight = sight.unwrap_or_default();
            if layer == Layer::Surface
                && !u.is_aircraft()
                && let Some(from) = pose.previous
            {
                if self.trails.len() == MAX_TRAILS {
                    self.trails.pop_front();
                }
                self.trails.push_back(Trail {
                    from,
                    to: pos,
                    age: 0,
                    ship: u.is_ship(),
                    carrier: u.is_carrier(),
                });
            }
            pose.motion = motion;
            self.moving |= pose.previous.is_some();
            if moved {
                pose.course = bearing(pose.pos, pos);
                pose.pos = pos;
            } else if let Some(to) = destination
                && destination != pose.destination
            {
                // Start turning on our own move order. Once a real step is
                // visible, its direction takes precedence over the destination.
                pose.course = bearing(pos, to);
            }
            pose.destination = destination;
            // Approximate the original 256-step turn scale. Follow an actual
            // volley immediately so the tracer always leaves an aimed gun.
            let f = &mut pose.facing;
            let mut start = *f;
            let turning = moved || f.hull != pose.course;
            f.hull = turn(f.hull, pose.course, TAU / 32.);
            f.turret = match (shot, aim) {
                (Some(a), _) => {
                    // Fire overrides aim at every sample, even while the
                    // hull continues turning under the gun.
                    start.turret = a;
                    a
                }
                (_, Some(a)) => turn(f.turret, a, TAU / 24.),
                _ if turning => turn(f.turret, f.hull, TAU / 24.),
                _ => f.turret,
            };
            pose.previous_facing =
                (continuous && (!moved || pose.previous.is_some()) && start != *f).then_some(start);
            self.moving |= pose.previous_facing.is_some();
        }
        self.trails.make_contiguous();
        self.moving |= !self.trails.is_empty();
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use moon2510::land::Land;
    use std::f32::consts::FRAC_PI_2;

    fn at(x: u16, y: u16) -> Pos {
        Pos { x, y }
    }

    #[test]
    fn placed_bearings_yield_to_orders_and_never_cross_sight_gaps() -> crate::Result<()> {
        let mut world = World::new(Land::flat(32, 32)?, 1);
        let (owner, enemy) = (Player(0), Player(1));
        let driver = world.spawn(owner, at(3, 8))?;
        let gunner = world.spawn(owner, at(5, 5))?;
        let factory = world.spawn_factory(owner, at(8, 8))?;
        let target = world.spawn(enemy, at(7, 5))?;
        let hidden = world.spawn(enemy, at(28, 28))?;
        world.enable_fog()?;
        world.issue(
            owner,
            Command::Move {
                unit: driver,
                to: at(3, 6),
            },
        )?;
        world.issue(
            owner,
            Command::Attack {
                unit: gunner,
                target,
            },
        )?;
        let mut models = crate::display::models::Models::default();
        models
            .opening
            .extend([(driver, 128), (gunner, 128), (factory, 0), (hidden, 64)]);
        let mut h = Headings::default();
        let layer = Layer::Surface;
        h.observe_placed(&world, owner, layer, Some(&models));
        assert_eq!(h.get(driver).hull, 0.);
        assert_eq!(
            h.get(gunner),
            Facing {
                hull: PI,
                turret: FRAC_PI_2
            }
        );
        assert_eq!(h.get(factory), Facing::default());
        assert!(!h.units.contains_key(&hidden));
        h.observe_placed(&world, enemy, layer, Some(&models));
        assert_eq!(h.get(hidden).hull, FRAC_PI_2);
        h.observe_placed(&world, owner, layer, Some(&models));
        assert!(!h.units.contains_key(&hidden));
        world.step()?;
        h.observe_placed(&world, enemy, layer, Some(&models));
        assert!(h.units.contains_key(&hidden));
        assert_eq!(h.get(hidden), Facing::default());
        Ok(())
    }

    #[test]
    fn ship_wake_fades_once_per_tick_and_only_in_its_own_view() -> crate::Result<()> {
        let mut w = crate::terminal::ship_fixture()?.world().clone();
        let viewer = Player(0);
        let layer = Layer::Surface;
        let from = at(12, 7);
        let to = at(13, 7);
        let unit = w.unit_at(from).unwrap().id();
        w.issue(viewer, Command::Move { unit, to })?;
        let mut h = Headings::default();
        h.observe(&w, viewer, layer);
        for _ in 0..32 {
            w.step()?;
            h.observe(&w, viewer, layer);
            if w.unit(unit).unwrap().pos() == to {
                break;
            }
        }
        assert!(h.trails(Player(1), w.tick(), layer).is_empty());
        assert!(h.trails(viewer, w.tick() + 1, layer).is_empty());
        assert!(h.trails(viewer, w.tick(), Layer::Tunnel).is_empty());
        for age in 0..TRAIL_TICKS {
            h.observe(&w, viewer, layer);
            assert_eq!(
                h.trails(viewer, w.tick(), layer),
                &[Trail {
                    from,
                    to,
                    age,
                    ship: true,
                    carrier: false
                }]
            );
            assert!(h.moving());
            w.step()?;
        }
        h.observe(&w, viewer, layer);
        assert!(h.trails(viewer, w.tick(), layer).is_empty());
        assert!(!h.moving());
        Ok(())
    }

    #[test]
    fn diagonal_motion_and_trails_require_continuous_sight_of_both_corners() -> crate::Result<()> {
        let viewer = Player(0);
        let enemy = Player(1);
        let layer = Layer::Surface;
        let from = at(12, 7);
        let to = at(11, 8);
        for (start, end) in [(3, 4), (4, 3), (4, 4)] {
            let mut w = World::new(Land::flat(32, 16)?, 1);
            w.spawn(viewer, at(4, 4))?;
            let spotter = w.spawn(viewer, at(8, start))?;
            let unit = w.spawn(enemy, from)?;
            w.enable_fog()?;
            let mut h = Headings::default();
            h.observe(&w, viewer, layer);
            w.issue(enemy, Command::Move { unit, to })?;
            for (i, y) in [end, 3, 4].into_iter().enumerate() {
                if w.unit(spotter).unwrap().pos().y != y {
                    w.issue(
                        viewer,
                        Command::Move {
                            unit: spotter,
                            to: at(8, y),
                        },
                    )?;
                }
                w.step()?;
                h.observe(&w, viewer, layer);
                assert_eq!(w.unit(unit).unwrap().pos(), to);
                assert!(w.visible(viewer, from) && w.visible(viewer, to));
                assert_eq!(w.visible(viewer, at(12, 8)), y == 4);
                let exists = h
                    .trails(viewer, w.tick(), layer)
                    .iter()
                    .any(|t| t.from == from);
                let continuous = i == 0 && start == 4 && end == 4;
                assert_eq!(exists, continuous);
                assert_eq!(h.offset(unit, 0.5) != [0.; 2], continuous);
            }
        }
        Ok(())
    }

    #[test]
    fn newest_trails_survive_in_unit_order_when_history_is_full() -> crate::Result<()> {
        let mut w = World::new(Land::flat(16, 16)?, 1);
        let viewer = Player(0);
        let layer = Layer::Surface;
        for y in [6, 3] {
            let unit = w.spawn(viewer, at(4, y))?;
            w.issue(viewer, Command::Move { unit, to: at(5, y) })?;
        }
        let mut h = Headings::default();
        h.observe(&w, viewer, layer);
        let old = Trail {
            from: at(1, 1),
            to: at(2, 1),
            age: 0,
            ship: false,
            carrier: false,
        };
        h.trails.resize(MAX_TRAILS, old);
        h.trails[0].age = 3;
        w.step()?;
        h.observe(&w, viewer, layer);
        let trails = h.trails(viewer, w.tick(), layer);
        assert_eq!(trails.len(), MAX_TRAILS);
        assert_eq!(trails[0].age, 1);
        assert_eq!(
            &trails[MAX_TRAILS - 2..],
            &[6, 3].map(|y| Trail {
                from: at(4, y),
                to: at(5, y),
                ..old
            })
        );
        Ok(())
    }

    #[test]
    fn stacked_impacts_stay_on_the_hit_half_even_when_the_stack_clears() -> crate::Result<()> {
        let mut w = World::new(Land::flat(32, 32)?, 1);
        let viewer = Player(0);
        let layer = Layer::Surface;
        let tile = at(4, 4);
        let unit = w.spawn(viewer, tile)?;
        w.spawn(Player(1), at(24, 24))?;
        w.enable_fog()?;
        let mut poses = Headings::default();
        poses.observe(&w, viewer, layer);
        let hit = ProjectileImpact {
            layer,
            tile,
            kind: ProjectileKind::Rocket,
            airborne: true,
        };
        let spark = Impact::observed(&w, viewer, layer, &hit).unwrap();
        assert_eq!((spark.offset, spark.scale), (-0.25, 0.5));
        poses.impacts.push(spark);
        poses
            .bursts
            .push(Burst::casualty(&w, viewer, layer, tile, true));
        assert_eq!(poses.bursts()[0].kind.survivor, Some(unit));
        let ground = ProjectileImpact {
            airborne: false,
            ..hit
        };
        let center = Impact::observed(&w, viewer, layer, &ground).unwrap();
        assert_eq!((center.offset, center.scale), (0., 1.));
        assert!(Impact::observed(&w, Player(1), layer, &hit).is_none());
        assert!(Impact::observed(&w, viewer, Layer::Tunnel, &hit).is_none());
        w.step()?;
        poses.observe(&w, viewer, layer);
        let [air] = poses.impacts() else {
            panic!("expected one spark")
        };
        assert_eq!((air.age, air.offset, air.scale), (1, -0.25, 0.5));
        for to in [at(5, 4), tile] {
            w.issue(viewer, Command::Move { unit, to })?;
            w.step()?;
            poses.observe(&w, viewer, layer);
            assert_eq!(w.unit(unit).unwrap().pos(), to);
            let burst = poses.bursts()[0];
            assert_eq!((burst.tile, burst.offset, burst.scale), (tile, -0.25, 0.5));
            assert_eq!(burst.kind.survivor, None);
        }
        Ok(())
    }

    #[test]
    fn opening_fog_over_a_moving_rocket_shows_no_previous_bearing() -> crate::Result<()> {
        let mut w = crate::terminal::ship_fixture()?.world().clone();
        let layer = Layer::Surface;
        let player = Player(0);
        let viewer = Player(2);
        let spotter = w.spawn(viewer, at(24, 3))?;
        w.enable_fog()?;
        let from = at(12, 7);
        let unit = w.unit_at(from).unwrap().id();
        let target = w.unit_at(at(19, 7)).unwrap().id();
        w.issue(player, Command::Attack { unit, target })?;
        let mut observer = Headings::default();
        let mut launcher = Headings::default();
        let mut launched = false;
        for _ in 0..100 {
            w.step()?;
            observer.observe(&w, viewer, layer);
            launcher.observe(&w, player, layer);
            let Some(shot) = w.projectile_segments().next() else {
                continue;
            };
            assert!(observer.projectiles(viewer, w.tick(), layer).is_empty());
            if !launched {
                assert_eq!(shot.previous, shot.current);
                w.issue(player, Command::Stop { unit })?;
                launched = true;
                continue;
            }
            // The player saw the launch and can follow even the very
            // first fractional step. The observer has seen nothing yet.
            assert_eq!(launcher.projectiles(player, w.tick(), layer), &[shot]);
            if shot.current.tile == at(16, 7) {
                break;
            }
        }
        let hidden = w.projectile_segments().next().unwrap().current;
        assert_eq!(hidden.tile, at(16, 7));
        assert!(!w.visible(viewer, hidden.tile));
        w.issue(
            viewer,
            Command::Move {
                unit: spotter,
                to: at(23, 3),
            },
        )?;
        w.step()?;
        observer.observe(&w, viewer, layer);
        let first = w.projectile_segments().next().unwrap();
        assert_eq!(first.previous, hidden);
        assert!(moving_shot(&w, viewer, layer, first));
        assert!(!w.visible(viewer, from));
        let [marker] = observer.projectiles(viewer, w.tick(), layer) else {
            panic!("expected one newly visible rocket")
        };
        assert_eq!(marker.current, first.current);
        assert_eq!(marker.previous, marker.current);
        assert!(observer.projectiles(player, w.tick(), layer).is_empty());
        assert!(
            observer
                .projectiles(viewer, w.tick(), Layer::Tunnel)
                .is_empty()
        );

        w.step()?;
        observer.observe(&w, viewer, layer);
        let next = w.projectile_segments().next().unwrap();
        assert_ne!(next.previous, next.current);
        assert_eq!(observer.projectiles(viewer, w.tick(), layer), &[next]);
        Ok(())
    }

    #[test]
    fn visible_rocket_hit_animates_five_ticks_without_revealing_its_origin() -> crate::Result<()> {
        let mut w = crate::terminal::ship_fixture()?.world().clone();
        let layer = Layer::Surface;
        let viewer = Player(2);
        let away = Player(3);
        let spotter = w.spawn(viewer, at(23, 3))?;
        w.spawn(away, at(31, 3))?;
        w.enable_fog()?;
        let from = at(12, 7);
        let hit = at(19, 7);
        assert!(!w.visible(viewer, from));
        assert!(w.visible(viewer, hit));
        assert!(!w.visible(away, hit));
        let unit = w.unit_at(from).unwrap().id();
        let target = w.unit_at(hit).unwrap().id();
        w.issue(Player(0), Command::Attack { unit, target })?;
        let mut local = Headings::default();
        let mut remote = Headings::default();
        for _ in 0..100 {
            local.observe(&w, viewer, layer);
            remote.observe(&w, away, layer);
            assert!(remote.impacts().is_empty());
            assert!(w.visible_departures(viewer, layer).next().is_none());
            assert!(w.visible_departures(away, layer).next().is_none());
            assert_eq!(remote.combat(&w, away, layer), None);
            if !w.projectile_impacts().is_empty() {
                break;
            }
            assert!(local.impacts().is_empty());
            if w.projectile_segments().next().is_some() && w.unit(unit).unwrap().command().is_some()
            {
                w.issue(Player(0), Command::Stop { unit })?;
            }
            w.step()?;
        }
        let spark = Impact {
            tile: hit,
            kind: ProjectileKind::Rocket,
            age: 0,
            offset: 0.,
            scale: 1.,
        };
        assert_eq!(local.impacts(), &[spark]);
        for (who, z) in [(Player(1), layer), (viewer, Layer::Tunnel)] {
            let mut changed = local.clone();
            changed.observe(&w, who, z);
            assert!(changed.impacts().is_empty());
        }
        let mut lost = local.clone();
        let mut hidden = w.clone();
        for x in [24, 23] {
            hidden.issue(
                viewer,
                Command::Move {
                    unit: spotter,
                    to: at(x, 3),
                },
            )?;
            hidden.step()?;
            assert_eq!(hidden.visible(viewer, hit), x == 23);
            lost.observe(&hidden, viewer, layer);
            assert!(lost.impacts().is_empty());
            assert_eq!(lost.combat(&hidden, viewer, layer), None);
        }
        let mut skipped = local.clone();
        skipped.observe(&hidden, viewer, layer);
        assert!(skipped.impacts().is_empty());
        assert_eq!(skipped.combat(&hidden, viewer, layer), None);
        for age in 0..5 {
            for _ in 0..2 {
                local.observe(&w, viewer, layer);
                assert_eq!(local.impacts(), &[Impact { age, ..spark }]);
                assert_eq!(local.combat(&w, viewer, layer), Some((hit, u64::from(age))));
                assert!(local.moving());
            }
            w.step()?;
        }
        local.observe(&w, viewer, layer);
        assert!(local.impacts().is_empty());
        assert!(!local.moving());
        assert_eq!(local.combat(&w, viewer, layer), Some((hit, 5)));
        Ok(())
    }

    #[test]
    fn casualties_require_consecutive_sight_and_fade_once_per_tick() -> crate::Result<()> {
        let mut w = World::new(Land::flat(32, 32)?, 17);
        let viewer = Player(0);
        let a = w.spawn(viewer, at(1, 1))?;
        let b = w.spawn(Player(1), at(2, 2))?;
        // A third player beyond the sight of either combatant.
        let remote = Player(2);
        w.spawn(remote, at(28, 28))?;
        w.spawn(viewer, at(6, 1))?;
        w.enable_fog()?;
        w.issue(viewer, Command::Attack { unit: a, target: b })?;
        w.issue(Player(1), Command::Attack { unit: b, target: a })?;

        let mut local = Headings::default();
        let mut away = Headings::default();
        for _ in 0..=32 {
            local.observe(&w, viewer, Layer::Surface);
            away.observe(&w, remote, Layer::Surface);
            assert!(away.bursts().is_empty());
            if !w.destructions().is_empty() {
                break;
            }
            w.step()?;
        }
        assert_eq!(local.bursts().len(), 2);
        let mut fresh = Headings::default();
        fresh.observe(&w, viewer, Layer::Surface);
        assert!(fresh.bursts().is_empty());
        let mut switched = local.clone();
        switched.observe(&w, viewer, Layer::Tunnel);
        assert!(switched.bursts().is_empty());
        switched.observe(&w, viewer, Layer::Surface);
        assert!(switched.bursts().is_empty());
        for age in 0..10 {
            for _ in 0..2 {
                local.observe(&w, viewer, Layer::Surface);
                assert!(
                    local
                        .bursts()
                        .iter()
                        .map(|b| (b.tile, b.age, b.offset, b.scale))
                        .eq([(at(1, 1), age, 0., 1.), (at(2, 2), age, 0., 1.)])
                );
            }
            w.step()?;
        }
        local.observe(&w, viewer, Layer::Surface);
        assert!(local.bursts().is_empty());
        Ok(())
    }

    #[test]
    fn scorches_require_a_witness_and_expire_without_extending_motion() -> crate::Result<()> {
        let mut w = World::new(Land::flat(32, 16)?, 17);
        let viewer = Player(0);
        let layer = Layer::Surface;
        let observer = w.spawn(viewer, at(4, 4))?;
        let tile = at(12, 4);
        let target = w.spawn(Player(2), tile)?;
        let shooter = w.spawn(Player(1), at(11, 4))?;
        w.enable_fog()?;
        w.issue(
            Player(1),
            Command::Attack {
                unit: shooter,
                target,
            },
        )?;
        let mut h = Headings::default();
        for _ in 0..=32 {
            h.observe(&w, viewer, layer);
            if !w.destructions().is_empty() {
                break;
            }
            assert!(h.scorches(viewer, w.tick(), layer).next().is_none());
            w.step()?;
        }
        assert!(h.scorches(viewer, w.tick(), layer).eq([(tile, 0)]));
        let mut fresh = Headings::default();
        fresh.observe(&w, viewer, layer);
        assert!(fresh.scorches(viewer, w.tick(), layer).next().is_none());
        for (who, z) in [(Player(1), layer), (viewer, Layer::Tunnel)] {
            assert!(h.scorches(who, w.tick(), z).next().is_none());
            let mut changed = h.clone();
            changed.observe(&w, who, z);
            changed.observe(&w, viewer, layer);
            assert!(changed.scorches(viewer, w.tick(), layer).next().is_none());
        }
        let mut uninterrupted = w.clone();
        let mut history = h.clone();
        for age in 0..SCORCH_TICKS {
            history.observe(&uninterrupted, viewer, layer);
            history.observe(&uninterrupted, viewer, layer);
            assert!(
                history
                    .scorches(viewer, uninterrupted.tick(), layer)
                    .eq([(tile, age)])
            );
            if age == SCORCH_TICKS - 1 {
                assert!(!history.moving());
            }
            uninterrupted.step()?;
        }
        history.observe(&uninterrupted, viewer, layer);
        assert!(
            history
                .scorches(viewer, uninterrupted.tick(), layer)
                .next()
                .is_none()
        );
        let mut skipped = h.clone();
        for x in [3, 4] {
            w.issue(
                viewer,
                Command::Move {
                    unit: observer,
                    to: at(x, 4),
                },
            )?;
            w.step()?;
            assert_eq!(w.visible(viewer, tile), x == 4);
            h.observe(&w, viewer, layer);
            assert!(h.scorches(viewer, w.tick(), layer).next().is_none());
        }
        skipped.observe(&w, viewer, layer);
        assert!(skipped.scorches(viewer, w.tick(), layer).next().is_none());
        Ok(())
    }

    #[test]
    fn scorch_history_replaces_tiles_and_evicts_the_oldest() -> crate::Result<()> {
        let mut h = Headings::default();
        for x in 0..MAX_SCORCHES as u16 {
            h.scorch(at(x, 0));
        }
        h.scorch(at(0, 0));
        h.scorch(at(0, 1));
        assert_eq!(h.scorches.len(), MAX_SCORCHES);
        assert_eq!(h.scorches.front(), Some(&(at(2, 0), 0)));
        assert_eq!(h.scorches.iter().filter(|s| s.0 == at(0, 0)).count(), 1);
        let w = World::new(Land::flat(16, 16)?, 1);
        assert!(!scorch_ground(&w, Player(0), Layer::Tunnel, at(4, 4)));
        let sea = crate::terminal::ship_fixture()?;
        assert!(!scorch_ground(
            sea.world(),
            Player(0),
            Layer::Surface,
            at(12, 7)
        ));
        Ok(())
    }

    #[test]
    fn a_diagonal_step_interpolates_once_and_redraws_do_not_reset_it() -> crate::Result<()> {
        let mut w = World::new(Land::flat(16, 16)?, 17);
        let player = Player(0);
        let unit = w.spawn(player, at(3, 8))?;
        let mut poses = Headings::default();
        poses.observe(&w, player, Layer::Surface);
        assert!(!poses.moving());
        w.issue(player, Command::Move { unit, to: at(4, 7) })?;
        w.step()?;
        assert_eq!(w.unit(unit).unwrap().pos(), at(4, 7));
        let saved = w.snapshot();
        for _ in 0..2 {
            poses.observe(&w, player, Layer::Surface);
            assert!(poses.moving());
            assert_eq!(poses.sample(unit, 0.), Facing::default());
            let halfway = poses.sample(unit, 0.5);
            // Northeast is half a turn from the resting pose, either way round.
            assert!((angle_delta(REST, halfway.hull).abs() - TAU / 64.).abs() < 0.00001);
            assert!((halfway.turret - halfway.hull).abs() < 0.00001);
            assert_eq!(poses.offset(unit, 0.), [-1., 1.]);
            assert_eq!(poses.offset(unit, 0.25), [-0.75, 0.75]);
            assert_eq!(poses.offset(unit, 1.), [0.; 2]);
            assert_eq!(poses.offset(unit, 1.5), [0.; 2]);
            assert_eq!(poses.offset(UnitId::new(99).unwrap(), 0.), [0.; 2]);
        }
        assert_eq!(w.snapshot(), saved);
        let before = poses.get(unit);
        w.step()?;
        poses.observe(&w, player, Layer::Surface);
        // The hull is still turning after reaching the adjacent cell.
        assert!(poses.moving());
        assert_eq!(poses.offset(unit, 0.), [0.; 2]);
        assert_eq!(poses.sample(unit, 0.), before);
        assert_ne!(poses.sample(unit, 0.5), before);
        for _ in 0..16 {
            w.step()?;
            poses.observe(&w, player, Layer::Surface);
        }
        assert!(!poses.moving());
        Ok(())
    }

    #[test]
    fn both_axes_take_the_short_arc_and_settle_without_replaying() -> crate::Result<()> {
        let mut w = World::new(Land::flat(16, 16)?, 17);
        let player = Player(0);
        let unit = w.spawn(player, at(4, 4))?;
        let mut poses = Headings::default();
        poses.observe(&w, player, Layer::Surface);
        let pose = poses.units.get_mut(&unit).unwrap();
        pose.facing = Facing {
            hull: PI - 0.04,
            turret: PI - 0.08,
        };
        pose.course = -PI + 0.04;
        let start = pose.facing;
        w.step()?;
        poses.observe(&w, player, Layer::Surface);
        let end = poses.get(unit);
        assert!(poses.moving());
        assert_eq!(poses.sample(unit, -1.), start);
        assert_eq!(poses.sample(unit, 0.), start);
        assert_eq!(
            poses.sample(UnitId::new(99).unwrap(), 0.5),
            Facing::default()
        );
        let half = poses.sample(unit, 0.5);
        assert!((half.hull - PI).abs() < 0.00001);
        assert!((half.turret - (PI - 0.02)).abs() < 0.00001);
        for phase in [1., 2., f32::INFINITY, f32::NAN] {
            assert_eq!(poses.sample(unit, phase), end);
        }
        poses.settle();
        poses.observe(&w, player, Layer::Surface);
        assert!(!poses.moving());
        assert_eq!(poses.sample(unit, 0.), end);
        Ok(())
    }

    #[test]
    fn turret_snaps_on_fire_then_animates_retargeting_during_reload() -> crate::Result<()> {
        let mut w = World::new(Land::flat(16, 16)?, 17);
        let me = Player(0);
        let unit = w.spawn(me, at(5, 5))?;
        let north = w.spawn(Player(1), at(5, 3))?;
        let east = w.spawn(Player(1), at(7, 5))?;
        let mut poses = Headings::default();
        poses.observe(&w, me, Layer::Surface);
        w.issue(
            me,
            Command::Attack {
                unit,
                target: north,
            },
        )?;
        w.step()?;
        poses.observe(&w, me, Layer::Surface);
        assert_eq!(w.shots(), &[(at(5, 5), at(5, 3))]);
        for phase in [0., 1. / 3., 2. / 3., 1.] {
            assert_eq!(poses.sample(unit, phase).turret, 0.);
        }
        w.issue(me, Command::Attack { unit, target: east })?;
        w.step()?;
        poses.observe(&w, me, Layer::Surface);
        assert!(w.shots().is_empty());
        assert!(poses.moving());
        assert_eq!(poses.sample(unit, 0.).turret, 0.);
        let half = poses.sample(unit, 0.5);
        assert_eq!(half.hull, REST);
        assert!((half.turret - TAU / 48.).abs() < 0.00001);
        Ok(())
    }

    #[test]
    fn visible_departure_snaps_an_enemy_launcher_without_reading_its_order() -> crate::Result<()> {
        let mut w = crate::terminal::ship_fixture()?.world().clone();
        let layer = Layer::Surface;
        let viewer = Player(1);
        let unit = w.unit_at(at(12, 7)).unwrap().id();
        let target = w.unit_at(at(19, 7)).unwrap().id();
        let mut poses = Headings::default();
        poses.observe(&w, viewer, layer);
        w.issue(Player(0), Command::Attack { unit, target })?;
        for _ in 0..100 {
            w.step()?;
            poses.observe(&w, viewer, layer);
            if w.visible_departures(viewer, layer)
                .any(|(id, s)| id == unit && moving_shot(&w, viewer, layer, s))
            {
                for phase in [0., 0.5, 1.] {
                    assert!((poses.sample(unit, phase).turret - FRAC_PI_2).abs() < 0.001);
                }
                return Ok(());
            }
            assert_eq!(poses.sample(unit, 0.5), Facing::default());
        }
        panic!("missing visible projectile departure")
    }

    #[test]
    fn jumps_owner_changes_and_buildings_do_not_interpolate() -> crate::Result<()> {
        let me = Player(0);
        let mut first = World::new(Land::flat(16, 16)?, 17);
        let id = first.spawn(me, at(3, 8))?;
        for (owner, x, building) in [(me, 5, false), (Player(1), 4, false), (me, 4, true)] {
            let mut next = World::new(first.land().clone(), 17);
            let next_id = if building {
                next.spawn_factory(owner, at(x, 8))?
            } else {
                next.spawn(owner, at(x, 8))?
            };
            assert_eq!(next_id, id);
            next.spawn(me, at(12, 12))?;
            next.step()?;
            let mut poses = Headings::default();
            poses.observe(&first, me, Layer::Surface);
            poses.observe(&next, me, Layer::Surface);
            assert!(poses.units.contains_key(&id));
            assert!(!poses.moving());
            assert!(poses.trails(me, next.tick(), Layer::Surface).is_empty());
            assert_eq!(poses.offset(id, 0.), [0.; 2]);
            assert_eq!(poses.sample(id, 0.), poses.get(id));
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_visible_stack_excludes_both_occupants_from_motion() -> crate::Result<()> {
        let path = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
        let data = crate::Archive::open(&path)?;
        let (game, plane, tank) = crate::terminal::aircraft_stack(&data, false)?;
        let world = game.world();
        let mut poses = Headings::default();
        poses.observe(world, Player(1), Layer::Surface);
        let aircraft = world.unit(plane).unwrap();
        let hit = ProjectileImpact {
            tile: aircraft.pos(),
            layer: Layer::Surface,
            kind: ProjectileKind::Rocket,
            airborne: true,
        };
        for (airborne, offset) in [(true, -0.25), (false, 0.25)] {
            let event = ProjectileImpact { airborne, ..hit };
            let spark = Impact::observed(world, Player(1), Layer::Surface, &event).unwrap();
            assert_eq!((spark.offset, spark.scale), (offset, 0.5));
        }
        for id in [plane, tank] {
            let unit = world.unit(id).unwrap();
            assert_eq!(poses.units[&id].motion, None);
            assert_eq!(
                motion_of(unit, &BTreeSet::new()),
                Some((Player(1), unit.altitude()))
            );
        }
        Ok(())
    }

    #[test]
    fn movement_history_resets_on_seeks_viewer_and_layer_changes() -> crate::Result<()> {
        let player = Player(0);
        let mut w = World::new(Land::flat(16, 16)?, 17);
        let unit = w.spawn(player, at(3, 8))?;
        w.spawn(Player(1), at(14, 14))?;
        w.issue(player, Command::Move { unit, to: at(4, 8) })?;
        let start = w.clone();
        let mut poses = Headings::default();
        poses.observe(&start, player, Layer::Surface);
        let mut skipped = poses.clone();
        w.step()?;
        poses.observe(&w, player, Layer::Surface);
        assert!(poses.moving());
        assert_eq!(poses.trails(player, w.tick(), Layer::Surface).len(), 1);
        for (frame, viewer, layer) in [
            (&start, player, Layer::Surface),
            (&w, Player(1), Layer::Surface),
            (&w, player, Layer::Tunnel),
        ] {
            let mut reset = poses.clone();
            reset.observe(frame, viewer, layer);
            assert!(!reset.moving());
            assert!(reset.trails(viewer, frame.tick(), layer).is_empty());
            assert_eq!(reset.offset(unit, 0.), [0.; 2]);
            assert_eq!(reset.sample(unit, 0.), reset.get(unit));
        }
        w.step()?;
        skipped.observe(&w, player, Layer::Surface);
        assert!(!skipped.moving());
        assert_eq!(skipped.offset(unit, 0.), [0.; 2]);
        assert_eq!(skipped.sample(unit, 0.), skipped.get(unit));
        Ok(())
    }

    #[test]
    fn gunfire_lights_only_observed_hits_and_never_relit_by_fog() {
        let mut h = Headings::default();
        let (gun, target, unseen) = (at(3, 5), at(4, 5), at(5, 5));
        let visible = |tile| tile != unseen;
        let hits = [
            (gun, target, None),
            (gun, target, None),
            (gun, unseen, None),
        ];
        h.observe_direct_hits(hits.into_iter(), visible);
        assert!(h.direct_lights().eq([(target, 0, None)]));
        h.observe_direct_hits([(unseen, target, None)].into_iter(), visible);
        assert!(h.direct_lights().eq([(target, 1, None)]));
        h.observe_direct_hits(std::iter::empty(), |tile| tile != target);
        h.observe_direct_hits(std::iter::empty(), |_| true);
        assert!(h.direct_lights().next().is_none());
    }

    #[test]
    fn hidden_rays_cannot_recolor_or_extend_a_visible_beam_hit() {
        let mut h = Headings::default();
        let (from, target, hidden) = (at(3, 5), at(4, 5), at(5, 5));
        let visible = |tile| tile != hidden;
        let unseen = (hidden, target, Some(Beam::Thermal));
        let shots = [
            (from, hidden, Some(Beam::Thermal)),
            (from, target, None),
            (from, target, Some(Beam::Electric)),
            unseen,
        ];
        assert_eq!(
            h.observe_direct_hits(shots.into_iter(), visible),
            Some(target)
        );
        assert_eq!(h.afterglows().next(), None);
        for age in 1..=4 {
            assert_eq!(h.observe_direct_hits([unseen].into_iter(), visible), None);
            let glow = (age < 4).then_some((target, age, Some(Beam::Electric)));
            assert!(h.afterglows().eq(glow));
        }
    }

    #[test]
    fn shield_loss_renews_the_hit_window_but_recharge_does_not() {
        let owner = Player(0);
        let seen = Health::observe(None, owner, 80, 20);
        assert_eq!(seen.hit_ticks, 0);
        let hit = Health::observe(Some(seen), owner, 80, 10);
        assert_eq!(hit.hit_ticks, 60);
        let rising = Health::observe(Some(hit), owner, 80, 11);
        assert_eq!(rising.hit_ticks, 59);
        let again = Health::observe(Some(rising), owner, 81, 10);
        assert_eq!(again.hit_ticks, 60);
        let captured = Health::observe(Some(again), Player(1), 75, 0);
        assert_eq!(captured.hit_ticks, 0);
        assert_eq!(seen.shield_flash, None);
        assert_eq!(hit.shield_flash, Some((0, false)));
        assert_eq!(rising.shield_flash, Some((1, false)));
        assert_eq!(again.shield_flash, Some((0, false)));
        assert_eq!(captured.shield_flash, None);
        let mut flat = Health::observe(Some(again), owner, 78, 0);
        for age in 0..6 {
            assert_eq!(flat.shield_flash, Some((age, true)));
            flat = Health::observe(Some(flat), owner, 77 - u16::from(age), u16::from(age) + 1);
        }
        assert_eq!(flat.shield_flash, None);
        assert_eq!(flat.hit_ticks, 60);
    }

    #[test]
    fn combat_alert_needs_both_ends_of_the_shot_and_expires_on_sight_loss() -> crate::Result<()> {
        let mut world = World::new(Land::flat(48, 16)?, 4);
        let me = Player(0);
        let viewer = world.spawn(me, at(4, 4))?;
        let shooter = world.spawn(Player(1), at(11, 4))?;
        let target = world.spawn(Player(2), at(12, 4))?;
        world.spawn(Player(3), at(1, 4))?;
        world.spawn(Player(4), at(22, 4))?;
        world.enable_fog()?;
        world.issue(
            Player(1),
            Command::Attack {
                unit: shooter,
                target,
            },
        )?;
        let mut h = Headings::default();
        h.observe(&world, me, Layer::Surface);
        assert!(!h.recently_hit(target));
        world.step()?;
        h.observe(&world, me, Layer::Surface);
        assert!(h.recently_hit(target));
        assert!(!h.recently_hit(shooter));
        assert_eq!(h.combat(&world, me, Layer::Surface), Some((at(12, 4), 0)));
        assert_eq!(h.combat(&world, me, Layer::Tunnel), None);
        let mut hidden = Headings::default();
        hidden.observe(&world, Player(3), Layer::Surface);
        assert!(world.visible(Player(3), at(11, 4)));
        assert!(!world.visible(Player(3), at(12, 4)));
        assert_eq!(hidden.combat(&world, Player(3), Layer::Surface), None);
        assert!(hidden.direct_hits.is_empty());
        hidden.observe(&world, Player(4), Layer::Surface);
        assert!(!world.visible(Player(4), at(11, 4)));
        assert!(world.visible(Player(4), at(12, 4)));
        assert!(!hidden.recently_hit(target));
        assert!(hidden.direct_hits.is_empty());
        assert_eq!(h.afterglows().count(), 0);
        world.issue(Player(1), Command::Stop { unit: shooter })?;
        world.step()?;
        h.observe(&world, me, Layer::Surface);
        assert_eq!(h.combat(&world, me, Layer::Surface), Some((at(12, 4), 1)));
        assert_eq!(h.afterglows().collect::<Vec<_>>(), [(at(12, 4), 1, None)]);
        let mut changed = h.clone();
        changed.observe(&world, Player(1), Layer::Surface);
        assert!(changed.direct_hits.is_empty());
        assert!(!changed.recently_hit(target));
        let mut switched = h.clone();
        switched.observe(&world, me, Layer::Tunnel);
        switched.observe(&world, me, Layer::Surface);
        assert!(!switched.recently_hit(target));
        let mut uninterrupted = world.clone();
        let mut skipped = h.clone();
        let mut history = h.clone();
        for age in 2..=60 {
            uninterrupted.step()?;
            history.observe(&uninterrupted, me, Layer::Surface);
            if age == 3 {
                skipped.observe(&uninterrupted, me, Layer::Surface);
                assert!(skipped.direct_hits.is_empty());
                assert!(!skipped.recently_hit(target));
            }
            // Repainting a tick must not age a hit twice.
            history.observe(&uninterrupted, me, Layer::Surface);
            assert_eq!(history.recently_hit(target), age < 60);
            assert_eq!(
                history.afterglows().next(),
                (age < 4).then_some((at(12, 4), age, None))
            );
        }
        assert_eq!(history.combat(&uninterrupted, me, Layer::Surface), None);
        // A newer alert must not mask a sight gap at the older tile.
        let mut multiple = h.clone();
        multiple.remember_alert(at(11, 4), world.tick());
        multiple.remember_alert(at(11, 4), world.tick());
        assert_eq!(
            multiple.combat_history(&world, me, Layer::Surface).count(),
            2
        );
        for x in [3, 4] {
            world.issue(
                me,
                Command::Move {
                    unit: viewer,
                    to: at(x, 4),
                },
            )?;
            world.step()?;
            h.observe(&world, me, Layer::Surface);
            multiple.observe(&world, me, Layer::Surface);
            assert!(
                multiple
                    .combat_history(&world, me, Layer::Surface)
                    .map(|(at, _)| at)
                    .eq([at(11, 4)])
            );
            assert_eq!(h.combat(&world, me, Layer::Surface), None);
            assert!(h.direct_hits.is_empty());
            assert!(!h.recently_hit(target));
        }
        Ok(())
    }

    #[test]
    fn a_visible_enemy_cannot_slide_back_into_fog() -> crate::Result<()> {
        let (me, other) = (Player(0), Player(1));
        let mut w = World::new(Land::flat(32, 16)?, 1);
        let scout = w.spawn(me, at(4, 4))?;
        let foe = w.spawn(other, at(12, 4))?;
        w.enable_fog()?;
        let mut poses = Headings::default();
        poses.observe(&w, me, Layer::Surface);
        assert!(w.visible(me, at(12, 4)));
        // Both cross west into a new vision cell. The enemy remains
        // visible, but its previous cell is now remembered terrain.
        for (player, unit, x) in [(me, scout, 3), (other, foe, 11)] {
            w.issue(player, Command::Move { unit, to: at(x, 4) })?;
        }
        w.step()?;
        assert!(!w.visible(me, at(12, 4)));
        assert_eq!(w.unit(foe).unwrap().pos(), at(11, 4));
        poses.observe(&w, me, Layer::Surface);
        assert!(poses.units.contains_key(&foe));
        assert_eq!(poses.offset(foe, 0.), [0.; 2]);
        assert_eq!(poses.sample(foe, 0.), poses.get(foe));
        assert_eq!(poses.offset(scout, 0.), [1., 0.]);
        Ok(())
    }

    #[test]
    fn visible_move_and_fire_have_separate_axes_and_ignore_redraws() {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 17);
        let me = Player(0);
        let unit = w.spawn(me, at(3, 8)).unwrap();
        let foe = w.spawn(Player(1), at(12, 6)).unwrap();
        let mut poses = Headings::default();
        poses.observe(&w, me, Layer::Surface);
        w.issue(
            me,
            Command::Move {
                unit,
                to: at(12, 8),
            },
        )
        .unwrap();
        for _ in 0..16 {
            w.step().unwrap();
            let saved = w.snapshot();
            poses.observe(&w, me, Layer::Surface);
            let f = poses.get(unit);
            poses.observe(&w, me, Layer::Surface);
            assert_eq!(f, poses.get(unit));
            assert_eq!(w.snapshot(), saved);
        }
        assert_eq!(poses.get(unit).hull, FRAC_PI_2);
        w.issue(me, Command::Attack { unit, target: foe }).unwrap();
        w.step().unwrap();
        poses.observe(&w, me, Layer::Surface);
        assert_eq!(w.shots(), &[(at(12, 8), at(12, 6))]);
        assert_eq!(
            poses.get(unit),
            Facing {
                hull: FRAC_PI_2,
                turret: 0.
            }
        );
        let restored = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        let mut fresh = Headings::default();
        fresh.observe(&restored, me, Layer::Surface);
        assert_eq!(fresh.get(unit).turret, 0.);
        assert_eq!(fresh.get(unit).hull, REST);
    }

    #[test]
    fn a_patrol_only_reveals_its_initial_bearing_to_its_owner() -> crate::Result<()> {
        let mut w = World::new(Land::flat(32, 32)?, 17);
        let owner = Player(0);
        let unit = w.spawn(owner, at(3, 8))?;
        w.spawn(Player(1), at(12, 6))?;
        w.issue(owner, Command::Patrol { unit, to: at(7, 8) })?;
        let mut poses = Headings::default();
        poses.observe(&w, owner, Layer::Surface);
        assert_eq!(poses.get(unit).hull, FRAC_PI_2);
        poses.observe(&w, Player(1), Layer::Surface);
        assert!(poses.units.contains_key(&unit));
        assert_eq!(poses.get(unit), Facing::default());
        Ok(())
    }

    #[test]
    fn only_the_owner_can_see_the_current_waypoint_bearing() -> crate::Result<()> {
        let mut w = World::new(Land::flat(32, 32)?, 17);
        let owner = Player(0);
        let unit = w.spawn(owner, at(3, 8))?;
        w.spawn(Player(1), at(24, 24))?;
        let first = at(4, 8);
        for to in [first, at(4, 5)] {
            w.issue(owner, Command::Waypoint { unit, to })?;
        }
        let mut poses = Headings::default();
        poses.observe(&w, owner, Layer::Surface);
        assert_eq!(poses.get(unit).hull, FRAC_PI_2);
        poses.observe(&w, Player(1), Layer::Surface);
        assert!(poses.units.contains_key(&unit));
        assert_eq!(poses.get(unit), Facing::default());
        for _ in 0..16 {
            w.step()?;
            if w.unit(unit).unwrap().pos() == first {
                break;
            }
        }
        poses.observe(&w, owner, Layer::Surface);
        assert_eq!(poses.get(unit).hull, 0.);
        Ok(())
    }

    #[test]
    fn hidden_enemy_and_unseen_destination_do_not_affect_pose() {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 1);
        let (me, other) = (Player(0), Player(1));
        let unit = w.spawn(me, at(4, 4)).unwrap();
        let foe = w.spawn(other, at(15, 4)).unwrap();
        w.enable_fog().unwrap();
        w.issue(
            other,
            Command::Attack {
                unit: foe,
                target: unit,
            },
        )
        .unwrap();
        let mut poses = Headings::default();
        poses.observe(&w, me, Layer::Surface);
        // The enemy is in sight. Its aim stays private until it fires.
        assert!(poses.units.contains_key(&foe));
        assert_eq!(poses.get(foe), Facing::default());
        w.issue(
            other,
            Command::Move {
                unit: foe,
                to: at(16, 4),
            },
        )
        .unwrap();
        w.step().unwrap();
        poses.observe(&w, me, Layer::Surface);
        assert!(!poses.units.contains_key(&foe));
        assert!(!poses.moving());
        w.issue(
            other,
            Command::Move {
                unit: foe,
                to: at(7, 4),
            },
        )
        .unwrap();
        w.step().unwrap();
        poses.observe(&w, me, Layer::Surface);
        assert!(poses.units.contains_key(&foe));
        assert_eq!(poses.get(foe), Facing::default());
        assert!(!poses.moving());
        assert_eq!(poses.offset(foe, 0.), [0.; 2]);
        assert_eq!(poses.sample(foe, 0.), Facing::default());
    }

    #[test]
    fn a_same_tick_factory_launch_keeps_its_own_heading_and_full_size() -> crate::Result<()> {
        let (owner, enemy, remote) = (Player(0), Player(1), Player(2));
        let layer = Layer::Surface;
        let mut w = World::new(Land::flat(32, 32)?, 17);
        let factory = w.spawn_factory(owner, at(5, 5))?;
        let exit = at(5, 4);
        let old = w.spawn(owner, exit)?;
        let target = w.spawn(enemy, at(5, 2))?;
        let mut attackers = vec![target];
        for pos in [at(4, 3), at(6, 3), at(4, 4), at(6, 4)] {
            attackers.push(w.spawn(enemy, pos)?);
        }
        w.spawn(remote, at(28, 28))?;
        w.enable_fog()?;
        w.issue(owner, Command::Produce { unit: factory })?;
        for _ in 1..w.vehicle_ticks(factory) {
            w.step()?;
        }
        let mut views = [owner, enemy, remote].map(|viewer| {
            let mut h = Headings::default();
            h.observe(&w, viewer, layer);
            (viewer, h)
        });
        // Both sides fire before casualties. The replacement uses the
        // newly vacated north exit later in the very same tick.
        w.issue(owner, Command::Attack { unit: old, target })?;
        for unit in attackers {
            w.issue(enemy, Command::Attack { unit, target: old })?;
        }
        w.step()?;
        assert_eq!(
            w.visual_shots_with_source(layer).find(|s| s.1 == exit),
            Some((old, exit, at(5, 2), None))
        );
        assert!(w.unit(old).is_none());
        let new = w.unit_at(exit).unwrap();
        assert_ne!(new.id(), old);
        assert_eq!(new.player(), owner);
        for (viewer, h) in &mut views {
            h.observe(&w, *viewer, layer);
            if *viewer == remote {
                assert!(!w.visible(*viewer, exit));
                assert!(h.bursts().is_empty());
                assert!(!h.units.contains_key(&new.id()));
                continue;
            }
            assert_eq!(h.get(target).turret, bearing(at(5, 2), exit));
            assert!(h.units.contains_key(&new.id()));
            assert_eq!(h.get(new.id()), Facing::default());
            assert_eq!(h.sample(new.id(), 0.), Facing::default());
            assert_eq!(
                h.bursts(),
                &[Burst {
                    tile: exit,
                    kind: Casualty { survivor: None },
                    age: 0,
                    offset: 0.,
                    scale: 1.,
                }]
            );
        }
        Ok(())
    }
}
