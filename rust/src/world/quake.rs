//! UCS2's three LC earthquake guns. The tank script aims at a tile, but
//! Shot::burst_where_it_is starts at the muzzle, not at the requested tile.
//! Use tile centers for muzzle and footprint samples. UCS2 has no new buildings
//! during play, so an expanding wave needs only its origin and age.
use super::{Combat, Layer, Order, Player, Pos, Role, UnitId, WeaponRange, World};
use std::collections::BTreeSet;

const ARRIVAL: u64 = 25_000;
const RADIUS: u8 = 5;
const DURATION: u8 = RADIUS * 4;
const POLL: u64 = 21;
const SKIP: u8 = 10;

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub(super) struct Quake {
    pub(super) entry: Pos,
    pub(super) target: Pos,
    pub(super) profiles: [Combat; 2],
    pub(super) radius: u8,
    pub(super) guns: [Option<Gun>; 3],
}

impl Quake {
    pub(super) fn new(entry: Pos, target: Pos, profiles: [Combat; 2]) -> Self {
        Self {
            entry,
            target,
            profiles,
            radius: RADIUS,
            guns: [None; 3],
        }
    }
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub(super) struct Gun {
    pub(super) id: UnitId,
    pub(super) pending: bool,
    pub(super) skip: u8,
    pub(super) blast: Option<(Pos, u8)>,
}

impl Gun {
    pub(super) fn new(id: UnitId) -> Self {
        Self {
            id,
            pending: false,
            skip: 0,
            blast: None,
        }
    }
}

impl World {
    pub(super) fn quake_gun(&self, id: UnitId) -> bool {
        self.lc8_quake(id)
            || self
                .quake
                .as_ref()
                .is_some_and(|q| q.guns.iter().flatten().any(|g| g.id == id))
    }

    pub(super) fn valid_quake(&self) -> bool {
        let Some(q) = &self.quake else { return true };
        let Some(weapon) = q.profiles[0].weapon else {
            return false;
        };
        // Each gun can have at most one outstanding wave. Retain issued IDs
        // even after destruction, without allowing a dead gun to fire again.
        if !self.is_defense()
            || q.entry == q.target
            || !self.standable_on(Layer::Tunnel, q.entry)
            || !self.standable_on(Layer::Tunnel, q.target)
            || q.radius != RADIUS
            || weapon.delay <= DURATION
            || !q
                .profiles
                .iter()
                .all(|c| c.valid(false) && c.weapon.is_some())
        {
            return false;
        }
        // A dedicated quake profile must never become a player-controlled
        // weapon by dropping its gun record. Synthetic deployments may reuse
        // the same profile for escorts or ordinary surface reinforcements.
        if q.profiles[0] != q.profiles[1]
            && !self
                .reinforcements
                .is_some_and(|p| p.contains(&q.profiles[0]))
            && self.units().any(|u| {
                u.player == Player(0) && u.combat == q.profiles[0] && !self.quake_gun(u.id)
            })
        {
            return false;
        }
        for (i, gun) in q.guns.iter().enumerate() {
            let Some(g) = gun else { continue };
            if self.tick < ARRIVAL
                || g.id.get() > self.last_id
                || i > 0
                    && q.guns[i - 1].is_none_or(|p| p.id.get().checked_add(1) != Some(g.id.get()))
                || !self.valid_gun(*g, q.profiles[0], q.target, ARRIVAL)
            {
                return false;
            }
        }
        true
    }

