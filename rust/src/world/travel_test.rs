//! Interchange exercise for timed movement across turn boundaries.
use super::*;
use crate::replay::{self, Recorder};
use crate::session::Session;
use crate::turns::{Host, MachineId, OrderSource};
use std::io::Write;

fn plasma_pair(w: &mut World) -> (UnitId, UnitId) {
    let launcher = Combat {
        weapon: Some(Weapon {
            rounds: 2,
            effect: Effect::Plasma,
            burst_hold: Some(0),
            damage: 120,
            delay: 5,
            range: 5.into(),
            harm: 5,
            magazine: Some(Magazine {
                capacity: 2,
                cost: 2,
                period: 40,
            }),
        }),
        ..Combat::STOCK
    };
    let armored = Combat {
        armor: 100,
        shield: Some(Shield {
            capacity: 20,
            period: 3,
        }),
        ..Combat::STOCK
    };
    (
        w.spawn_profile(Player(0), Pos { x: 4, y: 25 }, launcher, 100)
            .unwrap(),
        w.spawn_profile(Player(1), Pos { x: 9, y: 25 }, armored, 100)
            .unwrap(),
    )
}

#[test]
fn timed_movement_interchange() {
    let land = Land::flat(32, 32).unwrap();
    let mut world = World::new(land.clone(), 2510);
    let mut spawn = |side, x, y, straight, damage| {
        let id = world.spawn(Player(side), Pos { x, y }).unwrap();
        let profile = Combat {
            max_hp: 100,
            armor: 0,
            sight: 2,
            travel: Travel::vehicle(straight),
            max_temperature: 0,
            electronics: None,
            shield: None,
            weapon: Some(Weapon {
                rounds: 1,
                effect: crate::world::Effect::Direct,
                burst_hold: Some(3),
                damage,
                delay: 7,
                range: 3.into(),
                harm: 2,
                magazine: None,
            }),
        };
        world.set_initial_profile(id, profile, 100).unwrap();
        id
    };
    let first = spawn(0, 5, 8, 8, 33);
    let second = spawn(0, 7, 8, 8, 27);
    let enemy = spawn(1, 20, 17, 9, 10);
    let (launcher, armored) = plasma_pair(&mut world);
    let mut game = Session::new(world, 2).unwrap().with_fog().unwrap();
    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    let mut checkpoint = None;
    let mut restored_aim = false;
    let mut trace = Vec::new();
    let contested = Pos { x: 6, y: 8 };
    let sees_enemy = |w: &World| w.visible_unit(Player(0), w.unit(enemy).unwrap());
    assert!(!sees_enemy(game.world()));

    while !game.world().finished() && game.world().tick() < 220 {
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        for player in [1, 0] {
            let seq = game.next_sequences()[usize::from(player)];
            let mut source = OrderSource::new(MachineId(player), seq).unwrap();
            let mut send = |cmd| {
                assert!(host.submit(source.issue(cmd).unwrap()).unwrap());
            };
            match (game.world().tick(), player) {
                // Repeat within and across turns. Lower ID wins the collision
                // despite arriving last in the command stream.
                (0 | 5, 0) => {
                    for unit in [second, first, first] {
                        send(Command::Move {
                            unit,
                            to: contested,
                        });
                    }
                    if game.world().tick() == 5 {
                        send(Command::Attack {
                            unit: launcher,
                            target: armored,
                        });
                    }
                }
                (0 | 5, 1) => send(Command::Move {
                    unit: enemy,
                    to: Pos { x: 12, y: 9 },
                }),
                (10, 0) => send(Command::Stop { unit: second }),
                (75, 0) => {
                    for unit in [first, second] {
                        send(Command::Attack {
                            unit,
                            target: enemy,
                        });
                    }
                }
                (75, 1) => send(Command::Attack {
                    unit: enemy,
                    target: first,
                }),
                _ => (),
            }
        }
        let turn = host.seal().unwrap();
        let ticks = game.advance(turn.clone()).unwrap();
        tape.record(&turn, &ticks).unwrap();
        trace.extend(ticks);
        let w = game.world();
        match w.tick() {
            10 => {
                assert_eq!(w.unit(first).unwrap().pos(), contested);
                assert_eq!(w.unit(second).unwrap().pos(), Pos { x: 7, y: 8 });
                let mover = w.unit(enemy).unwrap();
                assert_eq!(mover.pos(), Pos { x: 20, y: 17 });
                assert_eq!((mover.travel_progress(), mover.diagonal_ticks()), (10, 12));
                // Both rounds launched at tick 6 share a single flight.
                let at = Pos { x: 6, y: 25 };
                assert!(w.projectile_trails().eq([(
                    Layer::Surface,
                    at,
                    at,
                    ProjectileKind::Plasma
                )]));
                let gun = w.unit(launcher).unwrap();
                assert_eq!(gun.ammo(), Some((0, 2)));
                assert_eq!(gun.ammo_timer(), 36);
                assert_eq!(gun.reload_ticks(), 1);
                let save = game.save();
                game = Session::restore(land.clone(), &save).unwrap();
                assert_eq!(game.save(), save);
                game.capture_frames();
                checkpoint = Some(save);
            }
            15 => {
                assert_eq!(w.unit(enemy).unwrap().pos(), Pos { x: 19, y: 16 });
                // The ninth half-tile step enters the target cell. After
                // the shield, exactly 100 damage bypasses full armor.
                let before = game.frame(3).unit(armored).unwrap();
                assert_eq!(before.shield(), Some((20, 20)));
                assert_eq!(before.hp(), 100);
                assert!(w.unit(armored).is_none());
                assert!(w.projectile_trails().next().is_none());
                assert_eq!(w.unit(launcher).unwrap().command(), None);
            }
            60 => assert!(!sees_enemy(w)),
            75 => assert!(sees_enemy(w)),
            _ if !restored_aim && w.units().any(|u| u.fire_check_ticks() > 0) => {
                let save = game.save();
                game = Session::restore(land.clone(), &save).unwrap();
                assert_eq!(game.save(), save);
                restored_aim = true;
            }
            _ => (),
        }
    }
    assert!(restored_aim);
    assert_eq!(game.world().winner(), Some(Player(0)));
    assert!(game.world().unit(first).unwrap().hp() < 100);
    let recording = tape.finish().unwrap();
    let mut replayed = Vec::new();
    let end = replay::play(land, &recording[..], |tick| replayed.push(tick)).unwrap();
    assert_eq!(trace, replayed);
    assert_eq!(game.save(), end.save());
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let write = |name: &str, bytes: &[u8]| {
            std::fs::File::create_new(std::path::Path::new(&dir).join(name))
                .unwrap()
                .write_all(bytes)
                .unwrap();
        };
        let mut log = Vec::new();
        for tick in trace {
            writeln!(log, "{tick}").unwrap();
        }
        write("travel.txt", &log);
        write("travel.rec", &recording);
        write("travel-mid.save", &checkpoint.unwrap());
        write("travel.save", &game.save());
    }
}

