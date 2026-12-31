//! Vehicle queues from src/buildingorder.cpp and Building::make_units in
//! src/buildingticks.cpp. Charge once on acceptance. Blocked exits retry
//! on subsequent powered ticks without another payment.
use super::{
    Building, Error, Player, Pos, Role, Scenario, Split, Unit, UnitId, World, path::DIRECTIONS,
};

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

impl Ledger {
    fn paid_after_refund(self) -> Result<u32, Error> {
        self.paid
            .checked_sub(1)
            .filter(|paid| *paid >= self.launched)
            .ok_or(Error::InvalidSnapshot)
    }
}

impl Split {
    // A paid head, including one blocked at the door, locks the choice.
    // Purchases, refunds and launches thus all see the same product.
    fn tracks_order(&self, kind: Building, player: Player) -> bool {
        kind == Building::Factory && self.uses_alternate(1 << player.0)
    }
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

    /// An airfield cannot arm its owner. A courier in an LC factory can
    /// be refunded before ordering a combat vehicle at the same site.
    pub(super) fn combat_production(&self, producer: &Unit) -> Option<(u8, u16)> {
        let queue = producer.production()?;
        if self.is_airfield(producer.id) {
            return None;
        }
        Some(if self.courier_queued(producer.id) {
            (0, 0)
        } else {
            queue
        })
    }

    /// A pause holds automatic purchases, work and launches across all of
    /// this player's producers. Paid orders and queue controls stay available.
    pub fn production_paused(&self, player: Player) -> bool {
        player
            .bit()
            .is_ok_and(|bit| self.production_paused & bit != 0)
    }

