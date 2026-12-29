use super::*;
use crate::{archive::Archive, session::Session};

fn opening() -> std::io::Result<Session> {
    let wd = std::env::var_os("MOON_WD").unwrap();
    let data = Archive::open(std::path::Path::new(&wd))?;
    let (mission, land) = data.mission("!ds_edmission7")?;
    Session::ed7(land, &mission, &data.parameters()?, &data, 12)
}

fn after_briefing(game: &Session) -> World {
    let mut w = game.world().clone();
    let mut objective = game.objective();
    // Run the first deployment without simulating the approach to the dam.
    while w.tick() < 880 {
        let before = objective.before_battle(&mut w);
        w.advance_clock().unwrap();
        objective.after_battle(&w, before);
    }
    w
}

#[track_caller]
fn restored(w: &World, initial: &World) -> World {
    let bytes = w.snapshot();
    let result = World::restore(w.land().clone(), &bytes).unwrap();
    assert!(result.snapshot() == bytes);
    assert!(result.matches_air_roster(initial));
    result
}

#[test]
#[ignore = "set MOON_WD to installed WDFiles"]
fn installed_ed7_couriers_share_power_and_queue_with_haulers() -> std::io::Result<()> {
    let game = opening()?;
    let initial = game.world();
    let unit = UnitId::new(3).unwrap();
    let courier = Command::ProduceCourier { unit };
    let hauler = Command::Produce { unit };
    assert_eq!(initial.clone().issue(HUMAN, courier), Err(Error::Busy));
    let mut w = after_briefing(&game);
    let credits = w.credits(HUMAN);
    let depot = w.supply_depots()[0];
    assert_eq!(w.issue(Player(0), courier), Err(Error::WrongOwner));
    assert_eq!(
        w.issue(HUMAN, Command::ProduceCourier { unit: depot }),
        Err(Error::WrongUnitType)
    );
    assert_eq!(w.credits(HUMAN), credits);
    let mut truck = w.clone();
    truck.issue(HUMAN, hauler).unwrap();
    assert_eq!(truck.issue(HUMAN, courier), Err(Error::QueueFull));
    assert_eq!(truck.credits(HUMAN), credits - 500);
    assert!(!restored(&truck, initial).courier_queued(unit));

    w.issue(HUMAN, courier).unwrap();
    assert_eq!(w.issue(HUMAN, courier), Err(Error::QueueFull));
    assert_eq!(w.issue(HUMAN, hauler), Err(Error::QueueFull));
    assert_eq!(w.credits(HUMAN), credits - 800);
    assert_eq!(w.units[&unit].production(), Some((1, 300)));
    w.step().unwrap();
    for u in w.units.values_mut().filter(|u| u.is_power_plant()) {
        u.hp = 0;
    }
    w.step().unwrap();
    let mut w = restored(&w, initial);
    assert!(w.courier_queued(unit));
    assert!(!w.powered(unit));
    let other = UnitId::new(4).unwrap();
    assert_eq!(
        w.issue(HUMAN, Command::ProduceCourier { unit: other }),
        Err(Error::NoPower)
    );
    w.step().unwrap();
    assert_eq!(w.units[&unit].production(), Some((1, 299)));
    assert_eq!(w.credits(HUMAN), credits - 800);
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to installed WDFiles"]
fn installed_ed7_paid_courier_launch_and_cancellation_survive_losses() -> std::io::Result<()> {
    let game = opening()?;
    let initial = game.world();
    let mut w = after_briefing(&game);
    let base = UnitId::new(3).unwrap();
    let credits = w.credits(HUMAN);
    // The original aircraft can both be lost before the player orders another.
    for u in w
        .units
        .values_mut()
        .filter(|u| u.player == HUMAN && u.is_aircraft())
    {
        u.hp = 0;
    }
    w.step().unwrap();
    let mut w = restored(&w, initial);
    w.issue(HUMAN, Command::ProduceCourier { unit: base })
        .unwrap();
    for _ in 0..299 {
        w.advance_clock().unwrap();
        w.tick_factories();
    }
    assert_eq!(w.units[&base].production(), Some((1, 1)));
    let mut resumed = restored(&w, initial);
    // Casualties resolve before launches, even on the last production tick.
    let mut lost = resumed.clone();
    lost.units.get_mut(&base).unwrap().hp = 0;
    lost.step().unwrap();
    let lost = restored(&lost, initial);
    assert!(!lost.courier_queued(base));
    assert_eq!(lost.courier_ledger().paid, 1);
    assert_eq!(lost.courier_ledger().launched, 0);
    assert_eq!(lost.credits(HUMAN), credits - 800);

    w.step().unwrap();
    resumed.step().unwrap();
    assert!(w.snapshot() == resumed.snapshot());
    let mut w = restored(&resumed, initial);
    assert_eq!(w.units[&base].production(), Some((0, 0)));
    assert!(!w.courier_queued(base));
    assert_eq!(w.credits(HUMAN), credits - 800);
    let id = UnitId::new(w.last_id).unwrap();
    assert!(w.paid_courier(id));
    assert_eq!(w.units[&id].flight, Some(Flight::new(true)));
    assert!(!w.units[&id].is_carrier());
    assert_eq!(w.units[&id].weapon_damage(), None);
    assert_eq!(w.supply_payload(id), Some(500));

    w.units.get_mut(&id).unwrap().hp = 0;
    w.step().unwrap();
    let mut w = restored(&w, initial);
    assert_eq!(w.supply_payload(id), None);
    assert_eq!(w.courier_ledger().paid, 1);
    assert_eq!(w.courier_ledger().launched, 1);
    assert_eq!(w.accounts[1].production[1].launched, 0);
    w.issue(HUMAN, Command::Produce { unit: base }).unwrap();
    assert_eq!(w.credits(HUMAN), credits - 800 - 500);
    assert!(!restored(&w, initial).courier_queued(base));
    Ok(())
}
