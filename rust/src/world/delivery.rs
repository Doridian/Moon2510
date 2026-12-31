//! Local supply on public placements. Owners route couriers to an open
//! tile near a depot or defense. The service clock runs before firing.
use super::*;

#[derive(Clone, Copy, Default, Debug, PartialEq, Eq)]
struct Hold {
    stock: u16,
    work: Option<(UnitId, u8)>,
}

#[derive(Clone, Default, Debug, PartialEq, Eq)]
pub(super) struct Deliveries {
    cargo: BTreeMap<UnitId, Hold>,
    // Cumulative rounds per barrel. A reload cannot erase a shot that
    // still has a rocket in flight or a live mechanical cooldown.
    delivered: BTreeMap<UnitId, (u64, u64)>,
}

impl Unit {
    fn main_barrels(&self) -> u16 {
        let n = match self.grid_kind() {
            Some(GridKind::EdHeavy) => 1,
            Some(kind) => kind.guns(),
            None => self.lc_guns().max(self.linked_guns()),
        };
        u16::from(n)
    }

    pub fn can_receive_ammo(&self, stock: u16) -> bool {
        self.delivery(stock).is_some()
    }

    fn delivery(&self, stock: u16) -> Option<(u8, u8, u16)> {
        let belt = self.belt?;
        let guns = self.main_barrels();
        // A linked group fires together. Never split a two-round
        // volley or fill some of the barrels ahead of the others.
        let cost = self.placed_ammo_cost()?;
        let room = u16::from(belt.capacity - belt.remaining).min(stock / guns);
        let main = room / cost * cost;
        let spare = stock - main * guns;
        let flank = self
            .flank_ammo()
            .map_or(0, |(left, total)| (total - left).min(spare / 2));
        let used = main * guns + flank * 2;
        (used != 0).then_some((main as u8, flank as u8, used))
    }
}

impl World {
    pub const COURIER_ROOM: u16 = 500;
    pub const COURIER_LOAD_TICKS: u8 = 40;
    pub const COURIER_DELIVERY_TICKS: u8 = 30;

    pub fn courier_load(&self, id: UnitId) -> Option<u16> {
        let table = self.placed_products.as_ref()?;
        table
            .couriers
            .contains_key(&id)
            .then(|| table.deliveries.cargo.get(&id).map_or(0, |c| c.stock))
    }

    pub fn courier_service(&self, id: UnitId) -> Option<(UnitId, u8, u8)> {
        let (target, elapsed) = self
            .placed_products
            .as_ref()?
            .deliveries
            .cargo
            .get(&id)?
            .work?;
        Some((target, elapsed, service_time(self.unit(target)?)))
    }

    pub(super) fn delivered_rounds(&self, id: UnitId) -> (u64, u64) {
        self.placed_products
            .as_ref()
            .and_then(|t| t.deliveries.delivered.get(&id))
            .copied()
            .unwrap_or_default()
    }

    pub(super) fn primary_shots(&self, unit: &Unit) -> Option<u64> {
        let rounds = unit
            .belt?
            .spent()
            .saturating_add(self.delivered_rounds(unit.id).0);
        rounds.checked_div(u64::from(unit.placed_ammo_cost()?))
    }

    // Like a blocked vehicle exit, a dry gun can be temporary. A loaded
    // craft can still deliver after the last depot has been destroyed.
    pub(super) fn can_resupply(&self, tower: &Unit) -> bool {
        let Some(table) = &self.placed_products else {
            return false;
        };
        let owner = tower.player;
        let mut craft = false;
        for id in table.couriers.keys() {
            let Some(unit) = self.unit(*id) else {
                continue;
            };
            if unit.player != owner || unit.electronics_permanent() {
                continue;
            }
            if self
                .courier_load(*id)
                .is_some_and(|stock| tower.can_receive_ammo(stock))
            {
                return true;
            }
            craft = true;
        }
        let depot = self.units().any(|site| {
            site.player == owner
                && site.is_supply_center()
                && !site.electronics_permanent()
                && if site.lc_kind().is_some() {
                    self.can_power_lc_tower(site)
                } else {
                    self.potential_grid_power(Some(site.id)).contains(&site.id)
                }
        });
        depot
            && (craft
                || table.orders.iter().any(|(&id, o)| {
                    o.owner == owner
                        && o.courier.is_some_and(|design| {
                            self.unit(id).is_some_and(|u| {
                                !u.electronics_permanent() && self.can_power_factory(u)
                            }) && self.factory_exit_possible(id, None)
                                && (self.courier_queued(id)
                                    || self.potential_spare_id()
                                        && self.potential_credits(owner)
                                            >= u64::from(design.product.price))
                        })
                }))
    }

