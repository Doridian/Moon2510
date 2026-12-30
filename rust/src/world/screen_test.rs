//! Traced volleys and beam pulses can hit cover without changing an explicit order.
use super::*;

const RED: Player = Player(0);
const BLUE: Player = Player(1);
const FROM: Pos = Pos { x: 2, y: 6 };
const AIM: Pos = Pos { x: 10, y: 6 };
const COVER: Pos = Pos { x: 5, y: 6 };
const ASIDE: Pos = Pos { x: 5, y: 7 };
const ELECTRIC: Effect = Effect::Beam(Beam::Electric);
const THERMAL: Effect = Effect::Beam(Beam::Thermal);

fn duel() -> (World, UnitId, UnitId) {
    duel_with(Effect::Traced)
}

fn duel_with(effect: Effect) -> (World, UnitId, UnitId) {
    on_land(effect, Land::flat(16, 16).unwrap())
}

fn on_land(effect: Effect, land: Land) -> (World, UnitId, UnitId) {
    let mut w = World::new(land, 12);
    let mut gun = Weapon::test_gun();
    if let Effect::Beam(beam) = effect {
        let hold = match beam {
            Beam::Electric => 9,
            Beam::Thermal => 21,
        };
        gun.burst_hold = Some(hold);
        gun.delay = 12 + hold;
        gun.harm = 5;
        gun.damage = 50;
    } else {
        gun.burst_hold = Some(0);
    }
    let gun = Combat {
        weapon: Some(Weapon {
            effect,
            range: 9.into(),
            magazine: Some(Magazine {
                capacity: 4,
                cost: 1,
                period: 40,
            }),
            ..gun
        }),
        ..Combat::STOCK
    };
    let unit = w.spawn_profile(RED, FROM, gun, 100).unwrap();
    let target = w.spawn(BLUE, AIM).unwrap();
    (w, unit, target)
}

#[test]
fn friendly_cover_holds_fire_without_spending_ammo_or_starting_reload() {
    for (owner, effect, hp) in [
        (RED, Effect::Traced, 75),
        (Player(2), Effect::Traced, 75),
        (RED, ELECTRIC, 75),
        (RED, THERMAL, 90),
    ] {
        let (mut w, unit, target) = duel_with(effect);
        let guard = w.spawn(owner, COVER).unwrap();
        if owner != RED {
            w.set_teams(&[0, 1, 0]).unwrap();
            assert_eq!(w.friendly_cover(owner, unit, target), None);
        }
        // Pending orders can show the warning before the turn commits.
        assert_eq!(w.friendly_cover(RED, unit, target), Some(COVER));
        assert_eq!(w.friendly_cover(BLUE, unit, target), None);
        let order = Command::Attack { unit, target };
        w.issue(RED, order).unwrap();
        assert_eq!(w.friendly_cover(RED, unit, target), Some(COVER));
        w.step().unwrap();
        assert!(w.shots().is_empty());
        assert_eq!(w.unit(guard).unwrap().hp(), 100);
        assert_eq!(w.unit(target).unwrap().hp(), 100);
        let shooter = w.unit(unit).unwrap();
        assert_eq!(shooter.command(), Some(order));
        assert_eq!(shooter.ammo(), Some((4, 4)));
        assert_eq!((shooter.ammo_timer(), shooter.reload_ticks()), (0, 0));
        assert_eq!(shooter.fire_check_ticks(), 10);
        assert!(!shooter.sustaining_beam());

        // Clearing the line after restore leaves the original check due
        // at tick 12. The gunner needs no new attack order.
        let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        w.issue(
            owner,
            Command::Move {
                unit: guard,
                to: ASIDE,
            },
        )
        .unwrap();
        for _ in 0..10 {
            w.step().unwrap();
            assert!(w.shots().is_empty());
            assert_eq!(w.friendly_cover(RED, unit, target), None);
        }
        w.step().unwrap();
        assert_eq!(w.shots(), &[(FROM, AIM)]);
        assert_eq!(w.unit(target).unwrap().hp(), hp);
        assert_eq!(w.unit(unit).unwrap().ammo(), Some((3, 4)));
    }
}

