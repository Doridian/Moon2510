//! Last LC mission. Base loss counters use the destroyed building's
//! origin, not the locations of the shot or individual footprint tiles.
use super::*;
const INITIAL: u32 = 782;
const LC: Player = Player(1);
const UCS: Player = Player(0);

#[derive(Debug, Clone)]
pub(crate) struct Relief {
    pub(super) route: Option<std::sync::Arc<super::path::relief::Route>>,
    points: [Pos; 47],
    profiles: [Combat; 15],
    losses: [u8; 4],
    issued: [u32; 5],
    arrivals: BTreeMap<UnitId, u8>,
    // First issued ID in the missile group. All 21 are created together,
    // so a save cannot substitute an untracked escort for a fallen leader.
    first_missile: Option<UnitId>,
}
fn group(k: usize) -> usize {
    match k {
        0..=5 => 0,
        6..=9 => 1,
        10..=11 => 2,
        12..=13 => 3,
        _ => 4,
    }
}
impl Relief {
    pub(crate) fn new(points: [Pos; 47], profiles: [Combat; 15]) -> Self {
        Self {
            route: None,
            points,
            profiles,
            losses: [0; 4],
            issued: [0; 5],
            arrivals: BTreeMap::new(),
            first_missile: None,
        }
    }
    pub(super) fn remove(&mut self, u: &Unit) {
        self.arrivals.remove(&u.id);
        if u.player == LC && u.building().is_some() {
            for (n, p) in self.losses.iter_mut().zip(&self.points[42..46]) {
                if p.x.abs_diff(u.pos.x) <= 20 && p.y.abs_diff(u.pos.y) <= 20 {
                    *n += 1;
                }
            }
        }
    }
}
impl World {
    pub fn lc10(&self) -> bool {
        self.relief.is_some()
    }
    pub fn lc10_point(&self, i: usize) -> Option<Pos> {
        let r = self.relief.as_ref()?;
        Some(
            r.points[match i {
                0..=41 => i,
                50..=53 => i - 8,
                _ => return None,
            }],
        )
    }
    pub fn lc10_losses(&self) -> [u8; 4] {
        self.relief.as_ref().map_or([0; 4], |r| r.losses)
    }
    pub fn lc10_missiles(&self) -> [Option<UnitId>; 3] {
        std::array::from_fn(|i| {
            let r = self.relief.as_ref()?;
            let id = UnitId::new(r.first_missile?.get().checked_add(i as u32)?)?;
            (r.arrivals.get(&id) == Some(&14)).then_some(id)
        })
    }
    pub fn lc10_arrival(&self, u: &Unit) -> Option<usize> {
        self.relief
            .as_ref()?
            .arrivals
            .get(&u.id)
            .copied()
            .map(usize::from)
    }
    pub fn lc10_issued(&self) -> [u32; 5] {
        self.relief.as_ref().map_or([0; 5], |r| r.issued)
    }
    pub(crate) fn set_lc10(&mut self, kit: Relief, defender: Product) -> Result<(), Error> {
        if self.last_id != INITIAL {
            return Err(Error::InvalidProfile);
        }
        self.setup_lc_access(&kit.points[1..4])?;
        self.relief = Some(kit);
        self.set_lc(defender, None)
    }
    pub(super) fn lc10_rally_valid(&self, u: &Unit, p: Pos) -> bool {
        self.relief.as_ref().is_some_and(|r| {
            u.player == UCS
                && u.combat.weapon.is_some()
                && u.layer == Layer::Surface
                && (r.points[2] == p || r.points[4..=14].contains(&p))
        })
    }
    // Slot 0 allies execute recorded movement. Merge them with the LC side
    // for diplomacy, but keep their orders and script count separate.
    pub fn lc10_armed(&self, player: Player) -> u32 {
        self.units()
            .filter(|u| {
                u.player == player
                    && u.building().is_none()
                    && u.combat.weapon.is_some()
                    && !matches!(self.lc10_arrival(u), Some(12..))
            })
            .count() as u32
    }
    pub fn lc10_scripted(&self, id: UnitId) -> bool {
        self.relief
            .as_ref()
            .and_then(|r| r.arrivals.get(&id))
            .is_some_and(|&i| i >= 12)
    }
    fn reinforce(&mut self, index: usize, origin: usize, to: Option<usize>) {
        let r = self.relief.as_ref().expect("LC10");
        let from = r.points[origin];
        let layer = if index < 3 {
            Layer::Tunnel
        } else {
            Layer::Surface
        };
        let at = if layer == Layer::Tunnel {
            (0..self.land.height())
                .flat_map(|y| (0..self.land.width()).map(move |x| Pos { x, y }))
                .filter(|&p| {
                    self.standable_on(layer, p)
                        && !self.gates.contains(&p)
                        && self.unit_at_on(layer, p).is_none()
                })
                .min_by_key(|p| (p.x.abs_diff(from.x) + p.y.abs_diff(from.y), p.y, p.x))
        } else {
            self.shore_tiles(from, 1).into_iter().next()
        };
        let Some(at) = at else { return };
        let role = Role::Vehicle {
            kind: VehicleKind::Profiled,
            reload: 0,
            cargo: 0,
            order: to.map_or(Order::Idle, |i| {
                // The three leaders share point 39. Each following triple
                // covers the next east, south and southeast positions.
                let mut p = r.points[i];
                if index == 14 {
                    let n = r.issued[4] as u16;
                    if n % 3 != 1 {
                        p.x = p.x.saturating_add(n / 3);
                    }
                    if !n.is_multiple_of(3) {
                        p.y = p.y.saturating_add(n / 3);
                    }
                    if !self.standable(p) {
                        p = r.points[i];
                    }
                }
                Order::Move(p)
            }),
        };
        if self.require_spare_id().is_err() {
            return;
        }
        let Ok(id) = self.place_on(if index < 10 { UCS } else { LC }, at, role, layer) else {
            return;
        };
        let r = self.relief.as_mut().expect("LC10");
        if index == 14 && r.issued[4] == 0 {
            r.first_missile = Some(id);
        }
        r.issued[group(index)] += 1;
        r.arrivals.insert(id, index as u8);
        let c = r.profiles[index];
        self.apply_profile(id, c);
    }
    pub(crate) fn lc10_start(&mut self) {
        for _ in 0..5 {
            for i in 0..3 {
                self.reinforce(i, 3 - i, None)
            }
        }
        for _ in 0..4 {
            for k in [3, 4, 5, 5] {
                self.reinforce(k, 0, Some(if k == 5 { 5 } else { 4 }))
            }
        }
        self.refresh_vision();
    }
    pub(crate) fn lc10_wave(&mut self, n: usize) {
        for _ in 0..n {
            for k in 6..10 {
                self.reinforce(k, if k < 8 && self.tick < 60000 { 0 } else { 15 }, None)
            }
        }
        self.refresh_vision();
    }
    pub(crate) fn lc10_support(&mut self) {
        for _ in 0..5 {
            for k in 10..12 {
                self.reinforce(k, 46, None)
            }
        }
        self.refresh_vision();
    }
    pub(crate) fn lc10_relief(&mut self) {
        for i in 0..32 {
            self.reinforce(12 + i % 2, 0, Some(if i % 4 == 0 { 40 } else { 41 }));
        }
        self.refresh_vision();
    }
    pub(crate) fn lc10_launch(&mut self) {
        for _ in 0..21 {
            self.reinforce(14, 0, Some(39));
        }
        self.refresh_vision();
    }
    pub(crate) fn lc10_attack(&mut self, index: usize) {
        self.lc_surface_attack(self.lc10_point(index).expect("LC10 target"));
    }
    pub(super) fn write_lc10(&self, b: &mut Vec<u8>) {
        let r = self.relief.as_ref().expect("LC10");
        for p in r.points {
            b.extend(p.x.to_le_bytes());
            b.extend(p.y.to_le_bytes())
        }
        for c in r.profiles {
            snapshot::write_combat(b, c)
        }
        b.extend(r.losses);
        for n in r.issued {
            b.extend(n.to_le_bytes())
        }
        b.extend(r.first_missile.map_or(0, UnitId::get).to_le_bytes());
        b.extend((r.arrivals.len() as u32).to_le_bytes());
        for (id, k) in &r.arrivals {
            b.extend(id.get().to_le_bytes());
            b.push(*k);
        }
    }
    pub(super) fn read_lc10(&mut self, i: &mut snapshot::Reader<'_>) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let mut r = Relief::new([Pos { x: 0, y: 0 }; 47], [Combat::STOCK; 15]);
        for p in &mut r.points {
            *p = i.pos()?;
        }
        for c in &mut r.profiles {
            *c = i.combat()?;
        }
        r.losses = i.take()?;
        for n in &mut r.issued {
            *n = u32::from_le_bytes(i.take()?);
        }
        r.first_missile = UnitId::new(u32::from_le_bytes(i.take()?));
        let n = u32::from_le_bytes(i.take()?) as usize;
        if n > self.units.len() {
            return Err(bad);
        }
        let mut last = INITIAL;
        for _ in 0..n {
            let id = i.id()?;
            let [kind] = i.take()?;
            if id.get() <= last || kind >= 15 {
                return Err(bad);
            }
            last = id.get();
            r.arrivals.insert(id, kind);
        }
        self.relief = Some(r);
        Ok(())
    }
    pub(super) fn validate_lc10(&self) -> Result<(), Error> {
        let Some(r) = &self.relief else { return Ok(()) };
        let bad = Error::InvalidSnapshot;
        let k = self.lc_kit.ok_or(bad)?;
        let limits = [
            if self.tick >= 405 { 31 } else { 0 },
            if self.tick >= 8416 { 11 * 56 } else { 0 },
            if self.tick >= 15416 { 5 * 10 } else { 0 },
            if self.tick >= 90000 { 32 } else { 0 },
            if self.tick >= 90400 { 21 } else { 0 },
        ];
        if k.initial != INITIAL
            || k.factories != 17
            || k.mines != 9
            || k.profiles.is_some()
            || self.gates.len() != 3
            || r.losses
                .iter()
                .any(|n| u32::from(*n) + self.conquest_counts(LC).1 > 84)
            || r.issued.into_iter().zip(limits).any(|(a, b)| a > b)
            || r.profiles
                .iter()
                .any(|c| !c.valid(false) || c.weapon.is_none())
            || r.points
                .iter()
                .any(|p| p.x >= self.land.width() || p.y >= self.land.height())
            || u64::from(INITIAL)
                + u64::from(self.accounts[1].production[0].launched)
                + r.issued.map(u64::from).iter().sum::<u64>()
                != u64::from(self.last_id)
        {
            return Err(bad);
        }
        let prefix = INITIAL + r.issued[..4].iter().sum::<u32>();
        let first = r.first_missile.map_or(0, UnitId::get);
        if (first == 0) != (r.issued[4] == 0)
            || first != 0 && (first <= prefix || first > self.last_id - r.issued[4] + 1)
        {
            return Err(bad);
        }
        for i in 0..r.issued[4] {
            let id = UnitId::new(first + i).ok_or(bad)?;
            if self.unit(id).is_some() && r.arrivals.get(&id) != Some(&14) {
                return Err(bad);
            }
        }
        let mut live = [0; 5];
        for (&id, &k) in &r.arrivals {
            let u = self.unit(id).ok_or(bad)?;
            let n = usize::from(k);
            if (n == 14 && !id.get().checked_sub(first).is_some_and(|i| i < r.issued[4]))
                || (n != 14 && first != 0 && id.get() >= first)
                || u.player != if n < 10 { UCS } else { LC }
                || u.combat != r.profiles[n]
                || u.is_aircraft()
                || !matches!(
                    u.role,
                    Role::Vehicle {
                        kind: VehicleKind::Profiled,
                        cargo: 0,
                        ..
                    }
                )
            {
                return Err(bad);
            }
            live[group(n)] += 1;
        }
        if live.into_iter().zip(r.issued).any(|(a, b)| a > b) {
            return Err(bad);
        }
        Ok(())
    }
}
#[cfg(test)]
mod tests {
    use super::*;
    use crate::{mesh::Footprint, objective::Objective};