#[test]
fn offline_vehicle_keeps_pending_arrival_and_blocks_the_tile_until_recovery() {
    for fog in [false, true] {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        let owner = Player(0);
        let at = Pos { x: 4, y: 4 };
        let profile = Combat {
            travel: Travel::vehicle(3),
            electronics: Some(Electronics {
                threshold: 3,
                recovers: true,
            }),
            weapon: Some(Weapon::test_gun()),
            ..Combat::STOCK
        };
        let unit = w.spawn_profile(owner, at, profile, 100).unwrap();
        let behind = Pos { x: 3, y: 4 };
        let follower = w.spawn(owner, behind).unwrap();
        w.spawn(Player(1), Pos { x: 12, y: 12 }).unwrap();
        if fog {
            w.enable_fog().unwrap();
        }
        w.issue(
            owner,
            Command::Move {
                unit,
                to: Pos { x: 5, y: 4 },
            },
        )
        .unwrap();
        w.step().unwrap();
        let victim = w.units.get_mut(&unit).unwrap();
        victim.take_volley(6, 5, 1);
        victim.electric_hit(6);
        // A formation may assign the vehicle its own tile. It must
        // acknowledge arrival only after its electronics recover.
        let order = Command::Move { unit, to: at };
        w.issue(owner, order).unwrap();
        w.issue(
            owner,
            Command::Move {
                unit: follower,
                to: at,
            },
        )
        .unwrap();
        for damage in [5, 4, 3] {
            w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
            w.step().unwrap();
            let u = w.unit(unit).unwrap();
            assert_eq!(u.electronics(), Some((damage, 3)));
            assert_eq!(u.command(), (damage > 3).then_some(order));
            assert_eq!(u.travel_progress(), u16::from(damage > 3));
            assert_eq!(u.pos(), at);
            assert_eq!(w.unit(follower).unwrap().pos(), behind);
        }
    }
}

