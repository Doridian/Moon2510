use super::*;
use crate::objective::{Ed3, Objective};
use crate::session::Session;
use crate::turns::{Host, MachineId, OrderSource, Turn};

fn pos(x: u16, y: u16) -> Pos {
    Pos { x, y }
}

fn opening() -> (Session, UnitId, UnitId) {
    setup(false)
}

fn setup(with_air: bool) -> (Session, UnitId, UnitId) {
    let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
    let human = Player(1);
    for x in 2..5 {
        w.ed3_structure(human, pos(x, 2), Footprint::SINGLE)
            .unwrap();
    }
    let site = w
        .ed3_structure(human, pos(8, 8), Footprint::decode(0xc000).unwrap())
        .unwrap();
    w.set_initial_hp(site, 25).unwrap();
    let allies = [
        site,
        w.ed3_structure(human, pos(4, 8), Footprint::SINGLE)
            .unwrap(),
        w.ed3_structure(human, pos(6, 8), Footprint::SINGLE)
            .unwrap(),
    ];
    let attacker = w.spawn(Player(0), pos(8, 11)).unwrap();
    let plain = w.unit(attacker).unwrap().combat;
    let armed = Combat {
        weapon: Some(Weapon {
            rounds: 1,
            damage: 500,
            delay: 5,
            range: 8.into(),
            harm: 2,
            effect: crate::world::Effect::Direct,
            burst_hold: None,
            magazine: None,
        }),
        ..plain
    };
    w.set_initial_profile(attacker, armed, 100).unwrap();
    if with_air {
        let plane = w.spawn(Player(0), pos(17, 17)).unwrap();
        w.set_initial_profile(
            plane,
            Combat {
                travel: Travel::Vehicle { straight: 8 },
                max_hp: 500,
                ..plain
            },
            100,
        )
        .unwrap();
        w.configure_aviation(plane, Some(false), AirWeapon::None)
            .unwrap();
        let tank = w.spawn(human, pos(17, 15)).unwrap();
        w.set_initial_profile(tank, Combat { sight: 12, ..armed }, 100)
            .unwrap();
        let rocket = Weapon {
            delay: 45,
            damage: 10,
            ..armed.weapon.unwrap()
        };
        w.configure_aviation(tank, None, AirWeapon::Separate(rocket))
            .unwrap();
    }
    let kit = Ed3Kit {
        allies,
        disabled: [(site, 30)].into(),
        repairer: plain,
        builder: plain,
        truck: plain,
        wave: [armed; 2],
        repair_hp: 1,
        repair_electronics: 10,
    };
    let points = [
        pos(1, 1),
        pos(8, 11),
        pos(1, 25),
        pos(12, 24),
        pos(4, 4),
        pos(8, 8),
        pos(4, 8),
        pos(25, 25),
        pos(11, 7),
        pos(9, 8),
        pos(4, 8),
        pos(6, 8),
    ];
    let game = Session::start_ed3(w, kit, points)
        .unwrap()
        .with_fog()
        .unwrap();
    (game, site, attacker)
}

fn mission(game: &Session) -> Ed3 {
    let Objective::Ed3(m) = game.objective() else {
        panic!("expected ED escort")
    };
    m
}

fn seal(game: &Session, input: Option<(MachineId, Command)>) -> Turn<Command> {
    let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
    if let Some((slot, command)) = input {
        let mut source =
            OrderSource::new(slot, game.next_sequences()[usize::from(slot.0)]).unwrap();
        host.submit(source.issue(command).unwrap()).unwrap();
    }
    host.seal().unwrap()
}

fn advance(game: &mut Session, until: u64, first: Option<(MachineId, Command)>) {
    let mut first = first;
    while game.world().tick() < until {
        game.advance(seal(game, first.take())).unwrap();
    }
    assert_eq!(game.world().tick(), until);
}

fn reload(game: &Session) -> Session {
    let bytes = game.save();
    let saved = Session::restore(game.world().land().clone(), &bytes).unwrap();
    assert_eq!(saved.save(), bytes);
    saved
}

