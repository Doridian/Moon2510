use super::*;

const ENEMY: Player = Player(0);
const HUMAN: Player = Player(1);
const ALLY: Player = Player(2);

fn setup() -> (World, UnitId, Recipe, [Combat; 4], [UnitId; 2]) {
    let mut w = World::new(Land::flat(32, 32).unwrap(), 3);
    let recipe = crate::world::tests::builder_recipe();
    let hq = [(ENEMY, 2), (ALLY, 6)].map(|(owner, x)| {
        w.hostile_outpost(owner, Pos { x, y: 2 }, false, Footprint::SINGLE)
            .unwrap()
    });
    let profiles = [0, 1, 2, 3].map(|armor| Combat {
        armor,
        travel: if armor % 2 == 1 {
            Travel::Vehicle { straight: 3 }
        } else {
            recipe.vehicle.combat.travel
        },
        ..recipe.vehicle.combat
    });
    let id = w.spawn(HUMAN, Pos { x: 4, y: 2 }).unwrap();
    w.set_initial_profile(id, profiles[0], 100).unwrap();
    w.configure_aviation(id, None, AirWeapon::Shared).unwrap();
    let unarmed = w.spawn(ALLY, Pos { x: 23, y: 23 }).unwrap();
    let support = Combat {
        travel: Travel::Vehicle { straight: 6 },
        ..recipe.carrier.combat
    };
    w.set_initial_profile(unarmed, support, 100).unwrap();
    w.configure_aviation(unarmed, Some(true), AirWeapon::None)
        .unwrap();
    (w, id, recipe, profiles, hq)
}

fn opening() -> (World, UnitId) {
    let (mut w, id, recipe, profiles, hq) = setup();
    w.set_ed5(
        recipe,
        profiles,
        profiles[2].weapon.unwrap(),
        recipe.carrier.combat,
        hq,
    )
    .unwrap();
    (reload(&w), id)
}

fn reload(w: &World) -> World {
    let bytes = w.snapshot();
    let restored = World::restore(w.land().clone(), &bytes).unwrap();
    assert_eq!(restored.snapshot(), bytes);
    restored
}

#[test]
fn unseen_allies_and_corrupt_arrival_history() {
    let (mut w, unit) = opening();
    w.enable_fog().unwrap();
    let target = w
        .units()
        .find(|u| u.player == ALLY && !u.is_outpost())
        .unwrap()
        .id;
    assert_eq!(
        w.issue(HUMAN, Command::Attack { unit, target }),
        Err(Error::UnknownUnit)
    );
    w.step().unwrap();
    let mut forged = w.clone();
    let d = forged.defection.as_mut().unwrap();
    d.hq[1] = d.hq[0];
    let invalid =
        |bad: &World| assert!(World::restore(bad.land().clone(), &bad.snapshot()).is_err());
    invalid(&forged);
    forged = w.clone();
    forged.last_id = u32::MAX;
    invalid(&forged);
    w.ed5_ambush(&[Pos { x: 14, y: 7 }; 25]);
    let first = w.units().find(|u| w.ed5_ambusher(u) == Some(0)).unwrap().id;
    let alternate = w.defection.unwrap().profiles[1];
    w.apply_profile(first, alternate);
    invalid(&w);
}

#[test]
fn allegiance_and_both_loss_events_are_not_net_counts() {
    let (mut w, human) = opening();
    let [enemy, ally] = w.ed5_hq().unwrap();
    assert_eq!(w.credits[..3], [500_000, 10_000, 200_000]);
    assert!(w.hostile(ENEMY, ALLY) && w.hostile(ALLY, ENEMY));
    let attack = |target| Command::Attack {
        unit: human,
        target,
    };
    for target in [enemy, ally] {
        assert_eq!(w.issue(HUMAN, attack(target)), Err(Error::FriendlyTarget));
    }
    w.step().unwrap();
    w.ed5_ambush(&[Pos { x: 31, y: 31 }; 25]);
    assert!(w.ed5_ambushed());
    w.ed5_switch();
    w = reload(&w);
    assert!(w.hostile(ENEMY, HUMAN) && w.hostile(HUMAN, ENEMY));
    assert_eq!(w.issue(HUMAN, attack(ally)), Err(Error::FriendlyTarget));
    w.issue(HUMAN, attack(enemy)).unwrap();
    let mut forged = w.clone();
    forged.defection.as_mut().unwrap().switched = false;
    assert!(World::restore(w.land().clone(), &forged.snapshot()).is_err());
    let at = Pos { x: 3, y: 3 };
    w.ed5_builder(at);
    let builder = w.constructor_id.unwrap();
    w.send_ed5_wave(Pos { x: 3, y: 4 }, at, 1);
    let attacker = w
        .units
        .values()
        .rev()
        .find(|u| w.ed5_arrival(u) == Some(0))
        .unwrap()
        .id;
    w.issue(
        ENEMY,
        Command::Attack {
            unit: attacker,
            target: builder,
        },
    )
    .unwrap();
    w.units.get_mut(&enemy).unwrap().hp = 1;
    w = reload(&w);
    w.step().unwrap();
    assert_eq!(w.ed5_losses(), (true, true));
    assert!(w.unit(builder).is_none() && w.unit(enemy).is_none());
    w = reload(&w);
    w.ed5_builder(at);
    assert!(w.ed5_builder_granted() && !w.units().any(Unit::is_builder));
    w.step().unwrap();
    assert_eq!(w.ed5_losses(), (false, false));
}

