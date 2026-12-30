use super::*;
use crate::objective::Objective;
use crate::replay::{self, Recorder};
use crate::session::Session;
use crate::turns::{Host, MachineId, OrderSource};
use std::io::Write;

const HUMAN: Player = Player(1);

fn opening() -> Session {
    opening_on(32)
}

fn opening_on(size: u16) -> Session {
    let mut w = World::new(Land::flat(size, size).unwrap().with_deposit(8, 8, 17), 12);
    let plain = Combat {
        max_hp: 100,
        armor: 0,
        sight: 3,
        travel: Travel::Instant,
        max_temperature: 0,
        electronics: None,
        shield: None,
        weapon: None,
    };
    let armed = |damage| Combat {
        weapon: Some(Weapon {
            rounds: 1,
            effect: crate::world::Effect::Direct,
            burst_hold: None,
            damage,
            delay: 5,
            range: 8.into(),
            harm: 2,
            magazine: None,
        }),
        ..plain
    };
    let enemy = w.spawn(Player(0), Pos { x: 13, y: 11 }).unwrap();
    w.set_initial_profile(enemy, armed(40), 100).unwrap();
    for (kind, x, y, demand) in [
        (2, 5, 5, 0),
        (23, 6, 5, 0),
        (12, 5, 6, 1),
        (12, 5, 7, 1),
        (12, 5, 8, 1),
        (31, 8, 9, 10),
        (33, 6, 9, 20),
        (0, 10, 10, 15),
        (4, 3, 2, 0),
        (4, 4, 2, 0),
    ] {
        let site = LcSite {
            footprint: if kind == 33 || kind == 0 {
                Footprint::decode(0xc800).unwrap()
            } else {
                Footprint::SINGLE
            },
            kind,
            demand,
            guns: if kind == 0 { 2 } else { 0 },
            generation: if kind == 23 { 100 } else { 0 },
            panels: u16::from(kind == 2),
            battery_room: if kind == 4 { 16 } else { 0 },
            loading_ticks: if kind == 31 { 22 } else { 0 },
            sale_ticks: if kind == 31 { 7 } else { 0 },
        };
        w.lc_structure(
            Pos { x, y },
            site,
            if kind == 0 { armed(60) } else { plain },
        )
        .unwrap();
    }
    let edge = size - 6;
    let points = [(5, 5), (6, 9), (10, 10), (edge, edge), (edge, 3)].map(|(x, y)| Pos { x, y });
    Session::start_lc(
        w,
        Product {
            combat: armed(8),
            price: 700,
            ticks: 1200,
        },
        {
            let mut profiles = [armed(14); 6];
            profiles[5].travel = Travel::vehicle(7);
            profiles
        },
        points,
    )
    .unwrap()
    .with_fog()
    .unwrap()
}

#[test]
fn a_queued_vehicle_cannot_reuse_an_earlier_launch_period() {
    let game = opening();
    let mut w = game.world().clone();
    let mut objective = game.objective();
    let unit = w.units().find(|u| u.is_factory()).unwrap().id();
    while w.tick() < 1205 {
        if w.tick() == 5 {
            for _ in 0..2 {
                w.issue(HUMAN, Command::Produce { unit }).unwrap();
            }
        }
        objective.before_battle(&mut w);
        w.step().unwrap();
    }
    let decode = |w: &World| World::restore(w.land().clone(), &w.snapshot());
    assert_eq!(w.unit(unit).unwrap().production(), Some((1, 1200)));
    assert!(decode(&w).is_ok());
    // The normal save has just launched its first vehicle. An already
    // finished second vehicle would make the next tick unrestorable.
    let (_, queue) = w.units.get_mut(&unit).unwrap().producer_mut().unwrap();
    queue.remaining = 0;
    assert!(decode(&w).is_err());
}

#[test]
fn wave_validation_allows_a_full_map_but_rejects_missing_arrivals_and_labs() {
    for size in [16, 32] {
        let game = opening_on(size);
        let mut w = game.world().clone();
        let mut objective = game.objective();
        while w.tick() < 195 {
            objective.before_battle(&mut w);
            w.step().unwrap();
        }
        // Exercise just the six timer callbacks, without casualties. The
        // smaller map will run out of space during the final wave.
        for wave in 1..=6 {
            w.tick = 195 + 7000 * wave - 1;
            if wave == 1 {
                let mut skipped = w.clone();
                skipped.tick += 1;
                let mut bytes = objective.encode();
                bytes[1] = (skipped.draw_random() % 3) as u8;
                assert!(Objective::decode(&bytes, &skipped).is_err());
            }
            objective.before_battle(&mut w);
            w.advance_clock().unwrap();
            assert_eq!(
                Objective::decode(&objective.encode(), &w).unwrap(),
                objective
            );
        }
        assert_eq!(w.lc_arrivals().unwrap() < 288, size == 16);
        w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        let mut wrong = objective.encode();
        wrong[1] = (wrong[1] + 1) % 3;
        assert!(Objective::decode(&wrong, &w).is_err());
        let mut stale = w.clone();
        let ed = stale
            .units
            .values_mut()
            .find(|u| u.player == Player(0))
            .unwrap();
        if let Role::Vehicle { order, .. } = &mut ed.role {
            *order = Order::Rally(Pos { x: 14, y: 14 });
        }
        assert!(Objective::decode(&objective.encode(), &stale).is_err());
        w.tick = 42203;
        objective.before_battle(&mut w);
        w.advance_clock().unwrap();
        assert!(
            Objective::decode(&objective.encode(), &w)
                .unwrap()
                .complete()
        );
        let lab = w.units().find(|u| u.lc_kind() == Some(12)).unwrap().id();
        w.units.remove(&lab);
        assert!(Objective::decode(&objective.encode(), &w).is_err());
    }
}