    // Movement can finish on this tick, clearing both the order and
    // travel counter. Preserve the position before resolving it.
    pub(super) fn move_and_supply(&mut self) {
        if self
            .placed_products
            .as_ref()
            .is_none_or(|p| p.couriers.is_empty())
        {
            self.move_and_repair();
            return;
        }
        let waiting: BTreeMap<_, _> = self
            .units()
            .filter(|u| u.belt.is_some() && u.building().is_none() && u.travel_progress == 0)
            .map(|u| (u.id, u.pos))
            .collect();
        self.move_and_repair();
        self.service_defenses(&waiting);
    }

    fn service_target(
        &self,
        aircraft: &Unit,
        stock: u16,
        waiting: &BTreeMap<UnitId, Pos>,
    ) -> Option<UnitId> {
        if aircraft.flight_phase() != Some(FlightPhase::Grounded)
            || aircraft.order() != Order::Idle
            || aircraft.electronics_offline()
        {
            return None;
        }
        self.service_at(aircraft.player, aircraft.pos, stock, Some(waiting))
    }

    fn service_at(
        &self,
        owner: Player,
        pos: Pos,
        stock: u16,
        waiting: Option<&BTreeMap<UnitId, Pos>>,
    ) -> Option<UnitId> {
        self.units()
            .filter(|u| u.player == owner && (u.belt.is_some() || u.is_supply_center()))
            .filter_map(|site| {
                if site.building().is_none()
                    && (site.travel_progress != 0
                        || waiting.is_some_and(|before| before.get(&site.id) != Some(&site.pos)))
                {
                    return None;
                }
                let distance = site.tiles().map(|tile| tile.distance(pos)).min()?;
                if distance > 2 {
                    return None;
                }
                let depot = site.is_supply_center();
                if depot {
                    if stock == Self::COURIER_ROOM || !self.powered(site.id) {
                        return None;
                    }
                } else {
                    site.delivery(stock)?;
                }
                Some((depot, distance, site.id))
            })
            .min()
            .map(|(_, _, id)| id)
    }

    /// Which friendly unit would receive service at a courier's destination?
    /// A bot uses this to avoid assigning a second courier to the same gun.
    pub(crate) fn planned_service(&self, courier: UnitId, at: Pos) -> Option<UnitId> {
        self.service_at(
            self.unit(courier)?.player,
            at,
            self.courier_load(courier)?,
            None,
        )
    }

    /// Resolve the client's supply shortcut to a normal move. Prefer
    /// the shortest trip, then the tile nearest the intended recipient.
    /// A later turn can change reservations, power or service priority.
    pub fn supply_landing(&self, player: Player, courier: UnitId, target: UnitId) -> Option<Pos> {
        let craft = self.unit(courier)?;
        let site = self.unit(target)?;
        if craft.player != player || site.player != player {
            return None;
        }
        let stock = self.courier_load(courier)?;
        if !site.is_supply_center() && !site.can_receive_ammo(stock) {
            return None;
        }
        let blocked: BTreeSet<_> = self
            .units()
            .filter(|u| u.layer == Layer::Surface && u.id != courier)
            .flat_map(|u| self.known_reservations(player, u))
            .collect();
        let mut candidates = BTreeSet::new();
        for tile in site.tiles() {
            for y in tile.y.saturating_sub(2)..=tile.y.saturating_add(2) {
                for x in tile.x.saturating_sub(2)..=tile.x.saturating_add(2) {
                    let at = Pos { x, y };
                    if self.standable(at) && self.visible(player, at) && !blocked.contains(&at) {
                        candidates.insert((
                            craft.pos.distance(at),
                            site.closest_tile(at).distance(at),
                            y,
                            x,
                        ));
                    }
                }
            }
        }
        candidates.into_iter().find_map(|(_, _, y, x)| {
            let at = Pos { x, y };
            (self.service_at(player, at, stock, None) == Some(target)).then_some(at)
        })
    }

