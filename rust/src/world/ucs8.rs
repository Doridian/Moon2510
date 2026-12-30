//! LS_UCS_M08. Keep the script-issued unit ranges apart from factory products.
//! The rescue group is neutral until the script gives it to the human.
use super::*;
const REBEL: Player = Player(0);
const HUMAN: Player = Player(1);
const GUARD: Player = Player(3);
const OPENING: [(u64, u8); 4] = [(56, 8), (309, 5), (624, 9), (1695, 5)];

#[derive(Clone, Debug)]
pub(super) struct Vanguard {
    profiles: [Combat; 7],
    pub(super) launcher: Weapon,
    points: [Pos; 20],
    // Each batch is contiguous; normal production can run between batches.
    batches: Vec<(u32, u8)>,
    transferred: bool,
}
impl Vanguard {
    fn arrival(&self, id: UnitId) -> Option<(usize, usize)> {
        let k = self
            .batches
            .partition_point(|(first, _)| *first <= id.get())
            .checked_sub(1)?;
        let (first, count) = self.batches[k];
        let n = id.get().checked_sub(first)?;
        (n < u32::from(count)).then_some((k, n as usize))
    }
    fn slot(&self, id: UnitId) -> Option<usize> {
        let (k, n) = self.arrival(id)?;
        Some(match k {
            0 => usize::from(n != 0),
            1..=3 => 2,
            _ => 3 + n % 4,
        })
    }
    fn to(&self, k: usize, n: usize) -> Pos {
        match k {
            0 => Pos {
                x: self.points[n].x - 12,
                ..self.points[n]
            },
            1 => self.points[10],
            2 => self.points[14],
            3 => self.points[17],
            _ => self.points[1], // recurring waves choose either P1 or P2
        }
    }
}

