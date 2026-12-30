use crate::world::*;

const RED: Player = Player(0);
const BLUE: Player = Player(1);

fn duel(climate: u8, limit: u16, damage: u16) -> (World, UnitId, UnitId) {
    let mut w = World::new(Land::flat(16, 16).unwrap().with_climate(climate), 0);
    let hull = Combat {
        max_temperature: limit,
        weapon: Some(Weapon {
            damage,
            delay: 21,
            harm: 5,
            burst_hold: Some(21),
            effect: crate::world::Effect::Beam(Beam::Thermal),
            ..Weapon::test_gun()
        }),
        ..Combat::STOCK
    };
    let gun = w.spawn_profile(RED, Pos { x: 3, y: 3 }, hull, 100).unwrap();
    let target = w
        .spawn_profile(BLUE, Pos { x: 4, y: 3 }, hull, 100)
        .unwrap();
    (w, gun, target)
}

fn heat(w: &World, id: UnitId) -> (u16, u8) {
    let u = w.unit(id).unwrap();
    (u.temperature().unwrap().0, u.cooling)
}

fn replay_step(w: &mut World) {
    let save = w.snapshot();
    let mut copy = World::restore(w.land().clone(), &save).unwrap();
    assert_eq!(copy.snapshot(), save);
    w.step().unwrap();
    copy.step().unwrap();
    assert_eq!(copy.snapshot(), w.snapshot());
}

fn reject(w: &World, id: UnitId, temperature: u16, timer: u8) {
    let mut bad = w.clone();
    let u = bad.units.get_mut(&id).unwrap();
    u.temperature = temperature;
    u.cooling = timer;
    assert!(matches!(
        World::restore(w.land().clone(), &bad.snapshot()),
        Err(Error::InvalidSnapshot)
    ));
}

#[test]
fn dusk_arms_the_timer_after_combat_and_cooling_stops_at_the_new_floor() {
    let (mut w, gun, target) = duel(6, 345, 5);
    assert_eq!(w.unit(target).unwrap().temperature(), Some((145, 345)));
    assert_eq!(heat(&w, gun), (145, 0));
    reject(&w, target, 146, 10);
    replay_step(&mut w);
    // Skip the rest of the daytime plateau. The first drop is at phase 184.
    w.tick = (184 - 96) * 64 - 1;
    assert_eq!(w.ambient_temperature(345), 145);
    for elapsed in 1u8..=62 {
        replay_step(&mut w);
        assert_eq!(w.ambient_temperature(345), 139);
        let cooling_ticks = elapsed - 1;
        let expected = if cooling_ticks < 60 {
            (145 - u16::from(cooling_ticks / 10), 10 - cooling_ticks % 10)
        } else {
            (139, 0)
        };
        assert_eq!(heat(&w, target), expected, "tick {}", w.tick);
        if elapsed == 1 {
            for (temp, timer) in [(138, 0), (138, 9), (139, 9), (145, 0), (145, 1)] {
                reject(&w, target, temp, timer);
            }
        }
    }
}

#[test]
fn dusk_and_a_simultaneous_pulse_share_the_weather_cooling_deadline() {
    let (mut w, unit, target) = duel(6, 345, 5);
    w.tick = (184 - 96) * 64 - 1;
    w.issue(RED, Command::Attack { unit, target }).unwrap();
    replay_step(&mut w);
    assert_eq!(heat(&w, unit), (145, 10));
    assert_eq!(heat(&w, target), (146, 10));
    replay_step(&mut w);
    assert_eq!(heat(&w, target), (146, 9));
}

