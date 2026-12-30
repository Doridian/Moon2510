use super::*;
use crate::world::{Command, tests::builder_recipe};

const OWNER: Player = Player(1);

fn round_trip(world: &World) -> World {
    let bytes = world.snapshot();
    let restored = World::restore(world.land().clone(), &bytes).unwrap();
    assert_eq!(restored.snapshot(), bytes);
    restored
}

fn industry(installed: bool) -> (World, UnitId, UnitId) {
    let mut world = World::new(Land::flat(16, 16).unwrap(), 12);
    let unit = world.spawn(OWNER, Pos { x: 4, y: 4 }).unwrap();
    world.spawn(Player(0), Pos { x: 12, y: 12 }).unwrap();
    if installed {
        world.set_installed_builders(builder_recipe()).unwrap();
    } else {
        world.set_builders(builder_recipe()).unwrap();
    }
    let plant = Pos { x: 3, y: 4 };
    let factory = Pos { x: 4, y: 3 };
    for (building, at) in [(Building::PowerPlant, plant), (Building::Factory, factory)] {
        world
            .issue(OWNER, Command::Construct { unit, building, at })
            .unwrap();
        for _ in 0..world.construction_ticks(building).unwrap() {
            world.step().unwrap();
        }
    }
    let plant = world.unit_at(plant).unwrap().id();
    let factory = world.unit_at(factory).unwrap().id();
    (world, plant, factory)
}

#[test]
fn manual_switch_and_grid_blackout_preserve_a_paid_queue_independently() {
    for installed in [false, true] {
        let (mut w, plant, factory) = industry(installed);
        let queue = |w: &World| w.unit(factory).unwrap().production().unwrap();
        w.issue(OWNER, Command::Produce { unit: factory }).unwrap();
        w.step().unwrap();
        assert_eq!(queue(&w), (1, 1));
        let credits = w.credits(OWNER);
        let on = w.snapshot();
        w.issue(
            OWNER,
            Command::Power {
                unit: factory,
                enabled: false,
            },
        )
        .unwrap();
        let off = w.snapshot();
        assert_eq!(on.len(), off.len());
        let changes: Vec<_> = on.into_iter().zip(off).filter(|(a, b)| a != b).collect();
        assert_eq!(changes, [(OWNER.0, OWNER.0 | 0x80)]);
        w.step().unwrap();
        let mut restored = round_trip(&w);
        assert!(!restored.power_enabled(factory));
        assert!(restored.power_enabled(plant));
        assert!(restored.powered(plant));
        assert!(!restored.powered(factory));

        for world in [&mut w, &mut restored] {
            world.step().unwrap();
            assert_eq!(queue(world), (1, 1));
            world
                .issue(
                    OWNER,
                    Command::Power {
                        unit: plant,
                        enabled: false,
                    },
                )
                .unwrap();
            world
                .issue(
                    OWNER,
                    Command::Power {
                        unit: factory,
                        enabled: true,
                    },
                )
                .unwrap();
        }
        restored = round_trip(&restored);
        assert!(!restored.power_enabled(plant));
        assert!(restored.power_enabled(factory));
        assert!(!restored.powered(factory));
        for world in [&mut w, &mut restored] {
            world.step().unwrap();
            assert_eq!(queue(world), (1, 1));
            world
                .issue(
                    OWNER,
                    Command::Power {
                        unit: plant,
                        enabled: true,
                    },
                )
                .unwrap();
            assert!(world.powered(factory));
            world.step().unwrap();
            assert_eq!(queue(world), (0, 0));
            assert_eq!(world.credits(OWNER), credits);
        }
        assert_eq!(round_trip(&restored).snapshot(), w.snapshot());
    }
}

fn reject_first_unit_bits(world: &World, bits: u8) {
    // These fixtures have no team, layer or pause fields. The first tag
    // immediately follows the 26-byte header and four-byte unit ID.
    let mut bytes = round_trip(world).snapshot();
    assert_eq!(bytes[30] & bits, 0);
    bytes[30] |= bits;
    assert!(matches!(
        World::restore(world.land().clone(), &bytes),
        Err(Error::InvalidSnapshot)
    ));
}

#[test]
fn power_bit_rejects_builders_and_factories_outside_builder_skirmishes() {
    let (builders, _, _) = industry(false);
    reject_first_unit_bits(&builders, 0x80);
    let mut world = World::new(Land::flat(16, 16).unwrap(), 12);
    world.spawn_factory(OWNER, Pos { x: 3, y: 3 }).unwrap();
    world
        .spawn_factory(Player(0), Pos { x: 12, y: 12 })
        .unwrap();
    reject_first_unit_bits(&world, 0x80);
    world.set_tutorial_credits().unwrap();
    reject_first_unit_bits(&world, 0x80);
}

#[test]
fn power_bit_never_aliases_flight_or_anti_air_tags() {
    let mut world = World::new(Land::flat(16, 16).unwrap(), 12);
    let profile = Combat {
        weapon: Some(Weapon::test_gun()),
        travel: Travel::Vehicle { straight: 2 },
        ..Combat::STOCK
    };
    let unit = world
        .spawn_profile(Player(15), Pos { x: 3, y: 3 }, profile, 100)
        .unwrap();
    world.spawn(Player(0), Pos { x: 12, y: 12 }).unwrap();
    for flight in [None, Some(false)] {
        for air in [
            AirWeapon::None,
            AirWeapon::Shared,
            AirWeapon::Separate(Weapon::test_gun()),
        ] {
            world.configure_aviation(unit, flight, air).unwrap();
            reject_first_unit_bits(&world, 0x80);
            if air == AirWeapon::None {
                reject_first_unit_bits(&world, 0x60);
            }
        }
    }
}
