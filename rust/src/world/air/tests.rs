use super::*;
use crate::replay::{self, Recorder};
use crate::session::Session;
use crate::turns::{Host, MachineId, OrderSource};
use std::io::Write;

const GUNNER: Player = Player(0);
const PILOT: Player = Player(1);
fn p(x: u16, y: u16) -> Pos {
    Pos { x, y }
}

fn gun(damage: u16) -> Weapon {
    Weapon {
        rounds: 1,
        damage,
        delay: 40,
        range: 8.into(),
        harm: 2,
        effect: crate::world::Effect::Direct,
        burst_hold: Some(3),
        magazine: Some(Magazine {
            capacity: 4,
            cost: 2,
            period: 45,
        }),
    }
}

fn exercise(main: bool, air: AirWeapon) -> (World, UnitId, UnitId) {
    let mut world = World::new(Land::arena(), 12);
    let unarmed = Combat {
        max_hp: 500,
        armor: 0,
        sight: 5,
        max_temperature: 0,
        electronics: None,
        shield: None,
        travel: Travel::vehicle(2),
        weapon: None,
    };
    let unit = world
        .spawn_profile(
            GUNNER,
            p(5, 4),
            Combat {
                weapon: main.then(|| gun(13)),
                ..unarmed
            },
            100,
        )
        .unwrap();
    world.configure_aviation(unit, None, air).unwrap();
    let target = world.spawn_profile(PILOT, p(6, 4), unarmed, 100).unwrap();
    world
        .configure_aviation(target, Some(true), AirWeapon::None)
        .unwrap();
    (world, unit, target)
}

#[test]
fn promotions_extend_shared_and_separate_mounts_from_their_own_base_range() {
    let short = Weapon {
        range: 4.into(),
        ..gun(7)
    };
    for (air, base) in [(AirWeapon::Shared, 8), (AirWeapon::Separate(short), 4)] {
        let (w, id, target) = exercise(true, air);
        let mut shooter = w.unit(id).unwrap().clone();
        let mut plane = w.unit(target).unwrap().clone();
        for (kills, bonus) in [(0, 0), (3, 0), (4, 1), (59, 1), (60, 2)] {
            for _ in shooter.kills()..kills {
                shooter.credit_kill();
            }
            assert_eq!(shooter.range(), 8 + bonus);
            assert_eq!(shooter.anti_air_range(), Some(base + bonus));
            // Switch the target between the two domains at the exact firing
            // boundary. A one-tile lateral offset still fits the half-tile
            // tolerance, a second one requires another step.
            for (flight, reach) in [
                (Flight::new(false), 8 + bonus),
                (Flight::cruising(), base + bonus),
            ] {
                plane.flight = Some(flight);
                let from = shooter.pos();
                for (offset, inside) in [(1, true), (2, false)] {
                    plane.pos = p(from.x + reach, from.y + offset);
                    let visible_reach = if plane.airborne() {
                        shooter.anti_air_reaches(plane.pos())
                    } else {
                        shooter.ground_reaches(plane.pos())
                    };
                    assert_eq!(visible_reach, inside);
                    assert_eq!(shooter.reaches_target_from(from, &plane), inside);
                    assert_eq!(shooter.firing_gap(&plane), u32::from(!inside));
                }
            }
        }
        assert_eq!(shooter.air.weapon, air);
        assert_eq!(shooter.combat.weapon, Some(gun(13)));
    }
}

#[test]
fn a_promoted_flak_vehicle_retains_scaled_reach_and_remains_air_only() {
    let flak = Weapon {
        range: WeaponRange::from_parameters(8, true).unwrap(),
        ..gun(7)
    };
    let (w, id, _) = exercise(false, AirWeapon::Separate(flak));
    let mut shooter = w.unit(id).unwrap().clone();
    // The displayed tile count rounds up. The underlying half-tile
    // precision still excludes a shot one row off the axis.
    for (kills, reach) in [(4, 7), (60, 8)] {
        for _ in shooter.kills()..kills {
            shooter.credit_kill();
        }
        assert_eq!(shooter.anti_air_range(), Some(reach));
        assert!(shooter.anti_air_reaches(p(5 + reach, 4)));
        assert!(!shooter.anti_air_reaches(p(5 + reach, 5)));
        assert_eq!(shooter.range(), 0);
        assert!(!shooter.ground_reaches(p(6, 4)));
    }
}

