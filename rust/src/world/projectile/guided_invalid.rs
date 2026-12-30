//! Exercise the serialized lock and fixed-point guidance state independently
//! of the ordinary projectile header, using one genuine launch.
use crate::world::*;

const RED: Player = Player(0);
const BLUE: Player = Player(1);
const ALLY: Player = Player(2);
const FROM: Pos = Pos { x: 3, y: 4 };
const AIM: Pos = Pos { x: 7, y: 4 };
const X: u16 = FROM.x * 256 + 128;
const Y: u16 = FROM.y * 256 + 128;
const TRACK: usize = 12;

fn aircraft(w: &mut World, owner: Player, at: Pos) -> UnitId {
    let hull = Combat {
        travel: Travel::Vehicle { straight: 2 },
        ..Combat::STOCK
    };
    let id = w.spawn_profile(owner, at, hull, 100).unwrap();
    w.configure_aviation(id, Some(false), AirWeapon::None)
        .unwrap();
    id
}

fn launch() -> (World, [u32; 7]) {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let unit = w.spawn_profile(RED, FROM, Combat::STOCK, 100).unwrap();
    let gun = Weapon {
        effect: Effect::GuidedAir,
        range: 8.into(),
        burst_hold: Some(0),
        ..Weapon::test_gun()
    };
    w.configure_aviation(unit, None, AirWeapon::Separate(gun))
        .unwrap();
    let parked = aircraft(&mut w, BLUE, Pos { x: 9, y: 4 });
    // Each flight hovers over an occupied tile, including the allied
    // aircraft controlled by a different player from the launcher.
    let [(pad, target), (_, decoy), (_, ally)] = [
        (BLUE, AIM),
        (BLUE, Pos { x: 7, y: 7 }),
        (ALLY, Pos { x: 5, y: 4 }),
    ]
    .map(|(player, to)| {
        let pad = w.spawn(player, to).unwrap();
        let unit = aircraft(&mut w, player, Pos { y: to.y - 1, ..to });
        w.issue(player, Command::Move { unit, to }).unwrap();
        (pad, unit)
    });
    w.set_teams(&[0, 1, 0]).unwrap();
    for _ in 0..10 {
        w.step().unwrap();
    }
    w.issue(RED, Command::Attack { unit, target }).unwrap();
    w.step().unwrap();
    w.issue(RED, Command::Stop { unit }).unwrap();
    for plane in [target, decoy, ally] {
        assert!(w.unit(plane).unwrap().in_flight());
    }
    assert!(!w.unit(parked).unwrap().airborne());
    assert_eq!(w.projectiles.len(), 1);
    let invalid = [
        0,
        unit.get(),
        pad.get(),
        parked.get(),
        decoy.get(),
        ally.get(),
        w.last_id + 1,
    ];
    (w, invalid)
}

fn save(w: &World, x: u16) -> (Vec<u8>, usize) {
    let bytes = w.snapshot();
    let restored = World::restore(w.land().clone(), &bytes).unwrap();
    assert_eq!(restored.snapshot(), bytes);
    // With fog off the vision mode byte immediately follows the only track.
    let start = bytes.len() - TRACK - 1;
    let target = w.units().find(|u| u.airborne() && u.pos() == AIM).unwrap();
    assert_eq!(bytes[start..start + 4], target.id().get().to_le_bytes());
    for (i, value) in [x, Y, 40, 0].into_iter().enumerate() {
        let offset = start + 4 + i * 2;
        assert_eq!(bytes[offset..offset + 2], value.to_le_bytes());
    }
    (bytes, start)
}

#[track_caller]
fn reject(w: &World, bytes: &[u8]) {
    assert!(matches!(
        World::restore(w.land().clone(), bytes),
        Err(Error::InvalidSnapshot)
    ));
}

#[test]
fn launch_requires_a_complete_track_bound_to_the_target_and_muzzle() {
    let (w, invalid) = launch();
    let (bytes, start) = save(&w, X);
    for id in invalid {
        let mut forged = bytes.clone();
        forged[start..start + 4].copy_from_slice(&id.to_le_bytes());
        reject(&w, &forged);
    }
    for field in [4, 6, 8, 10] {
        let mut forged = bytes.clone();
        forged[start + field] ^= 1;
        reject(&w, &forged);
    }
    for length in 0..TRACK {
        reject(&w, &bytes[..start + length]);
    }
}

#[test]
fn first_step_must_rewind_to_the_muzzle_and_follow_the_live_lock() {
    let (mut w, [_, _, _, parked, _, ally, _]) = launch();
    w.step().unwrap();
    let (bytes, start) = save(&w, X + 40);
    // Both lie due east, so either would produce the correct velocity.
    for id in [parked, ally] {
        let mut forged = bytes.clone();
        forged[start..start + 4].copy_from_slice(&id.to_le_bytes());
        reject(&w, &forged);
    }
    for (x, vx) in [
        (X + 39, 40i16), // Within reach, but rewinds one unit short.
        (X + 10, 10),    // Rewinds correctly at an impossible speed.
        (X - 40, -40),   // Valid speed and rewind, flying away from the lock.
        (X + 40, i16::MIN),
    ] {
        let mut forged = bytes.clone();
        forged[start + 4..start + 6].copy_from_slice(&x.to_le_bytes());
        forged[start + 8..start + 10].copy_from_slice(&vx.to_le_bytes());
        reject(&w, &forged);
        // A lost lock on the first step still has the launch velocity.
        forged[start..start + 4].fill(0);
        reject(&w, &forged);
    }
}