    pub(super) fn valid_gun(&self, g: Gun, combat: Combat, target: Pos, arrival: u64) -> bool {
        let Some(weapon) = combat.weapon else {
            return false;
        };
        if self.tick<arrival                || g.skip > SKIP
                || !g.pending && g.skip != 0
                // The first request starts with a full magazine. No second
                // request can be pending until the tank script polls again.
                || g.pending && self.tick < arrival + POLL
        {
            return false;
        }
        let in_range =
            |p| WeaponRange::half_distance(p, target) <= u32::from(weapon.range.half_tiles());
        if let Some((at, age)) = g.blast
            && (age >= DURATION
                || age == 0 && g.pending
                || u64::from(age) > self.tick - arrival
                || !self.standable_on(Layer::Tunnel, at)
                || !in_range(at))
        {
            return false;
        }
        let Some(u) = self.unit(g.id) else {
            return true;
        };
        if u.layer != Layer::Tunnel
            || u.player != Player(0)
            || u.combat != combat
            || !matches!(
                u.role,
                Role::Vehicle {
                    kind: super::VehicleKind::Profiled,
                    cargo: 0,
                    ..
                }
            )
            || !(u.order() == Order::Idle || u.order() == Order::Move(target))
            || (g.pending || g.blast.is_some()) && (!in_range(u.pos) || u.order() != Order::Idle)
        {
            return false;
        }
        let elapsed = weapon.delay.saturating_sub(u.reload_ticks());
        g.blast == (elapsed < DURATION).then_some((u.pos, elapsed))
    }
    pub(super) fn tick_quake(
        &mut self,
        hits: &mut Vec<super::Volley>,
        shooters: &mut BTreeSet<UnitId>,
    ) {
        let t = self.tick;
        let defense = self.quake.iter_mut().flat_map(|q| {
            let target = q.target;
            let weapon = q.profiles[0].weapon.expect("validated quake profile");
            q.guns
                .iter_mut()
                .flatten()
                .map(move |gun| (gun, t.saturating_sub(ARRIVAL), target, weapon))
        });
        let raids = self.invasion.iter_mut().flat_map(|i| i.quakes(t));
        for (gun, elapsed, target, weapon) in defense.chain(raids) {
            let range = u32::from(weapon.range.half_tiles());
            let reach = 2 * u32::from(RADIUS);
            // Shot::spread_blast advances 64/256 tile, hitting strictly inside
            // the front. A half-tile sample at distance d is hit on tick 2d+1.
            if let Some((origin, age)) = gun.blast {
                let age = age + 1;
                for u in self.units.values() {
                    if u.player == Player(0) || u.building().is_none() {
                        continue;
                    }
                    let d = WeaponRange::half_distance(origin, u.closest_tile(origin));
                    if d < reach && 2 * d + 1 == u32::from(age) {
                        let damage = (reach - d) * u32::from(weapon.damage) / reach;
                        hits.push(super::Volley {
                            source: gun.id,
                            effect: crate::world::Effect::Direct,
                            target: u.id,
                            damage: damage as u16,
                            rounds: 1,
                            harm: weapon.harm,
                        });
                    }
                }
                gun.blast = (age < DURATION).then_some((origin, age));
            }
            let Some(u) = self.units.get_mut(&gun.id) else {
                gun.pending = false;
                gun.skip = 0;
                continue;
            };
            let Role::Vehicle { order, .. } = &mut u.role else {
                continue;
            };
            // Tank.ecoMP handler 9, state 6: poll CheckShotAtTile, stop and
            // request one shot, or keep moving. Rechecking an active target
            // never restarts Weapon::fire_when_ready's eleven-tick cycle.
            if elapsed.is_multiple_of(POLL) {
                if WeaponRange::half_distance(u.pos, target) <= range {
                    *order = Order::Idle;
                    u.travel_progress = 0;
                    gun.pending = true;
                } else {
                    *order = Order::Move(target);
                }
            } else if gun.pending
                || gun.blast.is_some()
                || matches!(order, Order::Move(p) if *p != target)
            {
                // Don't let a friendly request to make room displace a gun
                // stationed on the firing line between script polls.
                *order = Order::Idle;
                u.travel_progress = 0;
            }
            if !gun.pending {
                continue;
            }
            if gun.skip > 0 {
                gun.skip -= 1;
            } else if u.reload_ticks() <= 1 && u.has_ammo() {
                gun.pending = false;
                gun.blast = Some((u.pos, 0));
                shooters.insert(gun.id);
                self.underground_shots.push((u.pos, u.pos));
            } else {
                gun.skip = SKIP;
            }
        }
    }
}

#[cfg(test)]
mod interchange;

#[cfg(test)]
mod tests {
    use super::*;
    use crate::land::Land;
    use crate::world::{Footprint, Magazine, Product, Scenario, Weapon};

    fn lane(x: u16) -> Pos {
        Pos { x, y: 8 }
    }

    fn battery(x: u16, rounds: u16) -> (World, UnitId) {
        let land = (1..=14).fold(Land::flat(16, 16).unwrap(), |l, x| l.with_tunnel(x, 8));
        let mut w = World::new(land, 12);
        w.setup_tunnels(&[lane(2)]).unwrap();
        let id = w.spawn_tunnel(Player(0), lane(x)).unwrap();
        let mut c = w.unit(id).unwrap().combat;
        c.weapon = Some(Weapon {
            rounds: 1,
            damage: 40,
            range: WeaponRange::from_parameters(5, true).unwrap(),
            delay: 40,
            effect: crate::world::Effect::Direct,
            burst_hold: Some(0),
            magazine: Some(Magazine {
                capacity: rounds,
                cost: 1,
                period: 101,
            }),
            harm: 2,
        });
        w.set_initial_profile(id, c, 100).unwrap();
        let mut q = Quake::new(lane(x), lane(11), [c; 2]);
        q.guns[0] = Some(Gun::new(id));
        w.quake = Some(q);
        w.scenario = Scenario::UcsDefense;
        (w, id)
    }

