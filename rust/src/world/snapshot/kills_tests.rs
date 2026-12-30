use super::*;

fn roster() -> (World, UnitId, UnitId, UnitId) {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let armed = Combat {
        max_hp: 100,
        travel: Travel::vehicle(2),
        weapon: Some(Weapon::test_gun()),
        ..Combat::STOCK
    };
    let a = w
        .spawn_profile(Player(0), Pos { x: 2, y: 2 }, armed, 100)
        .unwrap();
    let b = w
        .spawn_profile(Player(0), Pos { x: 4, y: 2 }, armed, 100)
        .unwrap();
    let stock = w.spawn(Player(1), Pos { x: 12, y: 12 }).unwrap();
    (w, a, b, stock)
}

fn round_trip(w: &World) -> World {
    let bytes = w.snapshot();
    let restored = World::restore(w.land().clone(), &bytes).unwrap();
    assert_eq!(restored.snapshot(), bytes);
    restored
}

fn reject(w: &World, bytes: &[u8]) {
    assert!(matches!(
        World::restore(w.land().clone(), bytes),
        Err(Error::InvalidSnapshot)
    ));
}

#[test]
fn optional_kills_follow_health_and_preserve_rank_and_full_width_counts() {
    // Fixed header, first unit ID, slot, position and HP.
    const FIRST: usize = 26 + 4 + 1 + 4 + 2;
    let (mut w, a, b, _) = roster();
    w.tick = u64::from(u16::MAX);
    w.last_id += u32::from(u16::MAX);
    let plain = round_trip(&w).snapshot();
    assert_eq!(plain[25] & 1, 0);
    w.units.get_mut(&a).unwrap().kills = 0x1234;
    let mut bytes = round_trip(&w).snapshot();
    assert_eq!(bytes[25] & 1, 1);
    assert_eq!(bytes.len(), plain.len() + 2 * w.units.len());
    assert_eq!(&bytes[FIRST..FIRST + 2], &[0x34, 0x12]);
    reject(&w, &bytes[..FIRST + 1]);
    bytes[FIRST..FIRST + 2].fill(0);
    reject(&w, &bytes);

    let veteran = w.units.get_mut(&a).unwrap();
    veteran.kills = u16::MAX;
    veteran.hp = veteran.max_hp();
    let restored = round_trip(&w);
    assert_eq!(restored.units[&a].kills(), u16::MAX);
    assert_eq!(restored.units[&a].hp(), 180);
    assert_eq!(restored.units[&b].kills(), 0);
    let mut repair = w.clone();
    repair.units.get_mut(&a).unwrap().self_repair = 101;
    reject(&repair, &repair.snapshot());
    w.units.get_mut(&a).unwrap().hp += 1;
    reject(&w, &w.snapshot());
}

#[test]
fn kills_require_eligible_shooters_one_shot_per_tick_and_enough_deaths() {
    let (mut w, a, b, stock) = roster();
    w.tick = 1;
    w.last_id += 1;
    w.units.get_mut(&a).unwrap().kills = 1;
    round_trip(&w);
    w.units.get_mut(&b).unwrap().kills = 1;
    reject(&w, &w.snapshot());
    w.last_id += 1;
    round_trip(&w);
    w.units.get_mut(&b).unwrap().kills = 0;
    w.units.get_mut(&a).unwrap().kills = 2;
    reject(&w, &w.snapshot());
    w.units.get_mut(&a).unwrap().kills = 0;
    w.units.get_mut(&stock).unwrap().kills = 1;
    reject(&w, &w.snapshot());
}

#[test]
fn aircraft_cannot_claim_kills_before_their_first_possible_shot() {
    let (mut w, a, _, _) = roster();
    w.configure_aviation(a, Some(true), AirWeapon::None)
        .unwrap();
    w.last_id += 1;
    w.tick = w.first_vehicle_fire_tick(&w.units[&a]) - 1;
    round_trip(&w);
    w.units.get_mut(&a).unwrap().kills = 1;
    reject(&w, &w.snapshot());
    w.tick += 1;
    round_trip(&w);
}

#[test]
fn tutorial_cannot_include_skirmish_kills() {
    let (mut w, a, _, _) = roster();
    w.set_tutorial_credits().unwrap();
    w.tick = 1;
    w.last_id += 1;
    round_trip(&w);
    w.units.get_mut(&a).unwrap().kills = 1;
    reject(&w, &w.snapshot());
}
