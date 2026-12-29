//! Golan reinforcements for missions 9 and 10. Each group of four uses two different launch points.
//! Keep the issued ranges because player production can interleave with waves.
use super::*;
const REBEL: Player = Player(0);
const HUMAN: Player = Player(1);
const ED: Player = Player(2);

#[derive(Clone, Debug)]
pub(super) struct Coalition {
    // Slot 10 starts with seven plants, then fifteen factories. Within each
    // group the original unit IDs are strictly increasing.
    sites: Option<[(UnitId, Footprint); 22]>,
    profiles: [Combat; 4],
    pub(super) launcher: Weapon,
    points: [Pos; 5],
    waves: Vec<(u32, u8)>,
}

impl Coalition {
    pub(super) fn shape(&self, id: UnitId) -> Option<Footprint> {
        self.sites.as_ref()?.iter().find(|s| s.0 == id).map(|s| s.1)
    }
}
impl World {
    pub(crate) fn set_ucs10(
        &mut self,
        kit: ConquestKit,
        profiles: [Combat; 4],
        points: [Pos; 5],
        launcher: Weapon,
    ) -> Result<(), Error> {
        let kit = self.prepare_alliance(kit)?;
        let mut sites: Vec<_> = self
            .units()
            .filter(|u| u.player == HUMAN && !u.is_outpost() && u.building().is_some())
            .collect();
        sites.sort_unstable_by_key(|u| (u.building().expect("facility") as u8, u.id));
        let sites = sites
            .into_iter()
            .map(|u| (u.id, u.footprint()))
            .collect::<Vec<_>>()
            .try_into()
            .map_err(|_| Error::InvalidProfile)?;

        self.coalition = Some(Coalition {
            profiles,
            launcher,
            points,
            waves: Vec::new(),
            sites: Some(sites),
        });
        for slot in 0..4 {
            self.credits[slot] = self.starting_credits(slot);
        }
        self.register_air_roster()?;
        self.start_exploration(false)?;
        self.validate_conquest(kit)
    }
    pub fn ucs10(&self) -> bool {
        self.coalition.as_ref().is_some_and(|c| c.sites.is_some())
    }
    pub(super) fn ucs10_shape(&self, id: UnitId) -> Option<Footprint> {
        self.coalition.as_ref()?.shape(id)
    }
    pub fn ucs10_point(&self, n: usize) -> Option<Pos> {
        self.ucs10().then_some(())?;
        self.coalition
            .as_ref()?
            .points
            .get(match n {
                1..=3 => n + 1,
                10 | 11 => n - 10,
                _ => return None,
            })
            .copied()
    }
    pub(crate) fn set_ucs9(
        &mut self,
        kit: ConquestKit,
        profiles: [Combat; 4],
        points: [Pos; 5],
        launcher: Weapon,
    ) -> Result<(), Error> {
        let kit = self.prepare_alliance(kit)?;
        self.coalition = Some(Coalition {
            profiles,
            launcher,
            points,
            waves: Vec::new(),
            sites: None,
        });
        for slot in 0..3 {
            self.credits[slot] = self.starting_credits(slot);
        }
        self.register_air_roster()?;
        self.start_exploration(false)?;
        self.validate_conquest(kit)
    }
    pub fn ucs9(&self) -> bool {
        self.coalition.is_some() && !self.ucs10()
    }
    pub fn ucs9_point(&self, n: usize) -> Option<Pos> {
        if self.ucs10() {
            return None;
        }
        self.coalition
            .as_ref()?
            .points
            .get(match n {
                21 | 22 => n - 21,
                30..=32 => n - 28,
                _ => return None,
            })
            .copied()
    }
    pub fn ucs9_commander(&self) -> Option<UnitId> {
        self.coalition.as_ref()?;
        UnitId::new(self.constructor_id?.get() - 1).filter(|id| self.unit(*id).is_some())
    }
    pub fn ucs9_arrival(&self, u: &Unit) -> Option<usize> {
        let c = self.coalition.as_ref()?;
        let id = u.id.get();
        let end = c.waves.partition_point(|(first, _)| *first <= id);
        let (first, n) = *c.waves[..end].last()?;
        let i = id.checked_sub(first)?;
        (i < u32::from(n)).then_some((i % 4) as usize)
    }
    pub(super) fn ucs9_can_rally(&self, u: &Unit, to: Pos) -> bool {
        self.ucs9_arrival(u).is_some()
            && self
                .coalition
                .as_ref()
                .is_some_and(|c| c.points[2..].contains(&to))
    }
    fn wave_limit(&self) -> u8 {
        if self.ucs10() { 40 } else { 52 }
    }
    pub(crate) fn ucs9_wave(&mut self) {
        let choice = usize::from(self.draw_random() % 3);
        let Some(c) = &self.coalition else { return };
        let count = ((self.armed_count(HUMAN)
            + self.armed_count(ED)
            + if self.ucs10() {
                self.armed_count(Player(3))
            } else {
                0
            }
            - self.armed_count(REBEL))
        .clamp(4, i32::from(self.wave_limit()))
            / 4
            * 4) as u8;
        let target = c.points[choice + 2];
        let profiles = c.profiles;
        let launcher = c.launcher;
        let points = c.points;
        if c.waves.len() >= u16::MAX as usize
            || self.last_id.checked_add(u32::from(count)).is_none()
            || self.shore_tiles(points[0], count.into()).len() != count.into()
        {
            return;
        }
        self.coalition
            .as_mut()
            .expect("coalition scenario")
            .waves
            .push((self.last_id + 1, count));
        for _ in 0..count / 4 {
            for (n, combat) in profiles.into_iter().enumerate() {
                let at = self.shore_tiles(points[n / 2], 1)[0];
                let id = self
                    .place_vehicle(REBEL, at, false)
                    .expect("reserved Golan arrival");
                self.apply_profile(id, combat);
                let u = self.units.get_mut(&id).expect("Golan arrival");
                if n >= 2 {
                    u.air.weapon = AirWeapon::Separate(launcher);
                    u.air.rounds = launcher.magazine.map_or(0, |m| m.capacity);
                }
                if let Role::Vehicle { order, .. } = &mut u.role {
                    *order = Order::Rally(target);
                }
            }
        }
        self.refresh_vision();
    }
    pub(super) fn write_ucs9(&self, bytes: &mut Vec<u8>) {
        let c = self.coalition.as_ref().expect("coalition scenario");
        if let Some(sites) = c.sites {
            for (id, shape) in sites {
                bytes.extend(id.get().to_le_bytes());
                bytes.extend(shape.raw().to_le_bytes());
            }
        }
        for profile in c.profiles {
            snapshot::write_combat(bytes, profile)
        }
        snapshot::write_mount(bytes, c.launcher);
        for p in c.points {
            bytes.extend(p.x.to_le_bytes());
            bytes.extend(p.y.to_le_bytes());
        }
        bytes.extend((c.waves.len() as u16).to_le_bytes());
        for &(id, count) in &c.waves {
            bytes.extend(id.to_le_bytes());
            bytes.push(count);
        }
    }
    pub(super) fn read_ucs9(
        &mut self,
        input: &mut snapshot::Reader<'_>,
        finale: bool,
    ) -> Result<(), Error> {
        let sites = if finale {
            let mut site = || -> Result<_, Error> {
                Ok((
                    input.id()?,
                    Footprint::decode(u32::from_le_bytes(input.take()?))
                        .map_err(|_| Error::InvalidSnapshot)?,
                ))
            };
            let mut sites = [site()?; 22];
            for item in &mut sites[1..] {
                *item = site()?
            }
            Some(sites)
        } else {
            None
        };
        let mut profiles = [Combat::STOCK; 4];
        for p in &mut profiles {
            *p = input.combat()?
        }
        let launcher = input.mount()?;
        let mut points = [Pos { x: 0, y: 0 }; 5];
        for p in &mut points {
            *p = input.pos()?
        }
        let mut waves = vec![];
        for _ in 0..u16::from_le_bytes(input.take()?) {
            let first = input.id()?.get();
            let [n] = input.take()?;
            waves.push((first, n));
        }
        self.coalition = Some(Coalition {
            profiles,
            launcher,
            points,
            waves,
            sites,
        });
        self.wing = Some(super::air_roster::Wing::read(input)?);
        Ok(())
    }
    // Both missions place the commander and then the builder last. Later
    // IDs belong to production and raids, which depend on the battle.
    pub(super) fn matches_coalition_deployment(&self, opening: &World) -> bool {
        let (Some(saved), Some(initial)) = (&self.coalition, &opening.coalition) else {
            return false;
        };
        self.matches_alliance_opening(opening)
            && saved.sites == initial.sites
            && saved.points == initial.points
            && saved.profiles == initial.profiles
            && saved.launcher == initial.launcher
    }