    #[test]
    fn wave_survives_the_gun_and_hits_each_hostile_building_once() {
        let (mut w, id) = battery(8, 5);
        let center = w.spawn_factory(Player(1), lane(8)).unwrap();
        let friend = w.spawn_factory(Player(0), lane(9)).unwrap();
        let car = w.spawn(Player(1), lane(10)).unwrap();
        let edge = w.spawn_factory(Player(1), lane(13)).unwrap();
        let outer = w.spawn_factory(Player(1), Pos { x: 4, y: 9 }).unwrap();
        let site = w.spawn_factory(Player(1), Pos { x: 6, y: 7 }).unwrap();
        let factory = w.units.get_mut(&site).unwrap();
        factory.combat.armor = 25;
        let Role::Producer(_, _, shape) = &mut factory.role else {
            unreachable!()
        };
        *shape = Footprint::decode(0xc000).unwrap();
        w.tick = ARRIVAL - 1;
        w.step().unwrap();
        assert!(w.quake_gun(id));
        assert_eq!(w.unit(center).unwrap().hp(), 200);
        w.units.remove(&id);
        for age in 1..=22 {
            w.step().unwrap();
            assert!(w.valid_quake());
            let hp = |id| w.unit(id).unwrap().hp();
            assert_eq!(hp(center), 160);
            assert_eq!(hp(friend), 200);
            assert_eq!(hp(car), 100);
            assert_eq!(hp(edge), 200);
            assert_eq!(hp(site), if age < 7 { 200 } else { 179 });
            assert_eq!(hp(outer), if age < 19 { 200 } else { 196 });
        }
    }

    #[test]
    fn tank_poll_then_weapon_poll_wait_for_reload_and_ammunition() {
        for (capacity, second) in [(5, 43), (1, 109)] {
            let (mut w, id) = battery(7, capacity);
            w.tick = ARRIVAL - 1;
            let mut fired = Vec::new();
            for t in 0..=21 + second {
                w.step().unwrap();
                assert!(w.valid_quake());
                let u = w.unit(id).unwrap();
                if t == 0 {
                    // Four tiles satisfies the final firing tolerance, but not
                    // the script's initial CheckShotAtTile.
                    assert_eq!(u.order(), Order::Move(lane(11)));
                }
                if u.reload_ticks() == 40 {
                    fired.push(t);
                }
            }
            assert_eq!(fired, [21, 21 + second]);
        }
    }

    #[test]
    fn invalid_wave_phase_and_gun_identity_are_rejected() {
        let (mut w, _) = battery(8, 5);
        w.tick = ARRIVAL - 1;
        assert!(!w.valid_quake());
        w.step().unwrap();
        assert!(w.valid_quake());
        let corrupt = |f: fn(&mut Gun)| {
            let mut broken = w.clone();
            f(broken.quake.as_mut().unwrap().guns[0].as_mut().unwrap());
            assert!(!broken.valid_quake());
        };
        corrupt(|g| g.blast = None);
        corrupt(|g| g.blast = Some((lane(11), 0)));
        corrupt(|g| g.blast = Some((lane(8), 20)));
        corrupt(|g| g.skip = 1);
        corrupt(|g| g.id = UnitId::new(u32::MAX).unwrap());
    }

    #[test]
    fn restore_a_six_unit_wave_during_bursts_and_reload_checks() {
        let (example, id) = battery(8, 5);
        let gun = example.unit(id).unwrap().combat;
        let escort = Combat { armor: 10, ..gun };
        let mut w = World::new(example.land().clone(), 12);
        let guard = w.spawn(Player(0), lane(1)).unwrap();
        w.spawn_factory(Player(1), lane(10)).unwrap();
        let c = w.unit(guard).unwrap().combat;
        w.setup_shaft(lane(4), c).unwrap();
        w.set_defense(
            [escort; 3],
            Product {
                combat: c,
                price: 100,
                ticks: 8,
            },
        )
        .unwrap();
        w.setup_quake(lane(8), lane(11), [gun, escort]).unwrap();
        w.tick = ARRIVAL - 1;
        w.send_tunnel_wave();
        assert_eq!(w.units().filter(|u| u.layer == Layer::Tunnel).count(), 6);
        let mut other = w.clone();
        let mut saw_blast = false;
        let mut saw_pending = false;
        for _ in 0..120 {
            w.step().unwrap();
            other.step().unwrap();
            let saved = w.snapshot();
            assert_eq!(other.snapshot(), saved);
            if w.tick() == ARRIVAL + 5 {
                let corrupt = |f: fn(&mut Quake)| {
                    let mut altered = w.clone();
                    f(altered.quake.as_mut().unwrap());
                    assert!(World::restore(w.land().clone(), &altered.snapshot()).is_err());
                };
                corrupt(|q| q.guns = [None; 3]);
                corrupt(|q| q.guns[2] = None);
                corrupt(|q| {
                    let g = q.guns[0].as_mut().unwrap();
                    assert!(g.blast.is_some());
                    g.pending = true;
                    g.skip = 1;
                });
            }
            if w.tick.is_multiple_of(5) {
                other = World::restore(w.land().clone(), &saved).unwrap();
                assert_eq!(other.snapshot(), saved);
                for g in other.quake.as_ref().unwrap().guns.iter().flatten() {
                    saw_blast |= g.blast.is_some();
                    saw_pending |= g.pending;
                }
            }
        }
        assert!(saw_blast && saw_pending);
    }
}