#[test]
fn takeoff_and_landing_recheck_target_class() {
    for (ground, anti) in [
        (true, AirWeapon::None),
        (false, AirWeapon::Separate(gun(7))),
    ] {
        let (mut w, unit, target) = exercise(ground, anti);
        let attack = Command::Attack { unit, target };
        assert_eq!(
            w.issue(
                PILOT,
                Command::Attack {
                    unit: target,
                    target: unit
                }
            ),
            Err(Error::WrongUnitType)
        );
        assert_eq!(w.issue(GUNNER, attack).is_ok(), ground);
        w.issue(
            PILOT,
            Command::Move {
                unit: target,
                to: p(7, 4),
            },
        )
        .unwrap();
        for t in 1..=40 {
            w.step().unwrap();
            let u = w.unit(unit).unwrap();
            let plane = w.unit(target).unwrap();
            if t == 23 {
                assert!(plane.airborne());
                assert!(u.command().is_none());
                assert_eq!(w.issue(GUNNER, attack).is_ok(), !ground);
            }
            if t == 40 {
                assert!(!w.unit(target).unwrap().airborne());
                assert!(w.unit(unit).unwrap().command().is_none());
                assert_eq!(w.issue(GUNNER, attack).is_ok(), ground);
            }
            let save = w.snapshot();
            w = World::restore(Land::arena(), &save).unwrap();
        }
        assert_eq!(w.unit(target).unwrap().hp(), if ground { 487 } else { 493 });
    }
}

#[test]
fn skirmish_beam_cannot_start_before_the_shooter_finishes_takeoff() {
    let beam = Weapon {
        rounds: 2,
        harm: 5,
        effect: crate::world::Effect::Beam(crate::world::Beam::Electric),
        burst_hold: Some(9),
        ..gun(146)
    };
    for (rotor, launch) in [(false, 9), (true, 31)] {
        for air in [
            AirWeapon::None,
            AirWeapon::Shared,
            AirWeapon::Separate(beam),
        ] {
            let (mut w, unit, target) = exercise(true, AirWeapon::None);
            w.units.get_mut(&unit).unwrap().combat.weapon = Some(beam);
            w.configure_aviation(unit, Some(rotor), air).unwrap();
            if air != AirWeapon::None {
                // The target takes off immediately, then hovers over water.
                w.configure_aviation(target, Some(false), AirWeapon::None)
                    .unwrap();
                w.issue(
                    PILOT,
                    Command::Move {
                        unit: target,
                        to: p(10, 4),
                    },
                )
                .unwrap();
            }
            w.issue(GUNNER, Command::Attack { unit, target }).unwrap();
            for _ in 1..launch {
                w.step().unwrap();
                assert!(w.shots().is_empty());
            }
            for elapsed in 0..=8 {
                w.step().unwrap();
                let shooter = w.unit(unit).unwrap();
                assert_eq!(shooter.fire_check_ticks(), 19 - elapsed);
                assert_eq!(
                    shooter.check.unwrap().separate,
                    air == AirWeapon::Separate(beam)
                );
                let save = w.snapshot();
                w = World::restore(Land::arena(), &save).unwrap();
                assert_eq!(w.snapshot(), save);
                if elapsed > 0 {
                    // Cruise itself is legal here. Only the beam's launch
                    // predates cruise, with reload and ammunition consistent.
                    let mut early = w.clone();
                    early.tick -= 1;
                    assert!(early.valid_flight(early.unit(unit).unwrap()));
                    assert!(World::restore(Land::arena(), &early.snapshot()).is_err());
                }
            }
            assert_eq!(w.unit(target).unwrap().hp(), 354);
        }
    }
}