    pub(super) fn validate_ucs9(&self) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let c = self.coalition.as_ref().ok_or(bad)?;
        let builder = self.constructor_id.ok_or(bad)?;
        if let Some(sites) = &c.sites {
            let mut ids = std::collections::BTreeSet::new();
            for (index, &(id, shape)) in sites.iter().enumerate() {
                let kind = if index < 7 {
                    Building::PowerPlant
                } else {
                    Building::Factory
                };
                if index != 0 && index != 7 && id <= sites[index - 1].0
                    || id >= builder
                    || !ids.insert(id)
                    || self.unit(id).is_some_and(|u| {
                        u.player != HUMAN || u.building() != Some(kind) || u.footprint() != shape
                    })
                    || self.tick == 0 && self.unit(id).is_none()
                {
                    return Err(bad);
                }
            }
        }
        if builder.get() < 3
            || !(Combat {
                weapon: Some(c.launcher),
                ..Combat::STOCK
            })
            .valid(false)
            || self.participants != if self.ucs10() { 15 } else { 7 }
            || self.ucs10() && self.credits[3] != self.starting_credits(3)
            || self.credits[2] != self.starting_credits(2)
            || c.profiles
                .iter()
                .any(|p| !p.valid(false) || p.weapon.is_none())
            || c.points
                .iter()
                .any(|p| p.x >= self.land.width() || p.y >= self.land.height())
            || c.waves.len() as u64 > (self.tick / 6000).saturating_sub(u64::from(self.ucs9()))
        {
            return Err(bad);
        }
        self.validate_air_roster(builder.get() - 2)?;
        let mut total =
            u64::from(builder.get()) + u64::from(self.accounts[1].production[0].launched);
        for kind in [Building::PowerPlant, Building::Factory] {
            total += u64::from(self.completed_buildings(HUMAN, kind).ok_or(bad)?);
        }
        let mut last = builder.get();
        for &(first, count) in &c.waves {
            if first <= last
                || !(4..=self.wave_limit()).contains(&count)
                || !count.is_multiple_of(4)
            {
                return Err(bad);
            }
            last = first.checked_add(u32::from(count) - 1).ok_or(bad)?;
            total += u64::from(count);
        }
        if total != u64::from(self.last_id) || last > self.last_id {
            return Err(bad);
        }
        for u in self.units() {
            if u.is_dormant()
                || u.arena_gun()
                || u.id.get() >= builder.get() - 1 && u.is_aircraft()
                || u.building().is_some() && u.air.weapon != AirWeapon::None
            {
                return Err(bad);
            }
            if let Some(slot) = self.ucs9_arrival(u) {
                if u.player != REBEL
                    || !matches!(u.role, Role::Vehicle { .. })
                    || u.combat != c.profiles[slot]
                    || u.air.weapon
                        != if slot >= 2 {
                            AirWeapon::Separate(c.launcher)
                        } else {
                            AirWeapon::None
                        }
                {
                    return Err(bad);
                }
            } else if u.id.get() >= builder.get() - 1
                && u.air.weapon
                    != if u.id > builder && u.combat.weapon.is_some() && u.building().is_none() {
                        self.factory_gun(AirWeapon::None)
                    } else {
                        AirWeapon::None
                    }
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
    fn installed_coalition_binds_future_raids_and_commander() -> std::io::Result<()> {
        use crate::{archive::Archive, session::Session};
        let wd = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&wd))?;
        let params = data.parameters()?;
        for slot in [9, 10] {
            let (mission, land) = data.mission(&format!("!ds_ucsmission{slot}"))?;
            let start = |seed| {
                if slot == 9 {
                    Session::ucs9(land.clone(), &mission, &params, &data, seed)
                } else {
                    Session::ucs10(land.clone(), &mission, &params, &data, seed)
                }
            };
            let opening = start(2510)?;
            let initial = opening.world();
            let game = start(12)?.with_fog()?;
            let mut w = game.world().clone();
            let restore = |world: &World| World::restore(land.clone(), &world.snapshot()).unwrap();
            assert!(restore(&w).matches_air_roster(initial));
            // Before a raid, neither its entry point nor its weapons can
            // be checked by inspecting survivors.
            for i in [0, 2] {
                let mut edited = w.clone();
                let at = &mut edited.coalition.as_mut().unwrap().points[i];
                at.x = (at.x + 1) % land.width();
                assert!(!restore(&edited).matches_air_roster(initial));
            }
            let mut edited = w.clone();
            let gun = edited.coalition.as_mut().unwrap().profiles[3]
                .weapon
                .as_mut()
                .unwrap();
            gun.damage += gun.rounds;
            assert!(!restore(&edited).matches_air_roster(initial));
            let mut edited = w.clone();
            let commander = w.ucs9_commander().unwrap();
            let gun = edited
                .units
                .get_mut(&commander)
                .unwrap()
                .combat
                .weapon
                .as_mut()
                .unwrap();
            gun.damage += gun.rounds;
            assert!(!restore(&edited).matches_air_roster(initial));

            let mut goal = game.objective();
            let first = if slot == 9 { 12_000 } else { 6_000 };
            while w.tick() < first {
                let before = goal.before_battle(&mut w);
                w.advance_clock().unwrap();
                goal.after_battle(&w, before);
            }
            assert!(w.units().any(|u| w.ucs9_arrival(u).is_some()));
            assert!(restore(&w).matches_air_roster(initial));
            if let Some(sites) = w.coalition.as_ref().unwrap().sites {
                // A destroyed facility still has its original entry in
                // the site list. Its absence is valid, a changed mask isn't.
                let i = sites
                    .iter()
                    .position(|&(_, shape)| shape != Footprint::SINGLE)
                    .unwrap();
                w.units.remove(&sites[i].0);
                w.refresh_vision();
                assert!(restore(&w).matches_air_roster(initial));
                w.coalition.as_mut().unwrap().sites.as_mut().unwrap()[i].1 = Footprint::SINGLE;
                assert!(!restore(&w).matches_air_roster(initial));
            }
        }
        Ok(())
    }

    #[test]
    #[ignore = "release cross-platform campaign replay"]
    fn coalition_interchange() {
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
            .hostile_outpost(ED, Pos { x: 1, y: 2 }, false, Footprint::SINGLE)
            .unwrap();
        world
            .spawn_profile(HUMAN, Pos { x: 2, y: 2 }, armed, 100)
            .unwrap();
        world
            .spawn_profile(HUMAN, Pos { x: 3, y: 2 }, kit.builder, 100)
            .unwrap();
        let game = crate::session::Session::start_ucs9(
            world,
            kit,
            [armed; 4],
            [Pos { x: 20, y: 18 }; 5],
            Weapon::test_gun(),
        )
        .unwrap();
        let end = crate::interchange::mission(game, "coalition", 11995);
        assert_eq!(
            end.world()
                .units()
                .filter(|u| end.world().ucs9_arrival(u).is_some())
                .count(),
            4
        );
    }
}
