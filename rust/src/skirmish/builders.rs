//! Builder skirmishes with either self-contained rules or an installed ED recipe.
mod installed;
use super::{Land, Player, Pos, Session, World, invalid, io};
use crate::world::{Building, Combat, Plan, Product, Recipe, Weapon};
pub use installed::installed_builders;

fn hull(max_hp: u16, sight: u8) -> Combat {
    Combat {
        travel: crate::world::Travel::Instant,
        max_hp,
        armor: 0,
        sight,
        max_temperature: 0,
        electronics: None,
        shield: None,
        weapon: None,
    }
}

fn recipe() -> Recipe {
    let buildings = Building::ALL.map(|kind| {
        let (price, ticks, demand) = match kind {
            Building::PowerPlant => (100, 20, 0),
            Building::Base => (120, 20, 20),
            Building::Mine => (90, 15, 20),
            Building::LandingZone | Building::Harbor | Building::Tower => {
                unreachable!("outside standard recipe")
            }
            Building::Refinery => (90, 15, 20),
            Building::Factory => (200, 30, 40),
        };
        Plan {
            footprint: crate::mesh::Footprint::SINGLE,
            combat: hull(220, 2),
            price,
            ticks,
            demand,
        }
    });
    Recipe {
        buildings,
        carrier: Product {
            combat: hull(70, 2),
            price: 75,
            ticks: 25,
        },
        vehicle: Product {
            combat: Combat {
                weapon: Some(Weapon {
                    rounds: 1,
                    effect: crate::world::Effect::Direct,
                    burst_hold: None,
                    magazine: None,
                    damage: 18,
                    range: 4.into(),
                    delay: 5,
                    harm: 2,
                }),
                ..hull(100, 3)
            },
            price: 150,
            ticks: 40,
        },
        capacity: 100,
        reach: 8,
    }
}