#[test]
fn liftoff_cancels_a_ground_chase_before_the_next_step() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 1);
    let from = p(2, 4);
    let unit = w.spawn(GUNNER, from).unwrap();
    let mut combat = w.unit(unit).unwrap().combat;
    combat.travel = Travel::vehicle(2);
    let target = w.spawn_profile(PILOT, p(11, 4), combat, 100).unwrap();
    w.configure_aviation(target, Some(false), AirWeapon::None)
        .unwrap();
    w.issue(GUNNER, Command::Attack { unit, target }).unwrap();
    w.issue(
        PILOT,
        Command::Move {
            unit: target,
            to: p(12, 4),
        },
    )
    .unwrap();
    w.step().unwrap();
    assert!(w.unit(target).unwrap().airborne());
    assert_eq!(w.unit(unit).unwrap().pos(), from);
    assert!(w.unit(unit).unwrap().command().is_none());
}

#[test]
fn anti_air_vehicles_keep_their_mounts_through_tunnel_gates() {
    let at = p(4, 3);
    for air in [AirWeapon::Shared, AirWeapon::Separate(gun(7))] {
        let land = Land::flat(16, 16).unwrap().with_tunnel(at.x, at.y);
        let mut w = World::new(land.clone(), 12);
        w.setup_tunnels(&[at]).unwrap();
        let mut combat = crate::world::tests::builder_recipe().vehicle.combat;
        combat.weapon = Some(gun(13));
        let unit = w.spawn_profile(GUNNER, at, combat, 100).unwrap();
        w.configure_aviation(unit, None, air).unwrap();
        for layer in [Layer::Tunnel, Layer::Surface] {
            w.issue(GUNNER, Command::Enter { unit, to: at }).unwrap();
            w.step().unwrap();
            let save = w.snapshot();
            w = World::restore(land.clone(), &save).unwrap();
            let u = w.unit(unit).unwrap();
            assert_eq!(u.layer(), layer);
            assert_eq!(u.air.weapon, air);
            assert_eq!(w.snapshot(), save);
        }
    }
}

#[test]
fn stranded_scouts_and_air_defenses_draw_only_without_a_possible_enemy_target() {
    let aa = AirWeapon::Separate(gun(7));
    let (mut w, first, second) = exercise(false, aa);
    assert!(!w.finished(), "the enemy aircraft could take off");
    w.configure_aviation(second, None, aa).unwrap();
    assert!(w.finished(), "two AA vehicles cannot fight each other");
    assert_eq!(w.winner(), None);
    w.configure_aviation(first, Some(false), AirWeapon::None)
        .unwrap();
    assert!(!w.finished());
    w.configure_aviation(second, Some(true), AirWeapon::None)
        .unwrap();
    assert!(w.finished(), "unarmed scouts");
    assert!(
        World::restore(Land::arena(), &w.snapshot())
            .unwrap()
            .finished()
    );
    w.spawn_factory(PILOT, p(7, 4)).unwrap();
    assert!(!w.finished(), "production can break the draw");
}

// A corner factory has three potential exits. Flood the second row
// and leave a short strip of dry land along the top edge.
fn coastal_factory(dry_width: usize) -> (World, UnitId) {
    const WATER: usize = 32 + 256 * 5 + 4;
    let mut bytes = vec![0; WATER + 256 * 2];
    bytes[0] = 16;
    bytes[4] = 16;
    for cell in (dry_width..3).chain(16..19) {
        bytes[WATER + 2 * cell] = 1;
    }
    let mut w = World::new(Land::parse(&bytes, None).unwrap(), 12);
    let factory = w.spawn_factory(GUNNER, p(0, 0)).unwrap();
    (w, factory)
}

fn scout_or_air_defense(w: &mut World, owner: Player, at: Pos, scout: bool) -> UnitId {
    let profile = Combat {
        travel: Travel::vehicle(2),
        ..Combat::STOCK
    };
    let id = w.spawn_profile(owner, at, profile, 100).unwrap();
    let (rotor, air) = if scout {
        (Some(false), AirWeapon::None)
    } else {
        (None, AirWeapon::Separate(gun(7)))
    };
    w.configure_aviation(id, rotor, air).unwrap();
    id
}

