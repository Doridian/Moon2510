//! Final skirmish standings derived from the same balances and roster as a save.
use super::{Player, World};

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct SkirmishResult {
    pub player: Player,
    pub team: Option<u8>,
    /// Includes eliminated players on the winning team. False for every draw.
    pub won: bool,
    /// All surviving mobile units, including builders and carriers.
    pub vehicles: u32,
    pub buildings: u32,
    /// Paid vehicles still waiting at surviving producers.
    pub queued: u32,
    /// Credits earned from ore.
    pub income: u32,
    /// Credits received from allies minus credits sent to them.
    pub gifts: i32,
    /// Purchases net of refunds, including work lost to destruction.
    pub spent: u32,
    pub credits: u32,
}

impl World {
    /// One row per participant in slot order. Only a finished skirmish can
    /// reveal the other players' wallets, queues and surviving forces.
    pub fn skirmish_results(&self) -> Option<Vec<SkirmishResult>> {
        if !(self.generic_skirmish() || self.builder_skirmish()) {
            return None;
        }
        if !self.finished() {
            return None;
        }
        let winners = self.winner().map_or(0, |winner| self.team_mask(winner));
        let mut rows = [None; 16];
        for player in self.players() {
            let slot = usize::from(player.0);
            let income = self.income(player);
            let gifts = self.teams.as_ref().map_or(0, |teams| teams.net(slot));
            let credits = self.credits(player);
            let spent = self
                .starting_credits(slot)
                .checked_add(income)?
                .checked_add_signed(gifts)?
                .checked_sub(credits)?;
            rows[slot] = Some(SkirmishResult {
                player,
                team: self.team(player),
                won: winners & player.bit().ok()? != 0,
                vehicles: 0,
                buildings: 0,
                queued: 0,
                income,
                gifts,
                spent,
                credits,
            });
        }
        for unit in self.units() {
            let row = rows[usize::from(unit.player().0)].as_mut()?;
            if unit.building().is_some() {
                row.buildings += 1;
            } else {
                row.vehicles += 1;
            }
            if let Some((count, _)) = unit.production() {
                row.queued += u32::from(count);
            }
        }
        Some(rows.into_iter().flatten().collect())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::land::Land;
    use crate::world::{Building, Combat, Command, Pos, Weapon, tests::builder_recipe};

    const RED: Player = Player(0);
    const BLUE: Player = Player(1);
    const GOLD: Player = Player(2);

    #[test]
    fn eliminated_ally_shares_victory_and_keeps_payments_but_loses_its_queue() {
        let land = Land::flat(16, 16).unwrap().with_deposit(3, 3, 37);
        let mut w = World::new(land, 12);
        let ally = w.spawn_factory(GOLD, Pos { x: 5, y: 3 }).unwrap();
        let gunner = Combat {
            weapon: Some(Weapon::test_gun()),
            ..Combat::STOCK
        };
        let enemy = w
            .spawn_profile(BLUE, Pos { x: 4, y: 3 }, gunner, 1)
            .unwrap();
        let factory = w.spawn_factory(RED, Pos { x: 3, y: 4 }).unwrap();
        let at = Pos { x: 3, y: 3 };
        let unit = w.spawn(RED, at).unwrap();
        w.set_initial_hp(ally, 1).unwrap();
        w.set_teams(&[15, 4, 15]).unwrap();
        w.enable_fog().unwrap();
        assert_eq!(w.skirmish_results(), None);

        w.issue(
            GOLD,
            Command::Give {
                to: RED,
                amount: 120,
            },
        )
        .unwrap();
        w.issue(
            RED,
            Command::Give {
                to: GOLD,
                amount: 20,
            },
        )
        .unwrap();
        w.issue(GOLD, Command::Produce { unit: ally }).unwrap();
        for _ in 0..3 {
            w.issue(RED, Command::Produce { unit: factory }).unwrap();
        }
        w.issue(RED, Command::CancelProduction { unit: factory })
            .unwrap();
        w.issue(RED, Command::Harvest { unit, at }).unwrap();
        w.issue(
            BLUE,
            Command::Attack {
                unit: enemy,
                target: ally,
            },
        )
        .unwrap();
        w.step().unwrap();
        assert!(w.unit(ally).is_none());
        w.step().unwrap();
        assert_eq!(w.income(RED), 37);
        assert_eq!(w.skirmish_results(), None);
        w.issue(
            RED,
            Command::Attack {
                unit,
                target: enemy,
            },
        )
        .unwrap();
        w.step().unwrap();

        let snapshot = w.snapshot();
        let rows = w.skirmish_results().unwrap();
        assert_eq!(w.snapshot(), snapshot);
        let restored = World::restore(w.land().clone(), &snapshot).unwrap();
        assert_eq!(restored.skirmish_results().unwrap(), rows);
        let [red, blue, gold] = rows.as_slice() else {
            panic!("expected all three slots")
        };
        assert_eq!([red.player, blue.player, gold.player], [RED, BLUE, GOLD]);
        assert_eq!(
            [red.team, blue.team, gold.team],
            [Some(15), Some(4), Some(15)]
        );
        assert!(red.won && !blue.won && gold.won);
        assert_eq!((red.vehicles, red.buildings, red.queued), (1, 1, 2));
        assert_eq!((gold.vehicles, gold.buildings, gold.queued), (0, 0, 0));
        assert_eq!(
            (red.income, red.gifts, red.spent, red.credits),
            (37, 100, 200, 437)
        );
        assert_eq!(
            (gold.income, gold.gifts, gold.spent, gold.credits),
            (0, -100, 100, 300)
        );
        assert_eq!(
            (blue.income, blue.gifts, blue.spent, blue.credits),
            (0, 0, 0, 500)
        );
    }

    #[test]
    fn refundable_sites_delay_the_draw_until_construction_finishes() {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        let red = w.spawn(RED, Pos { x: 2, y: 2 }).unwrap();
        let blue = w.spawn(BLUE, Pos { x: 12, y: 12 }).unwrap();
        let mut recipe = builder_recipe();
        recipe.vehicle.price = 1300;
        w.set_builders(recipe).unwrap();
        assert_eq!(w.skirmish_results(), None);
        for (player, unit, x) in [(RED, red, 2), (BLUE, blue, 12)] {
            w.issue(
                player,
                Command::Construct {
                    unit,
                    building: Building::Base,
                    at: Pos { x, y: x + 1 },
                },
            )
            .unwrap();
        }
        w.step().unwrap();
        assert_eq!(w.skirmish_results(), None);
        // A victory can still leave a paid site unfinished. It counts
        // toward spending, without increasing the completed building count.
        let mut winner = w.clone();
        winner.units.remove(&blue);
        let row = winner.skirmish_results().unwrap()[0];
        assert!(row.won);
        assert_eq!((row.spent, row.credits, row.buildings), (100, 1400, 0));
        w.step().unwrap();
        let rows = w.skirmish_results().unwrap();
        assert_eq!(rows.len(), 2);
        for row in rows {
            assert!(!row.won);
            assert_eq!(row.team, None);
            assert_eq!((row.vehicles, row.buildings, row.queued), (1, 1, 0));
            assert_eq!((row.spent, row.credits), (100, 1400));
        }
    }

    #[test]
    fn solo_victory_is_reported_only_in_skirmishes() {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        let target = w.spawn(RED, Pos { x: 2, y: 2 }).unwrap();
        let unit = w.spawn(BLUE, Pos { x: 3, y: 2 }).unwrap();
        w.set_initial_hp(target, 1).unwrap();
        let mut tutorial = w.clone();
        tutorial.set_tutorial_credits().unwrap();
        for game in [&mut w, &mut tutorial] {
            game.issue(BLUE, Command::Attack { unit, target }).unwrap();
            game.step().unwrap();
            assert!(game.finished());
        }
        assert_eq!(tutorial.skirmish_results(), None);
        let rows = w.skirmish_results().unwrap();
        assert!(!rows[0].won && rows[1].won);
        assert!(rows.iter().all(|row| row.team.is_none()));
    }
}