    fn service_defenses(&mut self, waiting: &BTreeMap<UnitId, Pos>) {
        let Some(table) = &self.placed_products else {
            return;
        };
        if table.couriers.is_empty() {
            return;
        }
        // Recheck the deficit after each handoff in ID order. Two
        // couriers cannot both pay for the same missing rounds.
        let craft: Vec<_> = table
            .couriers
            .keys()
            .map(|&id| {
                (
                    id,
                    table.deliveries.cargo.get(&id).copied().unwrap_or_default(),
                )
            })
            .collect();
        for (id, mut hold) in craft {
            let target = self.service_target(&self.units[&id], hold.stock, waiting);
            let book = &mut self
                .placed_products
                .as_mut()
                .expect("public courier fleet")
                .deliveries;
            if let Some(target) = target {
                let elapsed = hold
                    .work
                    .filter(|&(old, _)| old == target)
                    .map_or(1, |(_, n)| n + 1);
                let site = self
                    .units
                    .get_mut(&target)
                    .expect("service target in this tick");
                if elapsed < service_time(site) {
                    hold.work = Some((target, elapsed));
                } else {
                    hold.work = None;
                    if site.is_supply_center() {
                        hold.stock = Self::COURIER_ROOM;
                    } else if let Some((main, flank, cost)) = site.delivery(hold.stock) {
                        let totals = book.delivered.entry(target).or_default();
                        totals.0 += u64::from(main);
                        totals.1 += u64::from(flank);
                        site.belt.as_mut().expect("eligible defense").remaining += main;
                        site.flank_rounds += flank;
                        hold.stock -= cost;
                    }
                }
            } else {
                hold.work = None;
            }
            if hold == Hold::default() {
                book.cargo.remove(&id);
            } else {
                book.cargo.insert(id, hold);
            }
        }
    }
}

fn service_time(site: &Unit) -> u8 {
    if site.is_supply_center() {
        World::COURIER_LOAD_TICKS
    } else {
        World::COURIER_DELIVERY_TICKS
    }
}

impl Deliveries {
    pub(super) fn remove(&mut self, id: UnitId) {
        self.cargo.remove(&id);
        self.delivered.remove(&id);
        self.cargo.retain(|_, hold| {
            if hold.work.is_some_and(|(target, _)| target == id) {
                hold.work = None;
            }
            *hold != Hold::default()
        });
    }

    pub(super) fn write(&self, bytes: &mut Vec<u8>) {
        bytes.extend((self.cargo.len() as u32).to_le_bytes());
        for (&id, hold) in &self.cargo {
            bytes.extend(id.get().to_le_bytes());
            bytes.extend(hold.stock.to_le_bytes());
            if let Some((target, ticks)) = hold.work {
                bytes.push(ticks);
                bytes.extend(target.get().to_le_bytes());
            } else {
                bytes.push(0);
            }
        }
        bytes.extend((self.delivered.len() as u32).to_le_bytes());
        for (&id, &(main, flank)) in &self.delivered {
            bytes.extend(id.get().to_le_bytes());
            bytes.extend(main.to_le_bytes());
            bytes.extend(flank.to_le_bytes());
        }
    }

    pub(super) fn read(input: &mut snapshot::Reader<'_>, world: &World) -> Result<Self, Error> {
        let mut book = Self::default();
        for history in [false, true] {
            let count = u32::from_le_bytes(input.take()?) as usize;
            if count > world.units.len() {
                return Err(Error::InvalidSnapshot);
            }
            let mut last = None;
            for _ in 0..count {
                let id = input.id()?;
                if last >= Some(id) || world.unit(id).is_none() {
                    return Err(Error::InvalidSnapshot);
                }
                last = Some(id);
                if history {
                    let main = u64::from_le_bytes(input.take()?);
                    let flank = u64::from_le_bytes(input.take()?);
                    book.delivered.insert(id, (main, flank));
                } else {
                    let stock = u16::from_le_bytes(input.take()?);
                    let [ticks] = input.take()?;
                    let work = if ticks == 0 {
                        None
                    } else {
                        Some((input.id()?, ticks))
                    };
                    book.cargo.insert(id, Hold { stock, work });
                }
            }
        }
        Ok(book)
    }
}