#[test]
fn flooded_or_built_over_exits_cannot_break_an_aviation_draw() {
    for scout in [false, true] {
        for dry_width in [1, 2] {
            let (mut w, factory) = coastal_factory(dry_width);
            if dry_width == 2 {
                // Each factory's only dry exit is the other factory.
                w.spawn_factory(GUNNER, p(1, 0)).unwrap();
            }
            // Even a paid vehicle needs somewhere to launch.
            w.issue(GUNNER, Command::Produce { unit: factory }).unwrap();
            scout_or_air_defense(&mut w, GUNNER, p(4, 4), scout);
            scout_or_air_defense(&mut w, PILOT, p(6, 4), scout);
            assert!(w.finished());
            let restored = World::restore(w.land().clone(), &w.snapshot()).unwrap();
            assert!(restored.finished());
            assert_eq!(restored.winner(), None);
        }
    }
}

#[test]
fn a_mobile_blocker_can_clear_the_only_exit_after_production_finishes() {
    for scout in [false, true] {
        let (mut w, factory) = coastal_factory(3);
        let exit = p(1, 0);
        let unit = scout_or_air_defense(&mut w, GUNNER, exit, scout);
        scout_or_air_defense(&mut w, PILOT, p(6, 4), scout);
        for _ in 0..QUEUE_LIMIT {
            w.issue(GUNNER, Command::Produce { unit: factory }).unwrap();
        }
        assert_eq!(w.credits(GUNNER), 0);
        for _ in 0..BUILD_TICKS {
            w.step().unwrap();
        }
        assert_eq!(
            w.unit(factory).unwrap().production(),
            Some((QUEUE_LIMIT, 0))
        );
        let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        assert!(!w.finished());
        w.issue(GUNNER, Command::Move { unit, to: p(2, 0) })
            .unwrap();
        // The scout clears the ground slot on takeoff. The AA vehicle
        // needs two ticks to finish its move.
        for _ in 0..2 {
            w.step().unwrap();
        }
        let launched = w.unit_at(exit).unwrap();
        assert!(launched.can_attack_ground());
        assert_eq!(launched.player(), GUNNER);
        assert_eq!(w.credits(GUNNER), 0);
    }
}

#[test]
fn a_surviving_ally_can_fund_production_for_unarmed_scouts() {
    let ally = Player(2);
    let (mut w, unit) = coastal_factory(3);
    scout_or_air_defense(&mut w, PILOT, p(4, 4), true);
    let donor = scout_or_air_defense(&mut w, ally, p(6, 4), true);
    w.set_teams(&[0, 1, 0]).unwrap();
    w.issue(
        GUNNER,
        Command::Give {
            to: ally,
            amount: u32::MAX,
        },
    )
    .unwrap();
    w.step().unwrap();
    let mut lost = w.clone();
    lost.units.remove(&donor);
    let lost = World::restore(lost.land().clone(), &lost.snapshot()).unwrap();
    assert_eq!(lost.credits(ally), 2 * STARTING_CREDITS);
    assert!(!lost.can_give(ally, GUNNER));
    assert!(lost.finished());
    assert_eq!(lost.winner(), None);

    let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    assert!(!w.finished());
    let produce = Command::Produce { unit };
    assert_eq!(w.issue(GUNNER, produce), Err(Error::InsufficientCredits));
    w.issue(
        ally,
        Command::Give {
            to: GUNNER,
            amount: VEHICLE_COST,
        },
    )
    .unwrap();
    w.issue(GUNNER, produce).unwrap();
    for _ in 0..BUILD_TICKS {
        w.step().unwrap();
    }
    assert!(w.unit_at(p(1, 0)).unwrap().can_attack_ground());
}

