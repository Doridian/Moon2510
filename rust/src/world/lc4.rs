//! LC4. Scripted aircraft use the air lane and bomb target tiles.
//! The relief company and capture vehicle arrive from the landing zone.
use super::*;

const UCS: Player = Player(0);
const LC: Player = Player(1);
const CAPTURE: u16 = 200;
const DEPLOYED: u8 = 3;
const ALLIED: u8 = 4;
// LCULU1 hull and LCSBC1 mount, delivered as a single order.
pub(crate) const LC4_COST: u32 = 800;
pub(crate) const LC4_TICKS: u16 = 600;

#[derive(Clone, Debug)]
pub(super) struct Lc4 {
    points: [Pos; 14],
    profiles: [Combat; 8],
    hq: UnitId,
    initial: u32,
    stage: u8,
    work: u16,
    replacements: Vec<UnitId>,
    delivery: Option<u16>,
    // Only timed reinforcements vary in composition. Fixed groups can
    // be identified by ID even after the deaths of their neighbours.
    waves: BTreeMap<UnitId, u8>,
    pub(super) losses: (bool, bool),
}

impl Lc4 {
    fn arrival(&self, id: UnitId, last: u32) -> Option<usize> {
        match id.get().checked_sub(self.initial)? {
            1..=18 => Some(0),
            19..=21 => Some(5),
            22..=24 => Some(6),
            25 => Some(7),
            _ if self.replacements.contains(&id) => Some(7),
            n if n > 25 && self.stage == ALLIED && id.get() > last.saturating_sub(6) => Some(0),
            _ => self.waves.get(&id).map(|&slot| usize::from(slot)),
        }
    }

    pub(super) fn marker(&self, id: UnitId, last: u32) -> Option<Pos> {
        let i = match id.get().checked_sub(self.initial)? {
            n @ 1..=9 => 1 + (n - 1) / 3,
            n @ 10..=18 => 5 + (n - 10) / 3,
            n if n > 25 && self.stage == ALLIED && id.get() > last.saturating_sub(6) => 8,
            _ => return None,
        };
        Some(self.points[i as usize])
    }
}

impl World {
    pub(crate) fn set_lc4(
        &mut self,
        points: [Pos; 14],
        profiles: [Combat; 8],
    ) -> Result<(), Error> {
        if self.tick != 0
            || self.participants != 7
            || self.scenario != Scenario::Skirmish
            || self.recipe.is_some()
        {
            return Err(Error::InvalidProfile);
        }
        let hq = self
            .unit_at(points[8])
            .filter(|u| u.player == UCS && u.is_outpost())
            .ok_or(Error::InvalidProfile)?
            .id;
        self.scenario = Scenario::Lc4;
        self.raid = Some(Lc4 {
            points,
            profiles,
            hq,
            initial: self.last_id,
            stage: 0,
            work: 0,
            replacements: Vec::new(),
            delivery: None,
            waves: BTreeMap::new(),
            losses: (false, false),
        });
        for i in 0..3 {
            self.credits[i] = self.starting_credits(i);
        }
        self.register_air_roster()?;
        self.start_exploration(false)?;
        self.validate_lc4()
    }

    // Future waves depend on the saved templates even before they spawn.
    // Among the original placements only the HQ can change hands.
    pub(super) fn matches_lc4_deployment(&self, opening: &World) -> bool {
        let (Some(saved), Some(initial)) = (&self.raid, &opening.raid) else {
            return false;
        };
        saved.points == initial.points
            && saved.profiles == initial.profiles
            && saved.hq == initial.hq
            && saved.initial == initial.initial
            && self.matches_placements(opening, Some(saved.hq))
    }

    pub fn lc4(&self) -> bool {
        self.raid.is_some()
    }
    pub fn lc4_point(&self, i: usize) -> Option<Pos> {
        self.raid.as_ref()?.points.get(i).copied()
    }
    pub fn lc4_hq(&self) -> Option<UnitId> {
        self.unit(self.raid.as_ref()?.hq).map(Unit::id)
    }
    pub fn lc4_hacker(&self) -> Option<UnitId> {
        let r = self.raid.as_ref()?;
        let id = r
            .replacements
            .last()
            .copied()
            .unwrap_or(UnitId::new(r.initial.checked_add(25)?)?);
        self.unit(id).map(Unit::id)
    }
    pub fn lc4_lz(&self) -> Option<UnitId> {
        self.unit_at(self.lc4_point(10)?)
            .filter(|u| u.is_outpost() && u.player == LC)
            .map(Unit::id)
    }
    /// Remaining ticks, zero if all exits are occupied. Destroying the
    /// landing zone cancels the shipment without returning its price.
    pub fn lc4_requisition(&self) -> Option<u16> {
        let ticks = self.raid.as_ref()?.delivery?;
        self.lc4_lz().map(|_| ticks)
    }

