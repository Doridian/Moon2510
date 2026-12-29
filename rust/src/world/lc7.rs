//! DS LC7. Orbital orders come from the player, without a constructor.
//! The transport is abstracted into the PAR wait and the six-place
//! capacity of Player::tick_orders. Ground traffic can block touchdown.
mod training;
use super::lc::PlantState;
use super::*;
use training::Training;

const LC: Player = Player(1);
const ED: Player = Player(0);
const TRANSPORT: u8 = 6;

#[derive(Clone, Copy, Debug, PartialEq, Eq, PartialOrd, Ord)]
#[repr(u8)]
pub enum Orbital {
    Factory,
    Controller,
    Panel,
    Battery,
    Mine,
    Tower,
}
impl Orbital {
    pub const ALL: [Self; 6] = [
        Self::Factory,
        Self::Controller,
        Self::Panel,
        Self::Battery,
        Self::Mine,
        Self::Tower,
    ];
    pub fn kind(self) -> i32 {
        [33, 2, 23, 4, 31, 0][self as usize]
    }
}

#[derive(Clone, Copy, Debug)]
pub(crate) struct OrbitPlan {
    pub site: LcSite,
    pub combat: Combat,
    pub price: u32,
    pub ticks: u16,
}
impl OrbitPlan {
    fn slots(self) -> u8 {
        if self.site.footprint == Footprint::SINGLE {
            1
        } else {
            3
        }
    }
    fn valid(self, k: Orbital) -> bool {
        self.price > 0
            && self.ticks > 0
            && self.site.kind == k.kind()
            && self.site.valid(self.combat)
            && (k == Orbital::Tower) == (self.site.guns > 0)
    }
}

#[derive(Clone, Debug)]
pub(super) struct Lc7 {
    training: Option<Training>,
    points: [Pos; 12],
    profiles: [Combat; 3],
    plans: [OrbitPlan; 6],
    initial: u32,
    delivered: [u32; 6],
    pending: Vec<(Orbital, Pos, u16)>,
    scouts: Option<UnitId>,
    arrivals: u32,
    pub(super) waves: BTreeMap<UnitId, u8>,
}

impl Lc7 {
    fn slots(&self) -> u8 {
        self.pending
            .iter()
            .map(|(k, _, _)| self.plans[*k as usize].slots())
            .sum()
    }
    fn spending(&self) -> Option<u64> {
        self.plans
            .iter()
            .zip(self.delivered)
            .map(|(p, n)| u64::from(p.price) * u64::from(n))
            .chain(
                self.pending
                    .iter()
                    .map(|(k, _, _)| u64::from(self.plans[*k as usize].price)),
            )
            .try_fold(0u64, u64::checked_add)
    }
}

