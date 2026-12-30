use super::*;
use crate::interchange::{mission_with_orders, quake_land};
use crate::session::Session;
use crate::turns::{MachineId, OrderSource, Turn};

const PILOT: Player = Player(0);
const UCS: Player = Player(1);
const ENTRY: Pos = Pos { x: 12, y: 12 };
const TARGET: Pos = Pos { x: 8, y: 5 };
const START: u64 = FIRST * WAVE_INTERVAL;

fn game() -> Session {
    let mut w = World::new(quake_land(), 12);
    let cannon = Weapon {
        rounds: 1,
        damage: 5,
        range: 16.into(),
        delay: 7,
        effect: crate::world::Effect::Direct,
        burst_hold: None,
        magazine: None,
        harm: 2,
    };
    let escort = Combat {
        max_hp: 900,
        weapon: Some(cannon),
        travel: Travel::Vehicle { straight: 4 },
        ..Combat::STOCK
    };
    let missile = Weapon {
        rounds: 3,
        damage: 60,
        delay: 26,
        effect: crate::world::Effect::Direct,
        burst_hold: Some(0),
        ..cannon
    };
    let bomber = Combat {
        max_hp: 700,
        travel: Travel::Vehicle { straight: 10 },
        ..escort
    };
    for x in 1..=ESCORTS as u16 {
        let id = w.spawn_profile(UCS, Pos { x, y: 1 }, escort, 100).unwrap();
        w.configure_aviation(id, None, AirWeapon::Separate(missile))
            .unwrap();
    }
    w.spawn_profile(PILOT, Pos { x: 3, y: 12 }, escort, 100)
        .unwrap();
    w.setup_shaft(Pos { x: 5, y: 7 }, Combat::STOCK).unwrap();
    w.defense_air = Some(Cover {
        escort,
        missile,
        waves: [Wave::default(); 4],
    });
    let mut game = Session::new(w, 2).unwrap();
    game.start_defense(
        UnitId::new(1).unwrap(),
        ENTRY,
        TARGET,
        [escort, bomber, escort],
        Product {
            combat: escort,
            price: 100,
            ticks: 20,
        },
    )
    .unwrap();
    game
}

fn turn(game: &Session) -> Turn<Command> {
    let w = game.world();
    let mut source = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
    let attack = if w.tick() == START {
        Some(Command::Attack {
            unit: UnitId::new(1).unwrap(),
            target: w.units().find(|u| u.airborne()).unwrap().id(),
        })
    } else {
        None
    };
    Turn {
        number: game.next_turn(),
        orders: attack
            .into_iter()
            .map(|c| source.issue(c).unwrap())
            .collect(),
    }
}

#[test]
#[ignore = "native interchange plays through the first bomber wave"]
fn bomber_interchange() {
    let end = mission_with_orders(game(), "bombers", START + 5, turn);
    let w = end.world();
    assert_eq!(w.units().filter(|u| u.is_aircraft()).count(), 3);
    assert!(w.units().filter(|u| u.is_aircraft()).all(Unit::in_flight));
    let unit = w.unit(UnitId::new(1).unwrap()).unwrap();
    assert_eq!(unit.reload_ticks(), 0);
    assert!(w.units().any(|u| u.in_flight() && u.hp() < u.max_hp()));
}

#[test]
fn bombers_and_launchers_are_bound_to_the_issued_units() {
    let mut w = game().world().clone();
    let tank = UnitId::new(1).unwrap();
    let invalid = |w: &World| assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
    let mut bad = w.clone();
    bad.units.get_mut(&tank).unwrap().air = AirDefense::default();
    invalid(&bad);
    w.tick = START - 1;
    let old = w.last_id;
    w.send_wave(ENTRY, TARGET, &[0, 1, 0]);
    let cruiser = UnitId::new(old + 1).unwrap();
    let bomber = UnitId::new(old + 2).unwrap();
    invalid(&w);
    w.step().unwrap();
    let mut bad = w.clone();
    bad.units.get_mut(&bomber).unwrap().flight = Some(Flight::cruising());
    invalid(&bad);
    let mut bad = w.clone();
    bad.units.get_mut(&cruiser).unwrap().air.weapon = AirWeapon::Shared;
    invalid(&bad);
    let mut bad = w.clone();
    bad.units.get_mut(&bomber).unwrap().flight = None;
    invalid(&bad);
    let mut bad = w.clone();
    bad.defense_air.as_mut().unwrap().waves[0].previous = u32::MAX;
    invalid(&bad);
    w.issue(
        UCS,
        Command::Attack {
            unit: tank,
            target: bomber,
        },
    )
    .unwrap();
    for _ in 0..12 {
        let bytes = w.snapshot();
        let mut other = World::restore(w.land().clone(), &bytes).unwrap();
        w.step().unwrap();
        other.step().unwrap();
        assert_eq!(w.snapshot(), other.snapshot());
    }
    assert!(w.unit(bomber).unwrap().in_flight());
    assert!(w.unit(bomber).unwrap().hp() < 700);
    assert!(w.unit(tank).unwrap().anti_air_reload().unwrap() > 0);
}