fn rough_shore(kind: u8) -> Land {
    // Dry rough cells start at column 4. The next two bands are
    // submerged, with the same paint as the dry bank.
    const TERRAIN: usize = 32 + 3 * 256;
    const WATER: usize = TERRAIN + 2 * 256 + 4;
    let mut bytes = vec![0; WATER + 2 * 256];
    bytes[0] = 16;
    bytes[4] = 16;
    for i in 0..256 {
        let x = i % 16;
        bytes[TERRAIN + i] = if x < 4 { 2 } else { kind };
        let depth: u16 = match x {
            0..=7 => 0,
            8..=9 => 16,
            _ => 256,
        };
        bytes[WATER + 2 * i..WATER + 2 * i + 2].copy_from_slice(&depth.to_le_bytes());
    }
    Land::parse(&bytes, None).unwrap()
}

#[test]
fn rough_departure_survives_restore_beyond_the_normal_diagonal_time() {
    let start = Pos { x: 4, y: 4 };
    let profile = Combat {
        travel: Travel::Vehicle {
            straight: 4,
            rough: 9,
            paved: 0,
            shore: 0,
        },
        ..Combat::STOCK
    };
    for kind in [5, 6] {
        for (y, outward, back) in [(4, 9, 4), (5, 12, 5)] {
            let mut w = World::new(rough_shore(kind), 12);
            let unit = w.spawn_profile(Player(0), start, profile, 100).unwrap();
            w.spawn(Player(1), Pos { x: 2, y: 13 }).unwrap();
            let normal = Pos { x: 3, y };
            let mut restored: Option<World> = None;
            for (from, to, ticks) in [(start, normal, outward), (normal, start, back)] {
                w.issue(Player(0), Command::Move { unit, to }).unwrap();
                if let Some(copy) = &mut restored {
                    copy.issue(Player(0), Command::Move { unit, to }).unwrap();
                }
                for elapsed in 0..ticks {
                    let mover = w.unit(unit).unwrap();
                    assert_eq!((mover.pos(), mover.travel_progress()), (from, elapsed));
                    if elapsed == 8 {
                        restored = Some(World::restore(w.land().clone(), &w.snapshot()).unwrap());
                    }
                    w.step().unwrap();
                    if let Some(copy) = &mut restored {
                        copy.step().unwrap();
                        assert_eq!(copy.snapshot(), w.snapshot());
                    }
                }
                let mover = w.unit(unit).unwrap();
                assert_eq!((mover.pos(), mover.travel_progress()), (to, 0));
            }
        }
    }
}

#[test]
fn hovercraft_use_rough_time_only_on_the_dry_bank() {
    let mut w = World::new(rough_shore(6), 12);
    let profile = Combat {
        travel: Travel::Amphibious {
            straight: 4,
            rough: 9,
            shallow: 7,
            deep: 11,
            paved: 0,
            shore: 0,
        },
        ..Combat::STOCK
    };
    let at = |x| Pos { x, y: 5 };
    let unit = w.spawn_profile(Player(0), at(6), profile, 100).unwrap();
    w.spawn(Player(1), at(1)).unwrap();
    // The mixed shore at 7 has a dry anchor. The fully wet cell at
    // 9 already reaches the deep band with its eastern corners.
    for (x, straight, diagonal) in [(6, 9, 12), (7, 4, 5), (8, 7, 9), (9, 11, 15)] {
        let mover = w.unit(unit).unwrap();
        assert_eq!(mover.pos(), at(x));
        assert_eq!(
            (w.step_ticks(mover), w.diagonal_ticks(mover)),
            (straight, diagonal)
        );
        let to = at(x + 1);
        w.issue(Player(0), Command::Move { unit, to }).unwrap();
        for _ in 1..straight {
            w.step().unwrap();
            assert_eq!(w.unit(unit).unwrap().pos(), at(x));
        }
        w.step().unwrap();
        assert_eq!(w.unit(unit).unwrap().pos(), to);
    }
}

