use super::*;

fn vehicle() -> Combat {
    Combat {
        max_hp: 100,
        travel: Travel::vehicle(32),
        weapon: Some(Weapon::test_gun()),
        ..Combat::STOCK
    }
}

#[test]
fn repair_rates_are_limited_to_eligible_placements_at_tick_zero() {
    let mut w = world();
    let unit = w.spawn_profile(RED, pos(2, 2), vehicle(), 50).unwrap();
    let stock = w.spawn(RED, pos(4, 2)).unwrap();
    let (mut builders, builder, _) = construction_world();
    assert!(builders.set_self_repair(builder, 1).is_err());
    assert!(w.set_self_repair(stock, 1).is_err());
    assert!(w.set_self_repair(unit, 0).is_err());
    assert!(w.set_self_repair(unit, 101).is_err());
    assert_eq!(w.units[&unit].self_repair(), 0);
    w.set_self_repair(unit, 100).unwrap();
    assert!(w.set_initial_profile(unit, Combat::STOCK, 100).is_err());
    w.step().unwrap();
    assert!(w.set_self_repair(unit, 1).is_err());
    assert_eq!(w.units[&unit].self_repair(), 100);
}

#[test]
fn stationary_guard_repairs_every_sixteen_ticks_and_caps_after_restore() {
    let mut w = world();
    let to = pos(2, 2);
    let unit = w.spawn_profile(RED, to, vehicle(), 85).unwrap();
    w.set_self_repair(unit, 10).unwrap();
    let guard = Command::AttackMove { unit, to };
    w.issue(RED, guard).unwrap();
    advance(&mut w, 15);
    assert_eq!(w.units[&unit].hp(), 85);
    let mut resumed = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    assert_eq!(resumed.units[&unit].self_repair(), 10);
    for (ticks, hp) in [(1, 95), (15, 95), (1, 100), (16, 100)] {
        advance(&mut w, ticks);
        advance(&mut resumed, ticks);
        assert_eq!(w.units[&unit].command(), Some(guard));
        assert_eq!(w.units[&unit].hp(), hp);
        assert_eq!(resumed.snapshot(), w.snapshot());
    }
}

#[test]
fn repair_precedes_an_otherwise_lethal_shot_on_the_same_tick() {
    let mut w = world();
    let target = w.spawn_profile(RED, pos(2, 2), vehicle(), 20).unwrap();
    let unit = w.spawn_profile(BLUE, pos(3, 2), vehicle(), 100).unwrap();
    w.set_self_repair(target, 10).unwrap();
    advance(&mut w, 15);
    w.issue(BLUE, Command::Attack { unit, target }).unwrap();
    w.step().unwrap();
    assert_eq!(w.units[&target].hp(), 5);
}

#[test]
fn paying_for_a_step_and_arriving_both_suppress_repair() {
    let mut w = world();
    let from = pos(2, 2);
    let to = pos(3, 2);
    let unit = w.spawn_profile(RED, from, vehicle(), 50).unwrap();
    w.set_self_repair(unit, 10).unwrap();
    w.issue(RED, Command::Move { unit, to }).unwrap();
    advance(&mut w, 16);
    assert_eq!(w.units[&unit].pos(), from);
    assert_eq!(w.units[&unit].travel_progress(), 16);
    assert_eq!(w.units[&unit].hp(), 50);
    advance(&mut w, 16);
    assert_eq!(w.units[&unit].pos(), to);
    assert_eq!(w.units[&unit].command(), None);
    assert_eq!(w.units[&unit].hp(), 50);
    advance(&mut w, 16);
    assert_eq!(w.units[&unit].hp(), 60);
}

#[test]
fn disabled_electronics_skip_the_repair_until_the_next_boundary() {
    let mut w = world();
    let profile = Combat {
        electronics: Some(Electronics {
            threshold: 10,
            recovers: true,
        }),
        ..vehicle()
    };
    let unit = w.spawn_profile(RED, pos(2, 2), profile, 50).unwrap();
    w.set_self_repair(unit, 10).unwrap();
    advance(&mut w, 15);
    w.units.get_mut(&unit).unwrap().ion_hit(12);
    w.step().unwrap();
    assert!(w.units[&unit].electronics_offline());
    assert_eq!(w.units[&unit].hp(), 50);
    w.step().unwrap();
    assert!(!w.units[&unit].electronics_offline());
    assert_eq!(w.units[&unit].hp(), 50);
    advance(&mut w, 15);
    assert_eq!(w.units[&unit].hp(), 60);
}

#[test]
fn placed_factory_repairs_on_the_same_clock() {
    let mut w = world();
    let factory = w.spawn_factory(RED, pos(4, 4)).unwrap();
    w.set_initial_hp(factory, 50).unwrap();
    let initial = w.units[&factory].hp();
    w.set_self_repair(factory, 7).unwrap();
    advance(&mut w, 15);
    assert_eq!(w.units[&factory].hp(), initial);
    w.step().unwrap();
    assert_eq!(w.units[&factory].hp(), initial + 7);
}

