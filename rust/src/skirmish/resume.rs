//! A Basin bot can inherit a moved builder or a partly spent opening
//! balance. Leave enough for one launch if mining cannot get started.
use super::{Building, Command, Player, Unit, World, build_site};
use crate::world::UnitId;
use Building::{Base, Factory, Mine, PowerPlant, Refinery};

pub(super) fn basin(w: &World) -> bool {
    w.builder_skirmish() && w.factory_race().is_none()
}

#[derive(Clone, Copy, PartialEq, Eq)]
pub(super) enum Priority {
    Normal,
    Vehicle,
    Ore,
}

pub(super) fn priority(w: &World, player: Player) -> Priority {
    use Priority::*;
    if !basin(w) {
        return Normal;
    }
    let Some(recipe) = w.recipe_for(player) else {
        return Normal;
    };
    let own = || w.units().filter(|u| u.player() == player);
    let builder = own().find(|u| u.is_builder());
    let pending = builder.and_then(Unit::construction);
    let site = |kind| own().find(|u| u.building() == Some(kind));
    let committed = |kind| {
        site(kind)
            .map(Unit::pos)
            .or_else(|| pending.and_then(|(building, at, _)| (building == kind).then_some(at)))
    };
    let missing = |kind| {
        if committed(kind).is_some() {
            0
        } else {
            u64::from(recipe.plan(kind).price)
        }
    };
    let paid = |kind| {
        site(kind)
            .and_then(Unit::production)
            .is_some_and(|(n, _)| n > 0)
    };
    let plant = missing(PowerPlant);
    let factory = missing(Factory);
    if builder.is_none() && (plant > 0 || factory > 0) {
        return Normal;
    }
    // Only the current player's cash is spendable. Do not assume an
    // ally will send money or cancel a paid vehicle to free credits.
    let cash = u64::from(w.credits(player));
    let tank = if paid(Factory) {
        0
    } else {
        u64::from(recipe.vehicle.price)
    };
    let carrier = u64::from(recipe.carrier.price);
    let has_truck = paid(Base) || own().any(Unit::is_carrier);
    let trucks = if has_truck {
        0
    } else {
        missing(Base) + carrier
    };
    let mine = missing(Mine);
    let refinery = missing(Refinery);
    let startup = plant + trucks + mine + refinery;
    let launch = plant + factory + tank;
    // Even a mine still under construction may be out of reach of known
    // ore. A last load can still pay for a launch after a vein runs dry.
    if committed(Mine).is_some_and(|at| w.visible_mine_deposit(player, at).is_none()) {
        if cash >= launch {
            return Vehicle;
        }
        let cargo: u64 = own()
            .filter(|u| u.is_carrier())
            .map(|u| u64::from(u.cargo()))
            .sum();
        if cash + cargo >= launch + refinery {
            if refinery == 0 {
                return Vehicle;
            }
            if cash >= plant + refinery {
                return Ore;
            }
        }
    }
    if cash >= launch
        && (cash < startup
            || mine != 0
                && pending.is_none()
                && builder.is_some_and(|u| build_site(w, u, w.credits(player), Mine).is_none()))
    {
        return Vehicle;
    }
    // A second carrier cannot help if buying it prevents completion
    // of the route. Reserve only the sites that are still unpaid.
    if has_truck && startup > 0 && (startup..startup + carrier).contains(&cash) {
        return Ore;
    }
    Normal
}

/// A building to give up for one more vehicle. Without an armed unit, ore
/// or the price of a vehicle, a side can only wait, and so can its equal
/// opponent. The answer stays the same while the sale is under way, so a
/// replacement host carries it through.
pub(super) fn cash_in(w: &World, player: Player) -> Option<UnitId> {
    if !w.builder_skirmish() {
        return None;
    }
    let own = || w.units().filter(|u| u.player() == player);
    let factory = own().find(|u| {
        u.is_factory() && u.production().is_some_and(|(queued, _)| queued == 0) && w.powered(u.id())
    })?;
    let cash = w.credits(player);
    let price = w.vehicle_cost(factory.id());
    if cash >= price
        || own().any(|u| {
            u.weapon_damage().is_some()
                || u.anti_air_damage().is_some()
                || u.cargo() > 0
                || u.construction().is_some()
                || u.building() == Some(Mine) && w.visible_mine_deposit(player, u.pos()).is_some()
        })
    {
        return None;
    }
    // The factory and its power have to stay for the vehicle.
    let spare: Vec<_> = [Mine, Refinery, Base]
        .into_iter()
        .flat_map(|kind| own().filter(move |u| u.building() == Some(kind)))
        .filter(|u| {
            u.production().is_none_or(|(queued, _)| queued == 0) && !w.repeat_production(u.id())
        })
        .filter_map(|u| Some((u.id(), w.sale_price(u.id())?)))
        .collect();
    let worth: u32 = spare.iter().map(|&(_, price)| price).sum();
    (cash + worth >= price).then(|| spare[0].0)
}

