use super::*;

// Builder skirmishes allow one site per kind and owner, including paid
// construction. Allies can exchange credits, never buildings or carriers.
#[derive(Default)]
struct Industry {
    sites: [Option<Pos>; Building::WITH_PAD.len()],
    builder: bool,
    carrier: bool,
    cargo: u64,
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
                industry.sites[kind as usize] = Some(u.pos);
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
    powered: bool,
    relocation: Option<u64>,
}

impl RouteBudget {
    fn covers(&self, pos: Pos) -> bool {
        self.powered
            && self
                .mine
                .is_none_or(|mine| mine.distance(pos) <= harvest::MINE_REACH)
    }
}

impl Industry {
    fn proceeds(&self, r: &Recipe, recipient: bool) -> u64 {
        use Building::*;
        let prices = Building::ALL
            .into_iter()
            .filter(|&k| self.at(k).is_some() && !(recipient && matches!(k, PowerPlant | Factory)))
            .map(|k| u64::from(r.plan(k).price / 2));
        // A donor must still be alive when the gift is sent.
        let retain = if recipient || self.carrier || self.builder {
            0
        } else {
            prices.clone().min().unwrap_or(0)
        };
        prices.sum::<u64>() - retain
    }

    fn mining(&self, w: &World, r: &Recipe, recipient: bool) -> Option<RouteBudget> {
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
                powered: false,
                relocation: None,
            });
        }
        if !self.reachable(r, Refinery)
            || !self.carrier && !self.producer(w, r, Base)
            || self.at(Mine).is_none() && !self.builder
        {
            return None;
        }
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
            powered: self.reachable(r, Mine),
            relocation: (self.builder && self.at(Mine).is_some())
                .then(|| u64::from(r.plan(Mine).price.div_ceil(2))),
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
        let needed = own.missing(r, PowerPlant)
            + own.missing(r, Factory)
            + u64::from(r.vehicle.price)
            + relocate;
        let funds = self.potential_credits(player);
        if funds >= needed {
            return true;
        }
        let mut budget = funds;
        let mut routes = Vec::new();
        for (industry, recipient) in [(own, true)].into_iter().chain(
            self.players()
                .filter(|&p| self.can_give(p, player))
                .map(|p| (self.industry(p), false)),
        ) {
            let proceeds = industry.proceeds(r, recipient);
            budget += proceeds;
            if let Some(route) = industry.mining(self, r, recipient) {
                routes.push((proceeds, route));
            }
        }
        if budget >= needed {
            return true;
        }
        // At most three allies including the recipient. Reserve the whole
        // set before starting to avoid spending a later miner's sale twice.
        (1..1u16 << routes.len()).any(|selected| {
            let mut available = budget;
            for (i, (proceeds, route)) in routes.iter().enumerate() {
                if selected & (1 << i) != 0 {
                    available = available - proceeds + route.spare;
                }
            }
            self.can_fund(&routes, selected, 0, available, needed, false)
        })
    }

    fn can_fund(
        &self,
        routes: &[(u64, RouteBudget)],
        selected: u16,
        used: u16,
        funds: u64,
        needed: u64,
        depleted: bool,
    ) -> bool {
        routes.iter().enumerate().any(|(i, (_, route))| {
            let bit = 1 << i;
            if (selected & !used) & bit == 0 || funds < route.before {
                return false;
            }
            let Some(balance) = (funds - route.before + route.base).checked_sub(route.after) else {
                return false;
            };
            let remaining_ore = |mine| {
                self.ore_tiles(mine)
                    .filter(|&at| {
                        !routes
                            .iter()
                            .enumerate()
                            .any(|(j, (_, earlier))| used & (1 << j) != 0 && earlier.covers(at))
                    })
                    .map(|at| u64::from(self.resources(at)))
                    .sum::<u64>()
            };
            let total = balance + route.release;
            if total >= needed {
                return true;
            }
            let local = if !depleted && route.powered {
                remaining_ore(route.mine)
            } else {
                0
            };
            if total + local >= needed
                || self.can_fund(
                    routes,
                    selected,
                    used | bit,
                    total + local,
                    needed,
                    depleted,
                )
            {
                return true;
            }
            // A builder can also sell a depleted mine and put its
            // replacement near fresh ore. As for an unplaced mine,
            // conservatively allow the remaining map once. Charge the
            // replacement and never let another route spend that ore.
            if depleted {
                return false;
            }
            let Some(cost) = route.relocation else {
                return false;
            };
            let remote = remaining_ore(None);
            if remote <= local + cost {
                return false;
            }
            let moved = total + remote - cost;
            moved >= needed || self.can_fund(routes, selected, used | bit, moved, needed, true)
        })
    }
}
