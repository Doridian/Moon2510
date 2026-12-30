//! Surface harvesting from src/harvester.cpp. The first vehicle design takes
//! one load per visit. Cargo survives a change of orders, so it alone decides
//! whether the next leg is to the deposit or to a friendly unloading point.
use super::{Building, CARGO_CAPACITY, Error, Order, Player, Pos, Role, Unit, World};

pub(super) const MINE_REACH: u16 = 4;

// Carriers transfer ore on tiles adjacent to docks.
#[derive(Clone, Copy)]
pub(super) struct Dock {
    id: super::UnitId,
    pub(super) at: Pos,
    shape: super::Footprint,
}

impl Dock {
    pub(super) fn new(u: &Unit) -> Self {
        Self {
            id: u.id,
            at: u.pos,
            shape: u.footprint(),
        }
    }

    pub(super) fn adjacent(self, pos: Pos) -> bool {
        pos.distance(self.at) <= 4 && self.shape.tiles(self.at).any(|p| p.distance(pos) <= 1)
    }
}

#[derive(Clone, Copy)]
pub(super) struct Docks {
    pub mine: Dock,
    pub refinery: Dock,
    loading: bool,
    unloading: bool,
}

impl Unit {
    pub fn cargo(&self) -> u8 {
        match self.role {
            Role::Vehicle { cargo, .. } => cargo,
            _ => 0,
        }
    }
}

impl World {
    pub fn cargo_capacity(&self) -> u8 {
        if self.ed_campaign() || self.lc() {
            super::economy::LOAD
        } else {
            CARGO_CAPACITY
        }
    }

    /// The shared level is immutable. Only visited deposits need overrides.
    pub fn resources(&self, at: Pos) -> u8 {
        self.remaining
            .get(&at)
            .copied()
            .unwrap_or_else(|| self.land.point(at.x, at.y).map_or(0, |p| p.resources))
    }

    /// Next vein in the ground. Use mine_available for carrier orders.
    pub fn mine_deposit(&self, at: Pos) -> Option<Pos> {
        self.find_deposit(at, |_| true)
    }

    /// Highlight only scouted ore. An earlier deposit under fog must
    /// neither appear nor obscure a visible alternative in the preview.
    pub fn visible_mine_deposit(&self, player: Player, at: Pos) -> Option<Pos> {
        self.find_deposit(at, |p| self.visible(player, p))
    }

    fn find_deposit(&self, at: Pos, known: impl Fn(Pos) -> bool) -> Option<Pos> {
        if self.timed_ed_economy() {
            return self.ed_deposits(at).find(|&p| known(p));
        }
        let xs = at.x.saturating_sub(MINE_REACH)
            ..=at.x.saturating_add(MINE_REACH).min(self.land.width() - 1);
        let ys = at.y.saturating_sub(MINE_REACH)
            ..=at.y.saturating_add(MINE_REACH).min(self.land.height() - 1);
        ys.flat_map(|y| xs.clone().map(move |x| Pos { x, y }))
            .filter(|&p| known(p) && self.resources(p) != 0 && self.standable(p))
            .min_by_key(|&p| (at.distance(p), p.y, p.x))
    }

    // A Harvest order names its mine. Pair it with the nearest powered
    // friendly refinery, breaking ties by ID. Keep the order while the grid
    // is offline so a repaired power supply resumes the same route.
    fn carrier_docks(&self, player: Player) -> Vec<Docks> {
        if self.recipe_for(player).is_none() {
            return vec![];
        }
        let sites = |kind| {
            self.units()
                .filter(move |u| u.player == player && u.building() == Some(kind))
        };
        let powered = self
            .timed_ed_economy()
            .then(|| self.powered_economy_sites(player));
        let supplied = |id| {
            powered
                .as_ref()
                .map_or_else(|| self.powered(id), |ids| ids.contains(&id))
        };
        let refineries: Vec<_> = sites(Building::Refinery)
            .map(|u| (u, supplied(u.id)))
            .collect();
        sites(Building::Mine)
            .filter_map(|mine| {
                let &(refinery, unloading) = refineries
                    .iter()
                    .min_by_key(|(u, on)| (!*on, mine.pos.distance(u.pos), u.id))?;
                Some(Docks {
                    mine: Dock::new(mine),
                    refinery: Dock::new(refinery),
                    loading: self.ed_mines.get(&mine.id).is_some_and(|m| m.ready())
                        || supplied(mine.id),
                    unloading: self.timed_ed_economy() || unloading,
                })
            })
            .collect()
    }

