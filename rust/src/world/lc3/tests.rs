use super::*;
use crate::objective::Objective;
use crate::replay::{self, Recorder};
use crate::session::Session;
use crate::turns::{Host, MachineId, OrderSource};
use std::io::Write;

const ED: Player = Player(0);
const LC: Player = Player(1);

fn plain() -> World {
    World::new(Land::flat(32, 32).unwrap(), 12)
}

#[test]
fn only_explored_structures_remain_targetable() {
    let mut w = plain();
    let at = Pos { x: 23, y: 21 };
    let wing = Pos { x: 24, y: 21 };
    let gun = w
        .outpost(at, false, Footprint::decode(0xc000).unwrap())
        .unwrap();
    assert_eq!(w.unit_at(wing).unwrap().id(), gun);
    let mobile = w
        .spawn_profile(ED, Pos { x: 25, y: 21 }, Combat::STOCK, 100)
        .unwrap();
    let unit = w
        .spawn_profile(LC, Pos { x: 1, y: 1 }, Combat::STOCK, 100)
        .unwrap();
    w.set_lc3().unwrap();
    w.enable_fog().unwrap();
    w.step().unwrap();
    assert!(!w.visible_unit(LC, w.unit(gun).unwrap()));
    w.show_lc_area(wing, 0);
    assert!(!w.explored(LC, at));
    assert!(!w.visible(LC, wing));
    assert!(w.visible_unit(LC, w.unit(gun).unwrap()));
    assert!(!w.visible_unit(LC, w.unit(mobile).unwrap()));
    assert_eq!(
        w.issue(LC, Command::Attack { unit, target: gun }),
        Err(Error::WrongUnitType)
    );
    assert_eq!(
        w.issue(LC, Command::Produce { unit }),
        Err(Error::WrongUnitType)
    );
    let saved = w.snapshot();
    let land = w.land().clone();
    assert_eq!(
        World::restore(land.clone(), &saved).unwrap().snapshot(),
        saved
    );
    let reject = |bad: World| assert!(World::restore(land.clone(), &bad.snapshot()).is_err());
    let mut invalid = w.clone();
    invalid.credits[0] -= 1;
    reject(invalid);
    let mut invalid = w.clone();
    invalid.units.get_mut(&gun).unwrap().player = LC;
    reject(invalid);
    let Role::Vehicle { order, .. } = &mut w.units.get_mut(&unit).unwrap().role else {
        unreachable!()
    };
    *order = Order::Attack(gun);
    reject(w);
}

#[test]
fn artillery_interchange() {
    play_artillery(false)
}

#[test]
fn daylight_interchange() {
    // Hold the final gun through the third poll and take the base just
    // before 898 + 201 + 682*21. Dawn falls inside the padded final turn.
    play_artillery(true)
}

fn beam_duel(w: &mut World) -> (UnitId, UnitId) {
    let cruiser = Combat {
        weapon: Some(Weapon {
            damage: 146,
            rounds: 2,
            delay: 21,
            range: 32.into(),
            harm: 5,
            effect: crate::world::Effect::Beam(crate::world::Beam::Electric),
            burst_hold: Some(9),
            magazine: Some(Magazine {
                capacity: 8,
                cost: 2,
                period: 512,
            }),
        }),
        ..Combat::STOCK
    };
    let gunner = Combat {
        max_hp: 200,
        electronics: Some(Electronics {
            threshold: 65,
            recovers: true,
        }),
        weapon: Some(Weapon {
            damage: 1,
            delay: 2,
            ..Weapon::test_gun()
        }),
        ..Combat::STOCK
    };
    (
        w.spawn_profile(LC, Pos { x: 3, y: 2 }, cruiser, 100)
            .unwrap(),
        w.spawn_profile(ED, Pos { x: 4, y: 2 }, gunner, 100)
            .unwrap(),
    )
}