    pub fn lc4_can_replace(&self) -> bool {
        self.lc4_deployed()
            && !self.lc4_captured()
            && self.lc4_hq().is_some()
            && self.lc4_lz().is_some()
            && self.lc4_hacker().is_none()
            && self.lc4_requisition().is_none()
            && self.credits(LC) >= LC4_COST
    }

    pub(super) fn lc4_produce(&mut self, player: Player, id: UnitId) -> Result<(), Error> {
        if self.unit(id).ok_or(Error::UnknownUnit)?.player != player {
            return Err(Error::WrongOwner);
        }
        if self.lc4_lz() != Some(id) {
            return Err(Error::WrongUnitType);
        }
        if self.credits(LC) < LC4_COST {
            return Err(Error::InsufficientCredits);
        }
        if !self.lc4_can_replace() {
            return Err(Error::Busy);
        }
        self.credits[1] -= LC4_COST;
        self.raid.as_mut().expect("LC4 landing zone").delivery = Some(LC4_TICKS);
        Ok(())
    }

    fn lc4_delivery(&mut self) {
        let Some(r) = &mut self.raid else { return };
        let Some(remaining) = &mut r.delivery else {
            return;
        };
        *remaining = remaining.saturating_sub(1);
        if *remaining != 0 {
            return;
        }
        let profile = r.profiles[7];
        let Some(lz) = self.lc4_lz().and_then(|id| self.unit(id)) else {
            return;
        };
        for at in production::exits(lz.footprint(), lz.pos) {
            if let Ok(id) = self.place_vehicle(LC, at, false) {
                self.apply_profile(id, profile);
                let r = self.raid.as_mut().expect("LC4 landing zone");
                r.delivery = None;
                r.replacements.push(id);
                break;
            }
        }
    }
    pub fn lc4_deployed(&self) -> bool {
        self.raid.as_ref().is_some_and(|r| r.stage >= DEPLOYED)
    }
    pub fn lc4_allied(&self) -> bool {
        self.raid.as_ref().is_some_and(|r| r.stage == ALLIED)
    }
    pub fn lc4_captured(&self) -> bool {
        self.lc4_allied()
            || self
                .raid
                .as_ref()
                .and_then(|r| self.unit(r.hq))
                .is_some_and(|u| u.player == LC)
    }
    pub fn lc4_arrival(&self, u: &Unit) -> Option<usize> {
        self.raid.as_ref()?.arrival(u.id, self.last_id)
    }
    pub fn lc4_work(&self) -> u16 {
        self.raid
            .as_ref()
            .filter(|r| {
                self.lc4_hacker()
                    .and_then(|id| self.unit(id))
                    .is_some_and(|u| u.order() == Order::Attack(r.hq))
            })
            .map_or(0, |r| r.work)
    }
    pub(crate) fn lc4_losses(&self) -> (bool, bool) {
        self.raid.as_ref().map_or((false, false), |r| r.losses)
    }

    pub(super) fn lc4_fixed(&self, u: &Unit) -> bool {
        self.lc4_arrival(u) == Some(0)
    }
    pub(super) fn lc4_can_rally(&self, u: &Unit, to: Pos) -> bool {
        self.raid
            .as_ref()
            .is_some_and(|r| match r.arrival(u.id, self.last_id) {
                Some(0) => r.marker(u.id, self.last_id) == Some(to),
                Some(1..=4) => to == r.points[1] || to == r.points[5],
                _ => false,
            })
    }
    pub(super) fn lc4_can_capture(&self, u: &Unit, target: UnitId) -> bool {
        self.raid.as_ref().is_some_and(|r| {
            target == r.hq && self.lc4_hacker() == Some(u.id) && !self.lc4_captured()
        })
    }
    pub(super) fn lc4_redirect(&mut self, id: UnitId, order: Order) {
        if self.lc4_hacker() == Some(id)
            && self.unit(id).is_some_and(|u| u.order() != order)
            && let Some(r) = &mut self.raid
        {
            r.work = 0;
        }
    }

    fn lc4_working(&self) -> bool {
        let Some(hacker) = self.lc4_hacker().and_then(|id| self.unit(id)) else {
            return false;
        };
        let Some(hq) = self.lc4_hq().and_then(|id| self.unit(id)) else {
            return false;
        };
        hq.player == UCS
            && hacker.order() == Order::Attack(hq.id)
            && hq.tiles().any(|at| at.distance(hacker.pos) == 1)
    }

