use crate::session::Session;
use crate::turns::{Host, MachineId, OrderSource};
use crate::world::*;

const BASE: Player = Player(0);
const ENEMY: Player = Player(1);

fn row(x: u16) -> Pos {
    Pos { x, y: 6 }
}

fn world() -> World {
    World::new(Land::flat(16, 16).unwrap(), 12)
}

fn combat(effect: Effect, delay: u8) -> Combat {
    Combat {
        sight: 8,
        weapon: Some(Weapon {
            damage: 15,
            range: 8.into(),
            effect,
            delay,
            burst_hold: Some(0),
            ..Weapon::test_gun()
        }),
        ..Combat::STOCK
    }
}

fn restored(w: &World) -> World {
    let bytes = w.snapshot();
    let copy = World::restore(w.land().clone(), &bytes).unwrap();
    assert_eq!(copy.snapshot(), bytes);
    copy
}

#[test]
fn belt_tower_interchange_shares_ground_and_air_rounds_across_takeoff() {
    let mut w = world();
    let tower = w
        .spawn_tower(BASE, row(4), combat(Effect::Traced, 20), 100)
        .unwrap();
    let plane = w
        .spawn_profile(
            ENEMY,
            row(6),
            Combat {
                travel: Travel::vehicle(5),
                ..Combat::STOCK
            },
            100,
        )
        .unwrap();
    w.configure_aviation(plane, Some(false), AirWeapon::None)
        .unwrap();
    let initial = w.clone();
    let game = Session::new(w, 2).unwrap();
    let end = crate::interchange::mission_with_orders(game, "belt", 10, |game| {
        let w = game.world();
        let gun = w.unit(tower).unwrap();
        let target = w.unit(plane).unwrap();
        assert!(gun.shared_anti_air());
        assert_eq!(gun.anti_air_reload(), Some(gun.reload_ticks()));
        assert_eq!(target.placed_ammo(), None);
        // The same target is checked at ticks 1, 12 (still reloading) and 23.
        let fired = match w.tick() {
            0 => 0,
            1..=22 => 1,
            _ => 2,
        };
        assert_eq!(gun.placed_ammo(), Some((200 - fired, 200)));
        assert_eq!(target.hp(), 100 - fired * 15);
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        if w.tick() == 5 {
            assert!(!target.airborne());
            let mut pilot = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
            let order = Command::Move {
                unit: plane,
                to: row(10),
            };
            assert!(host.submit(pilot.issue(order).unwrap()).unwrap());
        }
        if matches!(w.tick(), 20 | 25) {
            assert!(target.in_flight());
        }
        host.seal().unwrap()
    });
    let w = end.world();
    assert_eq!(w.tick(), 35);
    assert_eq!(w.unit(tower).unwrap().placed_ammo(), Some((198, 200)));
    assert!(w.matches_skirmish_placements(&initial));
}

#[test]
fn friendly_cover_prevents_spending_until_the_lane_clears() {
    let mut w = world();
    let tower = w
        .spawn_tower(BASE, row(4), combat(Effect::Traced, 20), 100)
        .unwrap();
    let guard = w.spawn_profile(BASE, row(6), Combat::STOCK, 100).unwrap();
    let enemy = w.spawn_profile(ENEMY, row(8), Combat::STOCK, 100).unwrap();
    for _ in 0..24 {
        w.step().unwrap();
        assert!(w.shots().is_empty());
        assert_eq!(w.unit(tower).unwrap().placed_ammo(), Some((200, 200)));
    }
    let mut w = restored(&w);
    w.issue(
        BASE,
        Command::Move {
            unit: guard,
            to: Pos { x: 6, y: 7 },
        },
    )
    .unwrap();
    w.step().unwrap();
    assert_eq!(w.unit(enemy).unwrap().hp(), 85);
    assert_eq!(w.unit(tower).unwrap().placed_ammo(), Some((199, 200)));
}

