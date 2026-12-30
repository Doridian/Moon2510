use super::*;
use crate::land::Land;
use crate::session::Session;
use crate::turns::{MachineId, OrderSource, Turn};
use crate::world::{Combat, Command, Shield, Weapon};

const ENTRY: Pos = Pos { x: 10, y: 10 };
const TARGET: Pos = Pos { x: 14, y: 14 };

fn combat(damage: u16) -> Combat {
    Combat {
        travel: crate::world::Travel::Instant,
        max_hp: 1,
        armor: 0,
        sight: 2,
        max_temperature: 0,
        electronics: None,
        shield: None,
        weapon: Some(Weapon {
            rounds: 1,
            effect: crate::world::Effect::Direct,
            burst_hold: None,
            magazine: None,
            damage,
            range: 3.into(),
            delay: 1,
            harm: 2,
        }),
    }
}

fn setup(attackers: u16) -> (Session, Vec<UnitId>, Vec<UnitId>) {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let mut place = |player, x, y| {
        let id = w.spawn(player, Pos { x, y }).unwrap();
        w.set_initial_profile(id, combat(1), 100).unwrap();
        id
    };
    let defenders: Vec<_> = (2..7).map(|y| place(HUMAN, 2, y)).collect();
    let enemies = (2..2 + attackers).map(|y| place(ENEMY, 3, y)).collect();
    let mut game = Session::new(w, 2).unwrap();
    game.start_defense(
        defenders[0],
        ENTRY,
        TARGET,
        [2, 3, 4].map(|damage| Combat {
            max_temperature: 0,
            electronics: None,
            shield: Some(Shield {
                capacity: 10 * damage,
                period: 6,
            }),
            ..combat(damage)
        }),
        crate::world::Product {
            combat: combat(1),
            price: 100,
            ticks: 20,
        },
    )
    .unwrap();
    (game, defenders, enemies)
}

fn defense(objective: Objective) -> Defense {
    let Objective::Defense(d) = objective else {
        panic!("missing defense objective")
    };
    d
}

// Skip idle time between isolated script polls. No object actions or orders
// are simulated on the skipped ticks. The clock still applies the LC grant.
fn skip_to(w: &mut World, tick: u64) {
    while w.tick() < tick {
        w.advance_clock().unwrap();
    }
}

#[test]
fn surface_waves_follow_live_armament_and_stop_before_the_deadline() {
    let (game, friendly, attackers) = setup(1);
    let mut w = game.world().clone();
    let objective = game.objective();
    assert_eq!(w.credits(HUMAN), 4000);
    for (tick, profiles) in [
        (5999, &[][..]),
        (6000, &[2, 2]),
        (24000, &[2, 3, 2, 3]), // Odd-sized mixed waves round down to whole pairs.
        (25000, &[]),           // Only tunnel units at this tick.
        (39999, &[]),
        (40000, &[]),
        (48000, &[2, 4, 2, 4, 2, 4, 2, 4]),
        (54000, &[2, 4, 2, 4, 2, 4, 2, 4, 2, 4]),
        (60000, &[]),
        (66000, &[]),
    ] {
        skip_to(&mut w, tick - 1);
        let before = w.units().count();
        objective.reinforce(&mut w);
        assert_eq!(w.units().count(), before + profiles.len());
        for (unit, &damage) in w.units().skip(before).zip(profiles) {
            assert_eq!(unit.player(), ENEMY);
            assert_eq!(unit.weapon_damage(), Some(damage));
            assert_eq!(unit.shield(), Some((10 * damage, 10 * damage)));
            assert_eq!(
                unit.command(),
                Some(Command::Move {
                    unit: unit.id(),
                    to: TARGET
                })
            );
        }
        w.advance_clock().unwrap();
        assert_eq!(w.credits(ENEMY), if tick < 40000 { 0 } else { 200000 });
        w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    }

    // Losing the fifth armed defender before the first wave costs the
    // attackers their extra vehicle.
    let mut reduced = game.world().clone();
    let attack = Command::Attack {
        unit: attackers[0],
        target: friendly[1],
    };
    reduced.issue(ENEMY, attack).unwrap();
    reduced.step().unwrap();
    skip_to(&mut reduced, 5999);
    objective.reinforce(&mut reduced);
    assert_eq!(enemies(&reduced), 2);
}

fn shoot(w: &mut World, goal: &mut Objective, unit: UnitId, target: UnitId) {
    w.issue(HUMAN, Command::Attack { unit, target }).unwrap();
    goal.step(w);
    let before = goal.reinforce(w);
    w.step().unwrap();
    goal.casualties(w, before);
    assert!(w.unit(target).is_none());
}

