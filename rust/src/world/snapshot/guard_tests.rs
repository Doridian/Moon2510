use super::*;
use crate::world::Command;

// The player masks immediately follow the tagged unit count at 22..26.
const MASK: usize = 26;

#[test]
fn builder_guard_follows_pause_and_precedes_teams() {
    let mut w = crate::skirmish::builders(3, 12).unwrap().world().clone();
    w.set_teams(&[7, 7, 3]).unwrap();
    w.issue(Player(1), Command::PauseProduction { paused: true })
        .unwrap();
    let paused = w.snapshot();
    for player in [Player(0), Player(2)] {
        w.issue(player, Command::GuardIdle { enabled: true })
            .unwrap();
    }
    let saved = w.snapshot();
    assert_eq!(saved.len(), paused.len() + 2);
    assert_eq!(saved[24] & 0x80, 0x80);
    assert_eq!(&saved[MASK..MASK + 4], &[2, 0, 5, 0]);
    let mut restored = World::restore(w.land().clone(), &saved).unwrap();
    assert_eq!(restored.snapshot(), saved);
    assert_eq!(restored.team(Player(1)), Some(7));
    assert!(restored.production_paused(Player(1)));
    assert!(!restored.guard_idle(Player(1)));
    for player in [Player(2), Player(0)] {
        assert!(restored.guard_idle(player));
        restored
            .issue(player, Command::GuardIdle { enabled: false })
            .unwrap();
    }
    assert_eq!(restored.snapshot(), paused);
}

#[test]
fn guard_mask_rejects_empty_foreign_truncated_and_campaign_settings() {
    let land = Land::flat(16, 16).unwrap();
    let mut w = World::new(land.clone(), 12);
    w.spawn(Player(0), Pos { x: 2, y: 2 }).unwrap();
    w.spawn(Player(1), Pos { x: 12, y: 12 }).unwrap();
    let tagged = |mut bytes: Vec<u8>, mask: u16| {
        assert_eq!(bytes[24] & 0x80, 0);
        bytes[24] |= 0x80;
        bytes.splice(MASK..MASK, mask.to_le_bytes());
        bytes
    };
    let reject = |bytes: &[u8]| {
        assert!(matches!(
            World::restore(land.clone(), bytes),
            Err(Error::InvalidSnapshot)
        ));
    };
    let valid = tagged(w.snapshot(), 1);
    assert!(
        World::restore(land.clone(), &valid)
            .unwrap()
            .guard_idle(Player(0))
    );
    reject(&valid[..MASK]);
    reject(&valid[..MASK + 1]);
    for mask in [0, 4, 0x8001, u16::MAX] {
        reject(&tagged(w.snapshot(), mask));
    }
    w.set_ucs().unwrap();
    let campaign = w.snapshot();
    assert_eq!(
        World::restore(land.clone(), &campaign).unwrap().snapshot(),
        campaign
    );
    assert!(!w.can_guard_idle(Player(0)));
    assert!(
        w.issue(Player(0), Command::GuardIdle { enabled: true })
            .is_err()
    );
    reject(&tagged(campaign, 1));
}
