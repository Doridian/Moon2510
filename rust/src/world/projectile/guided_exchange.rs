//! A single guided shot follows an aircraft across a checkpoint after
//! the launcher stops. The units below both hover positions stay unharmed.
use crate::replay::Replay;
use crate::session::Session;
use crate::turns::{Host, MachineId, OrderSource};
use crate::world::*;
use std::{fs, io::Write};

const MID: u64 = 35;
const AIM: Pos = Pos { x: 12, y: 12 };
const DODGE: Pos = Pos { x: 12, y: 14 };

fn land() -> Land {
    Land::flat(32, 32).unwrap()
}

#[test]
fn guided_interchange() {
    let red = Player(0);
    let blue = Player(1);
    let mut w = World::new(land(), 12);
    let launcher = w
        .spawn_profile(red, Pos { x: 6, y: 12 }, Combat::STOCK, 100)
        .unwrap();
    let gun = Weapon {
        effect: Effect::GuidedAir,
        harm: 2,
        rounds: 1,
        damage: 100,
        delay: 20,
        range: 8.into(),
        burst_hold: Some(0),
        magazine: None,
    };
    w.configure_aviation(launcher, None, AirWeapon::Separate(gun))
        .unwrap();
    // Occupied ground slots prevent landing at either end of the maneuver.
    let ground = [AIM, DODGE].map(|at| w.spawn_profile(blue, at, Combat::STOCK, 100).unwrap());
    let hull = Combat {
        max_hp: 200,
        travel: Travel::Vehicle { straight: 2 },
        ..Combat::STOCK
    };
    let plane = w
        .spawn_profile(blue, Pos { x: 12, y: 13 }, hull, 100)
        .unwrap();
    w.configure_aviation(plane, Some(false), AirWeapon::None)
        .unwrap();
    let game = Session::new(w, 2).unwrap();
    let end = crate::interchange::mission_with_orders(game, "guided", MID, |g| {
        let w = g.world();
        let mut host = Host::resume(g.next_turn(), g.next_sequences()).unwrap();
        let mut submit = |player: Player, command| {
            let next = g.next_sequences()[usize::from(player.0)];
            let mut source = OrderSource::new(MachineId(player.0), next).unwrap();
            assert!(host.submit(source.issue(command).unwrap()).unwrap());
        };
        let target = w.unit(plane).unwrap();
        match w.tick() {
            0 => submit(
                blue,
                Command::Move {
                    unit: plane,
                    to: AIM,
                },
            ),
            10 => {
                assert!(target.in_flight());
                assert_eq!(target.pos(), AIM);
                submit(
                    red,
                    Command::Attack {
                        unit: launcher,
                        target: plane,
                    },
                );
            }
            15 => {
                assert!(
                    w.projectile_trails()
                        .map(|t| t.3)
                        .eq([ProjectileKind::Rocket])
                );
                assert_eq!(target.pos(), AIM);
                submit(red, Command::Stop { unit: launcher });
                submit(
                    blue,
                    Command::Move {
                        unit: plane,
                        to: DODGE,
                    },
                );
            }
            MID => {
                assert_eq!(w.unit(launcher).unwrap().command(), None);
                assert!(target.in_flight());
                assert_eq!(target.pos(), DODGE);
                assert_eq!(target.hp(), 200);
                assert!(
                    w.projectile_trails()
                        .map(|t| t.3)
                        .eq([ProjectileKind::Rocket])
                );
            }
            _ => {}
        }
        host.seal().unwrap()
    });
    let w = end.world();
    assert!(!w.finished());
    assert!(w.projectile_trails().next().is_none());
    let target = w.unit(plane).unwrap();
    assert!(target.in_flight());
    assert_eq!(target.pos(), DODGE);
    assert_eq!(target.hp(), 100);
    for id in ground {
        assert_eq!(w.unit(id).unwrap().hp(), Combat::STOCK.max_hp);
    }
}

#[test]
fn guided_interchange_native_recordings() {
    let Some(mut builds) = crate::interchange::native_outputs() else {
        return;
    };
    for _ in 0..builds.len() {
        let tape = fs::File::open(builds[0].join("guided.rec")).unwrap();
        let checkpoint = fs::read(builds[1].join("guided-mid.save")).unwrap();
        let reference = builds.last().unwrap();
        let (mut game, mut replay) = Replay::open(land(), tape).unwrap();
        let mut trace = Vec::new();
        let mut resumed = false;
        while let Some(ticks) = replay.advance(&mut game).unwrap() {
            for tick in ticks {
                writeln!(trace, "{tick}").unwrap();
            }
            if game.world().tick() == MID {
                assert_eq!(game.save(), checkpoint);
                game = Session::restore(land(), &checkpoint).unwrap();
                assert_eq!(game.world().projectile_trails().count(), 1);
                resumed = true;
            }
        }
        assert!(resumed);
        assert_eq!(
            game.save(),
            fs::read(reference.join("guided.save")).unwrap()
        );
        assert_eq!(trace, fs::read(reference.join("guided.txt")).unwrap());
        builds.rotate_left(1);
    }
}
