use super::*;
use crate::world::tests::builder_recipe;

const LAST: Player = Player(15);

fn lobby(land: Land, players: u8) -> World {
    let mut w = World::new(land, 12);
    for slot in 0..players {
        let at = Pos {
            x: 3 + 3 * u16::from(slot % 4),
            y: 3 + 3 * u16::from(slot / 4),
        };
        w.spawn(Player(slot), at).unwrap();
    }
    w
}

fn restored(w: &World) -> World {
    let bytes = w.snapshot();
    let copy = World::restore(w.land().clone(), &bytes).unwrap();
    assert_eq!(copy.snapshot(), bytes);
    copy
}

#[track_caller]
fn reject(w: &World, change: impl FnOnce(&mut World)) {
    let mut forged = w.clone();
    change(&mut forged);
    assert!(matches!(
        World::restore(w.land().clone(), &forged.snapshot()),
        Err(Error::InvalidSnapshot)
    ));
}

#[test]
fn only_installed_builders_accept_five_to_sixteen_contiguous_owners() {
    let recipe = builder_recipe();
    for n in 2..=16 {
        let mut w = lobby(Land::flat(16, 16).unwrap(), n);
        assert_eq!(w.clone().set_builders(recipe).is_ok(), n <= 4);
        w.set_installed_builders(recipe).unwrap();
        let copy = restored(&w);
        assert_eq!(copy.participants, u16::MAX >> (16 - n));
        assert_eq!(
            copy.units().filter(|u| u.is_builder()).count(),
            usize::from(n)
        );
        for p in copy.players() {
            assert_eq!(copy.credits(p), 20_000);
            assert_eq!(copy.recipe_for(p), Some(&recipe));
        }
        if n > 4 {
            reject(&w, |w| {
                w.scenario = Scenario::Builders;
                w.credits[..usize::from(n)].fill(1500);
            });
        }
    }
    // A hole below the top slot is invalid, even with matching units,
    // accounts, and balances for every set bit.
    let skip_seven = |w: &mut World| {
        w.units
            .values_mut()
            .find(|u| u.player == Player(7))
            .unwrap()
            .player = LAST;
        w.participants ^= (1 << 7) | (1 << 15);
        w.credits.swap(7, 15);
    };
    let mut w = lobby(Land::flat(16, 16).unwrap(), 15);
    let mut sparse = w.clone();
    skip_seven(&mut sparse);
    assert_eq!(
        sparse.set_installed_builders(recipe),
        Err(Error::InvalidProfile)
    );
    w.set_installed_builders(recipe).unwrap();
    reject(&w, skip_seven);
}

fn build(w: &mut World, building: Building, at: Pos) -> UnitId {
    let unit = w.unit_at(Pos { x: 12, y: 12 }).unwrap().id();
    w.issue(LAST, Command::Construct { unit, building, at })
        .unwrap();
    w.step().unwrap();
    *w = restored(w);
    w.step().unwrap();
    w.unit_at(at).unwrap().id()
}

#[test]
fn last_slot_preserves_typed_receipts_transfers_and_orders() {
    let mut w = lobby(Land::flat(16, 16).unwrap(), 16);
    w.set_installed_builders(builder_recipe()).unwrap();
    let teams: [u8; 16] = std::array::from_fn(|i| (i % 2) as u8);
    w.set_teams(&teams).unwrap();
    w.enable_fog().unwrap();
    w.issue(
        Player(1),
        Command::Give {
            to: LAST,
            amount: 37,
        },
    )
    .unwrap();
    let plant = build(&mut w, Building::PowerPlant, Pos { x: 11, y: 12 });
    let factory = build(&mut w, Building::Factory, Pos { x: 12, y: 11 });
    let base = build(&mut w, Building::Base, Pos { x: 13, y: 12 });
    assert_eq!(w.spare_power(LAST), Some(40));
    w.issue(LAST, Command::GuardIdle { enabled: true }).unwrap();
    w.issue(LAST, Command::PauseProduction { paused: true })
        .unwrap();
    w = restored(&w);
    assert!(w.production_paused(LAST) && w.guard_idle(LAST));
    w.issue(LAST, Command::GuardIdle { enabled: false })
        .unwrap();
    w.issue(LAST, Command::PauseProduction { paused: false })
        .unwrap();
    for unit in [factory, base] {
        w.issue(LAST, Command::Produce { unit }).unwrap();
    }
    w.step().unwrap();
    w = restored(&w);
    assert_eq!(w.credits(LAST), 20_000 + 37 - 300 - 1050 - 50);
    reject(&w, |w| w.accounts.swap(15, 7));
    reject(&w, |w| w.accounts[15].production[1].paid = 0);
    reject(&w, |w| w.accounts[15].production[0].launched = 1);
    w.step().unwrap();
    assert!(w.units().any(|u| u.player == LAST && u.is_carrier()));
    assert!(
        w.units()
            .any(|u| u.player == LAST && u.weapon_damage().is_some())
    );
    w.issue(
        LAST,
        Command::Sell {
            unit: plant,
            enabled: true,
        },
    )
    .unwrap();
    for _ in 0..sell::SALE_TICKS {
        w.step().unwrap();
    }
    let copy = restored(&w);
    assert_eq!(copy.credits(LAST), 20_000 + 37 - 300 - 1050);
    assert!(!copy.powered(factory));
    reject(&copy, |w| {
        w.accounts[15].sold[Building::PowerPlant as usize] = 0
    });
}

#[test]
fn fifteen_allied_builders_cannot_spend_one_deposit_twice() {
    let mut recipe = builder_recipe();
    recipe.vehicle.price = 300_000;
    for (ore, possible) in [(0, false), (199, false), (200, true)] {
        let mut land = Land::flat(16, 16).unwrap();
        if ore != 0 {
            land = land.with_deposit(5, 5, ore);
        }
        let mut w = lobby(land, 16);
        w.set_installed_builders(recipe).unwrap();
        let mut teams = [0; 16];
        teams[0] = 1;
        w.set_teams(&teams).unwrap();
        // 15 * 20,000 covers the vehicle. The plant and factory need 200 more.
        assert_eq!(w.can_arm(LAST), possible);
        assert_eq!(restored(&w).finished(), !possible);
    }
}