#[test]
fn a_loss_before_the_deadline_does_not_trigger_cleanup() {
    for count in [1, 2] {
        let (game, friendly, attackers) = setup(count);
        let mut w = game.world().clone();
        let mut goal = game.objective();
        skip_to(&mut w, DEADLINE - 2);
        shoot(&mut w, &mut goal, friendly[0], attackers[0]);
        assert!(!defense(goal).casualty);
        skip_to(&mut w, CHECK - 1);
        goal.step(&w);
        assert_eq!(goal.complete(), count == 1);
        if count == 2 {
            skip_to(&mut w, CLEANUP - 1);
            goal.step(&w);
            assert!(!goal.finished(&w));
        }
    }
}

#[test]
fn cleanup_retries_after_too_many_survivors_and_remembers_the_loss() {
    let (game, friendly, attackers) = setup(12);
    let mut w = game.world().clone();
    let mut goal = game.objective();
    skip_to(&mut w, DEADLINE - 1);
    shoot(&mut w, &mut goal, friendly[0], attackers[0]);
    assert!(defense(goal).casualty);
    goal = Objective::decode(&goal.encode(), &w).unwrap();
    skip_to(&mut w, CHECK - 1);
    goal.step(&w);
    assert!(!goal.finished(&w));
    skip_to(&mut w, CLEANUP - 1);
    // The last shot lands after this poll. The native script would consume
    // the casualty flag at 11 survivors and never test it again.
    shoot(&mut w, &mut goal, friendly[0], attackers[1]);
    assert!(!goal.finished(&w));
    assert_eq!(enemies(&w), 10);
    for tick in CLEANUP + 1..=CLEANUP + 101 {
        goal.step(&w);
        assert_eq!(goal.complete(), tick == CLEANUP + 101);
        w.advance_clock().unwrap();
    }
    skip_to(&mut w, 60200);
    assert_eq!(Objective::decode(&goal.encode(), &w).unwrap(), goal);
    let mut forged = defense(goal);
    forged.casualty = false;
    assert!(Objective::decode(&forged.encode(), &w).is_err());
    skip_to(&mut w, 60205);
    assert!(Objective::decode(&goal.encode(), &w).is_err());
}

fn turn(game: &Session, commands: &[(u8, Command)]) -> Turn<Command> {
    let orders = commands
        .iter()
        .map(|&(slot, command)| {
            OrderSource::new(MachineId(slot), game.next_sequences()[slot as usize])
                .unwrap()
                .issue(command)
                .unwrap()
        })
        .collect();
    Turn {
        number: game.next_turn(),
        orders,
    }
}

#[test]
fn resume_and_replay_first_defense_wave() {
    use crate::replay::{self, Recorder};
    use std::io::Write;

    let (game, friendly, attackers) = setup(1);
    let mut game = game.with_fog().unwrap();
    let mut trace = Vec::new();
    while game.world().tick() < 5995 {
        trace.extend(game.advance(turn(&game, &[])).unwrap());
    }
    let land = game.world().land().clone();
    let checkpoint = game.save();
    let mut resumed = Session::restore(land.clone(), &checkpoint).unwrap();
    let mut tape = Recorder::start(Vec::new(), &resumed).unwrap();
    game.capture_frames();
    let mut advance = |game: &mut Session, slot, command| {
        let orders = turn(game, &[(slot, command)]);
        let ticks = game.advance(orders.clone()).unwrap();
        assert_eq!(ticks, resumed.advance(orders.clone()).unwrap());
        assert_eq!(game.save(), resumed.save());
        tape.record(&orders, &ticks).unwrap();
        trace.extend(ticks);
    };
    // Eliminate the last enemy just before the script restores their force.
    let attack = Command::Attack {
        unit: friendly[0],
        target: attackers[0],
    };
    advance(&mut game, 1, attack);
    for i in 0..TICKS_PER_TURN - 1 {
        assert_eq!(enemies(game.frame(i)), 0);
    }
    assert_eq!(game.world().tick(), 6000);
    assert_eq!(enemies(game.world()), 2);
    let arrival = game.world().units().find(|u| u.player() == ENEMY).unwrap();
    let unit = arrival.id();
    assert_eq!(arrival.command(), Some(Command::Move { unit, to: TARGET }));
    advance(&mut game, 0, Command::Stop { unit });
    assert_eq!(game.world().tick(), 6005);
    assert_eq!(game.world().unit(unit).unwrap().command(), None);
    let final_save = game.save();
    let recording = tape.finish().unwrap();
    let mut played = Vec::new();
    let replay = replay::play(land, &recording[..], |tick| played.push(tick)).unwrap();
    assert_eq!(played, trace[5995..]);
    assert_eq!(replay.save(), final_save);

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
        write("defense.txt", &log);
        write("defense-mid.save", &checkpoint);
        write("defense.rec", &recording);
        write("defense.save", &final_save);
    }
}

