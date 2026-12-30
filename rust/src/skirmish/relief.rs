//! If a team's remaining factories cannot launch independently, combine
//! enough credits for one vehicle. Every bot plans from the same turn.
use super::{Command, Player, World};

pub(super) fn gift(world: &World, player: Player) -> Option<Command> {
    let team = world.team(player)?;
    if world.credits(player) == 0 {
        return None;
    }
    let mut best = None;
    for unit in world
        .visible_units(player)
        .filter(|u| world.team(u.player()) == Some(team))
    {
        // A mobile teammate can still affect the outcome without a gift.
        unit.building()?;
        if !unit.is_factory()
            || !world.powered(unit.id())
            || !world.factory_exit_possible(unit.id(), Some(player))
        {
            continue;
        }
        let (queued, _) = unit.production()?;
        let cost = world.vehicle_cost(unit.id());
        let balance = world.credits(unit.player());
        if queued != 0 || balance >= cost {
            return None;
        }
        let candidate = (cost - balance, unit.player().0);
        if best.is_none_or(|previous| candidate < previous) {
            best = Some(candidate);
        }
    }

    // Break equal shortfalls by slot, then split the bill in slot order.
    // Never transfer a partial payment the team cannot finish funding.
    let (mut shortfall, slot) = best?;
    let to = Player(slot);
    let mut amount = 0;
    for donor in world.players().filter(|&p| world.can_give(p, to)) {
        let share = shortfall.min(world.credits(donor));
        if donor == player {
            amount = share;
        }
        shortfall -= share;
        if shortfall == 0 {
            break;
        }
    }
    (shortfall == 0 && amount > 0).then_some(Command::Give { to, amount })
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::land::Land;
    use crate::skirmish::bot;
    use crate::world::{BUILD_TICKS, Pos, UnitId, VEHICLE_COST};

    const FIRST: Player = Player(0);
    const SECOND: Player = Player(1);
    const BLOCKED: Player = Player(2);

    fn give(to: Player, amount: u32) -> Command {
        Command::Give { to, amount }
    }

    fn split_balances() -> (World, UnitId) {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
        // The lowest factory ID has no door. The others tie on price
        // and balance, with the lowest player slot placed last.
        w.spawn_factory(BLOCKED, Pos { x: 0, y: 0 }).unwrap();
        w.spawn_factory(SECOND, Pos { x: 0, y: 1 }).unwrap();
        w.spawn_factory(SECOND, Pos { x: 1, y: 0 }).unwrap();
        let site = w.spawn_factory(FIRST, Pos { x: 1, y: 1 }).unwrap();
        w.spawn_factory(Player(3), Pos { x: 30, y: 30 }).unwrap();
        w.spawn_factory(Player(4), Pos { x: 31, y: 31 }).unwrap();
        w.set_teams(&[1, 1, 1, 0, 0]).unwrap();
        for p in [FIRST, SECOND] {
            w.issue(p, give(BLOCKED, w.credits(p) - 25)).unwrap();
        }
        (w, site)
    }

    #[test]
    fn stranded_bots_fund_one_launch_without_duplicate_or_return_gifts() {
        let (mut w, site) = split_balances();
        let players = [FIRST, SECOND, BLOCKED];
        let orders = players.map(|p| bot(&w, p));
        assert_eq!(
            orders,
            [vec![], vec![give(FIRST, 25)], vec![give(FIRST, 50)]]
        );
        for (player, commands) in players.into_iter().zip(orders) {
            for command in commands {
                w.issue(player, command).unwrap();
            }
        }
        let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        assert_eq!(w.credits(FIRST), VEHICLE_COST);
        let produce = Command::Produce { unit: site };
        assert_eq!(bot(&w, FIRST), [produce]);
        assert!(bot(&w, BLOCKED).is_empty());
        w.issue(FIRST, produce).unwrap();
        assert!(bot(&w, BLOCKED).is_empty());
        for _ in 0..BUILD_TICKS {
            w.step().unwrap();
        }
        assert!(
            w.units()
                .any(|u| u.player() == FIRST && u.building().is_none())
        );
        assert!(bot(&w, BLOCKED).is_empty());
    }

    #[test]
    fn smaller_shortfall_wins_regardless_of_hidden_enemy_units_and_funds() {
        let (mut w, _) = split_balances();
        w.enable_fog().unwrap();
        w.issue(FIRST, give(SECOND, 15)).unwrap();
        let plan = |world: &World| [FIRST, SECOND, BLOCKED].map(|p| bot(world, p));
        let orders = plan(&w);
        assert_eq!(
            orders,
            [vec![give(SECOND, 10)], vec![], vec![give(SECOND, 50)]]
        );
        w.issue(Player(3), give(Player(4), u32::MAX)).unwrap();
        let at = Pos { x: 27, y: 27 };
        w.spawn(Player(3), at).unwrap();
        assert!(!w.visible(FIRST, at));
        assert_eq!(plan(&w), orders);
    }

    #[test]
    fn a_dead_donor_cannot_cover_the_remainder() {
        let (mut w, _) = split_balances();
        let target = w.unit_at(Pos { x: 0, y: 0 }).unwrap().id();
        let enemy = Player(3);
        let unit = w.spawn(enemy, Pos { x: 2, y: 0 }).unwrap();
        w.issue(enemy, Command::Attack { unit, target }).unwrap();
        for _ in 0..60 {
            w.step().unwrap();
        }
        assert!(w.unit(target).is_none());
        assert!(w.credits(BLOCKED) > VEHICLE_COST);
        assert!(!w.finished());
        for p in [FIRST, SECOND, BLOCKED] {
            assert!(bot(&w, p).is_empty());
        }
    }

    #[test]
    fn a_blocked_first_factory_does_not_spend_the_last_launch_budget() {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        w.spawn_factory(FIRST, Pos { x: 0, y: 0 }).unwrap();
        w.spawn_factory(SECOND, Pos { x: 1, y: 0 }).unwrap();
        w.spawn_factory(SECOND, Pos { x: 0, y: 1 }).unwrap();
        let unit = w.spawn_factory(FIRST, Pos { x: 1, y: 1 }).unwrap();
        w.spawn_factory(Player(2), Pos { x: 15, y: 15 }).unwrap();
        w.set_teams(&[0, 0, 1]).unwrap();
        w.issue(FIRST, give(SECOND, w.credits(FIRST) - VEHICLE_COST))
            .unwrap();
        assert_eq!(bot(&w, FIRST), [Command::Produce { unit }]);
    }
}