#[test]
fn only_an_allied_boxed_queue_can_fund_the_scouts_open_factory() {
    for allied in [false, true] {
        let (mut w, boxed) = coastal_factory(1);
        let open = w.spawn_factory(PILOT, p(6, 6)).unwrap();
        scout_or_air_defense(&mut w, PILOT, p(4, 4), true);
        let ally = Player(2);
        let lost = scout_or_air_defense(&mut w, ally, p(9, 9), true);
        scout_or_air_defense(&mut w, Player(3), p(12, 12), true);
        w.set_teams(&[u8::from(allied), 1, 1, 2]).unwrap();
        for _ in 0..QUEUE_LIMIT {
            w.issue(GUNNER, Command::Produce { unit: boxed }).unwrap();
        }
        w.issue(
            PILOT,
            Command::Give {
                to: ally,
                amount: u32::MAX,
            },
        )
        .unwrap();
        for _ in 0..BUILD_TICKS {
            w.step().unwrap();
        }
        // The ally holding the cash dies. Only a cancellation at the
        // flooded corner could now pay for a vehicle at the open site.
        w.units.remove(&lost);
        let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        assert_eq!(w.unit(boxed).unwrap().production(), Some((QUEUE_LIMIT, 0)));
        assert_eq!((w.credits(GUNNER), w.credits(PILOT)), (0, 0));
        assert_eq!(w.winner(), None);
        assert_eq!(w.finished(), !allied);
        if !allied {
            continue;
        }
        let produce = Command::Produce { unit: open };
        assert_eq!(w.issue(PILOT, produce), Err(Error::InsufficientCredits));
        w.issue(GUNNER, Command::CancelProduction { unit: boxed })
            .unwrap();
        w.issue(
            GUNNER,
            Command::Give {
                to: PILOT,
                amount: VEHICLE_COST,
            },
        )
        .unwrap();
        w.issue(PILOT, produce).unwrap();
        for _ in 0..BUILD_TICKS {
            w.step().unwrap();
        }
        assert!(
            w.units()
                .any(|u| u.player() == PILOT && u.can_attack_ground())
        );
    }
}

#[test]
fn an_air_defense_vehicle_can_pay_for_production_with_the_last_load_of_ore() {
    let ally = Player(2);
    let at = p(1, 0);
    let land = Land::flat(16, 16)
        .unwrap()
        .with_deposit(at.x, at.y, CARGO_CAPACITY);
    let mut w = World::new(land, 12);
    let factory = w.spawn_factory(GUNNER, p(0, 0)).unwrap();
    let collector = scout_or_air_defense(&mut w, GUNNER, at, false);
    scout_or_air_defense(&mut w, PILOT, p(4, 4), false);
    let donor = scout_or_air_defense(&mut w, ally, p(6, 4), false);
    w.set_teams(&[0, 1, 0]).unwrap();
    w.issue(
        GUNNER,
        Command::Give {
            to: ally,
            amount: u32::MAX,
        },
    )
    .unwrap();
    w.step().unwrap();
    w.units.remove(&donor);
    assert_eq!(w.credits(GUNNER), 0);
    assert!(!w.finished(), "the last deposit can fund one armed vehicle");
    w.issue(
        GUNNER,
        Command::Harvest {
            unit: collector,
            at,
        },
    )
    .unwrap();
    w.step().unwrap();
    let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    assert_eq!(w.resources(at), 0);
    assert_eq!(w.unit(collector).unwrap().cargo(), CARGO_CAPACITY);
    assert!(!w.finished(), "the ore is in transit");
    w.step().unwrap();
    assert_eq!(w.credits(GUNNER), VEHICLE_COST);
    w.issue(GUNNER, Command::Produce { unit: factory }).unwrap();
    assert!(!w.finished(), "the vehicle is already paid for");
}

#[test]
fn dual_mount_cannot_skip_its_reload_on_liftoff() {
    let (mut w, unit, target) = exercise(true, AirWeapon::Shared);
    w.issue(GUNNER, Command::Attack { unit, target }).unwrap();
    w.issue(
        PILOT,
        Command::Move {
            unit: target,
            to: p(10, 4),
        },
    )
    .unwrap();
    for _ in 0..39 {
        w.step().unwrap();
    }
    let u = w.unit(unit).unwrap();
    assert_eq!(u.ammo(), Some((2, 4)));
    assert!(u.shared_anti_air());
    assert_eq!(u.ammo_timer(), u.anti_air_ammo_timer());
    assert_eq!(u.ammo(), u.anti_air_ammo());
    assert_eq!(Some(u.reload_ticks()), u.anti_air_reload());
    assert_eq!(w.unit(target).unwrap().hp(), 487);
    assert!(w.unit(target).unwrap().airborne());
}

