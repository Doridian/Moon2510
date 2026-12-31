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

    /// Bot decisions use visible ore with authoritative terrain checks.
    pub fn visible_mine_deposit(&self, player: Player, at: Pos) -> Option<Pos> {
        self.find_deposit(at, |p| self.visible(player, p))
    }

    /// Site highlights and mine status must not test a visible vein against
    /// a cliff whose far corner is still hidden. Filter before ranking so a
    /// vein at the fog boundary cannot mask another known deposit.
    pub fn preview_mine_deposit(&self, player: Player, at: Pos) -> Option<Pos> {
        let sight = self.planning_sight();
        self.find_deposit(at, |p| {
            self.visible(player, p) && sight.is_none_or(|w| !w.unknown_ground(player, p))
        })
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

    /// Mine anchors and the unloading sites chosen by the current power
    /// grid. The map display must follow the same pairing as the carrier.
    pub fn carrier_refineries(&self, player: Player) -> impl Iterator<Item = (Pos, Pos)> {
        self.carrier_docks(player)
            .into_iter()
            .map(|pair| (pair.mine.at, pair.refinery.at))
    }

    /// A deposit collector can unload at several factories. Only advertise
    /// a fixed destination when the owner has exactly one such building.
    pub fn sole_unloader(&self, player: Player) -> Option<Pos> {
        let mut sites = self
            .units()
            .filter(|u| u.player == player && self.unloads_at(u));
        let first = sites.next()?.pos;
        sites.next().is_none().then_some(first)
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

    pub(super) fn validate_harvest(
        &self,
        unit: &Unit,
        at: Pos,
        provisional: bool,
    ) -> Result<(), Error> {
        // The visible anchor may contain ore even when a cliff depends
        // on an unexplored corner. Recheck ground when applying the order.
        if !provisional && !self.standable(at) {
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
        // New orders already require sight in issue(). A restored route
        // may target a previously seen deposit depleted under fog. A
        // loaded vehicle can still deliver the last load in either case.
        let visible = self.visible(unit.player, at);
        if !visible && !self.explored(unit.player, at)
            || self.resources(at) == 0
                && (!self.remaining.contains_key(&at) || visible && unit.cargo() == 0)
        {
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
            u.is_factory() && !self.is_airfield(u.id)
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
                factories[slot].is_empty()
                    || empty && self.remaining.get(&at) == Some(&0) && self.visible(player, at)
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
        assert_eq!(w.preview_mine_deposit(player, site), Some(visible));
        assert_eq!(
            w.mine_deposit(site),
            Some(if ore == 0 { visible } else { hidden })
        );
        assert_eq!(w.snapshot(), before);
    }
}

#[test]
fn mine_preview_waits_for_all_corners_of_visible_ore() {
    use crate::land::Land;
    let owner = Player(1);
    let site = Pos { x: 11, y: 11 };
    let ore = Pos { x: 15, y: 15 };
    let other_site = Pos { x: 12, y: 15 };
    let fallback = Pos { x: 8, y: 16 };
    let peak = Pos { x: 16, y: 16 };
    for height in [0u16, 180] {
        let mut bytes = vec![0; 32 + 7 * 32 * 32 + 4];
        bytes[0] = 32;
        bytes[4] = 32;
        let offset = 32 + 2 * usize::from(peak.y * 32 + peak.x);
        bytes[offset..offset + 2].copy_from_slice(&height.to_le_bytes());
        let land = Land::parse(&bytes, None)
            .unwrap()
            .with_deposit(ore.x, ore.y, 80)
            .with_deposit(fallback.x, fallback.y, 65);
        let mut w = World::new(land, 12);
        w.spawn(owner, Pos { x: 10, y: 10 }).unwrap();
        w.spawn(Player(0), Pos { x: 28, y: 28 }).unwrap();
        w.set_builders(crate::world::tests::builder_recipe())
            .unwrap();
        let available = (height == 0).then_some(ore);
        assert_eq!(w.preview_mine_deposit(owner, site), available);
        w.enable_fog().unwrap();
        assert!(w.visible(owner, ore));
        assert!(!w.explored(owner, peak));
        let before = w.snapshot();
        assert_eq!(w.mine_deposit(site), available);
        assert_eq!(w.visible_mine_deposit(owner, site), available);
        assert_eq!(w.preview_mine_deposit(owner, site), None);
        assert_eq!(w.preview_mine_deposit(owner, other_site), Some(fallback));
        assert_eq!(w.snapshot(), before);

        w.show_player_area(peak, 4);
        assert!(w.explored_corners(owner, ore));
        assert!(!w.visible(owner, peak));
        assert_eq!(w.preview_mine_deposit(owner, site), available);
        assert_eq!(
            w.preview_mine_deposit(owner, other_site),
            Some(available.unwrap_or(fallback))
        );
    }
}

#[cfg(test)]
mod depletion {
    use super::*;
    use crate::land::Land;
    use crate::world::{Command, UnitId};

    const RED: Player = Player(0);
    const BLUE: Player = Player(1);
    const ORE: Pos = Pos { x: 23, y: 2 };

    fn race(start: Pos) -> (World, UnitId, UnitId) {
        let mut w = World::new(Land::arena(), 12);
        w.spawn_factory(RED, Pos { x: 1, y: 1 }).unwrap();
        let red = w.spawn(RED, start).unwrap();
        w.spawn_factory(BLUE, Pos { x: 24, y: 3 }).unwrap();
        let blue = w.spawn(BLUE, Pos { x: 24, y: 2 }).unwrap();
        assert_eq!(w.resources(ORE), 160);
        (w, red, blue)
    }

    fn harvest(unit: UnitId) -> Command {
        Command::Harvest { unit, at: ORE }
    }

    fn reject_probe(w: &mut World, unit: UnitId) {
        assert!(!w.visible(RED, ORE));
        let before = w.snapshot();
        assert_eq!(w.issue(RED, harvest(unit)), Err(Error::NoResources));
        assert_eq!(w.snapshot(), before);
    }

    fn resume(w: &World) -> World {
        let bytes = w.snapshot();
        let restored = World::restore(w.land().clone(), &bytes).unwrap();
        assert_eq!(restored.snapshot(), bytes);
        restored
    }

    fn reject_route(w: &World, id: UnitId, at: Pos) {
        let mut forged = w.clone();
        let Role::Vehicle { order, .. } = &mut forged.units.get_mut(&id).unwrap().role else {
            unreachable!()
        };
        *order = Order::Harvest(at);
        assert!(matches!(
            World::restore(w.land().clone(), &forged.snapshot()),
            Err(Error::InvalidSnapshot)
        ));
    }

    #[test]
    fn hidden_depletion_keeps_the_route_until_the_scout_returns() {
        let (mut w, red, blue) = race(Pos { x: 1, y: 2 });
        // Crossing x=12 brings the ore into the outermost sight cell.
        let scout = w.spawn(RED, Pos { x: 11, y: 2 }).unwrap();
        let scout_to = |x| Command::Move {
            unit: scout,
            to: Pos { x, y: 2 },
        };
        w.enable_fog().unwrap();
        assert!(!w.explored(RED, ORE));
        reject_probe(&mut w, red);
        reject_route(&w, red, ORE);
        w.issue(RED, scout_to(12)).unwrap();
        w.step().unwrap();
        assert!(w.visible(RED, ORE));
        w.issue(RED, harvest(red)).unwrap();
        w.issue(RED, scout_to(11)).unwrap();
        w.step().unwrap();
        assert!(w.explored(RED, ORE));
        reject_probe(&mut w, scout);
        // The tile immediately west was scouted too, but never held ore.
        reject_route(&w, red, Pos { x: 22, y: 2 });

        let mut untouched = w.clone();
        w.issue(BLUE, harvest(blue)).unwrap();
        // Blue can unload without moving from the deposit.
        for left in [60, 60, 0] {
            w.step().unwrap();
            untouched.step().unwrap();
            assert_eq!(w.resources(ORE), left);
            assert!(!w.visible(RED, ORE));
            let worker = w.unit(red).unwrap();
            assert_eq!(worker.command(), Some(harvest(red)));
            assert_eq!(worker.pos(), untouched.unit(red).unwrap().pos());
        }
        reject_probe(&mut w, scout);
        reject_probe(&mut w, red);
        // Sight may also return after the harvesting phase of a tick.
        let mut reinforced = w.clone();
        reinforced.spawn(RED, Pos { x: 12, y: 2 }).unwrap();
        assert!(reinforced.visible(RED, ORE));
        assert_eq!(resume(&reinforced).unit(red).unwrap().command(), None);
        reject_route(&reinforced, red, ORE);

        let mut restored = resume(&w);
        for game in [&mut w, &mut restored] {
            game.step().unwrap();
            assert!(!game.visible(RED, ORE));
            assert_eq!(game.unit(red).unwrap().command(), Some(harvest(red)));
            game.issue(RED, scout_to(12)).unwrap();
            game.step().unwrap();
            assert!(game.visible(RED, ORE));
            assert_eq!(game.unit(red).unwrap().command(), None);
        }
        assert_eq!(restored.snapshot(), w.snapshot());
    }

    #[test]
    fn visible_depletion_stops_empty_workers_but_the_final_load_is_delivered() {
        let (mut w, red, blue) = race(Pos { x: 1, y: 2 });
        w.issue(RED, harvest(red)).unwrap();
        w.issue(BLUE, harvest(blue)).unwrap();
        for _ in 0..3 {
            w.step().unwrap();
        }
        assert_eq!(w.resources(ORE), 0);
        assert_eq!(w.unit(red).unwrap().command(), None);
        assert_eq!(w.unit(blue).unwrap().command(), Some(harvest(blue)));
        assert_eq!(w.unit(blue).unwrap().cargo(), 60);
        let mut restored = resume(&w);
        restored.step().unwrap();
        assert_eq!(restored.unit(blue).unwrap().command(), None);
        assert_eq!(restored.unit(blue).unwrap().cargo(), 0);
        assert_eq!(restored.income(BLUE), 160);
    }

    #[test]
    fn a_returning_worker_cannot_detect_the_other_players_last_pickup() {
        let (mut w, red, blue) = race(ORE);
        w.enable_fog().unwrap();
        w.issue(RED, harvest(red)).unwrap();
        for _ in 0..13 {
            w.step().unwrap();
        }
        assert_eq!(w.unit(red).unwrap().cargo(), 100);
        assert_eq!(w.resources(ORE), 60);
        reject_probe(&mut w, red);
        w.issue(BLUE, harvest(blue)).unwrap();
        w.step().unwrap();
        assert_eq!(w.resources(ORE), 0);
        reject_probe(&mut w, red);
        let mut restored = resume(&w);
        for _ in 0..16 {
            restored.step().unwrap();
            assert!(!restored.visible(RED, ORE));
            assert_eq!(restored.unit(red).unwrap().command(), Some(harvest(red)));
            if restored.unit(red).unwrap().cargo() == 0 {
                break;
            }
        }
        assert_eq!(restored.income(RED), 100);
        assert_eq!(restored.income(BLUE), 60);
        assert_eq!(
            resume(&restored).unit(red).unwrap().command(),
            Some(harvest(red))
        );
    }
}