#[test]
fn resumed_beam_pulses_trace_the_current_line_of_fire() {
    for (effect, hp) in [(ELECTRIC, 75), (THERMAL, 90)] {
        for owner in [RED, BLUE] {
            let (mut w, unit, target) = duel_with(effect);
            let guard = w.spawn(owner, ASIDE).unwrap();
            let order = Command::Attack { unit, target };
            w.issue(RED, order).unwrap();
            w.step().unwrap();
            assert_eq!(w.shots(), &[(FROM, AIM)]);
            assert_eq!(w.unit(target).unwrap().hp(), hp);
            assert!(w.unit(unit).unwrap().sustaining_beam());

            w.issue(
                owner,
                Command::Move {
                    unit: guard,
                    to: COVER,
                },
            )
            .unwrap();
            for _ in 0..4 {
                w.step().unwrap();
                assert!(w.shots().is_empty());
            }
            assert_eq!(w.unit(guard).unwrap().pos(), COVER);
            let mut resumed = World::restore(w.land().clone(), &w.snapshot()).unwrap();
            w.step().unwrap();
            resumed.step().unwrap();
            assert_eq!(resumed.snapshot(), w.snapshot());
            assert_eq!(resumed.shots(), w.shots());
            if owner == RED {
                assert!(w.shots().is_empty());
                assert_eq!(w.unit(guard).unwrap().hp(), 100);
            } else {
                assert_eq!(w.shots(), &[(FROM, COVER)]);
                assert_eq!(w.unit(guard).unwrap().hp(), hp);
            }
            assert_eq!(w.unit(target).unwrap().hp(), hp);
            let shooter = w.unit(unit).unwrap();
            assert_eq!(shooter.ammo(), Some((3, 4)));
            assert_eq!(shooter.command(), Some(order));

            // Clearing the line lets the next thermal pulse reach the
            // original target without another launch.
            if effect == THERMAL {
                resumed
                    .issue(
                        owner,
                        Command::Move {
                            unit: guard,
                            to: ASIDE,
                        },
                    )
                    .unwrap();
                for _ in 0..5 {
                    resumed.step().unwrap();
                }
                assert_eq!(resumed.shots(), &[(FROM, AIM)]);
                assert_eq!(resumed.unit(target).unwrap().hp(), 80);
                assert_eq!(resumed.unit(unit).unwrap().ammo(), Some((3, 4)));
            }
        }
    }
}

#[test]
fn guards_skip_newly_screened_targets_even_during_a_firing_check() {
    let exposed = Pos { x: 2, y: 15 };
    for effect in [Effect::Traced, ELECTRIC, THERMAL] {
        for blocked in [true, false] {
            let (mut w, unit, target) = duel_with(effect);
            let guard = w.spawn(RED, if blocked { COVER } else { ASIDE }).unwrap();
            let other = w.spawn(BLUE, exposed).unwrap();
            let order = Command::AttackMove { unit, to: FROM };
            w.issue(RED, order).unwrap();
            w.step().unwrap();
            if blocked {
                assert_eq!(w.shots(), &[(FROM, exposed)]);
            } else {
                assert_eq!(w.shots(), &[(FROM, AIM)]);
                assert_eq!(w.unit(unit).unwrap().check.unwrap().target, target);
                w.issue(
                    RED,
                    Command::Move {
                        unit: guard,
                        to: COVER,
                    },
                )
                .unwrap();
                w.step().unwrap();
                assert!(w.shots().is_empty());
            }
            let shooter = w.unit(unit).unwrap();
            assert_eq!(shooter.check.unwrap().target, other);
            assert_eq!(shooter.command(), Some(order));
            assert_eq!(shooter.ammo(), Some((3, 4)));
        }
    }
}

#[test]
fn attack_move_and_patrol_continue_past_a_screened_enemy() {
    let to = Pos { x: 2, y: 12 };
    for effect in [Effect::Traced, ELECTRIC, THERMAL] {
        let (mut base, unit, _) = duel_with(effect);
        base.spawn(RED, COVER).unwrap();
        for order in [
            Command::AttackMove { unit, to },
            Command::Patrol { unit, to },
        ] {
            let mut w = base.clone();
            w.issue(RED, order).unwrap();
            w.step().unwrap();
            assert_eq!(w.unit(unit).unwrap().pos(), Pos { x: 2, y: 7 });
            assert_eq!(w.unit(unit).unwrap().command(), Some(order));
        }
    }
}