// Spin up under fire, cross water and land again. The primary is still
// cooling down when the independent AA gun fires at the same target.
#[test]
fn aviation_interchange() {
    // Both mounts fire pairs against 25% armor. Ground fire deals
    // 2 * floor(9 * .75) = 12 and AA deals 2 * floor(5 * .75) = 6.
    let pair = |damage| Weapon {
        rounds: 2,
        ..gun(damage)
    };
    let (mut w, unit, target) = exercise(true, AirWeapon::Separate(pair(10)));
    w.units.get_mut(&unit).unwrap().combat.weapon = Some(pair(18));
    w.units.get_mut(&target).unwrap().combat.armor = 25;
    // A second aircraft hovers over water in the next row. Launch a
    // twin plasma volley across the same tick 25 handoff as the ascent.
    let flak = w
        .spawn_profile(GUNNER, p(5, 5), Combat::STOCK, 100)
        .unwrap();
    let plasma = Weapon {
        effect: Effect::AirPlasma,
        harm: 5,
        delay: 5,
        burst_hold: Some(0),
        ..pair(220)
    };
    w.configure_aviation(flak, None, AirWeapon::Separate(plasma))
        .unwrap();
    let scout = w
        .spawn_profile(PILOT, p(7, 5), w.unit(target).unwrap().combat, 100)
        .unwrap();
    w.configure_aviation(scout, Some(false), AirWeapon::None)
        .unwrap();
    let mut game = Session::new(w, 2).unwrap().with_fog().unwrap();
    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    let mut mid = None;
    let mut trace = Vec::new();
    while game.world().tick() < 100 {
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        for (slot, cmd) in match game.world().tick() {
            0 => vec![
                (GUNNER, Command::Attack { unit, target }),
                (
                    PILOT,
                    Command::Move {
                        unit: target,
                        to: p(10, 4),
                    },
                ),
            ],
            5 => vec![(
                PILOT,
                Command::Move {
                    unit: scout,
                    to: p(9, 5),
                },
            )],
            20 => vec![(
                GUNNER,
                Command::Attack {
                    unit: flak,
                    target: scout,
                },
            )],
            25 => vec![(GUNNER, Command::Stop { unit: flak })],
            55 => vec![(
                PILOT,
                Command::Move {
                    unit: target,
                    to: p(7, 4),
                },
            )],
            _ => vec![],
        } {
            let mut src = OrderSource::new(
                MachineId(slot.0),
                game.next_sequences()[usize::from(slot.0)],
            )
            .unwrap();
            assert!(host.submit(src.issue(cmd).unwrap()).unwrap());
        }
        let turn = host.seal().unwrap();
        if game.world().tick() == 25 {
            game.capture_frames();
        }
        let ticks = game.advance(turn.clone()).unwrap();
        tape.record(&turn, &ticks).unwrap();
        for tick in ticks {
            writeln!(&mut trace, "{tick}").unwrap();
        }
        let w = game.world();
        let u = w.unit(unit).unwrap();
        let plane = w.unit(target).unwrap();
        match w.tick() {
            20 => {
                assert_eq!(plane.hp(), 488);
                assert_eq!(u.anti_air_ammo(), Some((4, 4)));
                let aircraft = w.unit(scout).unwrap();
                assert!(aircraft.in_flight());
                assert_eq!(aircraft.pos(), p(9, 5));
            }
            25 => {
                let launcher = w.unit(flak).unwrap();
                assert_eq!(launcher.anti_air_ammo(), Some((2, 4)));
                assert_eq!(launcher.anti_air_reload(), Some(1));
                assert_eq!(w.unit(scout).unwrap().hp(), 500);
                assert!(w.projectile_trails().eq([(
                    Layer::Surface,
                    p(7, 5),
                    p(8, 5),
                    ProjectileKind::Plasma,
                )]));
                assert_eq!(plane.hp(), 482);
                assert_eq!(plane.altitude(), 3);
                assert_eq!((u.reload_ticks(), u.anti_air_reload()), (16, Some(38)));
                assert_eq!(u.anti_air_ammo(), Some((2, 4)));
                assert!(!u.shared_anti_air());
                assert_eq!((u.ammo_timer(), u.anti_air_ammo_timer()), (21, 43));
                assert!(u.check.unwrap().separate);
                mid = Some(game.save());
                for field in 0..10 {
                    let mut bad = w.clone();
                    let damaged = bad.units.get_mut(&unit).unwrap();
                    match field {
                        0 => damaged.air.rounds = 5,
                        1 => damaged.air.ammo_ticks = 0,
                        2 => damaged.air.reload = 41,
                        3 => damaged.check.as_mut().unwrap().separate = false,
                        6 | 7 => {
                            damaged.combat.weapon.as_mut().unwrap().rounds =
                                if field == 6 { 0 } else { 4 };
                        }
                        _ => {
                            let AirWeapon::Separate(ref mut weapon) = damaged.air.weapon else {
                                unreachable!()
                            };
                            // A corrupt hold must be rejected before any u8
                            // arithmetic with the firing delay or skip time.
                            match field {
                                4 => weapon.burst_hold = Some(41),
                                5 => weapon.burst_hold = Some(255),
                                8 => weapon.rounds = 0,
                                _ => weapon.rounds = 3,
                            }
                        }
                    }
                    assert!(World::restore(Land::arena(), &bad.snapshot()).is_err());
                }
            }
            30 => {
                // The four-tile shot launched at 21 takes six steps.
                // Stopping the launcher after restore cannot recall it.
                let before = game.frame(0);
                assert_eq!(before.tick(), 26);
                assert_eq!(before.unit(flak).unwrap().command(), None);
                assert_eq!(before.unit(scout).unwrap().hp(), 500);
                assert_eq!(before.projectile_trails().count(), 1);
                let hit = game.frame(1);
                assert_eq!(hit.tick(), 27);
                assert_eq!(hit.unit(scout).unwrap().hp(), 280);
                assert_eq!(hit.projectile_trails().count(), 0);
                assert_eq!(w.unit(flak).unwrap().anti_air_ammo(), Some((2, 4)));
            }
            50 => {
                assert_eq!(plane.pos(), p(10, 4));
                assert!(plane.in_flight());
                assert_eq!(u.ammo(), Some((3, 4)));
            }
            75 => {
                assert!(!plane.airborne());
                assert_eq!(u.anti_air_ammo(), Some((3, 4)));
            }
            _ => (),
        }
        let bytes = game.save();
        game = Session::restore(Land::arena(), &bytes).unwrap();
        assert!(game.save() == bytes);
    }
    let recording = tape.finish().unwrap();
    let played = replay::play(Land::arena(), &recording[..], |_| ()).unwrap();
    assert!(played.save() == game.save());
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        for (name, bytes) in [
            ("flight.rec", recording),
            ("flight.txt", trace),
            ("flight-mid.save", mid.unwrap()),
            ("flight.save", game.save()),
        ] {
            std::fs::File::create_new(std::path::Path::new(&dir).join(name))
                .unwrap()
                .write_all(&bytes)
                .unwrap();
        }
    }
}