    pub(super) fn tick_lc4(&mut self) {
        if !self.lc4_deployed() {
            return;
        }
        self.lc4_delivery();
        let working = self.lc4_working();
        let Some(r) = &mut self.raid else { return };
        r.work = if working { r.work + 1 } else { 0 };
        if r.work == CAPTURE {
            r.work = 0;
            let hq = r.hq;
            self.units.get_mut(&hq).expect("live headquarters").player = LC;
            self.clear_dead_targets(&BTreeSet::from([hq]));
            self.refresh_vision();
        }
    }
    pub(crate) fn lc4_grant(&mut self, amount: u32) {
        self.credits[0] = self.credits[0].saturating_add(amount);
    }

    pub fn lc4_marker(&self, id: UnitId) -> Option<Pos> {
        self.unit(id)?;
        self.raid.as_ref()?.marker(id, self.last_id)
    }

    pub(crate) fn lc4_second_strike(&self) -> bool {
        self.raid.as_ref().is_some_and(|r| r.stage >= 2)
    }

    // Use the existing placement search, including for aircraft approaching
    // over water. Switch to the air lane before the first movement tick.
    fn lc4_group(&mut self, entry: usize, group: &[(usize, Option<Pos>)], stage: u8) {
        let Some(r) = self.raid.as_ref() else { return };
        let profiles = r.profiles;
        let sites = self.shore_tiles(r.points[entry], group.len());
        if sites.len() != group.len() || self.last_id.checked_add(group.len() as u32).is_none() {
            return;
        }
        for (at, &(slot, to)) in sites.into_iter().zip(group) {
            let player = if slot < 5 { UCS } else { LC };
            let id = self
                .place_vehicle(player, at, false)
                .expect("free validated LC4 arrival");
            self.apply_profile(id, profiles[slot]);
            let unit = self.units.get_mut(&id).expect("new arrival");
            if slot <= 1 {
                unit.flight = Some(Flight::cruising());
            } else if matches!(slot, 5 | 6) {
                unit.air.weapon = AirWeapon::Shared;
            }
            if let Some(to) = to
                && let Role::Vehicle { order, .. } = &mut unit.role
            {
                *order = Order::Rally(to);
            }
            if (1..=4).contains(&slot) {
                self.raid
                    .as_mut()
                    .expect("LC4")
                    .waves
                    .insert(id, slot as u8);
            }
        }
        let r = self.raid.as_mut().expect("LC4");
        r.stage = stage;
        r.waves.retain(|id, _| self.units.contains_key(id));
        self.refresh_vision();
    }

    pub(crate) fn lc4_strike(&mut self, entry: usize, targets: [usize; 3]) {
        let group: [_; 9] = std::array::from_fn(|i| (0, self.lc4_point(targets[i / 3])));
        self.lc4_group(entry, &group, if entry == 0 { 1 } else { 2 });
    }
    pub(crate) fn lc4_deploy(&mut self) {
        // Bounded home transport from the landing pad. Three of each
        // existing LCULU3 design plus an LCULU1 carrying LCSBC1.
        self.lc4_group(
            10,
            &[5, 5, 5, 6, 6, 6, 7].map(|slot| (slot, None)),
            DEPLOYED,
        );
    }
    pub(crate) fn lc4_wave(&mut self, air: bool, target: Pos, count: usize) {
        if !self
            .has_arrival_space(count + 8 - self.raid.as_ref().expect("LC4 wave").replacements.len())
        {
            return;
        }
        let group: Vec<_> = (0..count)
            .map(|i| (if air { 1 } else { 2 + i % 3 }, Some(target)))
            .collect();
        self.lc4_group(11, &group, DEPLOYED);
    }
    pub(crate) fn lc4_alliance(&mut self) {
        self.lc4_group(9, &[(0, self.lc4_point(8)); 6], ALLIED);
        // LC stands down. UCS retains its attack-on-point orders.
        for unit in self.units.values_mut().filter(|u| u.player == LC) {
            if let Role::Vehicle {
                order: order @ Order::Attack(_),
                ..
            } = &mut unit.role
            {
                *order = Order::Idle;
                unit.check = None;
                unit.travel_progress = 0;
            }
        }
    }

    pub(crate) fn lc4_kill(&mut self, player: Player, center: Pos, radius: u16) {
        // src/area.cpp first filters 4x4 cells, then checks anchor distance.
        let cell = |at: Pos| Pos {
            x: at.x / 4,
            y: at.y / 4,
        };
        let mut dead = BTreeSet::new();
        self.units.retain(|&id, u| {
            if u.player == player
                && WeaponRange::half_distance(cell(u.pos), cell(center)) / 2
                    <= u32::from(radius.div_ceil(4))
                && WeaponRange::half_distance(u.pos, center) / 2 <= u32::from(radius)
            {
                dead.insert(id);
                false
            } else {
                true
            }
        });
        self.clear_dead_targets(&dead);
        self.refresh_vision();
    }

