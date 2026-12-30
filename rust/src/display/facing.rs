//! Visual headings are reconstructed from presented frames only. No command,
//! save, replay or network packet carries this presentation history.
use moon2510::mission::Layer;
use moon2510::world::{Command, Player, Pos, UnitId, World};
use std::{
    collections::BTreeMap,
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
    course: f32,
    destination: Option<Pos>,
    facing: Facing,
}

#[derive(Clone, Default)]
pub(super) struct Headings {
    last: Option<(Player, u64, Layer)>,
    units: BTreeMap<UnitId, Pose>,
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

impl Headings {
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
        }
        self.last = Some(now);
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
                    && !(layer == Layer::Surface
                        && world.visible_aircraft_at(viewer, from).is_some()
                        && world.visible_unit_at_on(viewer, layer, from).is_some())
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
                    course: hull,
                    destination,
                    facing: Facing {
                        hull,
                        turret: aim.unwrap_or(hull),
                    },
                }
            });
            let moved = pose.pos != pos;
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
    }
}