fn check_beam(game: &Session, cruiser: UnitId, gun: UnitId, gunner: UnitId) {
    let (hp, damage, ammo, hits) = match game.world().tick() {
        // Redirect at +5. Neither the old target nor the new one
        // should take the remaining pulses of the first volley.
        85 | 90 => {
            assert_eq!(game.world().unit(gun).unwrap().hp(), 128);
            ([200; 5], [0; 5], 6, [0; 5])
        }
        // Fire again at 291, then restore at 295. The second and third
        // pulses deal 72 and 2 at +5 and +7 without another ammo debit.
        295 => ([128; 5], [72, 71, 70, 69, 68], 4, [1; 5]),
        300 => ([56, 56, 54, 54, 54], [139, 138, 139, 138, 137], 4, [1; 5]),
        // The gunner fires alongside the cruiser at 291. Its standing
        // order resumes at equality on 372. Its frozen reload advances
        // from two to one on that tick, so it fires on 373 and 375.
        375 => ([54; 5], [66, 65, 64, 63, 62], 4, [1, 1, 2, 2, 3]),
        _ => return,
    };
    for (i, expected) in hp.into_iter().enumerate() {
        let w = game.frame(i);
        let target = w.unit(gunner).unwrap();
        assert_eq!(target.hp(), expected);
        assert_eq!(target.electronics(), Some((damage[i], 65)));
        assert_eq!(target.electronics_offline(), damage[i] > 65);
        let shooter = w.unit(cruiser).unwrap();
        assert_eq!(shooter.ammo(), Some((ammo, 8)));
        assert_eq!(shooter.hp(), shooter.max_hp() - hits[i]);
    }
}

fn thermal_duel(w: &mut World) -> (UnitId, UnitId) {
    let laser = Combat {
        weapon: Some(Weapon {
            damage: 146,
            rounds: 2,
            delay: 21,
            harm: 5,
            effect: crate::world::Effect::Beam(Beam::Thermal),
            burst_hold: Some(21),
            ..Weapon::test_gun()
        }),
        ..Combat::STOCK
    };
    let hull = Combat {
        max_temperature: 145,
        ..Combat::STOCK
    };
    (
        w.spawn_profile(LC, Pos { x: 2, y: 6 }, laser, 100).unwrap(),
        w.spawn_profile(ED, Pos { x: 3, y: 6 }, hull, 100).unwrap(),
    )
}

#[test]
fn deployment_binds_thermal_limits_but_allows_heat_and_casualties() {
    let mut opening = plain();
    let (unit, target) = thermal_duel(&mut opening);
    opening.set_lc3().unwrap();
    let restore = |w: &World| World::restore(w.land().clone(), &w.snapshot()).unwrap();
    for limit in [0, 146, u16::MAX] {
        let mut forged = opening.clone();
        forged
            .units
            .get_mut(&target)
            .unwrap()
            .combat
            .max_temperature = limit;
        assert!(!restore(&forged).matches_air_roster(&opening));
    }

    let mut w = opening.clone();
    w.issue(LC, Command::Attack { unit, target }).unwrap();
    w.step().unwrap();
    let mut w = restore(&w);
    assert_eq!(w.units[&target].temperature(), Some((28, 145)));
    assert!(w.matches_air_roster(&opening));
    for _ in 0..32 {
        w.step().unwrap();
    }
    let w = restore(&w);
    assert!(w.unit(target).is_none());
    assert!(w.matches_air_roster(&opening));
}

fn check_thermal(game: &Session, unit: UnitId, target: UnitId) {
    if !(290..=320).contains(&game.world().tick()) {
        return;
    }
    for i in 0..5 {
        let w = game.frame(i);
        // Save one tick before cooling and the third pulse coincide.
        // The hull survives the first volley exactly at its limit.
        let heat = match w.tick() {
            286..=290 => 28,
            291..=295 => 56,
            296..=300 => 83,
            301..=304 => 111,
            305 => 145,
            306..=315 => 144,
            316..=317 => 143,
            318..=320 => {
                // The next launch overheats the hull and ends the attack.
                assert!(w.unit(target).is_none());
                assert_eq!(w.unit(unit).unwrap().command(), None);
                continue;
            }
            _ => unreachable!(),
        };
        let hull = w.unit(target).unwrap();
        assert_eq!(hull.temperature(), Some((heat, 145)));
        assert_eq!(hull.hp(), hull.max_hp());
    }
}

