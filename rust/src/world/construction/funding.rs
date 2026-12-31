use super::*;

// Each player can own one of each industrial building and several
// towers. Allies can exchange credits, never buildings or carriers.
#[derive(Default)]
struct Industry {
    sites: [Option<Pos>; Building::WITH_PAD.len()],
    builder: bool,
    carrier: bool,
    cargo: u64,
    towers: u32,
    tower_refund: u64,
}

impl Industry {
    fn at(&self, kind: Building) -> Option<Pos> {
        self.sites[kind as usize]
    }

    fn missing(&self, recipe: &Recipe, kind: Building) -> u64 {
        if self.at(kind).is_none() {
            u64::from(recipe.plan(kind).price)
        } else {
            0
        }
    }

    fn reachable(&self, recipe: &Recipe, kind: Building) -> bool {
        match (self.at(Building::PowerPlant), self.at(kind)) {
            (Some(source), Some(dest)) => power_distance(source, dest) <= recipe.reach,
            _ => self.builder,
        }
    }

    fn producer(&self, w: &World, r: &Recipe, kind: Building) -> bool {
        self.reachable(r, kind)
            && self.at(kind).is_none_or(|pos| {
                production::exits(r.plan(kind).footprint, pos).any(|exit| {
                    w.standable(exit)
                        && !w.units().any(|u| {
                            // Paid sites can be cancelled. A completed
                            // blocker can be sold unless we need its power.
                            u.occupies(exit)
                                && u.building().is_some()
                                && (Some(u.pos) == self.at(Building::PowerPlant)
                                    || !w.can_switch_power(u.id))
                        })
                })
            })
    }
}

impl World {
    fn industry(&self, player: Player) -> Industry {
        let mut industry = Industry::default();
        for u in self.units().filter(|u| u.player == player) {
            industry.builder |= u.is_builder();
            industry.carrier |= u.is_carrier();
            industry.cargo += u64::from(u.cargo());
            // Disabled buildings can rejoin the grid at no cost.
            if let Some(kind) = u.building() {
                if kind == Building::Tower {
                    industry.towers += 1;
                    industry.tower_refund = u64::from(self.sale_price(u.id).unwrap_or(0));
                } else {
                    industry.sites[kind as usize] = Some(u.pos);
                }
            }
        }
        industry
    }
}

// Either sell spare buildings now, or reserve the route, haul the ore
// and sell the equipment afterwards. A carrier can outlive its base.
struct RouteBudget {
    spare: u64,
    base: u64,
    before: u64,
    after: u64,
    release: u64,
    mine: Option<Pos>,
    repairs: Repairs,
    relocation: Option<u64>,
}

#[derive(Default)]
struct Repairs {
    base: u64,
    refinery: u64,
    powered: bool,
    // A single plant move can reconnect several sites. The second
    // amount is already reserved for reconnecting the final factory.
    plant: Option<(u64, u64)>,
}

impl RouteBudget {
    fn covers(&self, pos: Pos) -> bool {
        self.mine
            .is_none_or(|mine| mine.distance(pos) <= harvest::MINE_REACH)
    }

    // Pay for the base before launching. After selling it we can pay
    // for the refinery. A loaded carrier can unload at a powered refinery
    // even when its mine is offline.
    fn plans(&self, funds: u64) -> impl Iterator<Item = (u64, bool)> {
        let r = &self.repairs;
        let budget = |launch, docks, reserved, powered| {
            let cash = funds.checked_sub(self.before + launch)? + self.base;
            Some((
                cash.checked_sub(self.after + docks)? + self.release + reserved,
                powered,
            ))
        };
        let fixed = budget(r.base, r.refinery, 0, r.powered);
        let moved = r.plant.and_then(|(cost, reserved)| {
            if r.base == 0 {
                budget(0, cost, reserved, true)
            } else {
                budget(cost, 0, reserved, true)
            }
        });
        fixed.into_iter().chain(moved)
    }
}

impl Industry {
    fn proceeds(&self, r: &Recipe, recipient: bool) -> u64 {
        use Building::*;
        let prices = Building::ALL
            .into_iter()
            .filter(|&k| self.at(k).is_some() && !(recipient && matches!(k, PowerPlant | Factory)))
            .map(|k| u64::from(r.plan(k).price / 2))
            .chain(std::iter::repeat_n(self.tower_refund, self.towers as usize));
        // A donor must still be alive when the gift is sent.
        let retain = if recipient || self.carrier || self.builder {
            0
        } else {
            prices.clone().min().unwrap_or(0)
        };
        prices.sum::<u64>() - retain
    }

