//! LS_ED_M10 uses the original industrial base, a field army and a small
//! fleet of supplies. Keep their IDs distinct from paid vehicles and raids.
use super::*;

const HUMAN: Player = Player(1);
const LC: Player = Player(0);
const INITIAL: u32 = 581;
const SITES: usize = 21;

#[derive(Debug, Clone)]
pub(super) struct Finale {
    points: [Pos; 20],
    profiles: [Combat; 3],
    shapes: [Footprint; SITES],
    pub(super) building_lost: bool,
}

pub(super) fn supplied(kind: Building) -> u32 {
    [8, 0, 1, 8, 4][kind as usize]
}

impl Finale {
    pub(super) fn shape(&self, id: UnitId) -> Option<Footprint> {
        self.shapes.get((id.get() - 1) as usize).copied()
    }
}

impl World {
    pub fn ed10(&self) -> bool {
        self.scenario == Scenario::Ed10
    }
    pub(crate) fn set_ed10(
        &mut self,
        recipe: Recipe,
        points: [Pos; 20],
        profiles: [Combat; 3],
    ) -> Result<(), Error> {
        if self.last_id != INITIAL || self.units.len() != INITIAL as usize {
            return Err(Error::InvalidProfile);
        }
        self.start_ed_construction(recipe, UnitId::new(INITIAL).ok_or(Error::InvalidProfile)?)?;
        let mut shapes = [Footprint::SINGLE; SITES];
        for u in self.units.values_mut() {
            match u.id.get() {
                1..=21 => shapes[(u.id.get() - 1) as usize] = u.footprint(),
                24..=31 => {
                    if let Role::Vehicle { kind, .. } = &mut u.role {
                        *kind = VehicleKind::Carrier
                    }
                }
                _ => (),
            }
        }
        self.finale = Some(Finale {
            points,
            profiles,
            shapes,
            building_lost: false,
        });
        self.scenario = Scenario::Ed10;
        self.finish_ed_setup()
    }
    pub fn ed10_point(&self, i: usize) -> Option<Pos> {
        self.finale.as_ref()?.points.get(i).copied()
    }
    pub fn ed10_arrival(&self, u: &Unit) -> Option<usize> {
        if u.id.get() <= INITIAL || u.player != LC {
            return None;
        }
        self.finale
            .as_ref()?
            .profiles
            .iter()
            .position(|c| *c == u.combat)
    }
    pub(crate) fn ed10_building_loss(&self) -> bool {
        self.finale.as_ref().is_some_and(|d| d.building_lost)
    }
    pub(super) fn ed10_can_rally(&self, u: &Unit, to: Pos) -> bool {
        self.tick >= 15824
            && u.player == LC
            && u.weapon_damage().is_some()
            && self
                .finale
                .as_ref()
                .is_some_and(|f| f.points[14..].contains(&to))
    }
    pub(crate) fn ed10_wave(&mut self) {
        let Some(f) = &self.finale else { return };
        let (points, profiles) = (f.points, f.profiles);
        let to = points[14 + usize::from(self.draw_random() % 6)];
        let triples = (self.armed_count(HUMAN).max(4) + 2).min(48) as usize / 3;
        // The third vehicle of each group arrives at a different entry.
        // Allocate in script order, including when the entrances are crowded.
        for _ in 0..triples {
            for (i, profile) in profiles.into_iter().enumerate() {
                let Some(&at) = self
                    .shore_tiles(points[if i == 2 { 12 } else { 13 }], 1)
                    .first()
                else {
                    continue;
                };
                if self.require_spare_id().is_err() {
                    break;
                }
                if let Ok(id) = self.place_vehicle(LC, at, false) {
                    self.apply_profile(id, profile)
                }
            }
        }
        for u in self
            .units
            .values_mut()
            .filter(|u| u.player == LC && u.weapon_damage().is_some())
        {
            if let Role::Vehicle { order, .. } = &mut u.role {
                *order = Order::Rally(to);
                u.check = None;
            }
        }
        self.refresh_vision();
    }
    pub(super) fn write_ed10(&self, b: &mut Vec<u8>) {
        let d = self.finale.as_ref().expect("ED10");
        for p in d.points {
            b.extend(p.x.to_le_bytes());
            b.extend(p.y.to_le_bytes());
        }
        for c in d.profiles {
            snapshot::write_combat(b, c);
        }
        for shape in d.shapes {
            b.extend(shape.raw().to_le_bytes());
        }
    }
    pub(super) fn read_ed10(&mut self, r: &mut snapshot::Reader<'_>) -> Result<(), Error> {
        let mut points = [Pos { x: 0, y: 0 }; 20];
        for p in &mut points {
            *p = r.pos()?;
        }
        let mut profiles = [Combat::STOCK; 3];
        for c in &mut profiles {
            *c = r.combat()?;
        }
        let mut shapes = [Footprint::SINGLE; SITES];
        for s in &mut shapes {
            *s = Footprint::decode(u32::from_le_bytes(r.take()?))
                .map_err(|_| Error::InvalidSnapshot)?;
        }
        self.constructor_id = UnitId::new(INITIAL);
        self.finale = Some(Finale {
            points,
            profiles,
            shapes,
            building_lost: false,
        });
        Ok(())
    }
    pub(super) fn validate_ed10(&self) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let d = self.finale.as_ref().ok_or(bad)?;
        if self.participants != 3
            || self.last_id < INITIAL
            || self.constructor_id != UnitId::new(INITIAL)
            || self.tick == 0 && self.lost_units() != 0
            || d.points.iter().any(|p| self.land.point(p.x, p.y).is_none())
            || d.points[12..].iter().any(|&p| !self.standable(p))
            || !Self::ed2_profiles(d.profiles)
        {
            return Err(bad);
        }
        let mut paid = self.accounts[1]
            .production
            .into_iter()
            .map(|p| u64::from(p.launched))
            .sum::<u64>();
        for kind in Building::ALL {
            paid += u64::from(self.completed_buildings(HUMAN, kind).ok_or(bad)?);
        }
        let waves = self.tick.saturating_sub(1324) / 14500;
        let arrivals = u64::from(self.last_id - INITIAL)
            .checked_sub(paid)
            .ok_or(bad)?;
        let mut live = 0;
        for u in self.units() {
            let id = u.id.get();
            let profiled = matches!(
                u.role,
                Role::Vehicle {
                    kind: VehicleKind::Profiled,
                    cargo: 0,
                    ..
                }
            );
            if id <= INITIAL && (u.player == HUMAN) != (id <= 60 || id == INITIAL) {
                return Err(bad);
            }
            let valid = match id {
                1..=21 => {
                    let k = match id {
                        1..=8 => Building::PowerPlant,
                        9 => Building::Base,
                        10..=17 => Building::Mine,
                        _ => Building::Refinery,
                    };
                    !u.is_outpost()
                        && u.building() == Some(k)
                        && d.shape(u.id) == Some(u.footprint())
                }
                22..=23 | 61..=549 => u.is_outpost() && !u.is_dormant(),
                24..=31 => u.is_carrier() && u.combat.weapon.is_none(),
                32..=51 | 566..=580 => profiled && u.combat.weapon.is_some(),
                52..=60 | 550..=565 => profiled && u.combat.weapon.is_none(),
                INITIAL => u.is_builder(),
                _ if u.player == LC => {
                    live += 1;
                    profiled && self.ed10_arrival(u).is_some()
                }
                _ => true,
            };
            if !valid {
                return Err(bad);
            }
        }
        if arrivals > waves * 48 || live > arrivals {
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
        let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
        let r = crate::world::tests::builder_recipe();
        let tank = Combat {
            weapon: Some(Weapon::test_gun()),
            ..Combat::STOCK
        };
        for id in 1..=INITIAL {
            let at = Pos {
                x: ((id - 1) % 32) as u16,
                y: ((id - 1) / 32) as u16,
            };
            let owner = if id <= 60 || id == INITIAL { HUMAN } else { LC };
            let key = match id {
                1..=21 => {
                    let kind = match id {
                        1..=8 => Building::PowerPlant,
                        9 => Building::Base,
                        10..=17 => Building::Mine,
                        _ => Building::Refinery,
                    };
                    w.ed6_facility(at, kind, r.plan(kind).combat, Footprint::SINGLE)
                }
                22..=23 | 61..=549 => w.hostile_outpost(owner, at, false, Footprint::SINGLE),
                32..=51 | 566..=580 => w.spawn_profile(owner, at, tank, 100),
                _ => w.spawn_profile(owner, at, Combat::STOCK, 100),
            }
            .unwrap();
            assert_eq!(key.get(), id);
        }
        crate::session::Session::start_ed10(
            w,
            r,
            [Pos { x: 7, y: 29 }; 20],
            [
                tank,
                Combat { armor: 1, ..tank },
                Combat { armor: 2, ..tank },
            ],
        )
        .unwrap()
    }
    fn opening() -> (World, Objective) {
        let game = start();
        (game.world().clone(), game.objective())
    }
    #[test]
    #[ignore = "release cross-platform campaign replay"]
    fn raidfinal_interchange() {
        let end = crate::interchange::mission(start(), "raidfinal", 15820);
        assert_eq!(end.world().last_id, INITIAL + 21);
    }
    fn advance(w: &mut World, g: &mut Objective, to: u64) {
        while w.tick() < to {
            let before = g.before_battle(w);
            w.advance_clock().unwrap();
            g.after_battle(w, before);
        }
    }
    fn eliminate(w: &mut World, g: &mut Objective, remove: impl Fn(&Unit) -> bool) {
        let before = g.before_battle(w);
        w.advance_clock().unwrap();
        let mut building = false;
        w.units.retain(|_, u| {
            let lost = remove(u);
            building |= lost && u.building().is_some();
            !lost
        });
        w.finale.as_mut().unwrap().building_lost = building;
        g.after_battle(w, before);
    }
    fn restore(w: &mut World, g: &mut Objective) {
        w.refresh_vision();
        *w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        *g = Objective::decode(&g.encode(), w).unwrap()
    }
    #[test]
    fn final_lc_vehicle_blocks_win_and_nine_buildings_stop_the_timer() {
        let (mut w, mut g) = opening();
        advance(&mut w, &mut g, 15823);
        let state = w.random_state();
        advance(&mut w, &mut g, 15824);
        assert_ne!(w.random_state(), state);
        assert_eq!(w.last_id, INITIAL + 21);
        restore(&mut w, &mut g);
        eliminate(&mut w, &mut g, |u| {
            u.player == LC && u.building().is_some() && u.id.get() > 70
        });
        assert!(matches!(g,Objective::Ed10(e) if e.timers()==[0,30324]));
        eliminate(&mut w, &mut g, |u| u.id.get() == 70);
        assert!(matches!(g,Objective::Ed10(e) if e.timers()==[0,0]));
        eliminate(&mut w, &mut g, |u| u.player == LC && u.id.get() != 550);
        restore(&mut w, &mut g);
        advance(&mut w, &mut g, 16000);
        assert!(!g.complete());
        eliminate(&mut w, &mut g, |u| u.player == LC);
        restore(&mut w, &mut g);
        advance(&mut w, &mut g, 16072);
        assert!(matches!(g,Objective::Ed10(e) if e.outcome()==Some(true)&&e.goals()==[1]));
        restore(&mut w, &mut g);
    }
    #[test]
    fn reject_pre_wave_markers_and_unpaid_ids() {
        let (mut w, _) = opening();
        let id = UnitId::new(566).unwrap();
        let at = w.ed10_point(14).unwrap();
        let mut early = w.clone();
        if let Role::Vehicle { order, .. } = &mut early.units.get_mut(&id).unwrap().role {
            *order = Order::Rally(at);
        }
        assert!(World::restore(early.land().clone(), &early.snapshot()).is_err());
        w.advance_clock().unwrap();
        w.last_id += 1;
        assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
    }
    #[test]
    fn ed_wipe_takes_priority_on_simultaneous_losses() {
        let (mut w, mut g) = opening();
        advance(&mut w, &mut g, 1324);
        eliminate(&mut w, &mut g, |_| true);
        advance(&mut w, &mut g, 1326);
        assert!(matches!(g,Objective::Ed10(e) if e.goals()==[2]&&e.outcome().is_none()));
        restore(&mut w, &mut g);
        let mut bad = g.encode();
        bad[1] = 1;
        assert!(Objective::decode(&bad, &w).is_err());
        advance(&mut w, &mut g, 1347);
        assert!(matches!(g,Objective::Ed10(e) if e.outcome()==Some(false)));
        restore(&mut w, &mut g);
    }
}