#[test]
fn lc_factory_interchange() {
    hovercraft("hover", false);
    hovercraft("dual", true);
}

fn hovercraft(name: &str, dual: bool) {
    let game = opening();
    let mut product = game.world().defender.unwrap();
    product.price = 715;
    product.ticks = 18;
    product.combat.max_hp = 317;
    product.combat.travel = Travel::Amphibious {
        straight: 7,
        rough: 7,
        shallow: 8,
        deep: 10,
        paved: 0,
        shore: 0,
    };
    let ids = [9 << 16, (13 << 16) + 2];
    let game = game.with_test_factory(ids, product, dual);
    // The checkpoint falls between paying for the order and its launch.
    let end = crate::interchange::mission_with_orders(game, name, 15, |g| {
        let w = g.world();
        let mut host = Host::resume(g.next_turn(), g.next_sequences()).unwrap();
        if w.tick() == 5 {
            let unit = w.units().find(|u| u.is_factory()).unwrap().id();
            let mut src = OrderSource::new(MachineId(1), g.next_sequences()[1]).unwrap();
            host.submit(src.issue(Command::Produce { unit }).unwrap())
                .unwrap();
        }
        host.seal().unwrap()
    });
    let w = end.world();
    assert_eq!(w.factory_design(), Some(ids));
    assert!(
        w.units()
            .filter(|u| u.combat == product.combat)
            .all(|u| u.anti_air_damage() == dual.then_some(8))
    );
    assert_eq!(w.credits(HUMAN), 3000 + w.income(HUMAN) - product.price);
    assert!(
        w.units()
            .any(|u| u.player == HUMAN && u.combat == product.combat)
    );
}

#[test]
fn defend_lc_research_through_first_wave() {
    let mut game = opening();
    let land = game.world().land().clone();
    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    let mut checkpoint = None;
    let mut ticks = Vec::new();
    game.capture_frames();
    while game.world().tick() < 7260 {
        let w = game.world();
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        if w.tick() == 5 {
            assert_eq!(w.credits(HUMAN), 3000);
            assert_eq!(w.spare_power(HUMAN), Some(52));
            let unit = w.units().find(|u| u.is_factory()).unwrap().id();
            let mut src = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
            host.submit(src.issue(Command::Produce { unit }).unwrap())
                .unwrap();
        }
        let turn = host.seal().unwrap();
        let report = game.advance(turn.clone()).unwrap();
        tape.record(&turn, &report).unwrap();
        ticks.extend(report);
        let Objective::Lc(goal) = game.objective() else {
            panic!()
        };
        let w = game.world();
        match w.tick() {
            25 => {
                assert_eq!(w.resources(Pos { x: 8, y: 8 }), 9);
                assert_eq!(w.income(HUMAN), 105);
                assert_eq!(w.credits(HUMAN), 2405);
                let save = game.save();
                game = Session::restore(land.clone(), &save).unwrap();
                game.capture_frames();
            }
            75 => {
                assert_eq!(w.resources(Pos { x: 8, y: 8 }), 0);
                assert_eq!(w.income(HUMAN), 750);
                assert_eq!(w.credits(HUMAN), 3050);
            }
            95 => {
                let shots = game.frame(3).shots();
                assert_eq!(shots.len(), 2);
                assert_eq!(shots[0], shots[1]);
                assert_eq!(shots[0].0, Pos { x: 11, y: 10 });
                assert!(w.units().all(|u| u.player() == HUMAN));
            }
            195 => assert_eq!(goal.timers(), [7195, 0]),
            1205 => {
                let defender = w.units().find(|u| u.building().is_none()).unwrap();
                assert_eq!(defender.anti_air_damage(), Some(8));
                let mut bad = w.clone();
                bad.units.get_mut(&defender.id).unwrap().air.weapon = AirWeapon::None;
                assert!(World::restore(w.land().clone(), &bad.snapshot()).is_err());
            }
            7195 => {
                assert_eq!(goal.wave(), 1);
                assert!(w.units().any(Unit::discharging));
                assert_eq!(goal.timers(), [14195, 9195]);
                assert_eq!(w.random_state(), 12 * 214013 + 2531011);
                assert_eq!(w.units().filter(|u| u.player() == Player(0)).count(), 36);
                assert_eq!(
                    w.units()
                        .filter(|u| u.flight_phase() == Some(FlightPhase::SpinUp))
                        .count(),
                    6
                );
            }
            7230 => {
                assert_eq!(w.units().filter(|u| u.in_flight()).count(), 6);
                let save = game.save();
                game = Session::restore(land.clone(), &save).unwrap();
                assert_eq!(save, game.save());
                checkpoint = Some(save);
            }
            _ => (),
        }
    }
    let recording = tape.finish().unwrap();
    let mut trace = Vec::new();
    let end = replay::play(land, &recording[..], |tick| trace.push(tick)).unwrap();
    assert_eq!(ticks, trace);
    assert_eq!(game.save(), end.save());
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
        write("lc.txt", &log);
        write("lc.rec", &recording);
        write("lc-mid.save", &checkpoint.unwrap());
        write("lc.save", &game.save());
    }
}

