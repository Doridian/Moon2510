//! Vehicle queues from src/buildingorder.cpp and Building::make_units in
//! src/buildingticks.cpp. Charge once on acceptance. Blocked exits retry
//! on subsequent powered ticks without another payment.
use super::{Building, Error, Player, Pos, Role, Unit, UnitId, World, path::DIRECTIONS, supply};

pub(super) const STARTING_CREDITS: u32 = 500;
pub(super) const QUEUE_LIMIT: u8 = 5;
pub(super) const PRICE: u32 = 100;
pub(super) const BUILD_TICKS: u16 = 20;

// Tutorial production has two products. Keep payments distinct from
// launches because a destroyed producer cancels its outstanding queue.
#[derive(Clone, Copy, Debug, Default)]
pub(super) struct Ledger {
    pub(super) paid: u32,
    pub(super) launched: u32,
}

// Every entry makes the same vehicle. Only the head needs a countdown.
#[derive(Clone, Debug, Default)]
pub(super) struct Production {
    pub(super) queued: u8,
    pub(super) remaining: u16,
    pub(super) rally: Option<Pos>,
    pub(super) repeat: bool,
}

// Use the same perimeter for launch and both checks for a stalemate.
// Preserve the original direction preference within each row-major cell.
pub(super) fn exits(shape: super::Footprint, at: Pos) -> impl Iterator<Item = Pos> {
    shape.tiles(at).flat_map(move |origin| {
        DIRECTIONS.into_iter().filter_map(move |(dx, dy)| {
            let p = Pos {
                x: origin.x.checked_add_signed(dx)?,
                y: origin.y.checked_add_signed(dy)?,
            };
            (!shape.contains(at, p)).then_some(p)
        })
    })
}

impl Unit {
    /// (Total vehicles queued, ticks left on the first). A nonempty queue
    /// at zero is waiting for a free exit.
    pub fn production(&self) -> Option<(u8, u16)> {
        match &self.role {
            Role::Producer(_, q, _) => Some((q.queued, q.remaining)),
            Role::Lc(site, state) if site.kind == 33 => {
                Some((state.queue.queued, state.queue.remaining))
            }
            _ => None,
        }
    }
}

impl World {
    /// A skirmish producer supports queue refunds and rally points even
    /// when it lacks power.
    pub fn skirmish_producer(&self, id: UnitId) -> bool {
        (self.generic_skirmish() || self.builder_skirmish())
            && self.unit(id).is_some_and(|u| {
                matches!(
                    u.role,
                    Role::Producer(Building::Factory | Building::Base, ..)
                )
            })
    }

    pub fn can_rally(&self, id: UnitId) -> bool {
        self.skirmish_producer(id)
    }

    /// Automatic production can remain enabled on an empty queue while
    /// waiting for income or power. Only actual purchases reserve an ID.
    pub fn repeat_production(&self, id: UnitId) -> bool {
        self.unit(id)
            .is_some_and(|u| matches!(&u.role, Role::Producer(_, q, _) if q.repeat))
    }

    fn owned_producer(&self, player: Player, id: UnitId) -> Result<&Unit, Error> {
        let site = self.unit(id).ok_or(Error::UnknownUnit)?;
        if site.player != player {
            return Err(Error::WrongOwner);
        }
        if !self.skirmish_producer(id) {
            return Err(Error::WrongUnitType);
        }
        Ok(site)
    }

    pub(super) fn set_repeat_production(
        &mut self,
        player: Player,
        id: UnitId,
        enabled: bool,
    ) -> Result<(), Error> {
        self.owned_producer(player, id)?;
        let (_, q) = self
            .units
            .get_mut(&id)
            .and_then(Unit::producer_mut)
            .ok_or(Error::WrongUnitType)?;
        q.repeat = enabled;
        Ok(())
    }

    pub fn rally_point(&self, id: UnitId) -> Option<Pos> {
        match &self.unit(id)?.role {
            Role::Producer(_, q, _) => q.rally,
            _ => None,
        }
    }