impl World {
    pub(super) fn prepare_alliance(&mut self, mut kit: ConquestKit) -> Result<ConquestKit, Error> {
        if self.tick != 0
            || self.scenario != Scenario::Skirmish
            || !matches!(self.participants, 7 | 15)
            || self.recipe.is_some()
        {
            return Err(Error::InvalidProfile);
        }
        let builder = UnitId::new(self.last_id).ok_or(Error::InvalidProfile)?;
        let unit = self.units.get_mut(&builder).ok_or(Error::InvalidProfile)?;
        if unit.player != HUMAN
            || !matches!(
                unit.role,
                Role::Vehicle {
                    kind: VehicleKind::Profiled,
                    ..
                }
            )
        {
            return Err(Error::InvalidProfile);
        }
        kit.builder = unit.combat;
        if !kit.valid() {
            return Err(Error::InvalidProfile);
        }
        unit.role = Role::Builder {
            order: Order::Idle,
            site: None,
        };
        self.kit = Some(kit);
        self.constructor_id = Some(builder);
        self.scenario = Scenario::UcsConquest;
        Ok(kit)
    }
    pub(crate) fn set_ucs8(
        &mut self,
        kit: ConquestKit,
        profiles: [Combat; 7],
        points: [Pos; 20],
        launcher: Weapon,
    ) -> Result<(), Error> {
        let kit = self.prepare_alliance(kit)?;
        self.vanguard = Some(Vanguard {
            profiles,
            launcher,
            points,
            batches: Vec::new(),
            transferred: false,
        });
        for slot in 0..3 {
            self.credits[slot] = self.starting_credits(slot);
        }
        self.register_air_roster()?;
        self.start_exploration(false)?;
        self.validate_conquest(kit)
    }
    pub fn ucs8(&self) -> bool {
        self.vanguard.is_some()
    }
    pub fn ucs8_point(&self, i: usize) -> Option<Pos> {
        self.vanguard.as_ref()?.points.get(i).copied()
    }
    pub fn ucs8_arrival(&self, u: &Unit) -> Option<usize> {
        self.vanguard.as_ref()?.slot(u.id)
    }
    pub fn ucs8_heroes(&self) -> [Option<UnitId>; 2] {
        let Some(v) = &self.vanguard else {
            return [None; 2];
        };
        let pc = self.constructor_id.and_then(|i| UnitId::new(i.get() - 1));
        let fang = v.batches.first().and_then(|b| UnitId::new(b.0));
        [pc, fang].map(|id| id.filter(|i| self.units.contains_key(i)))
    }
    pub fn ucs8_transferred(&self) -> bool {
        self.vanguard.as_ref().is_some_and(|v| v.transferred)
    }
    pub(super) fn ucs8_can_rally(&self, u: &Unit, to: Pos) -> bool {
        let Some(v) = &self.vanguard else {
            return false;
        };
        v.arrival(u.id).is_some_and(|(k, n)| {
            if k >= 4 {
                v.points[1..=2].contains(&to)
            } else if k == 2 {
                v.points[14] == to
            } else {
                v.to(k, n) == to
            }
        })
    }
    pub(crate) fn ucs8_transfer(&mut self) {
        let Some(v) = &mut self.vanguard else { return };
        v.transferred = true;
        for u in self.units.values_mut().filter(|u| u.player == GUARD) {
            u.player = HUMAN;
        }
        self.refresh_vision();
    }
    pub(crate) fn ucs8_wave(&mut self, t: u32) {
        let Some(v) = &self.vanguard else { return };
        let k = v.batches.len();
        let points = v.points;
        let profiles = v.profiles;
        let launcher = v.launcher;
        let mut target = None;
        let count = if let Some(&(time, count)) = OPENING.get(k) {
            if time != u64::from(t) {
                return;
            }
            count
        } else {
            let choice = usize::from(self.draw_random() % 2);
            target = Some(points[1 + choice]);
            // Native #541, mask 0x200f, counts weapons on any mount,
            // including the UCSCAA2 vehicles with no ground gun.
            let armed = |p| {
                self.units()
                    .filter(|u| {
                        u.player == p
                            && u.building().is_none()
                            && (u.weapon_damage().is_some() || u.anti_air_damage().is_some())
                    })
                    .count() as i32
            };
            ((armed(HUMAN) - armed(REBEL)).clamp(8, 40) / 4 * 4) as u8
        };
        let player = if k == 0 { GUARD } else { REBEL };
        // The two gate objects describe one entrance. Stage the five tunnel
        // vehicles at its surface mouth, then apply their surface rally.
        let origin = points[match k {
            0 => 0,
            1 => 9,
            2 => 11,
            3 => 8,
            _ => 18 + usize::from(target == Some(points[2])),
        }];
        if k >= u16::MAX as usize
            || self.last_id.checked_add(u32::from(count)).is_none()
            || self.shore_tiles(origin, count.into()).len() != count.into()
        {
            return;
        }
        self.vanguard
            .as_mut()
            .expect("UCS8")
            .batches
            .push((self.last_id + 1, count));
        for n in 0..count {
            let n = usize::from(n);
            let at = self.shore_tiles(if k == 0 { points[n] } else { origin }, 1)[0];
            let id = self
                .place_vehicle(player, at, false)
                .expect("reserved UCS8 arrival");
            let v = self.vanguard.as_ref().expect("UCS8");
            let to = target.unwrap_or_else(|| v.to(k, n));
            let slot = v.slot(id).expect("UCS8 wave");
            self.apply_profile(id, profiles[slot]);
            if slot >= 5 {
                let air = &mut self.units.get_mut(&id).expect("UCS8 arrival").air;
                air.weapon = AirWeapon::Separate(launcher);
                air.rounds = launcher.magazine.map_or(0, |m| m.capacity);
            }
            if let Role::Vehicle { order, .. } =
                &mut self.units.get_mut(&id).expect("UCS8 arrival").role
            {
                *order = Order::Rally(to);
            }
        }
        if player == GUARD {
            self.credits[3] = 0;
        }
        self.refresh_vision();
    }
    pub(super) fn write_ucs8(&self, bytes: &mut Vec<u8>) {
        let v = self.vanguard.as_ref().expect("UCS8");
        for c in v.profiles {
            snapshot::write_combat(bytes, c);
        }
        snapshot::write_mount(bytes, v.launcher);
        for p in v.points {
            bytes.extend(p.x.to_le_bytes());
            bytes.extend(p.y.to_le_bytes());
        }
        bytes.push(v.transferred.into());
        bytes.extend((v.batches.len() as u16).to_le_bytes());
        for &(id, n) in &v.batches {
            bytes.extend(id.to_le_bytes());
            bytes.push(n);
        }
    }
    pub(super) fn read_ucs8(&mut self, input: &mut snapshot::Reader<'_>) -> Result<(), Error> {
        let mut profiles = [Combat::STOCK; 7];
        for c in &mut profiles {
            *c = input.combat()?;
        }
        let launcher = input.mount()?;
        let mut points = [Pos { x: 0, y: 0 }; 20];
        for p in &mut points {
            *p = input.pos()?
        }
        let transferred = input.flag()?;
        let mut batches = Vec::new();
        for _ in 0..u16::from_le_bytes(input.take()?) {
            let id = input.id()?.get();
            let [n] = input.take()?;
            batches.push((id, n));
        }
        self.vanguard = Some(Vanguard {
            profiles,
            launcher,
            points,
            batches,
            transferred,
        });
        Ok(())
    }
    // Fang's transfer changes ownership only for arrivals after the builder.
    // Their issued ranges depend on factory orders during the mission.
    pub(super) fn matches_ucs8_deployment(&self, opening: &World) -> bool {
        let (Some(v), Some(initial)) = (&self.vanguard, &opening.vanguard) else {
            return false;
        };
        self.matches_alliance_opening(opening)
            && v.points == initial.points
            && v.profiles == initial.profiles
            && v.launcher == initial.launcher
    }
    pub(super) fn validate_ucs8(&self) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let v = self.vanguard.as_ref().ok_or(bad)?;
        let builder = self.constructor_id.ok_or(bad)?;
        self.validate_air_roster(builder.get() - 1)?;
        if builder.get() < 3
            || !v.launcher.valid_anti_air()
            || self.participants != if v.batches.is_empty() { 7 } else { 15 }
            || self.credits[2] != self.starting_credits(2)
            || self.credits[3] != 0
            || v.profiles
                .iter()
                .any(|c| !c.valid(false) || c.weapon.is_none())
            || v.points
                .iter()
                .any(|p| p.x >= self.land.width() || p.y >= self.land.height())
            || v.points[..8].iter().any(|p| p.x < 12)
            || v.transferred != (self.tick >= 2096)
            || v.batches.len().min(4) != OPENING.iter().filter(|(t, _)| *t <= self.tick).count()
        {
            return Err(bad);
        }
        let mut total =
            u64::from(builder.get()) + u64::from(self.accounts[1].production[0].launched);
        for kind in [Building::PowerPlant, Building::Factory] {
            total += u64::from(self.completed_buildings(HUMAN, kind).ok_or(bad)?);
        }
        let mut last = builder.get();
        for (i, &(first, n)) in v.batches.iter().enumerate() {
            if first <= last
                || if let Some(&(_, expected)) = OPENING.get(i) {
                    n != expected
                } else {
                    !(8..=40).contains(&n)
                        || !n.is_multiple_of(4)
                        || self.tick < 8000
                        || self.tick < (i as u64 - 3) * 6000
                }
            {
                return Err(bad);
            }
            last = first.checked_add(u32::from(n) - 1).ok_or(bad)?;
            total += u64::from(n);
        }
        if total != u64::from(self.last_id) || last > self.last_id {
            return Err(bad);
        }
        for u in self.units() {
            if u.is_dormant()
                || u.arena_gun()
                || u.id >= builder && u.is_aircraft()
                || u.building().is_some() && u.air.weapon != AirWeapon::None
            {
                return Err(bad);
            }
            if let Some(slot) = v.slot(u.id) {
                let owner = if slot >= 2 {
                    REBEL
                } else if v.transferred {
                    HUMAN
                } else {
                    GUARD
                };
                if u.player != owner
                    || !matches!(u.role, Role::Vehicle { .. })
                    || u.combat != v.profiles[slot]
                    || u.air.weapon
                        != if slot >= 5 {
                            AirWeapon::Separate(v.launcher)
                        } else {
                            AirWeapon::None
                        }
                {
                    return Err(bad);
                }
            } else if u.id >= builder
                && u.air.weapon
                    != if u.combat.weapon.is_some() && u.building().is_none() {
                        self.factory_gun(AirWeapon::None)
                    } else {
                        AirWeapon::None
                    }
                || u.player == GUARD
                || u.player != HUMAN && u.id > builder
                || u.id.get() == builder.get() - 1
                    && (u.player != HUMAN || u.weapon_damage().is_none())
            {
                return Err(bad);
            }
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ucs8_binds_future_waves_after_transfer() -> std::io::Result<()> {
        use crate::{archive::Archive, session::Session, turns::Turn};
        let wd = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&wd))?;
        let (m, land) = data.mission("!ds_ucsmission8")?;
        let params = data.parameters()?;
        let opening = Session::ucs8(land.clone(), &m, &params, &data, 2510)?;
        let initial = opening.world();
        let mut game = Session::ucs8(land.clone(), &m, &params, &data, 12)?.with_fog()?;
        while game.world().tick() < 2100 {
            game.advance(Turn {
                number: game.next_turn(),
                orders: Vec::new(),
            })?;
        }
        let w = game.world();
        assert!(w.ucs8_transferred() && w.matches_air_roster(initial));
        let check = |changed: &World| {
            let restored = World::restore(land.clone(), &changed.snapshot()).unwrap();
            assert!(!restored.matches_air_roster(initial));
        };

