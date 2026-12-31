use super::*;
use crate::session::Session;
use crate::turns::{Host, MachineId, OrderSource};

const ED: Player = Player(0);
const ENEMY: Player = Player(1);

fn row(x: u16) -> Pos {
    Pos { x, y: 6 }
}

fn site(w: &mut World, player: Player, x: u16, kind: GridKind, combat: Combat) -> UnitId {
    let site = GridSite {
        kind,
        footprint: kind.footprint(64).unwrap(),
        parent: None,
    };
    w.spawn_grid_site(player, row(x), site, combat, 100)
        .unwrap()
}

fn opening() -> (World, UnitId) {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    site(&mut w, ED, 2, GridKind::EdPlant, Combat::STOCK);
    let heavy = Combat {
        max_hp: 1800,
        armor: 75,
        max_temperature: 10_000,
        sight: 4,
        weapon: Some(Weapon {
            damage: 30,
            range: 8.into(),
            delay: 20,
            effect: Effect::Traced,
            burst_hold: Some(0),
            ..Weapon::test_gun()
        }),
        ..Combat::STOCK
    };
    let gun = site(&mut w, ED, 4, GridKind::EdHeavy, heavy);
    assert!(w.powered(gun));
    ammo(&w, gun, 100, 200);
    (w, gun)
}

fn ammo(w: &World, id: UnitId, center: u16, flanks: u16) {
    let u = w.unit(id).unwrap();
    assert_eq!(u.placed_ammo(), Some((center, 100)));
    assert_eq!(u.flank_ammo(), Some((flanks, 200)));
}

fn aircraft(w: &mut World, hp: u16, travel: u16) -> UnitId {
    let profile = Combat {
        max_hp: hp,
        armor: 75,
        travel: Travel::vehicle(travel),
        ..Combat::STOCK
    };
    let plane = w.spawn_profile(ENEMY, row(6), profile, 100).unwrap();
    w.configure_aviation(plane, Some(false), AirWeapon::None)
        .unwrap();
    plane
}

fn resume(w: &World) -> World {
    let bytes = w.snapshot();
    let copy = World::restore(w.land().clone(), &bytes).unwrap();
    assert_eq!(copy.snapshot(), bytes);
    copy
}

#[test]
fn tower_interchange_heavy() {
    let (mut w, gun) = opening();
    let plane = aircraft(&mut w, 100, 5);
    let game = Session::new(w, 2).unwrap();
    let end = crate::interchange::mission_with_orders(game, "heavy", 10, |game| {
        let w = game.world();
        let target = w.unit(plane).unwrap();
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        if w.tick() == 5 {
            assert!(!target.airborne());
            let mut source = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
            let order = Command::Move {
                unit: plane,
                to: row(10),
            };
            assert!(host.submit(source.issue(order).unwrap()).unwrap());
        }
        match w.tick() {
            0 => {}
            5..=20 => {
                // The first ground volley loses the fractional part of
                // each hit separately against 75 armor (7 + 3 + 3).
                assert_eq!(target.hp(), 87);
                ammo(w, gun, 99, 199);
                assert_eq!(w.unit(gun).unwrap().reload_ticks(), 21 - w.tick() as u8);
            }
            _ => {
                assert_eq!(target.hp(), 81);
                ammo(w, gun, 99, 198);
            }
        }
        if matches!(w.tick(), 20 | 25) {
            assert!(target.in_flight());
        }
        host.seal().unwrap()
    });
    ammo(end.world(), gun, 99, 198);
    assert_eq!(end.world().unit(plane).unwrap().hp(), 81);
}

#[test]
fn center_runs_dry_first_then_paired_hits_exhaust_the_last_possible_attack() {
    let (mut w, gun) = opening();
    let target = site(
        &mut w,
        ENEMY,
        9,
        GridKind::UcsRelay,
        Combat {
            max_hp: 1901,
            armor: 75,
            ..Combat::STOCK
        },
    );
    // Keeping the target gives a check every eleven ticks. A twenty-tick
    // reload thus leaves twenty-two ticks between consecutive volleys.
    for volley in 0..200 {
        if matches!(volley, 99 | 100 | 199) {
            ammo(&w, gun, 100u16.saturating_sub(volley), 200 - volley);
            assert!(!w.finished());
            w = resume(&w);
        }
        let hp = w.unit(target).unwrap().hp();
        w.step().unwrap();
        assert_eq!(w.shots().len(), if volley < 100 { 3 } else { 2 });
        assert_eq!(
            hp - w.unit(target).unwrap().hp(),
            if volley < 100 { 13 } else { 6 }
        );
        if volley != 199 {
            for _ in 0..21 {
                w.step().unwrap();
                assert!(w.shots().is_empty());
            }
        }
    }
    ammo(&w, gun, 0, 0);
    assert_eq!(w.unit(target).unwrap().hp(), 1);
    let w = resume(&w);
    assert!(w.finished());
    assert_eq!(w.winner(), None);
}

#[test]
fn exhausted_flanks_release_a_live_air_target_for_the_ground_cannon() {
    let (mut w, gun) = opening();
    // Stay within aim for the full ammunition run without landing.
    let plane = aircraft(&mut w, 1300, 5000);
    let ground = site(&mut w, ENEMY, 9, GridKind::UcsRelay, Combat::STOCK);
    w.issue(
        ENEMY,
        Command::Move {
            unit: plane,
            to: row(7),
        },
    )
    .unwrap();
    for _ in 0..199 * 22 {
        w.step().unwrap();
    }
    assert!(w.unit(plane).unwrap().in_flight());
    assert_eq!(w.unit(plane).unwrap().hp(), 106);
    ammo(&w, gun, 100, 1);
    let mut w = resume(&w);
    w.step().unwrap();
    assert_eq!(w.shots(), [(row(4), row(6)); 2]);
    ammo(&w, gun, 100, 0);
    let mut w = resume(&w);
    for _ in 0..35 {
        w.step().unwrap();
        if !w.shots().is_empty() {
            break;
        }
    }
    assert_eq!(w.shots(), [(row(4), row(9))]);
    assert_eq!(w.unit(plane).unwrap().hp(), 100);
    assert_eq!(w.unit(ground).unwrap().hp(), 70);
    ammo(&resume(&w), gun, 99, 0);
}

#[test]
fn restore_rejects_impossible_belt_pairs_and_forged_cannon_profiles() {
    let (mut w, gun) = opening();
    aircraft(&mut w, 100, 5);
    w.step().unwrap();
    let w = resume(&w);
    ammo(&w, gun, 99, 199);

    let reject = |weaken: fn(&mut Unit)| {
        let mut forged = w.clone();
        weaken(forged.units.get_mut(&gun).unwrap());
        assert!(World::restore(w.land().clone(), &forged.snapshot()).is_err());
    };
    reject(|u| u.flank_rounds = 201);
    reject(|u| u.flank_rounds = 200);
    reject(|u| u.flank_rounds = 198);
    reject(|u| u.belt.as_mut().unwrap().remaining = 98);
    reject(|u| u.combat.weapon.as_mut().unwrap().damage = 31);
    reject(|u| u.combat.weapon.as_mut().unwrap().delay = 21);
    reject(|u| u.combat.weapon.as_mut().unwrap().range = 9.into());
    reject(|u| u.air.weapon = AirWeapon::None);
}