    // Never consult current occupants. Even a hidden building at the target
    // must not change the result, and units may move onto it before launch.
    pub(super) fn valid_rally(&self, site: &Unit, to: Pos) -> bool {
        self.can_rally(site.id) && self.standable(to) && !site.footprint().contains(site.pos, to)
    }

    pub(super) fn set_rally(
        &mut self,
        player: Player,
        id: UnitId,
        to: Option<Pos>,
    ) -> Result<(), Error> {
        let site = self.owned_producer(player, id)?;
        if to.is_some_and(|p| !self.valid_rally(site, p)) {
            return Err(Error::Blocked);
        }
        let (_, q) = self
            .units
            .get_mut(&id)
            .and_then(Unit::producer_mut)
            .ok_or(Error::WrongUnitType)?;
        q.rally = to;
        Ok(())
    }

    pub fn spawn_factory(&mut self, player: Player, at: Pos) -> Result<UnitId, Error> {
        if self.tutorial_ed2()
            || self.tutorial_ed1()
            || self.lc()
            || self.ed_campaign()
            || self.ucs6()
            || self.ucs7()
            || self.ucs8()
            || self.coalition.is_some()
            || self.recipe_for(player).is_some()
        {
            return Err(Error::WrongUnitType);
        }
        self.require_spare_id()?;
        if self.tick != 0 && self.finished() {
            return Err(Error::Finished);
        }
        let id = self.place(
            player,
            at,
            Role::Producer(
                Building::Factory,
                Production::default(),
                super::Footprint::SINGLE,
            ),
        )?;
        self.refresh_vision();
        Ok(id)
    }

    pub(crate) fn produced_at_least(&self, kind: Building, count: u32) -> bool {
        matches!(kind, Building::Base | Building::Factory)
            && self.accounts[1].production[usize::from(kind == Building::Base)].launched >= count
    }

    pub fn credits(&self, player: Player) -> u32 {
        self.credits
            .get(usize::from(player.0))
            .copied()
            .unwrap_or(0)
    }

    // Skirmish units can vacate the door. Buildings cannot. A bot may
    // only use visible blockers while the referee checks the whole map.
    pub(crate) fn factory_exit_possible(&self, id: UnitId, viewer: Option<Player>) -> bool {
        let Some(site) = self.unit(id).filter(|u| u.production().is_some()) else {
            return false;
        };
        exits(site.footprint(), site.pos).any(|p| {
            self.standable(p)
                && !self.units().any(|u| {
                    u.layer == site.layer
                        && (u.building().is_some() && u.occupies(p)
                            || u.construction_tiles().any(|tile| tile == p))
                        && viewer.is_none_or(|player| self.visible_unit(player, u))
                })
        })
    }

    // A draw is final. Count cash a living teammate could send and
    // prepaid orders they could cancel, even behind a blocked exit.
    // Only the actual commands can turn that potential into a purchase.
    pub(super) fn potential_credits(&self, player: Player) -> u64 {
        let side = self.team_mask(player);
        let mut counted = 0u16;
        let mut available = 0;
        for u in self.units() {
            let bit = 1u16 << u.player.0;
            if side & bit == 0 {
                continue;
            }
            if counted & bit == 0 {
                counted |= bit;
                available += u64::from(self.credits(u.player));
            }
            if let Some(refund) = self.construction_refund(u.id) {
                available += u64::from(refund);
            }
            if let Some((queued, _)) = u.production()
                && queued > 0
                && self.skirmish_producer(u.id)
            {
                available += u64::from(queued) * u64::from(self.vehicle_cost(u.id));
            }
        }
        available
    }

    // Unit IDs are global. A cancellation returns one reservation even
    // if the refund itself cannot be transferred across teams.
    pub(super) fn potential_spare_id(&self) -> bool {
        self.require_spare_id().is_ok()
            || self.units().any(|u| {
                u.production().is_some_and(|(queued, _)| queued > 0) && self.skirmish_producer(u.id)
            })
    }