fn grid(w: &mut World, owner: Player, kind: GridKind, x: u16, combat: Combat) -> UnitId {
    let site = GridSite {
        kind,
        footprint: kind.footprint(64).unwrap(),
        parent: None,
    };
    w.spawn_grid_site(owner, row(x), site, combat, 100).unwrap()
}

#[test]
fn last_ed_round_leaves_only_structures_and_a_draw() {
    let mut w = world();
    let plant = grid(&mut w, BASE, GridKind::EdPlant, 2, Combat::STOCK);
    let gun = grid(
        &mut w,
        BASE,
        GridKind::EdTower,
        5,
        combat(Effect::Traced, 5),
    );
    let target = grid(
        &mut w,
        ENEMY,
        GridKind::UcsRelay,
        8,
        Combat {
            max_hp: 1501,
            ..Combat::STOCK
        },
    );
    assert_eq!(w.unit(plant).unwrap().placed_ammo(), None);
    assert_eq!(w.unit(gun).unwrap().placed_ammo(), Some((100, 100)));
    // A short reload leaves the ten skipped aiming ticks as the limiting factor.
    for _ in 0..99 * 11 {
        w.step().unwrap();
    }
    assert_eq!(w.unit(gun).unwrap().placed_ammo(), Some((1, 100)));
    assert_eq!(w.unit(target).unwrap().hp(), 16);
    assert!(!w.finished());
    let mut copy = restored(&w);
    w.step().unwrap();
    copy.step().unwrap();
    assert_eq!(copy.snapshot(), w.snapshot());
    assert_eq!(w.unit(target).unwrap().hp(), 1);
    assert_eq!(w.unit(gun).unwrap().placed_ammo(), Some((0, 100)));
    assert!(restored(&w).finished());
    assert_eq!(w.winner(), None);
}

#[test]
fn quad_tower_debits_each_barrel_once_when_powered() {
    for powered in [false, true] {
        let mut w = world();
        if powered {
            grid(&mut w, BASE, GridKind::UcsPlant, 2, Combat::STOCK);
        }
        let gun = grid(
            &mut w,
            BASE,
            GridKind::UcsQuad,
            5,
            combat(Effect::Traced, 20),
        );
        let enemy = w
            .spawn_profile(
                ENEMY,
                row(9),
                Combat {
                    weapon: Some(Weapon::test_gun()),
                    ..Combat::STOCK
                },
                100,
            )
            .unwrap();
        assert_eq!(w.powered(gun), powered);
        w.step().unwrap();
        assert_eq!(w.unit(enemy).unwrap().hp(), if powered { 40 } else { 100 });
        let remaining = if powered { 199 } else { 200 };
        assert_eq!(
            restored(&w).unit(gun).unwrap().placed_ammo(),
            Some((remaining, 200))
        );
    }
}

fn twins() -> LcSite {
    LcSite {
        footprint: Footprint::SINGLE,
        kind: 0,
        guns: 2,
        generation: 0,
        demand: 0,
        panels: 0,
        battery_room: 0,
        loading_ticks: 0,
        sale_ticks: 0,
    }
}

#[test]
fn lc_ammo_depends_on_the_installed_round_and_only_applies_to_placements() {
    for (effect, capacity) in [
        (Effect::Traced, 200),
        (Effect::PointRocket(RocketKind::Original), 100),
        (Effect::PointRocket(RocketKind::Updated), 90),
    ] {
        let mut w = world();
        let profile = combat(effect, 18);
        let tower = w
            .spawn_lc_site(BASE, row(4), twins(), profile, 100)
            .unwrap();
        w.spawn_profile(ENEMY, row(7), Combat::STOCK, 100).unwrap();
        w.step().unwrap();
        assert_eq!(
            restored(&w).unit(tower).unwrap().placed_ammo(),
            Some((capacity - 1, capacity))
        );

        let mut campaign = world();
        let defense = campaign.lc_structure(row(4), twins(), profile).unwrap();
        assert_eq!(campaign.unit(defense).unwrap().placed_ammo(), None);
    }
}

