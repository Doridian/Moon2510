use super::*;
use crate::land::Land;
use crate::objective::Objective;
use crate::parameters::{Parameters, tests::ed_fixture};
use crate::replay::{self, Recorder};
use crate::session::Session;
use crate::turns::{Host, MachineId, OrderSource, Turn};
use crate::world::{Building, Combat, Command, Weapon};
use std::io::Write;

const BASE: Pos = Pos { x: 12, y: 12 };
const ENTRY: Pos = Pos { x: 29, y: 29 };

fn command_turn(g: &Session, cmd: Option<Command>) -> Turn<Command> {
    let mut host = Host::resume(g.next_turn(), g.next_sequences()).unwrap();
    if let Some(command) = cmd {
        let mut src = OrderSource::new(MachineId(1), g.next_sequences()[1]).unwrap();
        host.submit(src.issue(command).unwrap()).unwrap();
    }
    host.seal().unwrap()
}

fn turn(g: &mut Session, cmd: Option<Command>) {
    g.advance(command_turn(g, cmd)).unwrap();
}

fn advance(g: &mut Session, tick: u64) {
    while g.world().tick() < tick && !g.finished() {
        turn(g, None);
    }
}

fn mission(g: &Session) -> Ed1 {
    let Objective::Ed1(e) = g.objective() else {
        panic!()
    };
    e
}

fn resume(g: &Session) -> Session {
    let game = Session::restore(g.world().land().clone(), &g.save()).unwrap();
    assert_eq!(game.save(), g.save());
    game
}

fn opening(ambush: bool) -> (Session, Command) {
    let mut land = Land::flat(32, 32).unwrap();
    for x in 10..=14 {
        land = land.with_deposit(x, 9, 255);
    }
    let mut w = World::new(land, 12);
    let target = w
        .outpost(Pos { x: 1, y: 2 }, false, crate::mesh::Footprint::SINGLE)
        .unwrap();
    let unit = w.spawn(HUMAN, Pos { x: 1, y: 1 }).unwrap();
    let plain = Combat {
        travel: crate::world::Travel::Instant,
        max_hp: 150,
        armor: 0,
        sight: 2,
        shield: None,
        weapon: None,
    };
    let armed = |damage| Combat {
        weapon: Some(Weapon {
            rounds: 1,
            burst_hold: None,
            damage,
            range: 5.into(),
            delay: 4,
            harm: 2,
            magazine: None,
        }),
        ..plain
    };
    w.set_initial_profile(unit, armed(1000), 100).unwrap();
    if ambush {
        let guard = w.spawn(ENEMY, Pos { x: 2, y: 1 }).unwrap();
        w.set_initial_profile(guard, armed(1000), 100).unwrap();
        w.issue(
            ENEMY,
            Command::Attack {
                unit: guard,
                target: unit,
            },
        )
        .unwrap();
    }
    let mut r = Parameters::parse(&ed_fixture())
        .unwrap()
        .ed_recipe()
        .unwrap();
    for plan in &mut r.buildings {
        plan.ticks = 2;
        plan.price = 10;
    }
    r.capacity = 1000;
    r.reach = 12;
    r.carrier.ticks = 1;
    r.carrier.price = 10;
    let g = Session::start_ed1(
        w,
        r,
        [armed(20), armed(40), plain],
        [ENTRY, Pos { x: 25, y: 4 }, BASE, Pos { x: 23, y: 13 }],
    )
    .unwrap()
    .with_fog()
    .unwrap();
    (g, Command::Attack { unit, target })
}

fn setup() -> Session {
    let (mut g, attack) = opening(false);
    turn(&mut g, Some(attack));
    assert!(mission(&g).enemy_ai());
    assert!(!g.world().explored(HUMAN, BASE));
    assert_eq!(mission(&g).enabled(), [false, false]);
    advance(&mut g, 60);
    assert_eq!(mission(&g).enabled(), [true, false]);
    assert!(g.world().explored(HUMAN, BASE));
    assert!(!g.world().visible(HUMAN, BASE));
    advance(&mut g, 365);
    assert!(!g.world().has_constructor());
    let mut g = resume(&g);
    advance(&mut g, 370);
    assert_eq!(mission(&g).goals(), [1, 0]);
    assert_eq!(mission(&g).wave_period(), 5169);
    assert!(g.world().has_constructor());
    resume(&g)
}