    // Building::change_production_queue removes the last match. A skirmish
    // queue has a single product, prepaid in full on acceptance. Cancelling
    // its tail never resets the active timer unless that was the last item.
    pub(super) fn cancel_production(&mut self, player: Player, id: UnitId) -> Result<(), Error> {
        self.owned_producer(player, id)?;
        let slot = usize::from(player.0);
        let refund = self.vehicle_cost(id);
        let tracked = self.has_account(player);
        let (kind, q) = self
            .units
            .get_mut(&id)
            .and_then(Unit::producer_mut)
            .ok_or(Error::WrongUnitType)?;
        let queued = q.queued.checked_sub(1).ok_or(Error::QueueEmpty)?;
        let balance = self.credits[slot]
            .checked_add(refund)
            .ok_or(Error::InvalidSnapshot)?;
        if tracked {
            let ledger = &mut self.accounts[slot].production[usize::from(kind == Building::Base)];
            ledger.paid = ledger
                .paid
                .checked_sub(1)
                .filter(|paid| *paid >= ledger.launched)
                .ok_or(Error::InvalidSnapshot)?;
        }
        q.queued = queued;
        if queued == 0 {
            q.remaining = 0;
            q.repeat = false;
        }
        self.credits[slot] = balance;
        Ok(())
    }

    pub(super) fn queue_vehicle(&mut self, player: Player, id: UnitId) -> Result<(), Error> {
        if self.tutorial_ed3() {
            return Err(Error::WrongUnitType);
        }
        self.enqueue(player, id, false)
    }

    pub(super) fn queue_courier(&mut self, player: Player, id: UnitId) -> Result<(), Error> {
        if self.courier_profile().is_none() {
            return Err(Error::WrongUnitType);
        }
        if player != Player(1) {
            return Err(Error::WrongOwner);
        }
        self.enqueue(player, id, true)
    }

    fn enqueue(&mut self, player: Player, id: UnitId, courier: bool) -> Result<(), Error> {
        self.require_spare_id()?;
        self.reserve_ucs6_space(1)?;
        let (price, ticks) = if courier {
            (supply::COURIER_PRICE, supply::COURIER_TICKS)
        } else {
            (self.vehicle_cost(id), self.vehicle_ticks(id))
        };
        let making_courier = self.courier_queued(id);
        let powered = self.powered(id);
        let tracked = self.has_account(player);
        let unit = self.units.get_mut(&id).ok_or(Error::UnknownUnit)?;
        if unit.player != player {
            return Err(Error::WrongOwner);
        }
        let Some((kind, q)) = unit.producer_mut() else {
            return Err(Error::WrongUnitType);
        };
        if courier && kind != Building::Base {
            return Err(Error::WrongUnitType);
        }
        if !powered {
            return Err(Error::NoPower);
        }
        // A helicopter occupies the base's entire queue until launch.
        if making_courier || courier && q.queued != 0 || q.queued >= QUEUE_LIMIT {
            return Err(Error::QueueFull);
        }
        let credits = &mut self.credits[usize::from(player.0)];
        *credits = credits
            .checked_sub(price)
            .ok_or(Error::InsufficientCredits)?;
        if q.queued == 0 {
            q.remaining = ticks;
        }
        q.queued += 1;
        if courier {
            self.record_courier_order(id);
        } else if kind == Building::Harbor {
            self.fleet.as_mut().expect("UCS7 harbor").orders.paid += 1;
        } else if tracked {
            self.accounts[usize::from(player.0)].production[usize::from(kind == Building::Base)]
                .paid += 1;
        }
        Ok(())
    }