#[test]
fn ed5_air_roster_and_launchers_survive_casualties_and_reject_role_swaps() {
    let (mut w, human) = opening();
    let invalid =
        |bad: &World| assert!(World::restore(bad.land().clone(), &bad.snapshot()).is_err());
    let support = w.units().find(|u| u.is_aircraft()).unwrap().id();
    let mut bad = w.clone();
    bad.units.get_mut(&support).unwrap().flight = None;
    invalid(&bad);
    bad = w.clone();
    bad.defection.as_mut().unwrap().air.dual[1] = human.get();
    invalid(&bad);
    bad = w.clone();
    bad.units.get_mut(&human).unwrap().air.weapon = AirWeapon::None;
    invalid(&bad);

    w.step().unwrap();
    let point = Pos { x: 20, y: 13 };
    w.ed5_ambush(&[point; 25]);
    w.ed5_switch();
    w.ed5_builder(Pos { x: 4, y: 3 });
    w.send_ed5_wave(point, Pos { x: 10, y: 28 }, 1);
    let ids: Vec<_> = w
        .units
        .values()
        .rev()
        .filter(|u| w.ed5_arrival(u).is_some())
        .take(3)
        .map(Unit::id)
        .collect();
    let [air, laser, tank] = ids[..] else {
        panic!()
    };
    let gun = w.defection.unwrap().air.launcher;
    assert_eq!(w.unit(laser).unwrap().air.weapon, AirWeapon::Separate(gun));
    for (id, weapon) in [
        (laser, AirWeapon::Shared),
        (tank, AirWeapon::Separate(gun)),
        (air, AirWeapon::None),
    ] {
        let mut bad = w.clone();
        bad.units.get_mut(&id).unwrap().air.weapon = weapon;
        invalid(&bad);
    }
    // Missing earlier members of the triple are legal.
    w.units.remove(&laser);
    w.units.remove(&support);
    for _ in 0..32 {
        w.step().unwrap();
    }
    let w = reload(&w);
    let air = w.unit(air).unwrap();
    assert!(air.in_flight() && air.anti_air_damage().is_some());
    assert!(w.unit(human).unwrap().can_attack(air));
    assert!(!w.unit(tank).unwrap().can_attack(air));
    assert!(w.valid_ed5_arrivals(1, Some(2)));
    assert!(!w.valid_ed5_arrivals(1, None));
    assert!(!w.valid_ed5_arrivals(1, Some(30)));
}

