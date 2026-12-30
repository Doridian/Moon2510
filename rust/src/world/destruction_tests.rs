//! Presentation events are scoped to a tick, even on the last turn.
use super::*;
use crate::interchange::tunnel_land;

#[test]
fn simultaneous_deaths_keep_both_layers_and_do_not_enter_the_checkpoint() {
    let mut w = World::new(tunnel_land(), 12);
    let left = Pos { x: 12, y: 14 };
    let right = Pos { x: 13, ..left };
    w.setup_tunnels(&[left]).unwrap();
    let a = w.spawn(Player(0), left).unwrap();
    let b = w.spawn_tunnel(Player(1), right).unwrap();
    let c = w.spawn(Player(1), right).unwrap();
    let d = w.spawn_tunnel(Player(0), left).unwrap();
    for (unit, target) in [(a, c), (b, d), (c, a), (d, b)] {
        let owner = w.unit(unit).unwrap().player();
        w.units.get_mut(&unit).unwrap().hp = 1;
        w.issue(owner, Command::Attack { unit, target }).unwrap();
    }
    assert!(w.destructions().is_empty());
    w.step().unwrap();
    assert!(w.finished());
    let ground = |id, layer, tile| Destruction {
        id,
        layer,
        tile,
        airborne: false,
    };
    assert_eq!(
        w.destructions(),
        &[
            ground(a, Layer::Surface, left),
            ground(b, Layer::Tunnel, right),
            ground(c, Layer::Surface, right),
            ground(d, Layer::Tunnel, left),
        ]
    );
    let bytes = w.snapshot();
    let mut loaded = World::restore(tunnel_land(), &bytes).unwrap();
    assert!(loaded.destructions().is_empty());
    assert_eq!(loaded.snapshot(), bytes);
    loaded.step().unwrap();
    w.step().unwrap();
    assert!(w.destructions().is_empty());
    assert_eq!(w.snapshot(), loaded.snapshot());
}

#[test]
fn two_lethal_hits_report_one_death_at_the_post_movement_tile() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let victim = w.spawn(Player(1), Pos { x: 6, y: 4 }).unwrap();
    let to = Pos { x: 5, y: 4 };
    w.units.get_mut(&victim).unwrap().hp = 1;
    w.issue(Player(1), Command::Move { unit: victim, to })
        .unwrap();
    for y in [3, 5] {
        let unit = w.spawn(Player(0), Pos { x: 4, y }).unwrap();
        w.issue(
            Player(0),
            Command::Attack {
                unit,
                target: victim,
            },
        )
        .unwrap();
    }
    w.step().unwrap();
    assert_eq!(w.shots().len(), 2);
    assert_eq!(
        w.destructions(),
        &[Destruction {
            id: victim,
            layer: Layer::Surface,
            tile: to,
            airborne: false
        }]
    );
}
