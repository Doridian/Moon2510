//! UCS4. The ED side follows its scripted attack routes and engages
//! contacts along the way. UCS uses the nearby seam to reinforce the column.
use super::build_order;
use crate::mission::Layer;
use crate::objective::Siege;
use crate::turns::ORDERS_PER_MACHINE;
use crate::world::{Command, Player, Pos, Unit, World};

const UCS: Player = Player(1);
const ED: Player = Player(0);
// Search the region within a day scout's sight of the first factory. The
// visibility check still applies at night or if no scout covers a deposit.
const SEAM: u16 = 16;
const MUSTER: u16 = SEAM + 4;

pub fn siege_orders(world: &World, player: Player, mission: Siege) -> Vec<Command> {
    if mission.goals()[1] != 0 || player == ED && !mission.enemy_ai() {
        return Vec::new();
    }
    let own = || {
        world
            .units()
            .filter(|u| u.player() == player && u.layer() == Layer::Surface)
    };
    let enemies: Vec<_> = world
        .visible_units_on(player, Layer::Surface)
        .filter(|u| u.player() != player && !u.is_dormant())
        .collect();
    let troops: Vec<_> = own().filter(|u| u.weapon_damage().is_some()).collect();
    if player == ED {
        // Only break the scripted march for a contact within two tiles
        // of weapon reach. This also lets ED respond to longer-range guns.
        return troops
            .iter()
            .filter_map(|u| {
                let target = enemies
                    .iter()
                    .filter(|e| u.firing_gap(e) <= 2)
                    .min_by_key(|e| (e.weapon_damage().is_none(), e.hp(), e.id()))?;
                let cmd = Command::Attack {
                    unit: u.id(),
                    target: target.id(),
                };
                (u.command() != Some(cmd)).then_some(cmd)
            })
            .take(ORDERS_PER_MACHINE as usize)
            .collect();
    }
    if player != UCS {
        return Vec::new();
    }
    let mut orders = Vec::new();
    let mut budget = world.credits(UCS);
    if mission.goals()[0] == 0
        && let Some(builder) = own().find(|u| u.is_builder())
        && let Some((cmd, cost)) = build_order(world, builder, budget)
    {
        budget -= cost;
        orders.push(cmd);
    }
    let mut base = None;
    for factory in own().filter(|u| u.is_factory()) {
        base.get_or_insert(factory.pos());
        let unit = factory.id();
        let price = world.vehicle_cost(unit);
        if world.powered(unit) && factory.production() == Some((0, 0)) && budget >= price {
            budget -= price;
            orders.push(Command::Produce { unit });
        }
    }
    // Leave together when the last queue drains. Sending the first pair
    // across the narrow bridge alone leaves them exposed to the ED column.
    let assembling = own().any(|f| f.production().is_some_and(|(n, _)| n > 0));
    let mut claimed: Vec<_> = troops
        .iter()
        .filter_map(|u| match u.command() {
            Some(Command::Harvest { at, .. }) => Some(at),
            _ => None,
        })
        .collect();
    let mut searches = Vec::new();
    for u in troops {
        let unit = u.id();
        let target = enemies.iter().filter(|e| u.can_attack(e)).min_by_key(|e| {
            (
                u.firing_gap(e),
                e.weapon_damage().is_none(),
                e.building().is_none(),
                e.hp(),
                e.id(),
            )
        });
        let cmd = if let Some(e) = target.filter(|e| u.firing_gap(e) == 0) {
            Command::Attack {
                unit,
                target: e.id(),
            }
        } else if let Some(at) = base.filter(|at| u.pos().distance(*at) <= MUSTER)
            && let Some(cmd) = harvest(world, u, at, &mut claimed)
        {
            cmd
        } else if assembling
            && u.command().is_none()
            && base.is_some_and(|b| u.pos().distance(b) <= MUSTER)
        {
            continue;
        } else if let Some(e) = target {
            Command::Attack {
                unit,
                target: e.id(),
            }
        } else if matches!(u.command(), Some(Command::Move { to, .. }) if !world.explored(UCS, to))
        {
            continue;
        } else if let Some(to) = world.scout(u, Some(mission.entry()), &searches) {
            searches.push(to);
            Command::Move { unit, to }
        } else {
            continue;
        };
        if Some(cmd) != u.command() {
            orders.push(cmd);
        }
    }
    orders.truncate(ORDERS_PER_MACHINE as usize);
    orders
}