#[test]
fn timer_fires_at_absolute_multiples_and_keeps_pair_order() {
    let mut g = setup();
    advance(&mut g, 5165);
    assert_eq!(g.world().random_state(), 12);
    let mut restarted = resume(&g);
    for tick in [5170, 10340] {
        advance(&mut g, tick);
        advance(&mut restarted, tick);
        assert_eq!(g.save(), restarted.save());
        let w = g.world();
        let enemy = w
            .units()
            .filter(|u| u.player() == ENEMY)
            .collect::<Vec<_>>();
        assert_eq!(enemy.len(), if tick == 5170 { 10 } else { 20 });
        for pair in enemy.as_chunks::<2>().0 {
            assert_eq!(pair[0].weapon_damage(), Some(20));
            assert_eq!(pair[1].weapon_damage(), Some(40));
        }
        if tick == 5170 {
            assert_eq!(w.random_state(), 12 * 214013 + 2531011);
        }
    }
}

#[test]
fn raid_hauls_ore_and_evacuates_across_a_wave() {
    let (mut game, attack) = opening(false);
    let land = game.world().land().clone();
    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    let mut checkpoint = None;
    let mut ticks = Vec::new();
    let mine = Pos { x: 13, y: 11 };
    let builds = [
        (Building::PowerPlant, Pos { x: 11, y: 12 }),
        (Building::Base, Pos { x: 12, y: 11 }),
        (Building::Mine, mine),
        (Building::Refinery, Pos { x: 13, y: 12 }),
    ];
    while !game.finished() && game.world().tick() < 10_500 {
        let w = game.world();
        let cmd = match w.tick() {
            0 => Some(attack),
            t @ 370..=385 => {
                let (building, at) = builds[((t - 370) / 5) as usize];
                let unit = w.units().find(|u| u.is_builder()).unwrap().id();
                Some(Command::Construct { unit, building, at })
            }
            390 => {
                let unit = w
                    .units()
                    .find(|u| u.building() == Some(Building::Base))
                    .unwrap()
                    .id();
                Some(Command::Produce { unit })
            }
            // Sell through the first wave and evacuate during the second.
            2950 => {
                let unit = w.units().find(|u| u.is_carrier()).unwrap().id();
                Some(Command::Harvest { unit, at: mine })
            }
            _ => None,
        };
        let orders = command_turn(&game, cmd);
        let report = game.advance(orders.clone()).unwrap();
        tape.record(&orders, &report).unwrap();
        ticks.extend(report);
        let w = game.world();
        if w.tick() == 5170 {
            // Each of five veins yielded 31 full loads and a partial one.
            // Restore partway through selling load 44 after the first wave.
            let (loads, paid) = w.ed1_refining().unwrap();
            assert_eq!(loads, 5 * 32 - 43);
            assert!((1..50).contains(&paid));
            assert_eq!(w.income(HUMAN), 43 * 250 + 5 * u32::from(paid));
            assert_eq!(w.cargo_capacity(), 8);
            assert_eq!(w.conquest_counts(ENEMY), (10, 0));
            checkpoint = Some(game.save());
            game = resume(&game);
        } else if w.tick() == 10_170 {
            let mut d = mission(&game);
            assert_eq!(d.decision, 10_166);
            assert_eq!(
                Objective::decode(&d.encode(), w).unwrap(),
                Objective::Ed1(d)
            );
            // The preceding poll is a valid grant date, but one poll
            // interval cannot pay for the observed victory.
            d.grant = 10_065;
            assert!(Objective::decode(&d.encode(), w).is_err());
        }
    }
    let d = mission(&game);
    assert_eq!(d.goals(), [1, 1]);
    assert_eq!(d.outcome(), Some(true));
    assert_eq!(d.decision, 10_166);
    assert_eq!(d.result_tick(), Some(d.decision + 272));
    assert!(game.world().credits(HUMAN) >= GOAL);
    assert_eq!(game.world().conquest_counts(HUMAN), (0, 0));
    assert_eq!(game.world().conquest_counts(ENEMY), (20, 0));
    assert_eq!(game.world().ed1_refining(), None);
    resume(&game);
    let checkpoint = checkpoint.unwrap();
    let recording = tape.finish().unwrap();
    let mut trace = Vec::new();
    let end = replay::play(land, &recording[..], |tick| trace.push(tick)).unwrap();
    assert_eq!(ticks, trace);
    assert_eq!(end.save(), game.save());
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let write = |name: &str, bytes: &[u8]| {
            std::fs::File::create_new(std::path::Path::new(&dir).join(name))
                .unwrap()
                .write_all(bytes)
                .unwrap();
        };
        let mut log = Vec::new();
        for tick in ticks {
            writeln!(log, "{tick}").unwrap();
        }
        write("raid.txt", &log);
        write("raid.rec", &recording);
        write("raid.save", &game.save());
        write("raid-mid.save", &checkpoint);
    }
}

