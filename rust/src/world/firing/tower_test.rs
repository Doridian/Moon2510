use crate::world::{tests::builder_recipe, *};

const RED: Player = Player(0);
const BLUE: Player = Player(1);
const ALLY: Player = Player(2);

fn row(x: u16) -> Pos {
    Pos { x, y: 6 }
}

fn opening(land: Land, enemy_x: u16, ally: bool) -> (World, UnitId, UnitId) {
    let mut w = World::new(land, 12);
    let unit = w.spawn(RED, row(5)).unwrap();
    let enemy = w.spawn(BLUE, row(enemy_x)).unwrap();
    if ally {
        w.spawn(ALLY, row(7)).unwrap();
    }
    w.set_installed_builders(builder_recipe()).unwrap();
    if ally {
        w.set_teams(&[0, 1, 0]).unwrap();
    }
    let weapon = Weapon {
        effect: Effect::Traced,
        burst_hold: Some(0),
        range: 4.into(),
        ..Weapon::test_gun()
    };
    w.set_tower(Some(Plan {
        combat: Combat {
            weapon: Some(weapon),
            ..Combat::STOCK
        },
        footprint: Footprint::SINGLE,
        price: 100,
        ticks: 2,
        demand: 0,
    }))
    .unwrap();
    w.issue(
        RED,
        Command::Construct {
            unit,
            building: Building::Tower,
            at: row(6),
        },
    )
    .unwrap();
    (w, unit, enemy)
}

fn restored(w: &World) -> World {
    let bytes = w.snapshot();
    let copy = World::restore(w.land().clone(), &bytes).unwrap();
    assert_eq!(copy.snapshot(), bytes);
    copy
}

fn duel(ally: bool) -> (World, UnitId, UnitId) {
    let (mut w, _, enemy) = opening(Land::flat(16, 16).unwrap(), 10, ally);
    w.step().unwrap();
    w.step().unwrap();
    let tower = w.unit_at(row(6)).unwrap().id();
    assert!(w.shots().is_empty());
    assert!(w.powered(tower));
    (w, tower, enemy)
}

#[test]
fn power_and_sale_clear_aim_without_resetting_the_shared_reload() {
    for sale in [false, true] {
        let (mut w, unit, enemy) = duel(false);
        let off = |disabled| {
            if sale {
                Command::Sell {
                    unit,
                    enabled: disabled,
                }
            } else {
                Command::Power {
                    unit,
                    enabled: !disabled,
                }
            }
        };
        w.step().unwrap();
        let gun = w.unit(unit).unwrap();
        assert_eq!((gun.fire_check_ticks(), gun.reload_ticks()), (10, 5));
        assert!(gun.shared_anti_air());
        assert_eq!(gun.anti_air_reload(), Some(5));
        assert_eq!(w.unit(enemy).unwrap().hp(), 75);

        w.issue(RED, off(true)).unwrap();
        assert_eq!(w.unit(unit).unwrap().fire_check_ticks(), 0);
        let mut w = restored(&w);
        w.step().unwrap();
        assert_eq!(w.unit(unit).unwrap().reload_ticks(), 4);
        w.issue(RED, off(false)).unwrap();
        w.step().unwrap();
        let gun = w.unit(unit).unwrap();
        assert_eq!((gun.fire_check_ticks(), gun.reload_ticks()), (10, 3));
        assert!(w.shots().is_empty());
        w.issue(RED, off(true)).unwrap();
        for _ in 0..12 {
            w.step().unwrap();
            assert!(w.shots().is_empty());
        }
        w.issue(RED, off(false)).unwrap();
        let mut copy = restored(&w);
        w.step().unwrap();
        copy.step().unwrap();
        assert_eq!(w.snapshot(), copy.snapshot());
        assert_eq!(w.unit(enemy).unwrap().hp(), 50);
    }
}

#[test]
fn restore_rejects_impossible_first_shots_and_suspended_checks() {
    let (mut w, tower, _) = duel(false);
    let reject = |world: &World, edit: fn(&mut Unit)| {
        let mut bad = world.clone();
        edit(bad.units.get_mut(&tower).unwrap());
        assert!(World::restore(bad.land().clone(), &bad.snapshot()).is_err());
    };
    reject(&w, |gun| gun.tower_reload = 5);
    w.step().unwrap();
    restored(&w);
    reject(&w, |gun| gun.tower_reload = 6);
    reject(&w, |gun| gun.tower_reload = 4);
    reject(&w, |gun| gun.tower_reload = 0);
    reject(&w, |gun| gun.check.as_mut().unwrap().skip = 9);
    reject(&w, |gun| gun.power_off = true);
    reject(&w, |gun| gun.sell_ticks = sell::SALE_TICKS);
    reject(&w, |gun| gun.air.weapon = AirWeapon::None);
}