fn harvest(w: &World, u: &Unit, base: Pos, claimed: &mut Vec<Pos>) -> Option<Command> {
    if let Some(cmd @ Command::Harvest { .. }) = u.command() {
        return Some(cmd);
    }
    let at = (base.y.saturating_sub(SEAM)..=base.y + SEAM)
        .flat_map(|y| (base.x.saturating_sub(SEAM)..=base.x + SEAM).map(move |x| Pos { x, y }))
        .filter(|&at| {
            w.visible(UCS, at) && w.resources(at) > 0 && w.standable(at) && !claimed.contains(&at)
        })
        .min_by_key(|&at| (u.pos().distance(at), at.y, at.x))?;
    claimed.push(at);
    Some(Command::Harvest { unit: u.id(), at })
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::land::Land;
    use crate::session::Session;
    use crate::turns::{Host, MachineId, OrderSource};

    #[test]
    fn miners_claim_distinct_visible_ore() {
        let mut world = World::new(Land::arena(), 12);
        let base = Pos { x: 1, y: 5 };
        world.spawn_factory(UCS, base).unwrap();
        let a = world.spawn(UCS, Pos { x: 2, y: 4 }).unwrap();
        let b = world.spawn(UCS, Pos { x: 2, y: 5 }).unwrap();
        let c = world.spawn(UCS, Pos { x: 1, y: 6 }).unwrap();
        world.spawn(ED, Pos { x: 31, y: 15 }).unwrap();
        world.enable_fog().unwrap();
        let mut claimed = Vec::new();
        for id in [a, b] {
            let cmd = harvest(&world, world.unit(id).unwrap(), base, &mut claimed).unwrap();
            world.issue(UCS, cmd).unwrap();
        }
        assert_ne!(claimed[0], claimed[1]);
        assert!(claimed.iter().all(|&p| world.visible(UCS, p)));
        // A third assignment must not use the far seam across the lake.
        claimed.push(Pos { x: 4, y: 6 });
        let far = Pos { x: 9, y: 8 };
        assert!(world.resources(far) > 0 && !world.visible(UCS, far));
        assert!(harvest(&world, world.unit(c).unwrap(), base, &mut claimed).is_none());
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles and run in release mode"]
    fn installed_siege_convoy() -> std::io::Result<()> {
        use crate::archive::Archive;
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_ucsmission4")?;
        let open = Session::ucs_siege(land.clone(), &mission, &data.parameters()?, &data, 12)?;
        play(
            Session::restore(land.clone(), &open.save())?.with_fog()?,
            &land,
        )?;
        play(open, &land)
    }

    fn play(mut game: Session, land: &Land) -> std::io::Result<()> {
        use crate::objective::Objective;
        let mut carrying = false;
        let mut crossed = false;
        while !game.finished() && game.world().tick() < 120_000 {
            let Objective::Siege(g) = game.objective() else {
                unreachable!()
            };
            let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
            for p in [ED, UCS] {
                let mut source =
                    OrderSource::new(MachineId(p.0), game.next_sequences()[usize::from(p.0)])
                        .unwrap();
                let orders = siege_orders(game.world(), p, g);
                if g.goals()[1] == 1 {
                    assert!(orders.is_empty());
                }
                for cmd in orders {
                    host.submit(source.issue(cmd).unwrap()).unwrap();
                }
            }
            game.advance(host.seal().unwrap())?;
            let cargo = game.world().units().any(|u| u.cargo() != 0);
            let lower = game.world().units().any(|u| u.layer() == Layer::Tunnel);
            if !carrying && cargo || !crossed && lower {
                let checkpoint = game.save();
                game = Session::restore(land.clone(), &checkpoint)?;
                assert_eq!(game.save(), checkpoint);
                carrying |= cargo;
                crossed |= lower;
            }
        }
        let Objective::Siege(g) = game.objective() else {
            unreachable!()
        };
        eprintln!(
            "UCS4 fog={} finished at {:?} with goals {:?}",
            game.world().fog_enabled(),
            g.result_tick(),
            g.goals()
        );
        assert!(carrying && crossed && g.cleared());
        // The first arrival must leave the landing open for the column.
        assert!(
            game.world()
                .units()
                .filter(|u| u.layer() == Layer::Tunnel)
                .count()
                > 1
        );
        assert_eq!(g.outcome(), Some(true));
        Ok(())
    }
}
