//! The recording spans the shaft order and the actual timer-triggered wave.
//! A gun destroyed after the checkpoint must still damage the surface.
use super::*;
use crate::interchange::quake_land;
use crate::replay::{self, Recorder};
use crate::session::Session;
use crate::turns::{MachineId, OrderSource, Turn};
use crate::world::{Command, Magazine, Product, Travel, Weapon};
use std::io::Write;

fn turn(game: &Session, input: Option<Command>) -> Turn<Command> {
    let mut source = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
    Turn {
        number: game.next_turn(),
        orders: input
            .into_iter()
            .map(|c| source.issue(c).unwrap())
            .collect(),
    }
}

#[test]
#[ignore = "native interchange plays 25,100 ticks"]
fn quake_interchange() {
    let land = quake_land();
    let mut w = World::new(land.clone(), 12);
    let lane = |x| Pos { x, y: 8 };
    let gate = lane(5);
    let tank = w.spawn(Player(1), lane(4)).unwrap();
    let factory = w.spawn_factory(Player(1), lane(7)).unwrap();
    let guard = w.spawn(Player(0), lane(14)).unwrap();
    let profile = w.unit(guard).unwrap().combat;
    let builder = w.setup_shaft(Pos { x: 5, y: 7 }, profile).unwrap();
    let defender = Combat {
        weapon: Some(Weapon {
            rounds: 1,
            damage: 100,
            range: 8.into(),
            delay: 5,
            effect: crate::world::Effect::Direct,
            burst_hold: None,
            magazine: None,
            harm: 2,
        }),
        ..profile
    };
    w.set_initial_profile(tank, defender, 100).unwrap();
    let gun = Combat {
        travel: Travel::Vehicle { straight: 13 },
        weapon: Some(Weapon {
            rounds: 1,
            damage: 40,
            range: WeaponRange::from_parameters(5, true).unwrap(),
            delay: 40,
            effect: crate::world::Effect::Direct,
            burst_hold: Some(0),
            magazine: Some(Magazine {
                capacity: 5,
                cost: 1,
                period: 101,
            }),
            harm: 2,
        }),
        ..profile
    };
    let mut game = Session::new(w, 2).unwrap();
    game.start_defense(
        tank,
        Pos { x: 10, y: 2 },
        Pos { x: 11, y: 2 },
        [defender; 3],
        Product {
            combat: defender,
            price: 100,
            ticks: 20,
        },
    )
    .unwrap();
    game.setup_quake(lane(11), lane(8), [gun, defender])
        .unwrap();
    let mut game = game.with_fog().unwrap();
    let start = ARRIVAL - u64::from(World::SHAFT_TICKS) - 5;
    let mut trace = Vec::new();
    while game.world().tick() < start {
        trace.extend(game.advance(turn(&game, None)).unwrap());
    }
    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    let mut mid = None;
    let mut victim = None;
    while game.world().tick() < ARRIVAL + 100 {
        let w = game.world();
        let input = match w.tick() {
            t if t == start => Some(Command::Shaft {
                unit: builder,
                at: gate,
            }),
            t if t == ARRIVAL - 5 => {
                assert!(w.gates().any(|p| p == gate));
                Some(Command::Enter {
                    unit: tank,
                    to: gate,
                })
            }
            t if t == ARRIVAL + 5 => {
                assert_eq!(w.unit(tank).unwrap().layer(), Layer::Tunnel);
                assert_eq!(w.unit(factory).unwrap().hp(), 200);
                let q = w.quake.unwrap();
                let g = q.guns[1].unwrap();
                assert_eq!(g.blast, Some((lane(10), 5)));
                victim = Some(g.id);
                mid = Some(game.save());
                game = Session::restore(land.clone(), mid.as_ref().unwrap()).unwrap();
                assert_eq!(&game.save(), mid.as_ref().unwrap());
                Some(Command::Attack {
                    unit: tank,
                    target: g.id,
                })
            }
            t if t == ARRIVAL + 10 => {
                assert!(w.unit(victim.unwrap()).is_none());
                assert_eq!(w.unit(factory).unwrap().hp(), 200);
                None
            }
            t if t == ARRIVAL + 20 => {
                // The gun at x=10 delivers 16 posthumously and x=11 delivers 8.
                assert_eq!(w.unit(factory).unwrap().hp(), 176);
                None
            }
            _ => None,
        };
        let orders = turn(&game, input);
        let ticks = game.advance(orders.clone()).unwrap();
        tape.record(&orders, &ticks).unwrap();
        trace.extend(ticks);
    }
    let saved = game.save();
    assert_eq!(
        Session::restore(land.clone(), &saved).unwrap().save(),
        saved
    );
    let recording = tape.finish().unwrap();
    let mut replayed = Vec::new();
    let end = replay::play(land, &recording[..], |tick| replayed.push(tick)).unwrap();
    assert_eq!(replayed, trace[start as usize..]);
    assert_eq!(end.save(), saved);

    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let mut log = Vec::new();
        for tick in trace {
            writeln!(log, "{tick}").unwrap();
        }
        for (name, bytes) in [
            ("quake.txt", log),
            ("quake.rec", recording),
            ("quake-mid.save", mid.unwrap()),
            ("quake.save", saved),
        ] {
            std::fs::File::create_new(std::path::Path::new(&dir).join(name))
                .unwrap()
                .write_all(&bytes)
                .unwrap();
        }
    }
}
