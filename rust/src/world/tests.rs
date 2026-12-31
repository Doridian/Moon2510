mod factory_exchange;
mod linked_guns;
mod self_repair;
use super::*;

const RED: Player = Player(0);
const BLUE: Player = Player(1);

fn pos(x: u16, y: u16) -> Pos {
    Pos { x, y }
}

fn world() -> World {
    World::new(Land::flat(16, 16).unwrap(), 1)
}

fn advance(world: &mut World, ticks: u32) {
    for _ in 0..ticks {
        world.step().unwrap();
    }
}

#[test]
fn vehicle_type_separates_roles_even_with_identical_combat_profiles() {
    let mut w = world();
    let arena = w.spawn(RED, pos(1, 1)).unwrap();
    let plain = w.spawn_profile(RED, pos(2, 1), Combat::STOCK, 100).unwrap();
    let carrier = w.place_vehicle(RED, pos(3, 1), true).unwrap();
    let factory = w.spawn_factory(RED, pos(4, 1)).unwrap();
    let (builders, builder, _) = construction_world();
    let roles = [
        &w.units[&arena],
        &w.units[&plain],
        &w.units[&carrier],
        &builders.units[&builder],
    ];
    for (i, a) in roles.iter().enumerate() {
        for (j, b) in roles.iter().enumerate() {
            assert_eq!(a.combat, b.combat);
            assert_eq!(a.same_vehicle_type(b), i == j);
        }
    }
    let site = &w.units[&factory];
    assert!(!site.same_vehicle_type(site));
}

#[test]
fn vehicle_type_compares_equipment_across_damage_reload_and_takeoff() {
    let mut w = World::new(Land::arena(), 12);
    let gun = Weapon::test_gun();
    let profile = Combat {
        travel: Travel::vehicle(4),
        weapon: Some(gun),
        ..Combat::STOCK
    };
    let mut deploy = |x, rotor, weapon| {
        let id = w.spawn_profile(RED, pos(x, 2), profile, 100).unwrap();
        w.configure_aviation(id, rotor, weapon).unwrap();
        id
    };
    let ground = deploy(1, None, AirWeapon::None);
    let dual = deploy(2, None, AirWeapon::Shared);
    let flak = deploy(3, None, AirWeapon::Separate(gun));
    let plane = deploy(4, Some(false), AirWeapon::None);
    let rotor = deploy(5, Some(true), AirWeapon::None);
    let wingman = deploy(6, Some(false), AirWeapon::None);
    let ship = Combat {
        travel: Travel::Ship {
            shallow: 4,
            deep: 4,
        },
        ..profile
    };
    let boat = w.spawn_profile(RED, pos(10, 4), ship, 100).unwrap();
    for (a, b) in [
        (ground, boat),
        (ground, dual),
        (dual, flak),
        (ground, plane),
        (plane, rotor),
    ] {
        assert!(!w.units[&a].same_vehicle_type(&w.units[&b]));
    }
    let mut flying = w.units[&wingman].clone();
    flying.flight = Some(Flight::cruising());
    flying.hp -= 1;
    let Role::Vehicle { reload, order, .. } = &mut flying.role else {
        unreachable!()
    };
    *reload = gun.delay;
    *order = Order::Move(pos(9, 2));
    assert!(flying.same_vehicle_type(&w.units[&plane]));
    flying.combat.weapon.as_mut().unwrap().damage += 1;
    assert!(!flying.same_vehicle_type(&w.units[&plane]));
}

#[test]
fn public_placements_update_fog_before_the_next_tick_or_save() {
    let mut w = world();
    w.spawn(RED, pos(0, 0)).unwrap();
    w.enable_fog().unwrap();
    w.step().unwrap();
    for (factory, at) in [(false, pos(15, 0)), (true, pos(0, 15))] {
        assert!(!w.explored(RED, at));
        let id = if factory {
            w.spawn_factory(RED, at)
        } else {
            w.spawn(RED, at)
        }
        .unwrap();
        assert_eq!(w.unit(id).unwrap().sight(), 2);
        assert!(w.visible(RED, at));
        assert!(w.explored(RED, at));
        let bytes = w.snapshot();
        w = World::restore(w.land().clone(), &bytes).unwrap();
        assert_eq!(w.snapshot(), bytes);
    }
}

#[test]
fn invalid_commands_do_not_cancel_a_previous_move() {
    let mut w = world();
    let unit = w.spawn(RED, pos(0, 0)).unwrap();
    assert_eq!(unit.get(), 1);
    assert_eq!(w.spawn(BLUE, pos(0, 0)), Err(Error::Occupied));
    assert_eq!(w.spawn(Player(16), pos(0, 1)), Err(Error::InvalidPlayer));
    w.issue(
        RED,
        Command::Move {
            unit,
            to: pos(2, 0),
        },
    )
    .unwrap();
    let before = w.snapshot();
    assert_eq!(
        w.issue(BLUE, Command::Stop { unit }),
        Err(Error::WrongOwner)
    );
    assert_eq!(
        w.issue(
            RED,
            Command::Move {
                unit,
                to: pos(u16::MAX, 0)
            }
        ),
        Err(Error::Blocked)
    );
    assert_eq!(
        w.issue(RED, Command::Attack { unit, target: unit }),
        Err(Error::FriendlyTarget)
    );
    assert_eq!(w.snapshot(), before);
    w.step().unwrap();
    assert_eq!(w.unit(unit).unwrap().pos(), pos(1, 0));
    assert_eq!(
        w.unit(unit).unwrap().command(),
        Some(Command::Move {
            unit,
            to: pos(2, 0)
        })
    );
    w.issue(RED, Command::Stop { unit }).unwrap();
    w.step().unwrap();
    assert_eq!(w.unit(unit).unwrap().pos(), pos(1, 0));
    assert!(!w.finished());
}

#[test]
fn collision_priority_follows_id_even_when_orders_arrive_reversed() {
    let mut w = world();
    let first = w.spawn(RED, pos(0, 0)).unwrap();
    let second = w.spawn(RED, pos(2, 0)).unwrap();
    for unit in [second, first] {
        w.issue(
            RED,
            Command::Move {
                unit,
                to: pos(1, 0),
            },
        )
        .unwrap();
    }
    w.step().unwrap();
    assert_eq!(w.unit(first).unwrap().pos(), pos(1, 0));
    assert_eq!(w.unit(second).unwrap().pos(), pos(2, 0));
    w.issue(
        RED,
        Command::Move {
            unit: first,
            to: pos(1, 1),
        },
    )
    .unwrap();
    w.step().unwrap();
    // Both ends of each step stay reserved for the entire tick.
    assert_eq!(w.unit(second).unwrap().pos(), pos(2, 0));
    w.step().unwrap();
    assert_eq!(w.unit(second).unwrap().pos(), pos(1, 0));
}

#[test]
fn path_avoids_water_border_and_cutting_corners() {
    // Minimal loose LND4, 16 by 16, impassable border of 1 and water at (2,1).
    let mut bytes = vec![0; 32 + 16 * 16 * 7 + 4];
    bytes[0] = 16;
    bytes[4] = 16;
    bytes[8] = 1;
    bytes[32 + 16 * 16 * 5 + 4 + 2 * 18] = 1;
    let mut w = World::new(Land::parse(&bytes, None).unwrap(), 1);
    assert_eq!(w.spawn(RED, pos(1, 0)), Err(Error::Blocked));
    assert_eq!(w.spawn(RED, pos(2, 1)), Err(Error::Blocked));
    let unit = w.spawn(RED, pos(1, 1)).unwrap();
    w.issue(
        RED,
        Command::Move {
            unit,
            to: pos(3, 1),
        },
    )
    .unwrap();
    for expected in [pos(1, 2), pos(2, 2), pos(3, 2), pos(3, 1)] {
        w.step().unwrap();
        assert_eq!(w.unit(unit).unwrap().pos(), expected);
    }
}

#[test]
fn chasing_destruction_and_resume_preserve_every_tick() {
    let mut w = world();
    let unit = w.spawn(RED, pos(0, 0)).unwrap();
    let target = w.spawn(BLUE, pos(15, 0)).unwrap();
    w.issue(RED, Command::Attack { unit, target }).unwrap();
    advance(&mut w, 11);
    assert_eq!(w.unit(target).unwrap().hp(), 100);
    assert!(w.shots().is_empty());
    w.step().unwrap();
    assert_eq!(w.unit(unit).unwrap().pos(), pos(12, 0));
    assert_eq!(w.unit(target).unwrap().hp(), 75); // first Random(8) = 41 % 8
    assert_eq!(
        w.unit(unit).unwrap().command(),
        Some(Command::Attack { unit, target })
    );
    assert_eq!(w.shots(), &[(pos(12, 0), pos(15, 0))]);
    let mut resumed = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    assert!(resumed.shots().is_empty());
    assert_eq!(resumed.snapshot(), w.snapshot());
    for _ in 0..20 {
        w.step().unwrap();
        resumed.step().unwrap();
        assert_eq!(resumed.shots(), w.shots());
        assert_eq!(resumed.snapshot(), w.snapshot());
    }
    assert!(w.unit(target).is_none());
    assert_eq!(w.unit(unit).unwrap().command(), None);
    assert!(w.finished());
    assert_eq!(w.winner(), Some(RED));
    let loaded = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    assert_eq!(loaded.winner(), Some(RED));
    assert_eq!(loaded.players().collect::<Vec<_>>(), [RED, BLUE]);
}

#[test]
fn only_arena_units_roll_damage_even_with_otherwise_identical_stats() {
    let mut w = world();
    let arena = w.spawn(RED, pos(2, 3)).unwrap();
    let empty = w
        .spawn_profile(BLUE, pos(3, 3), Combat::STOCK, 100)
        .unwrap();
    let save = w.snapshot();
    let mut w = World::restore(w.land().clone(), &save).unwrap();
    assert_eq!(w.snapshot(), save);
    assert_eq!(w.unit(arena).unwrap().combat, w.unit(empty).unwrap().combat);
    assert!(w.unit(arena).unwrap().can_attack_ground());
    assert!(!w.unit(empty).unwrap().can_attack_ground());
    assert_eq!(
        w.issue(
            BLUE,
            Command::Attack {
                unit: empty,
                target: arena
            }
        ),
        Err(Error::WrongUnitType)
    );
    assert_eq!(w.snapshot(), save);
    w.issue(
        RED,
        Command::Attack {
            unit: arena,
            target: empty,
        },
    )
    .unwrap();
    let mut rng = w.random;
    let expected = 24 + World::next_random(&mut rng) % 8;
    w.step().unwrap();
    assert_eq!(w.random, rng);
    assert_eq!(w.unit(empty).unwrap().hp(), VEHICLE_HP - expected);
    assert_eq!(w.unit(arena).unwrap().hp(), VEHICLE_HP);
    let mut bad = w.clone();
    let Role::Vehicle { reload, .. } = &mut bad.units.get_mut(&empty).unwrap().role else {
        unreachable!()
    };
    *reload = 1;
    assert!(World::restore(bad.land().clone(), &bad.snapshot()).is_err());
}

#[test]
fn both_sides_get_the_last_shot() {
    let mut w = world();
    let a = w.spawn(RED, pos(1, 1)).unwrap();
    let b = w.spawn(BLUE, pos(2, 2)).unwrap();
    w.issue(RED, Command::Attack { unit: a, target: b })
        .unwrap();
    w.issue(BLUE, Command::Attack { unit: b, target: a })
        .unwrap();
    advance(&mut w, 16);
    assert!(w.finished());
    assert_eq!(w.winner(), None);
    assert_eq!(w.units().count(), 0);
    assert_eq!(w.shots(), &[(pos(1, 1), pos(2, 2)), (pos(2, 2), pos(1, 1))]);
    w.step().unwrap();
    assert!(w.shots().is_empty());
}