    pub(super) fn set_production_paused(
        &mut self,
        player: Player,
        paused: bool,
    ) -> Result<(), Error> {
        let bit = player.bit()?;
        if !self.can_pause_production(player) {
            return Err(if self.participants & bit == 0 {
                Error::InvalidPlayer
            } else {
                Error::WrongUnitType
            });
        }
        if paused {
            self.production_paused |= bit;
        } else {
            self.production_paused &= !bit;
        }
        Ok(())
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

    pub(super) fn set_factory_choice(
        &mut self,
        player: Player,
        id: UnitId,
        alternate: bool,
    ) -> Result<(), Error> {
        let site = self.owned_producer(player, id)?;
        let Role::Producer(Building::Factory, queue, _) = &site.role else {
            return Err(Error::WrongUnitType);
        };
        let busy = site.sell_ticks != 0 || queue.queued != 0 || queue.repeat;
        let split = self
            .split
            .as_mut()
            .filter(|_| self.scenario == Scenario::InstalledBuilders)
            .ok_or(Error::WrongUnitType)?;
        if busy {
            return Err(Error::Busy);
        }
        let bit = player.bit()?;
        if split.uses_alternate(bit) != alternate {
            split.flipped ^= bit;
        }
        Ok(())
    }

    pub(super) fn set_repeat_production(
        &mut self,
        player: Player,
        id: UnitId,
        enabled: bool,
    ) -> Result<(), Error> {
        let producer = self.owned_producer(player, id)?;
        if self.is_airfield(id) {
            return Err(Error::WrongUnitType);
        }
        if enabled && (producer.sell_ticks != 0 || self.courier_queued(id)) {
            return Err(Error::Busy);
        }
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
        self.rally_destination(site, to, None)
    }

    fn rally_destination(&self, site: &Unit, to: Pos, sight: Option<&World>) -> bool {
        // A placed factory has one fixed product. An LC hovercraft can
        // move onto water after leaving the factory's land exit.
        let domain = self
            .placed_product(site.player)
            .map_or(super::Domain::Ground, |p| {
                p.product.combat.travel.domain(site.layer)
            });
        self.can_rally(site.id)
            && !site.footprint().contains(site.pos, to)
            && (sight.is_some_and(|shown| shown.unknown_ground(site.player, to))
                || self.traversable(domain, to))
    }

    pub(super) fn set_rally(
        &mut self,
        player: Player,
        id: UnitId,
        to: Option<Pos>,
        sight: Option<&World>,
    ) -> Result<(), Error> {
        let site = self.owned_producer(player, id)?;
        if to.is_some_and(|p| !self.rally_destination(site, p, sight)) {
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
        self.spawn_placed_factory(player, at, super::Footprint::SINGLE)
    }

    pub(crate) fn spawn_placed_factory(
        &mut self,
        player: Player,
        at: Pos,
        shape: super::Footprint,
    ) -> Result<UnitId, Error> {
        if shape != super::Footprint::SINGLE
            && (self.tick != 0
                || !self.generic_skirmish()
                || self.script_placement
                || self.tunnels_enabled())
        {
            return Err(Error::InvalidProfile);
        }
        if self.tutorial_ed2()
            || self.tutorial_ed1()
            || self.lc()
            || self.ed_campaign()
            || self.ucs6()
            || self.ucs7()
            || self.ucs8()
            || self.coalition.is_some()
            || self.placed_products.is_some()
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
            Role::Producer(Building::Factory, Production::default(), shape),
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

    fn queue_refund(&self, id: UnitId) -> u32 {
        if self.courier_queued(id) {
            self.courier_terms(id).expect("paid courier design").0
        } else {
            self.vehicle_cost(id)
        }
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
                available += u64::from(queued) * u64::from(self.queue_refund(u.id));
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
        let courier = self.courier_queued(id);
        let refund = self.queue_refund(id);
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
            let paid = ledger.paid_after_refund()?;
            if let Some(split) = &mut self.split
                && split.tracks_order(kind, player)
            {
                split.alternate[slot].paid = split.alternate[slot].paid_after_refund()?;
            }
            ledger.paid = paid;
        }
        if let Some(products) = &mut self.placed_products {
            let orders = products.orders.get_mut(&id).ok_or(Error::InvalidSnapshot)?;
            let (paid, launched) = if courier {
                (&mut orders.courier_paid, orders.courier_launched)
            } else {
                (&mut orders.paid, orders.launched)
            };
            *paid = paid
                .checked_sub(1)
                .filter(|&n| n >= launched)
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
        if self.placed_products.is_none() {
            if self.courier_profile().is_none() {
                return Err(Error::WrongUnitType);
            }
            if player != Player(1) {
                return Err(Error::WrongOwner);
            }
        }
        self.enqueue(player, id, true)
    }

    fn enqueue(&mut self, player: Player, id: UnitId, courier: bool) -> Result<(), Error> {
        self.require_spare_id()?;
        self.reserve_ucs6_space(1)?;
        let site = self.unit(id).ok_or(Error::UnknownUnit)?;
        if site.player != player {
            return Err(Error::WrongOwner);
        }
        let (price, ticks) = if courier {
            self.courier_terms(id).ok_or(Error::WrongUnitType)?
        } else if self.is_airfield(id) {
            return Err(Error::WrongUnitType);
        } else {
            (self.vehicle_cost(id), self.vehicle_ticks(id))
        };
        let making_courier = self.courier_queued(id);
        let powered = self.powered(id);
        let tracked = self.has_account(player);
        let unit = self.units.get_mut(&id).ok_or(Error::UnknownUnit)?;
        if unit.sell_ticks != 0 {
            return Err(Error::Busy);
        }
        let Some((kind, q)) = unit.producer_mut() else {
            return Err(Error::WrongUnitType);
        };
        if courier && self.placed_products.is_none() && kind != Building::Base {
            return Err(Error::WrongUnitType);
        }
        if !powered {
            return Err(Error::NoPower);
        }
        // A courier occupies the entire queue. Repeating a ground order
        // would silently switch the product on the tick after launch.
        if courier && q.repeat {
            return Err(Error::Busy);
        }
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
        if let Some(products) = &mut self.placed_products {
            // Every queued order reserves an ID, so the issued ID limit
            // bounds this count even after a long repeat-production run.
            let orders = products.orders.get_mut(&id).expect("placed factory");
            if courier {
                orders.courier_paid += 1;
            } else {
                orders.paid += 1;
            }
        } else if courier {
            self.record_courier_order(id);
        } else if kind == Building::Harbor {
            self.fleet.as_mut().expect("UCS7 harbor").orders.paid += 1;
        } else if tracked {
            let slot = usize::from(player.0);
            self.accounts[slot].production[usize::from(kind == Building::Base)].paid += 1;
            if let Some(split) = &mut self.split
                && split.tracks_order(kind, player)
            {
                split.alternate[slot].paid += 1;
            }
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
                    Role::Producer(_, q, _)
                        if q.repeat && q.queued == 0 && !self.production_paused(u.player) =>
                    {
                        Some((u.player, u.id))
                    }
                    _ => None,
                })
                .collect();
            for (player, id) in idle {
                let _ = self.queue_vehicle(player, id);
            }
        }
        let mut ready = Vec::new();
        let suspended: Vec<_> = self
            .units()
            .filter(|u| {
                u.production().is_some_and(|(queued, _)| queued != 0)
                    && (self.production_paused(u.player) || !self.powered(u.id))
            })
            .map(Unit::id)
            .collect();
        for unit in self.units.values_mut() {
            if suspended.contains(&unit.id) {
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
                    let ticks = self.vehicle_ticks(id);
                    if courier {
                        let (profile, rotor, repair) = match self.placed_courier_design(id) {
                            Some(design) => (design.product.combat, design.rotor, design.repair),
                            None => (
                                self.courier_profile().expect("queued supply helicopter"),
                                true,
                                0,
                            ),
                        };
                        self.apply_production_profile(vehicle, profile);
                        let unit = self.units.get_mut(&vehicle).expect("new courier");
                        unit.flight = Some(super::Flight::new(rotor));
                        unit.self_repair = repair;
                    } else {
                        if bomber {
                            self.units.get_mut(&vehicle).expect("new aircraft").flight =
                                Some(super::Flight::new(false));
                        }
                        if let Some(product) = self.production_plan(id) {
                            self.apply_production_profile(vehicle, product.combat);
                        }
                        // One primary shares rounds and cooldown. Only default
                        // ED tanks carry an independent launcher.
                        if kind == Building::Harbor {
                            self.units.get_mut(&vehicle).expect("new ship").air.weapon =
                                super::AirWeapon::Shared;
                        } else if kind == Building::Factory
                            && let Some(placed) = self.placed_product(player)
                        {
                            let unit = self.units.get_mut(&vehicle).expect("new factory vehicle");
                            unit.self_repair = placed.repair;
                            unit.belt = placed.capacity.map(super::Belt::full);
                            if placed.dual {
                                unit.air.weapon = super::AirWeapon::Shared;
                            }
                        } else if !carrier {
                            if self.factory_design.is_some()
                                || self.ucs3()
                                || self.lc1()
                                || self.lc2()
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
                    }
                    if let Some(products) = &mut self.placed_products {
                        let orders = products.orders.get_mut(&id).expect("placed factory");
                        if courier {
                            orders.courier_launched += 1;
                            self.record_placed_courier(id, vehicle);
                        } else {
                            orders.launched += 1;
                        }
                    } else if courier {
                        self.record_courier_launch(id, vehicle);
                    } else if kind == Building::Harbor {
                        self.fleet.as_mut().expect("UCS7 harbor").orders.launched += 1;
                    } else if self.has_account(player) {
                        let slot = usize::from(player.0);
                        self.accounts[slot].production[usize::from(carrier)].launched += 1;
                        if let Some(split) = &mut self.split
                            && split.tracks_order(kind, player)
                        {
                            split.alternate[slot].launched += 1;
                            split.vehicles.insert(vehicle, player);
                        }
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
        } else if self.generic_skirmish() {
            self.tick_placed_storage();
        }
    }
}

#[cfg(test)]
mod placed_test;

#[cfg(test)]
mod tests {
    use super::*;
    use crate::world::{Command, Land, tests::builder_recipe};

    const RED: Player = Player(0);
    const BLUE: Player = Player(1);
    const PAUSE: Command = Command::PauseProduction { paused: true };
    const RESUME: Command = Command::PauseProduction { paused: false };

    fn pos(x: u16, y: u16) -> Pos {
        Pos { x, y }
    }

    fn queue(w: &World, id: UnitId) -> (u8, u16) {
        w.unit(id).unwrap().production().unwrap()
    }

    #[test]
    fn pause_is_per_player_and_keeps_manual_queue_controls_available() {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        let active = w.spawn_factory(RED, pos(3, 3)).unwrap();
        let idle = w.spawn_factory(RED, pos(7, 3)).unwrap();
        let ally = w.spawn_factory(BLUE, pos(3, 9)).unwrap();
        w.spawn_factory(Player(2), pos(12, 12)).unwrap();
        w.set_teams(&[7, 7, 3]).unwrap();
        let buy = Command::Produce { unit: active };
        let repeat = |unit| Command::RepeatProduction {
            unit,
            enabled: true,
        };
        w.issue(RED, buy).unwrap();
        w.step().unwrap();
        w.issue(RED, PAUSE).unwrap();
        w.issue(RED, PAUSE).unwrap();
        w.issue(RED, repeat(idle)).unwrap();
        w.issue(BLUE, repeat(ally)).unwrap();
        w.issue(RED, buy).unwrap();
        assert_eq!(w.credits(RED), STARTING_CREDITS - 2 * PRICE);
        assert_eq!(queue(&w, active), (2, BUILD_TICKS - 1));
        w.issue(RED, Command::CancelProduction { unit: active })
            .unwrap();
        for _ in 0..BUILD_TICKS {
            w.step().unwrap();
        }
        assert!(w.production_paused(RED));
        assert!(!w.production_paused(BLUE));
        assert_eq!(queue(&w, active), (1, BUILD_TICKS - 1));
        assert_eq!(queue(&w, idle), (0, 0));
        assert!(w.repeat_production(idle));
        assert_eq!(w.credits(RED), STARTING_CREDITS - PRICE);
        assert_eq!(w.unit_at(pos(3, 8)).unwrap().player(), BLUE);
        assert_eq!(w.credits(BLUE), STARTING_CREDITS - PRICE);

        w.issue(BLUE, PAUSE).unwrap();
        let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        assert!(w.production_paused(RED) && w.production_paused(BLUE));
        w.issue(RED, RESUME).unwrap();
        w.step().unwrap();
        assert!(!w.production_paused(RED));
        assert!(w.production_paused(BLUE));
        assert_eq!(queue(&w, ally), (0, 0));
        assert_eq!(queue(&w, idle), (1, BUILD_TICKS - 1));
        assert_eq!(queue(&w, active), (1, BUILD_TICKS - 2));
        assert_eq!(w.credits(RED), STARTING_CREDITS - 2 * PRICE);
        w.issue(RED, PAUSE).unwrap();
        w.issue(RED, Command::CancelProduction { unit: idle })
            .unwrap();
        assert!(!w.repeat_production(idle));
        w.issue(RED, RESUME).unwrap();
        w.step().unwrap();
        assert_eq!(queue(&w, idle), (0, 0));
        assert_eq!(w.credits(RED), STARTING_CREDITS - PRICE);
    }

    #[test]
    fn a_ready_vehicle_waits_for_resume_even_after_the_exit_clears() {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        let unit = w.spawn_factory(RED, pos(0, 0)).unwrap();
        let guard = w.spawn(RED, pos(1, 0)).unwrap();
        w.spawn(RED, pos(0, 1)).unwrap();
        w.spawn(RED, pos(1, 1)).unwrap();
        w.issue(RED, Command::Produce { unit }).unwrap();
        for _ in 0..BUILD_TICKS {
            w.step().unwrap();
        }
        assert_eq!(queue(&w, unit), (1, 0));
        w.issue(RED, PAUSE).unwrap();
        let to = pos(5, 5);
        w.issue(RED, Command::Rally { unit, to: Some(to) }).unwrap();
        w.issue(
            RED,
            Command::Move {
                unit: guard,
                to: pos(2, 0),
            },
        )
        .unwrap();
        w.step().unwrap();
        assert!(w.unit_at(pos(1, 0)).is_none());
        assert_eq!(queue(&w, unit), (1, 0));
        let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        w.issue(RED, RESUME).unwrap();
        w.step().unwrap();
        let vehicle = w.unit_at(pos(1, 0)).unwrap();
        assert_eq!(
            vehicle.command(),
            Some(Command::Move {
                unit: vehicle.id(),
                to
            })
        );
        assert_eq!(queue(&w, unit), (0, 0));
        assert_eq!(w.credits(RED), STARTING_CREDITS - PRICE);
    }

    #[test]
    fn pausing_before_construction_holds_carriers_but_not_building_or_ore_sales() {
        let land = Land::flat(16, 16).unwrap().with_deposit(6, 3, 100);
        let mut w = World::new(land, 12);
        let builder = w.spawn(RED, pos(4, 4)).unwrap();
        w.spawn(BLUE, pos(14, 14)).unwrap();
        w.set_builders(builder_recipe()).unwrap();
        w.issue(RED, PAUSE).unwrap();
        for (building, at) in [
            (Building::PowerPlant, pos(3, 4)),
            (Building::Base, pos(5, 4)),
            (Building::Mine, pos(5, 3)),
            (Building::Refinery, pos(5, 5)),
        ] {
            w.issue(
                RED,
                Command::Construct {
                    unit: builder,
                    building,
                    at,
                },
            )
            .unwrap();
            w.step().unwrap();
            w.step().unwrap();
        }
        let unit = w.unit_at(pos(5, 4)).unwrap().id();
        assert!(w.powered(unit));
        w.issue(
            RED,
            Command::RepeatProduction {
                unit,
                enabled: true,
            },
        )
        .unwrap();
        w.issue(RED, Command::Produce { unit }).unwrap();
        w.step().unwrap();
        assert_eq!(queue(&w, unit), (1, 2));
        w.issue(RED, RESUME).unwrap();
        w.step().unwrap();
        w.step().unwrap();
        let carrier = w.units().find(|u| u.is_carrier()).unwrap().id();
        w.issue(RED, PAUSE).unwrap();
        let before = w.credits(RED);
        w.issue(
            RED,
            Command::Harvest {
                unit: carrier,
                at: pos(5, 3),
            },
        )
        .unwrap();
        w.step().unwrap();
        assert_eq!(w.unit(carrier).unwrap().cargo(), 100);
        w.step().unwrap();
        assert_eq!(w.income(RED), 100);
        assert_eq!(w.credits(RED), before + 100);
        assert_eq!(queue(&w, unit), (0, 0));
        assert!(w.repeat_production(unit));
    }

    #[test]
    fn only_skirmish_participants_can_pause_or_resume() {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        w.spawn(RED, pos(2, 2)).unwrap();
        w.spawn(BLUE, pos(10, 10)).unwrap();
        for player in [Player(2), Player(16), Player(u8::MAX)] {
            assert_eq!(w.issue(player, PAUSE), Err(Error::InvalidPlayer));
            assert_eq!(w.issue(player, RESUME), Err(Error::InvalidPlayer));
            assert!(!w.production_paused(player));
        }
        w.set_tutorial_credits().unwrap();
        assert_eq!(w.issue(RED, PAUSE), Err(Error::WrongUnitType));
        assert_eq!(w.issue(RED, RESUME), Err(Error::WrongUnitType));
        assert!(!w.production_paused(RED));
    }
}