#[test]
fn stopping_an_independent_beam_releases_only_the_anti_air_hold() {
    let beam = Weapon {
        harm: 5,
        effect: Effect::Beam(Beam::Electric),
        burst_hold: Some(9),
        ..gun(40)
    };
    let (mut w, unit, target) = exercise(true, AirWeapon::Separate(beam));
    w.issue(
        PILOT,
        Command::Move {
            unit: target,
            to: p(7, 4),
        },
    )
    .unwrap();
    for _ in 0..23 {
        w.step().unwrap();
    }
    w.issue(GUNNER, Command::Attack { unit, target }).unwrap();
    w.step().unwrap();
    let armed = w.unit(unit).unwrap();
    assert_eq!(armed.anti_air_reload(), Some(40));
    assert_eq!(armed.reload_ticks(), 0);
    let mut resumed = World::restore(Land::arena(), &w.snapshot()).unwrap();
    for game in [&mut w, &mut resumed] {
        game.issue(GUNNER, Command::Stop { unit }).unwrap();
        let gunner = game.unit(unit).unwrap();
        assert_eq!(gunner.anti_air_reload(), Some(31));
        assert_eq!(gunner.anti_air_ammo(), Some((2, 4)));
        assert_eq!(gunner.reload_ticks(), 0);
        assert_eq!(gunner.ammo(), Some((4, 4)));
        game.step().unwrap();
    }
    assert!(w.snapshot() == resumed.snapshot());
}