fn last_rocket(armed: bool) -> (World, UnitId, UnitId) {
    let mut w = world();
    let rockets = combat(Effect::PointRocket(RocketKind::Updated), 5);
    let tower = w
        .spawn_lc_site(BASE, row(4), twins(), rockets, 100)
        .unwrap();
    let enemy = w
        .spawn_profile(
            ENEMY,
            row(6),
            Combat {
                max_hp: 2701,
                weapon: armed.then(Weapon::test_gun),
                ..Combat::STOCK
            },
            100,
        )
        .unwrap();
    for _ in 0..89 * 11 + 1 {
        w.step().unwrap();
    }
    assert_eq!(w.unit(tower).unwrap().placed_ammo(), Some((0, 90)));
    assert_eq!(w.unit(enemy).unwrap().hp(), 31);
    assert_eq!(w.projectile_trails().count(), 1);
    assert!(!w.finished());
    (restored(&w), tower, enemy)
}

#[test]
fn empty_twin_launchers_wait_for_the_last_impact_before_drawing() {
    let (mut w, _, enemy) = last_rocket(false);
    for _ in 0..12 {
        if w.finished() {
            break;
        }
        w.step().unwrap();
    }
    assert_eq!(w.projectile_trails().count(), 0);
    assert_eq!(w.unit(enemy).unwrap().hp(), 1);
    assert_eq!(w.winner(), None);
    assert!(restored(&w).finished());
}

#[test]
fn dry_guns_stay_silent_while_an_armed_vehicle_keeps_the_match_alive() {
    let (mut w, tower, enemy) = last_rocket(true);
    for _ in 0..25 {
        assert!(!w.finished());
        w.step().unwrap();
        assert_eq!(w.unit(tower).unwrap().placed_ammo(), Some((0, 90)));
    }
    assert_eq!(w.unit(enemy).unwrap().hp(), 1);
    assert_eq!(w.projectile_trails().count(), 0);
    let resumed = restored(&w);
    let gun = resumed.unit(tower).unwrap();
    assert_eq!((gun.reload_ticks(), gun.fire_check_ticks()), (0, 0));
}

#[test]
fn identical_guns_built_during_play_do_not_receive_placement_ammo() {
    let mut w = world();
    let builder = w.spawn(BASE, row(3)).unwrap();
    let enemy = w.spawn(ENEMY, row(7)).unwrap();
    w.set_installed_builders(crate::world::tests::builder_recipe())
        .unwrap();
    w.set_tower(Some(Plan {
        combat: combat(Effect::Traced, 20),
        footprint: Footprint::SINGLE,
        price: 200,
        ticks: 2,
        demand: 0,
    }))
    .unwrap();
    w.issue(
        BASE,
        Command::Construct {
            unit: builder,
            building: Building::Tower,
            at: row(4),
        },
    )
    .unwrap();
    for _ in 0..3 {
        w.step().unwrap();
    }
    assert_eq!(w.unit(enemy).unwrap().hp(), 85);
    assert_eq!(restored(&w).unit_at(row(4)).unwrap().placed_ammo(), None);
}