    // #1210 AttackOnPoint targets the marker, not the anchor of the
    // building. MIS_PLBOMB1 has a four-tile blast radius. Share the
    // ordinary volley pipeline, shot cooldowns and simultaneous deaths.
    pub(super) fn lc4_bomb(&mut self, hits: &mut Vec<Volley>, shooters: &mut BTreeSet<UnitId>) {
        let Some(r) = &self.raid else { return };
        for u in self.units.values() {
            let Some(at) = r.marker(u.id, self.last_id) else {
                continue;
            };
            if !u.in_flight()
                || !u.has_ammo()
                || u.reload_ticks() > 1
                || !u.reaches_from(u.pos, at)
                || self.unit_at(at).is_none_or(|target| target.player == UCS)
            {
                continue;
            }
            let Some(gun) = u.combat.weapon else { continue };
            for target in self.units.values().filter(|other| {
                !other.airborne()
                    && other.player != UCS
                    && WeaponRange::half_distance(other.closest_tile(at), at) <= 8
            }) {
                hits.push(Volley {
                    source: u.id,
                    effect: crate::world::Effect::Direct,
                    target: target.id,
                    damage: gun.damage,
                    rounds: gun.rounds,
                    harm: gun.harm,
                });
            }
            shooters.insert(u.id);
            self.shot_sources.push(ShotActors {
                layer: Layer::Surface,
                source: u.id,
                target: None,
                beam: None,
            });
            self.shots.push((u.pos, at));
        }
    }

    pub(super) fn write_lc4(&self, bytes: &mut Vec<u8>) {
        let r = self.raid.as_ref().expect("LC4 config");
        for point in r.points {
            bytes.extend(point.x.to_le_bytes());
            bytes.extend(point.y.to_le_bytes());
        }
        for p in r.profiles {
            snapshot::write_combat(bytes, p);
        }
        bytes.extend(r.hq.get().to_le_bytes());
        bytes.extend(r.initial.to_le_bytes());
        bytes.push(r.stage);
        bytes.extend(self.lc4_work().to_le_bytes());
        bytes.extend(self.lc4_requisition().unwrap_or(u16::MAX).to_le_bytes());
        bytes.push(r.replacements.len() as u8);
        for id in &r.replacements {
            bytes.extend(id.get().to_le_bytes());
        }
        // One byte per living timed arrival, in unit order. The roster
        // already encodes deaths. No stale wave IDs survive a round trip.
        for id in self.units.keys() {
            if r.timed(*id, self.last_id) {
                bytes.push(r.waves[id]);
            }
        }
    }

    pub(super) fn read_lc4(&mut self, input: &mut snapshot::Reader<'_>) -> Result<(), Error> {
        let mut points = [Pos { x: 0, y: 0 }; 14];
        for point in &mut points {
            *point = input.pos()?;
        }
        let mut profiles = [Combat::STOCK; 8];
        for p in &mut profiles {
            *p = input.combat()?;
        }
        let hq = UnitId::new(u32::from_le_bytes(input.take()?)).ok_or(Error::InvalidSnapshot)?;
        let initial = u32::from_le_bytes(input.take()?);
        let [stage] = input.take()?;
        let work = u16::from_le_bytes(input.take()?);
        let delivery = match u16::from_le_bytes(input.take()?) {
            u16::MAX => None,
            n @ 0..=LC4_TICKS => Some(n),
            _ => return Err(Error::InvalidSnapshot),
        };
        let [count] = input.take()?;
        if count > 2 {
            return Err(Error::InvalidSnapshot);
        }
        let mut replacements = Vec::new();
        for _ in 0..count {
            replacements.push(
                UnitId::new(u32::from_le_bytes(input.take()?)).ok_or(Error::InvalidSnapshot)?,
            );
        }
        let mut r = Lc4 {
            delivery,
            replacements,
            points,
            profiles,
            hq,
            initial,
            stage,
            work,
            waves: BTreeMap::new(),
            losses: (false, false),
        };
        for &id in self.units.keys() {
            if r.timed(id, self.last_id) {
                let [slot] = input.take()?;
                let offset = r.wave_offset(id).ok_or(Error::InvalidSnapshot)?;
                if slot != 1 && u32::from(slot) != 2 + offset % 3 {
                    return Err(Error::InvalidSnapshot);
                }
                r.waves.insert(id, slot);
            }
        }
        self.raid = Some(r);
        self.wing = Some(super::air_roster::Wing::read(input)?);
        Ok(())
    }