#[test]
fn cover_warning_never_probes_a_gap_in_live_sight() {
    let watch = Pos { x: 3, y: 5 };
    let reveal = Pos { x: 4, y: 5 };
    let guard = Pos { x: 8, y: 6 };
    for enemy in [false, true] {
        let (mut w, unit, target) = duel();
        // Zero sight reveals just the occupied 4x4 vision cell. Both ends
        // of the line are visible, with one unknown cell between them.
        let mut gun = w.unit(unit).unwrap().combat;
        gun.sight = 0;
        w.set_initial_profile(unit, gun, 100).unwrap();
        let short = Combat {
            sight: 0,
            ..Combat::STOCK
        };
        w.spawn_profile(RED, guard, short, 100).unwrap();
        let scout = w.spawn_profile(RED, watch, short, 100).unwrap();
        if enemy {
            w.spawn(BLUE, COVER).unwrap();
        }
        w.enable_fog().unwrap();
        assert!(w.visible(RED, AIM) && w.visible(RED, guard));
        assert!(!w.explored(RED, COVER));
        assert_eq!(w.friendly_cover(RED, unit, target), None);

        assert_eq!(w.advance_target(w.unit(unit).unwrap()), Some(target));

        // The spotter opens the line from the next row, then leaves it.
        // A nearer hostile intercepts before the friendly could block.
        for to in [reveal, watch] {
            w.issue(RED, Command::Move { unit: scout, to }).unwrap();
            w.step().unwrap();
            assert!(w.explored(RED, COVER));
            assert_eq!(w.visible(RED, COVER), to == reveal);
            assert_eq!(
                w.friendly_cover(RED, unit, target),
                (to == reveal && !enemy).then_some(guard)
            );
            let selected = w.advance_target(w.unit(unit).unwrap());
            if to == watch {
                assert_eq!(selected, Some(target));
            } else if enemy {
                assert_eq!(selected, Some(w.unit_at(COVER).unwrap().id()));
            } else {
                assert_eq!(selected, None);
            }
        }
    }
}

#[test]
fn cover_warning_requires_sight_of_the_whole_target() {
    let (mut w, unit, _) = duel();
    let guard = Pos { x: 3, y: 6 };
    w.spawn(RED, guard).unwrap();
    let target = w
        .hostile_outpost(
            BLUE,
            Pos { x: 11, y: 7 },
            false,
            Footprint::decode(0xc800).unwrap(),
        )
        .unwrap();
    assert_eq!(w.friendly_cover(RED, unit, target), Some(guard));
    w.enable_fog().unwrap();
    assert!(w.visible(RED, Pos { x: 11, y: 7 }));
    assert!(!w.visible(RED, Pos { x: 12, y: 7 }));
    assert_eq!(w.friendly_cover(RED, unit, target), None);
}

#[test]
fn ordinary_direct_fire_has_no_cover_warning() {
    let (mut w, unit, target) = duel();
    let mut gun = w.unit(unit).unwrap().combat;
    gun.weapon.as_mut().unwrap().effect = Effect::Direct;
    w.set_initial_profile(unit, gun, 100).unwrap();
    w.spawn(RED, COVER).unwrap();
    assert_eq!(w.friendly_cover(RED, unit, target), None);
    w.issue(RED, Command::Attack { unit, target }).unwrap();
    w.step().unwrap();
    assert_eq!(w.shots(), &[(FROM, AIM)]);
}

