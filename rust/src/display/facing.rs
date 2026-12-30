//! Movement, bursts and headings come from presented frames only. No command,
//! save, replay or network packet carries this presentation history.
use moon2510::mission::Layer;
use moon2510::world::{Command, Player, Pos, Unit, UnitId, World};
use std::{
    collections::{BTreeMap, BTreeSet},
    f32::consts::{FRAC_PI_4, PI, TAU},
};

// The tactical map looks down at 44.44 degrees. The original default mesh
// view points southwest. Positive headings turn clockwise from map north.
pub(super) const SIN: f32 = 0.70016196;
pub(super) const COS: f32 = 0.7139841;
const REST: f32 = -3. * FRAC_PI_4;

#[derive(Clone, Copy, Debug, PartialEq)]
pub(super) struct Facing {
    pub hull: f32,
    pub turret: f32,
}

impl Default for Facing {
    fn default() -> Self {
        Self {
            hull: REST,
            turret: REST,
        }
    }
}

#[derive(Clone)]
struct Pose {
    pos: Pos,
    previous: Option<Pos>,
    // Owner and altitude, only when the symbol can move at full size.
    motion: Option<(Player, u8)>,
    course: f32,
    destination: Option<Pos>,
    facing: Facing,
}

#[derive(Clone, Default)]
pub(super) struct Headings {
    last: Option<(Player, u64, Layer)>,
    units: BTreeMap<UnitId, Pose>,
    moving: bool,
    bursts: Vec<(Pos, u8)>,
    combat: Option<(Pos, u64)>,
}

fn bearing(from: Pos, to: Pos) -> f32 {
    let dx = f32::from(to.x) - f32::from(from.x);
    let dy = f32::from(to.y) - f32::from(from.y);
    // Undo the camera's foreshortening so a diagonal barrel points at
    // the correct map tile on the flat tactical grid.
    (dx * SIN).atan2(-dy)
}

fn turn(from: f32, to: f32, rate: f32) -> f32 {
    let delta = (to - from + PI).rem_euclid(TAU) - PI;
    if delta.abs() <= rate {
        to
    } else {
        from + delta.signum() * rate
    }
}

