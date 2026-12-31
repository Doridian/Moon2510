use super::*;
use crate::session::Session;
use crate::turns::{Host, MachineId, OrderSource};

fn place(w: &mut World, kind: GridKind, x: u16, y: u16) -> UnitId {
    let site = GridSite {
        footprint: kind.footprint(64).unwrap(),
        kind,
        parent: None,
    };
    let weapon = (kind.guns() != 0).then(|| Weapon {
        damage: 15,
        range: 8.into(),
        delay: 20,
        effect: Effect::Traced,
        burst_hold: Some(0),
        ..Weapon::test_gun()
    });
    w.spawn_grid_site(
        Player(0),
        Pos { x, y },
        site,
        Combat {
            weapon,
            ..Combat::STOCK
        },
        100,
    )
    .unwrap()
}

#[test]
fn grid_tower_interchange_loses_relay_during_reload() {
    let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
    let plant = place(&mut w, GridKind::UcsPlant, 4, 5);
    let relay = place(&mut w, GridKind::UcsRelay, 18, 5);
    let gun = place(&mut w, GridKind::UcsQuad, 22, 6);
    let enemy = w
        .spawn_profile(
            Player(1),
            Pos { x: 23, y: 11 },
            Combat {
                armor: 50,
                sight: 5,
                weapon: Some(Weapon {
                    damage: 100,
                    range: 12.into(),
                    ..Weapon::test_gun()
                }),
                ..Combat::STOCK
            },
            100,
        )
        .unwrap();
    let initial = w.clone();
    let game = Session::new(w, 2).unwrap().with_fog().unwrap();
    let end = crate::interchange::mission_with_orders(game, "grid", 10, |game| {
        let w = game.world();
        let tower = w.unit(gun).unwrap();
        assert!(tower.shared_anti_air());
        assert!(w.powered(plant));
        assert!(!w.can_switch_power(gun));
        assert_eq!(w.sale_price(gun), None);
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        if w.tick() > 0 {
            // Four independent hits against armor, each rounded down.
            let hp = 100 - 4 * 7;
            // Destroying the relay promotes the attacker proportionally.
            assert_eq!(
                w.unit(enemy).unwrap().hp(),
                if w.tick() == 5 { hp } else { hp * 110 / 100 }
            );
            assert_eq!(tower.reload_ticks(), 21u8.saturating_sub(w.tick() as u8));
        }
        if w.tick() <= 5 {
            assert!(w.powered(gun));
            if w.tick() == 5 {
                let mut source = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
                let attack = Command::Attack {
                    unit: enemy,
                    target: relay,
                };
                assert!(host.submit(source.issue(attack).unwrap()).unwrap());
            }
        } else {
            assert!(w.unit(relay).is_none());
            assert!(!w.powered(gun));
            assert_eq!(tower.fire_check_ticks(), 0);
            assert!(w.matches_skirmish_placements(&initial));
        }
        host.seal().unwrap()
    });
    assert_eq!(end.world().tick(), 35);
    assert_eq!(end.world().unit(enemy).unwrap().hp(), 79);
    let bytes = end.save();
    assert_eq!(
        Session::restore(initial.land().clone(), &bytes)
            .unwrap()
            .save(),
        bytes
    );
}

#[test]
fn unsupported_grid_cannot_sustain_a_stalemate() {
    let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
    let gun = place(&mut w, GridKind::EdTower, 4, 5);
    assert!(!w.unit(gun).unwrap().shared_anti_air());
    w.spawn_profile(Player(1), Pos { x: 6, y: 5 }, Combat::STOCK, 100)
        .unwrap();
    assert!(w.finished());
    place(&mut w, GridKind::EdPlant, 3, 9);
    assert!(!w.finished());
    w.step().unwrap();
    assert_eq!(w.shots().len(), 1);
}
