//! LS_ED_M06 starts with an industrial base and three scripted demolition
//! trucks. Keep the preplaced IDs distinct from paid production after losses.
use super::*;

const HUMAN: Player = Player(1);
const GROUND: Player = Player(0);
const AIR: Player = Player(2);
const SUPPLIED: [u32; 5] = [10, 5, 2, 8, 4];

#[derive(Debug, Clone)]
pub(super) struct Ed6 {
    points: [Pos; 18],
    profiles: [Combat; 3],
    pub(super) launcher: Weapon,
    sites: BTreeMap<UnitId, (Building, Footprint)>,
    carriers: [UnitId; 8],
    trucks: [UnitId; 3],
    pub(super) losses: (bool, bool),
}

impl Ed6 {
    pub(super) fn shape(&self, id: UnitId) -> Option<Footprint> {
        self.sites.get(&id).map(|s| s.1)
    }
    pub(super) fn supplied(kind: Building) -> u32 {
        SUPPLIED[kind as usize]
    }
    pub(super) fn free_unit(&self, id: UnitId) -> bool {
        self.carriers.contains(&id) || self.trucks.contains(&id)
    }
}

impl World {
    pub fn ed6(&self) -> bool {
        self.scenario == Scenario::Ed6
    }

    pub(crate) fn ed6_facility(
        &mut self,
        at: Pos,
        kind: Building,
        profile: Combat,
        footprint: Footprint,
    ) -> Result<UnitId, Error> {
        let role = match kind {
            Building::Factory | Building::Base => {
                Role::Producer(kind, Production::default(), footprint)
            }
            _ => Role::Building(kind, footprint),
        };
        let id = self.place(HUMAN, at, role)?;
        self.set_initial_profile(id, profile, 100)?;
        Ok(id)
    }

    pub(crate) fn set_ed6(
        &mut self,
        recipe: Recipe,
        points: [Pos; 18],
        profiles: [Combat; 3],
        launcher: Weapon,
        trucks: [UnitId; 3],
    ) -> Result<(), Error> {
        if self.scenario != Scenario::Skirmish
            || self.tick != 0
            || self.participants != 7
            || self.recipe.is_some()
            || trucks[2].get() != self.last_id
        {
            return Err(Error::InvalidProfile);
        }
        let builder = self
            .last_id
            .checked_sub(3)
            .and_then(UnitId::new)
            .ok_or(Error::InvalidProfile)?;
        self.enable_constructor(recipe, builder)?;
        let mut carriers = Vec::new();
        let mut sites = BTreeMap::new();
        for u in self
            .units
            .values_mut()
            .filter(|u| u.player == HUMAN && u.id < builder && !u.is_outpost())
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
        self.scenario = Scenario::Ed6;
        self.register_air_roster()?;
        self.demolition = Some(Ed6 {
            points,
            profiles,
            launcher,
            sites,
            carriers: carriers.try_into().map_err(|_| Error::InvalidProfile)?,
            trucks,
            losses: (false, false),
        });
        self.credits[2] = self.starting_credits(2);
        self.finish_ed_setup()
    }

    pub fn ed6_point(&self, i: usize) -> Option<Pos> {
        self.demolition.as_ref()?.points.get(i).copied()
    }
    pub fn ed6_trucks(&self) -> [Option<UnitId>; 3] {
        self.demolition.as_ref().map_or([None; 3], |d| {
            d.trucks.map(|id| self.unit(id).map(Unit::id))
        })
    }
    pub fn ed6_parked(&self) -> [bool; 2] {
        let Some(d) = &self.demolition else {
            return [false; 2];
        };
        [7, 8].map(|i| {
            d.trucks
                .iter()
                .filter_map(|&id| self.unit(id))
                .any(|u| WeaponRange::half_distance(u.pos, d.points[i]) < 6)
        })
    }
    pub fn ed6_arrival(&self, u: &Unit) -> Option<usize> {
        let d = self.demolition.as_ref()?;
        if d.trucks.contains(&u.id) {
            return Some(3);
        }
        if u.id <= d.trucks[2] {
            return None;
        }
        match u.player {
            GROUND => d.profiles[..2].iter().position(|p| *p == u.combat),
            AIR if d.profiles[2] == u.combat => Some(2),
            _ => None,
        }
    }
    pub(crate) fn ed6_losses(&self) -> (bool, bool) {
        self.demolition
            .as_ref()
            .map_or((false, false), |d| d.losses)
    }
    pub(super) fn ed6_can_rally(&self, u: &Unit, to: Pos) -> bool {
        self.ed6_arrival(u).is_some_and(|i| i < 3)
            && self
                .demolition
                .as_ref()
                .is_some_and(|d| d.points[13..].contains(&to))
    }