pub(super) fn seen(world: &World, player: Player, layer: Layer, pos: Pos) -> bool {
    world.visible_on(player, layer, pos) || world.visible_unit_at_on(player, layer, pos).is_some()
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

impl Headings {
    // Like bursts, a marker cannot return after a gap in sight. Keep
    // the original tile even if the target moves after the shot.
    pub fn combat(&self, w: &World, player: Player, layer: Layer) -> Option<(Pos, u64)> {
        if self.last != Some((player, w.tick(), layer)) {
            return None;
        }
        let (at, tick) = self.combat?;
        let age = w.tick().checked_sub(tick)?;
        (age < 60 && w.visible_on(player, layer, at)).then_some((at, age))
    }

    pub fn bursts(&self) -> &[(Pos, u8)] {
        &self.bursts
    }

    // Changing speed restarts the tick deadline. Do not replay the
    // current step if the player returns to normal speed mid-turn.
    pub fn settle(&mut self) {
        self.moving = false;
        for pose in self.units.values_mut() {
            pose.previous = None;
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

    pub fn observe(&mut self, world: &World, viewer: Player, layer: Layer) {
        let now = (viewer, world.tick(), layer);
        if self.last == Some(now) {
            return;
        }
        // Never infer motion across a save load, a seek or a visibility gap.
        if self.last.is_none_or(|(who, t, z)| {
            z != layer || who != viewer || t.checked_add(1) != Some(now.1)
        }) {
            self.units.clear();
            self.bursts.clear();
            self.combat = None;
        }
        // A missing unit could have entered fog, changed layers or been
        // sold. Require both a combat event and a visible previous pose.
        // A burst that leaves sight cannot return when the tile reopens.
        self.bursts.retain_mut(|(at, age)| {
            *age += 1;
            *age < 10 && world.visible_on(viewer, layer, *at)
        });
        for &(id, z, at) in world.destructions() {
            if z == layer && self.units.contains_key(&id) && world.visible_on(viewer, layer, at) {
                self.bursts.push((at, 0));
            }
        }
        self.last = Some(now);
        if let Some(&(_, at)) = world.shots_on(layer).iter().find(|&&(from, to)| {
            world.visible_on(viewer, layer, from) && world.visible_on(viewer, layer, to)
        }) {
            self.combat = Some((at, world.tick()));
        } else if self.combat(world, viewer, layer).is_none() {
            self.combat = None;
        }
        self.moving = false;
        let stacks = stacks(world, viewer, layer);
        let shots: BTreeMap<_, _> = world
            .shots_on(layer)
            .iter()
            .copied()
            .filter(|&(from, to)| {
                // Shot events identify tiles only. Never rotate both occupants
                // of a stack based on one unit's shot.
                from != to
                    && seen(world, viewer, layer, from)
                    && seen(world, viewer, layer, to)
                    && !stacks.contains(&from)
            })
            .collect();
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
                    .map(|v| v.closest_tile(pos))
                    .filter(|&at| at != pos)
                    .map(|at| bearing(pos, at))
            } else {
                None
            };
            let shot = if shots.is_empty() {
                None
            } else {
                u.tiles()
                    .find_map(|at| shots.get(&at).map(|&to| bearing(at, to)))
            };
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
                let hull = destination.map_or(REST, |to| bearing(pos, to));
                Pose {
                    pos,
                    previous: None,
                    motion: None,
                    course: hull,
                    destination,
                    facing: Facing {
                        hull,
                        turret: aim.unwrap_or(hull),
                    },
                }
            });
            let moved = pose.pos != pos;
            let motion = motion_of(u, &stacks);
            // A visible unit may have just crossed the edge of a moving
            // sight radius. Never draw it back into a now-hidden tile.
            pose.previous = (moved
                && motion.is_some()
                && motion == pose.motion
                && pose.pos.x.abs_diff(pos.x) <= 1
                && pose.pos.y.abs_diff(pos.y) <= 1
                && !stacks.contains(&pose.pos)
                && world.visible_on(viewer, layer, pose.pos))
            .then_some(pose.pos);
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
            let turning = moved || f.hull != pose.course;
            f.hull = turn(f.hull, pose.course, TAU / 32.);
            f.turret = match (shot, aim) {
                (Some(a), _) => a,
                (_, Some(a)) => turn(f.turret, a, TAU / 24.),
                _ if turning => turn(f.turret, f.hull, TAU / 24.),
                _ => f.turret,
            };
        }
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
                assert_eq!(local.bursts(), &[(at(1, 1), age), (at(2, 2), age)]);
            }
            w.step()?;
        }
        local.observe(&w, viewer, Layer::Surface);
        assert!(local.bursts().is_empty());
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
            assert_eq!(poses.offset(unit, 0.), [-1., 1.]);
            assert_eq!(poses.offset(unit, 0.25), [-0.75, 0.75]);
            assert_eq!(poses.offset(unit, 1.), [0.; 2]);
            assert_eq!(poses.offset(unit, 1.5), [0.; 2]);
            assert_eq!(poses.offset(UnitId::new(99).unwrap(), 0.), [0.; 2]);
        }
        assert_eq!(w.snapshot(), saved);
        w.step()?;
        poses.observe(&w, player, Layer::Surface);
        assert!(!poses.moving());
        assert_eq!(poses.offset(unit, 0.), [0.; 2]);
        Ok(())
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
            assert_eq!(poses.offset(id, 0.), [0.; 2]);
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
        for (frame, viewer, layer) in [
            (&start, player, Layer::Surface),
            (&w, Player(1), Layer::Surface),
            (&w, player, Layer::Tunnel),
        ] {
            let mut reset = poses.clone();
            reset.observe(frame, viewer, layer);
            assert!(!reset.moving());
            assert_eq!(reset.offset(unit, 0.), [0.; 2]);
        }
        w.step()?;
        skipped.observe(&w, player, Layer::Surface);
        assert!(!skipped.moving());
        assert_eq!(skipped.offset(unit, 0.), [0.; 2]);
        Ok(())
    }

    #[test]
    fn combat_alert_needs_both_ends_of_the_shot_and_expires_on_sight_loss() -> crate::Result<()> {
        let mut world = World::new(Land::flat(48, 16)?, 4);
        let me = Player(0);
        let viewer = world.spawn(me, at(4, 4))?;
        let shooter = world.spawn(Player(1), at(11, 4))?;
        let target = world.spawn(Player(2), at(12, 4))?;
        world.spawn(Player(3), at(1, 4))?;
        world.enable_fog()?;
        world.issue(
            Player(1),
            Command::Attack {
                unit: shooter,
                target,
            },
        )?;
        world.step()?;
        let mut h = Headings::default();
        h.observe(&world, me, Layer::Surface);
        assert_eq!(h.combat(&world, me, Layer::Surface), Some((at(12, 4), 0)));
        assert_eq!(h.combat(&world, me, Layer::Tunnel), None);
        let mut hidden = Headings::default();
        hidden.observe(&world, Player(3), Layer::Surface);
        assert!(world.visible(Player(3), at(11, 4)));
        assert!(!world.visible(Player(3), at(12, 4)));
        assert_eq!(hidden.combat(&world, Player(3), Layer::Surface), None);
        world.issue(Player(1), Command::Stop { unit: shooter })?;
        world.step()?;
        h.observe(&world, me, Layer::Surface);
        assert_eq!(h.combat(&world, me, Layer::Surface), Some((at(12, 4), 1)));
        let mut uninterrupted = world.clone();
        let mut history = h.clone();
        for _ in 1..60 {
            uninterrupted.step()?;
            history.observe(&uninterrupted, me, Layer::Surface);
        }
        assert_eq!(history.combat(&uninterrupted, me, Layer::Surface), None);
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
            assert_eq!(h.combat(&world, me, Layer::Surface), None);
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
    }
}
