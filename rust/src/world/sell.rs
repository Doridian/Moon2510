//! Selling a completed building takes time. A fatal hit on the last tick
//! destroys it before the owner can collect the refund.
use super::{Error, Player, Role, Unit, UnitId, World};

pub(super) const SALE_TICKS: u8 = 100;

impl Unit {
    /// Ticks until the pending sale completes, including the payment tick.
    pub fn sale_ticks(&self) -> Option<u8> {
        (self.sell_ticks != 0).then_some(self.sell_ticks)
    }
}

impl World {
    /// Half the plan price, rounded down. A busy producer still has a price.
    pub fn sale_price(&self, id: UnitId) -> Option<u32> {
        if !self.builder_skirmish() {
            return None;
        }
        let kind = self.switchable_building(id)?.building()?;
        Some(self.construction_cost(kind)? / 2)
    }

    pub(super) fn set_sale(
        &mut self,
        player: Player,
        id: UnitId,
        enabled: bool,
    ) -> Result<(), Error> {
        let eligible = self.sale_price(id).is_some();
        let unit = self.units.get_mut(&id).ok_or(Error::UnknownUnit)?;
        if unit.player != player {
            return Err(Error::WrongOwner);
        }
        if !eligible {
            return Err(Error::WrongUnitType);
        }
        if !enabled {
            unit.sell_ticks = 0;
        } else if unit.sell_ticks == 0 {
            if matches!(&unit.role, Role::Producer(_, q, _) if q.queued != 0 || q.repeat) {
                return Err(Error::Busy);
            }
            unit.sell_ticks = SALE_TICKS;
            unit.check = None;
        }
        Ok(())
    }

    // The final armed vehicle can die while the last buildings on one
    // side are being sold. Let that countdown settle before declaring a draw.
    pub(super) fn sale_can_eliminate_side(&self) -> bool {
        let mut selling = 0u16;
        let mut staying = 0u16;
        for unit in self.units() {
            if unit.sell_ticks > 0 {
                selling |= self.team_mask(unit.player);
            } else {
                staying |= self.team_mask(unit.player);
            }
        }
        selling & !staying != 0
    }