        // The recurring raiders first arrive at 8,000. Changing their
        // route or firepower now leaves every deployed unit untouched.
        let mut shifted = w.clone();
        let p = &mut shifted.vanguard.as_mut().unwrap().points[18];
        p.x = (p.x + 1) % land.width();
        check(&shifted);
        let mut armed = w.clone();
        let gun = armed.vanguard.as_mut().unwrap().profiles[5]
            .weapon
            .as_mut()
            .unwrap();
        gun.damage += gun.rounds;
        check(&armed);
        let mut flak = w.clone();
        let gun = &mut flak.vanguard.as_mut().unwrap().launcher;
        gun.damage += gun.rounds;
        check(&flak);
        Ok(())
    }

    fn opening() -> crate::session::Session {
        let mut world = World::new(Land::flat(32, 32).unwrap(), 12);
        let r = crate::world::tests::builder_recipe();
        let kit = ConquestKit {
            plant: r.plan(Building::PowerPlant),
            factory: r.plan(Building::Factory),
            builder: r.carrier.combat,
            vehicle: r.vehicle,
            capacity: 500,
            reach: 12,
        };
        let armed = Combat {
            weapon: Some(Weapon::test_gun()),
            travel: Travel::Vehicle { straight: 5 },
            ..Combat::STOCK
        };
        for i in 0..12 {
            world
                .spawn_profile(REBEL, Pos { x: i, y: 24 }, armed, 100)
                .unwrap();
        }
        world
            .spawn_profile(Player(2), Pos { x: 1, y: 2 }, armed, 100)
            .unwrap();
        world
            .spawn_profile(HUMAN, Pos { x: 2, y: 2 }, armed, 100)
            .unwrap();
        world
            .spawn_profile(HUMAN, Pos { x: 3, y: 2 }, kit.builder, 100)
            .unwrap();
        crate::session::Session::start_ucs8(
            world,
            kit,
            [armed; 7],
            [Pos { x: 20, y: 18 }; 20],
            Weapon::test_gun(),
        )
        .unwrap()
    }

    #[test]
    fn restore_checks_the_anti_air_launcher_before_recurring_waves() {
        let game = opening();
        let w = game.world();
        let mut forged = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        forged.vanguard.as_mut().unwrap().launcher = Weapon {
            effect: Effect::Ion(IonSpeed::Updated),
            harm: 5,
            burst_hold: Some(0),
            ..Weapon::test_gun()
        };
        assert!(matches!(
            World::restore(w.land().clone(), &forged.snapshot()),
            Err(Error::InvalidSnapshot)
        ));
    }

    #[test]
    #[ignore = "release cross-platform campaign replay"]
    fn vanguard_interchange() {
        let end = crate::interchange::mission(opening(), "vanguard", 2095);
        let [_, Some(fang)] = end.world().ucs8_heroes() else {
            panic!()
        };
        assert_eq!(end.world().unit(fang).unwrap().player(), HUMAN);
    }
}