pub fn builders(players: u8, seed: u64) -> io::Result<Session> {
    if !(2..=4).contains(&players) {
        return Err(invalid("builder skirmishes need 2 to 4 players"));
    }
    let mut world = World::new(Land::basin(), seed);
    for (slot, (x, y)) in [(9, 9), (54, 54), (54, 9), (9, 54)]
        .into_iter()
        .take(usize::from(players))
        .enumerate()
    {
        world
            .spawn(Player(slot as u8), Pos { x, y })
            .map_err(|e| invalid(e.to_string()))?;
    }
    world
        .set_builders(recipe())
        .map_err(|e| invalid(e.to_string()))?;
    Session::new(world, players)
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::skirmish::bot;
    use crate::turns::{Host, MachineId, OrderNo, OrderSource};
    use crate::world::Command;

    // Two equal bots trade tank for tank until the ore is gone. Each used to
    // sit on 120 credits with a spent mine, and the match never ended.
    #[test]
    fn broke_bots_sell_spent_sites_and_the_match_ends() {
        let mut w = builders(2, 12).unwrap().world().clone();
        let mut sold = 0;
        while !w.finished() {
            assert!(
                w.tick() < 20_000,
                "stalled with {} units",
                w.units().count()
            );
            for player in [Player(0), Player(1)] {
                let orders = bot(&w, player);
                // A new pilot has to come to the same decision.
                let restored = World::restore(w.land().clone(), &w.snapshot()).unwrap();
                assert_eq!(bot(&restored, player), orders);
                for order in orders {
                    sold += u32::from(matches!(order, Command::Sell { enabled: true, .. }));
                    w.issue(player, order).unwrap();
                }
            }
            for _ in 0..crate::session::TICKS_PER_TURN {
                w.step().unwrap();
            }
        }
        assert!(sold > 0);
    }

    #[test]
    fn builder_bots_keep_searching_an_explored_map() {
        let game = builders(2, 12).unwrap().with_fog().unwrap();
        let mut w = game.world().clone();
        let player = Player(1);
        let tank = loop {
            assert!(w.tick() < 5000, "the bot never built a tank");
            for order in bot(&w, player) {
                w.issue(player, order).unwrap();
            }
            for _ in 0..crate::session::TICKS_PER_TURN {
                w.step().unwrap();
            }
            if let Some(u) = w.units().find(|u| {
                u.player() == player && u.building().is_none() && u.weapon_damage().is_some()
            }) {
                break u.id();
            }
        };
        w.show_player_area(Pos { x: 32, y: 32 }, 64);
        w.issue(player, Command::Stop { unit: tank }).unwrap();
        while !w.tick().is_multiple_of(100) {
            w.step().unwrap();
        }
        assert!(
            bot(&w, player)
                .iter()
                .any(|c| matches!(c, Command::Move { unit, .. } if *unit == tank))
        );
    }

    #[test]
    fn takeover_stops_own_sales_before_production_and_power_restoration() {
        let mut w = builders(2, 12).unwrap().world().clone();
        let player = Player(0);
        let unit = w.units().find(|u| u.player() == player).unwrap().id();
        let [plant, factory] = [
            (Building::PowerPlant, Pos { x: 9, y: 8 }),
            (Building::Factory, Pos { x: 10, y: 9 }),
        ]
        .map(|(building, at)| {
            w.issue(player, Command::Construct { unit, at, building })
                .unwrap();
            for _ in 0..w.construction_ticks(building).unwrap() {
                w.step().unwrap();
            }
            w.units()
                .find(|u| u.building() == Some(building))
                .unwrap()
                .id()
        });
        w.issue(player, Command::PauseProduction { paused: true })
            .unwrap();
        for powered in [true, false] {
            let mut game = w.clone();
            if !powered {
                game.issue(
                    player,
                    Command::Power {
                        unit: plant,
                        enabled: false,
                    },
                )
                .unwrap();
            }
            for unit in [factory, plant] {
                game.issue(
                    player,
                    Command::Sell {
                        unit,
                        enabled: true,
                    },
                )
                .unwrap();
            }
            game.step().unwrap();
            assert!(
                !bot(&game, Player(1))
                    .iter()
                    .any(|c| matches!(c, Command::Sell { .. }))
            );
            let orders = bot(&game, player);
            assert!(
                orders.starts_with(&[plant, factory].map(|unit| Command::Sell {
                    unit,
                    enabled: false
                }))
            );
            let produce = Command::Produce { unit: factory };
            assert_eq!(orders.contains(&produce), powered);
            for order in orders {
                game.issue(player, order).unwrap();
            }
            for site in [plant, factory] {
                assert_eq!(game.unit(site).unwrap().sale_ticks(), None);
            }
            assert!(!game.production_paused(player));
            assert!(game.powered(factory));
            for _ in 0..crate::session::TICKS_PER_TURN {
                game.step().unwrap();
            }
            let next = bot(&game, player);
            assert!(!next.iter().any(|c| matches!(c, Command::Sell { .. })));
            assert_eq!(next.contains(&produce), !powered);
            for order in next {
                game.issue(player, order).unwrap();
            }
            for _ in 0..game.vehicle_ticks(factory) {
                game.step().unwrap();
            }
            assert!(
                game.units().any(|u| u.player() == player
                    && !u.is_builder()
                    && u.weapon_damage().is_some())
            );
        }
    }

    #[test]
    fn allied_builders_supply_their_own_bases_and_attack_the_opposing_team() {
        let teams = [0, 1, 0];
        let mut game = builders(3, 12).unwrap().with_teams(&teams).unwrap();
        let mut host = Host::new(3).unwrap();
        let mut sources: Vec<_> = (0..3)
            .map(|i| OrderSource::new(MachineId(i), OrderNo(0)).unwrap())
            .collect();
        let mut attacked = [false; 3];
        for _ in 0..30 {
            let world = game.world();
            for (slot, source) in sources.iter_mut().enumerate() {
                let player = Player(slot as u8);
                for cmd in bot(world, player) {
                    if let Command::Attack { unit, target } = cmd {
                        assert_eq!(world.unit(unit).unwrap().player(), player);
                        let other = world.unit(target).unwrap().player();
                        assert_ne!(teams[slot], teams[usize::from(other.0)]);
                        attacked[slot] = true;
                    }
                    host.submit(source.issue(cmd).unwrap()).unwrap();
                }
            }
            game.advance(host.seal().unwrap()).unwrap();
        }
        assert_eq!(attacked, [true; 3]);
        for player in game.world().players() {
            assert!(game.world().income(player) > 0);
        }
    }

    #[test]
    fn every_player_has_independent_construction_income_and_fog() {
        for count in [1, 5, 16] {
            assert!(builders(count, 0).is_err());
        }
        let mut game = builders(4, 12).unwrap().with_fog().unwrap();
        let mut host = Host::new(4).unwrap();
        let mut sources: Vec<_> = (0..4)
            .map(|i| OrderSource::new(MachineId(i), OrderNo(0)).unwrap())
            .collect();
        let mut history = [false; 4];
        for _ in 0..30 {
            let world = game.world();
            for (id, source) in sources.iter_mut().enumerate() {
                let player = Player(id as u8);
                for cmd in bot(world, player) {
                    host.submit(source.issue(cmd).unwrap()).unwrap();
                }
                history[id] |= world
                    .units()
                    .any(|u| u.player() == player && u.cargo() != 0);
            }
            let mut restored = Session::restore(Land::basin(), &game.save()).unwrap();
            let turn = host.seal().unwrap();
            assert_eq!(
                game.advance(turn.clone()).unwrap(),
                restored.advance(turn).unwrap()
            );
            assert_eq!(game.save(), restored.save());
        }
        assert_eq!(history, [true; 4]);
        let w = game.world();
        for player in w.players() {
            let owned = || w.units().filter(|u| u.player() == player);
            assert_eq!(owned().filter(|u| u.building().is_some()).count(), 5);
            assert_eq!(w.spare_power(player), Some(0));
            assert_eq!(owned().filter(|u| u.is_carrier()).count(), 2);
            assert!(owned().any(|u| u.weapon_damage().is_some()));
            assert!(w.income(player) > 0);
            let unit = owned().find(|u| u.is_carrier()).unwrap().id();
            let enemy = w
                .units()
                .find(|u| u.player() != player && u.building() == Some(Building::Mine))
                .unwrap();
            assert!(!w.visible(player, enemy.pos()));
            let mut preview = w.clone();
            assert!(
                preview
                    .issue(
                        player,
                        Command::Harvest {
                            unit,
                            at: enemy.pos()
                        }
                    )
                    .is_err()
            );
            assert_eq!(preview.snapshot(), w.snapshot());
        }
    }

    #[test]
    fn starting_corners_share_a_rotation_and_their_ore_budget() {
        let land = Land::basin();
        let mut ore = 0;
        for y in 0..32 {
            for x in 0..32 {
                let p = land.point(x, y).unwrap();
                assert_eq!(Some(p), land.point(63 - y, x));
                if x < 16 && y < 16 {
                    ore += u32::from(p.resources);
                }
            }
        }
        assert_eq!(ore, 9 * 180);
    }
}