#[test]
fn ally_screens_ground_fire_and_departing_targets_do_not_leave_a_check() {
    let (mut w, tower, enemy) = duel(true);
    w.step().unwrap();
    assert!(w.shots().is_empty());
    assert_eq!(w.unit(tower).unwrap().fire_check_ticks(), 0);
    let unit = w.unit_at(row(7)).unwrap().id();
    w.issue(
        ALLY,
        Command::Move {
            unit,
            to: Pos { x: 7, y: 7 },
        },
    )
    .unwrap();
    w.step().unwrap();
    assert_eq!(w.unit(enemy).unwrap().hp(), 75);
    let mut w = restored(&w);
    w.issue(
        BLUE,
        Command::Move {
            unit: enemy,
            to: row(11),
        },
    )
    .unwrap();
    w.step().unwrap();
    let copy = restored(&w);
    let gun = copy.unit(tower).unwrap();
    assert_eq!((gun.fire_check_ticks(), gun.reload_ticks()), (0, 4));
}

#[test]
fn shared_mount_can_fire_over_an_ally_at_an_aircraft() {
    let (mut w, tower, enemy) = duel(true);
    // Installed builders cannot yet produce aircraft. Exercise the combat
    // pass with a cruising contact above the screened ground target.
    let aircraft = w.place_vehicle(BLUE, row(9), false).unwrap();
    w.units.get_mut(&aircraft).unwrap().flight = Some(Flight::cruising());
    w.fire();
    assert_eq!(w.unit(aircraft).unwrap().hp(), 75);
    assert_eq!(w.unit(enemy).unwrap().hp(), 100);
    let gun = w.unit(tower).unwrap();
    assert_eq!(gun.reload_ticks(), 5);
    assert_eq!(gun.anti_air_reload(), Some(5));
}

#[test]
fn tower_survives_builder_loss_and_can_finish_the_match() {
    let (mut w, builder, enemy) = opening(Land::flat(16, 16).unwrap(), 10, false);
    w.step().unwrap();
    w.step().unwrap();
    w.units.remove(&builder);
    let mut w = restored(&w);
    for _ in 0..34 {
        assert!(!w.finished());
        w.step().unwrap();
    }
    assert!(w.unit(enemy).is_none());
    assert_eq!(restored(&w).winner(), Some(RED));
}

#[test]
fn a_fixed_target_across_a_ridge_or_beyond_range_allows_a_draw() {
    for (height, x, draw) in [(80, 10, false), (81, 10, true), (0, 11, true)] {
        let land = crate::interchange::cliffs::level(height, 3);
        let (mut w, red, blue) = opening(land, x + 1, false);
        w.issue(
            BLUE,
            Command::Construct {
                unit: blue,
                building: Building::PowerPlant,
                at: row(x),
            },
        )
        .unwrap();
        w.step().unwrap();
        w.step().unwrap();
        w.units.remove(&red);
        w.units.remove(&blue);
        assert_eq!(restored(&w).finished(), draw);
        if !draw {
            w.step().unwrap();
            assert_eq!(w.winner(), Some(RED));
        }
    }
}

#[test]
fn a_power_plant_can_be_sold_to_clear_the_last_firing_lane() {
    let (mut w, red, blue) = opening(Land::flat(16, 16).unwrap(), 9, false);
    w.step().unwrap();
    w.step().unwrap();
    let tower = w.unit_at(row(6)).unwrap().id();
    w.issue(
        RED,
        Command::Power {
            unit: tower,
            enabled: false,
        },
    )
    .unwrap();
    w.units.get_mut(&red).unwrap().pos = Pos { x: 7, y: 5 };
    for (player, unit, x) in [(RED, red, 7), (BLUE, blue, 8)] {
        w.issue(
            player,
            Command::Construct {
                unit,
                building: Building::PowerPlant,
                at: row(x),
            },
        )
        .unwrap();
    }
    w.step().unwrap();
    w.step().unwrap();
    w.units.remove(&red);
    w.units.remove(&blue);
    let mut w = restored(&w);
    assert!(!w.finished());
    let plant = w.unit_at(row(7)).unwrap().id();
    w.issue(
        RED,
        Command::Power {
            unit: tower,
            enabled: true,
        },
    )
    .unwrap();
    w.issue(
        RED,
        Command::Sell {
            unit: plant,
            enabled: true,
        },
    )
    .unwrap();
    for _ in 0..sell::SALE_TICKS {
        w.step().unwrap();
        assert!(w.shots().is_empty());
    }
    w.step().unwrap();
    assert_eq!(w.winner(), Some(RED));
}