    fn mining(&self, w: &World, r: &Recipe, recipient: bool, reserved: u64) -> Option<RouteBudget> {
        use Building::*;
        let half = |k| u64::from(r.plan(k).price / 2);
        // A donor reduced to buildings may launch a carrier just to
        // survive selling its final site. It needs no ore or refinery.
        if !recipient
            && !self.carrier
            && !self.builder
            && self.producer(w, r, Base)
            && (self.at(Mine).is_none() || !self.reachable(r, Refinery))
        {
            return Some(RouteBudget {
                spare: [Mine, Refinery, Factory]
                    .into_iter()
                    .filter(|&k| self.at(k).is_some())
                    .map(half)
                    .sum(),
                before: u64::from(r.carrier.price),
                base: half(Base),
                after: 0,
                release: half(PowerPlant),
                mine: None,
                repairs: Repairs::default(),
                relocation: None,
            });
        }
        let base_offline = !self.carrier && !self.producer(w, r, Base);
        let refinery_offline = !self.reachable(r, Refinery);
        if !self.builder && (refinery_offline || base_offline || self.at(Mine).is_none()) {
            return None;
        }
        let rebuild = |kind| u64::from(r.plan(kind).price.div_ceil(2));
        let powered = self.reachable(r, Mine);
        let repairs = Repairs {
            base: if base_offline { rebuild(Base) } else { 0 },
            refinery: if refinery_offline {
                rebuild(Refinery)
            } else {
                0
            },
            powered,
            plant: (self.builder
                && self.at(PowerPlant).is_some()
                && (base_offline || refinery_offline || !powered))
                .then(|| (rebuild(PowerPlant), reserved)),
        };
        let power = self.missing(r, PowerPlant);
        let launch = if self.carrier {
            0
        } else {
            self.missing(r, Base) + u64::from(r.carrier.price)
        };
        let base = if !self.carrier || self.at(Base).is_some() {
            half(Base)
        } else {
            0
        };
        let factory = if !recipient && self.at(Factory).is_some() {
            half(Factory)
        } else {
            0
        };
        let cash = self.cargo + half(Mine) + half(Refinery);
        Some(RouteBudget {
            spare: factory + if self.carrier { base } else { 0 },
            base: if self.carrier { 0 } else { base },
            before: power + launch,
            after: self.missing(r, Mine) + self.missing(r, Refinery),
            release: cash + if recipient { power } else { half(PowerPlant) },
            mine: self.at(Mine),
            repairs,
            relocation: (self.builder && self.at(Mine).is_some()).then(|| rebuild(Mine)),
        })
    }
}

impl World {
    // The cash budget already includes the refund for every pending site
    // and vehicle. Keep the recipient's factory and power plant. If either
    // is missing we must buy it at full price before ordering a vehicle.
    pub(in crate::world) fn can_arm(&self, player: Player) -> bool {
        use Building::*;
        let Some(r) = self.recipe_for(player) else {
            return false;
        };
        let own = self.industry(player);
        // A tower needs neither a plant nor a production line. Treat
        // the builder as a donor here so every site can be liquidated.
        if own.builder
            && let Some(plan) = self.tower
            && self.can_finance(player, r, &own, u64::from(plan.price), None)
        {
            return true;
        }
        // An out-of-range producer can be moved by selling and rebuilding
        // either end of its power connection. Keep the other end in place.
        let relocate = if own.producer(self, r, Factory) {
            0
        } else if own.builder {
            let rebuild = |k| u64::from(r.plan(k).price.div_ceil(2));
            rebuild(Factory).min(rebuild(PowerPlant))
        } else {
            return false;
        };
        // Pending orders can be refunded and repeat disabled before
        // switching. A replacement factory can select either product too.
        let price = self
            .factory_choice(player)
            .and_then(|choice| self.factory_choice_terms(!choice))
            .map_or(r.vehicle.price, |(other, _)| r.vehicle.price.min(other));
        let needed =
            own.missing(r, PowerPlant) + own.missing(r, Factory) + u64::from(price) + relocate;
        self.can_finance(player, r, &own, needed, Some(relocate))
    }