// The second of three hosts spends the last round at tick 2179. A
// one-HP survivor makes an accidental refill visible after the handoff.
#[test]
fn belt_live_checkpoint() {
    let mut w = World::new(Land::arena(), 12);
    let site = |kind: GridKind| GridSite {
        footprint: kind.footprint(64).unwrap(),
        kind,
        parent: None,
    };
    w.spawn_grid_site(
        BASE,
        Pos { x: 2, y: 2 },
        site(GridKind::EdPlant),
        Combat::STOCK,
        100,
    )
    .unwrap();
    let gun = w
        .spawn_grid_site(
            BASE,
            Pos { x: 2, y: 3 },
            site(GridKind::EdTower),
            combat(Effect::Traced, 20),
            100,
        )
        .unwrap();
    let target = w
        .spawn_grid_site(
            ENEMY,
            Pos { x: 4, y: 3 },
            site(GridKind::UcsRelay),
            Combat {
                max_hp: 1501,
                ..Combat::STOCK
            },
            100,
        )
        .unwrap();
    // A second duel keeps the game active without giving the automatic
    // peers a factory queue or vehicle orders absent from the reference.
    for (slot, x) in [(2, 27), (3, 29)] {
        w.spawn_tower(
            Player(slot),
            Pos { x, y: 12 },
            Combat {
                max_hp: 3000,
                ..combat(Effect::Traced, 20)
            },
            100,
        )
        .unwrap();
    }
    let mut game = Session::new(w, 4).unwrap().with_fog().unwrap();
    let mut host = Host::new(4).unwrap();
    for (tick, left) in [(2120, 3), (2160, 1), (2200, 0), (2430, 0)] {
        while game.world().tick() < tick {
            game.advance(host.seal().unwrap()).unwrap();
        }
        let w = game.world();
        assert_eq!(w.unit(gun).unwrap().placed_ammo(), Some((left, 100)));
        assert_eq!(w.unit(target).unwrap().hp(), 1 + left * 15);
        let bytes = game.save();
        game = Session::restore(Land::arena(), &bytes).unwrap();
        assert_eq!(game.save(), bytes);
        if let Some(dir) = std::env::var_os("MOON_BELT_OUTPUT") {
            std::fs::write(
                std::path::PathBuf::from(dir).join(format!("belt-{tick}.save")),
                bytes,
            )
            .unwrap();
        }
    }
}

fn linked_duel() -> (World, UnitId, UnitId) {
    let mut w = world();
    let id = w
        .spawn_profile(BASE, row(3), super::linked_fixture(), 100)
        .unwrap();
    w.configure_aviation(id, None, AirWeapon::Shared).unwrap();
    w.set_linked_guns(id, 4).unwrap();
    w.set_placed_belt(id, 110).unwrap();
    let target = w
        .spawn_profile(
            ENEMY,
            row(8),
            Combat {
                max_hp: 12000,
                weapon: None,
                ..Combat::STOCK
            },
            100,
        )
        .unwrap();
    (w, id, target)
}

#[test]
fn linked_tower_interchange_two_rockets_per_mount() {
    let (w, unit, target) = linked_duel();
    let game = Session::new(w, 2).unwrap();
    let end = crate::interchange::mission_with_orders(game, "linkedbelt", 25, |game| {
        let w = game.world();
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        if w.tick() == 0 {
            let mut source = OrderSource::new(MachineId(BASE.0), game.next_sequences()[0]).unwrap();
            assert!(
                host.submit(source.issue(Command::Attack { unit, target }).unwrap())
                    .unwrap()
            );
        }
        if w.tick() == 5 {
            let u = &w.units[&unit];
            assert_eq!(u.placed_ammo(), Some((108, 110)));
            assert_eq!(u.placed_ammo_cost(), Some(2));
            assert!(!u.can_receive_ammo(7));
            assert!(u.can_receive_ammo(8));
            assert_eq!(w.primary_shots(u), Some(1));
            let mut bad = w.clone();
            bad.units.get_mut(&unit).unwrap().kills = 1;
            assert!(matches!(
                World::restore(w.land().clone(), &bad.snapshot()),
                Err(Error::InvalidSnapshot)
            ));
        }
        // The launcher checks at ticks 1, 12 and 23. At five tiles
        // the second salvo leaves before the first reaches the target.
        if w.tick() == 25 {
            assert_eq!(w.projectile_trails().count(), 2);
            assert!(w.projectile_segments().all(|shot| shot.rockets == 8));
            assert_eq!(restored(w).units[&unit].placed_ammo(), Some((106, 110)));
        }
        host.seal().unwrap()
    });
    let w = end.world();
    assert_eq!(w.units[&unit].placed_ammo(), Some((104, 110)));
    assert_eq!(w.units[&target].hp(), 12000 - 4 * 40);
}

