use super::*;
use crate::world::tests::builder_recipe;

const RED: Player = Player(0);
const BLUE: Player = Player(1);

fn advance(w: &mut World, ticks: u8) {
    for _ in 0..ticks {
        w.step().unwrap();
    }
}

fn duel(rocket_selected: bool) -> (World, UnitId) {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let mut original = builder_recipe();
    original.vehicle.combat.travel = Travel::vehicle(3);
    let mut selected = original.vehicle;
    let rocket = Weapon {
        effect: Effect::PointRocket(RocketKind::Original),
        damage: 72,
        range: 8.into(),
        delay: 11,
        burst_hold: Some(0),
        ..Weapon::test_gun()
    };
    let direct = Weapon {
        range: 8.into(),
        damage: 500,
        ..Weapon::test_gun()
    };
    let slots = if rocket_selected {
        original.vehicle.combat.weapon = Some(direct);
        selected.combat.weapon = Some(rocket);
        1
    } else {
        original.vehicle.combat.weapon = Some(rocket);
        selected.combat.weapon = Some(direct);
        2
    };
    let builders = [(RED, 4), (BLUE, 10)]
        .map(|(player, x)| (player, x, w.spawn(player, Pos { x, y: 6 }).unwrap()));
    w.set_installed_builders(original).unwrap();
    w.select_factory_design([1 << 16, 2 << 16], selected, false)
        .unwrap();
    w.split = Some(Box::new(Split::new(slots, original)));
    for building in [Building::PowerPlant, Building::Factory] {
        for (player, x, unit) in builders {
            let at = if building == Building::Factory {
                Pos { x, y: 5 }
            } else {
                Pos { x: x - 1, y: 6 }
            };
            w.issue(player, Command::Construct { unit, at, building })
                .unwrap();
        }
        advance(&mut w, 2);
    }
    for (player, x, _) in builders {
        let unit = w.unit_at(Pos { x, y: 5 }).unwrap().id();
        w.issue(player, Command::Produce { unit }).unwrap();
    }
    advance(&mut w, 2);
    let unit = w.unit_at(Pos { x: 4, y: 4 }).unwrap().id();
    let target = w.unit_at(Pos { x: 10, y: 4 }).unwrap().id();
    w.issue(RED, Command::Attack { unit, target }).unwrap();
    // Let the first rocket leave, then change both lines with the old
    // vehicles still alive. Neither the gun nor the incoming damage changes.
    w.step().unwrap();
    for (player, x, _) in builders {
        let factory = w.unit_at(Pos { x, y: 5 }).unwrap().id();
        let alternate = !w.factory_choice(player).unwrap();
        w.issue(
            player,
            Command::FactoryDesign {
                unit: factory,
                alternate,
            },
        )
        .unwrap();
    }
    assert_eq!(w.projectiles.len(), 1);
    w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    advance(&mut w, rocket.delay - 1);
    // The countershot kills the launcher on the tick of its second volley.
    w.issue(
        BLUE,
        Command::Attack {
            unit: target,
            target: unit,
        },
    )
    .unwrap();
    w.step().unwrap();
    assert!(w.unit(unit).is_none());
    assert_eq!(w.projectiles.len(), 2);
    assert_eq!(w.projectiles[0].age, u16::from(rocket.delay));
    assert_eq!(w.projectiles[1].age, 0);
    (w, target)
}

#[test]
fn dead_builder_launchers_keep_their_original_weapon_and_delay_across_switches() {
    for selected in [false, true] {
        let (mut w, target) = duel(selected);
        let launcher = w.projectiles[0].source;
        assert_eq!(w.alternate_vehicle(launcher), selected);
        assert_eq!(w.factory_choice(RED), Some(!selected));
        let mut forged = w.clone();
        forged
            .split
            .as_mut()
            .unwrap()
            .vehicles
            .insert(launcher, BLUE);
        assert_eq!(
            World::restore(w.land().clone(), &forged.snapshot()).unwrap_err(),
            Error::InvalidSnapshot
        );
        let save = w.snapshot();
        let mut resumed = World::restore(w.land().clone(), &save).unwrap();
        assert_eq!(resumed.snapshot(), save);
        let reject = |change: fn(&mut Shot)| {
            let mut forged = w.clone();
            // Change both volleys so they still agree with each other.
            for shot in &mut forged.projectiles {
                change(shot);
            }
            assert!(matches!(
                World::restore(forged.land().clone(), &forged.snapshot()),
                Err(Error::InvalidSnapshot)
            ));
        };
        // An extra two ticks of flight imply a launch before the first
        // possible production cycle. Both volleys still agree on reload.
        reject(|s| s.age += 2);
        reject(|s| s.owner = BLUE);
        reject(|s| s.damage += 2);
        reject(|s| s.guns = 2);
        reject(|s| s.range = 9.into());
        reject(|s| s.payload = Payload::Rocket(RocketKind::Updated, RocketPath::Ground, 1));
        reject(|s| s.payload = Payload::Rocket(RocketKind::Original, RocketPath::Ground, 2));
        reject(|s| s.payload = Payload::Rocket(RocketKind::Original, RocketPath::SharedAir, 1));
        reject(|s| s.age = s.age.saturating_sub(1));
        let before = w.unit(target).unwrap().hp();
        advance(&mut w, 40);
        advance(&mut resumed, 40);
        assert!(w.projectiles.is_empty());
        assert!(!w.alternate_vehicle(launcher));
        let mut stale = w.clone();
        stale.split.as_mut().unwrap().vehicles.insert(launcher, RED);
        assert_eq!(
            World::restore(w.land().clone(), &stale.snapshot()).unwrap_err(),
            Error::InvalidSnapshot
        );
        assert_eq!(
            World::restore(w.land().clone(), &w.snapshot())
                .unwrap()
                .snapshot(),
            w.snapshot()
        );
        assert!(w.unit(target).unwrap().hp() < before);
        assert_eq!(w.snapshot(), resumed.snapshot());
    }
}