    /// Run after damage and before normal casualty and order cleanup.
    pub(super) fn tick_sales(&mut self) {
        if !self.builder_skirmish() {
            return;
        }
        let recipe = self.recipe.as_ref().expect("builder skirmish recipe");
        for unit in self.units.values_mut() {
            if unit.hp == 0 || unit.sell_ticks == 0 {
                continue;
            }
            unit.sell_ticks -= 1;
            if unit.sell_ticks == 0 {
                let kind = unit.building().expect("only buildings can be sold");
                let slot = usize::from(unit.player.0);
                let plan = if kind == super::Building::Tower {
                    self.tower.expect("installed tower")
                } else {
                    recipe.plan(kind)
                };
                self.credits[slot] += plan.price / 2;
                self.accounts[slot].sold[kind as usize] += 1;
                unit.hp = 0;
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::world::{Building, Command, Destruction, Land, Layer, Pos, tests::builder_recipe};

    const RED: Player = Player(0);
    const BLUE: Player = Player(1);

    fn p(x: u16, y: u16) -> Pos {
        Pos { x, y }
    }

    fn opening() -> World {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        w.spawn(RED, p(4, 4)).unwrap();
        w.spawn(BLUE, p(6, 4)).unwrap();
        let mut recipe = builder_recipe();
        recipe.buildings[Building::Mine as usize].price = 347;
        w.set_builders(recipe).unwrap();
        w
    }

    fn advance(w: &mut World, ticks: u8) {
        for _ in 0..ticks {
            w.step().unwrap();
        }
    }

    fn build(w: &mut World, player: Player, building: Building, at: Pos) -> UnitId {
        let unit = w
            .units()
            .find(|u| u.player() == player && u.is_builder())
            .unwrap()
            .id();
        w.issue(player, Command::Construct { unit, building, at })
            .unwrap();
        advance(w, 2);
        w.unit_at(at).unwrap().id()
    }

    fn sell(unit: UnitId, enabled: bool) -> Command {
        Command::Sell { unit, enabled }
    }

    fn restore(w: &World) -> World {
        let saved = w.snapshot();
        let restored = World::restore(w.land().clone(), &saved).unwrap();
        assert_eq!(restored.snapshot(), saved);
        restored
    }

    #[test]
    fn disabled_site_can_cancel_on_the_last_tick_and_restart_for_half_price() {
        let mut w = opening();
        let at = p(3, 4);
        let mine = build(&mut w, RED, Building::Mine, at);
        w.issue(
            RED,
            Command::Power {
                unit: mine,
                enabled: false,
            },
        )
        .unwrap();
        assert_eq!(w.sale_price(mine), Some(173));
        let paid = w.credits(RED);
        let before = w.snapshot();
        w.issue(RED, sell(mine, true)).unwrap();
        assert_eq!(w.unit(mine).unwrap().sale_ticks(), Some(100));
        w.issue(RED, sell(mine, false)).unwrap();
        assert_eq!(w.snapshot(), before);
        w.issue(RED, sell(mine, true)).unwrap();
        advance(&mut w, 99);
        let mut w = restore(&w);
        w.issue(RED, sell(mine, true)).unwrap();
        assert_eq!(w.unit(mine).unwrap().sale_ticks(), Some(1));
        w.issue(RED, sell(mine, false)).unwrap();
        w.step().unwrap();
        assert_eq!(w.unit(mine).unwrap().sale_ticks(), None);
        assert!(!w.power_enabled(mine));
        assert_eq!(w.credits(RED), paid);

        w.issue(RED, sell(mine, true)).unwrap();
        advance(&mut w, 99);
        assert_eq!(w.unit_at(at).unwrap().id(), mine);
        assert_eq!(w.credits(RED), paid);
        let mut resumed = restore(&w);
        for game in [&mut w, &mut resumed] {
            game.step().unwrap();
            assert!(game.unit_at(at).is_none());
            assert_eq!(game.sale_price(mine), None);
            assert_eq!(game.credits(RED), paid + 173);
            assert_eq!(game.income(RED), 0);
            assert_eq!(game.accounts[0].sold[Building::Mine as usize], 1);
        }
        assert_eq!(w.snapshot(), resumed.snapshot());
        let mut w = restore(&w);
        let rebuilt = build(&mut w, RED, Building::Mine, at);
        assert_ne!(rebuilt, mine);
        assert!(w.power_enabled(rebuilt));
        assert_eq!(w.unit(rebuilt).unwrap().sale_ticks(), None);
        w.issue(RED, sell(rebuilt, true)).unwrap();
        advance(&mut w, 100);
        // Round down each sale independently, including after rebuilding.
        assert_eq!(restore(&w).credits(RED), 1500 - 2 * (347 - 173));
    }

    #[test]
    fn producers_require_an_empty_queue_and_repeat_off_until_cancelled() {
        let mut w = opening();
        build(&mut w, RED, Building::PowerPlant, p(3, 4));
        let unit = build(&mut w, RED, Building::Base, p(4, 3));
        let buy = Command::Produce { unit };
        let repeat = |enabled| Command::RepeatProduction { unit, enabled };
        w.issue(RED, buy).unwrap();
        assert_eq!(w.sale_price(unit), Some(50));
        let before = w.snapshot();
        assert_eq!(w.issue(RED, sell(unit, true)), Err(Error::Busy));
        assert_eq!(w.snapshot(), before);
        w.issue(RED, Command::CancelProduction { unit }).unwrap();
        w.issue(RED, repeat(true)).unwrap();
        assert_eq!(w.issue(RED, sell(unit, true)), Err(Error::Busy));
        assert!(w.repeat_production(unit));
        w.issue(RED, repeat(false)).unwrap();
        w.issue(RED, sell(unit, true)).unwrap();
        let before = w.snapshot();
        assert_eq!(w.issue(RED, buy), Err(Error::Busy));
        assert_eq!(w.issue(RED, repeat(true)), Err(Error::Busy));
        assert_eq!(w.snapshot(), before);
        w.issue(RED, sell(unit, false)).unwrap();
        w.issue(RED, buy).unwrap();
        advance(&mut w, 2);
        assert!(restore(&w).units().any(Unit::is_carrier));
    }

    #[test]
    fn lethal_hit_on_payment_tick_forfeits_the_sale() {
        let mut w = opening();
        build(&mut w, RED, Building::PowerPlant, p(3, 4));
        let unit = build(&mut w, RED, Building::Factory, p(4, 3));
        w.issue(RED, Command::Produce { unit }).unwrap();
        advance(&mut w, 2);
        let tank = w
            .units()
            .find(|u| u.weapon_damage().is_some())
            .unwrap()
            .id();
        let target = build(&mut w, BLUE, Building::PowerPlant, p(6, 3));
        w.issue(BLUE, sell(target, true)).unwrap();
        advance(&mut w, 99);
        assert_eq!(w.unit(target).unwrap().sale_ticks(), Some(1));
        let mut sold = restore(&w);
        w.issue(RED, Command::Attack { unit: tank, target })
            .unwrap();
        for (game, credits, sales) in [(&mut w, 1400, 0), (&mut sold, 1450, 1)] {
            game.step().unwrap();
            if sales == 0 {
                assert_eq!(
                    game.destructions(),
                    &[Destruction {
                        id: target,
                        layer: Layer::Surface,
                        tile: p(6, 3),
                        airborne: false
                    }]
                );
            } else {
                assert!(game.destructions().is_empty());
            }
            let restored = restore(game);
            assert!(restored.destructions().is_empty());
            assert!(restored.unit(target).is_none());
            assert_eq!(restored.credits(BLUE), credits);
            assert_eq!(
                restored.accounts[1].sold[Building::PowerPlant as usize],
                sales
            );
        }
    }

    #[test]
    fn only_owned_completed_builder_sites_have_a_sale_price() {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        let arena = w.spawn_factory(RED, p(4, 4)).unwrap();
        assert_eq!(w.sale_price(arena), None);
        assert_eq!(w.issue(RED, sell(arena, true)), Err(Error::WrongUnitType));
        let mut w = opening();
        let builder = w.unit_at(p(4, 4)).unwrap().id();
        let plant = build(&mut w, RED, Building::PowerPlant, p(3, 4));
        assert_eq!(w.sale_price(builder), None);
        let before = w.snapshot();
        assert_eq!(w.issue(RED, sell(builder, true)), Err(Error::WrongUnitType));
        assert_eq!(w.issue(BLUE, sell(plant, true)), Err(Error::WrongOwner));
        assert_eq!(
            w.issue(RED, sell(UnitId::new(90).unwrap(), true)),
            Err(Error::UnknownUnit)
        );
        assert_eq!(w.snapshot(), before);
    }

    #[test]
    fn parallel_sales_cannot_explain_lost_orders_or_overlap_a_replacement() {
        let mut w = opening();
        let plant = build(&mut w, RED, Building::PowerPlant, p(3, 4));
        w.issue(RED, sell(plant, true)).unwrap();
        let base = build(&mut w, RED, Building::Base, p(4, 3));
        w.issue(RED, sell(base, true)).unwrap();
        advance(&mut w, 98);
        let mut w = restore(&w);
        assert!(w.unit(plant).is_none());
        assert_eq!(w.unit(base).unwrap().sale_ticks(), Some(2));
        let mut forged = w.clone();
        forged.accounts[0].sold[Building::Base as usize] = 1;
        forged.credits[0] += 50;
        assert!(World::restore(w.land().clone(), &forged.snapshot()).is_err());
        advance(&mut w, 2);
        let mut w = restore(&w);
        assert_eq!(w.credits(RED), 1400);
        let mut forged = w.clone();
        forged.accounts[0].production[1].paid += 1;
        forged.credits[0] -= 50;
        assert!(World::restore(w.land().clone(), &forged.snapshot()).is_err());
        // Two rounds of construction and sale of the same kind take at
        // least 204 ticks. The two distinct sites above could overlap.
        let replacement = build(&mut w, RED, Building::PowerPlant, p(3, 4));
        w.issue(RED, sell(replacement, true)).unwrap();
        advance(&mut w, 100);
        let mut forged = restore(&w);
        forged.tick = 203;
        assert!(World::restore(w.land().clone(), &forged.snapshot()).is_err());
    }
}