#[test]
fn the_last_linked_volley_can_land_after_the_belt_is_empty() {
    let (mut w, unit, target) = linked_duel();
    w.issue(BASE, Command::Attack { unit, target }).unwrap();
    while w.tick() < 1300 && !w.units[&unit].belt_empty() {
        w.step().unwrap();
    }
    assert_eq!(w.units[&unit].placed_ammo(), Some((0, 110)));
    assert_eq!(w.primary_shots(&w.units[&unit]), Some(55));
    assert!(w.projectile_trails().count() >= 1);
    assert!(!w.finished());
    let mut copy = restored(&w);
    for _ in 0..40 {
        if copy.finished() {
            break;
        }
        copy.step().unwrap();
    }
    assert_eq!(copy.projectile_trails().count(), 0);
    assert_eq!(copy.units[&target].hp(), 12000 - 55 * 4 * 40);
    assert_eq!(copy.winner(), None);
    assert!(restored(&copy).finished());
}

// It cannot fire, so a target in range is no reason to stand still.
#[test]
fn an_empty_vehicle_keeps_travelling_past_a_target_in_range() {
    let (mut w, unit, target) = linked_duel();
    w.issue(BASE, Command::Attack { unit, target }).unwrap();
    while w.tick() < 1300 && !w.units[&unit].belt_empty() {
        w.step().unwrap();
    }
    assert!(w.units[&unit].belt_empty());
    for order in [
        Command::AttackMove { unit, to: row(5) },
        Command::Patrol { unit, to: row(5) },
    ] {
        let mut w = w.clone();
        w.issue(BASE, order).unwrap();
        for _ in 0..40 {
            w.step().unwrap();
        }
        assert_ne!(w.units[&unit].pos(), row(3), "{order:?}");
        assert!(w.units.contains_key(&target));
    }
}

// Hand authority to a second peer just before the last linked launch,
// then to a third with an empty magazine and the volley still flying.
#[test]
fn linked_live_checkpoint() {
    let mut w = World::new(Land::arena(), 12);
    let unit = w
        .spawn_profile(BASE, Pos { x: 2, y: 3 }, super::linked_fixture(), 100)
        .unwrap();
    w.configure_aviation(unit, None, AirWeapon::Shared).unwrap();
    w.set_linked_guns(unit, 4).unwrap();
    w.set_placed_belt(unit, 110).unwrap();
    let kind = GridKind::UcsRelay;
    let target = w
        .spawn_grid_site(
            ENEMY,
            Pos { x: 6, y: 3 },
            GridSite {
                footprint: kind.footprint(64).unwrap(),
                kind,
                parent: None,
            },
            Combat {
                max_hp: 8801,
                ..Combat::STOCK
            },
            100,
        )
        .unwrap();
    for (slot, x) in [(2, 27), (3, 29)] {
        w.spawn_tower(
            Player(slot),
            Pos { x, y: 12 },
            Combat {
                max_hp: 3000,
                ..combat(Effect::Traced, 20)
            },
            100,
        )
        .unwrap();
    }
    let mut game = Session::new(w, 4).unwrap().with_fog().unwrap();
    let mut host = Host::new(4).unwrap();
    let mut source = OrderSource::new(MachineId(BASE.0), game.next_sequences()[0]).unwrap();
    assert!(
        host.submit(source.issue(Command::Attack { unit, target }).unwrap())
            .unwrap()
    );
    for (tick, left, health, paths) in [
        (1160, 4, 481, 1),
        (1180, 2, 321, 1),
        (1195, 0, 161, 1),
        (1220, 0, 1, 0),
    ] {
        while game.world().tick() < tick {
            game.advance(host.seal().unwrap()).unwrap();
        }
        let w = game.world();
        assert_eq!(
            w.units[&unit].placed_ammo(),
            Some((left, 110)),
            "tick {tick}"
        );
        assert_eq!(w.units[&target].hp(), health, "tick {tick}");
        assert_eq!(w.projectile_trails().count(), paths, "tick {tick}");
        let save = game.save();
        game = Session::restore(Land::arena(), &save).unwrap();
        assert_eq!(game.save(), save);
        if let Some(dir) = std::env::var_os("MOON_LINKED_OUTPUT") {
            std::fs::write(
                std::path::PathBuf::from(dir).join(format!("linked-{tick}.save")),
                save,
            )
            .unwrap();
        }
    }
}