fn shore_world() -> (World, UnitId) {
    let mut w = World::new(Land::arena(), 12);
    let id = w.spawn(Player(0), Pos { x: 7, y: 4 }).unwrap();
    let profile = Combat {
        max_hp: 100,
        armor: 10,
        sight: 2,
        travel: Travel::Amphibious {
            straight: 5,
            rough: 5,
            shallow: 8,
            deep: 13,
            paved: 0,
            shore: 0,
        },
        max_temperature: 0,
        electronics: None,
        shield: None,
        weapon: None,
    };
    w.set_initial_profile(id, profile, 100).unwrap();
    w.spawn(Player(1), Pos { x: 26, y: 2 }).unwrap();
    (w, id)
}

#[test]
fn flooded_tiles_require_the_deployed_hull_and_matching_liquid() {
    let (mut w, id) = shore_world();
    let to = Pos { x: 12, y: 4 };
    let cmd = Command::Move { unit: id, to };
    w.issue(Player(0), cmd).unwrap();
    // The fast north route finishes with a 17-tick deep-water diagonal.
    for _ in 0..39 {
        w.step().unwrap();
    }
    assert_eq!(w.unit(id).unwrap().pos(), Pos { x: 11, y: 3 });
    assert_eq!(w.unit(id).unwrap().travel_progress(), 16);
    let bytes = w.snapshot();
    let land = w.land().clone();
    assert!(World::restore(land.clone().with_lava(true), &bytes).is_err());
    for travel in [
        Travel::vehicle(5),
        Travel::Amphibious {
            straight: 5,
            rough: 5,
            shallow: 8,
            deep: 0,
            paved: 0,
            shore: 0,
        },
        Travel::Amphibious {
            straight: 5,
            rough: 5,
            shallow: 8,
            deep: 3,
            paved: 0,
            shore: 0,
        },
    ] {
        w.units.get_mut(&id).unwrap().combat.travel = travel;
        assert!(World::restore(land.clone(), &w.snapshot()).is_err());
    }
    let mut w = World::restore(land, &bytes).unwrap();
    w.step().unwrap();
    assert_eq!(w.unit(id).unwrap().pos(), to);
}

#[test]
fn shoreline_interchange() {
    let (w, unit) = shore_world();
    water_run(
        "shore",
        65,
        w,
        unit,
        |tick| {
            match tick {
                0 => Some(Pos { x: 12, y: 4 }),
                50 => Some(Pos { x: 13, y: 5 }),
                70 => Some(Pos { x: 18, y: 5 }),
                _ => None,
            }
            .map(|to| Command::Move { unit, to })
        },
        |w, u| {
            let status = (u.pos.x, u.pos.y, w.step_ticks(u), u.travel_progress());
            match w.tick() {
                // Five steps via the north shore take 40 ticks. The
                // direct five-step route through deeper water takes 47.
                5 => assert_eq!(status, (7, 4, 5, 5)),
                10 => assert_eq!(status, (8, 3, 5, 4)),
                30 => assert_eq!(status, (11, 3, 13, 7)),
                40 => assert_eq!(status, (12, 4, 13, 0)),
                50 => assert_eq!(status, (12, 4, 13, 0)),
                65 => {
                    assert_eq!(status, (12, 4, 13, 15));
                    assert_eq!(w.diagonal_ticks(u), 17);
                }
                70 => assert_eq!((u.pos.x, u.pos.y), (13, 5)),
                110 => assert_eq!(status, (18, 5, 5, 0)),
                _ => (),
            }
        },
    );
}

#[test]
fn fleet_interchange() {
    let mut w = World::new(Land::arena(), 12);
    let unit = w
        .spawn_profile(Player(0), Pos { x: 9, y: 4 }, gunboat(), 100)
        .unwrap();
    let target = w.spawn(Player(1), Pos { x: 15, y: 4 }).unwrap();
    water_run(
        "fleet",
        15,
        w,
        unit,
        |tick| (tick == 0).then_some(Command::Attack { unit, target }),
        |w, u| {
            assert!(w.land().ship_depth(u.pos.x, u.pos.y).is_some());
            if w.tick() == 15 {
                assert_eq!(
                    (u.pos.x, u.pos.y, w.step_ticks(u), u.travel_progress()),
                    (10, 4, 11, 8)
                );
            }
            if w.tick() >= 75 || w.finished() {
                assert_eq!(u.pos, Pos { x: 13, y: 4 });
                assert!(w.unit(target).is_none());
            }
        },
    );
}