#[test]
fn corrupted_snapshots_never_install_partial_state() {
    let mut w = world();
    let unit = w.spawn(RED, pos(0, 0)).unwrap();
    let target = w.spawn(BLUE, pos(1, 1)).unwrap();
    w.issue(RED, Command::Attack { unit, target }).unwrap();
    let bytes = w.snapshot();
    let load = |bytes: &[u8]| World::restore(w.land().clone(), bytes);
    assert_eq!(load(&bytes).unwrap().snapshot(), bytes);
    for n in 0..bytes.len() {
        assert!(load(&bytes[..n]).is_err());
    }
    let mut extra = bytes.clone();
    extra.push(0);
    assert!(load(&extra).is_err());
    for (offset, value) in [
        (3, bytes[3] ^ 1), // version
        (22, 255),         // count exceeds allocated IDs
        (26, 0),           // invalid unit ID
        (30, 16),          // invalid owner
        (35, 0),           // dead unit
        (37, 1),           // max health below current hit points
        (39, 101),         // invalid armor
        (40, 32),          // sight radius outside circle table
        (41, 4),           // unknown combat flag
        (43, 6),           // impossible reload timer
        (44, 101),         // overloaded vehicle
        (45, 9),           // unknown order
        (46, 3),           // attack on missing unit
        (50, 1),           // duplicate ID
    ] {
        let mut changed = bytes.clone();
        changed[offset] = value;
        assert!(load(&changed).is_err(), "offset {offset}");
    }
}

#[test]
fn invalid_weapon_fields_and_cooldowns_are_rejected() {
    let mut w = world();
    let unit = w.spawn(RED, pos(2, 3)).unwrap();
    let profile = Combat {
        max_hp: u16::MAX,
        armor: 10,
        sight: 31,
        travel: Travel::Instant,
        max_temperature: 0,
        electronics: None,
        shield: None,
        weapon: Some(Weapon {
            rounds: 1,
            effect: crate::world::Effect::Direct,
            burst_hold: None,
            magazine: None,
            damage: 40,
            range: 7.into(),
            delay: 9,
            harm: 2,
        }),
    };
    w.set_initial_profile(unit, profile, 100).unwrap();
    let bytes = w.snapshot();
    let restored = World::restore(w.land().clone(), &bytes).unwrap();
    assert_eq!(restored.unit(unit).unwrap().hp(), u16::MAX);
    assert_eq!(restored.unit(unit).unwrap().sight(), 31);
    assert_eq!(&bytes[44..54], &[1, 0, 40, 0, 14, 0, 9, 2, 9, 0]);
    for (offset, value) in [
        (44, 0),  // no projectiles
        (44, 3),  // impossible split of 40 damage into equal hits
        (46, 0),  // no damage
        (48, 0),  // no range
        (49, 2),  // range exceeds largest possible grid span
        (50, 0),  // no delay
        (51, 32), // unknown harm bit
        (52, 0),  // arena gun on top of an imported weapon
        (53, 10), // reload longer than this weapon's delay
    ] {
        let mut changed = bytes.clone();
        changed[offset] = value;
        assert!(
            World::restore(w.land().clone(), &changed).is_err(),
            "offset {offset}"
        );
    }
    let factory = w.spawn_factory(RED, pos(4, 3)).unwrap();
    let before = w.snapshot();
    assert_eq!(
        w.set_initial_profile(factory, profile, 100),
        Err(Error::InvalidProfile)
    );
    assert_eq!(w.snapshot(), before);
}

#[test]
fn exhausted_counters_fail_without_wrapping_or_partial_actions() {
    let mut w = world();
    w.tick = u64::MAX;
    w.last_id = u32::MAX;
    let before = w.snapshot();
    assert_eq!(w.step(), Err(Error::TicksExhausted));
    assert_eq!(w.spawn(RED, pos(0, 0)), Err(Error::UnitIdsExhausted));
    assert_eq!(w.snapshot(), before);
}

#[test]
fn factories_charge_the_owner_once_per_accepted_order_and_share_funds() {
    let mut w = world();
    let a = w.spawn_factory(RED, pos(4, 4)).unwrap();
    let b = w.spawn_factory(RED, pos(6, 4)).unwrap();
    let vehicle = w.spawn(BLUE, pos(8, 4)).unwrap();
    assert_eq!(w.credits(RED), 500);
    let before = w.snapshot();
    assert_eq!(
        w.issue(BLUE, Command::Produce { unit: a }),
        Err(Error::WrongOwner)
    );
    assert_eq!(
        w.issue(BLUE, Command::Produce { unit: vehicle }),
        Err(Error::WrongUnitType)
    );
    assert_eq!(
        w.issue(
            RED,
            Command::Move {
                unit: a,
                to: pos(3, 3)
            }
        ),
        Err(Error::WrongUnitType)
    );
    assert_eq!(w.snapshot(), before);
    for unit in [a, b, a, b, a] {
        w.issue(RED, Command::Produce { unit }).unwrap();
    }
    assert_eq!(w.credits(RED), 0);
    assert_eq!(w.credits(BLUE), 500);
    assert_eq!(
        w.issue(RED, Command::Produce { unit: b }),
        Err(Error::InsufficientCredits)
    );
    advance(&mut w, 19);
    assert_eq!(w.units().count(), 3);
    assert_eq!(w.unit(a).unwrap().production(), Some((3, 1)));
    let mut resumed = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    for _ in 0..41 {
        resumed.step().unwrap();
        w.step().unwrap();
        assert_eq!(resumed.snapshot(), w.snapshot());
    }
    assert_eq!(w.credits(RED), 0);
    assert_eq!(w.units().count(), 8);
    assert_eq!(w.unit(a).unwrap().production(), Some((0, 0)));
    assert_eq!(w.unit(b).unwrap().production(), Some((0, 0)));
    assert_eq!(w.unit(UnitId::new(4).unwrap()).unwrap().pos(), pos(4, 3));
    assert_eq!(w.unit(UnitId::new(5).unwrap()).unwrap().pos(), pos(6, 3));
}

#[test]
fn blocked_factory_retries_after_resume_without_recharging() {
    let mut w = world();
    let factory = w.spawn_factory(RED, pos(0, 0)).unwrap();
    let guard = w.spawn(RED, pos(1, 0)).unwrap();
    w.spawn(RED, pos(0, 1)).unwrap();
    w.spawn(RED, pos(1, 1)).unwrap();
    w.issue(RED, Command::Produce { unit: factory }).unwrap();
    advance(&mut w, 50);
    assert_eq!(w.unit(factory).unwrap().production(), Some((1, 0)));
    let mut resumed = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    resumed
        .issue(
            RED,
            Command::Move {
                unit: guard,
                to: pos(2, 0),
            },
        )
        .unwrap();
    resumed.step().unwrap();
    assert_eq!(resumed.units().count(), 5);
    assert_eq!(
        resumed.unit(UnitId::new(5).unwrap()).unwrap().pos(),
        pos(1, 0)
    );
    assert_eq!(resumed.unit(factory).unwrap().production(), Some((0, 0)));
    assert_eq!(resumed.credits(RED), 400);
    advance(&mut resumed, 25);
    assert_eq!(resumed.units().count(), 5);
}

#[test]
fn factory_destroyed_on_completion_tick_cannot_launch() {
    let mut w = world();
    let factory = w.spawn_factory(RED, pos(4, 4)).unwrap();
    let survivor = w.spawn(RED, pos(12, 12)).unwrap();
    // All nine guns must reach the factory without moving.
    let attackers: Vec<_> = (2..=4)
        .flat_map(|x| (2..=5).map(move |y| pos(x, y)))
        .filter(|&at| at != pos(4, 4))
        .take(9)
        .map(|at| w.spawn(BLUE, at).unwrap())
        .collect();
    w.issue(RED, Command::Produce { unit: factory }).unwrap();
    advance(&mut w, 19);
    for unit in attackers {
        w.issue(
            BLUE,
            Command::Attack {
                unit,
                target: factory,
            },
        )
        .unwrap();
    }
    w.step().unwrap();
    assert!(w.unit(factory).is_none());
    assert!(!w.finished());
    advance(&mut w, 30);
    assert_eq!(w.credits(RED), 400);
    assert_eq!(
        w.units()
            .filter(|u| u.player() == RED)
            .map(Unit::id)
            .collect::<Vec<_>>(),
        [survivor]
    );
    assert_eq!(
        w.issue(RED, Command::Produce { unit: factory }),
        Err(Error::UnknownUnit)
    );
    assert_ne!(w.spawn_factory(RED, pos(4, 4)).unwrap(), factory);
}

#[test]
fn sole_factory_counts_for_victory() {
    let mut w = world();
    let target = w.spawn_factory(RED, pos(0, 0)).unwrap();
    let unit = w.spawn(BLUE, pos(1, 0)).unwrap();
    w.issue(BLUE, Command::Attack { unit, target }).unwrap();
    advance(&mut w, 20);
    assert!(!w.finished());
    advance(&mut w, 25);
    assert_eq!(w.winner(), Some(BLUE));
}

#[test]
fn inconsistent_factory_saves_cannot_grant_unpaid_units() {
    let mut w = world();
    let factory = w.spawn_factory(RED, pos(1, 1)).unwrap();
    w.issue(RED, Command::Produce { unit: factory }).unwrap();
    let bytes = w.snapshot();
    for (offset, value) in [
        (45, 0),    // idle queue with a live timer
        (45, 2),    // two vehicles, only one paid for
        (46, 21),   // too many ticks
        (46, 0),    // instant completion on the initial tick
        (48, 0xf4), // restored balance of 500 with one paid vehicle queued
    ] {
        let mut changed = bytes.clone();
        changed[offset] = value;
        assert!(World::restore(w.land().clone(), &changed).is_err());
    }
}

#[test]
fn queued_vehicle_keeps_the_last_id_across_resume() {
    let mut w = world();
    let unit = w.spawn_factory(RED, pos(0, 0)).unwrap();
    w.spawn(BLUE, pos(15, 15)).unwrap();
    w.tick = 1 << 32;
    w.last_id = u32::MAX - 1;
    w.issue(RED, Command::Produce { unit }).unwrap();
    let before = w.snapshot();
    let mut resumed = World::restore(w.land().clone(), &before).unwrap();
    assert_eq!(
        resumed.issue(RED, Command::Produce { unit }),
        Err(Error::UnitIdsExhausted)
    );
    assert_eq!(resumed.spawn(BLUE, pos(7, 8)), Err(Error::UnitIdsExhausted));
    assert_eq!(
        resumed.spawn_factory(BLUE, pos(7, 8)),
        Err(Error::UnitIdsExhausted)
    );
    assert_eq!(resumed.snapshot(), before);
    advance(&mut resumed, 20);
    assert_eq!(
        resumed
            .unit(UnitId::new(u32::MAX).unwrap())
            .unwrap()
            .player(),
        RED
    );
    assert_eq!(resumed.unit(unit).unwrap().production(), Some((0, 0)));
    assert_eq!(
        resumed.issue(RED, Command::Produce { unit }),
        Err(Error::UnitIdsExhausted)
    );
    assert_eq!(resumed.credits(RED), 400);
    w.last_id = u32::MAX;
    assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
}

// Exercise both draw checks. Blue either has an unarmed scout or only a
// completely enclosed factory. Only Red can bring a weapon into play.
fn boxed_factory_skirmish(scout: bool) -> (World, UnitId, UnitId) {
    let mut w = world();
    let boxed = w.spawn_factory(RED, pos(0, 0)).unwrap();
    w.spawn_factory(RED, pos(0, 1)).unwrap();
    w.spawn_factory(RED, pos(1, 0)).unwrap();
    let open = w.spawn_factory(RED, pos(1, 1)).unwrap();
    if scout {
        let profile = Combat {
            travel: Travel::vehicle(2),
            ..Combat::STOCK
        };
        let id = w.spawn_profile(BLUE, pos(15, 15), profile, 100).unwrap();
        w.configure_aviation(id, Some(false), AirWeapon::None)
            .unwrap();
    } else {
        for at in [pos(14, 14), pos(14, 15), pos(15, 14)] {
            w.spawn_factory(RED, at).unwrap();
        }
        let other = w.spawn_factory(BLUE, pos(15, 15)).unwrap();
        assert!(!w.factory_exit_possible(other, None));
    }
    assert!(!w.factory_exit_possible(boxed, None));
    assert!(w.factory_exit_possible(open, None));
    (w, boxed, open)
}