#[test]
fn snapshots_reject_empty_excessive_and_ineligible_repair_rates() {
    let mut w = world();
    let placed = w.spawn_profile(RED, pos(2, 2), vehicle(), 50).unwrap();
    w.set_self_repair(placed, 9).unwrap();
    let bytes = w.snapshot();
    // No optional tables, layers or air mounts. Fixed header followed by
    // the first ID, tags, tile and HP, then the little-endian repair rate.
    let offset = 26 + 4 + 1 + 4 + 2;
    assert_eq!(&bytes[offset..offset + 2], &9u16.to_le_bytes());
    for rate in [0u16, 101, u16::MAX] {
        let mut forged = bytes.clone();
        forged[offset..offset + 2].copy_from_slice(&rate.to_le_bytes());
        assert!(matches!(
            World::restore(w.land().clone(), &forged),
            Err(Error::InvalidSnapshot)
        ));
    }
    let stock = w.spawn(BLUE, pos(10, 10)).unwrap();
    w.units.get_mut(&stock).unwrap().self_repair = 9;
    assert!(matches!(
        World::restore(w.land().clone(), &w.snapshot()),
        Err(Error::InvalidSnapshot)
    ));
}

#[test]
fn timed_movement_interchange_repair() {
    use crate::{
        interchange::mission_with_orders,
        session::Session,
        turns::{Host, MachineId, OrderSource},
    };
    let mut w = World::new(Land::arena(), 12);
    let parked = w.spawn_profile(RED, pos(3, 3), vehicle(), 50).unwrap();
    let moving = w.spawn_profile(RED, pos(4, 3), vehicle(), 50).unwrap();
    for id in [parked, moving] {
        w.set_self_repair(id, 7).unwrap();
    }
    // The live Docker test resumes these four slots at tick 15.
    // All bases are damaged, so the first host must actually repair
    // even if the pilot immediately moves both ground vehicles.
    for (slot, at) in [pos(1, 1), pos(30, 1), pos(30, 14), pos(1, 14)]
        .into_iter()
        .enumerate()
    {
        let factory = w.spawn_factory(Player(slot as u8), at).unwrap();
        w.set_initial_hp(factory, 75).unwrap();
        w.set_self_repair(factory, 1).unwrap();
    }
    let to = pos(5, 3);
    // Share one mid-flight save between the native interchange and the
    // four-peer live test. Stopping the guns cannot recall the salvo.
    let rocket = Weapon {
        effect: Effect::PointRocket(RocketKind::Updated),
        rounds: 2,
        damage: 18,
        range: 4.into(),
        delay: 30,
        burst_hold: Some(0),
        harm: RocketKind::Updated.harm(),
        magazine: None,
    };
    let launcher = w
        .spawn_profile(
            RED,
            pos(2, 1),
            Combat {
                weapon: Some(rocket),
                ..vehicle()
            },
            100,
        )
        .unwrap();
    w.set_linked_guns(launcher, 4).unwrap();
    let target = w
        .spawn_profile(
            BLUE,
            pos(6, 1),
            Combat {
                armor: 25,
                ..vehicle()
            },
            100,
        )
        .unwrap();
    let game = Session::new(w, 4)
        .unwrap()
        .with_teams(&[0, 1, 0, 1])
        .unwrap()
        .with_fog()
        .unwrap();
    let end = mission_with_orders(game, "repair", 15, |game| {
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        let w = game.world();
        let order = match w.tick() {
            0 => Some(Command::Move { unit: moving, to }),
            10 => Some(Command::Attack {
                unit: launcher,
                target,
            }),
            15 => {
                assert_eq!(w.projectile_trails().count(), 1);
                assert_eq!(w.unit(target).unwrap().hp(), 100);
                Some(Command::Stop { unit: launcher })
            }
            _ => None,
        };
        if let Some(order) = order {
            let mut source = OrderSource::new(MachineId(0), game.next_sequences()[0]).unwrap();
            assert!(host.submit(source.issue(order).unwrap()).unwrap());
        }
        assert_eq!(
            w.unit(parked).unwrap().hp(),
            50 + 7 * (w.tick() / 16) as u16
        );
        assert_eq!(w.unit(moving).unwrap().hp(), 50);
        host.seal().unwrap()
    });
    assert!(
        end.world()
            .units()
            .filter(|u| u.is_factory())
            .all(|u| u.hp() == 152)
    );
    assert_eq!(end.world().unit(target).unwrap().hp(), 52);
    assert_eq!(end.world().unit(parked).unwrap().hp(), 64);
    assert_eq!(end.world().unit(moving).unwrap().pos(), to);
    assert_eq!(end.world().unit(moving).unwrap().hp(), 50);
}
