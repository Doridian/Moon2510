//! LS_ED_M09. The two radar units are the first scripted placements.
//! Persist their original IDs through casualties and late reinforcements.
use super::*;

const HUMAN: Player = Player(1);
const ENEMY: Player = Player(0);
const NEUTRAL: Player = Player(2);
const STRUCTURES: u32 = 314;
const FIRST: u32 = STRUCTURES + 1;
const INITIAL: u32 = STRUCTURES + 22;

#[derive(Debug, Clone)]
pub(super) struct Radar {
    points: [Pos; 22],
    pub(super) profiles: [Combat; 6],
    hq: UnitId,
}
impl World {
    pub fn ed9(&self) -> bool {
        self.scenario == Scenario::Ed9
    }
    pub(crate) fn set_ed9(
        &mut self,
        recipe: Recipe,
        points: [Pos; 22],
        profiles: [Combat; 6],
    ) -> Result<(), Error> {
        if self.tick != 0
            || self.participants != 7
            || self.scenario != Scenario::Skirmish
            || !recipe.valid()
            || self.last_id != INITIAL
        {
            return Err(Error::InvalidProfile);
        }
        let hq = self.unit_at(points[2]).ok_or(Error::InvalidProfile)?.id();
        self.radar = Some(Radar {
            points,
            profiles,
            hq,
        });
        self.recipe = Some(recipe);
        self.scenario = Scenario::Ed9;
        self.credits[2] = 0;
        self.finish_ed_setup()
    }
    pub fn ed9_point(&self, n: usize) -> Option<Pos> {
        let i = match n {
            0..=8 => n,
            20..=31 => n - 11,
            _ => return None,
        };
        Some(self.radar.as_ref()?.points[i])
    }
    pub fn ed9_radars(&self) -> [Option<UnitId>; 2] {
        [FIRST, FIRST + 1].map(|n| {
            self.radar
                .as_ref()
                .and_then(|_| UnitId::new(n))
                .filter(|&id| self.unit(id).is_some())
        })
    }
    pub fn ed9_positioned(&self) -> [bool; 2] {
        let Some(at) = self.ed9_point(25) else {
            return [false; 2];
        };
        self.ed9_radars().map(|id| {
            id.and_then(|i| self.unit(i))
                .is_some_and(|u| WeaponRange::half_distance(u.pos, at) < 6)
        })
    }
    pub fn ed9_hq(&self) -> Option<UnitId> {
        self.unit(self.radar.as_ref()?.hq).map(Unit::id)
    }
    pub fn ed9_captured(&self) -> bool {
        self.ed9_hq()
            .is_some_and(|id| self.units[&id].player == HUMAN)
    }
    pub fn ed9_arrival(&self, u: &Unit) -> Option<usize> {
        let d = self.radar.as_ref()?;
        if u.id.get() <= INITIAL {
            return None;
        }
        if Some(u.id) == self.constructor_id {
            return Some(2);
        }
        if u.player != ENEMY {
            return None;
        }
        d.profiles[..2].iter().position(|c| *c == u.combat)
    }
    pub(super) fn ed9_can_rally(&self, u: &Unit, to: Pos) -> bool {
        self.ed9_arrival(u).is_some_and(|n| n < 2)
            && self
                .radar
                .as_ref()
                .is_some_and(|d| d.points[4..9].contains(&to))
    }
    pub(crate) fn ed9_builder(&mut self) {
        if let Some(d) = &self.radar
            && let Some(&at) = self.shore_tiles(d.points[21], 1).first()
        {
            self.deploy_constructor(at);
        }
    }
    pub(crate) fn ed9_capture(&mut self) {
        let Some(id) = self.ed9_hq() else { return };
        let hq = &self.units[&id];
        if hq.player == NEUTRAL
            && self.units().any(|u| {
                u.player == HUMAN
                    && (u.is_carrier() || u.is_builder())
                    && u.command().is_none()
                    && u.pos.distance(hq.closest_tile(u.pos)) <= 1
            })
        {
            self.units
                .get_mut(&id)
                .expect("neutral headquarters")
                .player = HUMAN;
            self.refresh_vision();
        }
    }
    // Native #541 with mask 0x200f counts any weapon on these regular
    // vehicles. The EDUMW3 escorts have EDCAA1 guns, despite there being
    // no aircraft to shoot. Neither radar vehicles nor carriers count.
    fn ed9_armed(&self) -> usize {
        self.units()
            .filter(|u| {
                u.player == HUMAN
                    && u.building().is_none()
                    && (u.weapon_damage().is_some() || (FIRST + 2..=INITIAL).contains(&u.id.get()))
            })
            .count()
    }