#[test]
fn escort_air_interchange() {
    let (game, _, _) = setup(true);
    let w = game.world();
    let plane = w.unit_at(pos(17, 17)).unwrap().id();
    let tank = w.unit_at(pos(17, 15)).unwrap().id();
    for id in [plane, tank] {
        let mut bad = w.clone();
        let unit = bad.units.get_mut(&id).unwrap();
        unit.air.weapon = AirWeapon::None;
        unit.flight = None;
        assert!(World::restore(w.land().clone(), &bad.snapshot()).is_err());
    }

    // Take off before issuing the attack. Recover while the secondary
    // launcher is cooling down and the ground cannon remains available.
    let end = crate::interchange::mission_with_orders(game, "cover", 15, |g| {
        let order = match g.world().tick() {
            0 => Some((
                MachineId(0),
                Command::Move {
                    unit: plane,
                    to: pos(23, 17),
                },
            )),
            10 => {
                assert!(g.world().unit(plane).unwrap().in_flight());
                Some((
                    MachineId(1),
                    Command::Attack {
                        unit: tank,
                        target: plane,
                    },
                ))
            }
            _ => None,
        };
        seal(g, order)
    });
    let w = end.world();
    assert_eq!(w.unit(plane).unwrap().hp(), 490);
    let gun = w.unit(tank).unwrap();
    assert_eq!(gun.reload_ticks(), 0);
    assert!(gun.anti_air_reload().unwrap() > 0);
}

#[test]
fn partial_electronics_repair_resumes_before_the_first_wave() {
    let (mut game, site, _) = opening();
    advance(&mut game, 70, None);
    assert_eq!(mission(&game).goals(), [1, 0, 0, 0]);
    let w = game.world();
    let target = w.unit(site).unwrap();
    let hp = target.hp();
    let crew = w.unit_at(pos(11, 8)).unwrap();
    assert!(w.repairer(crew));
    let to = w.repair_position(crew, target, &[]).unwrap();
    // The forward wing permits repair from two tiles east of the anchor.
    assert_eq!(to, pos(10, 7));
    let command = Command::Move {
        unit: crew.id(),
        to,
    };
    advance(&mut game, 75, Some((MachineId(1), command)));
    let w = game.world();
    assert_eq!(w.unit(site).unwrap().hp(), hp + 3);
    assert_eq!(w.escort.as_ref().unwrap().kit.disabled[&site], 10);
    let mut resumed = reload(&game);
    for tick in [80, 90, 110] {
        advance(&mut game, tick, None);
        advance(&mut resumed, tick, None);
        assert_eq!(resumed.save(), game.save());
        let w = game.world();
        assert!(!w.disabled(w.unit(site).unwrap()));
        // Goal one only needs electronics, even with hull damage.
        assert!(w.unit(site).unwrap().hp() < w.unit(site).unwrap().max_hp());
        assert_eq!(mission(&game).defense_end(), (tick >= 90).then_some(36087));
    }
    assert_eq!(mission(&game).timer(), 7908);
    assert_eq!(game.world().ed3_groups(), (true, false, 4));
    reload(&game);
}

#[test]
fn destroyed_ally_cannot_be_repaired_or_left_in_the_disabled_set() {
    let (mut game, site, attacker) = opening();
    advance(&mut game, 70, None);
    let command = Command::Attack {
        unit: attacker,
        target: site,
    };
    advance(&mut game, 75, Some((MachineId(0), command)));
    let w = game.world();
    assert!(w.unit(site).is_none());
    assert!(!w.escort.as_ref().unwrap().kit.disabled.contains_key(&site));
    let mut stale = w.clone();
    stale.escort.as_mut().unwrap().kit.disabled.insert(site, 1);
    assert!(World::restore(w.land().clone(), &stale.snapshot()).is_err());
    let mut resumed = reload(&game);
    advance(&mut resumed, 90, None);
    assert_eq!(mission(&resumed).goals(), [1, 0, 2, 0]);
    assert_eq!(mission(&resumed).outcome(), None);
    let mut ending = reload(&resumed);
    advance(&mut ending, 110, None);
    assert_eq!(mission(&ending).result_tick(), Some(108));
    assert_eq!(mission(&ending).outcome(), Some(false));
    assert_eq!(ending.world().ed3_groups(), (true, false, 0));
    reload(&ending);
}

