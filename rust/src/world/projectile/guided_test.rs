//! A guided AA missile keeps its own lock after the launcher stops firing.
use crate::world::*;

const RED: Player = Player(0);
const BLUE: Player = Player(1);
const AIM: Pos = Pos { x: 12, y: 7 };

fn guided() -> Weapon {
    Weapon {
        effect: Effect::GuidedAir,
        range: 8.into(),
        damage: 100,
        rounds: 1,
        harm: 2,
        delay: 20,
        burst_hold: Some(0),
        magazine: None,
    }
}

fn launcher(w: &mut World) -> UnitId {
    let unit = w
        .spawn_profile(RED, Pos { x: 5, y: 7 }, Combat::STOCK, 10)
        .unwrap();
    w.configure_aviation(unit, None, AirWeapon::Separate(guided()))
        .unwrap();
    unit
}

// Fly one tile south. The aircraft hovers if a ground unit holds its pad.
fn approach(w: &mut World, player: Player, to: Pos, health: u8) -> UnitId {
    let hull = Combat {
        travel: Travel::Vehicle { straight: 2 },
        ..Combat::STOCK
    };
    let unit = w
        .spawn_profile(player, Pos { y: to.y - 1, ..to }, hull, health)
        .unwrap();
    w.configure_aviation(unit, Some(false), AirWeapon::None)
        .unwrap();
    w.issue(player, Command::Move { unit, to }).unwrap();
    unit
}

fn launch(w: &mut World, unit: UnitId, target: UnitId) {
    for _ in 0..10 {
        w.step().unwrap();
    }
    assert_eq!(w.unit(target).unwrap().pos(), AIM);
    assert!(w.unit(target).unwrap().in_flight());
    w.issue(RED, Command::Attack { unit, target }).unwrap();
    w.step().unwrap();
    assert_eq!(w.projectile_segments().count(), 1);
    assert_eq!(w.unit(unit).unwrap().anti_air_reload(), Some(20));
    w.issue(RED, Command::Stop { unit }).unwrap();
}

// Save a single missile in flight and compare every remaining segment,
// including the hit event which is transient and absent from snapshots.
fn resolve(w: &mut World, hit: Pos) {
    let save = w.snapshot();
    let mut restored = World::restore(w.land().clone(), &save).unwrap();
    assert_eq!(restored.snapshot(), save);
    for _ in 0..150 {
        assert_eq!(w.projectile_segments().count(), 1);
        assert!(w.projectile_segments().eq(restored.projectile_segments()));
        w.step().unwrap();
        restored.step().unwrap();
        assert_eq!(restored.snapshot(), w.snapshot());
        assert_eq!(restored.projectile_impacts(), w.projectile_impacts());
        if w.projectile_segments().next().is_none() {
            assert!(
                matches!(w.projectile_impacts(), [ProjectileImpact{layer: Layer::Surface, tile, kind:ProjectileKind::Rocket, airborne:true}] if *tile == hit)
            );
            return;
        }
        assert!(w.projectile_impacts().is_empty());
    }
    panic!("guided missile failed to resolve");
}

#[test]
fn a_locked_missile_follows_a_hidden_turn_even_after_launcher_death() {
    for kill_launcher in [false, true] {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
        let gun = launcher(&mut w);
        let ambush = w.spawn(BLUE, Pos { x: 4, y: 7 }).unwrap();
        let turn = Pos { x: 12, y: 11 };
        let end = Pos { x: 12, y: 9 };
        let pad = w.spawn(BLUE, end).unwrap();
        w.spawn(BLUE, AIM).unwrap();
        let plane = approach(&mut w, BLUE, AIM, 100);
        w.enable_fog().unwrap();
        assert!(w.visible(RED, AIM));
        assert!(!w.visible(RED, turn));
        assert!(!w.visible(RED, end));
        launch(&mut w, gun, plane);
        w.issue(
            BLUE,
            Command::Move {
                unit: plane,
                to: turn,
            },
        )
        .unwrap();
        if kill_launcher {
            w.issue(
                BLUE,
                Command::Attack {
                    unit: ambush,
                    target: gun,
                },
            )
            .unwrap();
        }
        for _ in 0..8 {
            w.step().unwrap();
        }
        assert_eq!(w.unit(gun).is_none(), kill_launcher);
        assert!(!w.finished());
        assert_eq!(w.unit(plane).unwrap().pos(), turn);
        assert!(!w.visible_unit(RED, w.unit(plane).unwrap()));
        w.issue(
            BLUE,
            Command::Move {
                unit: plane,
                to: end,
            },
        )
        .unwrap();
        resolve(&mut w, end);
        assert!(w.unit(plane).is_none());
        assert_eq!(w.unit(pad).unwrap().hp(), 100);
    }
}

#[test]
fn a_lost_lock_coasts_past_friendly_air_ground_and_an_off_course_decoy() {
    for kill_target in [false, true] {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
        let gun = launcher(&mut w);
        let plane = approach(&mut w, BLUE, AIM, 10);
        let backup = w
            .spawn_profile(RED, Pos { x: 12, y: 9 }, Combat::STOCK, 100)
            .unwrap();
        w.configure_aviation(backup, None, AirWeapon::Separate(Weapon::test_gun()))
            .unwrap();
        // Three airborne occupants hover above hostile tanks. Only the
        // last is both hostile and directly on the coast trajectory.
        let friendly = Pos { x: 8, y: 7 };
        let decoy = Pos { x: 10, y: 9 };
        let beyond = Pos { x: 14, y: 7 };
        let tanks = [friendly, decoy, beyond].map(|at| w.spawn(BLUE, at).unwrap());
        let ally = approach(&mut w, RED, friendly, 100);
        let lure = approach(&mut w, BLUE, decoy, 100);
        let victim = approach(&mut w, BLUE, beyond, 100);
        launch(&mut w, gun, plane);
        if kill_target {
            w.issue(
                RED,
                Command::Attack {
                    unit: backup,
                    target: plane,
                },
            )
            .unwrap();
        }
        for _ in 0..10 {
            w.step().unwrap();
        }
        if kill_target {
            assert!(w.unit(plane).is_none());
        } else {
            assert_eq!(w.unit_at(AIM).unwrap().id(), plane);
        }
        resolve(&mut w, beyond);
        assert!(w.unit(victim).is_none());
        for id in tanks.into_iter().chain([ally, lure]) {
            assert_eq!(w.unit(id).unwrap().hp(), 100);
        }
        if !kill_target {
            assert_eq!(w.unit_at(AIM).unwrap().id(), plane);
            assert_eq!(w.unit(plane).unwrap().hp(), 10);
        }
    }
}

#[test]
fn a_guided_missile_cannot_be_a_primary_or_shared_weapon() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 5);
    let hull = Combat {
        weapon: Some(guided()),
        ..Combat::STOCK
    };
    assert!(!hull.valid_shared_gun());
    assert_eq!(
        w.spawn_profile(RED, AIM, hull, 100),
        Err(Error::InvalidProfile)
    );
}