    // Timer 2 recomputes the balance after timer 1 has added ground units.
    pub(crate) fn ed6_wave(&mut self, air: bool) {
        let Some(d) = &self.demolition else { return };
        let points = d.points;
        let profiles = d.profiles;
        let launcher = d.launcher;
        let to = points[13 + usize::from(self.draw_random() % 5)];
        let n = 1
            + (self.armed_count(HUMAN) - self.armed_count(GROUND) - self.armed_count(AIR)).max(0)
                as usize;
        let (side, entry, count) = if air {
            (AIR, points[10], (n / 5).min(40))
        } else {
            (
                GROUND,
                points[11 + usize::from(self.draw_random() % 2)],
                (n * 8 / 10).min(40) / 2 * 2,
            )
        };
        for (i, at) in self.shore_tiles(entry, count).into_iter().enumerate() {
            if self.require_spare_id().is_err() {
                break;
            }
            let Ok(id) = self.place_vehicle(side, at, false) else {
                break;
            };
            self.apply_profile(id, profiles[if air { 2 } else { i % 2 }]);
            let u = self.units.get_mut(&id).expect("ED6 arrival");
            if air {
                u.flight = Some(Flight::new(true));
                u.air.weapon = AirWeapon::Shared;
            } else if i % 2 == 1 {
                u.air.weapon = AirWeapon::Separate(launcher);
                u.air.rounds = launcher.magazine.map_or(0, |m| m.capacity);
            }
        }
        // AttackOnPoint applies to surviving armed units too.
        for u in self.units.values_mut() {
            if u.player == side
                && u.combat.weapon.is_some()
                && let Role::Vehicle { order, .. } = &mut u.role
            {
                *order = Order::Rally(to);
                u.check = None;
            }
        }
        self.refresh_vision();
    }

    pub(super) fn write_ed6(&self, bytes: &mut Vec<u8>) {
        let d = self.demolition.as_ref().expect("ED6");
        for p in d.points {
            bytes.extend(p.x.to_le_bytes());
            bytes.extend(p.y.to_le_bytes());
        }
        for c in d.profiles {
            snapshot::write_combat(bytes, c)
        }
        bytes.push(
            (u8::from(d.launcher.magazine.is_some()) << 2)
                | (u8::from(d.launcher.burst_hold.is_some()) << 4),
        );
        snapshot::write_weapon(bytes, d.launcher);
        for id in d.carriers.into_iter().chain(d.trucks) {
            bytes.extend(id.get().to_le_bytes())
        }
        for (&id, &(kind, shape)) in &d.sites {
            bytes.extend(id.get().to_le_bytes());
            bytes.push(kind as u8);
            bytes.extend(shape.raw().to_le_bytes());
        }
    }

    pub(super) fn read_ed6(&mut self, input: &mut snapshot::Reader<'_>) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let mut points = [Pos { x: 0, y: 0 }; 18];
        for p in &mut points {
            *p = input.pos()?;
        }
        let mut profiles = [Combat::STOCK; 3];
        for p in &mut profiles {
            *p = input.combat()?;
        }
        let [flags] = input.take()?;
        if flags & !(4 | 16) != 0 {
            return Err(bad);
        }
        let launcher = input.weapon(flags)?;
        let mut id = || UnitId::new(u32::from_le_bytes(input.take()?)).ok_or(bad);
        let mut carriers = [id()?; 8];
        for c in &mut carriers[1..] {
            *c = id()?;
        }
        let trucks = [id()?, id()?, id()?];
        self.constructor_id = trucks[0].get().checked_sub(1).and_then(UnitId::new);
        let mut sites = BTreeMap::new();
        for _ in 0..SUPPLIED.iter().sum::<u32>() {
            let id = UnitId::new(u32::from_le_bytes(input.take()?)).ok_or(bad)?;
            let [kind] = input.take()?;
            let kind = *Building::ALL.get(usize::from(kind)).ok_or(bad)?;
            let shape = Footprint::decode(u32::from_le_bytes(input.take()?)).map_err(|_| bad)?;
            if sites.last_key_value().is_some_and(|(&prev, _)| prev >= id) {
                return Err(bad);
            }
            sites.insert(id, (kind, shape));
        }
        self.demolition = Some(Ed6 {
            points,
            profiles,
            launcher,
            sites,
            carriers,
            trucks,
            losses: (false, false),
        });
        Ok(())
    }

    // The last demolition truck ends the original roster. Later IDs are
    // production, transfers or raids and can differ between playthroughs.
    pub(super) fn matches_ed6_deployment(&self, opening: &World) -> bool {
        let (Some(saved), Some(initial)) = (&self.demolition, &opening.demolition) else {
            return false;
        };
        saved.points == initial.points
            && saved.profiles == initial.profiles
            && saved.launcher == initial.launcher
            && saved.carriers == initial.carriers
            && saved.sites == initial.sites
            && saved.trucks == initial.trucks
            && self.constructor_id == opening.constructor_id
            && self.matches_placements(opening, None)
    }

