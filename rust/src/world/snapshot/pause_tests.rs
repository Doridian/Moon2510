use super::*;
use crate::world::Command;

// The tagged unit count ends at byte 26. Its bit 27 precedes a u16 mask.
const MASK: usize = 26;
const FLAG: u8 = 1 << 3;

fn round_trip(world: &World) -> World {
    let bytes = world.snapshot();
    let restored = World::restore(world.land().clone(), &bytes).unwrap();
    assert_eq!(restored.snapshot(), bytes);
    restored
}

#[test]
fn paid_queue_stays_paused_after_restore_while_an_ally_keeps_producing() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let factory = w.spawn_factory(Player(0), Pos { x: 3, y: 3 }).unwrap();
    let ally = w.spawn_factory(Player(1), Pos { x: 8, y: 3 }).unwrap();
    w.spawn(Player(2), Pos { x: 14, y: 14 }).unwrap();
    w.set_teams(&[7, 7, 3]).unwrap();
    w.enable_fog().unwrap();
    for (owner, unit) in [(Player(0), factory), (Player(1), ally)] {
        w.issue(owner, Command::Produce { unit }).unwrap();
    }
    w.step().unwrap();
    let queue = |world: &World| world.unit(factory).unwrap().production().unwrap();
    let paid = queue(&w);
    assert!(paid.1 > 1);
    w.issue(Player(0), Command::PauseProduction { paused: true })
        .unwrap();
    w.step().unwrap();
    let mut restored = round_trip(&w);
    assert!(restored.production_paused(Player(0)));
    assert!(!restored.production_paused(Player(1)));
    assert_eq!(restored.team(Player(0)), Some(7));
    for _ in 0..paid.1 {
        w.step().unwrap();
        restored.step().unwrap();
        assert_eq!(queue(&restored), paid);
        assert_eq!(restored.snapshot(), w.snapshot());
    }
    assert_eq!(restored.unit(ally).unwrap().production(), Some((0, 0)));
    for world in [&mut w, &mut restored] {
        world
            .issue(Player(0), Command::PauseProduction { paused: false })
            .unwrap();
    }
    for _ in 0..paid.1 {
        w.step().unwrap();
        restored.step().unwrap();
        assert_eq!(restored.snapshot(), w.snapshot());
    }
    assert_eq!(queue(&restored), (0, 0));
    assert_eq!(restored.snapshot()[MASK - 1] & FLAG, 0);
}

#[test]
fn builder_pause_precedes_factories_and_clearing_the_last_bit_omits_the_mask() {
    let mut w = crate::skirmish::builders(3, 12).unwrap().world().clone();
    let initial = w.snapshot();
    for player in [Player(0), Player(2)] {
        w.issue(player, Command::PauseProduction { paused: true })
            .unwrap();
    }
    let paused = w.snapshot();
    assert_eq!(paused.len(), initial.len() + 2);
    assert_eq!(paused[MASK - 1] & FLAG, FLAG);
    assert_eq!(&paused[MASK..MASK + 2], &5u16.to_le_bytes());
    let mut restored = round_trip(&w);
    for player in [Player(2), Player(0)] {
        assert!(restored.production_paused(player));
        restored
            .issue(player, Command::PauseProduction { paused: false })
            .unwrap();
    }
    assert_eq!(restored.snapshot(), initial);
}

#[test]
fn eliminated_high_slot_keeps_its_pause_bit() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let owner = Player(15);
    let target = w.spawn_factory(owner, Pos { x: 5, y: 3 }).unwrap();
    w.set_initial_hp(target, 1).unwrap();
    let unit = w.spawn(Player(0), Pos { x: 4, y: 3 }).unwrap();
    w.issue(owner, Command::PauseProduction { paused: true })
        .unwrap();
    w.issue(Player(0), Command::Attack { unit, target })
        .unwrap();
    w.step().unwrap();
    assert!(w.unit(target).is_none());
    let restored = round_trip(&w);
    assert!(restored.production_paused(owner));
    assert_eq!(
        &restored.snapshot()[MASK..MASK + 2],
        &0x8000u16.to_le_bytes()
    );
}

#[test]
fn reject_empty_truncated_foreign_and_non_skirmish_pause_masks() {
    let land = Land::flat(16, 16).unwrap();
    let mut w = World::new(land.clone(), 12);
    w.spawn_factory(Player(0), Pos { x: 2, y: 2 }).unwrap();
    w.spawn_factory(Player(1), Pos { x: 12, y: 12 }).unwrap();
    let tagged = |mut bytes: Vec<u8>, mask: u16| {
        assert_eq!(bytes[MASK - 1] & FLAG, 0);
        bytes[MASK - 1] |= FLAG;
        bytes.splice(MASK..MASK, mask.to_le_bytes());
        bytes
    };
    let reject = |bytes: &[u8]| {
        assert!(matches!(
            World::restore(land.clone(), bytes),
            Err(Error::InvalidSnapshot)
        ));
    };
    let bytes = tagged(w.snapshot(), 1);
    assert!(
        World::restore(land.clone(), &bytes)
            .unwrap()
            .production_paused(Player(0))
    );
    reject(&bytes[..MASK]);
    reject(&bytes[..MASK + 1]);
    for mask in [0, 4, 0x8001, u16::MAX] {
        reject(&tagged(w.snapshot(), mask));
    }
    w.set_tutorial_credits().unwrap();
    round_trip(&w);
    reject(&tagged(w.snapshot(), 1));
}