#[test]
fn loss_requires_a_casualty_and_an_empty_human_force() {
    let g = setup();
    let mut w = g.world().clone();
    let mut goal = mission(&g);
    w.evacuate_ed();
    goal.after_step(true);
    while w.tick() < 491 {
        goal.step(&mut w);
        w.step().unwrap();
        assert_eq!(goal.outcome(), (w.tick() == 491).then_some(false));
    }
    assert_eq!(goal.goals(), [1, 2]);
    let bytes = goal.encode();
    assert_eq!(Objective::decode(&bytes, &w).unwrap(), Objective::Ed1(goal));
    for offset in [1, 2, 3, 11, 19] {
        let mut bad = bytes.clone();
        bad[offset] = 255;
        assert!(Objective::decode(&bad, &w).is_err());
    }
}

#[test]
fn early_wipe_fails_unless_the_last_lc_building_also_falls() {
    for simultaneous in [false, true] {
        let (mut g, attack) = opening(true);
        turn(&mut g, simultaneous.then_some(attack));
        assert_eq!(g.world().conquest_counts(HUMAN), (0, 0));
        advance(&mut g, 365);
        assert_eq!(mission(&g).goals(), [0, 0]);
        advance(&mut g, 370);
        let mut g = resume(&g);
        if simultaneous {
            assert!(g.world().has_constructor());
            assert_eq!(mission(&g).goals(), [1, 0]);
            assert!(!g.finished());
        } else {
            assert_eq!(mission(&g).goals(), [2, 0]);
            assert_eq!(mission(&g).enabled(), [true, false]);
            assert!(!g.finished());
            let mut forged = mission(&g);
            forged.failed = false;
            assert!(Objective::decode(&forged.encode(), g.world()).is_err());
            advance(&mut g, 400);
            assert_eq!(mission(&g).outcome(), Some(false));
            assert_eq!(mission(&g).result_tick(), Some(390));
            resume(&g);
        }
    }
}

#[test]
fn wave_closes_on_builder_inside_occupied_base_across_checkpoint() {
    let mut g = setup();
    let unit = g.world().units().find(|u| u.is_builder()).unwrap().id();
    for (building, at) in [
        (Building::PowerPlant, Pos { x: 11, y: 12 }),
        (Building::Base, Pos { x: 12, y: 11 }),
        (Building::Mine, Pos { x: 13, y: 12 }),
        (Building::Refinery, Pos { x: 12, y: 13 }),
    ] {
        turn(&mut g, Some(Command::Construct { unit, building, at }));
    }
    advance(&mut g, 5170);
    let mut resumed = resume(&g);
    advance(&mut g, 5240);
    advance(&mut resumed, 5240);
    assert_eq!(g.save(), resumed.save());
    assert_eq!(g.world().unit(unit).unwrap().pos(), BASE);
    for enemy in g.world().units().filter(|u| u.player() == ENEMY) {
        assert!(enemy.pos().distance(BASE) <= enemy.range());
        assert_eq!(enemy.command(), None);
    }
}