    pub(super) fn all_docks(&self) -> [Vec<Docks>; 16] {
        let mut docks = [const { Vec::new() }; 16];
        if self.recipe.is_some() {
            let mut active = [false; 16];
            for u in self
                .units()
                .filter(|u| u.is_carrier() && matches!(u.order(), Order::Harvest(_)))
            {
                active[usize::from(u.player.0)] = true;
            }
            for p in self.players().filter(|p| active[usize::from(p.0)]) {
                docks[usize::from(p.0)] = self.carrier_docks(p);
            }
        }
        docks
    }

    pub(super) fn validate_harvest(&self, unit: &Unit, at: Pos) -> Result<(), Error> {
        if !self.standable(at) {
            return Err(Error::Blocked);
        }
        if unit.is_carrier() && !self.tutorial_ucs() {
            let docks = self.carrier_docks(unit.player);
            if docks.is_empty() {
                return Err(Error::NoRefinery);
            }
            return if docks.iter().any(|d| at == d.mine.at)
                && (unit.cargo() != 0 || self.mine_available(at))
            {
                Ok(())
            } else {
                Err(Error::NoResources)
            };
        }
        // A stopped vehicle may still need to deliver a deposit's final load.
        if self.resources(at) == 0 && (unit.cargo() == 0 || !self.remaining.contains_key(&at)) {
            return Err(Error::NoResources);
        }
        if !self
            .units()
            .any(|u| u.player == unit.player && self.unloads_at(u))
        {
            return Err(if self.tutorial_ucs() {
                Error::NoRefinery
            } else {
                Error::NoFactory
            });
        }
        Ok(())
    }

    fn unloads_at(&self, u: &Unit) -> bool {
        if self.tutorial_ucs() {
            u.building() == Some(Building::Refinery)
        } else {
            u.is_factory()
        }
    }
    pub(super) fn factories(&self) -> [Vec<Pos>; 16] {
        let mut positions = [const { Vec::new() }; 16];
        for unit in self.units().filter(|unit| self.unloads_at(unit)) {
            positions[usize::from(unit.player.0)].extend(unit.tiles());
        }
        positions
    }