    fn valid_deliveries(&self, r: &Lc4) -> bool {
        let Some(spent) = self.starting_credits(1).checked_sub(self.credits(LC)) else {
            return false;
        };
        let paid = spent / LC4_COST;
        let shipped = r.replacements.len() as u32;
        let outstanding = shipped + u32::from(r.delivery.is_some());
        if !spent.is_multiple_of(LC4_COST)
            || paid < outstanding
            || paid > shipped + 1
            || paid > 0 && !self.lc4_deployed()
            || paid > outstanding && self.lc4_lz().is_some()
            || r.delivery.is_some() && (self.lc4_lz().is_none() || self.lc4_allied())
        {
            return false;
        }
        if paid == 0 {
            return true;
        }
        let elapsed =
            shipped * u32::from(LC4_TICKS) + u32::from(LC4_TICKS - r.delivery.unwrap_or(LC4_TICKS));
        if self.tick < 297 + u64::from(elapsed) {
            return false;
        }
        // A new order can follow only a casualty. Each delivered unit
        // falls between complete three-vehicle scripted groups.
        let mut previous = r.initial + 25;
        for (i, id) in r.replacements.iter().enumerate() {
            if id.get() <= previous
                || id.get()
                    > self
                        .last_id
                        .saturating_sub(if self.lc4_allied() { 6 } else { 0 })
                || !(id.get() - r.initial - 26 - i as u32).is_multiple_of(3)
                || self
                    .units
                    .contains_key(&UnitId::new(previous).expect("positive ID"))
            {
                return false;
            }
            previous = id.get();
        }
        shipped == paid || self.lc4_hacker().is_none()
    }

    // Only the six armed relief vehicles contribute to #541 on this
    // surface. At most one triple can be requested per ground timer.
    // Dead arrivals have no profile record. Surviving members must agree
    // on whether their three-ID block came from the air or ground timer.
    pub(crate) fn lc4_waves_fit(&self, elapsed: u64) -> bool {
        let Some(r) = self.raid.as_ref() else {
            return false;
        };
        let fixed = if self.lc4_allied() { 31 } else { 25 };
        let Some(waves) = self
            .last_id
            .checked_sub(r.initial)
            .and_then(|n| n.checked_sub(fixed + r.replacements.len() as u32))
        else {
            return false;
        };
        let air = elapsed / 11000;
        let ground = elapsed.saturating_add(1000) / 8000;
        if !waves.is_multiple_of(3) || u64::from(waves / 3) > air + ground {
            return false;
        }
        let mut groups = BTreeMap::new();
        for (&id, &slot) in &r.waves {
            let Some(offset) = r.wave_offset(id) else {
                return false;
            };
            if groups
                .insert(offset / 3, slot == 1)
                .is_some_and(|prev| prev != (slot == 1))
            {
                return false;
            }
        }
        let live_air = groups.values().filter(|&&f| f).count() as u64;
        live_air <= air && (groups.len() as u64) - live_air <= ground
    }

    pub(super) fn validate_lc4(&self) -> Result<(), Error> {
        let r = self.raid.as_ref().ok_or(Error::InvalidSnapshot)?;
        self.validate_air_roster(r.initial)?;
        let issued = self
            .last_id
            .checked_sub(r.initial)
            .ok_or(Error::InvalidSnapshot)?;
        let valid_count = match r.stage {
            0 => issued == 0 && self.tick < 204,
            1 => issued == 9 && self.tick >= 204,
            2 => issued == 18 && self.tick >= 225,
            DEPLOYED | ALLIED => {
                self.tick >= if r.stage == ALLIED { 550 } else { 297 }
                    && self.lc4_waves_fit(self.tick.saturating_sub(297))
            }
            _ => false,
        };
        if !valid_count
            || !self.has_arrival_space([33, 24, 15, 8, 2][r.stage as usize] - r.replacements.len())
            || r.initial < 3
            || r.initial as usize > self.land.points().len()
            || r.hq.get() > r.initial
            || self.income != [0; 16]
            || self
                .credits
                .iter()
                .enumerate()
                .any(|(i, &n)| i != 1 && n != self.starting_credits(i))
            || !self.valid_deliveries(r)
            || r.work >= CAPTURE
            || r.work > 0
                && (!self.lc4_working() || u64::from(r.work) > self.tick.saturating_sub(296))
            || r.points.iter().any(|p| self.land.point(p.x, p.y).is_none())
            || [1, 2, 3, 5, 6, 7, 8, 10]
                .into_iter()
                .any(|i| !self.standable(r.points[i]))
            || r.profiles.iter().enumerate().any(|(slot, p)| {
                !p.valid(false)
                    || p.weapon.is_some() != (slot != 7)
                    || matches!(slot, 5 | 6) && !p.valid_shared_gun()
                    || slot < 2 && !matches!(p.travel, Travel::Vehicle { .. })
            })
            || self.tick == 0 && self.unit(r.hq).is_none()
        {
            return Err(Error::InvalidSnapshot);
        }
        for u in self.units() {
            if !matches!(
                u.role,
                Role::Outpost { dormant: false, .. }
                    | Role::Vehicle {
                        kind: VehicleKind::Profiled,
                        cargo: 0,
                        ..
                    }
            ) || u.reload_ticks() != 0 && u.combat.weapon.is_none()
            {
                return Err(Error::InvalidSnapshot);
            }
            if u.id == r.hq
                && (!u.is_outpost()
                    || !u.occupies(r.points[8])
                    || !matches!(u.player, UCS | LC)
                    || u.player == LC && (!self.lc4_deployed() || self.tick < 496)
                    || u.player == UCS && self.lc4_allied())
            {
                return Err(Error::InvalidSnapshot);
            }
            if u.id.get() > r.initial {
                let slot = r
                    .arrival(u.id, self.last_id)
                    .ok_or(Error::InvalidSnapshot)?;
                if u.is_outpost()
                    || u.player != if slot < 5 { UCS } else { LC }
                    || u.combat != r.profiles[slot]
                    || u.is_aircraft() != (slot <= 1)
                    || u.air.weapon
                        != if matches!(slot, 5 | 6) {
                            AirWeapon::Shared
                        } else {
                            AirWeapon::None
                        }
                    || slot == 0
                        && (!u.in_flight()
                            || match u.order() {
                                Order::Rally(_) => false,
                                Order::Idle => r
                                    .marker(u.id, self.last_id)
                                    .is_none_or(|at| u.pos.distance(at) > 1),
                                _ => true,
                            })
                {
                    return Err(Error::InvalidSnapshot);
                }
            } else if u.player == LC && !u.is_outpost() {
                return Err(Error::InvalidSnapshot);
            }
        }
        Ok(())
    }
}