    fn can_finance(
        &self,
        player: Player,
        r: &Recipe,
        own: &Industry,
        needed: u64,
        reserve_factory: Option<u64>,
    ) -> bool {
        let funds = self.potential_credits(player);
        if funds >= needed {
            return true;
        }
        let mut budget = funds;
        let mut routes = Vec::new();
        let mut include = |industry: &Industry, reserved: Option<u64>| {
            let proceeds = industry.proceeds(r, reserved.is_some());
            budget += proceeds;
            if let Some(mut route) =
                industry.mining(self, r, reserved.is_some(), reserved.unwrap_or(0))
            {
                route.spare += u64::from(industry.towers) * industry.tower_refund;
                routes.push((proceeds, route));
            }
        };
        include(own, reserve_factory);
        for ally in self.players().filter(|&p| self.can_give(p, player)) {
            include(&self.industry(ally), None);
        }
        if budget >= needed {
            return true;
        }
        // Larger alliances can have many possible orders of investment.
        // Keep the original exhaustive check for up to three miners.
        if routes.len() > 3 {
            return self.alliance_can_fund(&routes, budget, needed);
        }
        // Reserve the whole set before starting to avoid spending a
        // later miner's sale twice.
        (1..1u16 << routes.len()).any(|selected| {
            let mut available = budget;
            for (i, (proceeds, route)) in routes.iter().enumerate() {
                if selected & (1 << i) != 0 {
                    available = available - proceeds + route.spare;
                }
            }
            self.can_fund(&routes, selected, 0, available, needed, Some(0))
        })
    }

    // A draw requires that even optimistic funding falls short. Relax
    // the order of investment and repair costs for large alliances, but
    // require an affordable first route and count each deposit only once.
    fn alliance_can_fund(&self, routes: &[(u64, RouteBudget)], budget: u64, needed: u64) -> bool {
        let mut initial = budget;
        let mut limit = budget;
        for &(proceeds, ref route) in routes {
            // Budget already includes each owner's liquidation proceeds.
            // A miner substitutes spare sales, then releases the equipment
            // and cargo. A plant move may also release reserved funds.
            let extra = route.spare.saturating_sub(proceeds);
            initial += extra;
            let reserved = route.repairs.plant.map_or(0, |(_, amount)| amount);
            let income = route.spare + route.base + route.release + reserved;
            let cost = proceeds + route.before + route.after;
            limit += extra.max(income.saturating_sub(cost));
        }
        routes.iter().any(|&(proceeds, ref route)| {
            let available = initial - proceeds.saturating_sub(route.spare);
            route.plans(available).next().is_some()
        }) && (limit >= needed || limit + self.possible_ore(None) >= needed)
    }

    fn can_fund(
        &self,
        routes: &[(u64, RouteBudget)],
        selected: u16,
        used: u16,
        funds: u64,
        needed: u64,
        // None means a mobile mine already claimed all remaining ore.
        harvested: Option<u16>,
    ) -> bool {
        routes.iter().enumerate().any(|(i, (_, route))| {
            let bit = 1 << i;
            if (selected & !used) & bit == 0 {
                return false;
            }
            let remaining_ore = |mine, previous| {
                self.ore_tiles(mine)
                    .filter(|&at| {
                        !routes.iter().enumerate().any(|(j, (_, earlier))| {
                            previous & (1u16 << j) != 0 && earlier.covers(at)
                        })
                    })
                    .map(|at| u64::from(self.resources(at)))
                    .sum::<u64>()
            };
            route.plans(funds).any(|(total, powered)| {
                if total >= needed {
                    return true;
                }
                let local = if let Some(previous) = harvested
                    && powered
                {
                    remaining_ore(route.mine, previous)
                } else {
                    0
                };
                let claimed = if powered {
                    harvested.map(|mask| mask | bit)
                } else {
                    harvested
                };
                if total + local >= needed
                    || self.can_fund(routes, selected, used | bit, total + local, needed, claimed)
                {
                    return true;
                }
                // A rebuilt mine can reach fresh ore. Count the remaining
                // map at most once, even when multiple players can move.
                let (Some(previous), Some(cost)) = (harvested, route.relocation) else {
                    return false;
                };
                let remote = remaining_ore(None, previous);
                if remote <= local + cost {
                    return false;
                }
                let moved = total + remote - cost;
                moved >= needed || self.can_fund(routes, selected, used | bit, moved, needed, None)
            })
        })
    }
}