#[test]
fn lc1_tower_needs_power_to_shoot_aircraft_and_saves_enforce_domains() {
    let game = opening();
    let mut w = game.world().clone();
    // Clear the opening tank, then run the first wave without any player orders.
    let mut objective = game.objective();
    for _ in 0..195 {
        objective.before_battle(&mut w);
        w.step().unwrap();
    }
    w.tick = 7194;
    objective.before_battle(&mut w);
    w.step().unwrap();
    let tower = w.units().find(|u| u.lc_kind() == Some(0)).unwrap().id;
    let aircraft = w.units().find(|u| u.is_aircraft()).unwrap().id;
    let tank = w
        .units()
        .find(|u| u.player == Player(0) && !u.is_aircraft())
        .unwrap()
        .id;
    for (id, flight) in [
        (aircraft, None),
        (aircraft, Some(Flight::new(false))),
        (tank, Some(Flight::new(true))),
    ] {
        let mut bad = w.clone();
        bad.units.get_mut(&id).unwrap().flight = flight;
        assert!(World::restore(w.land().clone(), &bad.snapshot()).is_err());
    }
    for (id, weapon) in [(tower, AirWeapon::None), (aircraft, AirWeapon::Shared)] {
        let mut bad = w.clone();
        bad.units.get_mut(&id).unwrap().air.weapon = weapon;
        assert!(World::restore(w.land().clone(), &bad.snapshot()).is_err());
    }
    // Put a single airborne survivor just inside the tower's sight radius.
    w.units.retain(|&id, u| u.player == HUMAN || id == aircraft);
    for _ in 0..30 {
        w.step().unwrap();
    }
    assert!(w.unit(aircraft).unwrap().in_flight());
    w.units.get_mut(&aircraft).unwrap().pos = Pos { x: 13, y: 11 };
    w.refresh_vision();
    let mut dark = w.clone();
    dark.units.retain(|_, u| u.lc_kind() != Some(2));
    assert!(!dark.powered(tower));
    dark = World::restore(w.land().clone(), &dark.snapshot()).unwrap();
    dark.step().unwrap();
    assert!(dark.shots().is_empty());
    assert!(dark.unit(aircraft).is_some());
    assert!(w.powered(tower));
    w.step().unwrap();
    assert_eq!(w.shots().len(), 2);
    assert!(w.unit(aircraft).is_none());
    let gun = w.unit(tower).unwrap();
    assert_eq!(gun.anti_air_reload(), Some(gun.reload_ticks()));
}

#[test]
fn controller_loss_stops_production_and_research_loss_ends_defense() {
    let game = opening();
    let mut w = game.world().clone();
    let mut objective = game.objective();
    let id = |kind| w.units().find(|u| u.lc_kind() == Some(kind)).unwrap().id();
    let (factory, controller, lab) = (id(33), id(2), id(12));
    objective.before_battle(&mut w);
    w.step().unwrap();
    w.issue(HUMAN, Command::Produce { unit: factory }).unwrap();
    w.units.remove(&controller);
    w.units.remove(&lab);
    assert!(!w.powered(factory));
    assert_eq!(
        w.issue(HUMAN, Command::Produce { unit: factory }),
        Err(Error::NoPower)
    );
    while w.tick() < 246 {
        objective.before_battle(&mut w);
        w.step().unwrap();
        let Objective::Lc(e) = objective else {
            panic!()
        };
        assert_eq!(e.outcome(), (w.tick() == 246).then_some(false));
    }
    assert_eq!(w.unit(factory).unwrap().production(), Some((1, 1200)));
    let Objective::Lc(e) = objective else {
        panic!()
    };
    assert_eq!(e.goals(), [2, 0]);
    assert_eq!(w.income(HUMAN), 0);
    let snapshot = w.snapshot();
    World::restore(w.land().clone(), &snapshot).unwrap();
    for edit in 0..4 {
        let mut bad = w.clone();
        match edit {
            0 => bad.credits[1] += 1,
            1 => bad.accounts[1].production[0].paid = 0,
            2 => bad.lc_kit.as_mut().unwrap().initial = 0,
            _ => bad.income[1] = 250,
        }
        assert!(World::restore(w.land().clone(), &bad.snapshot()).is_err());
    }
}