#[test]
fn nearest_enemy_intercepts_even_when_spawned_last() {
    let (mut w, unit, target) = duel();
    let far = w.spawn(BLUE, Pos { x: 8, y: 6 }).unwrap();
    let near = w.spawn(BLUE, COVER).unwrap();
    let order = Command::Attack { unit, target };
    w.issue(RED, order).unwrap();
    w.step().unwrap();
    assert_eq!(w.shots(), &[(FROM, COVER)]);
    assert_eq!(w.unit(near).unwrap().hp(), 75);
    assert!(w.visual_shots_with_targets(Layer::Surface).eq([(
        unit,
        Some(near),
        FROM,
        COVER,
        None
    )]));
    for id in [far, target] {
        assert_eq!(w.unit(id).unwrap().hp(), 100);
    }
    let shooter = w.unit(unit).unwrap();
    assert_eq!(shooter.ammo(), Some((3, 4)));
    assert_eq!((shooter.ammo_timer(), shooter.reload_ticks()), (40, 5));
    assert_eq!(shooter.command(), Some(order));
    // The firing check and the saved order must still agree on the target.
    let restored = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    assert_eq!(restored.unit(unit).unwrap().command(), Some(order));
    assert_eq!(restored.snapshot(), w.snapshot());
    assert_eq!(
        restored.visual_shots_with_targets(Layer::Surface).next(),
        None
    );
}

#[test]
fn volley_hits_the_intersected_outpost_cell_off_the_anchor_row() {
    let (mut w, unit, target) = duel();
    let post = w
        .hostile_outpost(
            BLUE,
            Pos { x: 5, y: 5 },
            false,
            Footprint::decode(0xc800).unwrap(),
        )
        .unwrap();
    w.issue(RED, Command::Attack { unit, target }).unwrap();
    w.step().unwrap();
    assert_eq!(w.shots(), &[(FROM, COVER)]);
    assert_eq!(w.unit(post).unwrap().hp(), 175);
    assert_eq!(w.unit(target).unwrap().hp(), 100);
}

#[test]
fn traced_fire_interchange() {
    use crate::{
        interchange::mission_with_orders,
        session::Session,
        turns::{Host, MachineId, OrderSource},
    };
    let (mut w, unit, target) = duel();
    let ally = w.spawn(Player(2), COVER).unwrap();
    let guard = w.spawn(BLUE, Pos { x: 7, y: 6 }).unwrap();
    let game = Session::new(w, 3).unwrap().with_teams(&[0, 1, 0]).unwrap();
    let game = mission_with_orders(game, "screen", 5, |g| {
        let mut host = Host::resume(g.next_turn(), g.next_sequences()).unwrap();
        let mut submit = |slot: u8, order| {
            let mut source =
                OrderSource::new(MachineId(slot), g.next_sequences()[usize::from(slot)]).unwrap();
            assert!(host.submit(source.issue(order).unwrap()).unwrap());
        };
        match g.world().tick() {
            0 => submit(0, Command::Attack { unit, target }),
            5 => {
                assert_eq!(g.world().unit(unit).unwrap().ammo(), Some((4, 4)));
                submit(
                    2,
                    Command::Move {
                        unit: ally,
                        to: Pos { x: 5, y: 7 },
                    },
                );
            }
            15 => {
                assert_eq!(g.world().unit(guard).unwrap().hp(), 75);
                submit(
                    1,
                    Command::Move {
                        unit: guard,
                        to: Pos { x: 7, y: 5 },
                    },
                );
            }
            _ => {}
        }
        host.seal().unwrap()
    });
    assert_eq!(game.world().unit(target).unwrap().hp(), 75);
    assert_eq!(game.world().unit(guard).unwrap().hp(), 75);
    assert_eq!(game.world().unit(ally).unwrap().hp(), 100);
}

const RIDGE: Pos = Pos { x: 8, y: 6 };

fn ridge_duel(effect: Effect) -> (World, UnitId, UnitId) {
    on_land(effect, crate::interchange::cliffs::level(180, 3))
}

#[test]
fn ridge_holds_fire_without_starting_a_beam_or_consuming_a_round() {
    for effect in [Effect::Traced, THERMAL, ELECTRIC] {
        let (mut w, unit, target) = ridge_duel(effect);
        assert_eq!(w.friendly_cover(RED, unit, target), None);
        assert_eq!(
            w.fire_obstruction(RED, unit, target),
            Some(FireObstruction::Terrain(RIDGE))
        );
        assert_eq!(w.fire_obstruction(BLUE, unit, target), None);
        assert_eq!(w.advance_target(w.unit(unit).unwrap()), None);
        w.issue(RED, Command::Attack { unit, target }).unwrap();
        for _ in 0..12 {
            w.step().unwrap();
            assert!(w.shots().is_empty());
            let actor = w.unit(unit).unwrap();
            assert_eq!(actor.reload_ticks(), 0);
            assert_eq!(actor.ammo(), Some((4, 4)));
            assert!(!actor.sustaining_beam());
            assert_eq!(w.unit(target).unwrap().hp(), 100);
            w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        }
    }
}