    pub(super) fn validate_ed6(&self) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let d = self.demolition.as_ref().ok_or(bad)?;
        let builder = self.constructor_id.ok_or(bad)?;
        let initial = d.trucks[2].get();
        self.validate_air_roster(initial)?;
        if !d.launcher.valid_anti_air()
            || !d.profiles[2].valid_shared_gun()
            || !matches!(d.profiles[2].travel, Travel::Vehicle { .. })
            || d.profiles[0] == d.profiles[1]
            || !Self::ed2_profiles(d.profiles)
            || self.participants != 7
            || initial as usize > self.land.points().len()
            || initial > self.last_id
            || self.tick == 0 && (initial != self.last_id || self.lost_units() != 0)
            || !d.carriers.windows(2).all(|ids| ids[0] < ids[1])
            || d.points.iter().any(|p| self.land.point(p.x, p.y).is_none())
            || [0, 4, 5, 6, 7, 8, 10, 11, 12, 13, 14, 15, 16, 17]
                .into_iter()
                .any(|i| !self.standable(d.points[i]))
            || d.points[7].distance(d.points[8]) < 5
        {
            return Err(bad);
        }
        for (i, &id) in d.trucks.iter().enumerate() {
            if id.get().checked_sub(builder.get()) != Some(i as u32 + 1)
                || self.unit(id).is_some_and(|u| {
                    u.player != HUMAN
                        || u.combat.weapon.is_some()
                        || !matches!(
                            u.role,
                            Role::Vehicle {
                                kind: VehicleKind::Profiled,
                                cargo: 0,
                                ..
                            }
                        )
                })
            {
                return Err(bad);
            }
        }
        for id in d.carriers {
            if id >= builder
                || d.sites.contains_key(&id)
                || self.unit(id).is_some_and(|u| {
                    u.player != HUMAN || !u.is_carrier() || u.combat.weapon.is_some()
                })
            {
                return Err(bad);
            }
        }
        let mut supplied = [0; 5];
        for (&id, &(kind, shape)) in &d.sites {
            *supplied.get_mut(kind as usize).ok_or(bad)? += 1;
            if id >= builder
                || self.unit(id).is_some_and(|u| {
                    u.player != HUMAN
                        || u.is_outpost()
                        || u.building() != Some(kind)
                        || u.footprint() != shape
                })
            {
                return Err(bad);
            }
        }
        if supplied != SUPPLIED {
            return Err(bad);
        }
        // IDs issued since the last truck are either paid completions or
        // wave arrivals. A damaged or destroyed unit does not refund its ID.
        let paid = self.ed_paid_completions()?;
        let sent = u64::from(self.last_id - initial)
            .checked_sub(paid)
            .ok_or(bad)?;
        let cycles = self.tick.saturating_sub(64) / 13000;
        let mut live = [0u64; 2];
        for u in self.units() {
            let arrival = self.ed6_arrival(u);
            let gun = match arrival {
                Some(1) => AirWeapon::Separate(d.launcher),
                Some(2) => AirWeapon::Shared,
                _ if u.id.get() > initial && u.player == HUMAN && u.combat.weapon.is_some() => {
                    self.factory_gun(AirWeapon::None)
                }
                _ => AirWeapon::None,
            };
            if u.air.weapon != gun
                || u.id.get() > initial && u.is_aircraft() != (arrival == Some(2))
            {
                return Err(bad);
            }
            if u.id < builder {
                if u.player == HUMAN {
                    if !u.is_outpost()
                        && !d.sites.contains_key(&u.id)
                        && !d.carriers.contains(&u.id)
                    {
                        return Err(bad);
                    }
                } else if u.weapon_damage().is_some() {
                    return Err(bad);
                }
            } else if u.id.get() > initial && u.player != HUMAN {
                if arrival.is_none() {
                    return Err(bad);
                }
                live[usize::from(u.player == AIR)] += 1;
            }
        }
        if live.iter().sum::<u64>() > sent
            || sent > cycles * 80
            || live.into_iter().any(|n| n > cycles * 40)
        {
            return Err(bad);
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{
        objective::Objective,
        replay::{self, Recorder},
        session::Session,
        turns::{MachineId, OrderSource, Turn},
    };
    use std::io::Write;

    fn start() -> Session {
        with_permission(false)
    }
    fn with_permission(allow: bool) -> Session {
        setup(Land::flat(32, 32).unwrap(), allow)
    }
    fn setup(land: Land, allow: bool) -> Session {
        let mut w = World::new(land, 33);
        if allow {
            w.allow_ed_pad(construction::SURFACE_PAD).unwrap();
        }
        let mut recipe = crate::world::tests::builder_recipe();
        recipe.vehicle.price = 100;
        recipe.capacity = 500;
        recipe.reach = 32;
        let mut profiles = [1, 2, 3].map(|armor| Combat {
            armor,
            ..recipe.vehicle.combat
        });
        let mut points = [Pos { x: 18, y: 19 }; 18];
        points[7] = Pos { x: 4, y: 20 };
        points[8] = Pos { x: 15, y: 22 };
        for (player, x) in [(GROUND, 4), (AIR, 26)] {
            let id = w
                .hostile_outpost(player, Pos { x, y: 9 }, false, Footprint::SINGLE)
                .unwrap();
            w.set_initial_profile(id, recipe.plan(Building::PowerPlant).combat, 100)
                .unwrap();
        }
        for kind in Building::ALL {
            for i in 0..SUPPLIED[kind as usize] {
                let at = Pos {
                    x: if kind == Building::Factory {
                        16 + 3 * i as u16
                    } else {
                        1 + i as u16
                    },
                    y: kind as u16 + 1,
                };
                w.ed6_facility(at, kind, recipe.plan(kind).combat, Footprint::SINGLE)
                    .unwrap();
            }
        }
        // Eight working carriers, the builder, then three registered trucks.
        let mut spawn = |x| {
            let id = w.spawn(HUMAN, Pos { x, y: 8 }).unwrap();
            w.set_initial_profile(id, recipe.carrier.combat, 100)
                .unwrap();
            id
        };
        for x in 10..19 {
            spawn(x);
        }
        let trucks = [22, 23, 24].map(spawn);
        profiles[2].travel = Travel::Vehicle { straight: 7 };
        Session::start_ed6(
            w,
            recipe,
            points,
            profiles,
            profiles[1].weapon.unwrap(),
            trucks,
        )
        .unwrap()
    }
    fn goal(game: &Session) -> crate::objective::Ed6 {
        let Objective::Ed6(e) = game.objective() else {
            panic!("missing ED6")
        };
        e
    }
    fn restore(game: &Session) -> Session {
        let saved = game.save();
        let reloaded = Session::restore(game.world().land().clone(), &saved).unwrap();
        assert!(saved == reloaded.save());
        reloaded
    }

    #[test]
    fn freight_interchange() {
        for (cash, carriers) in [(0, 0), (5001, 1), (0, 3), (1, 255)] {
            assert!(
                with_permission(true)
                    .with_pad_manifest(cash, carriers)
                    .is_err()
            );
        }
        assert!(start().with_pad_manifest(0, 1).is_err());
        let game = with_permission(true).with_pad_manifest(1300, 2).unwrap();
        assert!(game.fork().with_pad_manifest(0, 1).is_err());
        let unit = game.world().constructor_id.unwrap();
        let end = crate::interchange::mission_with_orders(game, "freight", 625, |g| {
            let w = g.world();
            if w.tick() == 625 {
                assert_eq!(w.pad_carriers_in_transit(), 1);
                assert_eq!(w.pad_carrier_id(0), None);
                assert!(w.pad_carrier_id(1).is_some());
                assert_eq!(w.pad_eta(), Some(0));
                assert_eq!(w.pad_in_transit(), 0);
            }
            let mut source = OrderSource::new(MachineId(1), g.next_sequences()[1]).unwrap();
            Turn {
                number: g.next_turn(),
                orders: if w.tick() == 65 {
                    vec![
                        source
                            .issue(Command::Construct {
                                unit,
                                building: Building::LandingZone,
                                at: Pos { x: 18, y: 9 },
                            })
                            .unwrap(),
                    ]
                } else {
                    Vec::new()
                },
            }
        });
        let w = end.world();
        assert_eq!(w.credits(HUMAN), 15000 - 500 + 1300);
        assert!(w.pad_carrier_id(0).unwrap() > w.pad_carrier_id(1).unwrap());
        assert_eq!(w.pad_carriers_in_transit(), 0);
        assert_eq!(w.units().filter(|u| u.is_carrier()).count(), 10);
        assert_eq!(w.pad_eta(), None);
    }

    #[test]
    fn landing_permission_and_paid_site_survive_checkpoint_and_replay() {
        for enable in [false, true] {
            let game = with_permission(enable);
            let mut product = game.world().recipe.unwrap().vehicle;
            product.combat.travel = Travel::Vehicle { straight: 7 };
            let mut game = game.with_test_factory([1, 2 << 16], product, false);
            let mut tape = Recorder::start(Vec::new(), &game).unwrap();
            let mut source = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
            let initial = game.world().credits(HUMAN);
            let unit = game.world().constructor_id.unwrap();
            let at = Pos { x: 18, y: 9 };
            while game.world().tick() < 565 {
                let t = game.world().tick();
                let turn = Turn {
                    number: game.next_turn(),
                    orders: if t == 65 {
                        vec![
                            source
                                .issue(Command::Construct {
                                    unit,
                                    building: Building::LandingZone,
                                    at,
                                })
                                .unwrap(),
                        ]
                    } else {
                        vec![]
                    },
                };
                let ticks = game.advance(turn.clone()).unwrap();
                tape.record(&turn, &ticks).unwrap();
                if t == 70 {
                    game = restore(&game);
                    assert_eq!(
                        game.world().unit(unit).unwrap().construction().is_some(),
                        enable
                    );
                }
            }
            let w = game.world();
            assert_eq!(w.ed_pad().is_some(), enable);
            assert_eq!(w.credits(HUMAN), initial - u32::from(enable) * 500);
            let tape = tape.finish().unwrap();
            let end = replay::play(w.land().clone(), &tape[..], |_| {}).unwrap();
            assert_eq!(restore(&game).save(), end.save());
        }
    }

    #[test]
    fn competing_carriers_reserve_by_id_and_cancel_only_before_pickup() {
        let mut w = setup(crate::interchange::dam_land(), false).world().clone();
        let [a, b, ..] = w.demolition.as_ref().unwrap().carriers;
        let at = Pos { x: 1, y: 4 };
        let mine = w.unit_at(at).unwrap().id();
        // The approach along column zero is only one tile wide.
        for (unit, y) in [(a, 4), (b, 5)] {
            let to = Pos { x: 0, y };
            w.issue(HUMAN, Command::Move { unit, to }).unwrap();
            for _ in 0..40 {
                w.step().unwrap();
            }
            assert_eq!(w.unit(unit).unwrap().pos(), to);
        }
        // Issue in reverse order. Both will be waiting for the same load.
        for unit in [b, a] {
            w.issue(HUMAN, Command::Harvest { unit, at }).unwrap();
        }
        while w.tick() < u64::from(World::ED_MINE_TICKS) {
            w.step().unwrap();
        }
        for elapsed in 0..World::ED_PICKUP_TICK {
            assert_eq!(w.ed_transfer_at(a), Some((mine, elapsed)));
            assert_eq!(w.ed_transfer_at(b), None);
            assert_eq!(w.unit(a).unwrap().cargo(), 0);
            if elapsed + 1 == World::ED_PICKUP_TICK {
                let mut stopped = World::restore(w.land().clone(), &w.snapshot()).unwrap();
                stopped.issue(HUMAN, Command::Stop { unit: a }).unwrap();
                assert_eq!(stopped.ed_transfer_at(a), None);
                stopped.step().unwrap();
                assert_eq!(stopped.ed_transfer_at(b), Some((mine, 0)));
                assert_eq!(stopped.ed_mining_at(mine), Some((192, 8)));
            }
            w.step().unwrap();
        }
        assert_eq!(w.unit(a).unwrap().cargo(), 8);
        assert_eq!(w.unit(b).unwrap().cargo(), 0);
        let from = w.unit(a).unwrap().pos();
        let to = Pos { x: 0, y: 3 };
        w.issue(HUMAN, Command::Move { unit: a, to }).unwrap();
        let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        for elapsed in World::ED_PICKUP_TICK..World::ED_TRANSFER_TICKS {
            assert_eq!(w.ed_transfer_at(a), Some((mine, elapsed)));
            assert_eq!(w.ed_transfer_at(b), None);
            w.step().unwrap();
        }
        assert_eq!(w.ed_transfer_at(a), None);
        assert_eq!(w.unit(a).unwrap().pos(), from);
        w.step().unwrap();
        assert_eq!(w.unit(a).unwrap().pos(), to);
        assert_eq!(w.unit(a).unwrap().cargo(), 8);
    }

    #[test]
    fn parallel_refineries_keep_separate_sale_clocks_after_loss_and_restore() {
        let mut w = setup(crate::interchange::dam_land(), false).world().clone();
        let p = |x, y| Pos { x, y };
        // Mine 1 and mine 5 win the two veins in ID order. The nearest
        // powered refinery is 1 (tie with 2) and 4 respectively.
        let first = w.unit_at(p(1, 5)).unwrap().id();
        let last = w.unit_at(p(4, 5)).unwrap().id();
        let mines = [p(1, 4), p(5, 4)];
        let [west, east] = mines.map(|at| w.unit_at(at).unwrap().id());
        let [a, b, ..] = w.demolition.as_ref().unwrap().carriers;
        let initial = w.credits(HUMAN);
        let advance = |w: &mut World, ticks: u16| {
            for _ in 0..ticks {
                w.step().unwrap();
            }
        };
        let restore = |w: &World| {
            let bytes = w.snapshot();
            let restored = World::restore(w.land().clone(), &bytes).unwrap();
            assert_eq!(restored.snapshot(), bytes);
            restored
        };
        // Park one carrier adjacent to each pair of docks.
        for (unit, to) in [(a, p(0, 4)), (b, p(5, 5))] {
            w.issue(HUMAN, Command::Move { unit, to }).unwrap();
        }
        advance(&mut w, World::ED_EXTRACTION_TICKS);
        assert_eq!(w.ed_mining_at(west), Some((160, 8)));
        assert_eq!(w.ed_mining_at(east), Some((160, 3)));
        let mut swapped = w.clone();
        swapped.ed_mines.get_mut(&west).unwrap().ore = 3;
        swapped.ed_mines.get_mut(&east).unwrap().ore = 8;
        assert!(World::restore(w.land().clone(), &swapped.snapshot()).is_err());
        w = restore(&w);
        w.issue(
            HUMAN,
            Command::Harvest {
                unit: a,
                at: mines[0],
            },
        )
        .unwrap();
        advance(&mut w, 32);
        assert_eq!(w.ed_transfer_at(a), Some((west, 0)));
        assert_eq!(w.ed_mining_at(east), Some((192, 3)));
        advance(&mut w, 7);
        w.issue(
            HUMAN,
            Command::Harvest {
                unit: b,
                at: mines[1],
            },
        )
        .unwrap();
        w.step().unwrap();
        assert_eq!(w.ed_transfer_at(a), Some((west, 8)));
        assert_eq!(w.ed_transfer_at(b), Some((east, 0)));
        w = restore(&w);
        advance(&mut w, 18);
        assert_eq!(w.unit(a).unwrap().cargo(), 8);
        assert_eq!(w.unit(b).unwrap().cargo(), 0);
        advance(&mut w, 24);
        assert_eq!(w.ed_transfer_at(a), None);
        assert_eq!(w.ed_transfer_at(b), Some((east, 42)));
        w.step().unwrap();
        assert_eq!(w.ed_transfer_at(a), Some((first, 0)));
        advance(&mut w, 8);
        assert_eq!(w.ed_transfer_at(b), Some((last, 0)));
        advance(&mut w, u16::from(World::ED_DELIVERY_TICK) - 1);
        assert_eq!(w.unit(a).unwrap().cargo(), 0);
        assert_eq!(w.ed_unloading_at(first), Some(7));
        assert_eq!(w.ed_unloading_at(last), None);
        assert_eq!(w.unit(b).unwrap().cargo(), 3);
        // Destroying the reserved destination before the handoff frees
        // the carrier without confiscating its cargo.
        let mut interrupted = restore(&w);
        interrupted.units.get_mut(&last).unwrap().hp = 0;
        interrupted.step().unwrap();
        assert_eq!(interrupted.ed_transfer_at(b), None);
        assert_eq!(restore(&interrupted).unit(b).unwrap().cargo(), 3);
        // Lose power between the two handoffs. The last dock still
        // accepts the partial load, but neither can move its ore.
        let mut dark = w.clone();
        for plant in dark.units.values_mut().filter(|u| u.is_power_plant()) {
            plant.hp = 0;
        }
        dark.step().unwrap();
        assert_eq!(dark.unit(b).unwrap().cargo(), 0);
        dark = restore(&dark);
        advance(&mut dark, u16::from(World::ED_UNLOAD_TICKS) + 1);
        assert_eq!(dark.ed_unloading_at(first), Some(7));
        assert_eq!(dark.ed_unloading_at(last), Some(0));
        assert_eq!(dark.ed_transfer_at(a), None);
        assert_eq!(dark.ed_transfer_at(b), None);
        assert_eq!(dark.income(HUMAN), 0);

        w.step().unwrap();
        assert_eq!(w.ed_unloading_at(first), Some(8));
        assert_eq!(w.ed_unloading_at(last), Some(0));
        assert_eq!(w.income(HUMAN), 0);
        w = restore(&w);
        advance(&mut w, 23);
        assert_eq!(w.ed_unloading_at(first), Some(31));
        assert_eq!(w.ed_unloading_at(last), Some(23));

        // Losing the dock on its final unloading tick abandons only
        // that pending load. The other refinery still sells its partial.
        let mut lost = restore(&w);
        lost.units.get_mut(&first).unwrap().hp = 0;
        lost.step().unwrap();
        assert_eq!(lost.ed_unloading_at(first), None);
        assert_eq!(lost.ed_unloading_at(last), Some(24));
        lost = restore(&lost);
        advance(&mut lost, 8 + 51);
        assert_eq!(restore(&lost).income(HUMAN), 250);

        w.step().unwrap();
        assert_eq!(w.ed_unloading_at(first), None);
        assert_eq!(w.ed_refining_at(first), Some((1, 0)));
        assert_eq!(w.ed_unloading_at(last), Some(24));
        assert_eq!(w.ed_refining_at(last), None);
        assert_eq!(w.income(HUMAN), 0);
        w = restore(&w);
        advance(&mut w, 8);
        assert_eq!(w.ed_refining_at(first), Some((1, 8)));
        assert_eq!(w.ed_unloading_at(last), None);
        assert_eq!(w.ed_refining_at(last), Some((1, 0)));
        assert_eq!(w.income(HUMAN), 40);
        w = restore(&w);
        advance(&mut w, 10);
        assert_eq!(w.ed_refining_at(first), Some((1, 18)));
        assert_eq!(w.ed_refining_at(last), Some((1, 10)));
        assert_eq!(w.income(HUMAN), 140);
        // The four refineries have 72 payment ticks between them, but
        // none has had the 51 powered ticks needed to close a load.
        assert_eq!(w.tick(), 318);
        let mut early = w.clone();
        early.ed_sales.remove(&first).unwrap();
        early.income[1] += 160;
        early.credits[1] += 160;
        assert!(World::restore(w.land().clone(), &early.snapshot()).is_err());
        w.units.get_mut(&first).unwrap().hp = 0;
        w.step().unwrap();
        assert!(w.unit(first).is_none());
        assert_eq!(w.ed_refining_at(first), None);
        assert_eq!(w.ed_refining_at(last), Some((1, 11)));
        assert_eq!(w.income(HUMAN), 145);
        w = restore(&w);
        advance(&mut w, 39);
        assert_eq!(w.ed_refining_at(last), Some((1, 50)));
        w = restore(&w);
        w.step().unwrap();
        assert_eq!(w.ed_refining_at(last), None);
        assert_eq!(w.income(HUMAN), 18 * 5 + 250);
        assert_eq!(restore(&w).credits(HUMAN), initial + 340);
    }

    #[test]
    fn ed_pad_death_rebuild_and_cancel_preserve_payment_and_ids() {
        let game = with_permission(true);
        let mut w = game.world().clone();
        let unit = w.constructor_id.unwrap();
        let pad = Building::LandingZone;
        let build = |x, y| Command::Construct {
            unit,
            building: pad,
            at: Pos { x, y },
        };
        let initial = w.credits(HUMAN);
        assert_eq!(w.issue(HUMAN, build(17, 8)), Err(Error::Occupied));
        w.issue(HUMAN, build(18, 9)).unwrap();
        for _ in 0..500 {
            w.step().unwrap();
        }
        let id = w.ed_pad().unwrap();
        assert_eq!(w.issue(HUMAN, build(19, 9)), Err(Error::Busy));
        assert_eq!(w.credits(HUMAN), initial - 500);
        let bad = |w: &World| assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
        let mut forged = w.clone();
        forged.landing = None;
        bad(&forged);
        forged = w.clone();
        forged.accounts[1].building_orders[pad as usize] = 0;
        bad(&forged);
        forged = w.clone();
        forged.landing.as_mut().unwrap().ticks = 1;
        bad(&forged);
        forged = w.clone();
        forged.credits[1] += 500;
        bad(&forged);
        w.units.get_mut(&id).unwrap().hp = 0;
        w.step().unwrap();
        let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        assert_eq!(w.ed_pad(), None);
        w.issue(HUMAN, build(18, 9)).unwrap();
        w.units.get_mut(&unit).unwrap().hp = 0;
        w.step().unwrap();
        let w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        assert_eq!(w.credits(HUMAN), initial - 1000);
        assert_eq!(w.completed_buildings(HUMAN, pad), Some(1));
        assert_eq!(w.ed_pad(), None);
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed6_opening_binds_trucks_and_future_raids() -> std::io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = crate::archive::Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_edmission6")?;
        let game = Session::ed6(land, &mission, &data.parameters()?, &data, 12)?;
        let initial = game.world();
        #[track_caller]
        fn restored(world: &World) -> World {
            World::restore(world.land().clone(), &world.snapshot()).unwrap()
        }

        // A surviving truck can move and take damage after a casualty.
        let mut w = initial.clone();
        let [lost, moved, _] = w.demolition.as_ref().unwrap().trucks;
        let at = w.units[&lost].pos;
        w.units.get_mut(&lost).unwrap().hp = 0;
        w.step().unwrap();
        let truck = w.units.get_mut(&moved).unwrap();
        truck.pos = at;
        truck.hp = 1;
        w.refresh_vision();
        assert!(restored(&w).matches_air_roster(initial));

        let mut altered = w.clone();
        let armor = &mut altered.units.get_mut(&moved).unwrap().combat.armor;
        *armor = (*armor + 1) % 101;
        assert!(!restored(&altered).matches_air_roster(initial));
        let mut shifted = w.clone();
        let points = &mut shifted.demolition.as_mut().unwrap().points;
        points[10] = if points[10] == points[7] {
            points[8]
        } else {
            points[7]
        };
        assert!(!restored(&shifted).matches_air_roster(initial));
        // No helicopter from the first raid exists to check yet.
        w.demolition.as_mut().unwrap().profiles[2].sight ^= 1;
        assert!(!restored(&w).matches_air_roster(initial));
        Ok(())
    }

    #[test]
    fn truck_loss_resumes_at_next_state_wake() {
        let game = start();
        let mut obj = game.objective();
        let mut w = game.world().clone();
        for t in 1..=167 {
            let before = obj.before_battle(&mut w);
            w.step().unwrap();
            if t == 70 {
                for id in w.ed6_trucks().into_iter().flatten().take(2) {
                    w.units.remove(&id);
                }
                w.demolition.as_mut().unwrap().losses.0 = true;
            }
            obj.after_battle(&w, before);
            if t == 70 {
                w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
                assert!(w.matches_air_roster(game.world()));
                obj = Objective::decode(&obj.encode(), &w).unwrap();
            }
            if let Objective::Ed6(e) = obj {
                assert_eq!(e.goals()[1], if t < 70 { 0 } else { 2 });
                assert_eq!(e.outcome(), (t == 167).then_some(false));
            }
        }
    }

    #[test]
    fn checkpoint_checks_both_raid_mounts_before_the_first_wave() {
        let w = start().world().clone();
        let restore = |w: &World| World::restore(w.land().clone(), &w.snapshot());
        let w = restore(&w).unwrap();
        let ion = Weapon {
            effect: Effect::Ion(IonSpeed::Original),
            harm: 5,
            burst_hold: Some(0),
            ..Weapon::test_gun()
        };
        for shared in [false, true] {
            let mut forged = w.clone();
            let raid = forged.demolition.as_mut().unwrap();
            if shared {
                raid.profiles[2].weapon = Some(ion);
            } else {
                raid.launcher = ion;
            }
            assert!(matches!(restore(&forged), Err(Error::InvalidSnapshot)));
        }
        // The second ground tank uses a separate launcher for air targets.
        let mut ground = w;
        ground.demolition.as_mut().unwrap().profiles[1].weapon = Some(ion);
        restore(&ground).unwrap();
    }

    #[test]
    fn simultaneous_waves_use_updated_counts_and_validate_issued_ids() {
        let game = start();
        let mut w = game.world().clone();
        let factories: Vec<_> = w.units().filter(|u| u.is_factory()).map(Unit::id).collect();
        for _ in 0..4 {
            for &unit in &factories {
                w.issue(HUMAN, Command::Produce { unit }).unwrap();
            }
            w.step().unwrap();
            w.step().unwrap();
        }
        assert_eq!(w.armed_count(HUMAN), 20);
        w.tick = 13064;
        w.ed6_wave(false);
        w.ed6_wave(true);
        assert_eq!((w.armed_count(GROUND), w.armed_count(AIR)), (16, 1));
        assert!(!w.hostile(GROUND, AIR));
        let rotor = w
            .units()
            .find(|u| u.player == AIR && u.is_aircraft())
            .unwrap();
        assert_eq!(rotor.air.weapon, AirWeapon::Shared);
        assert_eq!(
            w.units()
                .filter(|u| u.player == GROUND && u.anti_air_damage().is_some())
                .count(),
            8
        );
        let mut clipped = w.clone();
        clipped.units.get_mut(&rotor.id).unwrap().flight = None;
        assert!(World::restore(w.land().clone(), &clipped.snapshot()).is_err());
        let launcher = w.units().find(|u| w.ed6_arrival(u) == Some(1)).unwrap();
        let mut swapped = w.clone();
        swapped.units.get_mut(&launcher.id).unwrap().air.weapon = AirWeapon::Shared;
        assert!(World::restore(w.land().clone(), &swapped.snapshot()).is_err());
        let land = w.land().clone();
        let mut forged = World::restore(land.clone(), &w.snapshot()).unwrap();
        forged.tick = 13063;
        assert!(World::restore(land.clone(), &forged.snapshot()).is_err());
        let d = w.demolition.as_mut().unwrap();
        d.carriers[0] = d.carriers[1];
        assert!(World::restore(land, &w.snapshot()).is_err());
    }

    #[test]
    fn dam_interchange() {
        let mut game = restore(&setup(crate::interchange::dam_land(), false));
        let w = game.world();
        let [a, b, ..] = w.demolition.as_ref().unwrap().carriers;
        let p = |x, y| Pos { x, y };
        let mines = [p(1, 4), p(5, 4)];
        let [west, east] = mines.map(|at| w.unit_at(at).unwrap().id());
        let refineries = [p(1, 5), p(4, 5)].map(|at| w.unit_at(at).unwrap().id());
        let mut tape = Recorder::start(Vec::new(), &game).unwrap();
        let mut source = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
        let mut trace = Vec::new();
        let mut mid = Vec::new();
        let land = game.world().land().clone();
        while goal(&game).outcome().is_none() {
            let w = game.world();
            let t = w.tick();
            assert!(t < 750);
            let commands = match t {
                65 => {
                    let unit = w.units().find(|u| u.is_factory()).unwrap().id();
                    vec![Command::Produce { unit }]
                }
                70 => {
                    let target = w.units().find(|u| u.player == GROUND).unwrap().id;
                    let unit = w
                        .units()
                        .find(|u| u.player == HUMAN && u.weapon_damage().is_some())
                        .unwrap()
                        .id;
                    vec![Command::Attack { unit, target }]
                }
                // Both routes must be issued before the dam sequence
                // locks controls. Mining started at the opening tick.
                100 => [(a, p(0, 4)), (b, p(5, 5))]
                    .map(|(unit, to)| Command::Move { unit, to })
                    .into(),
                160 => {
                    assert_eq!(w.ed_mining_at(west), Some((160, 8)));
                    assert_eq!(w.ed_mining_at(east), Some((160, 3)));
                    [a, b]
                        .into_iter()
                        .zip(mines)
                        .map(|(unit, at)| Command::Harvest { unit, at })
                        .collect()
                }
                455 => [7, 8]
                    .into_iter()
                    .zip(w.ed6_trucks())
                    .map(|(i, unit)| Command::Move {
                        unit: unit.unwrap(),
                        to: w.ed6_point(i).unwrap(),
                    })
                    .collect(),
                _ => Vec::new(),
            };
            let turn = Turn {
                number: game.next_turn(),
                orders: commands
                    .into_iter()
                    .map(|c| source.issue(c).unwrap())
                    .collect(),
            };
            let ticks = game.advance(turn.clone()).unwrap();
            tape.record(&turn, &ticks).unwrap();
            trace.extend(ticks);
            match game.world().tick() {
                70 | 180 | 450 | 455 => game = restore(&game),
                100 => {
                    let mut state = game.objective().encode();
                    assert_eq!(state[1], 1);
                    state[1] = 0;
                    assert!(Objective::decode(&state, game.world()).is_err());
                    game = restore(&game);
                }
                200 => {
                    assert_eq!(goal(&game).timers(), [20, 0, 13064, 0]);
                    assert!(!goal(&game).controls());
                    // The shared save resumes both carriers reaching
                    // for their loads. Neither mine has handed off yet.
                    for (unit, mine) in [(a, west), (b, east)] {
                        assert_eq!(game.world().ed_transfer_at(unit), Some((mine, 8)));
                        assert_eq!(game.world().unit(unit).unwrap().cargo(), 0);
                    }
                    assert_eq!(game.world().income(HUMAN), 0);
                    mid = game.save();
                    game = restore(&game);
                }
                220 => {
                    game = restore(&game);
                    for (unit, mine, ore) in [(a, west, 8), (b, east, 3)] {
                        assert_eq!(game.world().ed_transfer_at(unit), Some((mine, 28)));
                        assert_eq!(game.world().unit(unit).unwrap().cargo(), ore);
                    }
                }
                245 | 270 => {
                    game = restore(&game);
                    let w = game.world();
                    // Both carriers reserve on tick 243, release the
                    // cargo on 268 and retract as the dock unloads.
                    let elapsed = u8::try_from(w.tick() - 243).unwrap();
                    for (unit, id) in [a, b].into_iter().zip(refineries) {
                        assert_eq!(w.ed_transfer_at(unit), Some((id, elapsed)));
                        assert_eq!(w.ed_unloading_at(id), elapsed.checked_sub(25));
                        assert_eq!(w.ed_refining_at(id), None);
                    }
                }
                300 | 305 | 350 => {
                    game = restore(&game);
                    let w = game.world();
                    let paid = u8::try_from(w.tick() - 300).unwrap();
                    for (unit, id) in [a, b].into_iter().zip(refineries) {
                        assert_eq!(w.ed_transfer_at(unit), None);
                        assert_eq!(w.ed_unloading_at(id), None);
                        assert_eq!(w.ed_refining_at(id), Some((1, paid)));
                    }
                    assert_eq!(w.income(HUMAN), 2 * 5 * u32::from(paid));
                }
                _ => (),
            }
        }
        assert_eq!(goal(&game).goals(), [1; 3]);
        assert_eq!(goal(&game).result_tick(), Some(554));
        assert_eq!(game.world().income(HUMAN), 500);
        assert!(
            refineries
                .into_iter()
                .all(|id| game.world().ed_refining_at(id).is_none())
        );
        let recording = tape.finish().unwrap();
        let saved = restore(&game).save();
        let mut replayed = Vec::new();
        let end = replay::play(land, &recording[..], |tick| replayed.push(tick)).unwrap();
        assert_eq!(replayed, trace);
        assert!(end.save() == saved);
        if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
            let mut log = Vec::new();
            for tick in trace {
                writeln!(log, "{tick}").unwrap()
            }
            for (name, bytes) in [
                ("dam.rec", recording),
                ("dam.txt", log),
                ("dam-mid.save", mid),
                ("dam.save", saved),
            ] {
                std::fs::File::create_new(std::path::Path::new(&dir).join(name))
                    .unwrap()
                    .write_all(&bytes)
                    .unwrap();
            }
        }
    }
}