    pub(crate) fn ed9_wave(&mut self) {
        let Some(d) = &self.radar else { return };
        let (points, profiles) = (d.points, d.profiles);
        let to = points[4 + usize::from(self.draw_random() % 5)];
        let n = (self.ed9_armed() + 2).min(48) / 2 * 2;
        for (i, at) in self.shore_tiles(points[3], n).into_iter().enumerate() {
            if self.require_spare_id().is_err() {
                break;
            }
            let Ok(id) = self.place_vehicle(ENEMY, at, false) else {
                break;
            };
            self.apply_profile(id, profiles[i % 2]);
        }
        for u in self
            .units
            .values_mut()
            .filter(|u| u.player == ENEMY && u.combat.weapon.is_some())
        {
            if let Role::Vehicle { order, .. } = &mut u.role {
                *order = Order::Rally(to);
                u.check = None;
            }
        }
        self.refresh_vision();
    }
    pub(super) fn write_ed9(&self, b: &mut Vec<u8>) {
        let d = self.radar.as_ref().expect("ED9");
        for p in d.points {
            b.extend(p.x.to_le_bytes());
            b.extend(p.y.to_le_bytes());
        }
        for c in d.profiles {
            snapshot::write_combat(b, c);
        }
        b.extend(d.hq.get().to_le_bytes());
        b.extend(self.constructor_id.map_or(0, UnitId::get).to_le_bytes());
    }
    pub(super) fn read_ed9(&mut self, r: &mut snapshot::Reader<'_>) -> Result<(), Error> {
        let mut points = [Pos { x: 0, y: 0 }; 22];
        for p in &mut points {
            *p = r.pos()?;
        }
        let mut profiles = [Combat::STOCK; 6];
        for c in &mut profiles {
            *c = r.combat()?;
        }
        let hq = r.id()?;
        self.constructor_id = UnitId::new(u32::from_le_bytes(r.take()?));
        self.radar = Some(Radar {
            points,
            profiles,
            hq,
        });
        Ok(())
    }
    pub(super) fn validate_ed9(&self) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let d = self.radar.as_ref().ok_or(bad)?;
        if self.participants != 7
            || self.last_id < INITIAL
            || self.tick == 0 && self.lost_units() != 0
            || d.hq.get() > STRUCTURES
            || !d.points.iter().all(|&p| self.standable(p))
            || !d.profiles.iter().all(|c| c.valid(false))
            || d.profiles[..2].iter().any(|p| p.weapon.is_none())
            || d.profiles[2..4].iter().any(|p| p.weapon.is_some())
            || d.profiles[4].weapon.is_none()
            || d.profiles[5].weapon.is_some()
        {
            return Err(bad);
        }
        let paid = self.ed_paid_completions()?;
        let waves = (self.tick.saturating_sub(6200) / 11500).saturating_mul(48);
        let sent = u64::from(self.last_id - INITIAL)
            .checked_sub(paid + u64::from(self.constructor_id.is_some()))
            .ok_or(bad)?;
        if sent > waves
            || self.constructor_id.is_none() && paid != 0
            || self.constructor_id.is_some_and(|id| {
                id.get() <= INITIAL || self.tick < 1347 || u64::from(id.get() - INITIAL) > sent + 1
            })
        {
            return Err(bad);
        }
        let mut live = 0;
        for u in self.units() {
            let n = u.id.get();
            if n <= STRUCTURES {
                if !u.is_outpost()
                    || u.is_dormant()
                    || if u.id == d.hq {
                        !u.occupies(d.points[2]) || !matches!(u.player, NEUTRAL | HUMAN)
                    } else {
                        u.player != ENEMY
                    }
                {
                    return Err(bad);
                }
            } else if n <= INITIAL {
                let i = if n < FIRST + 2 {
                    3
                } else {
                    4 + (n - FIRST) as usize % 2
                };
                if u.player != HUMAN
                    || u.combat != d.profiles[i]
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
            } else if u.player == ENEMY {
                if self.ed9_arrival(u).is_none() || u.building().is_some() {
                    return Err(bad);
                }
                live += 1;
            } else if u.player != HUMAN
                || self.constructor_id.is_none_or(|id| u.id < id)
                || u.is_outpost()
                || u.is_builder() && u.combat != d.profiles[2]
            {
                return Err(bad);
            }
        }
        if live > sent {
            return Err(bad);
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::objective::Objective;
    fn start() -> crate::session::Session {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 23);
        let recipe = crate::world::tests::builder_recipe();
        let weapon = Weapon::test_gun();
        let tank = Combat {
            weapon: Some(weapon),
            travel: Travel::Vehicle { straight: 5 },
            ..Combat::STOCK
        };
        let scout = Combat {
            travel: Travel::Vehicle { straight: 3 },
            ..Combat::STOCK
        };
        let mut points = [Pos { x: 8, y: 8 }; 22];
        points[2] = Pos { x: 20, y: 12 };
        points[14] = Pos { x: 5, y: 6 };
        for i in 0..313 {
            w.hostile_outpost(
                ENEMY,
                Pos {
                    x: i % 32,
                    y: 16 + i / 32,
                },
                false,
                Footprint::SINGLE,
            )
            .unwrap();
        }
        w.hostile_outpost(NEUTRAL, points[2], false, Footprint::SINGLE)
            .unwrap();
        for i in 0..22 {
            w.spawn_profile(
                HUMAN,
                Pos { x: i, y: 2 },
                if i < 2 || i % 2 == 1 { scout } else { tank },
                100,
            )
            .unwrap();
        }
        crate::session::Session::start_ed9(
            w,
            recipe,
            points,
            [tank, Combat { armor: 1, ..tank }, scout, scout, tank, scout],
        )
        .unwrap()
    }
    fn opening() -> (World, Objective) {
        let game = start();
        (game.world().clone(), game.objective())
    }
    #[test]
    #[ignore = "release cross-platform campaign replay"]
    fn radars_interchange() {
        // Cross the first radar poll and a visibility update.
        let end = crate::interchange::mission(start(), "radars", 720);
        assert_eq!(end.world().ed9_positioned(), [false; 2]);
    }
    fn advance(w: &mut World, g: &mut Objective, t: u64) {
        while w.tick() < t {
            let before = g.before_battle(w);
            w.advance_clock().unwrap();
            g.after_battle(w, before);
        }
    }
    fn resume(w: &mut World, g: &mut Objective) {
        w.refresh_vision();
        *w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        *g = Objective::decode(&g.encode(), w).unwrap();
    }
    #[test]
    fn ed9_anti_air_escorts_count_until_lost_without_unlocking_ground_attacks() {
        let (mut w, mut g) = opening();
        let flak = UnitId::new(FIRST + 3).unwrap();
        assert_eq!(w.ed9_armed(), 20);
        assert!(!w.units[&flak].can_attack_ground());
        advance(&mut w, &mut g, 100);
        w.units.remove(&flak);
        resume(&mut w, &mut g);
        assert_eq!(w.ed9_armed(), 19);
        advance(&mut w, &mut g, 17700);
        assert_eq!(w.conquest_counts(ENEMY), (20, 313));
        resume(&mut w, &mut g);
    }

