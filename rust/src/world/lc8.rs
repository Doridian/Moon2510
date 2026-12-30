//! LC8 has two subterranean firing lanes and three surface approaches.
//! Retain each formation's issued ID range even when all its members die.
use super::{quake::Gun, *};
const UCS: Player = Player(0);
const LC: Player = Player(1);
const INITIAL: u32 = 153;
const TUNNEL: u8 = 0;
const AIR: u8 = 1;
const ARMOR: u8 = 2;
// At tick 68000 ECO dispatches timer one before timer three.
const EVENTS: [(u64, u8); 14] = [
    (8000, TUNNEL),
    (20000, AIR),
    (23000, ARMOR),
    (28000, TUNNEL),
    (38000, ARMOR),
    (40000, AIR),
    (48000, TUNNEL),
    (53000, ARMOR),
    (60000, AIR),
    (68000, TUNNEL),
    (68000, ARMOR),
    (80000, AIR),
    (83000, ARMOR),
    (88000, TUNNEL),
];

#[derive(Clone, Copy, Debug)]
struct Formation {
    before: u32,
    lane: u8,
    count: u8,
}

#[derive(Clone, Debug)]
pub(super) struct Invasion {
    points: [Pos; 12],
    profiles: [Combat; 14],
    groups: Vec<Formation>,
    guns: Vec<Gun>,
}
impl Invasion {
    fn arrival(&self, id: UnitId) -> Option<usize> {
        self.groups.iter().zip(EVENTS).find_map(|(g, (_, kind))| {
            let n = id.get().checked_sub(g.before)?.checked_sub(1)?;
            (n < u32::from(g.count)).then_some(match kind {
                TUNNEL => 0,
                AIR => 1,
                _ => 2 + 4 * usize::from(g.lane) + n as usize % 4,
            })
        })
    }
    pub(super) fn quakes(&mut self, t: u64) -> impl Iterator<Item = (&mut Gun, u64, Pos, Weapon)> {
        let points = self.points;
        let lines = self
            .groups
            .iter()
            .zip(EVENTS)
            .filter(|(_, (_, kind))| *kind == TUNNEL)
            .flat_map(move |(g, (at, _))| {
                std::iter::repeat_n(
                    (t.saturating_sub(at), points[10 + usize::from(g.lane)]),
                    usize::from(g.count),
                )
            });
        self.guns
            .iter_mut()
            .zip(lines)
            .map(|(gun, (elapsed, target))| {
                (
                    gun,
                    elapsed,
                    target,
                    self.profiles[0]
                        .weapon
                        .expect("validated earthquake weapon"),
                )
            })
    }
}
impl World {
    pub fn lc8(&self) -> bool {
        self.invasion.is_some()
    }
    pub fn lc8_point(&self, key: usize) -> Option<Pos> {
        let n = match key {
            0..=7 => key,
            10..=13 => key - 2,
            _ => return None,
        };
        Some(self.invasion.as_ref()?.points[n])
    }
    pub fn lc8_arrival(&self, u: &Unit) -> Option<usize> {
        self.invasion.as_ref()?.arrival(u.id())
    }
    pub(super) fn lc8_quake(&self, id: UnitId) -> bool {
        self.invasion
            .as_ref()
            .is_some_and(|r| r.arrival(id) == Some(0))
    }
    pub fn lc8_waves(&self) -> impl Iterator<Item = (u8, u8)> + '_ {
        self.invasion
            .iter()
            .flat_map(|r| r.groups.iter().map(|g| (g.lane, g.count)))
    }
    pub fn lc8_armed(&self, p: Player) -> u32 {
        self.units()
            .filter(|u| u.player == p && u.building().is_none() && u.combat.weapon.is_some())
            .count() as u32
    }
    pub(crate) fn set_lc8(
        &mut self,
        points: [Pos; 12],
        profiles: [Combat; 14],
        defender: Product,
    ) -> Result<(), Error> {
        if self.last_id != INITIAL {
            return Err(Error::InvalidProfile);
        }
        self.setup_lc_access(&points[10..])?;
        self.invasion = Some(Invasion {
            points,
            profiles,
            groups: vec![],
            guns: vec![],
        });
        self.set_lc(defender, None)
    }
    pub(super) fn lc8_rally_valid(&self, u: &Unit, to: Pos) -> bool {
        self.invasion.as_ref().is_some_and(|r| {
            u.player == UCS
                && u.layer == Layer::Surface
                && u.combat.weapon.is_some()
                && r.points[3..=5].contains(&to)
        })
    }
    pub(super) fn setup_lc_access(&mut self, nearby: &[Pos]) -> Result<(), Error> {
        // There are no placed lifts. Provide permanent access near each
        // attack destination so either team can contest the connected tunnels.
        let mut gates = vec![];
        for near in nearby {
            let gate = (0..self.land.height())
                .flat_map(|y| (0..self.land.width()).map(move |x| Pos { x, y }))
                .filter(|&at| {
                    self.standable_on(Layer::Tunnel, at)
                        && self.standable(at)
                        && !gates.contains(&at)
                        && self.unit_at(at).is_none()
                })
                .min_by_key(|&at| (at.x.abs_diff(near.x) + at.y.abs_diff(near.y), at.y, at.x))
                .ok_or(Error::InvalidProfile)?;
            gates.push(gate);
        }
        self.setup_tunnels(&gates)?;
        for u in self.units.values_mut() {
            if matches!(u.role,Role::Lc(s,_) if s.guns!=0) {
                u.air.weapon = AirWeapon::Shared;
            }
        }
        Ok(())
    }
    pub(super) fn lc_surface_attack(&mut self, target: Pos) {
        // The LC finale configures eight ground assault groups with
        // fifteen units each (#486 and #489). Fill in issuance order.
        let capacity = if self.lc10() { 8 * 15 } else { usize::MAX };
        for u in self
            .units
            .values_mut()
            .filter(|u| {
                u.player == UCS
                    && u.combat.weapon.is_some()
                    && u.layer == Layer::Surface
                    && !u.is_ship()
                    && u.building().is_none()
            })
            .take(capacity)
        {
            if let Role::Vehicle { order, .. } = &mut u.role {
                *order = Order::Rally(target);
                u.check = None;
            }
        }
    }

    pub(crate) fn lc8_events(&mut self, t: u64) {
        if t == 34 {
            self.lc_surface_attack(self.lc8_point(3).expect("UCS objective"));
        }
        for &(at, kind) in &EVENTS {
            if t == at {
                self.lc8_wave(t, kind);
            }
        }
    }
    fn lc8_wave(&mut self, t: u64, kind: u8) {
        let (lane, n, entry, target, profile) = match kind {
            TUNNEL => {
                let i = self.draw_random() % 2;
                (i, 10, 10 + i, 12 + i, 0)
            }
            AIR => (0, 4, 1, 7, 1),
            _ => {
                let i = self.draw_random() % 3;
                let wave = 1 + (t as u32 - 23000) / 15000;
                let diff = self
                    .lc8_armed(LC)
                    .saturating_sub(self.lc8_armed(UCS))
                    .max(3);
                let quota = (diff / 2 + wave / 2).min(40);
                (
                    i,
                    (quota / if i == 1 { 8 } else { 4 } * 4) as usize,
                    i,
                    3 + i,
                    2 + 4 * usize::from(i),
                )
            }
        };
        let from = self.lc8_point(entry.into()).expect("validated entry");
        let to = self.lc8_point(target.into()).expect("validated objective");
        let before = self.last_id;
        let cells = if kind == TUNNEL {
            let mut sites: Vec<_> = (0..self.land.height())
                .flat_map(|y| (0..self.land.width()).map(move |x| Pos { x, y }))
                .filter(|&at| {
                    self.standable_on(Layer::Tunnel, at)
                        && !self.gates.contains(&at)
                        && self.unit_at_on(Layer::Tunnel, at).is_none()
                })
                .collect();
            sites
                .sort_unstable_by_key(|&p| (from.x.abs_diff(p.x) + from.y.abs_diff(p.y), p.y, p.x));
            sites.truncate(n);
            sites
        } else if n > 0 {
            self.shore_tiles(from, n)
        } else {
            vec![]
        };
        for at in cells {
            if self.require_spare_id().is_err() {
                break;
            }
            let index = profile
                + if kind == ARMOR {
                    (self.last_id - before) as usize % 4
                } else {
                    0
                };
            let role = Role::Vehicle {
                kind: VehicleKind::Profiled,
                reload: 0,
                cargo: 0,
                order: Order::Move(to),
            };
            let layer = if kind == TUNNEL {
                Layer::Tunnel
            } else {
                Layer::Surface
            };
            if kind == AIR && self.units().any(|u| u.airborne() && u.pos == at) {
                continue;
            }
            let Ok(id) = self.place_on(UCS, at, role, layer) else {
                continue;
            };
            let combat = self.invasion.as_ref().expect("LC8 setup").profiles[index];
            self.apply_profile(id, combat);
            if kind == AIR {
                self.units.get_mut(&id).expect("just placed").flight = Some(Flight::cruising());
            }
            if kind == TUNNEL {
                self.invasion
                    .as_mut()
                    .expect("LC8 setup")
                    .guns
                    .push(Gun::new(id));
            }
        }
        self.invasion
            .as_mut()
            .expect("LC8 setup")
            .groups
            .push(Formation {
                before,
                lane: lane as u8,
                count: (self.last_id - before) as u8,
            });
        if kind == ARMOR {
            self.lc_surface_attack(to);
        }
        self.refresh_vision();
    }
}
impl World {
    pub(crate) fn lc8_schedule(&self, t: u64) -> bool {
        self.invasion
            .as_ref()
            .is_some_and(|r| r.groups.len() == EVENTS.iter().filter(|(at, _)| *at <= t).count())
    }
    pub(super) fn write_lc8(&self, b: &mut Vec<u8>) {
        let r = self.invasion.as_ref().expect("LC8 setup");
        let pos = |b: &mut Vec<u8>, p: Pos| {
            b.extend(p.x.to_le_bytes());
            b.extend(p.y.to_le_bytes());
        };
        for p in r.points {
            pos(b, p);
        }
        for c in r.profiles {
            snapshot::write_combat(b, c);
        }
        b.push(r.groups.len() as u8);
        for g in &r.groups {
            b.extend(g.before.to_le_bytes());
            b.extend([g.lane, g.count]);
        }
        b.push(r.guns.len() as u8);
        for g in &r.guns {
            b.extend(g.id.get().to_le_bytes());
            b.extend([g.pending as u8, g.skip, g.blast.is_some() as u8]);
            if let Some((at, age)) = g.blast {
                pos(b, at);
                b.push(age);
            }
        }
    }
    pub(super) fn read_lc8(&mut self, i: &mut snapshot::Reader<'_>) -> Result<(), Error> {
        let mut points = [Pos { x: 0, y: 0 }; 12];
        for p in &mut points {
            *p = i.pos()?;
        }
        let mut profiles = [Combat::STOCK; 14];
        for c in &mut profiles {
            *c = i.combat()?;
        }
        let mut groups = vec![];
        let [n] = i.take()?;
        if n as usize > EVENTS.len() {
            return Err(Error::InvalidSnapshot);
        }
        for _ in 0..n {
            let before = u32::from_le_bytes(i.take()?);
            let [lane, count] = i.take()?;
            groups.push(Formation {
                before,
                lane,
                count,
            });
        }
        let mut guns = vec![];
        let [n] = i.take()?;
        if n > 50 {
            return Err(Error::InvalidSnapshot);
        }
        for _ in 0..n {
            let id = i.id()?;
            let pending = i.flag()?;
            let [skip] = i.take()?;
            let blast = if i.flag()? {
                Some((i.pos()?, i.take::<1>()?[0]))
            } else {
                None
            };
            guns.push(Gun {
                id,
                pending,
                skip,
                blast,
            });
        }
        self.invasion = Some(Invasion {
            points,
            profiles,
            groups,
            guns,
        });
        Ok(())
    }
    pub(super) fn validate_lc8(&self) -> Result<(), Error> {
        let Some(r) = &self.invasion else {
            return Ok(());
        };
        let bad = Error::InvalidSnapshot;
        let k = self.lc_kit.ok_or(bad)?;
        let weapon = r.profiles[0].weapon.ok_or(bad)?;
        if EVENTS
            .get(r.groups.len())
            .is_some_and(|(t, _)| *t <= self.tick.saturating_sub(4))
            || k.initial != INITIAL
            || k.factories != 12
            || k.mines != 10
            || k.profiles.is_some()
            || self.gates.len() != 2
            || weapon.delay <= 20
            || r.profiles
                .iter()
                .any(|p| !p.valid(false) || p.weapon.is_none())
            || r.points.iter().enumerate().any(|(n, &p)| {
                if n >= 8 {
                    !self.standable_on(Layer::Tunnel, p)
                } else {
                    p.x >= self.land.width() || p.y >= self.land.height()
                }
            })
        {
            return Err(bad);
        }
        let mut end = INITIAL;
        let mut total = INITIAL;
        let mut guns = r.guns.iter();
        for (g, (at, kind)) in r.groups.iter().zip(EVENTS) {
            let (lanes, limit) = match kind {
                TUNNEL => (2, 10),
                AIR => (1, 4),
                _ => (3, 40),
            };
            if at > self.tick || g.before < end || g.lane >= lanes || g.count > limit {
                return Err(bad);
            }
            end = g.before.checked_add(g.count.into()).ok_or(bad)?;
            if end > self.last_id {
                return Err(bad);
            }
            total += u32::from(g.count);
            if kind != TUNNEL {
                continue;
            }
            let target = r.points[10 + usize::from(g.lane)];
            for j in 0..u32::from(g.count) {
                let gun = guns.next().ok_or(bad)?;
                if gun.id.get() != g.before + 1 + j
                    || !self.valid_gun(*gun, r.profiles[0], target, at)
                {
                    return Err(bad);
                }
            }
        }
        if guns.next().is_some()
            || total.checked_add(self.accounts[1].production[0].launched) != Some(self.last_id)
        {
            return Err(bad);
        }
        for u in self.units() {
            if let Some(index) = r.arrival(u.id) {
                if u.player != UCS
                    || u.combat != r.profiles[index]
                    || !matches!(
                        u.role,
                        Role::Vehicle {
                            kind: VehicleKind::Profiled,
                            ..
                        }
                    )
                    || u.is_aircraft() != (index == 1)
                {
                    return Err(bad);
                }
            } else if u.id.get() > INITIAL
                && (u.player != LC || u.air.weapon != self.production_gun() || u.is_aircraft())
            {
                return Err(bad);
            }
            if matches!(u.role,Role::Lc(s,_) if s.guns>0) && u.air.weapon != AirWeapon::Shared {
                return Err(bad);
            }
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{mesh::Footprint, objective::Objective};

    fn start() -> crate::session::Session {
        let land = crate::interchange::invasion_land();
        let mut w = World::new(land, 12);
        let plain = Combat {
            max_hp: 100,
            armor: 0,
            sight: 4,
            travel: Travel::Instant,
            max_temperature: 0,
            electronics: None,
            shield: None,
            weapon: None,
        };
        let equipped = Combat {
            travel: Travel::Vehicle { straight: 10 },
            weapon: Some(Weapon {
                damage: 40,
                delay: 40,
                range: 8.into(),
                rounds: 1,
                harm: 2,
                magazine: None,
                effect: crate::world::Effect::Direct,
                burst_hold: None,
            }),
            ..plain
        };
        // Keep the same initial role counts as the real map. The synthetic
        // tunnel and production exits share coordinates on different layers.
        for i in 0..153u16 {
            let at = Pos {
                x: 1 + i % 21,
                y: 1 + i / 21,
            };
            if i < 81 {
                let kind = match i {
                    0..=11 => 33,
                    12..=21 => 31,
                    _ => 0,
                };
                let site = LcSite {
                    kind,
                    footprint: Footprint::SINGLE,
                    guns: 0,
                    generation: 0,
                    demand: 0,
                    panels: 0,
                    battery_room: 0,
                    loading_ticks: if kind == 31 { 20 } else { 0 },
                    sale_ticks: if kind == 31 { 5 } else { 0 },
                };
                w.lc_structure(at, site, plain).unwrap();
            } else if i < 105 {
                let id = w.outpost(at, false, Footprint::SINGLE).unwrap();
                w.set_initial_profile(id, plain, 100).unwrap();
            } else {
                let id = w.spawn(if i < 117 { LC } else { UCS }, at).unwrap();
                w.set_initial_profile(id, equipped, 100).unwrap();
            }
        }
        let points = [1, 2, 3, 4, 5, 6, 7, 8, 9, 14, 10, 13].map(|x| Pos { x, y: 12 });
        crate::session::Session::start_lc8(
            w,
            points,
            [equipped; 14],
            Product {
                price: 10,
                ticks: 20,
                combat: equipped,
            },
        )
        .unwrap()
    }
    fn opening() -> (World, Objective) {
        let game = start();
        (game.world().clone(), game.objective())
    }
    #[test]
    #[ignore = "release cross-platform campaign replay"]
    fn invasion_interchange() {
        let end = crate::interchange::mission(start(), "invasion", 7995);
        assert_eq!(end.world().lc8_waves().next().unwrap().1, 10);
    }
    fn step(w: &mut World, m: &mut Objective, t: u64) {
        w.tick = t - 1;
        m.before_battle(w);
        w.step().unwrap();
    }
    fn restore(w: &World) -> Result<World, Error> {
        World::restore(w.land().clone(), &w.snapshot())
    }
    #[test]
    fn underground_wave_checkpoint_is_atomic() {
        let (mut w, mut m) = opening();
        step(&mut w, &mut m, 1);
        step(&mut w, &mut m, 8000);
        assert_eq!(w.lc8_waves().next().unwrap().1, 10);
        assert!(
            w.invasion
                .as_ref()
                .unwrap()
                .guns
                .iter()
                .any(|g| g.blast.is_some())
        );
        let mut copy = restore(&w).unwrap();
        let mut goal = Objective::decode(&m.encode(), &copy).unwrap();
        for t in 8001..=8025 {
            step(&mut w, &mut m, t);
            step(&mut copy, &mut goal, t);
            assert!(w.snapshot() == copy.snapshot());
        }
        let mut invalid = w.clone();
        invalid.invasion.as_mut().unwrap().groups[0].lane = 2;
        assert!(restore(&invalid).is_err());
        invalid = w.clone();
        invalid.invasion.as_mut().unwrap().guns.pop();
        assert!(restore(&invalid).is_err());
        let mut forged = m.encode();
        forged[1] = 1;
        assert!(Objective::decode(&forged, &w).is_err());
        for &(t, _) in &EVENTS[1..] {
            if t > w.tick() {
                step(&mut w, &mut m, t);
            }
        }
        assert_eq!(w.lc8_waves().count(), 14);
        let restored = restore(&w).unwrap();
        assert_eq!(Objective::decode(&m.encode(), &restored).unwrap(), m);
    }
    #[test]
    fn any_last_building_loss_has_a_grace_period() {
        let (mut w, mut m) = opening();
        w.units
            .retain(|_, u| u.player != LC || u.building().is_none());
        for t in [1, 45, 95, 96] {
            step(&mut w, &mut m, t);
            let Objective::Lc8(g) = m else { unreachable!() };
            assert_eq!(g.goals(), [if t < 45 { 0 } else { 2 }, 0]);
            assert_eq!(g.outcome(), (t == 96).then_some(false));
            let restored = restore(&w).unwrap();
            assert_eq!(Objective::decode(&m.encode(), &restored).unwrap(), m);
        }
    }
}