    pub(super) fn tick_harvest(&mut self) {
        // Sell previously unloaded ore even after the final carrier stops.
        let timed = self.timed_ed_economy();
        if timed {
            self.tick_ed_ore();
        }
        let busy = self.advance_transfers();
        if !self.units().any(|u| matches!(u.order(), Order::Harvest(_))) {
            return;
        }
        let per_load = self.ed_campaign();
        let capacity = self.cargo_capacity();
        let factories = self.factories();
        let receive = !self.tutorial_ucs()
            || self
                .units()
                .any(|u| u.building() == Some(Building::Refinery) && self.powered(u.id));

        let docks = self.all_docks();
        // Read the route in ID order. Look up ore again for each vehicle,
        // since a previous collection can exhaust or change the active vein.
        let routes: Vec<_> = self
            .units()
            .filter_map(|u| match u.order() {
                Order::Harvest(at) => Some((
                    u.id,
                    u.player,
                    u.pos,
                    u.is_carrier() && !self.tutorial_ucs(),
                    u.cargo(),
                    at,
                )),
                _ => None,
            })
            .collect();
        for &(id, player, pos, carrier, load, at) in &routes {
            let slot = usize::from(player.0);
            if busy.contains(&id) || self.units[&id].electronics_offline() {
                continue;
            }
            let (deliver, collect) = if carrier {
                let Some(d) = docks[slot].iter().find(|d| d.mine.at == at) else {
                    continue;
                };
                let deliver = load != 0 && d.unloading && d.refinery.adjacent(pos);
                let collect = load == 0 && d.loading && d.mine.adjacent(pos);
                if timed {
                    if deliver
                        || collect && self.ed_mines.get(&d.mine.id).is_some_and(|m| m.ready())
                    {
                        self.units
                            .get_mut(&id)
                            .expect("live carrier")
                            .travel_progress = 0;
                        self.reserve_transfer(id, if deliver { d.refinery.id } else { d.mine.id });
                    }
                    continue;
                }
                (
                    deliver,
                    if collect {
                        self.mine_deposit(d.mine.at)
                    } else {
                        None
                    },
                )
            } else {
                (
                    load != 0 && receive && factories[slot].iter().any(|p| p.distance(pos) <= 1),
                    (load == 0 && pos == at && !factories[slot].is_empty()).then_some(at),
                )
            };
            let unit = self
                .units
                .get_mut(&id)
                .expect("no casualties during transfer");
            let Role::Vehicle { cargo, .. } = &mut unit.role else {
                unreachable!("only vehicles can collect ore");
            };
            if deliver {
                unit.travel_progress = 0;
                let load = std::mem::take(cargo);
                let delivered = if per_load {
                    super::economy::SALE
                } else {
                    u32::from(load)
                };
                self.income[slot] += delivered;
                self.credits[slot] += delivered;
            } else if let Some(source) = collect {
                unit.travel_progress = 0;
                let left = self.remaining.entry(source).or_insert_with(|| {
                    self.land
                        .point(source.x, source.y)
                        .expect("valid deposit")
                        .resources
                });
                *cargo = (*left).min(capacity);
                *left -= *cargo;
            }
        }
        // A later ID may have collected the last load. Losing either dock
        // cancels a route but leaves its cargo available for a new order.
        for (id, player, _, carrier, _, at) in routes {
            let slot = usize::from(player.0);
            let empty = self.units[&id].cargo() == 0;
            let stop = if carrier {
                !docks[slot].iter().any(|d| d.mine.at == at) || empty && !self.mine_available(at)
            } else {
                factories[slot].is_empty() || empty && self.remaining.get(&at) == Some(&0)
            };
            let unit = self.units.get_mut(&id).expect("vehicle still present");
            if stop && let Role::Vehicle { order, .. } = &mut unit.role {
                *order = Order::Idle;
                unit.travel_progress = 0;
                self.redirect_transfer(id);
            }
        }
    }
}

#[test]
fn hidden_ore_never_masks_a_visible_deposit_in_the_preview() {
    use crate::land::Land;
    let player = Player(0);
    let site = Pos { x: 15, y: 4 };
    let visible = Pos { x: 12, y: 4 };
    let hidden = Pos { x: 16, y: 4 };
    for ore in [0, 90] {
        let land = Land::flat(32, 16)
            .unwrap()
            .with_deposit(visible.x, visible.y, 80)
            .with_deposit(hidden.x, hidden.y, ore);
        let mut w = World::new(land, 2510);
        w.spawn(player, Pos { x: 4, y: 4 }).unwrap();
        w.spawn(Player(1), Pos { x: 27, y: 4 }).unwrap();
        w.enable_fog().unwrap();
        assert!(w.visible(player, site));
        assert!(!w.visible(player, hidden));
        let before = w.snapshot();
        assert_eq!(w.visible_mine_deposit(player, site), Some(visible));
        assert_eq!(
            w.mine_deposit(site),
            Some(if ore == 0 { visible } else { hidden })
        );
        assert_eq!(w.snapshot(), before);
    }
}
