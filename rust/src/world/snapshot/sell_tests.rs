use super::*;
use crate::world::{Command, tests::builder_recipe};

const OWNER: Player = Player(0);
const FACTORY: Pos = Pos { x: 4, y: 3 };

fn round_trip(w: &World) -> World {
    let bytes = w.snapshot();
    let restored = World::restore(w.land().clone(), &bytes).unwrap();
    assert_eq!(restored.snapshot(), bytes);
    restored
}

fn reject(w: &World, bytes: &[u8]) {
    assert!(matches!(
        World::restore(w.land().clone(), bytes),
        Err(Error::InvalidSnapshot)
    ));
}

fn build(w: &mut World, unit: UnitId, building: Building, at: Pos) -> UnitId {
    w.issue(OWNER, Command::Construct { unit, building, at })
        .unwrap();
    for _ in 0..w.construction_ticks(building).unwrap() {
        w.step().unwrap();
    }
    w.unit_at(at).unwrap().id()
}

fn industry(installed: bool) -> (World, UnitId, UnitId) {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let builder = w.spawn(OWNER, Pos { x: 4, y: 4 }).unwrap();
    w.spawn(Player(1), Pos { x: 12, y: 12 }).unwrap();
    let mut recipe = builder_recipe();
    recipe.buildings[Building::Factory as usize].price = 101;
    if installed {
        w.set_installed_builders(recipe).unwrap();
    } else {
        w.set_builders(recipe).unwrap();
    }
    build(&mut w, builder, Building::PowerPlant, Pos { x: 3, y: 4 });
    let factory = build(&mut w, builder, Building::Factory, FACTORY);
    (w, builder, factory)
}

#[test]
fn restored_sale_refunds_once_and_rounds_each_replacement_down() {
    for installed in [false, true] {
        let (mut w, builder, mut unit) = industry(installed);
        for count in 1..=2 {
            if count == 2 {
                unit = build(&mut w, builder, Building::Factory, FACTORY);
            }
            let before = w.credits(OWNER);
            w.issue(
                OWNER,
                Command::Sell {
                    unit,
                    enabled: true,
                },
            )
            .unwrap();
            let mut resumed = round_trip(&w);
            for left in (1..=SALE_TICKS).rev() {
                if left == SALE_TICKS / 2 || left == 1 {
                    resumed = round_trip(&resumed);
                }
                assert_eq!(resumed.unit(unit).unwrap().sale_ticks(), Some(left));
                assert_eq!(resumed.credits(OWNER), before);
                resumed.step().unwrap();
                w.step().unwrap();
            }
            assert!(resumed.unit(unit).is_none());
            assert_eq!(resumed.credits(OWNER), before + 50);
            assert_eq!(resumed.accounts[0].sold[Building::Factory as usize], count);
            w = round_trip(&w);
            assert_eq!(w.snapshot(), resumed.snapshot());
        }
        // Rounding after adding both prices would overpay one credit.
        w.credits[0] += 1;
        reject(&w, &w.snapshot());
    }
}

#[test]
fn only_one_nonzero_in_range_countdown_may_prefix_a_role() {
    let (mut w, _, unit) = industry(false);
    let initial = w.snapshot();
    w.issue(
        OWNER,
        Command::Sell {
            unit,
            enabled: true,
        },
    )
    .unwrap();
    let mut selling = w.snapshot();
    assert_eq!(selling.len(), initial.len() + 1);
    let prefix = initial
        .iter()
        .zip(&selling)
        .position(|(a, b)| a != b)
        .unwrap();
    assert_eq!(selling[prefix], SELLING | SALE_TICKS);
    for ticks in [0, SALE_TICKS + 1, 127] {
        selling[prefix] = SELLING | ticks;
        reject(&w, &selling);
    }
    selling[prefix] = SELLING | SALE_TICKS;
    selling.insert(prefix, SELLING | SALE_TICKS);
    reject(&w, &selling);
    w.issue(
        OWNER,
        Command::Sell {
            unit,
            enabled: false,
        },
    )
    .unwrap();
    assert_eq!(w.snapshot(), initial);
}

fn reject_forced_sale(w: &World, id: UnitId) {
    let mut forged = round_trip(w);
    forged.units.get_mut(&id).unwrap().sell_ticks = SALE_TICKS;
    reject(w, &forged.snapshot());
}

#[test]
fn selling_requires_a_switchable_building_without_paid_or_repeating_work() {
    let (w, builder, unit) = industry(false);
    reject_forced_sale(&w, builder);
    for order in [
        Command::Produce { unit },
        Command::RepeatProduction {
            unit,
            enabled: true,
        },
    ] {
        let mut busy = w.clone();
        busy.issue(OWNER, order).unwrap();
        reject_forced_sale(&busy, unit);
    }
    let mut other = World::new(Land::flat(16, 16).unwrap(), 12);
    let factory = other.spawn_factory(OWNER, FACTORY).unwrap();
    other
        .spawn_factory(Player(1), Pos { x: 12, y: 12 })
        .unwrap();
    reject_forced_sale(&other, factory);
    other.set_tutorial_credits().unwrap();
    reject_forced_sale(&other, factory);
}

#[test]
fn optional_sale_ledger_cannot_be_empty_or_truncated() {
    let (mut w, _, _) = industry(false);
    let initial = w.snapshot();
    w.accounts[0].sold[Building::Factory as usize] = 1;
    let mut extended = w.snapshot();
    let status = initial
        .iter()
        .zip(&extended)
        .position(|(a, b)| a != b)
        .unwrap();
    let end = status + 1 + Building::ALL.len() * 4;
    assert_eq!(extended[status], HAS_SALES);
    assert_eq!(extended.len(), initial.len() + Building::ALL.len() * 4);
    reject(&w, &extended[..end - 1]);
    extended[status + 1..end].fill(0);
    reject(&w, &extended);
}