    fn start() -> crate::session::Session {
        let land = crate::interchange::relief_land();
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
        for i in 0..782u16 {
            let at = Pos {
                x: 1 + i % 40,
                y: 1 + i / 40,
            };
            if i < 84 {
                let kind = match i {
                    0..=16 => 33,
                    17..=25 => 31,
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
            } else if i < 676 {
                let id = w.outpost(at, false, Footprint::SINGLE).unwrap();
                w.set_initial_profile(id, plain, 100).unwrap();
            } else {
                let id = w.spawn(if i < 692 { LC } else { UCS }, at).unwrap();
                w.set_initial_profile(id, equipped, 100).unwrap();
            }
        }
        let mut points = [Pos { x: 48, y: 39 }; 47];
        for (p, x) in points[1..4].iter_mut().zip([10, 20, 30]) {
            *p = Pos { x, y: 36 };
        }
        points[4] = Pos { x: 5, y: 44 };
        points[5] = Pos { x: 51, y: 55 };
        points[39] = Pos { x: 52, y: 43 };
        points[42] = Pos { x: 2, y: 3 };
        crate::session::Session::start_lc10(
            w,
            Relief::new(points, [equipped; 15]),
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
    fn relief_interchange() {
        let end = crate::interchange::mission(start(), "relief", 400);
        assert!(matches!(end.objective(),Objective::Lc10(m) if m.enabled()==[true,false]));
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
    fn relief_orders_restore_without_the_path_cache() {
        let (mut w, mut m) = opening();
        for t in [1, 22, 405, 416, 60000] {
            step(&mut w, &mut m, t);
        }
        assert_eq!(w.lc10_issued()[0], 31);
        assert_eq!(w.units().filter(|u| u.layer() == Layer::Tunnel).count(), 15);
        assert!(w.relief.as_ref().unwrap().route.is_some());
        let mut copy = restore(&w).unwrap();
        assert!(copy.relief.as_ref().unwrap().route.is_none());
        let mut other = Objective::decode(&m.encode(), &copy).unwrap();
        for t in (60001..=60020).chain([68000, 76000, 84000, 90000, 90400]) {
            step(&mut w, &mut m, t);
            step(&mut copy, &mut other, t);
            assert!(w.snapshot() == copy.snapshot());
            assert_eq!(m, other);
        }
        let restored = restore(&w).unwrap();
        assert_eq!(w.lc10_issued(), [31, 0, 0, 32, 21]);
        assert_eq!(Objective::decode(&m.encode(), &restored).unwrap(), m);
        let [first, second, _] = w.lc10_missiles();
        assert!(first.is_some() && first != second);
        assert_eq!(
            w.issue(
                LC,
                Command::Stop {
                    unit: first.unwrap()
                }
            ),
            Err(Error::WrongUnitType)
        );
        let mut corrupt = w.clone();
        corrupt.relief.as_mut().unwrap().first_missile = second;
        assert!(restore(&corrupt).is_err());
        let mut bad = m.encode();
        bad[1] = 1;
        assert!(Objective::decode(&bad, &w).is_err());
        for id in w.lc10_missiles().into_iter().flatten() {
            let lost = w.units.remove(&id).unwrap();
            w.relief.as_mut().unwrap().remove(&lost);
        }
        for t in [90609, 90659, 90660] {
            step(&mut w, &mut m, t);
            let Objective::Lc10(g) = m else {
                unreachable!()
            };
            assert_eq!(g.outcome(), (t == 90660).then_some(false));
            assert_eq!(Objective::decode(&m.encode(), &w).unwrap(), m);
        }
    }
    #[test]
    fn first_outpost_loss_leaves_a_second_objective() {
        let (mut w, mut m) = opening();
        for t in [1, 22, 405] {
            step(&mut w, &mut m, t);
        }
        for id in 1..=11 {
            let u = w.units.remove(&UnitId::new(id).unwrap()).unwrap();
            w.relief.as_mut().unwrap().remove(&u);
        }
        step(&mut w, &mut m, 416);
        let Objective::Lc10(g) = m else {
            unreachable!()
        };
        assert_eq!(g.goals(), [2, 0]);
        assert_eq!(g.timers(), [8416, 15416, 90000, 6416, 4416, 60000, 0, 0]);
        w.units
            .retain(|_, u| u.player != LC || u.building().is_none());
        for t in [517, 567, 568] {
            step(&mut w, &mut m, t);
            let Objective::Lc10(g) = m else {
                unreachable!()
            };
            assert_eq!(g.goals(), [2, 2]);
            assert_eq!(g.outcome(), (t == 568).then_some(false));
        }
    }
}