    pub(super) fn tick_factories(&mut self) {
        if self.generic_skirmish() || self.builder_skirmish() {
            // Same ID order as exit selection. Manual orders have already
            // settled. An unsuccessful purchase is retried on the next tick.
            let idle: Vec<_> = self
                .units()
                .filter_map(|u| match &u.role {
                    Role::Producer(_, q, _) if q.repeat && q.queued == 0 => Some((u.player, u.id)),
                    _ => None,
                })
                .collect();
            for (player, id) in idle {
                let _ = self.queue_vehicle(player, id);
            }
        }
        let mut ready = Vec::new();
        let unpowered: Vec<_> = self
            .units()
            .filter(|u| {
                u.production().is_some_and(|(queued, _)| queued != 0) && !self.powered(u.id)
            })
            .map(Unit::id)
            .collect();
        for unit in self.units.values_mut() {
            if unpowered.contains(&unit.id) {
                continue;
            }
            let origin = unit.pos;
            let id = unit.id;
            if let Some((kind, q)) = unit.producer_mut()
                && q.queued > 0
            {
                q.remaining = q.remaining.saturating_sub(1);
                if q.remaining == 0 {
                    ready.push((id, unit.player, origin, kind));
                }
            }
        }
        // A vehicle occupies its exit immediately, giving the lower producer ID
        // first choice. A blocked door retains the paid vehicle for next tick.
        for (id, player, at, kind) in ready {
            let carrier = kind == Building::Base;
            let bomber = self.ucs7() && carrier;
            let courier = self.courier_queued(id);
            let footprint = self.units[&id].footprint();
            for exit in exits(footprint, at) {
                // This queue entry already reserved capacity for one ID.
                let launch = if kind == Building::Harbor {
                    self.launch_ucs7_boat(exit)
                } else {
                    self.place_vehicle(player, exit, carrier && !bomber && !courier)
                };
                if let Ok(vehicle) = launch {
                    if bomber || courier {
                        self.units.get_mut(&vehicle).expect("new aircraft").flight =
                            Some(super::Flight::new(courier));
                    }
                    let ticks = self.vehicle_ticks(id);
                    if courier {
                        let profile = self.courier_profile().expect("queued supply helicopter");
                        self.apply_production_profile(vehicle, profile);
                    } else if let Some(product) = self.production_plan(id) {
                        self.apply_production_profile(vehicle, product.combat);
                    }
                    // One primary shares rounds and cooldown. Only default
                    // ED tanks carry an independent launcher.
                    if kind == Building::Harbor {
                        self.units.get_mut(&vehicle).expect("new ship").air.weapon =
                            super::AirWeapon::Shared;
                    } else if !carrier {
                        if self.factory_design.is_some() || self.ucs3() || self.lc1() || self.lc2()
                        {
                            let gun = self.production_gun();
                            self.units
                                .get_mut(&vehicle)
                                .expect("new factory vehicle")
                                .air
                                .weapon = gun;
                        } else if self.ed7() {
                            self.ed7_equip(vehicle);
                        } else if self.ed8() {
                            self.ed8_equip(vehicle);
                        } else if self.ed10() {
                            self.ed10_equip(vehicle);
                        }
                    }
                    if courier {
                        self.record_courier_launch(id, vehicle);
                    } else if kind == Building::Harbor {
                        self.fleet.as_mut().expect("UCS7 harbor").orders.launched += 1;
                    } else if self.has_account(player) {
                        self.accounts[usize::from(player.0)].production[usize::from(carrier)]
                            .launched += 1;
                    }

                    let (_, q) = self
                        .units
                        .get_mut(&id)
                        .and_then(Unit::producer_mut)
                        .expect("producer present throughout production");
                    q.queued -= 1;
                    if q.queued != 0 {
                        q.remaining = ticks;
                    }
                    // Building::send_away samples the current exit target only
                    // after a successful launch. Ordinary movement starts next tick.
                    if let Some(to) = q.rally.filter(|&p| p != exit)
                        && let Role::Vehicle { order, .. } =
                            &mut self.units.get_mut(&vehicle).expect("just launched").role
                    {
                        *order = super::Order::Move(to);
                    }
                    break;
                }
            }
        }
        // Apply storage transfers exactly once after the last consumer.
        // Power queries for mines, towers, queues and UI are read-only.
        if self.scenario == super::Scenario::Lc {
            self.tick_lc_storage();
        }
    }
}
