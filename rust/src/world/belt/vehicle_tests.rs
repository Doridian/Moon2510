use super::*;

const OWNER: Player = Player(0);
const ORIGIN: Pos = Pos { x: 2, y: 3 };

pub(in crate::world) fn linked_fixture() -> Combat {
    Combat {
        max_hp: 750,
        armor: 50,
        sight: 4,
        max_temperature: 200,
        travel: Travel::Amphibious {
            straight: 14,
            rough: 14,
            paved: 14,
            shore: 14,
            shallow: 14,
            deep: 14,
        },
        electronics: Some(Electronics {
            threshold: 500,
            recovers: true,
        }),
        shield: None,
        weapon: Some(Weapon {
            effect: Effect::PointRocket(RocketKind::Original),
            damage: 40,
            rounds: 2,
            range: 8.into(),
            delay: 18,
            burst_hold: Some(0),
            ..Weapon::test_gun()
        }),
    }
}

fn restored(w: &World) -> World {
    let bytes = w.snapshot();
    let copy = World::restore(w.land().clone(), &bytes).unwrap();
    assert_eq!(copy.snapshot(), bytes);
    copy
}

#[track_caller]
fn reject(w: &World, id: UnitId, change: impl FnOnce(&mut Unit)) {
    let mut forged = w.clone();
    change(forged.units.get_mut(&id).unwrap());
    assert!(matches!(
        World::restore(w.land().clone(), &forged.snapshot()),
        Err(Error::InvalidSnapshot)
    ));
}

#[test]
fn opening_vehicle_belt_requires_the_matching_mount_and_roster() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let unit = w
        .spawn_profile(OWNER, ORIGIN, linked_fixture(), 100)
        .unwrap();
    assert!(w.set_placed_belt(unit, 110).is_err());
    w.configure_aviation(unit, None, AirWeapon::Shared).unwrap();
    w.set_linked_guns(unit, 3).unwrap();
    assert!(w.set_placed_belt(unit, 110).is_err());
    w.set_linked_guns(unit, 4).unwrap();
    assert!(w.set_placed_belt(unit, 100).is_err());
    // A script or synthetic map can have the same weapon without the
    // external belt. Its save cannot stand in for a public deployment.
    let unlimited = restored(&w);
    w.set_placed_belt(unit, 110).unwrap();
    let copy = restored(&w);
    assert!(copy.matches_skirmish_placements(&w));
    assert!(!copy.matches_skirmish_placements(&unlimited));
    assert!(!unlimited.matches_skirmish_placements(&w));
    reject(&w, unit, |u| u.belt = Some(Belt::full(100)));
    reject(&w, unit, |u| u.linked_guns = 2);
    reject(&w, unit, |u| u.air.weapon = AirWeapon::None);
    reject(&w, unit, |u| u.combat.weapon.as_mut().unwrap().delay = 19);
    reject(&w, unit, |u| u.belt.as_mut().unwrap().remaining = 108);
}

#[test]
fn opening_linked_rockets_spend_one_pair_per_barrel_and_share_one_kill() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let unit = w
        .spawn_profile(OWNER, ORIGIN, linked_fixture(), 100)
        .unwrap();
    w.configure_aviation(unit, None, AirWeapon::Shared).unwrap();
    w.set_linked_guns(unit, 4).unwrap();
    w.set_placed_belt(unit, 110).unwrap();
    let target = w
        .spawn_profile(Player(1), Pos { x: 6, y: 3 }, Combat::STOCK, 100)
        .unwrap();
    w.issue(OWNER, Command::Attack { unit, target }).unwrap();
    w.step().unwrap();
    assert!(w.set_placed_belt(unit, 110).is_err());
    assert_eq!(w.units[&unit].placed_ammo(), Some((108, 110)));
    assert_eq!(w.primary_shots(&w.units[&unit]), Some(1));
    assert_eq!(w.projectile_trails().count(), 1);
    assert!(!w.units[&unit].can_receive_ammo(7));
    assert!(w.units[&unit].can_receive_ammo(8));
    for left in [106, 107, 109, 110, 112] {
        reject(&w, unit, |u| u.belt.as_mut().unwrap().remaining = left);
    }
    w.issue(OWNER, Command::Stop { unit }).unwrap();
    for _ in 0..22 {
        w = restored(&w);
        w.step().unwrap();
    }
    assert!(w.unit(target).is_none());
    let copy = restored(&w);
    assert_eq!(copy.units[&unit].kills(), 1);
    // The launcher is cool again, but the recorded kill still requires
    // a whole paid volley. A half-empty pair is never a valid balance.
    for left in [109, 110] {
        reject(&w, unit, |u| u.belt.as_mut().unwrap().remaining = left);
    }
}
