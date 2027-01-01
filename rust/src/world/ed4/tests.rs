use super::*;
use crate::objective::Objective;
use crate::replay::{self, Recorder};
use crate::session::Session;
use crate::turns::{MachineId, OrderSource, Turn};
use std::io::Write;

const ED: Player = Player(1);

fn opening() -> Session {
    setup(false)
}

fn setup(blocked: bool) -> Session {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let stock = Combat {
        max_hp: 1000,
        sight: 5,
        armor: 0,
        max_temperature: 0,
        electronics: None,
        shield: None,
        travel: Travel::Instant,
        weapon: None,
    };
    let armed = Combat {
        weapon: Some(Weapon {
            rounds: 1,
            damage: 10,
            range: 3.into(),
            delay: 5,
            harm: 2,
            effect: crate::world::Effect::Direct,
            burst_hold: None,
            magazine: None,
        }),
        ..stock
    };
    let plan = |k| Plan {
        footprint: Footprint::SINGLE,
        combat: stock,
        price: 250,
        ticks: 10,
        demand: u16::from(k != Building::PowerPlant),
    };
    let recipe = Recipe {
        buildings: Building::ALL.map(plan),
        vehicle: Product {
            combat: armed,
            price: 250,
            ticks: 15,
        },
        carrier: Product {
            combat: stock,
            price: 150,
            ticks: 10,
        },
        capacity: 2,
        reach: 6,
    };
    let flank = Pos { x: 14, y: 14 };
    w.outpost(Pos { x: 14, y: 12 }, false, Footprint::SINGLE)
        .unwrap();
    if blocked {
        for p in production::exits(Footprint::SINGLE, Pos { x: 2, y: 2 }) {
            w.outpost(p, false, Footprint::SINGLE).unwrap();
        }
    }
    for (x, y, mask, kind) in [
        (2, 2, 0x8000, None),
        (4, 4, 0x8000, Some(Building::PowerPlant)),
        (5, 3, 0xc000, Some(Building::Base)),
        (3, 5, 0x8800, Some(Building::Base)),
    ] {
        w.ed4_facility(Pos { x, y }, kind, stock, Footprint::decode(mask).unwrap())
            .unwrap();
    }
    let id = w.spawn(ED, Pos { x: 7, y: 7 }).unwrap();
    w.set_initial_profile(id, stock, 100).unwrap();
    let mut points = [flank; 10];
    points[7] = Pos { x: 10, y: 9 };
    let jet = Combat {
        travel: Travel::vehicle(3),
        ..armed
    };
    Session::start_ed4(w, recipe, [armed, jet], id, points)
        .unwrap()
        .with_fog()
        .unwrap()
}

fn orders(g: &Session) -> Turn<Command> {
    let w = g.world();
    let mut src = OrderSource::new(MachineId(1), g.next_sequences()[1]).unwrap();
    let t = w.tick();
    let mut commands = Vec::new();
    if t == 0 || t == 40 {
        commands.extend(
            w.units()
                .filter(|u| u.production().is_some() && u.is_factory() == (t == 40))
                .map(|u| Command::Produce { unit: u.id() }),
        );
    }
    if let Some(&(x, y, building)) = [
        (6, 7, Building::Factory),
        (7, 6, Building::Factory),
        (8, 7, Building::PowerPlant),
        (7, 8, Building::PowerPlant),
    ]
    .get((t / 10) as usize)
    .filter(|_| t.is_multiple_of(10))
    {
        commands.push(Command::Construct {
            unit: w.constructor_id.unwrap(),
            at: Pos { x, y },
            building,
        });
    }
    Turn {
        number: g.next_turn(),
        orders: commands
            .into_iter()
            .map(|c| src.issue(c).unwrap())
            .collect(),
    }
}

fn reload(g: &Session) -> Session {
    let restored = Session::restore(g.world().land().clone(), &g.save()).unwrap();
    assert!(g.save() == restored.save());
    restored
}

