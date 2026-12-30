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
    /// Whether the site accepts surface assembly points, independent of power.
    pub fn can_rally(&self, id: UnitId) -> bool {
        (self.generic_skirmish() || self.builder_skirmish())
            && self.unit(id).is_some_and(|u| {
                matches!(
                    u.role,
                    Role::Producer(Building::Factory | Building::Base, ..)
                )
            })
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
        let site = self.unit(id).ok_or(Error::UnknownUnit)?;
        if site.player != player {
            return Err(Error::WrongOwner);
        }
        if !self.can_rally(id) {
            return Err(Error::WrongUnitType);
        }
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

    // A draw is final. Count voluntary transfers that can still take place
    // before the next purchase, excluding eliminated players' wallets.
    // The actual enqueue path always debits only the owner.
    pub(super) fn potential_credits(&self, player: Player) -> u64 {
        let own = u64::from(self.credits(player));
        if !self.has_teams() {
            return own;
        }
        self.players()
            .filter(|&p| self.can_give(p, player))
            .fold(own, |sum, p| sum + u64::from(self.credits(p)))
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