    #[test]
    fn radar_loss_and_late_reinforcements() {
        let (mut w, mut g) = opening();
        advance(&mut w, &mut g, 17699);
        let before = w.random_state();
        advance(&mut w, &mut g, 17700);
        assert_ne!(w.random_state(), before);
        assert_eq!(w.conquest_counts(ENEMY), (22, 313));
        resume(&mut w, &mut g);
        let before = g.before_battle(&mut w);
        w.units.remove(&w.ed9_radars()[1].unwrap());
        w.advance_clock().unwrap();
        g.after_battle(&w, before);
        resume(&mut w, &mut g);
        advance(&mut w, &mut g, 17813);
        assert!(matches!(g,Objective::Ed9(e) if e.outcome()==Some(false)&&e.goals()==[2,0,0,0]));
        resume(&mut w, &mut g);
    }
    fn positioned() -> (World, Objective) {
        let (mut w, g) = opening();
        for (index, id) in w.ed9_radars().map(Option::unwrap).into_iter().enumerate() {
            w.units.get_mut(&id).unwrap().pos = Pos {
                x: 5 + index as u16,
                y: 6,
            };
        }
        (w, g)
    }

    #[test]
    fn ed9_mining_cannot_precede_the_constructor_grant() {
        let (mut w, mut g) = positioned();
        let mine = Pos { x: 9, y: 7 };
        w.land = Arc::new(w.land().clone().with_deposit(10, 5, 8));
        advance(&mut w, &mut g, 1358);
        assert!(matches!(g, Objective::Ed9(e) if e.controls()));
        let builder = w.constructor_id.unwrap();
        let step = |w: &mut World, g: &mut Objective| {
            let before = g.before_battle(w);
            w.step().unwrap();
            g.after_battle(w, before);
        };
        for (building, at) in [
            (Building::PowerPlant, Pos { x: 7, y: 8 }),
            (Building::Base, Pos { x: 8, y: 7 }),
            (Building::Mine, mine),
            (Building::Refinery, Pos { x: 9, y: 8 }),
        ] {
            w.issue(
                HUMAN,
                Command::Construct {
                    unit: builder,
                    building,
                    at,
                },
            )
            .unwrap();
            for _ in 0..2 {
                step(&mut w, &mut g);
            }
        }
        let base = w
            .units()
            .find(|u| u.player() == HUMAN && u.production().is_some())
            .unwrap()
            .id();
        w.issue(HUMAN, Command::Produce { unit: base }).unwrap();
        for _ in 0..2 {
            step(&mut w, &mut g);
        }
        let unit = w.units().find(|u| u.is_carrier()).unwrap().id();
        w.issue(HUMAN, Command::Harvest { unit, at: mine }).unwrap();
        // Four powered ticks elapsed while building the refinery and carrier.
        for _ in 4..World::ED_EXTRACTION_TICKS {
            step(&mut w, &mut g);
        }
        assert_eq!(w.ed_mining(), Some((160, 8)));
        resume(&mut w, &mut g);
        // A later radar poll is legal in isolation, but moving placement
        // forward by one poll leaves too little time to extract this load.
        let mut forged = g.encode();
        forged[4..8].copy_from_slice(&824u32.to_le_bytes());
        assert!(Objective::decode(&forged, &w).is_err());
        let refinery = w
            .units()
            .find(|u| u.building() == Some(Building::Refinery))
            .unwrap()
            .id();
        let mine_id = w.unit_at(mine).unwrap().id();
        for _ in World::ED_EXTRACTION_TICKS..World::ED_MINE_TICKS {
            step(&mut w, &mut g);
        }
        assert_eq!(w.ed_transfer_at(unit), Some((mine_id, 0)));
        resume(&mut w, &mut g);
        for _ in 0..World::ED_PICKUP_TICK {
            step(&mut w, &mut g);
        }
        assert_eq!(w.unit(unit).unwrap().cargo(), 8);
        resume(&mut w, &mut g);
        for _ in World::ED_PICKUP_TICK..World::ED_TRANSFER_TICKS {
            step(&mut w, &mut g);
        }
        assert_eq!(w.ed_transfer_at(unit), None);
        for _ in 0..10 {
            step(&mut w, &mut g);
            if w.ed_transfer_at(unit).is_some() {
                break;
            }
        }
        assert_eq!(w.ed_transfer_at(unit), Some((refinery, 0)));
        resume(&mut w, &mut g);
        for _ in 0..World::ED_DELIVERY_TICK {
            step(&mut w, &mut g);
        }
        assert_eq!(w.unit(unit).unwrap().cargo(), 0);
        assert_eq!(w.ed_unloading_at(refinery), Some(0));
        assert_eq!(w.ed_refining(), None);
        resume(&mut w, &mut g);
        for _ in 0..World::ED_UNLOAD_TICKS {
            step(&mut w, &mut g);
        }
        assert_eq!(w.ed_unloading_at(refinery), None);
        assert_eq!(w.ed_refining(), Some((1, 0)));
        assert_eq!(w.income(HUMAN), 0);
        for _ in 0..5 {
            step(&mut w, &mut g);
        }
        assert_eq!(w.ed_refining(), Some((1, 5)));
        assert_eq!(w.income(HUMAN), 25);
        resume(&mut w, &mut g);
        for _ in 0..46 {
            step(&mut w, &mut g);
        }
        assert_eq!(w.income(HUMAN), 250);
        assert_eq!(w.ed_refining(), None);
        resume(&mut w, &mut g);
    }

    #[test]
    fn capture_needs_both_radars_and_an_idle_constructor() {
        let (mut w, mut g) = positioned();
        advance(&mut w, &mut g, 1346);
        assert!(!w.has_constructor());
        resume(&mut w, &mut g);
        advance(&mut w, &mut g, 1347);
        let id = w.constructor_id.unwrap();
        w.units.get_mut(&id).unwrap().pos = Pos { x: 20, y: 13 };
        resume(&mut w, &mut g);
        assert!(!w.ed9_captured());
        advance(&mut w, &mut g, 1360);
        assert!(g.complete() && w.ed9_captured());
        resume(&mut w, &mut g);
        w.radar.as_mut().unwrap().hq = id;
        assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
    }
}