pub(super) fn build(
    w: &World,
    builder: &Unit,
    budget: u32,
    priority: Priority,
) -> Option<(Command, u32)> {
    if builder.construction().is_some() {
        return None;
    }
    let sites: &[Building] = match priority {
        Priority::Vehicle => &[PowerPlant, Factory],
        Priority::Ore => &[PowerPlant, Mine, Refinery],
        Priority::Normal => return super::build_order(w, builder, budget),
    };
    let kind = sites.iter().copied().find(|&kind| {
        !w.units()
            .any(|u| u.player() == builder.player() && u.building() == Some(kind))
    })?;
    build_site(w, builder, budget, kind)
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::session::TICKS_PER_TURN;
    use crate::skirmish::{bot, builders};
    use crate::world::Pos;

    const P: Player = Player(0);
    const ALLY: Player = Player(1);

    fn game() -> World {
        builders(3, 12)
            .unwrap()
            .with_teams(&[0, 0, 1])
            .unwrap()
            .with_fog()
            .unwrap()
            .world()
            .clone()
    }

    fn own(w: &World) -> impl Iterator<Item = &Unit> {
        w.units().filter(|u| u.player() == P)
    }

    fn leave(w: &mut World, cash: u32) {
        w.issue(
            P,
            Command::Give {
                to: ALLY,
                amount: w.credits(P) - cash,
            },
        )
        .unwrap();
    }

    // Recompute the pilot's orders after a restore, including while a
    // site or a paid vehicle is still in progress.
    fn takeover(w: &mut World, turns: usize) {
        let mut restored = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        for _ in 0..turns {
            let orders = bot(w, P);
            assert_eq!(orders, bot(&restored, P));
            for cmd in orders {
                w.issue(P, cmd).unwrap();
                restored.issue(P, cmd).unwrap();
            }
            for _ in 0..TICKS_PER_TURN {
                w.step().unwrap();
                restored.step().unwrap();
            }
            assert_eq!(w.snapshot(), restored.snapshot());
            restored = World::restore(w.land().clone(), &restored.snapshot()).unwrap();
        }
    }

    #[test]
    fn displaced_builder_can_arm_without_a_local_mine() {
        let mut w = game();
        let unit = own(&w).find(|u| u.is_builder()).unwrap().id();
        let to = Pos { x: 3, y: 3 };
        w.issue(P, Command::Move { unit, to }).unwrap();
        for _ in 0..10 {
            w.step().unwrap();
        }
        assert_eq!(w.unit(unit).unwrap().pos(), to);
        takeover(&mut w, 18);
        assert!(own(&w).any(|u| u.weapon_damage().is_some()));
        assert!(!own(&w).any(|u| u.is_carrier() || u.building() == Some(Mine)));
    }

    #[test]
    fn exact_launch_budget_ignores_uncommitted_team_funds() {
        let mut w = game();
        leave(&mut w, 450);
        let teammate = w.credits(ALLY);
        takeover(&mut w, 18);
        assert_eq!(w.credits(ALLY), teammate);
        assert_eq!(w.credits(P), 0);
        assert!(own(&w).any(|u| u.weapon_damage().is_some()));
    }

    #[test]
    fn a_misplaced_mine_does_not_consume_the_launch_budget() {
        let mut w = game();
        let unit = own(&w).find(|u| u.is_builder()).unwrap().id();
        let to = Pos { x: 8, y: 8 };
        w.issue(P, Command::Move { unit, to }).unwrap();
        for _ in 0..TICKS_PER_TURN {
            w.step().unwrap();
        }
        let at = Pos { x: 7, y: 7 };
        w.issue(
            P,
            Command::Construct {
                unit,
                building: Mine,
                at,
            },
        )
        .unwrap();
        for _ in 0..w.construction_ticks(Mine).unwrap() {
            w.step().unwrap();
        }
        assert!(w.visible_mine_deposit(P, at).is_none());
        leave(&mut w, 450);
        takeover(&mut w, 18);
        assert_eq!(w.credits(P), 0);
        assert!(own(&w).any(|u| u.weapon_damage().is_some()));
        assert!(!own(&w).any(|u| u.building() == Some(Base) || u.is_carrier()));
    }

    #[test]
    fn a_pending_mine_only_earns_a_carrier_if_ore_is_in_sight() {
        let mut w = game();
        let unit = own(&w).find(|u| u.is_builder()).unwrap().id();
        let to = Pos { x: 8, y: 8 };
        w.issue(P, Command::Move { unit, to }).unwrap();
        for _ in 0..TICKS_PER_TURN {
            w.step().unwrap();
        }
        assert_eq!(w.unit(unit).unwrap().pos(), to);
        for (building, at) in [(PowerPlant, Pos { x: 8, y: 7 }), (Base, Pos { x: 9, y: 8 })] {
            w.issue(P, Command::Construct { unit, building, at })
                .unwrap();
            for _ in 0..w.construction_ticks(building).unwrap() {
                w.step().unwrap();
            }
        }
        let base = own(&w).find(|u| u.building() == Some(Base)).unwrap().id();
        let order = Command::Produce { unit: base };
        for (at, ore) in [(Pos { x: 8, y: 9 }, true), (Pos { x: 7, y: 7 }, false)] {
            let mut handoff = w.clone();
            handoff
                .issue(
                    P,
                    Command::Construct {
                        unit,
                        building: Mine,
                        at,
                    },
                )
                .unwrap();
            leave(&mut handoff, 350);
            assert_eq!(handoff.visible_mine_deposit(P, at).is_some(), ore);
            assert_eq!(bot(&handoff, P).contains(&order), ore);
            if !ore {
                takeover(&mut handoff, 18);
                assert_eq!(handoff.credits(P), 0);
                assert!(own(&handoff).any(|u| u.weapon_damage().is_some()));
                assert!(!own(&handoff).any(Unit::is_carrier));
            }
        }
    }

    #[test]
    fn a_stopped_last_load_funds_a_tank_instead_of_another_carrier() {
        let mut w = game();
        leave(&mut w, 475);
        takeover(&mut w, 14);
        let at = own(&w).find(|u| u.building() == Some(Mine)).unwrap().pos();
        let unit = own(&w).find(|u| u.is_carrier()).unwrap().id();
        w.issue(P, Command::Harvest { unit, at }).unwrap();
        for _ in 0..500 {
            w.step().unwrap();
            if w.visible_mine_deposit(P, at).is_none() {
                break;
            }
        }
        assert!(w.visible_mine_deposit(P, at).is_none());
        assert_eq!(w.unit(unit).unwrap().cargo(), 80);
        w.issue(P, Command::Stop { unit }).unwrap();
        leave(&mut w, 300);
        let income = w.income(P);
        assert!(bot(&w, P).contains(&Command::Harvest { unit, at }));
        takeover(&mut w, 16);
        assert_eq!(w.income(P), income + 80);
        assert_eq!(w.credits(P), 30);
        assert_eq!(own(&w).filter(|u| u.is_carrier()).count(), 1);
        assert!(own(&w).any(|u| u.weapon_damage().is_some()));
    }

    #[test]
    fn exact_mining_budget_counts_one_carrier_and_committed_sites_only_once() {
        let mut w = game();
        leave(&mut w, 475);
        takeover(&mut w, 14);
        assert!(own(&w).any(|u| u.is_carrier()));
        assert!(own(&w).any(|u| u.building() == Some(Refinery)));
        assert!(!own(&w).any(|u| u.is_factory()));
        takeover(&mut w, 12);
        assert!(w.income(P) > 0);
    }

    #[test]
    fn second_carrier_waits_for_the_last_unpaid_ore_site() {
        let mut w = game();
        takeover(&mut w, 8);
        let base = own(&w).find(|u| u.building() == Some(Base)).unwrap().id();
        w.issue(P, Command::Produce { unit: base }).unwrap();
        w.issue(
            P,
            Command::RepeatProduction {
                unit: base,
                enabled: true,
            },
        )
        .unwrap();
        for _ in 0..20 {
            w.step().unwrap();
        }
        assert_eq!(w.unit(base).unwrap().production(), Some((1, 5)));
        let mut surplus = w.clone();
        leave(&mut surplus, 255);
        assert!(priority(&surplus, P) == Priority::Normal);
        leave(&mut w, 180);
        assert!(priority(&w, P) == Priority::Ore);
        takeover(&mut w, 6);
        assert_eq!(w.credits(P), 0);
        assert!(!w.repeat_production(base));
        assert_eq!(own(&w).filter(|u| u.is_carrier()).count(), 1);
        assert!(own(&w).any(|u| u.building() == Some(Refinery)));
        takeover(&mut w, 12);
        assert!(w.income(P) > 0);
    }

    #[test]
    fn reserve_stops_base_repeat_without_cancelling_its_paid_carrier() {
        let mut w = game();
        let unit = own(&w).find(|u| u.is_builder()).unwrap().id();
        for (building, at) in [
            (PowerPlant, Pos { x: 9, y: 8 }),
            (Base, Pos { x: 10, y: 9 }),
            (Factory, Pos { x: 9, y: 10 }),
        ] {
            w.issue(P, Command::Construct { unit, building, at })
                .unwrap();
            for _ in 0..w.construction_ticks(building).unwrap() {
                w.step().unwrap();
            }
        }
        let base = own(&w).find(|u| u.building() == Some(Base)).unwrap().id();
        let factory = own(&w).find(|u| u.is_factory()).unwrap().id();
        w.issue(P, Command::Produce { unit: base }).unwrap();
        w.issue(
            P,
            Command::RepeatProduction {
                unit: base,
                enabled: true,
            },
        )
        .unwrap();
        leave(&mut w, 150);
        assert_eq!(
            bot(&w, P),
            [
                Command::RepeatProduction {
                    unit: base,
                    enabled: false
                },
                Command::Produce { unit: factory },
            ]
        );
        takeover(&mut w, 8);
        assert!(own(&w).any(|u| u.is_carrier()));
        assert!(own(&w).any(|u| u.weapon_damage().is_some()));
    }
}
