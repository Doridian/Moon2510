//! Recover the cost of one launch when the team has no armed vehicles.
//! Every bot plans from the same turn.
use super::{Command, Player, World};

/// Return the first order and the local budget left for purchases.
pub(super) fn funding(world: &World, player: Player) -> Option<(Command, u32)> {
    let team = world.team(player);
    let mut best = None;
    let mut refund = None;
    let mut shared = None;
    for unit in world
        .visible_units(player)
        .filter(|u| u.player() == player || team.is_some() && world.team(u.player()) == team)
    {
        // The only player with credits may have just an unarmed scout.
        // Keep the reserve while any teammate can fight.
        if unit.building().is_none()
            && !unit.placed_ammo().is_some_and(|(left, _)| left == 0)
            && (unit.can_attack_ground() || unit.anti_air_damage().is_some())
        {
            return None;
        }
        if !unit.is_factory() {
            continue;
        }
        let id = unit.id();
        let airfield = world.is_airfield(id);
        if world.courier_queued(id) {
            // A dedicated airfield can release credits. An LC factory
            // can also switch to a combat vehicle on the following turn.
            // A takeover must not dismantle an active defense's supply
            // chain just because no mobile gun has left the factory yet.
            let owner = unit.player();
            if world
                .units()
                .any(|u| u.player() == owner && u.is_supply_center())
                && world
                    .units()
                    .any(|u| u.player() == owner && u.placed_ammo().is_some())
            {
                continue;
            }
            let purchase = (owner, id, world.courier_terms(id)?.0);
            refund.get_or_insert(purchase);
            if !airfield && world.powered(id) && world.factory_exit_possible(id, Some(player)) {
                shared.get_or_insert(purchase);
            }
            continue;
        }
        if airfield {
            continue;
        }
        let (queued, _) = unit.production()?;
        if !world.factory_exit_possible(id, Some(player)) {
            if queued > 0 {
                refund.get_or_insert((unit.player(), id, world.vehicle_cost(id)));
            }
            continue;
        }
        if !world.powered(id) {
            continue;
        }
        let cost = world.vehicle_cost(id);
        let balance = world.credits(unit.player());
        if queued != 0 || balance >= cost {
            return None;
        }
        let candidate = (cost - balance, unit.player().0);
        if best.is_none_or(|previous| candidate < previous) {
            best = Some(candidate);
        }
    }

    let cash = world.credits(player);
    let cancel = |(owner, unit, price)| {
        (owner == player).then(|| (Command::CancelProduction { unit }, cash + price))
    };
    // If every usable combat factory is making a courier, free one
    // queue before asking allies for credits.
    let Some((mut shortfall, slot)) = best else {
        return cancel(shared?);
    };
    // Break equal shortfalls by slot, then split the bill in slot order.
    // Never transfer a partial payment the team cannot finish funding.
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
    if shortfall == 0 {
        return (amount > 0).then_some((Command::Give { to, amount }, cash - amount));
    }

    // No launch can be funded from cash alone. Refund one stranded
    // purchase in factory ID order. Its owner can spend it immediately,
    // or the team can allocate the actual balance on the next turn.
    cancel(refund?)
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::land::Land;
    use crate::skirmish::bot;
    use crate::world::{AirWeapon, BUILD_TICKS, Combat, Pos, Travel, UnitId, VEHICLE_COST, Weapon};

    const FIRST: Player = Player(0);
    const SECOND: Player = Player(1);
    const BLOCKED: Player = Player(2);

    fn give(to: Player, amount: u32) -> Command {
        Command::Give { to, amount }
    }

    fn scout(w: &mut World, player: Player, at: Pos) -> UnitId {
        let hull = Combat {
            max_hp: 100,
            max_temperature: 0,
            armor: 0,
            sight: 2,
            travel: Travel::vehicle(2),
            shield: None,
            electronics: None,
            weapon: None,
        };
        w.spawn_profile(player, at, hull, 100).unwrap()
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_takeover_recovers_couriers_without_arming_airfields()
    -> Result<(), Box<dyn std::error::Error>> {
        use crate::archive::Archive;
        use crate::deployment::Deployment;
        use crate::mission::{Mission, tests::fixture_with_body};

        let wd = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
        let params = Archive::parse(std::fs::read(wd.join("Parameters.wd"))?)?.parameters()?;
        let bytes = fixture_with_body(
            false,
            &[],
            &[
                b"8,9,0,64,2,100,0,0,-1 EDBFA",
                b"12,9,0,64,2,100,0,0,-1 EDBBA",
                b"10,13,0,64,2,100,0,0,-1 EDBPP",
                b"8,44,0,64,15,100,0,0,-1 LCBBF",
                b"10,48,0,64,15,100,0,0,-1 LCBPP",
                b"10,50,0,64,15,100,0,0,-1 LCBSB",
            ],
        );
        let mission = Mission::from_member(&bytes, 0, "Maps\\couriers.mis")?;
        let land = Land::flat(32, 64)?;
        let game = Deployment::read(land.clone(), &mission, &params, 12)?.start(2)?;
        let mut w = game.world().clone();
        let at = |x, y| w.unit_at(Pos { x, y }).unwrap().id();
        let (factory, airfield, shared) = (at(8, 9), at(12, 9), at(8, 44));
        let tank = Command::Produce { unit: factory };
        let hover = Command::Produce { unit: shared };
        assert_eq!(bot(&w, FIRST), [tank]);
        w.issue(FIRST, Command::ProduceCourier { unit: airfield })?;
        w.issue(SECOND, Command::ProduceCourier { unit: shared })?;
        w.step()?;
        let mut w = World::restore(land, &w.snapshot())?;
        let refund = |unit| Command::CancelProduction { unit };
        assert_eq!(funding(&w, FIRST), Some((refund(airfield), 600)));
        assert_eq!(funding(&w, SECOND), Some((refund(shared), 600)));
        assert_eq!(bot(&w, FIRST), [refund(airfield), tank]);
        assert_eq!(bot(&w, SECOND), [refund(shared)]);
        for player in [FIRST, SECOND] {
            for command in bot(&w, player) {
                w.issue(player, command)?;
            }
        }
        assert_eq!(w.credits(FIRST), 0);
        assert_eq!(w.credits(SECOND), 600);
        assert_eq!(bot(&w, SECOND), [hover]);
        Ok(())
    }

    #[test]
    fn unarmed_donor_funds_one_allied_vehicle_after_restore() {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        let site = w.spawn_factory(FIRST, Pos { x: 1, y: 1 }).unwrap();
        let donor = scout(&mut w, SECOND, Pos { x: 8, y: 8 });
        scout(&mut w, BLOCKED, Pos { x: 12, y: 12 });
        w.set_teams(&[0, 0, 1]).unwrap();
        w.issue(FIRST, give(SECOND, u32::MAX)).unwrap();
        assert!(!w.finished());
        assert_eq!(w.credits(FIRST), 0);
        let payment = give(FIRST, VEHICLE_COST);
        assert_eq!(bot(&w, SECOND), [payment]);

        let mut armed = w.clone();
        armed.spawn(FIRST, Pos { x: 4, y: 3 }).unwrap();
        assert!(bot(&armed, SECOND).is_empty());
        let mut guard = w.clone();
        guard
            .configure_aviation(donor, None, AirWeapon::Separate(Weapon::test_gun()))
            .unwrap();
        assert!(bot(&guard, SECOND).is_empty());

        let mut restored = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        assert_eq!(bot(&restored, SECOND), [payment]);
        restored.issue(SECOND, payment).unwrap();
        assert!(bot(&restored, SECOND).is_empty());
        let buy = Command::Produce { unit: site };
        assert_eq!(bot(&restored, FIRST), [buy]);
        restored.issue(FIRST, buy).unwrap();
        for _ in 0..BUILD_TICKS {
            restored.step().unwrap();
        }
        assert!(
            restored
                .units()
                .any(|u| u.player() == FIRST && u.can_attack_ground())
        );
        assert!(bot(&restored, SECOND).is_empty());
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

    fn boxed(w: &mut World, owner: Player, x: u16, y: u16) -> UnitId {
        let unit = w.spawn_factory(owner, Pos { x, y }).unwrap();
        for (x, y) in [(x ^ 1, y), (x, y ^ 1), (x ^ 1, y ^ 1)] {
            w.spawn_factory(BLOCKED, Pos { x, y }).unwrap();
        }
        unit
    }

    #[test]
    fn solo_takeover_redirects_one_prepaid_order_to_a_good_exit() {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        let stuck = boxed(&mut w, FIRST, 0, 0);
        let open = w.spawn_factory(FIRST, Pos { x: 8, y: 8 }).unwrap();
        let buy = Command::Produce { unit: open };
        assert_eq!(bot(&w, FIRST), [buy]);
        while w.credits(FIRST) >= VEHICLE_COST {
            w.issue(FIRST, Command::Produce { unit: stuck }).unwrap();
        }
        let mut with_scout = w.clone();
        scout(&mut with_scout, FIRST, Pos { x: 12, y: 12 });
        for _ in 0..BUILD_TICKS {
            w.step().unwrap();
            with_scout.step().unwrap();
        }
        let orders = bot(&w, FIRST);
        assert_eq!(orders, [Command::CancelProduction { unit: stuck }, buy]);
        assert_eq!(bot(&with_scout, FIRST), orders);
        for order in orders {
            w.issue(FIRST, order).unwrap();
        }
        assert!(bot(&w, FIRST).is_empty());
        for _ in 0..BUILD_TICKS {
            w.step().unwrap();
        }
        assert!(
            w.units()
                .any(|u| u.player() == FIRST && u.building().is_none())
        );
    }

    #[test]
    fn team_takeover_prevents_an_idle_repeat_from_spending_the_refund() {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        let paid = [boxed(&mut w, FIRST, 0, 0), boxed(&mut w, FIRST, 15, 0)];
        let idle = boxed(&mut w, SECOND, 0, 15);
        let open = w.spawn_factory(SECOND, Pos { x: 8, y: 8 }).unwrap();
        w.set_teams(&[0, 0, 1]).unwrap();
        for (unit, donor) in paid.into_iter().zip([FIRST, SECOND]) {
            if donor != FIRST {
                w.issue(donor, give(FIRST, u32::MAX)).unwrap();
            }
            while w.credits(FIRST) >= VEHICLE_COST {
                w.issue(FIRST, Command::Produce { unit }).unwrap();
            }
        }
        let repeat = |enabled| Command::RepeatProduction {
            unit: idle,
            enabled,
        };
        w.issue(SECOND, repeat(true)).unwrap();
        w.enable_fog().unwrap();
        let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        let turn = |w: &mut World| {
            let players = [FIRST, SECOND];
            let orders = players.map(|p| bot(w, p));
            for (player, batch) in players.into_iter().zip(&orders) {
                for &order in batch {
                    w.issue(player, order).unwrap();
                }
            }
            w.step().unwrap();
            orders
        };
        assert_eq!(
            turn(&mut w),
            [
                vec![Command::CancelProduction { unit: paid[0] }],
                vec![repeat(false)]
            ]
        );
        assert_eq!(turn(&mut w), [vec![give(SECOND, VEHICLE_COST)], vec![]]);
        assert_eq!(
            turn(&mut w),
            [vec![], vec![Command::Produce { unit: open }]]
        );
        assert_eq!(w.unit(idle).unwrap().production(), Some((0, 0)));
    }

    #[test]
    fn moving_traffic_does_not_strand_a_paid_order() {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        let unit = w.spawn_factory(FIRST, Pos { x: 0, y: 0 }).unwrap();
        w.spawn_factory(FIRST, Pos { x: 8, y: 8 }).unwrap();
        for (x, y) in [(1, 0), (0, 1), (1, 1)] {
            w.spawn(SECOND, Pos { x, y }).unwrap();
        }
        w.issue(
            FIRST,
            Command::RepeatProduction {
                unit,
                enabled: true,
            },
        )
        .unwrap();
        while w.credits(FIRST) >= VEHICLE_COST {
            w.issue(FIRST, Command::Produce { unit }).unwrap();
        }
        for _ in 0..BUILD_TICKS {
            w.step().unwrap();
        }
        assert_eq!(w.unit(unit).unwrap().production().unwrap().1, 0);
        assert!(bot(&w, FIRST).is_empty());
    }
}
