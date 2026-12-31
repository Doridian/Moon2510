use super::*;
use crate::session::Session;
use crate::turns::{Host, MachineId, OrderSource};
use GridKind::{EdPlant, EdSupply, EdTower, UcsPlant, UcsSupply};

const RED: Player = Player(0);
const BLUE: Player = Player(1);

fn site(kind: GridKind) -> GridSite {
    GridSite {
        kind,
        footprint: kind.footprint(64).unwrap(),
        parent: None,
    }
}

fn combat() -> Combat {
    Combat {
        weapon: Some(Weapon {
            damage: 30,
            range: 8.into(),
            delay: 20,
            effect: Effect::Traced,
            burst_hold: Some(0),
            ..Weapon::test_gun()
        }),
        ..Combat::STOCK
    }
}

fn place(w: &mut World, owner: Player, kind: GridKind, x: u16, y: u16) -> UnitId {
    let profile = if kind == EdTower {
        combat()
    } else {
        Combat::STOCK
    };
    w.spawn_grid_site(owner, Pos { x, y }, site(kind), profile, 100)
        .unwrap()
}

fn opening() -> World {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    w.spawn_profile(RED, Pos { x: 3, y: 14 }, combat(), 100)
        .unwrap();
    w.spawn_profile(BLUE, Pos { x: 8, y: 9 }, Combat::STOCK, 100)
        .unwrap();
    w
}

fn power(unit: UnitId, enabled: bool) -> Command {
    Command::Power { unit, enabled }
}

fn restore(w: &World) -> World {
    let save = w.snapshot();
    let copy = World::restore(w.land().clone(), &save).unwrap();
    assert_eq!(copy.snapshot(), save);
    copy
}

#[test]
fn tower_interchange_depots() {
    let mut w = opening();
    let target = w.unit_at(Pos { x: 8, y: 9 }).unwrap().id();
    // The four earlier consumers take all 200 power. Freeing one lets
    // the gun fire, then restoring its load cuts power during reload.
    place(&mut w, RED, EdPlant, 5, 5);
    let red = place(&mut w, RED, EdSupply, 1, 1);
    for (x, y) in [(1, 5), (1, 9), (5, 1)] {
        place(&mut w, RED, EdSupply, x, y);
    }
    let gun = place(&mut w, RED, EdTower, 5, 9);
    place(&mut w, BLUE, UcsPlant, 11, 1);
    let blue = place(&mut w, BLUE, UcsSupply, 11, 5);
    let initial = w.clone();
    let game = Session::new(w, 2).unwrap().with_fog().unwrap();
    let end = crate::interchange::mission_with_orders(game, "depots", 10, |game| {
        let w = game.world();
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        assert!(w.matches_skirmish_placements(&initial));
        assert_eq!(w.powered(gun), w.tick() == 10);
        assert_eq!(w.units[&target].hp(), if w.tick() < 10 { 100 } else { 70 });
        if w.tick() == 10 {
            assert_eq!(w.units[&gun].reload_ticks(), 16);
            assert_eq!(w.units[&gun].placed_ammo(), Some((99, 100)));
        }
        for (owner, id) in [(RED, red), (BLUE, blue)] {
            let center = &w.units[&id];
            assert!(center.is_supply_center());
            assert!(w.can_switch_power(id));
            assert_eq!(w.power_enabled(id), w.tick() != 10);
            assert_eq!(w.powered(id), w.tick() != 10);
            if matches!(w.tick(), 5 | 10) {
                let mut source = OrderSource::new(
                    MachineId(owner.0),
                    game.next_sequences()[usize::from(owner.0)],
                )
                .unwrap();
                let command = source.issue(power(id, w.tick() == 10)).unwrap();
                assert!(host.submit(command).unwrap());
            }
        }
        host.seal().unwrap()
    });
    let w = restore(end.world());
    assert!(w.powered(red) && w.powered(blue) && !w.powered(gun));
    assert_eq!(w.units[&target].hp(), 70);
}

#[test]
fn depots_refuse_weapons_parent_links_sales_and_foreign_switches() {
    for kind in [EdSupply, UcsSupply] {
        assert_eq!((kind.guns(), kind.demand()), (0, 50));
        assert!(!site(kind).valid(combat()));
        assert!(
            !GridSite {
                parent: Some(Pos { x: 1, y: 1 }),
                ..site(kind)
            }
            .valid(Combat::STOCK)
        );
        let mut w = opening();
        let plant = place(
            &mut w,
            RED,
            if kind.ed() { UcsPlant } else { EdPlant },
            1,
            1,
        );
        let unit = place(&mut w, RED, kind, 5, 1);
        assert!(w.power_enabled(unit) && !w.powered(unit));
        assert!(!w.units[&plant].is_supply_center());
        assert_eq!(w.sale_price(unit), None);
        let before = w.snapshot();
        assert_eq!(w.issue(RED, power(plant, false)), Err(Error::WrongUnitType));
        assert_eq!(w.issue(BLUE, power(unit, false)), Err(Error::WrongOwner));
        assert_eq!(
            w.issue(
                RED,
                Command::Sell {
                    unit,
                    enabled: true
                }
            ),
            Err(Error::WrongUnitType)
        );
        assert_eq!(w.snapshot(), before);
        w.issue(RED, power(unit, false)).unwrap();
        let mut forged = restore(&w);
        forged.units.get_mut(&unit).unwrap().sell_ticks = crate::world::sell::SALE_TICKS;
        assert!(World::restore(w.land().clone(), &forged.snapshot()).is_err());
    }
}

#[test]
fn lc_supply_shares_the_solar_budget_in_id_order_across_restore() {
    let mut w = opening();
    let depot = LcSite {
        footprint: Footprint::decode(0xccc0).unwrap(),
        kind: 8,
        guns: 0,
        generation: 0,
        demand: 50,
        panels: 0,
        battery_room: 0,
        loading_ticks: 0,
        sale_ticks: 0,
    };
    let controller = LcSite {
        footprint: Footprint::decode(0xc000).unwrap(),
        kind: 2,
        panels: 1,
        demand: 0,
        ..depot
    };
    let panel = LcSite {
        footprint: Footprint::SINGLE,
        kind: 23,
        generation: 50,
        demand: 0,
        ..depot
    };
    let mut spawn = |x, site| {
        w.spawn_lc_site(RED, Pos { x, y: 3 }, site, Combat::STOCK, 100)
            .unwrap()
    };
    let first = spawn(1, depot);
    let second = spawn(5, depot);
    let control = spawn(9, controller);
    spawn(13, panel);
    assert!(w.units[&first].is_supply_center());
    assert!(!w.units[&control].is_supply_center());
    assert!(w.powered(first) && !w.powered(second));
    w.issue(RED, power(first, false)).unwrap();
    let mut w = restore(&w);
    assert!(!w.powered(first) && w.powered(second));
    assert_eq!(w.sale_price(first), None);
    w.issue(RED, power(first, true)).unwrap();
    assert!(w.powered(first) && !w.powered(second));
}