fn ion_duel(w: &mut World) -> (UnitId, UnitId) {
    let ion = Combat {
        weapon: Some(Weapon {
            damage: 100,
            rounds: 1,
            range: 4.into(),
            delay: 20,
            harm: 5,
            effect: crate::world::Effect::Ion(crate::world::IonSpeed::Updated),
            burst_hold: Some(0),
            ..Weapon::test_gun()
        }),
        ..Combat::STOCK
    };
    let defender = Combat {
        shield: Some(Shield {
            capacity: 40,
            period: 2,
        }),
        electronics: Some(Electronics {
            threshold: 580,
            recovers: true,
        }),
        weapon: Some(Weapon {
            damage: 1,
            range: 4.into(),
            delay: 2,
            ..Weapon::test_gun()
        }),
        ..Combat::STOCK
    };
    (
        w.spawn_profile(LC, Pos { x: 2, y: 10 }, ion, 100).unwrap(),
        w.spawn_profile(ED, Pos { x: 6, y: 10 }, defender, 100)
            .unwrap(),
    )
}

fn check_ion(game: &Session, unit: UnitId, target: UnitId) {
    if !(290..=320).contains(&game.world().tick()) {
        return;
    }
    for i in 0..5 {
        let w = game.frame(i);
        let shooter = w.unit(unit).unwrap();
        let defender = w.unit(target).unwrap();
        // Four tiles take twelve steps. The projectile enters the target
        // tile on step eleven, two ticks after the first shot's checkpoint.
        let flying = matches!(w.tick(), 286..=296 | 308..=318);
        assert_eq!(w.projectile_trails().count(), usize::from(flying));
        if matches!(w.tick(), 286 | 308) {
            assert_eq!(
                w.projectile_trails().next(),
                Some((
                    Layer::Surface,
                    shooter.pos(),
                    shooter.pos(),
                    ProjectileKind::Ion
                ))
            );
        }
        let (damage, charge, hits) = match w.tick() {
            t @ 286..=296 => (0, 40, 1 + (t - 286) as u16 / 2),
            // The shield absorbs 40 before multiplication. The shooter
            // misses its check at 297, then launches again at 308.
            t @ 297..=316 => (600 - (t - 297) as u16, 0, 6),
            // At equality the defender fires again and resumes recharging.
            317 => (580, 0, 7),
            318 => (579, 1, 7),
            // Stopping the shooter at 310 leaves its shot in flight.
            // The defender fires once more on the impact tick.
            319 => (1024, 0, 8),
            320 => (1023, 0, 8),
            _ => unreachable!(),
        };
        if w.tick() == 295 {
            let at = Pos { x: 5, y: 10 };
            assert_eq!(
                w.projectile_trails().next(),
                Some((Layer::Surface, at, at, ProjectileKind::Ion))
            );
            assert_eq!(shooter.reload_ticks(), 11);
            assert_eq!(shooter.fire_check_ticks(), 1);
            assert_eq!(defender.shield_timer(), 0);
        }
        assert_eq!(defender.hp(), defender.max_hp());
        assert_eq!(defender.electronics(), Some((damage, 580)));
        assert_eq!(defender.electronics_offline(), damage > 580);
        assert_eq!(defender.shield(), Some((charge, 40)));
        assert_eq!(shooter.hp(), shooter.max_hp() - hits);
    }
}

// At this scale the hull cools more slowly than the falling ambient
// temperature, spanning several weather updates and the overnight save.
const DAYLIGHT_LIMIT: u16 = 3450;