#[test]
fn concurrent_production_checks_each_queue_and_initial_identity() {
    let mut g = opening();
    g.advance(orders(&g)).unwrap();
    let mut w = reload(&g).world().clone();
    let invalid = |v: &World| assert!(World::restore(v.land().clone(), &v.snapshot()).is_err());
    let start = w.opening.unwrap();
    w.opening.as_mut().unwrap().support[0] = start.sites[0].0.get();
    invalid(&w);
    w.opening = Some(start);
    let base = start.sites[2].0;
    assert_eq!(w.unit(base).unwrap().production(), Some((1, 5)));
    w.opening.as_mut().unwrap().sites[2] = start.sites[3];
    invalid(&w);
    w.opening = Some(start);
    w.accounts[1].production[1].paid -= 1;
    w.credits[1] += 150;
    invalid(&w);
    w = g.world().clone();
    w.units
        .get_mut(&base)
        .unwrap()
        .producer_mut()
        .unwrap()
        .1
        .remaining = 0;
    invalid(&w);
    w = g.world().clone();
    w.units.remove(&base);
    // A paid order is cancelled if its base is destroyed.
    assert!(World::restore(w.land().clone(), &w.snapshot()).is_ok());
    w.accounts[1].production[1].paid += 5;
    w.credits[1] -= 750;
    invalid(&w);
}

#[test]
#[ignore = "extended cross-platform ED4 wave test"]
fn expansion_interchange() {
    let mut g = opening();
    let mut tape = Recorder::start(Vec::new(), &g).unwrap();
    let mut mid = None;
    let mut log = Vec::new();
    while g.world().tick() < 10540 {
        let w = g.world();
        match w.tick() {
            5 | 45 => {
                let concurrent = w
                    .units()
                    .filter(|u| u.production().is_some_and(|(n, _)| n > 0))
                    .count();
                assert_eq!(concurrent, 2);
                g = reload(&g);
            }
            10 => assert_eq!(w.units().filter(|u| u.is_carrier()).count(), 2),
            20 => assert!(
                w.units()
                    .filter(|u| u.is_factory())
                    .all(|u| !w.powered(u.id()))
            ),
            55 => assert_eq!(w.armed_count(ED), 2),
            530 => assert!(matches!(g.objective(),Objective::Ed4(e) if e.goals()==[1,0])),
            10525 => g = reload(&g),
            10530 => {
                assert_eq!(w.armed_count(Player(0)), 4);
                assert!(matches!(g.objective(),Objective::Ed4(e) if e.target().is_some()));
                let jets = w.units().filter(|u| u.is_aircraft()).collect::<Vec<_>>();
                assert_eq!(jets.len(), 2);
                assert!(
                    jets.iter()
                        .all(|u| u.altitude() == 1 && u.anti_air_damage() == u.weapon_damage())
                );
                assert!(!w.valid_ed4_arrivals(None));
                assert!(!w.valid_ed4_arrivals(Some(10531)));
                let gun = w
                    .units()
                    .find(|u| u.player() == ED && u.can_attack_ground())
                    .unwrap();
                assert!(!gun.can_attack(jets[0]));
                for id in [gun.id(), jets[0].id()] {
                    let mut forged = w.clone();
                    let mount = &mut forged.units.get_mut(&id).unwrap().air.weapon;
                    *mount = if id == gun.id() {
                        AirWeapon::Shared
                    } else {
                        AirWeapon::None
                    };
                    assert!(World::restore(w.land().clone(), &forged.snapshot()).is_err());
                }
                mid = Some(g.save());
                g = reload(&g);
            }
            _ => (),
        }
        let frame = orders(&g);
        let ticks = g.advance(frame.clone()).unwrap();
        tape.record(&frame, &ticks).unwrap();
        for t in ticks {
            writeln!(&mut log, "{t}").unwrap();
        }
    }
    let recording = tape.finish().unwrap();
    let saved = reload(&g).save();
    let played = replay::play(g.world().land().clone(), &recording[..], |_| ()).unwrap();
    assert!(played.save() == saved);
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        for (name, bytes) in [
            ("expansion.rec", recording),
            ("expansion.txt", log),
            ("expansion-mid.save", mid.unwrap()),
            ("expansion.save", saved),
        ] {
            std::fs::File::create_new(std::path::Path::new(&dir).join(name))
                .unwrap()
                .write_all(&bytes)
                .unwrap();
        }
    }
}