#[test]
fn the_first_obstruction_decides_even_with_units_on_both_sides_of_the_ridge() {
    for (owner, warning, hp) in [
        (RED, Some(FireObstruction::Friendly(COVER)), 100),
        (BLUE, None, 75),
    ] {
        let (mut w, unit, target) = ridge_duel(Effect::Traced);
        let behind = w.spawn(BLUE, Pos { x: 9, y: 6 }).unwrap();
        assert_eq!(
            w.fire_obstruction(RED, unit, target),
            Some(FireObstruction::Terrain(RIDGE))
        );
        let first = w.spawn(owner, COVER).unwrap();
        assert_eq!(w.fire_obstruction(RED, unit, target), warning);
        w.issue(RED, Command::Attack { unit, target }).unwrap();
        w.step().unwrap();
        assert_eq!(w.unit(first).unwrap().hp(), hp);
        assert_eq!(w.unit(behind).unwrap().hp(), 100);
        assert_eq!(w.unit(target).unwrap().hp(), 100);
    }
}

#[test]
fn unknown_ridge_is_silent_even_when_both_ends_are_visible() {
    for rise in [0, 180] {
        let (mut w, unit, target) =
            on_land(Effect::Traced, crate::interchange::cliffs::level(rise, 3));
        let mut gun = w.unit(unit).unwrap().combat;
        gun.sight = 0;
        w.set_initial_profile(unit, gun, 100).unwrap();
        w.spawn_profile(
            RED,
            Pos { x: 10, y: 5 },
            Combat {
                sight: 0,
                ..Combat::STOCK
            },
            100,
        )
        .unwrap();
        w.enable_fog().unwrap();
        assert!(w.visible(RED, AIM));
        assert!(!w.visible(RED, COVER));
        assert_eq!(w.fire_obstruction(RED, unit, target), None);
        assert_eq!(w.advance_target(w.unit(unit).unwrap()), Some(target));
        w.issue(RED, Command::Attack { unit, target }).unwrap();
        w.step().unwrap();
        assert_eq!(
            w.unit(target).unwrap().hp(),
            if rise == 0 { 75 } else { 100 }
        );
    }
}

#[test]
fn traced_fire_interchange_ridge() {
    use crate::{
        interchange::mission_with_orders,
        session::Session,
        turns::{Host, MachineId, OrderSource},
    };
    let (w, unit, target) = ridge_duel(Effect::Traced);
    let game = Session::new(w, 2).unwrap();
    let game = mission_with_orders(game, "ridgefire", 5, |g| {
        let mut host = Host::resume(g.next_turn(), g.next_sequences()).unwrap();
        let order = match g.world().tick() {
            0 => Some((0, Command::Attack { unit, target })),
            5 => {
                assert_eq!(g.world().unit(unit).unwrap().ammo(), Some((4, 4)));
                assert_eq!(g.world().unit(target).unwrap().hp(), 100);
                Some((
                    1,
                    Command::Move {
                        unit: target,
                        to: Pos { x: 10, y: 4 },
                    },
                ))
            }
            10 => {
                assert_eq!(g.world().fire_obstruction(RED, unit, target), None);
                assert_eq!(g.world().unit(target).unwrap().hp(), 100);
                None
            }
            15 => {
                assert_eq!(g.world().unit(target).unwrap().hp(), 75);
                None
            }
            _ => None,
        };
        if let Some((slot, cmd)) = order {
            let mut source =
                OrderSource::new(MachineId(slot), g.next_sequences()[usize::from(slot)]).unwrap();
            assert!(host.submit(source.issue(cmd).unwrap()).unwrap());
        }
        host.seal().unwrap()
    });
    assert_eq!(game.world().unit(target).unwrap().hp(), 50);
}