fn water_run(
    name: &str,
    checkpoint: u64,
    w: World,
    unit: UnitId,
    command: impl Fn(u64) -> Option<Command>,
    check: impl Fn(&World, &Unit),
) {
    let mut g = Session::new(w, 2).unwrap().with_fog().unwrap();
    let mut tape = Recorder::start(Vec::new(), &g).unwrap();
    let mut log = Vec::new();
    let mut mid = None;
    while g.world().tick() < 110 && !g.world().finished() {
        let mut host = Host::resume(g.next_turn(), g.next_sequences()).unwrap();
        if let Some(cmd) = command(g.world().tick()) {
            let mut src = OrderSource::new(MachineId(0), g.next_sequences()[0]).unwrap();
            host.submit(src.issue(cmd).unwrap()).unwrap();
        }
        let turn = host.seal().unwrap();
        let ticks = g.advance(turn.clone()).unwrap();
        tape.record(&turn, &ticks).unwrap();
        for tick in ticks {
            writeln!(&mut log, "{tick}").unwrap();
        }
        let w = g.world();
        let u = w.unit(unit).unwrap();
        check(w, u);
        if w.tick() == checkpoint {
            mid = Some(g.save());
        }
        let save = g.save();
        g = Session::restore(Land::arena(), &save).unwrap();
        assert!(g.save() == save);
    }
    let recording = tape.finish().unwrap();
    let played = replay::play(Land::arena(), &recording[..], |_| ()).unwrap();
    assert!(played.save() == g.save());
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        for (name, bytes) in [
            (format!("{name}.rec"), recording),
            (format!("{name}.txt"), log),
            (format!("{name}-mid.save"), mid.unwrap()),
            (format!("{name}.save"), g.save()),
        ] {
            std::fs::File::create_new(std::path::Path::new(&dir).join(name))
                .unwrap()
                .write_all(&bytes)
                .unwrap();
        }
    }
}

fn gunboat() -> Combat {
    Combat {
        max_hp: 80,
        armor: 5,
        sight: 4,
        travel: Travel::Ship {
            shallow: 7,
            deep: 11,
        },
        max_temperature: 0,
        electronics: None,
        shield: None,
        weapon: Some(Weapon {
            rounds: 1,
            effect: crate::world::Effect::Direct,
            burst_hold: None,
            damage: 40,
            delay: 9,
            range: 2.into(),
            harm: 2,
            magazine: None,
        }),
    }
}

#[test]
fn wet_spawn_checks_precede_id_allocation_and_survive_restore() {
    let mut w = World::new(Land::arena(), 12);
    let water = Pos { x: 9, y: 4 };
    let dry = Pos { x: 7, y: 4 };
    let mixed = Pos { x: 8, y: 4 };
    let ship = gunboat();
    let mut hover = ship;
    hover.travel = Travel::Amphibious {
        straight: 5,
        rough: 5,
        shallow: 7,
        deep: 11,
        paved: 0,
        shore: 0,
    };
    let before = w.snapshot();
    assert_eq!(w.spawn(Player(0), water), Err(Error::Blocked));
    for at in [dry, mixed] {
        assert_eq!(
            w.spawn_profile(Player(0), at, ship, 100),
            Err(Error::Blocked)
        );
    }
    assert_eq!(
        w.spawn_profile(Player(0), water, ship, 0),
        Err(Error::InvalidInitialHp)
    );
    assert_eq!(before, w.snapshot());
    let unit = w.spawn_profile(Player(0), water, ship, 1).unwrap();
    assert_eq!(unit.get(), 1);
    assert_eq!(w.unit(unit).unwrap().hp, 1);
    assert_eq!(
        w.spawn_profile(Player(1), water, hover, 100),
        Err(Error::Occupied)
    );
    w.spawn_profile(Player(1), mixed, hover, 100).unwrap();
    assert!(!w.unit(unit).unwrap().can_enter());
    assert_eq!(
        w.issue(Player(0), Command::Move { unit, to: mixed }),
        Err(Error::Blocked)
    );
    assert_eq!(
        w.issue(Player(0), Command::Harvest { unit, at: dry }),
        Err(Error::WrongUnitType)
    );
    let good = w.snapshot();
    assert!(World::restore(Land::arena().with_lava(true), &good).is_err());
    assert_eq!(
        World::restore(Land::arena(), &good).unwrap().snapshot(),
        good
    );
    w.units.get_mut(&unit).unwrap().pos = dry;
    assert!(World::restore(Land::arena(), &w.snapshot()).is_err());
}