#[test]
fn dawn_catches_up_to_residual_heat_after_the_pulse() {
    // With a limit of 30 the floor is 12 at noon, 11 at both phase
    // 188 and phase 88, and back to 12 when phase 92 starts.
    for (damage, fire_early, expected) in [
        (5, true, (12, 0)),
        (10, true, (13, 9)),
        (5, false, (12, 0)),
        (10, false, (13, 10)),
    ] {
        let (mut w, unit, target) = duel(6, 30, damage);
        w.tick = (188 - 96) * 64 - 1;
        for _ in 0..11 {
            w.step().unwrap();
        }
        assert_eq!(heat(&w, target), (11, 0));
        // Jump to the same cooled state just before the morning rise.
        w.tick = (256 + 92 - 96) * 64 - 2;
        let attack = Command::Attack { unit, target };
        if fire_early {
            w.issue(RED, attack).unwrap();
        }
        replay_step(&mut w);
        assert_eq!(w.ambient_temperature(30), 11);
        if fire_early {
            assert_eq!(heat(&w, target), (11 + damage / 5, 10));
        } else {
            w.issue(RED, attack).unwrap();
        }
        replay_step(&mut w);
        assert_eq!(w.ambient_temperature(30), 12);
        assert_eq!(heat(&w, unit), (12, 0));
        assert_eq!(heat(&w, target), expected);
        replay_step(&mut w);
    }
}

#[test]
fn factory_launch_on_the_dusk_tick_uses_the_previous_daylight() {
    let mut w = World::new(Land::flat(16, 16).unwrap().with_climate(6), 0);
    let unit = w.spawn(RED, Pos { x: 4, y: 4 }).unwrap();
    w.spawn(BLUE, Pos { x: 12, y: 12 }).unwrap();
    let mut recipe = crate::world::tests::builder_recipe();
    recipe.vehicle.combat.max_temperature = 345;
    w.set_builders(recipe).unwrap();
    for (building, at) in [
        (Building::PowerPlant, Pos { x: 3, y: 4 }),
        (Building::Factory, Pos { x: 4, y: 3 }),
    ] {
        w.issue(RED, Command::Construct { unit, building, at })
            .unwrap();
        w.step().unwrap();
        w.step().unwrap();
    }
    let factory = w.units().find(|u| u.is_factory()).unwrap().id();
    // Skip idle daylight, then pay for the two-tick vehicle.
    w.tick = 5630;
    w.issue(RED, Command::Produce { unit: factory }).unwrap();
    w.step().unwrap();
    assert_eq!(w.unit(factory).unwrap().production(), Some((1, 1)));
    assert_eq!(w.ambient_temperature(345), 145);
    replay_step(&mut w);
    assert_eq!(w.tick, 5632);
    assert_eq!(w.ambient_temperature(345), 139);
    let tank = w
        .units()
        .find(|u| u.weapon_damage().is_some())
        .unwrap()
        .id();
    assert_eq!(heat(&w, tank), (145, 10));
    replay_step(&mut w);
    assert_eq!(heat(&w, tank), (145, 9));
}

#[test]
fn terminal_turn_padding_refreshes_the_floor_without_ticking_cooling() {
    let (mut w, unit, target) = duel(6, 345, 1005);
    w.tick = (184 - 96) * 64 - 2;
    w.issue(RED, Command::Attack { unit, target }).unwrap();
    replay_step(&mut w);
    assert_eq!(w.winner(), Some(RED));
    assert_eq!(heat(&w, unit), (145, 0));
    for _ in 0..2 {
        let mut replay = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        w.advance_clock().unwrap();
        replay.step().unwrap();
        assert_eq!(w.snapshot(), replay.snapshot());
        assert_eq!(w.ambient_temperature(345), 139);
        assert_eq!(heat(&w, unit), (145, 10));
    }
}

#[test]
fn the_same_beam_kills_one_pulse_earlier_in_a_hot_climate() {
    for (climate, initial, lethal_tick) in [(0, 5, 16), (6, 42, 11)] {
        let (mut w, unit, target) = duel(climate, 100, 125);
        assert_eq!(heat(&w, target), (initial, 0));
        w.issue(RED, Command::Attack { unit, target }).unwrap();
        for _ in 1..lethal_tick {
            replay_step(&mut w);
            assert!(w.unit(target).is_some());
        }
        replay_step(&mut w);
        assert!(w.unit(target).is_none());
        assert_eq!(w.winner(), Some(RED));
    }
}