#[test]
fn cancelling_a_boxed_queue_can_fund_the_only_possible_attack() {
    for scout in [true, false] {
        let (mut w, boxed, open) = boxed_factory_skirmish(scout);
        for _ in 0..QUEUE_LIMIT {
            w.issue(RED, Command::Produce { unit: boxed }).unwrap();
        }
        assert_eq!(w.credits(RED), 0);
        assert!(!w.finished());
        advance(&mut w, u32::from(BUILD_TICKS));
        assert_eq!(w.unit(boxed).unwrap().production(), Some((QUEUE_LIMIT, 0)));
        let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        assert!(!w.finished());
        let produce = Command::Produce { unit: open };
        assert_eq!(w.issue(RED, produce), Err(Error::InsufficientCredits));
        w.issue(RED, Command::CancelProduction { unit: boxed })
            .unwrap();
        assert_eq!(w.credits(RED), VEHICLE_COST);
        w.issue(RED, produce).unwrap();
        assert_eq!(w.credits(RED), 0);
        advance(&mut w, u32::from(BUILD_TICKS));
        let vehicle = w.unit(UnitId::new(w.last_id).unwrap()).unwrap();
        assert_eq!(vehicle.player(), RED);
        assert!(vehicle.can_attack_ground());
        assert_eq!(
            w.unit(boxed).unwrap().production(),
            Some((QUEUE_LIMIT - 1, 0))
        );
        assert!(!w.finished());
    }
}

#[test]
fn cancelling_a_boxed_queue_releases_the_last_id_for_an_open_factory() {
    for scout in [true, false] {
        let (mut w, boxed, open) = boxed_factory_skirmish(scout);
        // Isolate ID exhaustion from a shortage of funds.
        w.tick = 1 << 32;
        w.last_id = u32::MAX - 1;
        w.issue(RED, Command::Produce { unit: boxed }).unwrap();
        assert!(w.credits(RED) >= VEHICLE_COST);
        assert_eq!(w.spare_ids(), Some(0));
        let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        assert!(!w.finished());
        let produce = Command::Produce { unit: open };
        assert_eq!(w.issue(RED, produce), Err(Error::UnitIdsExhausted));
        w.issue(RED, Command::CancelProduction { unit: boxed })
            .unwrap();
        assert_eq!(w.spare_ids(), Some(1));
        w.issue(RED, produce).unwrap();
        assert_eq!(w.spare_ids(), Some(0));
        advance(&mut w, u32::from(BUILD_TICKS));
        assert_eq!(
            w.unit(UnitId::new(u32::MAX).unwrap()).unwrap().player(),
            RED
        );
        assert!(!w.finished());
    }
}

#[test]
fn checkpointed_commands_preserve_target_cleanup_and_blocked_production() {
    let mut w = world();
    let green = Player(2);
    let factory = w.spawn_factory(RED, pos(0, 0)).unwrap();
    let a = w.spawn(RED, pos(1, 0)).unwrap();
    let b = w.spawn(RED, pos(1, 1)).unwrap();
    w.spawn(RED, pos(0, 1)).unwrap();
    let enemy = w.spawn_factory(BLUE, pos(15, 15)).unwrap();
    let target = w.spawn(green, pos(3, 0)).unwrap();
    let mut loaded = w.clone();
    for tick in 0..55 {
        if tick % 7 == 0 {
            loaded = World::restore(loaded.land().clone(), &loaded.snapshot()).unwrap();
        }
        let mut issue = |player, cmd, expected| {
            assert_eq!(w.issue(player, cmd), expected);
            assert_eq!(loaded.issue(player, cmd), expected);
        };
        match tick {
            0 => {
                issue(RED, Command::Produce { unit: factory }, Ok(()));
                issue(BLUE, Command::Produce { unit: enemy }, Ok(()));
                for unit in [a, b] {
                    issue(RED, Command::Attack { unit, target }, Ok(()));
                }
            }
            19 => issue(RED, Command::Stop { unit: b }, Ok(())),
            24 => issue(
                RED,
                Command::Move {
                    unit: a,
                    to: pos(3, 3),
                },
                Ok(()),
            ),
            25 => {
                issue(
                    RED,
                    Command::Attack {
                        unit: a,
                        target: enemy,
                    },
                    Ok(()),
                );
                issue(
                    RED,
                    Command::Attack { unit: a, target },
                    Err(Error::UnknownUnit),
                );
                issue(
                    green,
                    Command::Stop { unit: target },
                    Err(Error::UnknownUnit),
                );
            }
            _ => {}
        }
        w.step().unwrap();
        loaded.step().unwrap();
        assert_eq!(loaded.snapshot(), w.snapshot(), "after tick {tick}");
        if tick == 20 {
            assert!(w.unit(target).is_none());
            assert_eq!(w.unit(a).unwrap().order(), Order::Idle);
            assert_eq!(w.unit(factory).unwrap().production(), Some((1, 0)));
        }
    }
    assert_eq!(w.unit(factory).unwrap().production(), Some((0, 0)));
    assert!(w.unit(enemy).unwrap().hp() < FACTORY_HP);
}

#[test]
fn ore_is_removed_on_loading_and_credited_once_per_delivery_across_resume() {
    let mut w = World::new(Land::arena(), 3);
    let factory = w.spawn_factory(RED, pos(0, 5)).unwrap();
    let unit = w.spawn(RED, pos(1, 5)).unwrap();
    let at = pos(4, 5);
    let harvest = Command::Harvest { unit, at };
    w.issue(RED, harvest).unwrap();
    advance(&mut w, 5);
    assert_eq!(
        (
            w.resources(at),
            w.unit(unit).unwrap().cargo(),
            w.credits(RED)
        ),
        (60, 100, 500)
    );
    let mut loaded = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    assert_eq!(loaded.unit(unit).unwrap().command(), Some(harvest));
    assert_eq!(loaded.unit(factory).unwrap().command(), None);
    for tick in 6..=18 {
        loaded.step().unwrap();
        w.step().unwrap();
        assert_eq!(loaded.snapshot(), w.snapshot());
        let cargo = w.unit(unit).unwrap().cargo();
        assert_eq!(
            w.credits(RED) + u32::from(cargo) + u32::from(w.resources(at)),
            660
        );
        assert_eq!(w.credits(RED), if tick < 12 { 600 } else { 660 });
    }
    assert_eq!(w.unit(unit).unwrap().order(), Order::Idle);
    assert_eq!(w.issue(RED, harvest), Err(Error::NoResources));

    let produce = Command::Produce { unit: factory };
    for _ in 0..5 {
        w.issue(RED, produce).unwrap();
    }
    assert_eq!(w.issue(RED, produce), Err(Error::QueueFull));
    assert_eq!(w.credits(RED), 160);
    advance(&mut w, 20);
    w.issue(RED, produce).unwrap();
    assert_eq!(
        World::restore(w.land().clone(), &w.snapshot())
            .unwrap()
            .credits(RED),
        60
    );
}

#[test]
fn simultaneous_workers_compete_for_one_tile_without_duplicating_ore() {
    let mut w = World::new(Land::arena(), 4);
    let at = pos(4, 5);
    w.spawn_factory(RED, pos(0, 5)).unwrap();
    let first = w.spawn(RED, pos(3, 5)).unwrap();
    w.spawn_factory(BLUE, pos(7, 5)).unwrap();
    let second = w.spawn(BLUE, pos(5, 5)).unwrap();
    for (player, unit) in [(BLUE, second), (RED, first)] {
        w.issue(player, Command::Harvest { unit, at }).unwrap();
    }
    w.step().unwrap();
    assert_eq!(w.unit(first).unwrap().cargo(), 100);
    assert_eq!(w.unit(second).unwrap().cargo(), 0);
    advance(&mut w, 20);
    assert_eq!(
        (w.credits(RED), w.credits(BLUE), w.resources(at)),
        (600, 560, 0)
    );
    assert_eq!(w.unit(first).unwrap().order(), Order::Idle);
    assert_eq!(w.unit(second).unwrap().order(), Order::Idle);
}

#[test]
fn factory_loss_and_interruption_preserve_the_last_load() {
    let mut w = World::new(Land::arena(), 5);
    let factory = w.spawn_factory(RED, pos(0, 5)).unwrap();
    w.set_initial_hp(factory, 1).unwrap();
    assert_eq!(w.unit(factory).unwrap().hp(), 2);
    let unit = w.spawn(RED, pos(3, 5)).unwrap();
    let enemy = w.spawn(BLUE, pos(0, 3)).unwrap();
    let harvest = Command::Harvest {
        unit,
        at: pos(4, 5),
    };
    w.issue(RED, harvest).unwrap();
    advance(&mut w, 9);
    assert_eq!(w.unit(unit).unwrap().cargo(), 60);
    w.issue(
        BLUE,
        Command::Attack {
            unit: enemy,
            target: factory,
        },
    )
    .unwrap();
    w.step().unwrap();
    assert!(w.unit(factory).is_none());
    assert_eq!(w.unit(unit).unwrap().order(), Order::Idle);
    assert_eq!(w.issue(RED, harvest), Err(Error::NoFactory));
    assert_eq!(w.set_initial_hp(unit, 50), Err(Error::InvalidInitialHp));
    let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    w.spawn_factory(RED, pos(0, 5)).unwrap();
    w.issue(RED, harvest).unwrap();
    w.issue(RED, Command::Stop { unit }).unwrap();
    advance(&mut w, 10);
    assert_eq!((w.unit(unit).unwrap().cargo(), w.credits(RED)), (60, 600));
    w.issue(RED, harvest).unwrap();
    advance(&mut w, 10);
    assert_eq!((w.unit(unit).unwrap().cargo(), w.credits(RED)), (0, 660));
}

#[test]
fn blocked_returns_wait_and_switch_to_an_accessible_factory() {
    let mut w = World::new(Land::arena(), 6);
    w.spawn_factory(RED, pos(0, 0)).unwrap();
    for at in [pos(1, 0), pos(0, 1), pos(1, 1)] {
        w.spawn(RED, at).unwrap();
    }
    let unit = w.spawn(RED, pos(3, 5)).unwrap();
    w.issue(
        RED,
        Command::Harvest {
            unit,
            at: pos(4, 5),
        },
    )
    .unwrap();
    advance(&mut w, 10);
    assert_eq!(w.unit(unit).unwrap().cargo(), 100);
    assert_eq!(w.credits(RED), 500);
    w.spawn_factory(RED, pos(12, 5)).unwrap_err(); // lake
    w.spawn_factory(RED, pos(14, 7)).unwrap();
    advance(&mut w, 50);
    assert_eq!(w.credits(RED), 660);
}

#[test]
fn destroyed_cargo_is_lost_and_cannot_be_recredited_by_a_checkpoint() {
    let mut w = World::new(Land::arena(), 7);
    w.spawn_factory(RED, pos(0, 5)).unwrap();
    let unit = w.spawn(RED, pos(3, 5)).unwrap();
    w.set_initial_hp(unit, 1).unwrap();
    let enemy = w.spawn(BLUE, pos(5, 5)).unwrap();
    let at = pos(4, 5);
    w.issue(RED, Command::Harvest { unit, at }).unwrap();
    w.step().unwrap();
    let reject =
        |world: &World| assert!(World::restore(world.land().clone(), &world.snapshot()).is_err());
    let mut forged = w.clone();
    forged.credits[0] += 100;
    forged.income[0] += 100;
    reject(&forged);
    let mut forged = w.clone();
    forged.remaining.insert(at, 160);
    reject(&forged);
    w.issue(
        BLUE,
        Command::Attack {
            unit: enemy,
            target: unit,
        },
    )
    .unwrap();
    w.step().unwrap();
    assert!(w.unit(unit).is_none());
    assert_eq!((w.resources(at), w.credits(RED)), (60, 500));
    assert_eq!(
        World::restore(w.land().clone(), &w.snapshot())
            .unwrap()
            .snapshot(),
        w.snapshot()
    );
}

#[test]
fn tutorial_wallets_are_fixed_at_setup_and_validated_on_restore() {
    let mut w = world();
    let red = w.spawn_factory(RED, pos(1, 1)).unwrap();
    assert_eq!(w.set_tutorial_credits(), Err(Error::InvalidTutorialCredits));
    let blue = w.spawn_factory(BLUE, pos(5, 5)).unwrap();
    let mut generic = w.clone();
    assert!(!generic.tutorial_credits());
    generic.issue(RED, Command::Produce { unit: red }).unwrap();
    assert_eq!(
        generic.set_tutorial_credits(),
        Err(Error::InvalidTutorialCredits)
    );
    w.set_tutorial_credits().unwrap();
    assert_eq!(w.set_tutorial_credits(), Err(Error::InvalidTutorialCredits));
    assert_eq!(w.spawn(Player(2), pos(8, 8)), Err(Error::InvalidPlayer));
    assert_eq!(
        w.issue(RED, Command::Produce { unit: red }),
        Err(Error::InsufficientCredits)
    );
    w.issue(BLUE, Command::Produce { unit: blue }).unwrap();
    w.step().unwrap();
    let mut bytes = w.snapshot();
    let restored = World::restore(w.land().clone(), &bytes).unwrap();
    assert!(restored.tutorial_credits());
    assert_eq!((restored.credits(RED), restored.credits(BLUE)), (0, 19_900));
    let mut vision = Vec::new();
    w.write_vision(&mut vision);
    let flag = bytes.len() - vision.len() - 5;
    for forged in [0, 2] {
        bytes[flag] = forged;
        assert!(World::restore(w.land().clone(), &bytes).is_err());
    }
    w.credits[0] = 100;
    assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
}

