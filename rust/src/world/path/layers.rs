use super::*;
use crate::land::Land;
use crate::world::{Command, Travel};

const US: Player = Player(0);
const GATE: Pos = Pos { x: 8, y: 4 };

fn lane(x: u16) -> Pos {
    Pos { x, y: 4 }
}

fn corridor() -> World {
    let land = (1..=12).fold(Land::flat(16, 16).unwrap().with_tunnel(5, 3), |land, x| {
        land.with_tunnel(x, 4)
    });
    let mut w = World::new(land, 12);
    w.setup_tunnels(&[GATE]).unwrap();
    w
}

#[test]
fn sidestepping_in_a_tunnel_ignores_surface_traffic() {
    let mut w = corridor();
    let bay = Pos { x: 5, y: 3 };
    let surface = w.spawn(US, lane(5)).unwrap();
    let parked = w.spawn(US, bay).unwrap();
    let blocker = w.spawn_tunnel(US, lane(5)).unwrap();
    let unit = w.spawn_tunnel(US, lane(4)).unwrap();
    w.enable_fog().unwrap();
    w.issue(US, Command::Enter { unit, to: GATE }).unwrap();
    w.step().unwrap();
    assert_eq!(
        w.unit(blocker).unwrap().command(),
        Some(Command::Move {
            unit: blocker,
            to: bay
        })
    );
    for _ in 0..6 {
        w.step().unwrap();
    }
    assert_eq!(w.unit(surface).unwrap().pos(), lane(5));
    assert_eq!(w.unit(parked).unwrap().pos(), bay);
    assert_eq!(w.unit(blocker).unwrap().pos(), bay);
    let mover = w.unit(unit).unwrap();
    assert_eq!(
        (mover.layer(), mover.pos(), mover.command()),
        (Layer::Surface, GATE, None)
    );
}

#[test]
fn a_waiting_gate_order_retains_no_travel_progress() {
    let mut w = corridor();
    let unit = w.spawn(US, lane(7)).unwrap();
    let blocker = w.spawn_tunnel(US, GATE).unwrap();
    let mut profile = w.unit(unit).unwrap().combat;
    profile.travel = Travel::Vehicle { straight: 3 };
    w.set_initial_profile(unit, profile, 100).unwrap();
    let enter = Command::Enter { unit, to: GATE };
    w.issue(US, enter).unwrap();
    for _ in 0..5 {
        w.step().unwrap();
    }
    let mover = w.unit(unit).unwrap();
    assert_eq!(
        (mover.layer(), mover.pos(), mover.command()),
        (Layer::Surface, GATE, Some(enter))
    );
    assert_eq!(mover.travel_progress(), 0);
    let mut restored = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    for game in [&mut w, &mut restored] {
        game.issue(
            US,
            Command::Move {
                unit: blocker,
                to: lane(9),
            },
        )
        .unwrap();
        game.step().unwrap();
        let mover = game.unit(unit).unwrap();
        assert_eq!(
            (mover.layer(), mover.pos(), mover.command()),
            (Layer::Tunnel, GATE, None)
        );
        assert_eq!(mover.travel_progress(), 0);
    }
    assert_eq!(w.snapshot(), restored.snapshot());
}

#[test]
fn a_surface_route_cannot_cut_a_tunnel_corner() {
    let target = Pos { x: 6, y: 5 };
    let land = Land::flat(16, 16)
        .unwrap()
        .with_tunnel(5, 4)
        .with_tunnel(6, 5);
    let mut w = World::new(land, 12);
    w.setup_tunnels(&[lane(5)]).unwrap();
    let above = w.spawn(US, lane(5)).unwrap();
    let below = w.spawn_tunnel(US, lane(5)).unwrap();
    for unit in [above, below] {
        w.issue(US, Command::Move { unit, to: target }).unwrap();
    }
    w.step().unwrap();
    assert_eq!(w.unit(above).unwrap().pos(), target);
    assert_eq!(w.unit(below).unwrap().pos(), lane(5));
}

#[test]
fn tunnel_scouting_uses_independent_fog_cells_and_reservations() {
    let mut w = corridor();
    let marker = lane(12);
    w.spawn(US, marker).unwrap();
    let tunnel = w.spawn_tunnel(US, lane(1)).unwrap();
    w.enable_fog().unwrap();
    assert!(w.explored_on(US, Layer::Surface, marker));
    assert!(!w.explored_on(US, Layer::Tunnel, marker));
    assert_eq!(
        w.scout(w.unit(tunnel).unwrap(), Some(marker), &[]),
        Some(marker)
    );
}
