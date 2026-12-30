//! A working mine can pay for a tank after the builder reconnects the grid.
use super::*;
use crate::world::tests::builder_recipe;

const RED: Player = Player(0);
const BLUE: Player = Player(1);

fn p(x: u16, y: u16) -> Pos {
    Pos { x, y }
}

fn advance(w: &mut World, ticks: u8) {
    for _ in 0..ticks {
        assert!(!w.finished());
        w.step().unwrap();
    }
}

fn resume(w: &World) -> World {
    let bytes = w.snapshot();
    let loaded = World::restore(w.land().clone(), &bytes).unwrap();
    assert_eq!(loaded.snapshot(), bytes);
    loaded
}

fn build(w: &mut World, player: Player, unit: UnitId, building: Building, at: Pos) {
    w.issue(player, Command::Construct { unit, building, at })
        .unwrap();
    advance(w, 2);
}

fn travel(w: &mut World, player: Player, unit: UnitId, to: Pos) {
    w.issue(player, Command::Move { unit, to }).unwrap();
    advance(w, 12);
    assert_eq!(w.unit(unit).unwrap().pos(), to);
}

fn produce(w: &mut World, player: Player, at: Pos) {
    let unit = w.unit_at(at).unwrap().id();
    w.issue(player, Command::Produce { unit }).unwrap();
    advance(w, 2);
}

pub(super) fn opening(far: Building, ore: u8) -> World {
    // Both mines reach the one deposit. Either player can afford to arm
    // if they get there first. All buildings cost 100 and sell for 50.
    let land = Land::flat(16, 16).unwrap().with_deposit(5, 7, ore);
    let mut w = World::new(land, 12);
    let red = w.spawn(RED, p(4, 4)).unwrap();
    let blue = w.spawn(BLUE, p(4, 12)).unwrap();
    let mut recipe = builder_recipe();
    recipe.vehicle.price = 1200;
    w.set_builders(recipe).unwrap();
    for (player, unit, y) in [(RED, red, 4), (BLUE, blue, 12)] {
        for (kind, at) in [
            (Building::PowerPlant, p(3, y)),
            (Building::Factory, p(4, y - 1)),
            (Building::Mine, p(5, y - 1)),
            (Building::Base, p(5, y)),
            (Building::Refinery, p(5, y + 1)),
        ] {
            if kind != far {
                build(&mut w, player, unit, kind, at);
            }
        }
        if far == Building::Refinery {
            produce(&mut w, player, p(5, y));
        }
        travel(&mut w, player, unit, p(8, y));
        let at = if far == Building::PowerPlant {
            p(9, y - 1)
        } else {
            p(9, y)
        };
        build(&mut w, player, unit, far, at);
    }
    resume(&w)
}

fn sell(w: &mut World, sites: &[Pos]) {
    for &at in sites {
        let unit = w.unit_at(at).unwrap().id();
        w.issue(
            RED,
            Command::Sell {
                unit,
                enabled: true,
            },
        )
        .unwrap();
    }
    advance(w, sell::SALE_TICKS - 1);
    *w = resume(w);
    advance(w, 1);
}

fn harvest_and_launch(mut w: World) {
    assert_eq!(w.credits(RED), 900);
    let unit = w
        .units()
        .find(|u| u.player() == RED && u.is_carrier())
        .unwrap()
        .id();
    w.issue(RED, Command::Harvest { unit, at: p(5, 3) })
        .unwrap();
    advance(&mut w, 4);
    assert_eq!(w.income(RED), 150);
    sell(&mut w, &[p(5, 3), p(5, 4), p(5, 5)]);
    assert_eq!(w.credits(RED), 1200);
    produce(&mut w, RED, p(4, 3));
    assert_eq!(w.credits(RED), 0);
    assert!(
        resume(&w)
            .units()
            .any(|u| u.player() == RED && u.weapon_damage().is_some())
    );
}

#[test]
fn replacing_a_distant_base_or_refinery_can_fund_a_launch() {
    for far in [Building::Base, Building::Refinery] {
        let mut w = opening(far, 150);
        assert!(!w.powered(w.unit_at(p(9, 4)).unwrap().id()));
        assert!(w.can_arm(RED) && w.can_arm(BLUE));
        let builder = w.unit_at(p(8, 4)).unwrap().id();
        sell(&mut w, &[p(9, 4)]);
        travel(&mut w, RED, builder, p(4, 4));
        let near = if far == Building::Base {
            p(5, 4)
        } else {
            p(5, 5)
        };
        build(&mut w, RED, builder, far, near);
        assert!(w.powered(w.unit_at(near).unwrap().id()));
        if far == Building::Base {
            produce(&mut w, RED, near);
        }
        harvest_and_launch(w);
    }
}

#[test]
fn one_plant_move_reconnects_both_factory_and_refinery() {
    let mut w = opening(Building::PowerPlant, 150);
    let [factory, refinery, base, mine] =
        [p(4, 3), p(5, 5), p(5, 4), p(5, 3)].map(|at| w.unit_at(at).unwrap().id());
    assert!(w.powered(base) && w.powered(mine));
    assert!(!w.powered(factory) && !w.powered(refinery));
    assert!(w.can_arm(RED) && w.can_arm(BLUE));
    let builder = w.unit_at(p(8, 4)).unwrap().id();
    sell(&mut w, &[p(9, 3)]);
    travel(&mut w, RED, builder, p(4, 4));
    build(&mut w, RED, builder, Building::PowerPlant, p(3, 4));
    assert!(w.powered(factory) && w.powered(refinery));
    assert_eq!(w.credits(RED), 950);
    produce(&mut w, RED, p(5, 4));
    harvest_and_launch(w);
}

#[test]
fn relocation_requires_a_surviving_builder_and_the_full_rebuild_cost() {
    for far in [Building::Base, Building::Refinery, Building::PowerPlant] {
        let short = opening(far, 149);
        assert!(short.finished());
        assert_eq!(short.winner(), None);

        // Isolate the last two builder casualties with the full deposit intact.
        let mut lost = opening(far, 150);
        lost.units.retain(|_, unit| !unit.is_builder());
        let lost = resume(&lost);
        assert!(lost.finished());
        assert_eq!(lost.winner(), None);
    }
}