fn construction_world() -> (World, UnitId, UnitId) {
    let mut w = world();
    let builder = w.spawn(BLUE, pos(4, 4)).unwrap();
    let enemy = w.spawn(RED, pos(4, 2)).unwrap();
    w.set_tutorial_credits().unwrap();
    let plant = Combat {
        max_hp: 1,
        armor: 0,
        sight: 2,
        travel: Travel::Instant,
        max_temperature: 0,
        electronics: None,
        shield: None,
        weapon: None,
    };
    let recipe = Recipe {
        buildings: Building::ALL.map(|kind| {
            let (max_hp, price, ticks, demand) = match kind {
                Building::PowerPlant => (1, 900, 2, 0),
                Building::Factory => (300, 1_750, 3, 30),
                Building::Base => (400, 40, 4, 10),
                Building::Mine => (500, 50, 5, 15),
                Building::LandingZone | Building::Harbor | Building::Tower => {
                    unreachable!("outside standard recipe")
                }
                Building::Refinery => (600, 60, 6, 25),
            };
            Plan {
                footprint: crate::mesh::Footprint::SINGLE,
                combat: Combat { max_hp, ..plant },
                price,
                ticks,
                demand,
            }
        }),
        vehicle: Product {
            combat: Combat {
                max_hp: 240,
                armor: 15,
                sight: 3,
                travel: Travel::Instant,
                max_temperature: 0,
                electronics: None,
                shield: None,
                weapon: Some(Weapon {
                    rounds: 1,
                    effect: crate::world::Effect::Direct,
                    burst_hold: None,
                    magazine: None,
                    damage: 29,
                    range: 4.into(),
                    delay: 7,
                    harm: 2,
                }),
            },
            price: 625,
            ticks: 1_200,
        },
        carrier: Product {
            combat: Combat {
                max_hp: 175,
                ..plant
            },
            price: 50,
            ticks: 6,
        },
        capacity: 80,
        reach: 2,
    };
    w.set_construction(builder, recipe).unwrap();
    (w, builder, enemy)
}