impl Deliveries {
    pub(super) fn validate(&self, world: &World, table: &PlacedProducts) -> Result<(), Error> {
        if self.cargo.is_empty() && self.delivered.is_empty() {
            return Ok(());
        }
        let mut available = [0u128; 16];
        let mut used = [0u128; 16];
        let mut launches = BTreeMap::new();
        let load = u64::from(World::COURIER_LOAD_TICKS);
        let drop = u64::from(World::COURIER_DELIVERY_TICKS);
        for &(source, _) in table.couriers.values() {
            *launches.entry(source).or_insert(0u32) += 1;
        }
        // A lost courier could have supplied a surviving tower before
        // it died. Its last possible service tick precedes this save
        // or coincides with combat on this tick.
        for (id, orders) in &table.orders {
            if let Some(design) = orders.courier {
                let lost = orders
                    .courier_launched
                    .saturating_sub(launches.get(id).copied().unwrap_or_default());
                let age = world.tick.saturating_sub(u64::from(design.product.ticks));
                available[usize::from(orders.owner.0)] +=
                    u128::from(lost) * u128::from(age / (load + drop)) * u128::from(design.room);
            }
        }
        for (&id, &(_, birth)) in &table.couriers {
            let u = world.unit(id).ok_or(Error::InvalidSnapshot)?;
            let age = world
                .tick
                .checked_sub(birth)
                .ok_or(Error::InvalidSnapshot)?;
            let slot = usize::from(u.player.0);
            let mut occupied = 0;
            if let Some(hold) = self.cargo.get(&id) {
                if *hold == Hold::default() || hold.stock > World::COURIER_ROOM {
                    return Err(Error::InvalidSnapshot);
                }
                if let Some((target, ticks)) = hold.work {
                    let site = world.unit(target).ok_or(Error::InvalidSnapshot)?;
                    if ticks == 0
                        || ticks >= service_time(site)
                        || u.player != site.player
                        || u.flight_phase() != Some(FlightPhase::Grounded)
                        || !site.tiles().any(|p| p.distance(u.pos) <= 2)
                        || if site.is_supply_center() {
                            hold.stock == World::COURIER_ROOM
                        } else {
                            site.belt.is_none() || hold.stock == 0 || site.travel_progress != 0
                        }
                    {
                        return Err(Error::InvalidSnapshot);
                    }
                    occupied += u64::from(ticks);
                }
                if hold.stock != 0 {
                    occupied += load;
                    if hold.stock != World::COURIER_ROOM {
                        occupied += drop;
                    }
                }
            }
            if occupied > age {
                return Err(Error::InvalidSnapshot);
            }
            available[slot] +=
                u128::from((age - occupied) / (load + drop)) * u128::from(World::COURIER_ROOM);
            if let Some(hold) = self.cargo.get(&id)
                && (1..World::COURIER_ROOM).contains(&hold.stock)
            {
                available[slot] += u128::from(World::COURIER_ROOM - hold.stock);
            }
        }
        if self.cargo.keys().any(|id| !table.couriers.contains_key(id)) {
            return Err(Error::InvalidSnapshot);
        }
        for (&id, &(main, flank)) in &self.delivered {
            let u = world.unit(id).ok_or(Error::InvalidSnapshot)?;
            let cost = u64::from(u.placed_ammo_cost().ok_or(Error::InvalidSnapshot)?);
            if cost == 0
                || !main.is_multiple_of(cost)
                || (main, flank) == (0, 0)
                || flank != 0 && u.flank_ammo().is_none()
                || main / cost > world.tick
                || flank > world.tick
            {
                return Err(Error::InvalidSnapshot);
            }
            let slot = usize::from(u.player.0);
            used[slot] += u128::from(main) * u128::from(u.main_barrels()) + u128::from(flank) * 2;
            if used[slot] > available[slot] {
                return Err(Error::InvalidSnapshot);
            }
        }
        Ok(())
    }
}

#[cfg(test)]
impl Deliveries {
    pub(super) fn alter_hold(&mut self, plane: UnitId, stock: u16, work: Option<(UnitId, u8)>) {
        self.cargo.insert(plane, Hold { stock, work });
    }

    pub(super) fn alter_refill(&mut self, gun: UnitId, main: u64, flank: u64) {
        self.delivered.insert(gun, (main, flank));
    }
}