impl Lc4 {
    fn wave_offset(&self, id: UnitId) -> Option<u32> {
        let earlier = self.replacements.iter().filter(|&&p| p < id).count() as u32;
        id.get()
            .checked_sub(self.initial)?
            .checked_sub(26 + earlier)
    }
    fn timed(&self, id: UnitId, last: u32) -> bool {
        !self.replacements.contains(&id)
            && id.get().saturating_sub(self.initial) > 25
            && (self.stage != ALLIED || id.get() <= last.saturating_sub(6))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::objective::Objective;
    use crate::replay::{self, Recorder};
    use crate::session::Session;
    use crate::turns::{Host, MachineId, OrderSource};
    use std::io::Write;

    fn opening(blocked: bool) -> Session {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
        let points = [
            (5, 10),
            (5, 4),
            (3, 4),
            (7, 4),
            (26, 12),
            (26, 5),
            (24, 5),
            (28, 5),
            (4, 27),
            (4, 18),
            (10, 27),
            (17, 19),
            (5, 4),
            (26, 5),
        ]
        .map(|(x, y)| Pos { x, y });
        for (player, locations) in [
            (Player(2), &[1, 2, 3][..]),
            (LC, &[5, 6, 7, 10][..]),
            (UCS, &[8][..]),
        ] {
            for &i in locations {
                let shape = if i == 8 {
                    Footprint::decode(0xc000).unwrap()
                } else {
                    Footprint::SINGLE
                };
                w.hostile_outpost(player, points[i], false, shape).unwrap();
            }
        }
        if blocked {
            for x in [9, 11] {
                w.hostile_outpost(LC, Pos { x, y: 26 }, false, Footprint::SINGLE)
                    .unwrap();
            }
        }
        let mut profiles = [Combat {
            travel: Travel::vehicle(1),
            weapon: Some(Weapon {
                damage: 1000,
                range: 1.into(),
                ..Weapon::test_gun()
            }),
            ..Combat::STOCK
        }; 8];
        profiles[7].weapon = None;
        Session::start_lc4(w, points, profiles)
            .unwrap()
            .with_fog()
            .unwrap()
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc4_binds_hq_and_future_raids() -> std::io::Result<()> {
        let wd = std::env::var_os("MOON_WD").unwrap();
        let data = crate::archive::Archive::open(std::path::Path::new(&wd))?;
        let (m, land) = data.mission("!ds_lcmission4")?;
        let mut game = Session::lc4(land, &m, &data.parameters()?, &data, 12)?.with_fog()?;
        let initial = game.world().clone();
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        while game.world().tick() < 205 {
            game.advance(host.seal().unwrap()).unwrap();
        }
        let w = game.world();
        assert!(w.last_id > initial.last_id);
        assert!(restore(w).matches_air_roster(&initial));

        // The opening strike uses slot zero. Changing a later bomber or
        // its entry marker does not invalidate any living arrival.
        let mut changed = w.clone();
        let raid = changed.raid.as_mut().unwrap();
        assert_ne!(raid.points[11], raid.points[8]);
        raid.points[11] = raid.points[8];
        assert!(!restore(&changed).matches_air_roster(&initial));
        let mut changed = w.clone();
        let gun = changed.raid.as_mut().unwrap().profiles[1]
            .weapon
            .as_mut()
            .unwrap();
        gun.damage += gun.rounds;
        assert!(!restore(&changed).matches_air_roster(&initial));

        let mut changed = w.clone();
        let hq = w.lc4_hq().unwrap();
        let armor = &mut changed.units.get_mut(&hq).unwrap().combat.armor;
        *armor = (*armor + 1) % 101;
        assert!(!restore(&changed).matches_air_roster(&initial));
        Ok(())
    }

    #[test]
    fn capture_interchange() {
        let mut game = opening(false);
        let land = game.world().land().clone();
        let mut tape = Recorder::start(Vec::new(), &game).unwrap();
        let mut trace = Vec::new();
        let mut mid = Vec::new();
        for tick in (0..800).step_by(5) {
            if game.finished() {
                break;
            }
            let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
            let w = game.world();
            if tick == 205 {
                assert_eq!(w.units().filter(|u| u.in_flight()).count(), 9);
            }
            if [300, 320, 325, 370].contains(&tick) {
                let unit = w.lc4_hacker().unwrap();
                let target = w.lc4_hq().unwrap();
                let cmd = if tick == 320 {
                    assert!(w.lc4_work() > 0);
                    Command::Stop { unit }
                } else {
                    if tick == 325 {
                        assert_eq!(w.lc4_work(), 0);
                    }
                    Command::Attack { unit, target }
                };
                let mut orders = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
                host.submit(orders.issue(cmd).unwrap()).unwrap();
            }
            let turn = host.seal().unwrap();
            let ticks = game.advance(turn.clone()).unwrap();
            tape.record(&turn, &ticks).unwrap();
            trace.extend(ticks);
            let w = game.world();
            if w.tick() == 420 {
                // Reissuing the same attack did not lose work.
                assert_eq!(w.lc4_work(), 95);
                mid = game.save();
                let mut forged = w.clone();
                forged.raid.as_mut().unwrap().work = CAPTURE;
                assert!(World::restore(land.clone(), &forged.snapshot()).is_err());
            }
            if [205, 235, 300, 420, 525, 550, 600].contains(&w.tick()) {
                let bytes = game.save();
                game = Session::restore(land.clone(), &bytes).unwrap();
                assert_eq!(game.save(), bytes);
            }
        }
        let Objective::Lc4(goal) = game.objective() else {
            unreachable!()
        };
        assert_eq!(goal.goals(), [1, 1, 1]);
        assert_eq!(goal.outcome(), Some(true));
        let saved = game.save();
        assert_eq!(
            Session::restore(land.clone(), &saved).unwrap().save(),
            saved
        );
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
                ("capture.txt", log),
                ("capture.rec", recording),
                ("capture-mid.save", mid),
                ("capture.save", saved),
            ] {
                std::fs::File::create_new(std::path::Path::new(&dir).join(name))
                    .unwrap()
                    .write_all(&bytes)
                    .unwrap();
            }
        }
    }
    fn deployed(blocked: bool) -> World {
        let mut game = opening(blocked);
        while game.world().tick() < 300 {
            let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
            game.advance(host.seal().unwrap()).unwrap();
        }
        game.world().clone()
    }