#[test]
fn cargo_interchange() {
    let game = opening().with_ed4_manifest(5_000, 2).unwrap();
    assert_eq!(game.world().ed4_carriers_in_transit(), 2);
    assert_eq!(game.world().ed4_in_transit(), 5_000);
    let end = crate::interchange::mission_with_orders(game, "cargo", 50, |g| {
        let mut turn = Turn {
            number: g.next_turn(),
            orders: Vec::new(),
        };
        if g.world().tick() == 60 {
            assert_eq!(g.world().credits(ED), 20_000);
            assert_eq!(g.world().ed4_carriers_in_transit(), 1);
            assert!(g.world().ed4_carrier_id(0).is_none());
            assert!(g.world().ed4_carrier_id(1).is_some());
            reload(g);
            let unit = g.world().opening.unwrap().sites[2].0;
            let mut source = OrderSource::new(MachineId(1), g.next_sequences()[1]).unwrap();
            turn.orders
                .push(source.issue(Command::Produce { unit }).unwrap());
        }
        turn
    });
    let w = end.world();
    assert_eq!(w.credits(ED), 20_000 - 150);
    assert_eq!(w.units().filter(|u| u.is_carrier()).count(), 3);
    assert_eq!(w.ed4_carriers(), 2);
    assert_eq!(w.ed4_carriers_in_transit(), 0);
    assert!(w.ed4_carrier_id(0).unwrap() > w.ed4_carrier_id(1).unwrap());
    assert!(w.ed4_carrier_id(2).is_none());
    assert_eq!(w.accounts[1].production[1].launched, 1);
    assert_eq!(w.credits(Player(0)), 500_000);
    assert_eq!(w.ed4_cargo(), 5_000);
    assert_eq!(w.ed4_in_transit(), 0);
    assert!(reload(&end).with_ed4_cargo(1).is_err());
}

#[test]
fn cargo_requires_one_launch_and_one_matching_credit() {
    for n in [0, 5001, u32::MAX] {
        assert!(opening().with_ed4_cargo(n).is_err());
    }
    let generic = World::new(Land::flat(16, 16).unwrap(), 1);
    assert!(Session::new(generic, 2).unwrap().with_ed4_cargo(1).is_err());
    let mut late = opening();
    late.advance(orders(&late)).unwrap();
    assert!(late.with_ed4_cargo(5000).is_err());
    let game = opening().with_ed4_cargo(1).unwrap();
    assert!(reload(&game).with_ed4_cargo(2).is_err());
    let mut w = game.world().clone();
    for _ in 1..TRAVEL {
        w.step().unwrap();
    }
    assert_eq!(w.credits(ED), 15_000);
    let restore = |w: &World| World::restore(w.land().clone(), &w.snapshot());
    let mut forged = w.clone();
    forged.opening.as_mut().unwrap().cargo = 5001;
    assert!(restore(&forged).is_err());
    forged = w.clone();
    forged.credits[1] += 1;
    assert!(restore(&forged).is_err());
    forged.opening.as_mut().unwrap().receipt = w.tick();
    assert!(restore(&forged).is_err());
    w = restore(&w).unwrap();
    w.step().unwrap();
    assert_eq!(w.credits(ED), 15_001);
    w = restore(&w).unwrap();
    w.step().unwrap();
    assert_eq!(w.credits(ED), 15_001);
    w.credits[1] += 1;
    assert!(restore(&w).is_err());
    w.credits[1] -= 2;
    w.opening.as_mut().unwrap().receipt = 0;
    assert!(restore(&w).unwrap().missed_ed4_unload());
}