#[test]
fn paired_lc_mounts_poll_together_and_forget_evacuated_targets() {
    let mut w = opening().world().clone();
    let tower = w.units().find(|u| u.lc_kind() == Some(0)).unwrap().id();
    let weapon = w
        .units
        .get_mut(&tower)
        .unwrap()
        .combat
        .weapon
        .as_mut()
        .unwrap();
    weapon.burst_hold = Some(0);
    weapon.damage = 1;
    weapon.delay = 18;
    for t in 1..=116 {
        w.step().unwrap();
        assert_eq!(w.shots().len(), if t == 94 || t == 116 { 2 } else { 0 });
        if t == 105 {
            assert_eq!(w.unit(tower).unwrap().fire_check_ticks(), 10);
            w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        }
    }
    w.lc_clear_ed();
    assert_eq!(w.unit(tower).unwrap().fire_check_ticks(), 0);
    World::restore(w.land().clone(), &w.snapshot()).unwrap();
}

fn battery_state(w: &mut World, id: UnitId) -> &mut PlantState {
    let Role::Lc(_, state) = &mut w.units.get_mut(&id).unwrap().role else {
        unreachable!()
    };
    state
}

#[test]
fn storage_balances_in_id_order_and_never_overdraws() {
    let mut w = opening().world().clone();
    let ids: Vec<_> = w
        .units()
        .filter(|u| u.battery().is_some())
        .map(Unit::id)
        .collect();
    let (a, b) = (ids[0], ids[1]);
    let energy = |w: &World, id| w.unit(id).unwrap().battery().unwrap().0;
    let full = 16 << 14;
    assert_eq!(energy(&w, a), full);
    assert_eq!(energy(&w, b), full);

    // Last dusk phase, 3 generated against 48 consumed. The two
    // batteries split 45, including the odd unit from the first.
    w.tick = 7294;
    w.step().unwrap();
    assert_eq!(w.solar_percent(), 3);
    assert_eq!(energy(&w, a), full - 23);
    assert_eq!(energy(&w, b), full - 22);
    assert!(w.unit(a).unwrap().discharging());
    let factory = w.units().find(|u| u.is_factory()).unwrap().id();
    battery_state(&mut w, a).energy = 1;
    battery_state(&mut w, b).energy = 47;
    assert!(w.powered(factory));
    assert_eq!(w.lc_energy().0, 48);
    w.step().unwrap();
    assert_eq!(w.solar_percent(), 0);
    assert_eq!(w.lc_energy().0, 0);
    assert!(!w.powered(factory));
    assert!(!w.units().any(Unit::discharging));
    for value in [full / 50, full / 50 + 1] {
        battery_state(&mut w, a).energy = value;
        assert_eq!(w.powered(factory), value > full / 50);
    }

    // A nearly-full battery caps its share. The second receives
    // the rest of the actual surplus, and both stop at capacity.
    battery_state(&mut w, a).energy = full - 1;
    battery_state(&mut w, b).energy = full - 100;
    w.tick = 16383;
    w.step().unwrap();
    assert_eq!(energy(&w, a), full);
    assert_eq!(energy(&w, b), full - 49);
    w.step().unwrap();
    assert_eq!(w.lc_energy(), (2 * u64::from(full), 2 * u64::from(full)));
}

#[test]
fn invalid_opening_energy_and_impossible_discharge_are_rejected() {
    let mut w = opening().world().clone();
    let id = w.units().find(|u| u.battery().is_some()).unwrap().id();
    let full = w.unit(id).unwrap().battery().unwrap().1;
    let decode = |w: &World| World::restore(w.land().clone(), &w.snapshot());
    battery_state(&mut w, id).energy = full - 1;
    assert!(decode(&w).is_err());
    battery_state(&mut w, id).energy = full;
    w.step().unwrap();
    assert!(decode(&w).is_ok());
    battery_state(&mut w, id).energy = full + 1;
    assert!(decode(&w).is_err());
    let state = battery_state(&mut w, id);
    state.energy = 0;
    state.discharging = true;
    assert!(decode(&w).is_err());
}