#[test]
fn final_repair_poll_accepts_work_completed_before_it_only() {
    let (mut game, site, _) = opening();
    advance(&mut game, 4925, None);
    assert_eq!(mission(&game).repair_deadline(), Some(4935));
    let mut late = reload(&game);
    let unit = game.world().unit_at(pos(11, 8)).unwrap().id();
    let order = Some((
        MachineId(1),
        Command::Move {
            unit,
            to: pos(10, 7),
        },
    ));
    advance(&mut game, 4935, order);
    assert_eq!(mission(&game).goals(), [1, 1, 0, 0]);
    assert_eq!(mission(&game).defense_end(), Some(40935));
    reload(&game);

    // Starting one turn later leaves a single repair step outstanding
    // at the poll. Resolving it during the loss delay cannot undo defeat.
    advance(&mut late, 4930, None);
    advance(&mut late, 4935, order);
    assert_eq!(mission(&late).goals(), [1, 2, 0, 0]);
    let mut resumed = reload(&late);
    advance(&mut resumed, 4960, None);
    let w = resumed.world();
    assert!(!w.disabled(w.unit(site).unwrap()));
    assert_eq!(mission(&resumed).result_tick(), Some(4956));
    assert_eq!(mission(&resumed).outcome(), Some(false));
    reload(&resumed);
}

#[test]
#[ignore = "36,210 ticks plus replay, exercised in release by native CI"]
fn escort_wins_after_a_convoy_casualty() {
    use crate::replay::{self, Recorder};
    use std::io::Write;

    let (mut game, _, attacker) = opening();
    let land = game.world().land().clone();
    let mut recorder = Recorder::start(Vec::new(), &game).unwrap();
    let mut trace = Vec::new();
    let mut mid = None;
    for tick in (0..36_210).step_by(5) {
        let w = game.world();
        let goal = mission(&game);
        let input = match tick {
            70 => Some((
                MachineId(1),
                Command::Move {
                    unit: w.unit_at(pos(11, 8)).unwrap().id(),
                    to: pos(10, 7),
                },
            )),
            // Keep the convoy's first requested tile occupied. Every
            // replacement must reserve space for the next arrival.
            80 => Some((
                MachineId(0),
                Command::Move {
                    unit: attacker,
                    to: pos(12, 24),
                },
            )),
            36_090 => {
                assert_eq!(goal.goals(), [1, 1, 1, 0]);
                assert_eq!(w.ed3_groups(), (true, true, 20));
                assert_eq!(w.unit_at(pos(12, 24)).unwrap().id(), attacker);
                let trucks = goal.trucks().map(Option::unwrap);
                assert_eq!(
                    trucks.map(|id| w.unit(id).unwrap().pos()),
                    [
                        pos(13, 24),
                        pos(14, 24),
                        pos(15, 24),
                        pos(16, 24),
                        pos(17, 24),
                        pos(14, 25),
                    ]
                );
                assert_eq!(goal.convoy_counts(w), (6, 4));
                Some((
                    MachineId(0),
                    Command::Attack {
                        unit: attacker,
                        target: trucks[0],
                    },
                ))
            }
            36_095 => {
                assert_eq!(goal.trucks()[0], None);
                assert_eq!(goal.convoy_counts(w), (5, 3));
                mid = Some(game.save());
                game = reload(&game);
                None
            }
            36_110 => {
                // The first poll found only three trucks in range.
                assert_eq!(goal.outcome(), None);
                assert_eq!(goal.convoy_counts(w), (5, 3));
                Some((
                    MachineId(1),
                    Command::Move {
                        unit: goal.trucks()[4].unwrap(),
                        to: pos(15, 25),
                    },
                ))
            }
            _ => None,
        };
        let turn = seal(&game, input);
        let ticks = game.advance(turn.clone()).unwrap();
        recorder.record(&turn, &ticks).unwrap();
        trace.extend(ticks);
    }
    let goal = mission(&game);
    assert_eq!(goal.convoy_counts(game.world()), (5, 4));
    assert_eq!(goal.result_tick(), Some(36_209));
    assert_eq!(goal.outcome(), Some(true));
    let final_save = reload(&game).save();
    let recording = recorder.finish().unwrap();
    let mut replayed = Vec::new();
    let end = replay::play(land, &recording[..], |tick| replayed.push(tick)).unwrap();
    assert_eq!(replayed, trace);
    assert_eq!(end.save(), final_save);
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let mut log = Vec::new();
        for tick in trace {
            writeln!(log, "{tick}").unwrap();
        }
        for (name, bytes) in [
            ("escort.txt", log),
            ("escort.rec", recording),
            ("escort-mid.save", mid.unwrap()),
            ("escort.save", final_save),
        ] {
            std::fs::File::create_new(std::path::Path::new(&dir).join(name))
                .unwrap()
                .write_all(&bytes)
                .unwrap();
        }
    }
}
