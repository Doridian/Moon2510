//! An installed builder can inherit a factory whose current design costs
//! more than the remaining balance. Keep the selected product when affordable.
use super::{Command, ORDERS_PER_MACHINE, Player, World};

pub(super) fn fallback(
    world: &World,
    player: Player,
    budget: u32,
    commands: &mut Vec<Command>,
) -> Option<u32> {
    let selected = world.factory_choice(player)?;
    let alternate = !selected;
    let (price, _) = world.factory_choice_terms(alternate)?;
    if budget < price || budget >= world.factory_choice_terms(selected)?.0 {
        return None;
    }
    let factory = world
        .units()
        .find(|u| u.player() == player && u.is_factory())?;
    let unit = factory.id();
    if factory.production() != Some((0, 0)) || !world.powered(unit) {
        return None;
    }
    // The takeover already stops sales. Save the credits until the next
    // turn confirms that the factory is idle, including inherited repeat.
    if factory.sale_ticks().is_none() && commands.len() + 2 <= ORDERS_PER_MACHINE as usize {
        if world.repeat_production(unit) {
            commands.push(Command::RepeatProduction {
                unit,
                enabled: false,
            });
        } else {
            commands.push(Command::FactoryDesign { unit, alternate });
            commands.push(Command::Produce { unit });
        }
    }
    // The ordinary purchase loop still sees the unaffordable old design.
    Some(price)
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::skirmish::bot;
    use crate::world::{Building, Pos, UnitId, split_builder_opening};

    const OWNER: Player = Player(0);

    fn factory() -> (World, UnitId) {
        let mut w = split_builder_opening(0b010)
            .with_teams(&[0, 0, 1])
            .unwrap()
            .world()
            .clone();
        let unit = w.unit_at(Pos { x: 3, y: 6 }).unwrap().id();
        for (building, x) in [(Building::PowerPlant, 2), (Building::Factory, 4)] {
            let at = Pos { x, y: 6 };
            w.issue(OWNER, Command::Construct { unit, building, at })
                .unwrap();
            for _ in 0..w.construction_ticks(building).unwrap() {
                w.step().unwrap();
            }
        }
        let site = w.unit_at(Pos { x: 4, y: 6 }).unwrap().id();
        (w, site)
    }

    fn leave(w: &mut World, credits: u32) {
        let amount = w.credits(OWNER) - credits;
        w.issue(
            OWNER,
            Command::Give {
                to: Player(1),
                amount,
            },
        )
        .unwrap();
    }

    #[test]
    fn reserve_last_affordable_tank_before_builder_spending() {
        let (mut w, unit) = factory();
        let buy = Command::Produce { unit };
        let select = Command::FactoryDesign {
            unit,
            alternate: true,
        };
        let funded = bot(&w, OWNER);
        assert!(funded.contains(&buy));
        assert!(!funded.contains(&select));
        let mut short = w.clone();
        leave(&mut short, 72);
        let orders = bot(&short, OWNER);
        assert!(!orders.contains(&select) && !orders.contains(&buy));

        leave(&mut w, 73);
        let orders = bot(&w, OWNER);
        assert_eq!(orders, [select, buy]);
        for cmd in orders {
            w.issue(OWNER, cmd).unwrap();
        }
        assert_eq!(w.credits(OWNER), 0);
        assert_eq!(w.factory_choice(OWNER), Some(true));
        assert_eq!(w.unit(unit).unwrap().production(), Some((1, 321)));
    }

    #[test]
    fn wait_for_paid_queue_repeat_and_sale_before_switching() {
        let (mut w, unit) = factory();
        let mut paid = w.clone();
        paid.issue(OWNER, Command::Produce { unit }).unwrap();
        leave(&mut paid, 73);
        assert!(
            !bot(&paid, OWNER)
                .iter()
                .any(|cmd| matches!(cmd, Command::FactoryDesign { .. }))
        );

        leave(&mut w, 73);
        for (start, stop) in [
            (
                Command::RepeatProduction {
                    unit,
                    enabled: true,
                },
                Command::RepeatProduction {
                    unit,
                    enabled: false,
                },
            ),
            (
                Command::Sell {
                    unit,
                    enabled: true,
                },
                Command::Sell {
                    unit,
                    enabled: false,
                },
            ),
        ] {
            let mut busy = w.clone();
            busy.issue(OWNER, start).unwrap();
            assert_eq!(bot(&busy, OWNER), [stop]);
            busy.issue(OWNER, stop).unwrap();
            busy.step().unwrap();
            assert_eq!(
                bot(&busy, OWNER),
                [
                    Command::FactoryDesign {
                        unit,
                        alternate: true
                    },
                    Command::Produce { unit }
                ]
            );
        }
    }
}