    fn restore(w: &World) -> World {
        let bytes = w.snapshot();
        let copy = World::restore(w.land().clone(), &bytes).unwrap();
        assert_eq!(copy.snapshot(), bytes);
        copy
    }

    fn kill_hacker(w: &mut World) {
        let at = w.unit(w.lc4_hacker().unwrap()).unwrap().pos;
        w.lc4_kill(LC, at, 0);
        assert_eq!(w.lc4_hacker(), None);
    }

    #[test]
    fn only_the_six_relief_guns_can_engage_bombers() {
        let mut w = deployed(false);
        w.tick = 11297;
        w.lc4_wave(true, w.lc4_point(5).unwrap(), 3);
        let w = restore(&w);
        let bomber = w.units().find(|u| w.lc4_arrival(u) == Some(1)).unwrap();
        let escorts = w
            .units()
            .filter(|u| u.air.weapon == AirWeapon::Shared)
            .collect::<Vec<_>>();
        assert_eq!(escorts.len(), 6);
        assert!(bomber.in_flight());
        for u in escorts {
            assert!(matches!(w.lc4_arrival(u), Some(5 | 6)));
            assert!(u.can_attack(bomber));
            let mut forged = w.clone();
            forged.units.get_mut(&u.id).unwrap().air.weapon = AirWeapon::None;
            assert!(World::restore(w.land().clone(), &forged.snapshot()).is_err());
        }
        let mut forged = w.clone();
        forged.units.get_mut(&bomber.id).unwrap().air.weapon = AirWeapon::Shared;
        assert!(World::restore(w.land().clone(), &forged.snapshot()).is_err());
    }

