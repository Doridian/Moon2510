use super::*;
use crate::interchange::tunnel_land;
use crate::replay::{self, Recorder};
use crate::session::Session;
use crate::turns::{Host, MachineId, OrderSource};
use std::io::Write;

#[test]
fn tunnel_interchange() {
    let land = tunnel_land();
    let mut w = World::new(land.clone(), 12);
    let lane = |x| Pos { x, y: 14 };
    let gate = lane(12);
    w.setup_tunnels(&[gate]).unwrap();
    let red = w.spawn(Player(0), lane(10)).unwrap();
    let blue = w.spawn_tunnel(Player(1), lane(14)).unwrap();
    for id in [red, blue] {
        let mut profile = w.unit(id).unwrap().combat;
        profile.weapon = Some(Weapon::test_gun());
        profile.travel = Travel::Vehicle { straight: 2 };
        w.set_initial_profile(id, profile, 100).unwrap();
    }
    let mut game = Session::new(w, 2).unwrap().with_fog().unwrap();
    let mut recorder = Recorder::start(Vec::new(), &game).unwrap();
    let mut mid = None;
    let mut trace = Vec::new();
    let enter = |unit| Command::Enter { unit, to: gate };
    let walk = |unit, x| Command::Move { unit, to: lane(x) };
    for tick in (0..25).step_by(5) {
        let w = game.world();
        assert_eq!(w.tick(), tick);
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        let mut submit = |slot: u8, command| {
            let mut src =
                OrderSource::new(MachineId(slot), game.next_sequences()[usize::from(slot)])
                    .unwrap();
            host.submit(src.issue(command).unwrap()).unwrap();
        };
        match tick {
            0 => {
                submit(1, enter(blue));
                submit(0, enter(red));
            }
            5 => {
                // Restoring simultaneous arrivals must preserve both orders.
                for (id, layer) in [(red, Layer::Surface), (blue, Layer::Tunnel)] {
                    let u = w.unit(id).unwrap();
                    assert_eq!((u.pos(), u.layer()), (gate, layer));
                    assert_eq!(u.command(), Some(enter(id)));
                    assert_eq!(u.travel_progress(), 0);
                }
                submit(0, walk(red, 10));
            }
            10 => {
                assert_eq!(w.unit_at_on(Layer::Surface, gate).unwrap().id(), blue);
                assert!(w.unit_at_on(Layer::Tunnel, gate).is_none());
                assert_eq!(w.unit(blue).unwrap().command(), None);
                submit(1, walk(blue, 14));
                submit(0, enter(red));
            }
            15 => {}
            20 => {
                assert_eq!(w.unit_at_on(Layer::Tunnel, gate).unwrap().id(), red);
                submit(0, walk(red, 14));
            }
            _ => unreachable!(),
        }
        let turn = host.seal().unwrap();
        let ticks = game.advance(turn.clone()).unwrap();
        recorder.record(&turn, &ticks).unwrap();
        trace.extend(ticks);
        if tick == 0 {
            let bytes = game.save();
            game = Session::restore(land.clone(), &bytes).unwrap();
            assert_eq!(game.save(), bytes);
            mid = Some(bytes);
        }
    }
    // Both are parked on the same coordinates again, now on opposite layers.
    for (id, layer) in [(red, Layer::Tunnel), (blue, Layer::Surface)] {
        let u = game.world().unit_at_on(layer, lane(14)).unwrap();
        assert_eq!((u.id(), u.command()), (id, None));
    }
    let final_save = game.save();
    assert_eq!(
        Session::restore(land.clone(), &final_save).unwrap().save(),
        final_save
    );
    let recording = recorder.finish().unwrap();
    let mut replayed = Vec::new();
    let end = replay::play(land, &recording[..], |tick| replayed.push(tick)).unwrap();
    assert_eq!(replayed, trace);
    assert_eq!(end.save(), final_save);
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let mut log = Vec::new();
        for tick in trace {
            writeln!(log, "{tick}").unwrap();
        }
        for (name, bytes) in [
            ("tunnel.txt", log),
            ("tunnel.rec", recording),
            ("tunnel-mid.save", mid.unwrap()),
            ("tunnel.save", final_save),
        ] {
            std::fs::File::create_new(std::path::Path::new(&dir).join(name))
                .unwrap()
                .write_all(&bytes)
                .unwrap();
        }
    }
}
