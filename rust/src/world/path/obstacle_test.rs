//! Restore a partially visible mine reservation before choosing a route.
use crate::interchange::mission_with_orders;
use crate::land::Land;
use crate::mesh::Footprint;
use crate::session::Session;
use crate::turns::{Host, MachineId, OrderSource};
use crate::world::{Building, Command, Player, Pos, World, tests::builder_recipe};

#[test]
fn obstacle_interchange() {
    let (us, them, ally) = (Player(0), Player(1), Player(2));
    let mut w = World::new(Land::flat(32, 16).unwrap(), 12);
    let unit = w.spawn(us, Pos { x: 3, y: 7 }).unwrap();
    let enemy = w.spawn(them, Pos { x: 9, y: 9 }).unwrap();
    w.spawn(ally, Pos { x: 26, y: 14 }).unwrap();
    let mut recipe = builder_recipe();
    let mine = &mut recipe.buildings[Building::Mine as usize];
    mine.footprint = Footprint::decode(0xf000_0077).unwrap();
    mine.ticks = 20;
    w.set_builders(recipe).unwrap();
    let game = Session::new(w, 3)
        .unwrap()
        .with_teams(&[0, 1, 0])
        .unwrap()
        .with_fog()
        .unwrap();
    let at = Pos { x: 8, y: 9 };
    let to = Pos { x: 8, y: 10 };
    let travel = Command::Move { unit, to };
    let end = mission_with_orders(game, "obstacle", 5, |game| {
        let w = game.world();
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        let mut submit = |player: Player, command| {
            let seq = game.next_sequences()[usize::from(player.0)];
            let mut source = OrderSource::new(MachineId(player.0), seq).unwrap();
            assert!(host.submit(source.issue(command).unwrap()).unwrap());
        };
        match w.tick() {
            0 => submit(
                them,
                Command::Construct {
                    unit: enemy,
                    building: Building::Mine,
                    at,
                },
            ),
            5 => {
                let builder = w.unit(enemy).unwrap();
                assert_eq!(builder.construction(), Some((Building::Mine, at, 15)));
                for viewer in [us, ally] {
                    assert!(!w.visible_unit(viewer, builder));
                    assert!(!w.visible(viewer, at));
                    assert_eq!(w.visible_construction_tiles(viewer, builder).count(), 4);
                }
                // Both first steps are physically clear. With no reservation
                // we head east. Seeing only the west wing sends us south.
                let first_step = |cancel: bool| {
                    let mut trial = w.clone();
                    if cancel {
                        trial
                            .issue(them, Command::CancelConstruction { unit: enemy })
                            .unwrap();
                    }
                    trial.issue(us, travel).unwrap();
                    trial.step().unwrap();
                    trial.unit(unit).unwrap().pos()
                };
                assert_eq!(first_step(true), Pos { x: 4, y: 7 });
                assert_eq!(first_step(false), Pos { x: 3, y: 8 });
                submit(us, travel);
            }
            10 => {
                let mover = w.unit(unit).unwrap();
                assert_eq!(mover.pos(), Pos { x: 7, y: 10 });
                assert_eq!(mover.command(), Some(travel));
            }
            _ => {}
        }
        host.seal().unwrap()
    });
    let mover = end.world().unit(unit).unwrap();
    assert_eq!(mover.pos(), to);
    assert_eq!(mover.command(), None);
    assert_eq!(
        end.world().unit_at(at).unwrap().building(),
        Some(Building::Mine)
    );
}