    #[test]
    fn replacement_reserves_one_delivery_and_retries_the_perimeter() {
        let mut w = deployed(true);
        let lz = w.lc4_lz().unwrap();
        let buy = Command::Produce { unit: lz };
        assert_eq!(w.issue(LC, buy), Err(Error::Busy));
        assert_eq!(w.issue(UCS, buy), Err(Error::WrongOwner));
        kill_hacker(&mut w);
        assert!(w.lc4_can_replace());
        w.issue(LC, buy).unwrap();
        assert_eq!(w.issue(LC, buy), Err(Error::Busy));
        assert_eq!(w.credits(LC), 1200);
        assert_eq!(w.lc4_requisition(), Some(600));
        let mut cancelled = w.clone();
        cancelled.lc4_kill(LC, w.lc4_point(10).unwrap(), 0);
        assert_eq!(restore(&cancelled).lc4_requisition(), None);
        for _ in 0..599 {
            w.step().unwrap();
        }
        let mut w = restore(&w);
        assert_eq!(w.lc4_requisition(), Some(1));
        let mut forged = w.clone();
        forged.credits[1] += LC4_COST;
        assert!(World::restore(w.land().clone(), &forged.snapshot()).is_err());
        w.step().unwrap();
        assert_eq!(w.lc4_requisition(), Some(0));
        let mut w = restore(&w);
        let exit = Pos { x: 10, y: 26 };
        w.lc4_kill(LC, exit, 0);
        w.step().unwrap();
        let mut w = restore(&w);
        assert_eq!(w.lc4_requisition(), None);
        let hacker = w.unit(w.lc4_hacker().unwrap()).unwrap();
        assert_eq!(w.lc4_arrival(hacker), Some(7));
        assert_eq!(hacker.pos, exit);
        assert_eq!(w.credits(LC), 1200);
        kill_hacker(&mut w);
        w.issue(LC, buy).unwrap();
        for _ in 0..600 {
            w.step().unwrap();
        }
        kill_hacker(&mut w);
        assert_eq!(w.issue(LC, buy), Err(Error::InsufficientCredits));
        assert_eq!(restore(&w).credits(LC), 400);
    }

    #[test]
    fn timed_waves_keep_their_profiles_across_replacements_and_alliance() {
        let mut w = deployed(false);
        let original = w.lc4_hacker().unwrap();
        let hq = w.lc4_hq().unwrap();
        w.issue(
            LC,
            Command::Attack {
                unit: original,
                target: hq,
            },
        )
        .unwrap();
        for _ in 0..20 {
            w.step().unwrap();
        }
        assert!(w.lc4_work() > 0);
        kill_hacker(&mut w);
        let mut w = restore(&w);
        assert_eq!(w.lc4_work(), 0);
        w.tick = 7297;
        w.lc4_wave(false, w.lc4_point(1).unwrap(), 3);
        let mut w = restore(&w);
        assert!(w.lc4_waves_fit(7000));
        assert!(!w.lc4_waves_fit(6999));
        let mut forged = w.clone();
        *forged
            .raid
            .as_mut()
            .unwrap()
            .waves
            .first_entry()
            .unwrap()
            .get_mut() = 4;
        assert!(World::restore(w.land().clone(), &forged.snapshot()).is_err());
        w.issue(
            LC,
            Command::Produce {
                unit: w.lc4_lz().unwrap(),
            },
        )
        .unwrap();
        for _ in 0..600 {
            w.step().unwrap();
        }
        let replacement = w.lc4_hacker().unwrap();
        w.tick = 11297;
        w.lc4_wave(true, w.lc4_point(5).unwrap(), 3);
        let mut w = restore(&w);
        w.issue(
            LC,
            Command::Attack {
                unit: replacement,
                target: hq,
            },
        )
        .unwrap();
        for _ in 0..240 {
            w.step().unwrap();
        }
        assert!(w.lc4_captured());
        w.lc4_alliance();
        let w = restore(&w);
        assert_eq!(w.lc4_hacker(), Some(replacement));
        assert!(w.matches_air_roster(opening(false).world()));
        let arrivals: Vec<_> = w
            .units()
            .filter(|u| u.id > original)
            .map(|u| w.lc4_arrival(u).unwrap())
            .collect();
        assert_eq!(arrivals, [2, 3, 4, 7, 1, 1, 1, 0, 0, 0, 0, 0, 0]);
    }
}