#[test]
fn command_loss_freezes_movement_during_terminal_padding() {
    let (mut game, friendly, attackers) = setup(1);
    game.capture_frames();
    let unit = friendly[4];
    let orders = turn(
        &game,
        &[
            (
                0,
                Command::Attack {
                    unit: attackers[0],
                    target: friendly[0],
                },
            ),
            (
                1,
                Command::Move {
                    unit,
                    to: Pos { x: 12, y: 6 },
                },
            ),
        ],
    );
    game.advance(orders).unwrap();
    let position = |i| game.frame(i).unit(unit).unwrap().pos();
    assert_ne!(position(0), position(1));
    for i in 0..TICKS_PER_TURN {
        assert_eq!(game.frame_finished(i), i >= 2);
        if i >= 2 {
            assert_eq!(position(i), position(1));
        }
    }
    let mut restored = Session::restore(game.world().land().clone(), &game.save()).unwrap();
    assert_eq!(restored.world().tick(), 5);
    assert_eq!(defense(restored.objective()).outcome(), Some(false));
    assert!(restored.advance(turn(&restored, &[])).is_err());
}

#[test]
fn reject_forged_setup_and_restore_pending_defeat() {
    let (mut game, friendly, attackers) = setup(1);
    let original = defense(game.objective());
    for invalid in [
        Defense {
            tracked: attackers[0],
            ..original
        },
        Defense {
            target: ENTRY,
            ..original
        },
        Defense {
            casualty: true,
            ..original
        },
        Defense {
            outcome: Some(true),
            end: CHECK,
            ..original
        },
    ] {
        assert!(Objective::decode(&invalid.encode(), game.world()).is_err());
    }
    game.advance(turn(&game, &[])).unwrap();
    let attack = Command::Attack {
        unit: attackers[0],
        target: friendly[0],
    };
    game.advance(turn(&game, &[(0, attack)])).unwrap();
    assert!(!game.finished());
    let mut restored = Session::restore(game.world().land().clone(), &game.save()).unwrap();
    while game.world().tick() < 405 {
        let orders = turn(&game, &[]);
        assert_eq!(
            game.advance(orders.clone()).unwrap(),
            restored.advance(orders).unwrap()
        );
    }
    assert_eq!(defense(game.objective()).end, 404);
    assert_eq!(restored.save(), game.save());
}

#[test]
fn losing_the_only_builder_cannot_strand_the_campaign_below_ground() {
    let land = (1..=14).fold(Land::flat(16, 16).unwrap(), |l, x| l.with_tunnel(x, 8));
    let mut w = World::new(land, 12);
    let tracked = w.spawn(HUMAN, Pos { x: 2, y: 3 }).unwrap();
    let foe = w.spawn(ENEMY, Pos { x: 3, y: 3 }).unwrap();
    let soldier = combat(1);
    for id in [tracked, foe] {
        w.set_initial_profile(id, soldier, 100).unwrap();
    }
    let builder = w
        .setup_shaft(
            Pos { x: 3, y: 4 },
            Combat {
                weapon: None,
                ..soldier
            },
        )
        .unwrap();
    let mut game = Session::new(w, 2).unwrap();
    game.start_defense(
        tracked,
        ENTRY,
        TARGET,
        [soldier; 3],
        crate::world::Product {
            combat: soldier,
            price: 100,
            ticks: 20,
        },
    )
    .unwrap();
    let mut gun = soldier;
    gun.weapon.as_mut().unwrap().delay = 40;
    game.setup_quake(Pos { x: 3, y: 8 }, Pos { x: 13, y: 8 }, [gun, soldier])
        .unwrap();
    let mut w = game.world().clone();
    let mut goal = game.objective();
    w.issue(
        ENEMY,
        Command::Attack {
            unit: foe,
            target: builder,
        },
    )
    .unwrap();
    w.step().unwrap();
    assert!(w.unit(builder).is_none());
    assert!(!cleanup(&w, false));
    shoot(&mut w, &mut goal, tracked, foe);
    skip_to(&mut w, 24_999);
    goal.reinforce(&mut w);
    w.step().unwrap();
    assert_eq!(enemies(&w), 6);
    skip_to(&mut w, CHECK - 1);
    goal.step(&w);
    assert!(!goal.finished(&w));
    skip_to(&mut w, CLEANUP - 1);
    goal.step(&w);
    assert!(goal.complete());
    skip_to(&mut w, CLEANUP);
    let world = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    assert_eq!(goal, Objective::decode(&goal.encode(), &world).unwrap());
}
