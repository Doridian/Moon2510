//! ED8. The four neutral command centers stay separate from ED production
//! even after capture. Store only monotone arrival intervals for raiders.
use super::*;
const HUMAN: Player = Player(1);
const ED: Player = Player(0);
const NEUTRAL: Player = Player(2);
const INITIAL: u32 = 671;
const SUPPLIED: [u32; 5] = [7, 9, 1, 4, 2];
const DATES: [u64; 4] = [16620, 32620, 48620, 64620];
fn supply_helicopter(id: u32) -> bool {
    matches!(id, 74..=79 | 98..=99 | 140..=143 | 199..=200)
}
pub(super) fn supplied(kind: Building) -> u32 {
    SUPPLIED[kind as usize]
}

#[derive(Debug, Clone, Copy)]
struct Wave {
    after: u32,
    count: u8,
}
impl Wave {
    fn index(self, id: UnitId) -> Option<usize> {
        let i = id.get().checked_sub(self.after)?.checked_sub(1)?;
        (i < u32::from(self.count)).then_some(i as usize)
    }
}

#[derive(Debug, Clone)]
pub(super) struct CommandCenters {
    points: [Pos; 19],
    profiles: [Combat; 2],
    pub(super) aa: Weapon,
    carriers: [UnitId; 4],
    sites: BTreeMap<UnitId, (Building, Footprint)>,
    targets: [UnitId; 4],
    waves: Vec<Wave>,
}

impl CommandCenters {
    pub(super) fn shape(&self, id: UnitId) -> Option<Footprint> {
        self.sites.get(&id).map(|s| s.1)
    }

    pub(super) fn free_unit(&self, id: UnitId) -> bool {
        self.carriers.contains(&id)
    }
    // Waves allocate before combat. A carrier unloaded on the same tick
    // follows the wave's last ID, even if none of the raiders survived.
    pub(super) fn permits_delivery(&self, pad: UnitId, carrier: UnitId, tick: u64) -> bool {
        self.arrival(pad).is_none()
            && self.waves.iter().zip(DATES).all(|(wave, date)| {
                if tick >= date {
                    carrier.get() > wave.after.saturating_add(u32::from(wave.count))
                } else {
                    carrier.get() <= wave.after
                }
            })
    }