#[test]
fn standard_recipes_reject_landing_authorization_and_forged_sites() {
    let (mut w, unit, _) = construction_world();
    let at = pos(4, 3);
    let building = Building::LandingZone;
    let mut forged = w.clone();
    forged.landing = Some(construction::SURFACE_PAD);
    assert!(World::restore(w.land().clone(), &forged.snapshot()).is_err());
    assert_eq!(w.construction_cost(building), None);
    assert!(!w.can_place(unit, building, at));
    assert_eq!(
        w.issue(BLUE, Command::Construct { unit, at, building }),
        Err(Error::WrongUnitType)
    );
    for role in [
        Role::Builder {
            order: Order::Idle,
            site: Some((building, at, 1, Footprint::SINGLE)),
        },
        Role::Building(building, Footprint::SINGLE),
    ] {
        w.units.get_mut(&unit).unwrap().role = role;
        assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
    }
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_ed_pads_use_paid_ids_and_need_the_registered_constructor() -> std::io::Result<()> {
    use crate::session::Session;
    let dir = std::env::var_os("MOON_WD").unwrap();
    let data = crate::archive::Archive::open(std::path::Path::new(&dir))?;
    let params = data.parameters()?;
    for n in [2, 5, 6, 8, 9, 10] {
        let (m, land) = data.mission(&format!("!ds_edmission{n}"))?;
        let launch = match n {
            2 => Session::ed2,
            5 => Session::ed5,
            6 => Session::ed6,
            8 => Session::ed8,
            9 => Session::ed9,
            _ => Session::ed10,
        };
        let game = launch(land, &m, &params, &data, 12)?.with_pad_manifest(1001, 2)?;
        let mut w = game.world().clone();
        let building = Building::LandingZone;
        assert_eq!(w.construction_cost(building), Some(500));
        assert_eq!(w.ed_pad(), None);
        if n == 5 || n == 9 {
            assert!(!w.has_constructor());
            let u = w.units().find(|u| u.player == BLUE).unwrap();
            let command = Command::Construct {
                unit: u.id,
                at: u.pos,
                building,
            };
            assert_eq!(w.issue(BLUE, command), Err(Error::WrongUnitType));
            let mut bad = w.clone();
            bad.accounts[1].building_orders[building as usize] = 1;
            bad.credits[1] -= 500;
            assert!(World::restore(w.land().clone(), &bad.snapshot()).is_err());
            // Exercise the grant callbacks directly, independently of the
            // objective's camera and polling delays.
            if n == 5 {
                let at = m.point(4).unwrap();
                let at = pos(at.x, at.y);
                w.tick = 500;
                w.ed5_ambush(&[at; 25]);
                w.ed5_switch();
                w.ed5_builder(at);
            } else {
                w.tick = 1347;
                w.ed9_builder();
            }
        }
        if n == 10 {
            // ED10 rejects even valid construction during the briefing.
            advance(&mut w, 1324);
        }
        let unit = w.constructor_id.unwrap();
        let p = w.unit(unit).unwrap().pos();
        let at = (p.y.saturating_sub(1)..=p.y + 1)
            .flat_map(|y| (p.x.saturating_sub(1)..=p.x + 1).map(move |x| pos(x, y)))
            .find(|&at| w.can_place(unit, building, at))
            .unwrap_or_else(|| panic!("ED{n} needs a clear site"));
        let before = w.credits(BLUE);
        w.issue(BLUE, Command::Construct { unit, at, building })
            .unwrap();
        advance(&mut w, 499);
        let mut w = World::restore(w.land().clone(), &w.snapshot())
            .unwrap_or_else(|e| panic!("ED{n} mid-site: {e}"));
        w.step().unwrap();
        let id = w.ed_pad().unwrap();
        let w = World::restore(w.land().clone(), &w.snapshot())
            .unwrap_or_else(|e| panic!("ED{n} completed: {e}"));
        assert_eq!(w.ed_pad(), Some(id));
        assert_eq!(w.ucs_pad(), None);
        assert_eq!(w.credits(BLUE), before - 500);
        let mut w = w;
        advance(&mut w, 60);
        let w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        assert_eq!(w.credits(BLUE), before + 501);
        assert_eq!(w.pad_in_transit(), 0);
        let mut w = w;
        assert_eq!(w.pad_carriers_in_transit(), 1);
        let first = w.pad_carrier_id(1).unwrap();
        w.step().unwrap();
        let w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        assert_eq!(w.pad_carriers_in_transit(), 0, "ED{n}");
        let second = w.pad_carrier_id(0).unwrap();
        assert!(second > first);
        for id in [first, second] {
            let u = w.unit(id).unwrap();
            assert!(u.is_carrier());
            assert_eq!(u.combat, w.recipe.unwrap().carrier.combat);
        }
        assert_eq!(w.credits(BLUE), before + 501);
    }
    Ok(())
}

#[test]
fn construction_reserves_site_and_id_and_only_charges_once() {
    let (mut w, unit, target) = construction_world();
    let mut forged = w.clone();
    forged.recipe.as_mut().unwrap().vehicle.combat.weapon = None;
    assert!(World::restore(forged.land().clone(), &forged.snapshot()).is_err());
    let at = pos(4, 3);
    let build = Command::Construct {
        unit,
        building: Building::Factory,
        at,
    };
    assert_eq!(w.issue(RED, build), Err(Error::WrongOwner));
    assert_eq!(
        w.issue(BLUE, Command::Attack { unit, target }),
        Err(Error::WrongUnitType)
    );
    w.issue(BLUE, build).unwrap();
    assert_eq!(w.issue(BLUE, build), Err(Error::Busy));
    assert_eq!(
        w.issue(
            BLUE,
            Command::Move {
                unit,
                to: pos(7, 7)
            }
        ),
        Err(Error::Busy)
    );
    assert_eq!(w.spawn(RED, at), Err(Error::Occupied));
    w.issue(
        RED,
        Command::Move {
            unit: target,
            to: at,
        },
    )
    .unwrap();
    w.step().unwrap();
    assert_eq!(w.unit(target).unwrap().pos(), pos(4, 2));
    assert_eq!(
        w.unit(unit).unwrap().construction(),
        Some((Building::Factory, at, 2))
    );
    assert_eq!(w.credits(BLUE), 18_250);
    let mut resumed = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    for _ in 0..2 {
        resumed.step().unwrap();
        w.step().unwrap();
        assert_eq!(resumed.snapshot(), w.snapshot());
    }
    let factory = w.units().find(|u| u.is_factory()).unwrap().id();
    assert_eq!(w.unit(factory).unwrap().hp(), 300);
    assert_eq!(
        w.issue(BLUE, Command::Produce { unit: factory }),
        Err(Error::NoPower)
    );
    assert_eq!(w.credits(BLUE), 18_250);
    w.accounts[1].building_orders[1] = 0;
    assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
}

#[test]
fn loss_of_power_pauses_paid_production_across_resume() {
    let (mut w, unit, enemy) = construction_world();
    let plant = Command::Construct {
        unit,
        at: pos(3, 4),
        building: Building::PowerPlant,
    };
    w.issue(BLUE, plant).unwrap();
    advance(&mut w, 2);
    w.issue(
        BLUE,
        Command::Construct {
            unit,
            at: pos(5, 4),
            building: Building::Factory,
        },
    )
    .unwrap();
    advance(&mut w, 3);
    let factory = w.units().find(|u| u.is_factory()).unwrap().id();
    let target = w.units().find(|u| u.is_power_plant()).unwrap().id();
    assert!(w.powered(factory));
    assert_eq!(w.spare_power(BLUE), Some(50));
    w.issue(BLUE, Command::Produce { unit: factory }).unwrap();
    advance(&mut w, 5);
    w.issue(
        RED,
        Command::Attack {
            unit: enemy,
            target,
        },
    )
    .unwrap();
    advance(&mut w, 10);
    assert!(!w.powered(factory));
    assert_eq!(w.unit(factory).unwrap().production(), Some((1, 1_195)));
    let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    w.issue(BLUE, plant).unwrap();
    advance(&mut w, 1_196);
    assert_eq!(w.unit(factory).unwrap().production(), Some((0, 0)));
    let tank = w.units().find(|u| u.weapon_damage() == Some(29)).unwrap();
    assert_eq!((tank.hp(), tank.armor(), tank.sight()), (240, 15, 3));
    let tank_id = tank.id();
    let mut forged = w.clone();
    forged.units.get_mut(&tank_id).unwrap().combat.armor += 1;
    assert!(World::restore(forged.land().clone(), &forged.snapshot()).is_err());
    let mut forged = w.clone();
    forged.credits[1] += 625;
    assert!(World::restore(forged.land().clone(), &forged.snapshot()).is_err());
    assert_eq!(w.credits(BLUE), 20_000 - 1_750 - 1_800 - 625);
    assert!(World::restore(w.land().clone(), &w.snapshot()).is_ok());
}

#[test]
fn destroyed_builder_releases_the_reserved_id_and_cancels_the_site() {
    let (mut w, unit, enemy) = construction_world();
    w.set_initial_hp(unit, 1).unwrap();
    let at = pos(4, 3);
    w.issue(
        BLUE,
        Command::Construct {
            unit,
            at: pos(3, 4),
            building: Building::PowerPlant,
        },
    )
    .unwrap();
    advance(&mut w, 2);
    w.last_id = u32::MAX - 1;
    w.issue(
        BLUE,
        Command::Construct {
            unit,
            at,
            building: Building::Factory,
        },
    )
    .unwrap();
    assert_eq!(w.spawn(BLUE, pos(9, 10)), Err(Error::UnitIdsExhausted));
    w.issue(
        RED,
        Command::Attack {
            unit: enemy,
            target: unit,
        },
    )
    .unwrap();
    advance(&mut w, 4);
    assert!(w.unit(unit).is_none());
    let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    assert_eq!(w.credits(BLUE), 17_350);
    assert_eq!(w.spawn(RED, at).unwrap().get(), u32::MAX);
}

#[test]
fn setup_cannot_have_losses_or_reload_progress() {
    let (mut w, builder, enemy) = construction_world();
    let mut forged = w.clone();
    forged.units.remove(&builder);
    assert!(World::restore(w.land().clone(), &forged.snapshot()).is_err());
    let Role::Vehicle { reload, .. } = &mut w.units.get_mut(&enemy).unwrap().role else {
        unreachable!()
    };
    *reload = 1;
    assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
}

fn first_powered_factory() -> World {
    let (mut w, unit, _) = construction_world();
    for (building, at, duration) in [
        (Building::PowerPlant, pos(3, 4), 2),
        (Building::Factory, pos(5, 4), 3),
    ] {
        w.issue(BLUE, Command::Construct { unit, building, at })
            .unwrap();
        advance(&mut w, duration);
    }
    w
}

#[test]
fn lesson_buildings_reserve_charge_resume_and_share_power() {
    let mut w = first_powered_factory();
    let unit = w.units().find(|u| u.is_builder()).unwrap().id();
    for (building, kind, at, hp, ticks, price, spare) in [
        (Building::Base, 5, pos(4, 3), 400, 4, 40, 40),
        (Building::Mine, 9, pos(3, 3), 500, 5, 50, 25),
        (Building::Refinery, 10, pos(3, 5), 600, 6, 60, 0),
    ] {
        let command = Command::Construct { unit, at, building };
        let before = w.credits(BLUE);
        assert_eq!(w.issue(RED, command), Err(Error::WrongOwner));
        w.issue(BLUE, command).unwrap();
        assert_eq!(w.spawn(RED, at), Err(Error::Occupied));
        advance(&mut w, ticks - 1);
        let mut resumed = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        assert!(!resumed.ordered_building(building));
        assert_eq!(
            resumed.unit(unit).unwrap().construction(),
            Some((building, at, 1))
        );
        resumed.step().unwrap();
        w.step().unwrap();
        assert_eq!(resumed.snapshot(), w.snapshot());
        assert_eq!(w.credits(BLUE), before - price);
        let built = w.units().find(|u| u.pos() == at).unwrap();
        assert_eq!(built.building().map(Building::kind), Some(kind));
        assert!(w.ordered_building(building));
        assert_eq!(built.hp(), hp);
        let id = built.id();
        assert!(w.powered(id));
        assert_eq!(w.spare_power(BLUE), Some(spare));
        assert_eq!(
            w.issue(
                BLUE,
                Command::Move {
                    unit: id,
                    to: pos(4, 5)
                }
            ),
            Err(Error::WrongUnitType)
        );
        if building == Building::Base {
            assert_eq!(w.unit(id).unwrap().production(), Some((0, 0)));
            assert!(!w.unit(id).unwrap().is_factory());
        } else {
            assert_eq!(
                w.issue(BLUE, Command::Produce { unit: id }),
                Err(Error::WrongUnitType)
            );
        }
        assert_eq!(
            w.issue(
                BLUE,
                Command::Construct {
                    unit,
                    building,
                    at: pos(4, 5)
                }
            ),
            Err(Error::Busy)
        );
        let mut forged = w.clone();
        forged.units.get_mut(&id).unwrap().role =
            Role::Building(Building::Factory, Footprint::SINGLE);
        assert!(World::restore(forged.land().clone(), &forged.snapshot()).is_err());
        let mut forged = w.clone();
        forged.credits[1] += price;
        assert!(World::restore(forged.land().clone(), &forged.snapshot()).is_err());
        w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    }
    // An undersupplied grid leaves the last consumer off across a restore.
    w.recipe.as_mut().unwrap().capacity -= 1;
    let w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    let refinery = w
        .units()
        .find(|u| u.building() == Some(Building::Refinery))
        .unwrap();
    assert!(!w.powered(refinery.id()));
    assert_eq!(w.spare_power(BLUE), Some(25 - 1));
}

fn both_producers() -> (World, UnitId, UnitId) {
    let mut w = first_powered_factory();
    let unit = w.units().find(|u| u.is_builder()).unwrap().id();
    w.issue(
        BLUE,
        Command::Construct {
            unit,
            at: pos(4, 3),
            building: Building::Base,
        },
    )
    .unwrap();
    advance(&mut w, 4);
    let factory = w.units().find(|u| u.is_factory()).unwrap().id();
    let base = w
        .units()
        .find(|u| u.building() == Some(Building::Base))
        .unwrap()
        .id();
    (w, base, factory)
}

#[test]
fn powered_base_and_factory_pause_and_resume_both_queues() {
    let (mut w, base, factory) = both_producers();
    let plant = w.units().find(|u| u.is_power_plant()).unwrap().id();
    let builder = w.units().find(|u| u.is_builder()).unwrap().id();
    let enemy = w.units().find(|u| u.player() == RED).unwrap().id();
    assert_eq!((w.vehicle_cost(base), w.vehicle_ticks(base)), (50, 6));
    let credits = w.credits(BLUE);
    for unit in [base, factory] {
        w.issue(BLUE, Command::Produce { unit }).unwrap();
    }
    advance(&mut w, 5);
    w.issue(
        RED,
        Command::Attack {
            unit: enemy,
            target: plant,
        },
    )
    .unwrap();
    advance(&mut w, 12);
    assert_eq!(w.unit(base).unwrap().production(), Some((1, 1)));
    assert_eq!(w.unit(factory).unwrap().production(), Some((1, 1195)));
    assert_eq!(
        w.issue(BLUE, Command::Produce { unit: base }),
        Err(Error::NoPower)
    );
    assert_eq!(w.credits(BLUE), credits - 625 - 50);
    let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    w.issue(
        BLUE,
        Command::Construct {
            unit: builder,
            at: pos(3, 4),
            building: Building::PowerPlant,
        },
    )
    .unwrap();
    advance(&mut w, 2);
    let truck = w.units().find(|u| u.is_carrier()).unwrap();
    assert_eq!(
        (truck.range(), truck.fire_delay(), truck.command()),
        (0, 0, None)
    );
    let id = truck.id();
    assert_eq!(
        w.issue(
            BLUE,
            Command::Attack {
                unit: id,
                target: enemy
            }
        ),
        Err(Error::WrongUnitType)
    );
    assert_eq!(
        w.issue(
            BLUE,
            Command::Harvest {
                unit: id,
                at: pos(4, 4)
            }
        ),
        Err(Error::NoRefinery)
    );
    advance(&mut w, 1194);
    let tank = w
        .units()
        .find(|u| u.weapon_damage().is_some())
        .unwrap()
        .id();
    assert_eq!(
        w.issue(
            BLUE,
            Command::Harvest {
                unit: tank,
                at: pos(4, 4)
            }
        ),
        Err(Error::WrongUnitType)
    );
    assert_eq!(w.credits(BLUE), credits - 625 - 50 - 900);
    let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    w.accounts[1].production[1].launched = 0;
    assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
}

#[test]
fn destroyed_base_cancels_all_reservations_without_recording_launches() {
    let (mut w, base, factory) = both_producers();
    let enemy = w.units().find(|u| u.player() == RED).unwrap().id();
    w.units.get_mut(&base).unwrap().hp = 1;
    w.last_id = u32::MAX - 2;
    let initial = w.credits(BLUE);
    let order = Command::Produce { unit: base };
    w.issue(BLUE, order).unwrap();
    w.issue(BLUE, order).unwrap();
    assert_eq!(
        w.issue(BLUE, Command::Produce { unit: factory }),
        Err(Error::UnitIdsExhausted)
    );
    w.issue(
        RED,
        Command::Attack {
            unit: enemy,
            target: base,
        },
    )
    .unwrap();
    w.step().unwrap();
    let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    assert_eq!(w.credits(BLUE), initial - 100);
    assert!(!w.produced_at_least(Building::Base, 1));
    w.issue(BLUE, Command::Produce { unit: factory }).unwrap();
    assert!(World::restore(w.land().clone(), &w.snapshot()).is_ok());
    w.accounts[1].production[1].paid = 0;
    assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
}

fn before_first_vehicle() -> World {
    let mut w = first_powered_factory();
    let factory = w.units().find(|u| u.is_factory()).unwrap().id();
    w.issue(BLUE, Command::Produce { unit: factory }).unwrap();
    advance(&mut w, 1199);
    w
}

#[test]
fn saved_work_cannot_overlap_the_first_construction_and_vehicle_timers() {
    let restore_at = |w: &World, tick: u64| {
        let mut state = w.clone();
        state.tick = tick;
        World::restore(w.land().clone(), &state.snapshot())
    };
    assert!(restore_at(&first_powered_factory(), 3).is_err());
    let w = before_first_vehicle();
    // Accepting an earlier launch here would leave an unrestorable vehicle
    // after a single tick. At the exact boundary both saves must work.
    assert!(restore_at(&w, 1203).is_err());
    let mut resumed = restore_at(&w, 1204).unwrap();
    resumed.step().unwrap();
    assert!(resumed.units().any(|u| u.weapon_damage() == Some(29)));
    assert!(restore_at(&resumed, 1205).is_ok());
}

#[test]
fn accepted_single_byte_changes_allow_another_save_after_production() {
    // The first launch changes both the queue and the living unit count.
    // Check every byte so this keeps covering the timers as the layout evolves.
    let w = before_first_vehicle();
    let mut bytes = w.snapshot();
    for offset in 0..bytes.len() {
        let original = bytes[offset];
        for replacement in 0..=u8::MAX {
            if replacement == original {
                continue;
            }
            bytes[offset] = replacement;
            let Ok(mut loaded) = World::restore(w.land().clone(), &bytes) else {
                continue;
            };
            assert_eq!(loaded.snapshot(), bytes);
            loaded.step().unwrap();
            assert!(
                World::restore(w.land().clone(), &loaded.snapshot()).is_ok(),
                "failed after replacing byte {offset} ({original}) with {replacement}"
            );
        }
        bytes[offset] = original;
    }
}

#[test]
fn ore_requires_a_complete_load_and_a_later_delivery() {
    let mut w = World::new(Land::arena(), 3);
    let at = pos(4, 5);
    let unit = w.spawn(RED, at).unwrap();
    let income = |world: &World, amount: u8| {
        let mut state = world.clone();
        state.remaining.insert(at, state.resources(at) - amount);
        state.income[0] += u32::from(amount);
        state.credits[0] += u32::from(amount);
        World::restore(state.land().clone(), &state.snapshot())
    };
    w.tick = 2;
    assert!(income(&w, 100).is_err()); // never had a factory
    w.tick = 0;
    w.spawn_factory(RED, pos(3, 5)).unwrap();
    w.tick = 1;
    assert!(income(&w, 100).is_err()); // loading and delivery cannot share a tick
    w.tick = 2;
    assert!(income(&w, 1).is_err()); // still ore left on the tile
    assert!(income(&w, 100).is_ok());
    w.issue(RED, Command::Harvest { unit, at }).unwrap();
    w.step().unwrap();
    let Role::Vehicle { cargo, .. } = &mut w.units.get_mut(&unit).unwrap().role else {
        unreachable!()
    };
    *cargo = 50;
    w.income[0] += 50;
    w.credits[0] += 50;
    assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
}

pub(crate) fn builder_recipe() -> Recipe {
    let mut recipe = construction_world().0.recipe.unwrap();
    for plan in &mut recipe.buildings {
        plan.price = 100;
        plan.ticks = 2;
    }
    recipe.carrier.ticks = 2;
    recipe.vehicle.ticks = 2;
    recipe.vehicle.price = 1_050;
    recipe.vehicle.combat.weapon.as_mut().unwrap().damage = 200;
    recipe.reach = 4;
    recipe
}

#[test]
fn builder_setup_rejects_missing_duplicate_or_extra_participants_atomically() {
    let recipe = builder_recipe();
    for slots in [&[0][..], &[0, 2], &[0, 0, 1], &[0, 1, 2, 3, 4]] {
        let mut w = world();
        for (x, &slot) in slots.iter().enumerate() {
            w.spawn(Player(slot), pos(x as u16, 0)).unwrap();
        }
        let before = w.snapshot();
        assert_eq!(w.set_builders(recipe), Err(Error::InvalidProfile));
        assert_eq!(w.snapshot(), before);
    }
    let mut w = world();
    w.spawn(RED, pos(4, 4)).unwrap();
    w.spawn(BLUE, pos(6, 4)).unwrap();
    w.set_builders(recipe).unwrap();
    assert!(w.builder_skirmish());
    assert!(!w.tutorial_credits());
    assert_eq!(w.spawn(Player(2), pos(1, 1)), Err(Error::InvalidPlayer));
    assert_eq!(w.spawn_factory(BLUE, pos(7, 4)), Err(Error::WrongUnitType));
    assert!(w.set_builders(recipe).is_err());
    let mut forged = w.clone();
    forged.last_id += 1;
    forged.tick = 1;
    assert!(World::restore(w.land().clone(), &forged.snapshot()).is_err());
}

#[test]
fn simultaneous_sites_have_exclusive_tiles_and_stable_completion_ids() {
    let mut w = world();
    let red = w.spawn(RED, pos(4, 4)).unwrap();
    let blue = w.spawn(BLUE, pos(6, 4)).unwrap();
    w.set_builders(builder_recipe()).unwrap();
    let plant = |unit, at| Command::Construct {
        unit,
        at,
        building: Building::PowerPlant,
    };
    let center = pos(5, 4);
    w.issue(BLUE, plant(blue, center)).unwrap();
    assert_eq!(w.issue(RED, plant(red, center)), Err(Error::Occupied));
    assert_eq!((w.credits(RED), w.credits(BLUE)), (1500, 1400));
    let mut forged = w.clone();
    forged.accounts.swap(0, 1);
    assert!(World::restore(w.land().clone(), &forged.snapshot()).is_err());
    w.issue(RED, plant(red, pos(3, 4))).unwrap();
    w.step().unwrap();
    let mut forged = w.clone();
    let Role::Builder {
        site: Some((_, at, _, _)),
        ..
    } = &mut forged.units.get_mut(&red).unwrap().role
    else {
        unreachable!()
    };
    *at = center;
    assert!(World::restore(w.land().clone(), &forged.snapshot()).is_err());
    let mut resumed = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    resumed.step().unwrap();
    w.step().unwrap();
    assert_eq!(w.snapshot(), resumed.snapshot());
    assert_eq!(
        w.units()
            .filter(|u| u.is_power_plant())
            .map(Unit::player)
            .collect::<Vec<_>>(),
        [RED, BLUE]
    );
    for p in [RED, BLUE] {
        assert_eq!(w.spare_power(p), Some(80));
    }
}

#[test]
fn builder_draw_requires_exhausting_the_last_transport_opportunity() {
    let land = Land::flat(16, 16)
        .unwrap()
        .with_deposit(6, 3, 100)
        .with_deposit(13, 13, 255);
    let mut w = World::new(land, 7);
    let unit = w.spawn(RED, pos(4, 4)).unwrap();
    w.spawn(BLUE, pos(14, 14)).unwrap();
    let mut recipe = builder_recipe();
    recipe.vehicle.price = 1200;
    w.set_builders(recipe).unwrap();
    for (building, at) in [
        (Building::PowerPlant, pos(3, 4)),
        (Building::Base, pos(5, 4)),
        (Building::Mine, pos(5, 3)),
        (Building::Refinery, pos(5, 5)),
        (Building::Factory, pos(4, 3)),
    ] {
        w.issue(RED, Command::Construct { unit, building, at })
            .unwrap();
        advance(&mut w, 2);
    }
    let base = w
        .units()
        .find(|u| u.building() == Some(Building::Base))
        .unwrap()
        .id();
    w.issue(RED, Command::Produce { unit: base }).unwrap();
    advance(&mut w, 2);
    let carrier = w.units().find(|u| u.is_carrier()).unwrap().id();
    // The final load and three half-price sales exactly fund one launch.
    w.units.remove(&unit);
    assert_eq!(w.credits(RED), 950);
    assert!(w.can_arm(RED));
    w.issue(
        RED,
        Command::Harvest {
            unit: carrier,
            at: pos(5, 3),
        },
    )
    .unwrap();
    w.step().unwrap();
    assert_eq!(w.unit(carrier).unwrap().cargo(), 100);
    let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    assert!(w.can_arm(RED));
    let mut short = w.clone();
    short.recipe.as_mut().unwrap().vehicle.price += 1;
    assert!(!short.can_arm(RED));
    let mut forged = w.clone();
    let Role::Vehicle { cargo, .. } = &mut forged.units.get_mut(&carrier).unwrap().role else {
        unreachable!()
    };
    *cargo = 0;
    assert!(World::restore(w.land().clone(), &forged.snapshot()).is_err());
    let mut lost = w.clone();
    lost.units.remove(&carrier);
    assert!(World::restore(w.land().clone(), &lost.snapshot()).is_ok());
    assert!(!lost.can_arm(RED)); // the other deposit is outside mine reach
    w.step().unwrap();
    assert_eq!(w.credits(RED), 1050);
    for at in [pos(5, 4), pos(5, 3), pos(5, 5)] {
        let unit = w.unit_at(at).unwrap().id();
        w.issue(
            RED,
            Command::Sell {
                unit,
                enabled: true,
            },
        )
        .unwrap();
    }
    advance(&mut w, 100);
    assert_eq!(w.credits(RED), 1200);
    let factory = w.units().find(|u| u.is_factory()).unwrap().id();
    w.issue(RED, Command::Produce { unit: factory }).unwrap();
    assert_eq!(w.credits(RED), 0);
    assert!(w.can_arm(RED));
    advance(&mut w, 2);
    assert!(w.units().any(|u| u.weapon_damage().is_some()));
    assert!(World::restore(w.land().clone(), &w.snapshot()).is_ok());
}

#[test]
fn last_building_sale_cannot_fund_an_allied_factory() {
    let mut w = world();
    let ally = Player(2);
    let red = w.spawn(RED, pos(4, 4)).unwrap();
    w.spawn(BLUE, pos(13, 13)).unwrap();
    let donor = w.spawn(ally, pos(9, 4)).unwrap();
    let mut recipe = builder_recipe();
    recipe.vehicle.price = 2700;
    w.set_builders(recipe).unwrap();
    w.set_teams(&[0, 1, 0]).unwrap();
    for (owner, unit, building, at) in [
        (RED, red, Building::PowerPlant, pos(3, 4)),
        (RED, red, Building::Factory, pos(5, 4)),
        (ally, donor, Building::Mine, pos(9, 3)),
    ] {
        w.issue(owner, Command::Construct { unit, building, at })
            .unwrap();
        advance(&mut w, 2);
    }
    let mine = w.unit_at(pos(9, 3)).unwrap().id();
    w.issue(
        ally,
        Command::Sell {
            unit: mine,
            enabled: true,
        },
    )
    .unwrap();
    advance(&mut w, 99);
    assert_eq!((w.credits(RED), w.credits(ally)), (1300, 1400));
    let mut short = w.clone();
    short.recipe.as_mut().unwrap().vehicle.price += 1;
    assert!(short.can_arm(RED)); // The donor's builder would survive the sale.
    short.units.remove(&donor);
    assert!(short.finished());

    // At the original price a gift is still possible on the last tick.
    w.units.remove(&donor);
    let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    assert!(w.can_give(ally, RED));
    assert!(w.can_arm(RED));
    w.step().unwrap();
    assert_eq!(w.credits(ally), 1450);
    assert!(!w.can_give(ally, RED));
    assert!(!w.can_arm(RED));
    assert!(w.finished());
    assert_eq!(w.winner(), None);
    assert!(
        World::restore(w.land().clone(), &w.snapshot())
            .unwrap()
            .finished()
    );
}

#[test]
fn selling_a_spare_base_opens_the_only_factory_exit_and_pays_the_shortfall() {
    let mut w = world();
    let red = w.spawn(RED, pos(1, 1)).unwrap();
    let blue = w.spawn(BLUE, pos(2, 2)).unwrap();
    let mut recipe = builder_recipe();
    recipe.vehicle.price = 1250;
    w.set_builders(recipe).unwrap();
    for (building, at) in [
        (Building::Factory, pos(0, 0)),
        (Building::PowerPlant, pos(0, 1)),
        (Building::Base, pos(1, 0)),
    ] {
        w.issue(
            RED,
            Command::Construct {
                unit: red,
                building,
                at,
            },
        )
        .unwrap();
        advance(&mut w, 2);
    }
    w.units.remove(&red);
    w.issue(
        BLUE,
        Command::Construct {
            unit: blue,
            building: Building::PowerPlant,
            at: pos(1, 1),
        },
    )
    .unwrap();
    advance(&mut w, 2);
    w.units.remove(&blue);
    let factory = w.unit_at(pos(0, 0)).unwrap().id();
    let base = w.unit_at(pos(1, 0)).unwrap().id();
    assert!(!w.factory_exit_possible(factory, None));
    assert!(w.can_arm(RED));
    let mut short = w.clone();
    short.recipe.as_mut().unwrap().vehicle.price += 1;
    assert!(short.finished()); // The plant must stay to power the factory.

    w.issue(
        RED,
        Command::Sell {
            unit: base,
            enabled: true,
        },
    )
    .unwrap();
    advance(&mut w, 99);
    let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    assert_eq!(w.credits(RED), 1200);
    assert!(!w.finished());
    w.step().unwrap();
    assert_eq!(w.credits(RED), 1250);
    assert!(w.factory_exit_possible(factory, None));
    w.issue(RED, Command::Produce { unit: factory }).unwrap();
    advance(&mut w, 2);
    let vehicle = w.unit_at(pos(1, 0)).unwrap();
    assert_eq!(vehicle.player(), RED);
    assert!(vehicle.weapon_damage().is_some());
    World::restore(w.land().clone(), &w.snapshot()).unwrap();
}

#[test]
fn builders_draw_only_after_the_last_refundable_site_finishes() {
    let mut w = world();
    let red = w.spawn(RED, pos(2, 2)).unwrap();
    let blue = w.spawn(BLUE, pos(12, 12)).unwrap();
    let mut recipe = builder_recipe();
    recipe.vehicle.price = 1300;
    w.set_builders(recipe).unwrap();
    for (player, unit, at) in [(RED, red, pos(2, 3)), (BLUE, blue, pos(12, 13))] {
        w.issue(
            player,
            Command::Construct {
                unit,
                at,
                building: Building::Base,
            },
        )
        .unwrap();
    }
    assert!(!w.finished());
    advance(&mut w, 1);
    assert!(!w.finished());
    let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    // A refund would exactly cover a power plant, a factory and a vehicle.
    let mut refunded = w.clone();
    refunded
        .issue(RED, Command::CancelConstruction { unit: red })
        .unwrap();
    advance(&mut refunded, 1);
    assert!(!refunded.finished());
    assert!(refunded.can_arm(RED));
    assert!(!refunded.can_arm(BLUE));
    advance(&mut w, 1);
    assert!(w.finished());
    assert_eq!(w.winner(), None);
    assert!(
        World::restore(w.land().clone(), &w.snapshot())
            .unwrap()
            .finished()
    );
}

#[test]
fn builder_kill_cancels_only_the_victims_site_and_survives_terminal_restore() {
    let mut w = world();
    let unit = w.spawn(RED, pos(4, 4)).unwrap();
    let blue = w.spawn(BLUE, pos(6, 4)).unwrap();
    w.set_builders(builder_recipe()).unwrap();
    for (building, at) in [
        (Building::PowerPlant, pos(3, 4)),
        (Building::Factory, pos(4, 3)),
    ] {
        w.issue(RED, Command::Construct { unit, building, at })
            .unwrap();
        advance(&mut w, 2);
    }
    let factory = w.units().find(|u| u.is_factory()).unwrap().id();
    w.issue(RED, Command::Produce { unit: factory }).unwrap();
    advance(&mut w, 2);
    let tank = w
        .units()
        .find(|u| u.weapon_damage().is_some())
        .unwrap()
        .id();
    w.issue(
        BLUE,
        Command::Construct {
            unit: blue,
            building: Building::Base,
            at: pos(7, 4),
        },
    )
    .unwrap();
    w.issue(
        RED,
        Command::Attack {
            unit: tank,
            target: blue,
        },
    )
    .unwrap();
    w.step().unwrap();
    assert_eq!(w.winner(), Some(RED));
    let w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    assert_eq!(w.accounts[1].cancelled, Some(Building::Base));
    assert_eq!(w.accounts[0].cancelled, None);
    assert_eq!(w.credits(BLUE), 1400);
}

fn traveling_vehicle(w: &mut World, at: Pos, straight: u16) -> UnitId {
    let id = w.spawn(RED, at).unwrap();
    let mut combat = w.unit(id).unwrap().combat;
    combat.travel = Travel::vehicle(straight);
    w.set_initial_profile(id, combat, 100).unwrap();
    id
}

#[test]
fn timed_steps_charge_before_moving_and_resume_during_a_diagonal() {
    let mut w = world();
    let unit = traveling_vehicle(&mut w, pos(1, 1), 10);
    assert_eq!(w.unit(unit).unwrap().diagonal_ticks(), 13);
    // An AI can keep redirecting its chase without restarting each step.
    for x in [8, 8, 9, 8, 7, 8, 9, 10, 8, 8] {
        w.issue(
            RED,
            Command::Move {
                unit,
                to: pos(x, 1),
            },
        )
        .unwrap();
        assert_eq!(w.unit(unit).unwrap().pos(), pos(1, 1));
        w.step().unwrap();
    }
    assert_eq!(w.unit(unit).unwrap().pos(), pos(2, 1));
    let to = pos(3, 2);
    w.issue(RED, Command::Move { unit, to }).unwrap();
    advance(&mut w, 12);
    assert_eq!(w.unit(unit).unwrap().travel_progress(), 12);
    assert_eq!(w.unit(unit).unwrap().pos(), pos(2, 1));
    let mut restored = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    w.step().unwrap();
    restored.step().unwrap();
    assert_eq!(w.snapshot(), restored.snapshot());
    assert_eq!(w.unit(unit).unwrap().pos(), to);
    assert_eq!(w.unit(unit).unwrap().travel_progress(), 0);
    assert_eq!(w.unit(unit).unwrap().command(), None);
}

#[test]
fn timing_does_not_reserve_a_destination_or_bank_stopped_time() {
    let mut w = world();
    let slow = traveling_vehicle(&mut w, pos(1, 1), 5);
    let fast = w.spawn(RED, pos(3, 1)).unwrap();
    let to = pos(2, 1);
    w.issue(RED, Command::Move { unit: slow, to }).unwrap();
    advance(&mut w, 3);
    w.issue(RED, Command::Move { unit: fast, to }).unwrap();
    advance(&mut w, 2);
    assert_eq!(w.unit(fast).unwrap().pos(), to);
    assert_eq!(w.unit(slow).unwrap().travel_progress(), 0);
    assert_eq!(w.unit(slow).unwrap().pos(), pos(1, 1));
    w.issue(
        RED,
        Command::Move {
            unit: fast,
            to: pos(3, 1),
        },
    )
    .unwrap();
    advance(&mut w, 4);
    w.issue(RED, Command::Stop { unit: slow }).unwrap();
    assert_eq!(w.unit(slow).unwrap().travel_progress(), 0);
    w.issue(RED, Command::Move { unit: slow, to }).unwrap();
    advance(&mut w, 4);
    assert_eq!(w.unit(slow).unwrap().pos(), pos(1, 1));
    w.step().unwrap();
    assert_eq!(w.unit(slow).unwrap().pos(), to);
}

#[test]
fn invalid_speed_and_impossible_motion_cannot_enter_saves() {
    let mut w = world();
    let unit = traveling_vehicle(&mut w, pos(1, 1), 8);
    let factory = w.spawn_factory(RED, pos(4, 3)).unwrap();
    let profile = w.unit(unit).unwrap().combat;
    assert_eq!(
        w.set_initial_profile(factory, profile, 100),
        Err(Error::InvalidProfile)
    );
    w.issue(
        RED,
        Command::Move {
            unit,
            to: pos(2, 2),
        },
    )
    .unwrap();
    advance(&mut w, 10);
    let save = w.snapshot();
    // Verify the fields before injecting faults. A valid paved time
    // could otherwise be mistaken for an invalid movement counter.
    let times = [8u16, 8, 0, 0, 10].map(u16::to_le_bytes);
    assert_eq!(&save[44..54], times.as_flattened());
    for (offset, value) in [
        (44, 0u16),
        (44, u16::MAX),
        (46, 0),
        (46, u16::MAX),
        (48, u16::MAX),
        (50, u16::MAX),
        (52, 11),
    ] {
        let mut bad = save.clone();
        bad[offset..offset + 2].copy_from_slice(&value.to_le_bytes());
        assert!(World::restore(w.land().clone(), &bad).is_err());
    }
    w.units.get_mut(&factory).unwrap().combat.travel = profile.travel;
    assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
    w.units.get_mut(&factory).unwrap().combat.travel = Travel::Instant;
    w.issue(RED, Command::Stop { unit }).unwrap();
    w.units.get_mut(&unit).unwrap().travel_progress = 1;
    assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
}

mod sites;

#[test]
fn carriers_use_the_ordered_mine_and_reroute_when_refinery_loses_power() {
    use Building::{Mine, PowerPlant, Refinery};
    let (mut w, _, _) = construction_world();
    let mut place = |kind, x, y| {
        w.place(
            BLUE,
            pos(x, y),
            Role::Building(kind, crate::mesh::Footprint::SINGLE),
        )
        .unwrap()
    };
    place(PowerPlant, 5, 6);
    place(Mine, 5, 7);
    place(Refinery, 6, 6);
    let plant = place(PowerPlant, 10, 9);
    let mine = place(Mine, 10, 10);
    // Equidistant. The earlier ID wins.
    place(Refinery, 11, 9);
    place(Refinery, 9, 9);
    let truck = w.place_vehicle(BLUE, pos(10, 11), true).unwrap();
    let at = pos(10, 10);
    w.remaining.insert(at, 25);
    w.remaining.insert(pos(5, 7), 50);
    w.issue(BLUE, Command::Harvest { unit: truck, at }).unwrap();
    w.tick_harvest();
    assert_eq!(w.unit(truck).unwrap().cargo(), 25);
    assert_eq!(w.resources(pos(5, 7)), 50);
    w.units.get_mut(&truck).unwrap().pos = pos(12, 9);
    let destination = |world: &World| {
        world
            .carrier_refineries(BLUE)
            .find_map(|(mine, site)| (mine == at).then_some(site))
    };
    assert_eq!(destination(&w), Some(pos(11, 9)));
    let mut outage = w.clone();
    w.tick_harvest();
    assert_eq!(w.unit(truck).unwrap().cargo(), 0);
    outage.units.remove(&plant);
    assert_eq!(destination(&outage), Some(pos(6, 6)));
    outage.tick_harvest();
    assert_eq!(outage.unit(truck).unwrap().cargo(), 25);
    outage.units.get_mut(&truck).unwrap().pos = pos(7, 6);
    outage.tick_harvest();
    assert_eq!(outage.unit(truck).unwrap().cargo(), 0);
    // A destroyed mine never silently changes a carrier's order.
    let mut lost = w;
    lost.units.remove(&mine);
    lost.tick_harvest();
    assert_eq!(lost.unit(truck).unwrap().command(), None);
}

// ED7 and ED8 give the default production tank a separate anti-air mount.
// A custom single-gun product must not inherit it, even after restoring.
pub(super) fn check_ed_factory_mounts(game: crate::session::Session) {
    let mut w = game.world().clone();
    let mut goal = game.objective();
    let mut selected = w.recipe.unwrap().vehicle;
    selected.combat.travel = Travel::vehicle(5);
    selected.price = 781;
    selected.ticks = 4;
    w.select_factory_design([11 << 16, 19 << 16], selected, false)
        .unwrap();
    if w.ed7() {
        w.set_supply_product(Some(crate::parameters::SupplyAmmo {
            gun: "fixture",
            ammo: "fixture",
            capacity: 100,
            rounds: selected.combat.weapon.unwrap().rounds,
            price: 0,
            weight: 1,
        }))
        .unwrap();
    }
    while w.tick() < 880 {
        let before = goal.before_battle(&mut w);
        w.advance_clock().unwrap();
        goal.after_battle(&w, before);
    }
    let factory = w
        .units()
        .find(|u| u.is_factory() && w.powered(u.id()))
        .unwrap()
        .id();
    let before = w.credits(BLUE);
    w.issue(BLUE, Command::Produce { unit: factory }).unwrap();
    w.step().unwrap();
    let restore = |w: &World| World::restore(w.land().clone(), &w.snapshot());
    let mut w = restore(&w).unwrap();
    assert_eq!(w.unit(factory).unwrap().production(), Some((1, 3)));
    advance(&mut w, 3);
    let mut w = restore(&w).unwrap();
    assert_eq!(w.credits(BLUE), before - selected.price);
    let tank = w.units().last().unwrap();
    assert_eq!(tank.player, BLUE);
    assert_eq!(tank.combat, selected.combat);
    assert_eq!(tank.air.weapon, AirWeapon::None);
    let id = tank.id();
    if w.ed7() {
        for (player, expected) in [(BLUE, 45), (RED, 20)] {
            let mut bad = w.clone();
            let equipped = |u: &Unit| u.player == player && u.air.separate().is_some();
            assert_eq!(w.units().filter(|u| equipped(u)).count(), expected);
            let original = w.units().find(|u| equipped(u)).unwrap().id();
            bad.units.get_mut(&original).unwrap().air = AirDefense::default();
            assert!(restore(&bad).is_err());
        }
        w.ed7_equip(id);
    } else {
        w.ed8_equip(id);
    }
    assert!(restore(&w).is_err());
}

#[test]
fn rally_rejects_invalid_sites_and_destinations_without_losing_a_valid_point() {
    let mut w = world();
    let site = w.spawn_factory(RED, pos(1, 1)).unwrap();
    let vehicle = w.spawn(RED, pos(2, 1)).unwrap();
    let point = pos(12, 13);
    w.spawn_factory(BLUE, point).unwrap();
    w.set_teams(&[0, 1]).unwrap();
    let rally = |unit, to| Command::Rally { unit, to };
    // Occupants never affect acceptance, including a hidden enemy factory.
    w.issue(RED, rally(site, Some(point))).unwrap();
    let good = w.snapshot();
    assert_eq!(
        World::restore(w.land().clone(), &good)
            .unwrap()
            .rally_point(site),
        Some(point)
    );
    for (player, unit, to, err) in [
        (BLUE, site, None, Error::WrongOwner),
        (RED, vehicle, None, Error::WrongUnitType),
        (
            RED,
            UnitId::new(100).unwrap(),
            Some(point),
            Error::UnknownUnit,
        ),
        (RED, site, Some(pos(1, 1)), Error::Blocked),
        (RED, site, Some(pos(u16::MAX, 0)), Error::Blocked),
    ] {
        assert_eq!(w.issue(player, rally(unit, to)), Err(err));
        assert_eq!(w.snapshot(), good);
    }
    let offset = good.windows(4).position(|b| b == [12, 0, 13, 0]).unwrap();
    for bytes in [[1, 0, 1, 0], [16, 0, 13, 0], [12, 0, 0xff, 0xff]] {
        let mut bad = good.clone();
        bad[offset..offset + 4].copy_from_slice(&bytes);
        assert!(World::restore(w.land().clone(), &bad).is_err());
    }
}

#[test]
fn rally_retargets_a_blocked_exit_across_restore() {
    let mut w = world();
    let factory = w.spawn_factory(RED, pos(0, 0)).unwrap();
    let guard = w.spawn(RED, pos(1, 0)).unwrap();
    w.spawn(RED, pos(0, 1)).unwrap();
    w.spawn(RED, pos(1, 1)).unwrap();
    let rally = |p| Command::Rally {
        unit: factory,
        to: Some(p),
    };
    w.issue(RED, rally(pos(1, 10))).unwrap();
    w.issue(RED, Command::Produce { unit: factory }).unwrap();
    advance(&mut w, 20);
    assert_eq!(w.unit(factory).unwrap().production(), Some((1, 0)));
    let to = pos(10, 4);
    w.issue(RED, rally(to)).unwrap();
    let mut resumed = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    resumed
        .issue(
            RED,
            Command::Move {
                unit: guard,
                to: pos(2, 0),
            },
        )
        .unwrap();
    resumed.step().unwrap();
    let launched = resumed.unit_at(pos(1, 0)).unwrap();
    assert_eq!(
        launched.command(),
        Some(Command::Move {
            unit: launched.id(),
            to
        })
    );
    assert_eq!(resumed.credits(RED), 400);
    assert_eq!(resumed.rally_point(factory), Some(to));
}

#[test]
fn rally_launches_a_builder_base_carrier_with_its_normal_move_order() {
    let mut w = world();
    let unit = w.spawn(RED, pos(4, 4)).unwrap();
    w.spawn(BLUE, pos(14, 14)).unwrap();
    w.set_builders(builder_recipe()).unwrap();
    for (building, at) in [
        (Building::PowerPlant, pos(3, 4)),
        (Building::Base, pos(5, 4)),
    ] {
        w.issue(RED, Command::Construct { unit, building, at })
            .unwrap();
        advance(&mut w, 2);
    }
    let base = w.unit_at(pos(5, 4)).unwrap().id();
    let to = pos(10, 3);
    w.issue(
        RED,
        Command::Rally {
            unit: base,
            to: Some(to),
        },
    )
    .unwrap();
    w.issue(RED, Command::Produce { unit: base }).unwrap();
    let mut resumed = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    advance(&mut resumed, 2);
    let carrier = resumed.units().find(|u| u.is_carrier()).unwrap();
    assert_eq!(
        carrier.command(),
        Some(Command::Move {
            unit: carrier.id(),
            to
        })
    );
    assert_eq!(resumed.rally_point(base), Some(to));
    World::restore(resumed.land().clone(), &resumed.snapshot()).unwrap();
}

#[test]
fn team_builders_can_avoid_a_draw_by_funding_one_factory() {
    let mut w = world();
    let ally = Player(2);
    let sites =
        [(RED, 2), (BLUE, 12), (ally, 7)].map(|(p, x)| (p, w.spawn(p, pos(x, 2)).unwrap(), x));
    let mut recipe = builder_recipe();
    recipe.vehicle.price = 1300;
    w.set_builders(recipe).unwrap();
    w.set_teams(&[0, 1, 0]).unwrap();
    for (player, unit, x) in sites {
        w.issue(
            player,
            Command::Construct {
                unit,
                at: pos(x, 3),
                building: Building::Base,
            },
        )
        .unwrap();
    }
    assert!(!w.finished());
    assert!(w.can_arm(BLUE)); // Can still withdraw the paid site.
    assert!(w.can_arm(RED));
    let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    advance(&mut w, 2);
    assert!(!w.can_arm(BLUE));
    assert!(w.can_arm(RED));
    for (building, at) in [
        (Building::PowerPlant, pos(3, 2)),
        (Building::Factory, pos(2, 1)),
    ] {
        w.issue(
            RED,
            Command::Construct {
                unit: sites[0].1,
                building,
                at,
            },
        )
        .unwrap();
        advance(&mut w, 2);
    }
    let unit = w.unit_at(pos(2, 1)).unwrap().id();
    let buy = Command::Produce { unit };
    assert_eq!(w.issue(RED, buy), Err(Error::InsufficientCredits));
    w.issue(
        ally,
        Command::Give {
            to: RED,
            amount: 100,
        },
    )
    .unwrap();
    w.issue(RED, buy).unwrap();
    advance(&mut w, 2);
    assert!(
        w.units()
            .any(|u| u.player == RED && u.weapon_damage().is_some())
    );
    World::restore(w.land().clone(), &w.snapshot()).unwrap();
}

#[test]
fn two_collectors_cannot_count_the_same_deposit_twice() {
    for ore in [99, 100] {
        let mut w = World::new(Land::flat(16, 16).unwrap().with_deposit(4, 4, ore), 1);
        w.spawn_factory(RED, pos(2, 4)).unwrap();
        let scout = Combat {
            travel: Travel::vehicle(2),
            ..Combat::STOCK
        };
        w.spawn_profile(RED, pos(3, 5), scout, 100).unwrap();
        w.spawn_profile(RED, pos(3, 4), scout, 100).unwrap();
        w.spawn_profile(BLUE, pos(12, 12), scout, 100).unwrap();
        let ally = Player(2);
        let lost = w.spawn_profile(ally, pos(10, 3), scout, 100).unwrap();
        w.set_teams(&[1, 0, 1]).unwrap();
        w.issue(
            RED,
            Command::Give {
                to: ally,
                amount: u32::MAX,
            },
        )
        .unwrap();
        w.step().unwrap();
        w.units.remove(&lost);
        let w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        assert_eq!(w.finished(), ore < 100);
    }
}

#[test]
fn cancel_unpowered_skirmish_producers_refunds_each_product_once() {
    let mut w = world();
    let unit = w.spawn(RED, pos(4, 4)).unwrap();
    w.spawn(BLUE, pos(12, 12)).unwrap();
    w.set_builders(builder_recipe()).unwrap();
    for (building, at) in [
        (Building::PowerPlant, pos(3, 4)),
        (Building::Base, pos(5, 4)),
        (Building::Factory, pos(4, 3)),
    ] {
        w.issue(RED, Command::Construct { unit, building, at })
            .unwrap();
        advance(&mut w, 2);
    }
    let plant = w.unit_at(pos(3, 4)).unwrap().id();
    let base = w.unit_at(pos(5, 4)).unwrap().id();
    let factory = w.unit_at(pos(4, 3)).unwrap().id();
    let initial = w.credits(RED);
    for unit in [base, factory] {
        w.issue(RED, Command::Produce { unit }).unwrap();
    }
    w.step().unwrap();
    w.units.remove(&plant);
    let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    for unit in [base, factory] {
        let before = w.credits(RED);
        assert!(!w.powered(unit));
        let cancel = Command::CancelProduction { unit };
        assert_eq!(w.issue(BLUE, cancel), Err(Error::WrongOwner));
        assert_eq!(w.credits(RED), before);
        assert_eq!(w.unit(unit).unwrap().production(), Some((1, 1)));
        w.issue(RED, cancel).unwrap();
        assert_eq!(w.credits(RED), before + w.vehicle_cost(unit));
        assert_eq!(w.unit(unit).unwrap().production(), Some((0, 0)));
        let saved = w.snapshot();
        assert_eq!(w.issue(RED, cancel), Err(Error::QueueEmpty));
        assert_eq!(w.snapshot(), saved);
        w = World::restore(w.land().clone(), &saved).unwrap();
    }
    assert_eq!(w.credits(RED), initial);
    assert_eq!(
        w.issue(RED, Command::CancelProduction { unit }),
        Err(Error::WrongUnitType)
    );
    let mut bad = w.clone();
    bad.credits[0] += 1;
    assert!(World::restore(bad.land().clone(), &bad.snapshot()).is_err());
}

#[test]
fn cancel_blocked_factory_releases_capacity_and_prevents_a_ghost_launch() {
    let mut w = world();
    let unit = w.spawn_factory(RED, pos(0, 0)).unwrap();
    let guard = w.spawn(RED, pos(1, 0)).unwrap();
    w.spawn(RED, pos(0, 1)).unwrap();
    w.spawn(RED, pos(1, 1)).unwrap();
    let free = w.spare_ids();
    let before = w.credits(RED);
    for _ in 0..2 {
        w.issue(RED, Command::Produce { unit }).unwrap();
    }
    advance(&mut w, u32::from(BUILD_TICKS));
    let cancel = Command::CancelProduction { unit };
    w.issue(RED, cancel).unwrap();
    assert_eq!(w.unit(unit).unwrap().production(), Some((1, 0)));
    let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    w.issue(RED, cancel).unwrap();
    assert_eq!(w.spare_ids(), free);
    assert_eq!(w.credits(RED), before);
    w.issue(
        RED,
        Command::Move {
            unit: guard,
            to: pos(2, 0),
        },
    )
    .unwrap();
    w.step().unwrap();
    assert!(w.unit_at(pos(1, 0)).is_none());
    w.issue(RED, Command::Produce { unit }).unwrap();
    assert_eq!(w.unit(unit).unwrap().production(), Some((1, BUILD_TICKS)));
    advance(&mut w, u32::from(BUILD_TICKS));
    let saved = w.snapshot();
    assert_eq!(w.issue(RED, cancel), Err(Error::QueueEmpty));
    assert_eq!(w.snapshot(), saved);
    assert_eq!(w.credits(RED), before - VEHICLE_COST);
}

#[test]
fn repeat_production_waits_for_a_power_plant_and_resumes_at_the_same_tick() {
    let mut w = world();
    let builder = w.spawn(RED, pos(4, 4)).unwrap();
    w.spawn(BLUE, pos(13, 13)).unwrap();
    w.set_builders(builder_recipe()).unwrap();
    let build = |building, at| Command::Construct {
        unit: builder,
        building,
        at,
    };
    w.issue(RED, build(Building::Base, pos(5, 4))).unwrap();
    advance(&mut w, 2);
    let unit = w.unit_at(pos(5, 4)).unwrap().id();
    let on = Command::RepeatProduction {
        unit,
        enabled: true,
    };
    assert_eq!(w.issue(BLUE, on), Err(Error::WrongOwner));
    assert_eq!(
        w.issue(
            RED,
            Command::RepeatProduction {
                unit: builder,
                enabled: true
            }
        ),
        Err(Error::WrongUnitType)
    );
    let free = w.spare_ids();
    let before = w.credits(RED);
    w.issue(RED, on).unwrap();
    advance(&mut w, 5);
    assert!(w.repeat_production(unit));
    assert_eq!(w.credits(RED), before);
    assert_eq!(w.spare_ids(), free);
    w.issue(RED, build(Building::PowerPlant, pos(3, 4)))
        .unwrap();
    w.step().unwrap();
    let mut restored = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    let credits = w.credits(RED);
    for current in [&mut w, &mut restored] {
        current.step().unwrap();
        assert_eq!(current.credits(RED), credits - current.vehicle_cost(unit));
        assert_eq!(current.unit(unit).unwrap().production(), Some((1, 1)));
        current
            .issue(RED, Command::CancelProduction { unit })
            .unwrap();
        assert!(!current.repeat_production(unit));
        advance(current, 4);
        assert_eq!(current.credits(RED), credits);
        assert_eq!(current.unit(unit).unwrap().production(), Some((0, 0)));
        assert!(!current.units().any(Unit::is_carrier));
    }
    assert_eq!(w.snapshot(), restored.snapshot());
    World::restore(w.land().clone(), &w.snapshot()).unwrap();
}

#[test]
fn repeat_production_never_buys_a_second_item_behind_a_blocked_exit() {
    let mut w = world();
    let unit = w.spawn_factory(RED, pos(0, 0)).unwrap();
    for at in [pos(1, 0), pos(0, 1), pos(1, 1)] {
        w.spawn(RED, at).unwrap();
    }
    let before = w.credits(RED);
    w.issue(
        RED,
        Command::RepeatProduction {
            unit,
            enabled: true,
        },
    )
    .unwrap();
    advance(&mut w, 100);
    assert_eq!(w.credits(RED), before - VEHICLE_COST);
    assert_eq!(w.unit(unit).unwrap().production(), Some((1, 0)));
    let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    w.issue(RED, Command::Produce { unit }).unwrap();
    w.issue(RED, Command::CancelProduction { unit }).unwrap();
    assert!(w.repeat_production(unit));
    assert_eq!(w.unit(unit).unwrap().production(), Some((1, 0)));
    w.issue(RED, Command::CancelProduction { unit }).unwrap();
    assert!(!w.repeat_production(unit));
    w.step().unwrap();
    assert_eq!(w.credits(RED), before);
}

#[test]
fn repeat_production_yields_to_manual_orders_and_never_reuses_an_id() {
    let mut w = world();
    let first = w.spawn_factory(RED, pos(3, 3)).unwrap();
    let second = w.spawn_factory(RED, pos(9, 9)).unwrap();
    w.issue(
        RED,
        Command::RepeatProduction {
            unit: first,
            enabled: true,
        },
    )
    .unwrap();
    w.last_id = u32::MAX - 1;
    w.issue(RED, Command::Produce { unit: second }).unwrap();
    let before = w.credits(RED);
    advance(&mut w, u32::from(BUILD_TICKS) + 2);
    assert_eq!(w.last_id, u32::MAX);
    assert_eq!(w.credits(RED), before);
    assert_eq!(w.unit(first).unwrap().production(), Some((0, 0)));
    assert_eq!(
        w.unit(UnitId::new(u32::MAX).unwrap()).unwrap().pos(),
        pos(9, 8)
    );
}