fn check_daylight(w: &World, id: UnitId) {
    let (floor, heat, timer) = match w.tick() {
        5 | 5630 => (1450, 1450, 0),
        // Dusk arms the timer at the end of tick 5632. The next drop
        // at 5888 must leave the running countdown alone.
        5635 => (1390, 1450, 7),
        5885 => (1390, 1425, 7),
        5890 => (1340, 1425, 2),
        // Restore at 6335 and 6340. The next point is due at 6342.
        6335 => (1290, 1380, 7),
        6340 => (1290, 1380, 2),
        6345 => (1290, 1379, 7),
        9630 => (1050, 1051, 2),
        9635 | 14845 => (1050, 1050, 0),
        // Morning raises the hull to the new floor without a cooldown.
        14850 => (1080, 1080, 0),
        15420 | 15425 => (1210, 1210, 0),
        _ => return,
    };
    let hull = w.unit(id).unwrap();
    assert_eq!(w.ambient_temperature(DAYLIGHT_LIMIT), floor);
    assert_eq!(hull.temperature(), Some((heat, DAYLIGHT_LIMIT)));
    assert_eq!(hull.cooling, timer);
}

fn play_artillery(overnight: bool) {
    let mut w = if overnight {
        World::new(Land::flat(32, 32).unwrap().with_climate(6), 12)
    } else {
        plain()
    };
    let land = w.land().clone();
    let anchors = std::array::from_fn(|i| Pos {
        x: 16 + (i % 4) as u16,
        y: 16 + (i / 4) as u16,
    });
    let guns = anchors.map(|at| w.outpost(at, false, Footprint::SINGLE).unwrap());
    let base = w
        .outpost(Pos { x: 20, y: 20 }, false, Footprint::SINGLE)
        .unwrap();
    let unit = w.spawn(LC, Pos { x: 2, y: 2 }).unwrap();
    let watch = Pos { x: 10, y: 2 };
    if overnight {
        w.spawn_profile(ED, watch, Combat::STOCK, 100).unwrap();
    } else {
        let plane = w
            .spawn_profile(
                ED,
                Pos { x: 27, y: 1 },
                Combat {
                    travel: Travel::Vehicle { straight: 7 },
                    ..Combat::STOCK
                },
                100,
            )
            .unwrap();
        w.configure_aviation(plane, Some(true), AirWeapon::None)
            .unwrap();
    }
    let duel = (!overnight).then(|| beam_duel(&mut w));
    let thermal = (!overnight).then(|| thermal_duel(&mut w));
    let ion = (!overnight).then(|| ion_duel(&mut w));
    let armed = Combat {
        max_temperature: if overnight { DAYLIGHT_LIMIT } else { 0 },
        weapon: Some(Weapon {
            rounds: 1,
            damage: 500,
            delay: 2,
            range: 32.into(),
            harm: 2,
            effect: crate::world::Effect::Direct,
            burst_hold: None,
            magazine: None,
        }),
        ..w.unit(unit).unwrap().combat
    };
    w.set_initial_profile(unit, armed, 100).unwrap();
    let reveals = [anchors[0], anchors[3], anchors[12], anchors[15]];
    let mut game = Session::start_lc3(w, anchors, reveals)
        .unwrap()
        .with_fog()
        .unwrap();
    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    let mut mid = Vec::new();
    let mut trace = Vec::new();
    let (name, last_gun, checkpoint, finish_base, victory) = if overnight {
        ("daylight", 705, 6335, 15410, 15421)
    } else {
        ("artillery", 95, 295, 300, 496)
    };
    for tick in (0..victory).step_by(5) {
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        if !overnight && tick == 260 {
            let unit = game.world().units().find(|u| u.is_aircraft()).unwrap().id();
            let mut orders = OrderSource::new(MachineId(0), game.next_sequences()[0]).unwrap();
            host.submit(
                orders
                    .issue(Command::Move {
                        unit,
                        to: Pos { x: 3, y: 1 },
                    })
                    .unwrap(),
            )
            .unwrap();
        }
        let mut orders = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
        if let Some((unit, target)) = ion {
            if tick == 285 {
                let mut ed = OrderSource::new(MachineId(0), game.next_sequences()[0]).unwrap();
                host.submit(
                    ed.issue(Command::Attack {
                        unit: target,
                        target: unit,
                    })
                    .unwrap(),
                )
                .unwrap();
                host.submit(orders.issue(Command::Attack { unit, target }).unwrap())
                    .unwrap();
            } else if tick == 310 {
                host.submit(orders.issue(Command::Stop { unit }).unwrap())
                    .unwrap();
            }
        }
        if let Some((unit, target)) = thermal
            && tick == 285
        {
            host.submit(orders.issue(Command::Attack { unit, target }).unwrap())
                .unwrap();
        }
        if let Some((unit, target)) = duel {
            if tick == 290 {
                let mut ed = OrderSource::new(MachineId(0), game.next_sequences()[0]).unwrap();
                host.submit(
                    ed.issue(Command::Attack {
                        unit: target,
                        target: unit,
                    })
                    .unwrap(),
                )
                .unwrap();
            }
            let order = match tick {
                80 => Some(Command::Attack {
                    unit,
                    target: guns[15],
                }),
                85 | 290 => Some(Command::Attack { unit, target }),
                90 | 300 => Some(Command::Stop { unit }),
                _ => None,
            };
            if let Some(order) = order {
                host.submit(orders.issue(order).unwrap()).unwrap();
            }
            if matches!(tick, 80 | 290 | 295) {
                game.capture_frames();
            }
        }
        let target = match tick {
            5..=75 => Some(guns[tick / 5 - 1]),
            t if t == last_gun => Some(guns[15]),
            t if t == finish_base => Some(base),
            _ => None,
        };
        if let Some(target) = target {
            let w = game.world();
            let enemy = w.unit(target).unwrap();
            assert!(!w.visible(LC, enemy.pos()));
            assert!(w.visible_unit(LC, enemy));
            host.submit(orders.issue(Command::Attack { unit, target }).unwrap())
                .unwrap();
        }
        let turn = host.seal().unwrap();
        let ticks = game.advance(turn.clone()).unwrap();
        tape.record(&turn, &ticks).unwrap();
        trace.extend(ticks);
        if let Some((cruiser, gunner)) = duel {
            check_beam(&game, cruiser, guns[15], gunner);
        }
        if let Some((unit, target)) = thermal {
            check_thermal(&game, unit, target);
        }
        if let Some((unit, target)) = ion {
            check_ion(&game, unit, target);
        }
        if overnight {
            check_daylight(game.world(), unit);
        }
        if overnight && [6335, 6340, 15420, 15425].contains(&game.world().tick()) {
            let w = game.world();
            let dark = matches!(w.tick(), 6340 | 15420);
            assert_eq!(w.night(), dark);
            assert_eq!(w.visible(LC, watch), !dark);
            assert!(w.explored(LC, watch));
            assert_eq!(game.finished(), w.tick() == 15425);
            game = Session::restore(land.clone(), &game.save()).unwrap();
        }
        if game.world().tick() == checkpoint {
            let Objective::Lc3(goal) = game.objective() else {
                unreachable!()
            };
            assert_eq!(goal.goals(), [1, 0]);
            assert_eq!(
                game.world().conquest_counts(ED),
                (if overnight { 1 } else { 4 }, 1)
            );
            assert_eq!(game.world().units().any(Unit::in_flight), !overnight);
            mid = game.save();
            game = Session::restore(land.clone(), &mid).unwrap();
            assert_eq!(game.save(), mid);
        }
    }
    let Objective::Lc3(goal) = game.objective() else {
        unreachable!()
    };
    assert_eq!(goal.goals(), [1, 1]);
    assert_eq!(goal.result_tick(), Some(victory as u64));
    let saved = game.save();
    assert_eq!(
        Session::restore(land.clone(), &saved).unwrap().save(),
        saved
    );
    let recording = tape.finish().unwrap();
    let mut replayed = Vec::new();
    let end = replay::play(land, &recording[..], |tick| replayed.push(tick)).unwrap();
    assert_eq!(trace, replayed);
    assert_eq!(end.save(), saved);
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let mut log = Vec::new();
        for tick in trace {
            writeln!(log, "{tick}").unwrap();
        }
        for (suffix, bytes) in [
            (".txt", log),
            (".rec", recording),
            ("-mid.save", mid),
            (".save", saved),
        ] {
            std::fs::File::create_new(std::path::Path::new(&dir).join(format!("{name}{suffix}")))
                .unwrap()
                .write_all(&bytes)
                .unwrap();
        }
    }
}