// Only a decided mission can have missed a landing. While it is still being
// played, such a save has been tampered with.
#[test]
fn an_undecided_mission_cannot_have_missed_its_cargo() {
    let mut game = opening().with_ed4_cargo(1).unwrap();
    while game.world().tick() <= TRAVEL {
        let mut turns =
            crate::turns::Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        game.advance(turns.seal().unwrap()).unwrap();
    }
    assert!(!game.objective().finished(game.world()));
    let save = game.save();
    let snapshot = game.world().snapshot();
    let with = |w: &World| {
        let mut bytes = save[..save.len() - 8 - snapshot.len()].to_vec();
        bytes.extend(w.snapshot());
        bytes.extend(crate::session::checksum(&bytes).to_le_bytes());
        Session::restore(w.land().clone(), &bytes)
    };
    let mut w = game.world().clone();
    assert!(with(&w).is_ok());
    w.credits[1] -= 1;
    w.opening.as_mut().unwrap().receipt = 0;
    let error = with(&w).err().unwrap().to_string();
    assert!(World::restore(w.land().clone(), &w.snapshot()).is_ok());
    assert!(!error.is_empty());
}

#[test]
fn blocked_shipment_retries_and_destroyed_pad_retains_cargo() {
    let game = setup(true).with_ed4_cargo(4321).unwrap();
    let mut w = game.world().clone();
    for _ in 0..TRAVEL {
        w.step().unwrap();
    }
    let mut forged = w.clone();
    forged.opening.as_mut().unwrap().receipt = w.tick();
    forged.credits[1] += 4321;
    assert!(World::restore(w.land().clone(), &forged.snapshot()).is_err());
    let mut lost = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    let pad = w.opening.unwrap().sites[0].0;
    lost.units.remove(&pad);
    let wall = w.unit_at(Pos { x: 2, y: 1 }).unwrap().id();
    for state in [&mut lost, &mut w] {
        assert_eq!(state.ed4_in_transit(), 4321);
        assert_eq!(state.credits(ED), 15_000);
        state.units.remove(&wall);
        state.step().unwrap();
        *state = World::restore(state.land().clone(), &state.snapshot()).unwrap();
    }
    assert_eq!(w.ed4_in_transit(), 0);
    assert_eq!(w.credits(ED), 19_321);
    assert_eq!(lost.ed4_in_transit(), 4321);
    assert_eq!(lost.credits(ED), 15_000);
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_ed4_cargo() -> std::io::Result<()> {
    let dir = std::env::var_os("MOON_WD").unwrap();
    let data = crate::archive::Archive::open(std::path::Path::new(&dir))?;
    let (mission, land) = data.mission("!ds_edmission4")?;
    let mut game = Session::ed4(land, &mission, &data.parameters()?, &data, 12)?
        .with_ed4_manifest(5000, 2)?
        .with_fog()?;
    while game.world().tick() < 75 {
        game.advance(Turn {
            number: game.next_turn(),
            orders: Vec::new(),
        })?;
        let w = game.world();
        let pending = if w.tick() < 60 { 5000 } else { 0 };
        assert_eq!(w.ed4_cargo(), 5000);
        assert_eq!(w.ed4_in_transit(), pending);
        assert_eq!(w.credits(ED), 20_000 - pending);
        let count = match w.tick() {
            0..60 => 0,
            60 => 1,
            _ => 2,
        };
        assert_eq!(w.ed4_carriers_in_transit(), 2 - count);
        assert_eq!(
            w.units().filter(|u| u.is_carrier()).count(),
            usize::from(count)
        );
        if matches!(w.tick(), 55 | 60) {
            game = reload(&game);
        }
    }
    Ok(())
}

#[test]
fn manifest_waits_between_unloads_and_tracks_destroyed_carriers() {
    for (cash, n) in [(0, 0), (5001, 1), (0, 3), (1, u8::MAX)] {
        assert!(opening().with_ed4_manifest(cash, n).is_err());
    }
    let g = setup(true).with_ed4_manifest(402, 2).unwrap();
    assert!(reload(&g).with_ed4_manifest(0, 1).is_err());
    let mut w = g.world().clone();
    let restore = |w: &World| World::restore(w.land().clone(), &w.snapshot());
    for _ in 0..TRAVEL {
        w.step().unwrap();
    }
    assert_eq!(w.ed4_carriers_in_transit(), 2);
    assert_eq!(w.ed4_in_transit(), 402);
    let door = Pos { x: 2, y: 1 };
    w.units.remove(&w.unit_at(door).unwrap().id());
    w.step().unwrap();
    let first = w.ed4_carrier_id(1).unwrap();
    assert_eq!(w.unit(first).unwrap().pos(), door);
    w = restore(&w).unwrap();
    w.step().unwrap();
    w = restore(&w).unwrap();
    assert_eq!(w.ed4_carriers_in_transit(), 1);
    assert_eq!(w.ed4_in_transit(), 0);
    assert_eq!(w.credits(ED), 15_402);
    let mut denied = w.clone();
    denied.units.remove(&denied.opening.unwrap().sites[0].0);
    denied.units.remove(&first);
    denied.step().unwrap();
    assert_eq!(restore(&denied).unwrap().ed4_carriers_in_transit(), 1);
    w.units.remove(&first);
    w.step().unwrap();
    w = restore(&w).unwrap();
    let second = w.ed4_carrier_id(0).unwrap();
    assert!(first < second);
    assert_eq!(w.ed4_carrier_id(1), Some(first));
    assert_eq!(w.unit(second).unwrap().pos(), door);
    assert_eq!(w.credits(ED), 15_402);
    for arrivals in [
        [Some(first), Some(second)],
        [Some(second), Some(second)],
        [Some(second), None],
        [Some(second), w.constructor_id],
    ] {
        let mut wrong = w.clone();
        wrong.opening.as_mut().unwrap().arrivals = arrivals;
        assert!(restore(&wrong).is_err());
    }
    w.step().unwrap();
    w.units.remove(&second);
    w.refresh_vision();
    assert_eq!(restore(&w).unwrap().ed4_carrier_id(0), Some(second));
}

// The turn goes on for a few ticks after the winning one, without carriers
// landing. That used to make the final save, and the victory, unreadable.
#[test]
fn a_victory_between_two_landings_can_be_restored() {
    let g = setup(true).with_ed4_manifest(402, 2).unwrap();
    let mut w = g.world().clone();
    for _ in 0..TRAVEL {
        w.step().unwrap();
    }
    let door = w.unit_at(Pos { x: 2, y: 1 }).unwrap().id();
    w.units.remove(&door);
    w.step().unwrap();
    let first = w.ed4_carrier_id(1).unwrap();
    w.units.remove(&first);
    w.refresh_vision();
    assert!(!w.missed_ed4_unload());
    w.advance_clock().unwrap();
    assert_eq!(w.ed4_carriers_in_transit(), 1);
    assert!(w.missed_ed4_unload());
    let restored = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    assert!(restored.missed_ed4_unload());
    assert_eq!(restored.snapshot(), w.snapshot());
}

#[test]
fn imported_carrier_can_sell_ore_without_a_paid_vehicle() {
    let g = opening().with_ed4_manifest(0, 1).unwrap();
    let Objective::Ed4(goal) = g.objective() else {
        panic!()
    };
    let mut w = g.world().clone();
    // The supplied plant powers two bases, the mine and the refinery.
    // The only paid sites should be the two built below.
    w.recipe.as_mut().unwrap().capacity = 4;
    w.land = Arc::new(w.land().clone().with_deposit(8, 8, 8));
    let unit = w.constructor_id.unwrap();
    let mine = Pos { x: 6, y: 7 };
    for (building, at) in [
        (Building::Mine, mine),
        (Building::Refinery, Pos { x: 8, y: 7 }),
    ] {
        w.issue(ED, Command::Construct { unit, at, building })
            .unwrap();
        for _ in 0..10 {
            w.step().unwrap();
        }
    }
    let restore = |w: &World| {
        let bytes = w.snapshot();
        let restored = World::restore(w.land().clone(), &bytes).unwrap();
        assert_eq!(restored.snapshot(), bytes);
        restored
    };
    while w.tick() < TRAVEL {
        w.step().unwrap();
    }
    let id = w.ed4_carrier_id(0).unwrap();
    assert_eq!(w.ed4_in_transit(), 0);
    assert_eq!(w.credits(ED), 14_500);
    assert_eq!(
        w.unit(id).unwrap().hp(),
        w.recipe.unwrap().carrier.combat.max_hp
    );
    w = restore(&w);
    // The mine finished at tick 10. Wait until its final load has been
    // extracted and staged before asking the pilot for a route.
    while w.tick() < 10 + u64::from(World::ED_MINE_TICKS) {
        w.step().unwrap();
        if w.tick() == 10 + u64::from(World::ED_EXTRACTION_TICKS) {
            assert_eq!(w.ed_mining(), Some((160, 8)));
            w = restore(&w);
        }
    }
    assert_eq!(w.mine_deposit(mine), None);
    assert_eq!(w.ed_mining(), Some((192, 8)));
    let harvest = Command::Harvest { unit: id, at: mine };
    assert!(crate::skirmish::ed4_orders(&w, ED, goal).contains(&harvest));
    w.issue(ED, harvest).unwrap();
    let refinery = w
        .units()
        .find(|u| u.building() == Some(Building::Refinery))
        .unwrap()
        .id();
    let mine_id = w.unit_at(mine).unwrap().id();
    // The imported carrier reserves each dock for the full arm cycle,
    // including the retraction after the load changes hands.
    for (site, handoff, before, after) in [
        (mine_id, World::ED_PICKUP_TICK, 0, 8),
        (refinery, World::ED_DELIVERY_TICK, 8, 0),
    ] {
        for _ in 0..25 {
            w.step().unwrap();
            w = restore(&w);
            if w.ed_transfer_at(id).is_some() {
                break;
            }
        }
        let parked = w.unit(id).unwrap().pos();
        for elapsed in 0..World::ED_TRANSFER_TICKS {
            assert_eq!(w.ed_transfer_at(id), Some((site, elapsed)));
            assert_eq!(w.unit(id).unwrap().pos(), parked);
            assert_eq!(
                w.unit(id).unwrap().cargo(),
                if elapsed < handoff { before } else { after }
            );
            if site == refinery {
                assert_eq!(w.ed_unloading_at(refinery), elapsed.checked_sub(handoff));
            }
            assert_eq!(w.income(ED), 0);
            w.step().unwrap();
            w = restore(&w);
        }
        assert_eq!(w.ed_transfer_at(id), None);
        assert_eq!(w.unit(id).unwrap().pos(), parked);
    }
    assert_eq!(w.unit(id).unwrap().cargo(), 0);
    for elapsed in World::ED_TRANSFER_TICKS - World::ED_DELIVERY_TICK..World::ED_UNLOAD_TICKS {
        assert_eq!(w.ed_unloading_at(refinery), Some(elapsed));
        assert_eq!(w.ed_refining(), None);
        assert_eq!(w.income(ED), 0);
        w.step().unwrap();
        w = restore(&w);
    }
    assert_eq!(w.ed_unloading_at(refinery), None);
    assert_eq!(w.ed_refining(), Some((1, 0)));
    assert_eq!(w.income(ED), 0);
    for tick in 1..=World::ED_SALE_TICKS {
        w.step().unwrap();
        assert_eq!(w.ed_refining(), Some((1, tick)));
        assert_eq!(w.credits(ED), 14_500 + 5 * u32::from(tick));
        if matches!(tick, 25 | 50) {
            w = restore(&w);
        }
    }
    w.step().unwrap();
    assert_eq!(restore(&w).ed_refining(), None);
    assert_eq!(w.accounts[1].production[1].paid, 0);
    assert_eq!(w.income(ED), 250);
    assert_eq!(w.credits(ED), 14_750);
}