impl World {
    pub(crate) fn set_lc7(
        &mut self,
        points: [Pos; 12],
        profiles: [Combat; 3],
        plans: [OrbitPlan; 6],
        defender: Product,
    ) -> Result<(), Error> {
        if self.tick != 0
            || self.scenario != Scenario::Skirmish
            || self.participants != 5
            || self.recipe.is_some()
        {
            return Err(Error::InvalidProfile);
        }
        self.scenario = Scenario::Lc;
        self.participants = 7;
        self.defender = Some(defender);
        self.orbit = Some(Lc7 {
            training: None,
            points,
            profiles,
            plans,
            initial: self.last_id,
            delivered: [0; 6],
            pending: vec![],
            scouts: None,
            arrivals: 0,
            waves: BTreeMap::new(),
        });
        for i in 0..3 {
            self.credits[i] = self.starting_credits(i);
        }
        self.start_exploration(false)?;
        self.validate_lc(0)?;
        if !self.lc7_labs() || self.conquest_counts(ED).1 == 0 {
            return Err(Error::InvalidProfile);
        }
        Ok(())
    }
    pub fn lc7(&self) -> bool {
        self.has_orbit() && !self.tutorial_lc()
    }
    pub fn lc7_point(&self, i: usize) -> Option<Pos> {
        self.orbit
            .as_ref()
            .filter(|r| r.training.is_none())?
            .points
            .get(i)
            .copied()
    }
    pub(crate) fn lc7_landed(&self) -> bool {
        self.orbit.as_ref().is_some_and(|r| r.delivered != [0; 6])
    }
    pub fn lc7_arrival(&self, u: &Unit) -> Option<usize> {
        let r = self.orbit.as_ref()?;
        if Some(u.id) == r.scouts {
            Some(0)
        } else {
            r.waves.get(&u.id).copied().map(usize::from)
        }
    }
    pub fn lc7_scout(&self) -> Option<UnitId> {
        self.orbit
            .as_ref()?
            .scouts
            .filter(|id| self.unit(*id).is_some())
    }
    pub(crate) fn lc7_sent(&self) -> bool {
        self.orbit.as_ref().is_some_and(|s| s.scouts.is_some())
    }
    pub(crate) fn lc7_labs(&self) -> bool {
        self.orbit.as_ref().is_some_and(|r| {
            r.points[7..10].iter().all(|&at| {
                self.unit_at(at)
                    .is_some_and(|u| u.player == Player(2) && u.is_outpost())
            })
        })
    }
    pub fn lc7_armed(&self, p: Player) -> u32 {
        self.units()
            .filter(|u| {
                u.player == p
                    && u.building().is_none()
                    && (u.combat.weapon.is_some() || u.anti_air_damage().is_some())
                    && self.lc7_arrival(u) != Some(2)
            })
            .count() as u32
    }
    fn orbit_plan(&self, k: Orbital) -> Option<OrbitPlan> {
        Some(self.orbit.as_ref()?.plans[k as usize])
    }
    pub fn orbital_cost(&self, k: Orbital) -> Option<u32> {
        Some(self.orbit_plan(k)?.price)
    }
    pub fn orbital_ticks(&self, k: Orbital) -> Option<u16> {
        Some(self.orbit_plan(k)?.ticks)
    }
    pub fn orbital_tiles(&self, k: Orbital, at: Pos) -> impl Iterator<Item = Pos> {
        self.orbit_plan(k)
            .map(|p| p.site.footprint)
            .filter(|s| {
                s.fits(
                    at,
                    self.land.width(),
                    self.land.height(),
                    self.land.border(),
                )
            })
            .into_iter()
            .flat_map(move |s| s.tiles(at))
    }
    pub fn orbiting(&self) -> impl Iterator<Item = (Orbital, Pos, u16)> {
        self.orbit.iter().flat_map(|r| r.pending.iter().copied())
    }
    pub fn can_orbit(&self, building: Orbital, at: Pos) -> bool {
        self.check_orbit(building, at).is_ok()
    }
    fn orbit_site(&self, k: Orbital, at: Pos) -> bool {
        let mut tiles = self.orbital_tiles(k, at).peekable();
        tiles.peek().is_some()
            && tiles.all(|p| {
                self.standable(p)
                    && self.land.bridge(p.x, p.y).is_none()
                    && Some(p) != self.lc7_point(10)
            })
    }
    fn check_orbit(&self, k: Orbital, at: Pos) -> Result<(), Error> {
        let r = self.orbit.as_ref().ok_or(Error::WrongUnitType)?;
        if !self.orbital_unlocked(k) {
            return Err(Error::WrongUnitType);
        }
        let plan = r.plans[k as usize];
        if plan.price > self.credits[1] {
            return Err(Error::InsufficientCredits);
        }
        if plan.slots() + r.slots() > TRANSPORT {
            return Err(Error::QueueFull);
        }
        self.require_spare_id()?;
        if !self.orbit_site(k, at)
            || self.fog_enabled() && self.orbital_tiles(k, at).any(|p| !self.explored(LC, p))
        {
            return Err(Error::Blocked);
        }
        if self
            .visible_units(LC)
            .filter(|u| !u.airborne())
            .flat_map(Unit::tiles)
            .chain(
                self.orbiting()
                    .flat_map(|(k, p, _)| self.orbital_tiles(k, p)),
            )
            .any(|p| plan.site.footprint.contains(at, p))
        {
            return Err(Error::Occupied);
        }
        Ok(())
    }
    pub(super) fn orbit_order(&mut self, player: Player, k: Orbital, at: Pos) -> Result<(), Error> {
        if player != LC {
            return Err(Error::WrongOwner);
        }
        self.check_orbit(k, at)?;
        let r = self.orbit.as_mut().ok_or(Error::WrongUnitType)?;
        let plan = r.plans[k as usize];
        self.credits[1] -= plan.price;
        r.pending.push((k, at, plan.ticks));
        Ok(())
    }
    pub(super) fn tick_orbit(&mut self) {
        let Some(r) = &mut self.orbit else { return };
        if r.pending.is_empty() {
            return;
        }
        let mut due = vec![];
        r.pending.retain_mut(|(k, at, t)| {
            *t -= 1;
            if *t == 0 {
                due.push((*k, *at));
            }
            *t != 0
        });
        for (k, at) in due {
            let p = self.orbit_plan(k).expect("LC delivery");
            let state = PlantState {
                energy: p.site.capacity() / 4,
                ..PlantState::default()
            };
            if let Ok(id) = self.place(LC, at, Role::Lc(p.site, state)) {
                self.apply_profile(id, p.combat);
                self.orbit.as_mut().expect("LC delivery").delivered[k as usize] += 1;
            } else {
                self.credits[1] += p.price;
            }
        }
    }
}