#[test]
fn stable_ambush_ids_paid_factories_and_scripted_arrivals() {
    let (mut w, _) = opening();
    let mut points = [Pos { x: 20, y: 7 }; 25];
    points[4] = Pos { x: 15, y: 3 };
    w.step().unwrap();
    w.ed5_ambush(&points);
    w = reload(&w);
    let ambush: Vec<_> = w
        .units()
        .filter_map(|u| Some((w.ed5_ambusher(u)?, u.pos, w.ed5_arrival(u)?)))
        .collect();
    assert_eq!(ambush.len(), 20);
    for (i, (id, pos, kind)) in ambush.into_iter().enumerate() {
        assert_eq!((id, kind), (i, i % 2));
        assert_eq!(
            pos,
            Pos {
                x: 15 + i as u16 % 2,
                y: 3 + i as u16 / 2
            }
        );
    }
    w.ed5_switch();
    w.ed5_builder(points[4]);
    let id = w.constructor_id.unwrap();
    let at = w.unit(id).unwrap().pos;
    for (kind, dx, dy) in [
        (Building::PowerPlant, -1, -1),
        (Building::Factory, -1, 0),
        (Building::Factory, -1, 1),
    ] {
        let site = Pos {
            x: at.x.checked_add_signed(dx).unwrap(),
            y: at.y.checked_add_signed(dy).unwrap(),
        };
        w.issue(
            HUMAN,
            Command::Construct {
                unit: id,
                at: site,
                building: kind,
            },
        )
        .unwrap();
        w.step().unwrap();
        w = reload(&w);
        w.step().unwrap();
    }
    assert_eq!(w.credits(HUMAN), 9700);
    let factories = w
        .units()
        .filter(|u| u.is_factory())
        .map(Unit::id)
        .collect::<Vec<_>>();
    assert_eq!(factories.len(), 2);
    for unit in factories {
        w.issue(HUMAN, Command::Produce { unit }).unwrap();
    }
    w.send_ed5_wave(points[5], points[4], 2);
    w = reload(&w);
    assert_eq!(
        w.units
            .values()
            .rev()
            .take(6)
            .map(|u| w.ed5_arrival(u).unwrap())
            .collect::<Vec<_>>(),
        [3, 2, 0, 3, 2, 0]
    );
    w.step().unwrap();
    w.step().unwrap();
    w = reload(&w);
    assert_eq!(w.credits(HUMAN), 7600);
    assert_eq!(w.conquest_counts(HUMAN), (4, 3));
    w.credits[2] -= VEHICLE_COST;
    assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
}

#[test]
fn alliance_interchange() {
    use crate::replay::{self, Recorder};
    use crate::session::Session;
    use crate::turns::{MachineId, OrderSource, Turn};
    use std::io::Write;

    let (w, unit, recipe, profiles, hq) = setup();
    let mut points = [Pos { x: 4, y: 2 }; 25];
    points[4] = Pos { x: 10, y: 8 };
    points[5] = Pos { x: 7, y: 4 };
    let mut game = Session::start_ed5(
        w,
        recipe,
        profiles,
        profiles[2].weapon.unwrap(),
        recipe.carrier.combat,
        hq,
        points,
    )
    .unwrap();
    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    let mut source = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
    let mut mid = None;
    let mut log = Vec::new();
    while game.world().tick() < 1050 {
        let w = game.world();
        let mut orders = Vec::new();
        match w.tick() {
            395 => {
                assert!(!w.hostile(HUMAN, ENEMY));
                assert_eq!(w.conquest_counts(ENEMY), (20, 1));
                // A blocked rally can leave the closest aircraft in range on the ground.
                assert_eq!(
                    w.units()
                        .filter(|u| u.player == ENEMY && u.is_aircraft())
                        .count(),
                    10
                );
                assert!(
                    w.units()
                        .any(|u| u.flight_phase() == Some(FlightPhase::SpinUp))
                );
                let saved = game.save();
                game = Session::restore(w.land().clone(), &saved).unwrap();
                assert_eq!(game.save(), saved);
                mid = Some(saved);
            }
            400 => {
                assert!(w.hostile(HUMAN, ENEMY));
                assert!(!w.hostile(HUMAN, ALLY));
            }
            410 => {
                assert!(w.units().any(Unit::in_flight));
                let save = game.save();
                game = Session::restore(w.land().clone(), &save).unwrap();
            }
            615.. if !w.ed5_builder_granted() => {
                let from = w.unit(unit).unwrap().pos;
                let target = w
                    .units()
                    .filter(|u| w.ed5_ambusher(u).is_some())
                    .min_by_key(|u| (from.distance(u.pos), u.id))
                    .unwrap()
                    .id;
                orders.push(source.issue(Command::Attack { unit, target }).unwrap());
            }
            _ => {}
        }
        let turn = Turn {
            number: game.next_turn(),
            orders,
        };
        let ticks = game.advance(turn.clone()).unwrap();
        tape.record(&turn, &ticks).unwrap();
        for tick in ticks {
            writeln!(log, "{tick}").unwrap();
        }
    }
    assert!(game.world().ed5_builder_granted());
    let recording = tape.finish().unwrap();
    let saved = game.save();
    let land = game.world().land().clone();
    assert!(Session::restore(land.clone(), &saved).unwrap().save() == saved);
    assert!(replay::play(land, &recording[..], |_| ()).unwrap().save() == saved);
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        for (name, bytes) in [
            ("alliance.rec", recording),
            ("alliance.txt", log),
            ("alliance-mid.save", mid.unwrap()),
            ("alliance.save", saved),
        ] {
            std::fs::File::create_new(std::path::Path::new(&dir).join(name))
                .unwrap()
                .write_all(&bytes)
                .unwrap();
        }
    }
}