    fn arrival(&self, id: UnitId) -> Option<usize> {
        self.waves.iter().find_map(|w| w.index(id)).map(|i| i % 2)
    }
}
impl World {
    pub fn ed8(&self) -> bool {
        self.scenario == Scenario::Ed8
    }
    pub(crate) fn set_ed8(
        &mut self,
        recipe: Recipe,
        points: [Pos; 19],
        profiles: [Combat; 2],
        aa: Weapon,
    ) -> Result<(), Error> {
        if self.tick != 0
            || self.participants != 7
            || self.last_id != INITIAL
            || self.scenario != Scenario::Skirmish
            || self.recipe.is_some()
        {
            return Err(Error::InvalidProfile);
        }
        let builder = UnitId::new(INITIAL).expect("ED8 constructor");
        self.enable_constructor(recipe, builder)?;
        let mut carriers = vec![];
        let mut sites = BTreeMap::new();
        for u in self
            .units
            .values_mut()
            .filter(|u| u.player == HUMAN && u.id < builder)
        {
            if let Role::Vehicle { kind, .. } = &mut u.role {
                *kind = VehicleKind::Carrier;
                carriers.push(u.id);
            } else {
                sites.insert(
                    u.id,
                    (u.building().ok_or(Error::InvalidProfile)?, u.footprint()),
                );
            }
        }
        let mut targets = [builder; 4];
        for (id, &at) in targets.iter_mut().zip(&points[10..14]) {
            let u = self.unit_at(at).ok_or(Error::InvalidProfile)?;
            if u.player != NEUTRAL || !u.is_outpost() {
                return Err(Error::InvalidProfile);
            }
            *id = u.id;
        }
        self.scenario = Scenario::Ed8;
        self.rcc = Some(CommandCenters {
            points,
            profiles,
            aa,
            carriers: carriers.try_into().map_err(|_| Error::InvalidProfile)?,
            sites,
            targets,
            waves: vec![],
        });
        self.credits[2] = 0;
        self.finish_ed_setup()
    }
    pub fn ed8_point(&self, i: usize) -> Option<Pos> {
        self.rcc.as_ref()?.points.get(i).copied()
    }
    pub fn ed8_centers(&self) -> [Option<UnitId>; 4] {
        self.rcc.as_ref().map_or([None; 4], |d| {
            d.targets.map(|id| self.unit(id).map(Unit::id))
        })
    }
    pub fn ed8_arrival(&self, u: &Unit) -> Option<usize> {
        self.rcc.as_ref()?.arrival(u.id)
    }
    pub(super) fn ed8_rotor(&self, u: &Unit) -> bool {
        // Gunships can start spinning on the tick of their arrival, never before.
        u.player == ED
            && (supply_helicopter(u.id.get())
                || self.rcc.as_ref().is_some_and(|d| {
                    d.waves.iter().zip(DATES).any(|(wave, date)| {
                        wave.index(u.id).is_some_and(|i| i % 2 == 1)
                            && self
                                .tick
                                .checked_sub(date - 1)
                                .is_some_and(|age| age >= u.minimum_flight_ticks())
                    })
                }))
    }
    pub(super) fn ed8_can_rally(&self, u: &Unit, to: Pos) -> bool {
        self.ed8_arrival(u).is_some()
            && self
                .rcc
                .as_ref()
                .is_some_and(|d| d.points[15..].contains(&to))
    }
    pub(super) fn ed8_equip(&mut self, id: UnitId) {
        let aa = self.rcc.as_ref().expect("ED8").aa;
        let unit = self.units.get_mut(&id).expect("new tank");
        unit.air.weapon = AirWeapon::Separate(aa);
        unit.air.rounds = aa.magazine.map_or(0, |m| m.capacity);
    }
    // Model sabotage with a parked noncombat support vehicle. Read all four
    // before assigning ownership so iteration order cannot affect capture.
    pub(crate) fn ed8_capture(&mut self) {
        let ids = self.ed8_centers().map(|id| {
            id.filter(|&id| {
                let target = &self.units[&id];
                target.player == NEUTRAL
                    && self.units().any(|u| {
                        u.player == HUMAN
                            && (u.is_carrier() || u.is_builder())
                            && u.command().is_none()
                            && u.construction().is_none()
                            && u.pos.distance(target.closest_tile(u.pos)) <= 1
                    })
            })
        });
        for id in ids.into_iter().flatten() {
            self.units.get_mut(&id).expect("captured center").player = HUMAN;
        }
        if ids.iter().any(Option::is_some) {
            self.refresh_vision();
        }
    }
    pub fn ed8_armed(&self) -> u32 {
        self.armed_count(HUMAN) as u32
    }
    pub(crate) fn ed8_wave(&mut self) {
        let Some(d) = &self.rcc else { return };
        let (points, profiles) = (d.points, d.profiles);
        let target = points[15 + usize::from(self.draw_random() % 4)];
        let count = (self.ed8_armed().div_ceil(2).min(24) * 2) as usize;
        let after = self.last_id;
        for (i, at) in self.shore_tiles(points[5], count).into_iter().enumerate() {
            if self.require_spare_id().is_err() {
                break;
            }
            let Ok(id) = self.place_vehicle(ED, at, false) else {
                break;
            };
            self.apply_profile(id, profiles[i % 2]);
            if i % 2 == 1 {
                let u = self.units.get_mut(&id).expect("new aircraft");
                u.flight = Some(Flight::new(true));
                u.air.weapon = AirWeapon::Shared;
            }
        }
        self.rcc.as_mut().expect("ED8").waves.push(Wave {
            after,
            count: (self.last_id - after) as u8,
        });
        for u in self
            .units
            .values_mut()
            .filter(|u| u.player == ED && u.combat.weapon.is_some())
        {
            if let Role::Vehicle { order, .. } = &mut u.role {
                *order = Order::Rally(target);
                u.check = None;
            }
        }
        self.refresh_vision();
    }
    pub(super) fn write_ed8(&self, b: &mut Vec<u8>) {
        let d = self.rcc.as_ref().expect("ED8");
        for pt in d.points {
            b.extend(pt.x.to_le_bytes());
            b.extend(pt.y.to_le_bytes());
        }
        for c in d.profiles {
            snapshot::write_combat(b, c);
        }
        b.push(
            (u8::from(d.aa.magazine.is_some()) << 2) | (u8::from(d.aa.burst_hold.is_some()) << 4),
        );
        snapshot::write_weapon(b, d.aa);
        for id in d.carriers.into_iter().chain(d.targets) {
            b.extend(id.get().to_le_bytes())
        }
        for (&id, &(k, shape)) in &d.sites {
            b.extend(id.get().to_le_bytes());
            b.push(k as u8);
            b.extend(shape.raw().to_le_bytes());
        }
        b.push(d.waves.len() as u8);
        for wave in &d.waves {
            b.extend(wave.after.to_le_bytes());
            b.push(wave.count);
        }
    }
    pub(super) fn read_ed8(&mut self, input: &mut snapshot::Reader<'_>) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let mut points = [Pos { x: 0, y: 0 }; 19];
        for p in &mut points {
            *p = input.pos()?;
        }
        let mut profiles = [Combat::STOCK; 2];
        for c in &mut profiles {
            *c = input.combat()?;
        }
        let [flags] = input.take()?;
        if flags & !(4 | 16) != 0 {
            return Err(bad);
        }
        let aa = input.weapon(flags)?;
        let mut carriers = [input.id()?; 4];
        for id in &mut carriers[1..] {
            *id = input.id()?;
        }
        let mut targets = [input.id()?; 4];
        for id in &mut targets[1..] {
            *id = input.id()?;
        }
        let mut sites = BTreeMap::new();
        for _ in 0..SUPPLIED.iter().sum::<u32>() {
            let id = input.id()?;
            let [tag] = input.take()?;
            let k = *Building::ALL.get(usize::from(tag)).ok_or(bad)?;
            let shape = Footprint::decode(u32::from_le_bytes(input.take()?)).map_err(|_| bad)?;
            if sites.last_key_value().is_some_and(|(&prev, _)| prev >= id) {
                return Err(bad);
            }
            sites.insert(id, (k, shape));
        }
        let [count] = input.take()?;
        if usize::from(count) > DATES.len() {
            return Err(bad);
        }
        let mut waves = vec![];
        for _ in 0..count {
            let after = u32::from_le_bytes(input.take()?);
            let [count] = input.take()?;
            waves.push(Wave { after, count });
        }
        self.constructor_id = UnitId::new(INITIAL);
        self.rcc = Some(CommandCenters {
            points,
            profiles,
            aa,
            carriers,
            sites,
            targets,
            waves,
        });
        Ok(())
    }
    pub(super) fn validate_ed8(&self) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let d = self.rcc.as_ref().ok_or(bad)?;
        if self.participants != 7
            || self.last_id < INITIAL
            || self.constructor_id != UnitId::new(INITIAL)
            || self.tick == 0 && (self.last_id != INITIAL || self.lost_units() != 0)
            || !d.carriers.windows(2).all(|pair| pair[0] < pair[1])
            || !d
                .profiles
                .iter()
                .all(|c| c.valid(false) && c.weapon.is_some())
            || !matches!(d.profiles[1].travel, Travel::Vehicle { .. })
            || !(Combat {
                weapon: Some(d.aa),
                ..Combat::STOCK
            })
            .valid(false)
            || !d.points.iter().all(|&at| self.standable(at))
            || d.targets.into_iter().collect::<BTreeSet<_>>().len() != 4
            || d.targets.into_iter().enumerate().any(|(i, id)| {
                id.get() >= INITIAL
                    || d.sites.contains_key(&id)
                    || d.carriers.contains(&id)
                    || self.unit(id).is_some_and(|u| {
                        !u.is_outpost()
                            || !u.occupies(d.points[10 + i])
                            || !matches!(u.player, NEUTRAL | HUMAN)
                            || u.player == HUMAN && self.tick < 858
                    })
            })
        {
            return Err(bad);
        }
        for id in d.carriers {
            if id.get() >= INITIAL
                || d.sites.contains_key(&id)
                || self.unit(id).is_some_and(|u| {
                    u.player != HUMAN || !u.is_carrier() || u.combat.weapon.is_some()
                })
            {
                return Err(bad);
            }
        }
        let mut supplied = [0; 5];
        for (&id, &(k, s)) in &d.sites {
            *supplied.get_mut(k as usize).ok_or(bad)? += 1;
            if id.get() >= INITIAL
                || self.unit(id).is_some_and(|u| {
                    u.player != HUMAN
                        || u.is_outpost()
                        || u.building() != Some(k)
                        || u.footprint() != s
                })
            {
                return Err(bad);
            }
        }
        if supplied != SUPPLIED {
            return Err(bad);
        }
        self.check_ed8_waves(d)?;