impl World {
    pub(super) fn lc7_can_rally(&self, u: &Unit, to: Pos) -> bool {
        u.player == ED
            && u.combat.weapon.is_some()
            && self
                .orbit
                .as_ref()
                .is_some_and(|r| r.points[3..=5].contains(&to))
    }
    pub(crate) fn trace_scout(&mut self) {
        let Some(r) = &self.orbit else { return };
        let entry = r.points[1];
        let first = r.points[5];
        let profile = r.profiles[0];
        let Some(at) = self.shore_tiles(entry, 1).into_iter().next() else {
            return;
        };
        if self.require_spare_id().is_err() {
            return;
        }
        let Ok(id) = self.place_vehicle(ED, at, false) else {
            return;
        };
        self.apply_profile(id, profile);
        let u = self.units.get_mut(&id).expect("new scout");
        u.flight = Some(Flight::cruising());
        if let Role::Vehicle { order, .. } = &mut u.role {
            *order = Order::Move(first);
        }
        self.orbit.as_mut().expect("LC scout").scouts = Some(id);
        self.refresh_vision();
    }
    pub(crate) fn route_scout(&mut self) {
        let Some(r) = &self.orbit else { return };
        if let Some(u) = r.scouts.and_then(|id| self.units.get_mut(&id))
            && u.pos == r.points[5]
            && u.order() == Order::Idle
            && let Role::Vehicle { order, .. } = &mut u.role
        {
            *order = Order::Move(r.points[2]);
        }
    }
    pub(crate) fn lc7_wave(&mut self) {
        let branch = usize::from(self.draw_random() % 3);
        let Some(r) = &self.orbit else { return };
        let entry = r.points[if branch == 0 { 0 } else { 6 }];
        let target = r.points[3 + branch];
        let profiles = r.profiles;
        let delta = self
            .lc7_armed(LC)
            .checked_sub(self.lc7_armed(ED))
            .unwrap_or(3);
        let n = (delta / 2).min(20) as usize;
        let mut tiles = self.shore_tiles(entry, n).into_iter();
        for _ in 0..n {
            let k = (self.draw_random() % 2 + 1) as u8;
            let Some(at) = tiles.next() else { continue };
            if self.require_spare_id().is_err() {
                continue;
            }
            let Ok(id) = self.place_vehicle(ED, at, false) else {
                continue;
            };
            self.apply_profile(id, profiles[usize::from(k)]);
            let r = self.orbit.as_mut().expect("LC attack");
            r.arrivals += 1;
            r.waves.insert(id, k);
        }
        self.lc_rally(target);
        self.refresh_vision();
    }
    pub(super) fn write_lc7(&self, b: &mut Vec<u8>) {
        let Some(r) = &self.orbit else { return };
        if let Some(g) = &r.training {
            for p in [g.home, g.enemy] {
                b.extend(p.x.to_le_bytes());
                b.extend(p.y.to_le_bytes());
            }
            snapshot::write_combat(b, g.spare);
            b.extend(g.grants.to_le_bytes());
            b.extend(g.helper.map_or(0, UnitId::get).to_le_bytes());
            b.push(g.unlock);
        } else {
            for p in r.points {
                b.extend(p.x.to_le_bytes());
                b.extend(p.y.to_le_bytes());
            }
            for p in r.profiles {
                snapshot::write_combat(b, p)
            }
        }
        for p in r.plans {
            let s = p.site;
            snapshot::write_combat(b, p.combat);
            b.extend(p.price.to_le_bytes());
            b.extend(p.ticks.to_le_bytes());
            b.extend(s.footprint.raw().to_le_bytes());
            b.push(s.guns);
            for v in [
                s.demand,
                s.generation,
                s.panels,
                s.battery_room,
                s.loading_ticks,
                s.sale_ticks,
            ] {
                b.extend(v.to_le_bytes());
            }
        }
        for n in [r.initial, r.arrivals, r.scouts.map_or(0, UnitId::get)]
            .into_iter()
            .chain(r.delivered)
        {
            b.extend(n.to_le_bytes());
        }
        b.push(r.pending.len() as u8);
        for &(k, p, t) in &r.pending {
            b.push(k as u8);
            for v in [p.x, p.y, t] {
                b.extend(v.to_le_bytes());
            }
        }
        for u in self
            .units()
            .filter(|u| u.player == ED && u.id.get() > r.initial && Some(u.id) != r.scouts)
        {
            b.push(r.waves[&u.id]);
        }
    }
    pub(super) fn read_lc7(
        &mut self,
        tutorial: bool,
        input: &mut snapshot::Reader<'_>,
    ) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let mut points = [Pos { x: 0, y: 0 }; 12];
        let mut profiles = [Combat::STOCK; 3];
        let training = if tutorial {
            let home = input.pos()?;
            let enemy = input.pos()?;
            let spare = input.combat()?;
            points.fill(home);
            profiles.fill(spare);
            Some(Training {
                home,
                enemy,
                spare,
                grants: u32::from_le_bytes(input.take()?),
                helper: UnitId::new(u32::from_le_bytes(input.take()?)),
                unlock: input.take::<1>()?[0],
            })
        } else {
            for p in &mut points {
                *p = input.pos()?;
            }
            for p in &mut profiles {
                *p = input.combat()?;
            }
            None
        };
        let mut plans = vec![];
        for k in Orbital::ALL {
            let product = input.product()?;
            let footprint =
                Footprint::decode(u32::from_le_bytes(input.take()?)).map_err(|_| bad)?;
            let [guns] = input.take()?;
            let mut next = || input.take().map(u16::from_le_bytes);
            let site = LcSite {
                kind: k.kind(),
                footprint,
                guns,
                demand: next()?,
                generation: next()?,
                panels: next()?,
                battery_room: next()?,
                loading_ticks: next()?,
                sale_ticks: next()?,
            };
            plans.push(OrbitPlan {
                site,
                combat: product.combat,
                price: product.price,
                ticks: product.ticks,
            });
        }
        let initial = u32::from_le_bytes(input.take()?);
        let arrivals = u32::from_le_bytes(input.take()?);
        let scouts = UnitId::new(u32::from_le_bytes(input.take()?));
        let mut delivered = [0; 6];
        for v in &mut delivered {
            *v = u32::from_le_bytes(input.take()?);
        }
        let [count] = input.take()?;
        if count > TRANSPORT {
            return Err(bad);
        }
        let mut pending = vec![];
        for _ in 0..count {
            let [k] = input.take()?;
            let kind = *Orbital::ALL.get(usize::from(k)).ok_or(bad)?;
            pending.push((kind, input.pos()?, u16::from_le_bytes(input.take()?)));
        }
        let mut waves = BTreeMap::new();
        for u in self
            .units()
            .filter(|u| u.player == ED && u.id.get() > initial && Some(u.id) != scouts)
        {
            let [k] = input.take()?;
            if !(1..=2).contains(&k) {
                return Err(bad);
            }
            waves.insert(u.id, k);
        }
        self.orbit = Some(Lc7 {
            points,
            profiles,
            training,
            plans: plans.try_into().map_err(|_| bad)?,
            initial,
            arrivals,
            scouts,
            delivered,
            pending,
            waves,
        });
        Ok(())
    }
}