        let mut totals = [0; 4];
        for u in self.units() {
            let mut air = AirWeapon::None;
            if let Some(i) = d.arrival(u.id) {
                if u.player != ED
                    || u.combat != d.profiles[i]
                    || !matches!(
                        u.role,
                        Role::Vehicle {
                            kind: VehicleKind::Profiled,
                            cargo: 0,
                            ..
                        }
                    )
                    || u.is_aircraft() != (i == 1)
                {
                    return Err(bad);
                }
                if i == 1 {
                    air = AirWeapon::Shared;
                }
            } else if u.id.get() < INITIAL {
                // The installed opening has exactly these unarmed EDUAS1 supply
                // helicopters. A lost one cannot pass its flight state to a carrier.
                let supply = supply_helicopter(u.id.get());
                if u.is_aircraft() != supply
                    || supply && u.player != ED
                    || u.combat.weapon.is_some()
                {
                    return Err(bad);
                }
                if d.targets.contains(&u.id) {
                    totals[0] += 1
                } else if u.player == NEUTRAL && u.is_outpost() {
                    totals[1] += 1
                } else if u.player == ED {
                    totals[2 + usize::from(u.is_outpost())] += 1
                } else if u.player != HUMAN || !(d.sites.contains_key(&u.id) || d.free_unit(u.id)) {
                    return Err(bad);
                }
            } else if u.player != HUMAN || u.is_aircraft() {
                return Err(bad);
            } else if u.combat.weapon.is_some() {
                air = self.factory_gun(AirWeapon::Separate(d.aa));
            }
            if u.air.weapon != air {
                return Err(bad);
            }
        }
        if totals
            .into_iter()
            .zip([4, 4, 31, 604])
            .any(|(n, max)| n > max)
        {
            return Err(bad);
        }
        Ok(())
    }
    fn check_ed8_waves(&self, d: &CommandCenters) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let mut issued = INITIAL;
        let mut sum = INITIAL;
        for (i, w) in d.waves.iter().enumerate() {
            if DATES[i] > self.tick || w.after < issued || w.count > 48 {
                return Err(bad);
            }
            issued = w.after.checked_add(u32::from(w.count)).ok_or(bad)?;
            sum += u32::from(w.count);
        }
        if u64::from(sum) + self.ed_paid_completions()? != u64::from(self.last_id)
            || issued > self.last_id
        {
            return Err(bad);
        }
        Ok(())
    }

    pub(crate) fn ed8_dates_match(&self, last: u32) -> bool {
        self.rcc
            .as_ref()
            .is_some_and(|d| d.waves.len() == DATES.partition_point(|&at| at <= u64::from(last)))
    }
}
#[cfg(test)]
mod tests {
    use super::*;
    use crate::objective::Objective;
    fn start() -> crate::session::Session {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 11);
        let recipe = crate::world::tests::builder_recipe();
        let gun = Weapon::test_gun();
        let tank = Combat {
            weapon: Some(gun),
            travel: Travel::Vehicle { straight: 5 },
            ..Combat::STOCK
        };
        let mut points = [Pos { x: 6, y: 6 }; 19];
        for i in 0..635 {
            let at = Pos {
                x: i % 32,
                y: 10 + i / 32,
            };
            if supply_helicopter(u32::from(i) + 1) {
                let id = w
                    .spawn_profile(
                        ED,
                        at,
                        Combat {
                            weapon: None,
                            ..tank
                        },
                        100,
                    )
                    .unwrap();
                w.configure_aviation(id, Some(true), AirWeapon::None)
                    .unwrap();
            } else if i < 618 {
                w.hostile_outpost(ED, at, false, Footprint::SINGLE).unwrap();
            } else {
                w.spawn_profile(ED, at, recipe.carrier.combat, 100).unwrap();
            }
        }
        for i in 0..8 {
            let at = Pos { x: 2 + 3 * i, y: 1 };
            if i < 4 {
                points[10 + i as usize] = at;
            }
            w.hostile_outpost(NEUTRAL, at, false, Footprint::SINGLE)
                .unwrap();
        }
        for kind in Building::ALL {
            for i in 0..supplied(kind) {
                w.ed6_facility(
                    Pos {
                        x: 1 + i as u16,
                        y: 3 + kind as u16,
                    },
                    kind,
                    recipe.plan(kind).combat,
                    Footprint::SINGLE,
                )
                .unwrap();
            }
        }
        for i in 0..5 {
            w.spawn_profile(
                HUMAN,
                Pos { x: 2 + i * 3, y: 2 },
                recipe.carrier.combat,
                100,
            )
            .unwrap();
        }
        crate::session::Session::start_ed8(w, recipe, points, [tank; 2], gun).unwrap()
    }
    fn opening() -> (World, Objective) {
        let game = start();
        (game.world().clone(), game.objective())
    }
    #[test]
    #[ignore = "release cross-platform campaign replay"]
    fn centers_interchange() {
        let end = crate::interchange::mission(start(), "centers", 615);
        assert!(matches!(end.objective(), Objective::Ed8(m) if m.controls()));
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
    fn delivery_ids_exclude_wave_slots_even_after_death() {
        let (mut w, _) = opening();
        let d = w.rcc.as_mut().unwrap();
        let id = |n| UnitId::new(INITIAL + n).unwrap();
        d.waves.push(Wave {
            after: INITIAL + 2,
            count: 4,
        });
        let t = DATES[0];
        assert!(d.permits_delivery(id(1), id(2), t - 1));
        assert!(!d.permits_delivery(id(1), id(2), t));
        assert!(!d.permits_delivery(id(1), id(4), t));
        assert!(d.permits_delivery(id(1), id(7), t));
        assert!(!d.permits_delivery(id(4), id(7), t));
    }

    #[test]
    fn ed8_supply_rotors_take_off_unarmed_and_preserve_their_slot() {
        let (mut w, _) = opening();
        let unit = UnitId::new(74).unwrap();
        let truck = UnitId::new(619).unwrap();
        let restore = |x: &World| World::restore(x.land().clone(), &x.snapshot());
        let mut bad = w.clone();
        bad.units.get_mut(&unit).unwrap().flight = None;
        assert!(restore(&bad).is_err());
        bad.units.get_mut(&truck).unwrap().flight = Some(Flight::new(true));
        assert!(restore(&bad).is_err());
        let mut bad = w.clone();
        bad.units.get_mut(&unit).unwrap().flight = Some(Flight::new(false));
        assert!(restore(&bad).is_err());

        w.issue(
            ED,
            Command::Move {
                unit,
                to: Pos { x: 25, y: 6 },
            },
        )
        .unwrap();
        w.step().unwrap();
        assert_eq!(w.units[&unit].flight_phase(), Some(FlightPhase::SpinUp));
        let mut replay = restore(&w).unwrap();
        for _ in 0..36 {
            w.step().unwrap();
            replay.step().unwrap();
        }
        let craft = &w.units[&unit];
        assert!(craft.in_flight());
        assert!(craft.weapon_damage().is_none() && craft.anti_air_damage().is_none());
        assert_eq!(restore(&w).unwrap().snapshot(), replay.snapshot());
    }

    #[test]
    fn ed8_shared_gunship_cannot_claim_flight_before_arrival() {
        let (mut w, mut g) = opening();
        advance(&mut w, &mut g, 880);
        let unit = w
            .units()
            .find(|u| u.is_factory() && w.powered(u.id()))
            .unwrap()
            .id();
        w.issue(HUMAN, Command::Produce { unit }).unwrap();
        for _ in 0..2 {
            let before = g.before_battle(&mut w);
            w.step().unwrap();
            g.after_battle(&w, before);
        }
        assert_eq!(w.ed8_armed(), 1);
        advance(&mut w, &mut g, DATES[0]);
        resume(&mut w, &mut g);
        let id = w
            .units()
            .find(|u| w.ed8_arrival(u) == Some(1))
            .unwrap()
            .id();
        assert_eq!(w.units[&id].air.weapon, AirWeapon::Shared);
        let mut bad = w.clone();
        bad.units.get_mut(&id).unwrap().air = AirDefense::default();
        assert!(World::restore(bad.land().clone(), &bad.snapshot()).is_err());
        let mut flight = Flight::cruising();
        flight.rotor = true;
        w.units.get_mut(&id).unwrap().flight = Some(flight);
        assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
    }

    #[test]
    fn custom_ground_tank_preserves_scripted_mounts() {
        crate::world::tests::check_ed_factory_mounts(start());
    }

    #[test]
    fn parked_carriers_capture_after_the_camera_and_save() {
        let (mut w, mut g) = opening();
        advance(&mut w, &mut g, 620);
        let before = g.before_battle(&mut w);
        w.units.retain(|_, u| u.player != ED || !u.is_outpost());
        w.advance_clock().unwrap();
        g.after_battle(&w, before);
        resume(&mut w, &mut g);
        advance(&mut w, &mut g, 857);
        resume(&mut w, &mut g);
        assert!(!g.complete());
        advance(&mut w, &mut g, 858);
        assert!(g.complete());
        resume(&mut w, &mut g);
        let d = w.rcc.as_mut().unwrap();
        d.targets[0] = d.targets[1];
        assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
    }
    #[test]
    fn deadlines_and_destroyed_center_are_terminal() {
        let (mut w, mut g) = opening();
        advance(&mut w, &mut g, 661);
        let mut lost = w.clone();
        let mut failed = g;
        let before = failed.before_battle(&mut lost);
        lost.units.remove(&lost.ed8_centers()[0].unwrap());
        lost.advance_clock().unwrap();
        failed.after_battle(&lost, before);
        assert!(matches!(failed,Objective::Ed8(e) if e.goals()==[0,2,0]&&e.outcome()==Some(false)));
        resume(&mut lost, &mut failed);
        advance(&mut w, &mut g, 72000);
        assert!(matches!(g,Objective::Ed8(e) if e.goals()==[2,0,0]&&e.outcome()==Some(false)));
        resume(&mut w, &mut g);
    }
}