impl World {
    pub(super) fn orbital_cost_total(&self) -> Option<u64> {
        self.orbit.as_ref().map_or(Some(0), Lc7::spending)
    }
    pub(super) fn orbital_mines(&self) -> Result<u32, Error> {
        self.orbit
            .as_ref()
            .map(|r| r.delivered[Orbital::Mine as usize])
            .ok_or(Error::InvalidSnapshot)
    }
    pub(super) fn validate_lc7(&self) -> Result<(u32, u32, u32), Error> {
        let bad = Error::InvalidSnapshot;
        let r = self.orbit.as_ref().ok_or(bad)?;
        let initial = r.initial;
        let launches = self.accounts[1].production[0].launched;
        let total = r
            .delivered
            .into_iter()
            .chain([
                initial,
                launches,
                self.training_grants(),
                r.arrivals,
                u32::from(r.scouts.is_some()),
            ])
            .try_fold(0u32, u32::checked_add);
        let mut pending = BTreeSet::new();
        if initial < 4
            || total != Some(self.last_id)
            || r.points.iter().any(|&p| !self.standable(p))
            || r.training.as_ref().is_some_and(|g| !g.valid(self, r))
            || self.lc7() && r.points[7..=10].iter().collect::<BTreeSet<_>>().len() != 4
            || r.profiles
                .iter()
                .any(|c| !c.valid(false) || c.weapon.is_none())
            || self.lc7() && !matches!(r.profiles[0].travel, Travel::Vehicle { .. })
            || r.scouts.is_some_and(|id| {
                self.tick < 6075
                    || id.get() <= initial
                    || id.get() > self.last_id
                    || self.unit(id).is_some_and(|u| u.player != ED)
            })
            || r.waves.len() > r.arrivals as usize
            || u64::from(r.arrivals) > self.tick.saturating_sub(6137) / 12000 * 20
            || r.arrivals != 0
                && r.scouts.is_none()
                && self.has_arrival_space(1)
                && self.lost_units() == 0
            || r.slots() > TRANSPORT
            || Orbital::ALL.into_iter().any(|k| {
                let p = r.plans[k as usize];
                !p.valid(k)
            })
            || self.orbiting().any(|(k, p, t)| {
                let duration = r.plans[k as usize].ticks;
                t == 0
                    || t > duration
                    || u64::from(duration - t) > self.tick
                    || !self.orbit_site(k, p)
                    || self.orbital_tiles(k, p).any(|pt| !pending.insert(pt))
            })
        {
            return Err(bad);
        }
        // Each delivery reserves one or three places for its entire wait.
        let used = |n: u32, p: OrbitPlan, left: u16| {
            u64::from(n) * u64::from(p.ticks - left) * u64::from(p.slots())
        };
        let work: u64 = r
            .delivered
            .into_iter()
            .zip(r.plans)
            .map(|(n, p)| used(n, p, 0))
            .chain(
                r.pending
                    .iter()
                    .map(|&(k, _, t)| used(1, r.plans[k as usize], t)),
            )
            .sum();
        if work > self.tick.saturating_mul(u64::from(TRANSPORT))
            || self.tick == 0 && self.lc7() && (!self.lc7_labs() || self.conquest_counts(ED).1 == 0)
        {
            return Err(bad);
        }
        let mut available = r.delivered;
        for u in self.units() {
            let placed = u.id.get() <= initial;
            match (u.player, &u.role) {
                (ED, Role::Outpost { dormant: false, .. })
                | (Player(2), Role::Outpost { dormant: true, .. })
                    if placed => {}
                (
                    ED,
                    Role::Vehicle {
                        kind: VehicleKind::Profiled,
                        cargo: 0,
                        ..
                    },
                ) if placed => {}
                (
                    ED,
                    Role::Vehicle {
                        kind: VehicleKind::Profiled,
                        cargo: 0,
                        ..
                    },
                ) => {
                    let i = self.lc7_arrival(u).ok_or(bad)?;
                    if u.combat != r.profiles[i]
                        || u.is_aircraft() != (i == 0)
                        || u.air.weapon != AirWeapon::None
                        || i > 0 && r.scouts.is_some_and(|id| id >= u.id)
                    {
                        return Err(bad);
                    }
                }
                (LC, Role::Vehicle { .. })
                    if (!placed || self.tutorial_lc())
                        && !u.is_aircraft()
                        && u.air.weapon == self.production_gun() => {}
                (LC, Role::Lc(s, _)) if !placed => {
                    let k = Orbital::ALL
                        .into_iter()
                        .find(|k| k.kind() == s.kind)
                        .ok_or(bad)?;
                    let p = r.plans[k as usize];
                    let n = &mut available[k as usize];
                    *n = n.checked_sub(1).ok_or(bad)?;
                    if *s != p.site || u.combat != p.combat || !self.orbit_site(k, u.pos) {
                        return Err(bad);
                    }
                }
                _ => return Err(bad),
            }
        }
        Ok((
            initial,
            r.delivered[Orbital::Factory as usize],
            self.orbital_mines()?,
        ))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::objective::{Lc7 as Goal, Objective};
    use crate::replay::{self, Recorder};
    use crate::session::Session;
    use crate::turns::{Host, MachineId, OrderSource};
    use std::io::Write;
    const BASE: Pos = Pos { x: 11, y: 9 };
    const FACTORY: Pos = Pos { x: 7, y: 7 };

    fn start() -> Session {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
        let points = [
            (26, 24),
            (29, 4),
            (21, 21),
            (21, 18),
            (20, 17),
            (22, 15),
            (27, 20),
            (16, 8),
            (16, 9),
            (16, 10),
            (12, 10),
            (6, 6),
        ]
        .map(|(x, y)| Pos { x, y });
        w.hostile_outpost(ED, BASE, false, Footprint::SINGLE)
            .unwrap();
        for &p in &points[7..10] {
            w.hostile_outpost(Player(2), p, true, Footprint::SINGLE)
                .unwrap();
        }
        let armed = Combat {
            sight: 10,
            weapon: Some(Weapon {
                damage: 1000,
                range: 8.into(),
                ..Weapon::test_gun()
            }),
            ..Combat::STOCK
        };
        let plans = Orbital::ALL.map(|k| OrbitPlan {
            price: 100,
            ticks: 20,
            combat: if k == Orbital::Tower {
                armed
            } else {
                Combat::STOCK
            },
            site: LcSite {
                kind: k.kind(),
                footprint: if k == Orbital::Factory {
                    Footprint::decode(0xc800).unwrap()
                } else {
                    Footprint::SINGLE
                },
                demand: u16::from(k == Orbital::Factory),
                guns: u8::from(k == Orbital::Tower),
                generation: if k == Orbital::Panel { 100 } else { 0 },
                panels: u16::from(k == Orbital::Controller),
                battery_room: u16::from(k == Orbital::Battery),
                loading_ticks: if k == Orbital::Mine { 22 } else { 0 },
                sale_ticks: if k == Orbital::Mine { 7 } else { 0 },
            },
        });
        let profiles = [Combat {
            travel: Travel::Vehicle { straight: 2 },
            ..armed
        }; 3];
        Session::start_lc7(
            w,
            points,
            profiles,
            plans,
            Product {
                price: 200,
                ticks: 10,
                combat: armed,
            },
        )
        .unwrap()
        .with_fog()
        .unwrap()
    }
    fn checkpoint(g: &Session) -> Session {
        let bytes = g.save();
        let copy = Session::restore(g.world().land().clone(), &bytes).unwrap();
        assert!(copy.save() == bytes);
        copy
    }
    fn goal(g: &Session) -> Goal {
        let Objective::Lc7(goal) = g.objective() else {
            unreachable!()
        };
        goal
    }
    fn landing() -> [Command; 4] {
        [
            (Orbital::Controller, Pos { x: 3, y: 7 }),
            (Orbital::Panel, Pos { x: 4, y: 7 }),
            (Orbital::Factory, FACTORY),
            (Orbital::Battery, Pos { x: 5, y: 7 }),
        ]
        .map(|(building, at)| Command::Orbit { building, at })
    }
    fn turn(g: &mut Session, orders: impl IntoIterator<Item = Command>) {
        g.advance(batch(g, orders)).unwrap();
    }
    fn batch(
        g: &Session,
        orders: impl IntoIterator<Item = Command>,
    ) -> crate::turns::Turn<Command> {
        let mut host = Host::resume(g.next_turn(), g.next_sequences()).unwrap();
        let mut source = OrderSource::new(MachineId(1), g.next_sequences()[1]).unwrap();
        for cmd in orders {
            host.submit(source.issue(cmd).unwrap()).unwrap();
        }
        host.seal().unwrap()
    }

    #[test]
    fn orbital_factory_reloads_custom_ground_product_mid_queue() {
        let mut w = start().world().clone();
        let ids = [42 << 16, 53 << 16];
        let mut product = w.defender.unwrap();
        product.price = 311;
        product.ticks = 8;
        product.combat.travel = Travel::Vehicle { straight: 2 };
        product.combat.max_hp = 317;
        let mut invalid = product;
        invalid.combat.shield = Some(Shield {
            capacity: 500,
            period: 10,
        });
        assert!(w.select_factory_design(ids, invalid, false).is_err());
        invalid = product;
        invalid.combat.weapon = None;
        assert!(w.select_factory_design(ids, invalid, false).is_err());
        w.select_factory_design(ids, product, false).unwrap();
        w.show_lc_area(w.lc7_point(11).unwrap(), 10);
        for cmd in landing() {
            w.issue(LC, cmd).unwrap();
        }
        for _ in 0..20 {
            w.step().unwrap();
        }
        let unit = w.unit_at(FACTORY).unwrap().id;
        let before = w.credits(LC);
        w.issue(LC, Command::Produce { unit }).unwrap();
        w.step().unwrap();
        assert_eq!(w.credits(LC), before - product.price);
        let restore = |w: &World| World::restore(w.land().clone(), &w.snapshot());
        let mut resumed = restore(&w).unwrap();
        assert_eq!(resumed.factory_design(), Some(ids));
        assert_eq!(resumed.unit(unit).unwrap().production(), Some((1, 7)));
        for _ in 1..product.ticks {
            w.step().unwrap();
            resumed.step().unwrap();
            assert_eq!(resumed.snapshot(), w.snapshot());
        }
        let delivered = w.units().last().unwrap();
        assert_eq!(delivered.combat, product.combat);
        assert_eq!(delivered.air.weapon, AirWeapon::None);
        assert_eq!(w.lc7_arrival(delivered), None);
        let mut bad = restore(&w).unwrap();
        bad.defender.as_mut().unwrap().price += 1;
        assert!(restore(&bad).is_err());
        let mut bad = w.clone();
        bad.units.get_mut(&delivered.id).unwrap().air.weapon = AirWeapon::Shared;
        assert!(restore(&bad).is_err());
    }

    #[test]
    fn orbit_capacity_overlap_and_refund() {
        let mut g = start();
        while g.world().tick() < 35 {
            turn(&mut g, []);
        }
        let mut w = g.world().clone();
        assert!(!w.can_orbit(Orbital::Panel, Pos { x: 31, y: 31 }));
        assert_eq!(w.issue(ED, landing()[0]), Err(Error::WrongOwner));
        for cmd in landing() {
            w.issue(LC, cmd).unwrap();
        }
        assert_eq!(w.issue(LC, landing()[1]), Err(Error::QueueFull));
        assert_eq!(w.credits(LC), 29600);
        let restore = |w: &World| World::restore(w.land().clone(), &w.snapshot());
        let mut invalid = w.clone();
        invalid.orbit.as_mut().unwrap().pending[0].2 = 0;
        assert!(restore(&invalid).is_err());
        invalid = w.clone();
        invalid.credits[1] += 100;
        assert!(restore(&invalid).is_err());
        invalid = w.clone();
        invalid.orbit.as_mut().unwrap().pending[0].1 = Pos { x: 7, y: 8 };
        assert!(restore(&invalid).is_err());
        for _ in 0..20 {
            w.step().unwrap();
        }
        let id = w.unit_at(FACTORY).unwrap().id;
        w.issue(LC, Command::Produce { unit: id }).unwrap();
        let at = production::exits(w.unit(id).unwrap().footprint(), FACTORY)
            .next()
            .unwrap();
        w.issue(
            LC,
            Command::Orbit {
                building: Orbital::Panel,
                at,
            },
        )
        .unwrap();
        for _ in 0..10 {
            w.step().unwrap();
        }
        let mut w = restore(&w).unwrap();
        assert!(w.unit_at(at).is_some_and(|u| u.building().is_none()));
        assert_eq!(w.credits(LC), 29300);
        for _ in 0..10 {
            w.step().unwrap();
        }
        assert_eq!(w.credits(LC), 29400);
        assert!(w.orbiting().next().is_none());
        assert!(restore(&w).is_ok());
    }
    #[test]
    fn deadline_without_landing() {
        let mut g = start();
        while g.world().tick() < 6000 {
            turn(&mut g, []);
        }
        g = checkpoint(&g);
        while !g.finished() && g.world().tick() < 6100 {
            turn(&mut g, []);
        }
        assert_eq!(goal(&checkpoint(&g)).result_tick(), Some(6075));
        assert_eq!(goal(&g).outcome(), Some(false));
        assert_eq!(goal(&g).goals(), [0; 3]);
    }
    fn orders(g: &Session, t: u64, first: bool) -> Vec<Command> {
        let w = g.world();
        let attacker = || {
            w.units()
                .find(|u| u.player == LC && u.building().is_none())
                .unwrap()
                .id
        };
        let collect = || Command::Move {
            unit: attacker(),
            to: w.lc7_point(10).unwrap(),
        };
        let attack = || Command::Attack {
            unit: attacker(),
            target: w.unit_at(BASE).unwrap().id,
        };
        match t {
            35 => landing().to_vec(),
            55 => vec![
                Command::Produce {
                    unit: w.unit_at(FACTORY).unwrap().id
                };
                3
            ],
            110 if first => vec![collect()],
            200 if first => vec![attack()],
            18300 => vec![attack()],
            18600 => vec![collect()],
            _ => vec![],
        }
    }
    #[test]
    fn early_pickup_skips_aircraft() {
        let mut g = start();
        for t in (0..500).step_by(5) {
            let batch = orders(&g, t, true);
            turn(&mut g, batch);
            if g.finished() {
                break;
            }
        }
        assert_eq!(goal(&checkpoint(&g)).result_tick(), Some(246));
        assert_eq!(goal(&g).goals(), [1; 3]);
    }

    #[test]
    fn interrupted_flyby_returns_player_control() {
        let mut g = start();
        for t in (0..6100).step_by(5) {
            let batch = if t == 6070 {
                orders(&g, 110, true)
            } else {
                orders(&g, t, false)
            };
            turn(&mut g, batch);
        }
        assert!(g.world().lc7_sent());
        assert_eq!(goal(&checkpoint(&g)).goals(), [0, 1, 1]);
        assert!(goal(&g).controls());
        assert!(!goal(&g).enemy_ai());
    }

    #[test]
    fn lab_loss_waits_for_the_monitor_and_then_51_ticks() {
        let mut g = start();
        for t in (0..6600).step_by(5) {
            let mut batch = orders(&g, t, false);
            if t == 200 {
                let w = g.world();
                let unit = w
                    .units()
                    .find(|u| u.player == LC && u.building().is_none())
                    .unwrap()
                    .id;
                let target = w.unit_at(w.lc7_point(7).unwrap()).unwrap().id;
                batch.push(Command::Attack { unit, target });
            }
            turn(&mut g, batch);
            if goal(&g).goals()[2] == 2 {
                g = checkpoint(&g);
                break;
            }
        }
        let detected = g.world().tick();
        assert_eq!(goal(&g).goals(), [0, 0, 2]);
        assert_eq!(goal(&g).outcome(), None);
        for _ in 0..11 {
            if g.finished() {
                break;
            }
            turn(&mut g, []);
        }
        assert_eq!(goal(&checkpoint(&g)).outcome(), Some(false));
        assert!((47..=51).contains(&(goal(&g).result_tick().unwrap() - detected)));
    }

    #[path = "training_tests.rs"]
    mod lessons;

    #[test]
    fn orbital_interchange() {
        let mut game = start();
        let land = game.world().land().clone();
        let mut tape = Recorder::start(Vec::new(), &game).unwrap();
        let mut trace = Vec::new();
        let mut mid = Vec::new();
        for t in (0..18700).step_by(5) {
            let orders = batch(&game, orders(&game, t, false));
            let ticks = game.advance(orders.clone()).unwrap();
            tape.record(&orders, &ticks).unwrap();
            trace.extend(ticks);
            match game.world().tick() {
                40 | 55 | 60 | 85 | 6180 | 18600 => game = checkpoint(&game),
                6100 => {
                    game = checkpoint(&game);
                    let w = game.world();
                    assert!(w.unit(w.lc7_scout().unwrap()).unwrap().airborne());
                    mid = game.save();
                }
                18250 => {
                    game = checkpoint(&game);
                    assert_eq!(
                        game.world()
                            .units()
                            .filter(|u| matches!(game.world().lc7_arrival(u), Some(1 | 2)))
                            .count(),
                        1
                    );
                }
                _ => (),
            }
            if game.finished() {
                break;
            }
        }
        assert_eq!(goal(&game).goals(), [1; 3]);
        assert_eq!(goal(&game).outcome(), Some(true));
        let saved = checkpoint(&game).save();
        let recording = tape.finish().unwrap();
        let mut replayed = Vec::new();
        let end = replay::play(land, &recording[..], |tick| replayed.push(tick)).unwrap();
        assert_eq!(replayed, trace);
        assert_eq!(end.save(), saved);
        if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
            let mut log = Vec::new();
            for tick in trace {
                writeln!(log, "{tick}").unwrap();
            }
            for (name, bytes) in [
                ("orbital.txt", log),
                ("orbital.rec", recording),
                ("orbital-mid.save", mid),
                ("orbital.save", saved),
            ] {
                std::fs::File::create_new(std::path::Path::new(&dir).join(name))
                    .unwrap()
                    .write_all(&bytes)
                    .unwrap();
            }
        }
    }
}
