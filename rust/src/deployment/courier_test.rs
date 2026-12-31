use super::*;
use crate::archive::Archive;
use crate::turns::{Host, MachineId, OrderSource};
use crate::world::{Command, Error, FlightPhase};

const CATALOGS: [(&str, u32); 4] = [
    ("Parameters.wd", 400),
    ("Update001.wd", 400),
    ("update002.wd", 400),
    ("Update21.wd", 800),
];
const TEAMS: [u8; 4] = [0, 0, 1, 1];

fn installed(name: &str) -> io::Result<Archive> {
    let wd = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
    Archive::parse(std::fs::read(wd.join(name))?)
}

fn check_queue(mut w: World, owner: Player, unit: UnitId, price: u32) -> Result<(), Error> {
    let courier = Command::ProduceCourier { unit };
    let ground = Command::Produce { unit };
    let cancel = Command::CancelProduction { unit };
    let repeat = |enabled| Command::RepeatProduction { unit, enabled };
    let power = |enabled| Command::Power { unit, enabled };
    assert!(w.powered(unit) && w.can_switch_power(unit));
    assert_eq!(w.credits(owner), 600);
    if price > 600 {
        assert_eq!(w.issue(owner, courier), Err(Error::InsufficientCredits));
        w.issue(
            Player(owner.0 ^ 1),
            Command::Give {
                to: owner,
                amount: price - 600,
            },
        )?;
    }
    let funds = w.credits(owner);
    if w.is_airfield(unit) {
        assert_eq!(w.issue(owner, ground), Err(Error::WrongUnitType));
        assert_eq!(w.issue(owner, repeat(true)), Err(Error::WrongUnitType));
    } else {
        // An LC factory can make either product, but only an empty
        // non-repeating ground queue can switch to the aircraft.
        w.issue(owner, repeat(true))?;
        assert_eq!(w.issue(owner, courier), Err(Error::Busy));
        w.issue(owner, repeat(false))?;
        w.issue(owner, ground)?;
        assert_eq!(w.issue(owner, courier), Err(Error::QueueFull));
        w.issue(owner, cancel)?;
    }
    w.issue(owner, courier)?;
    assert_eq!(w.credits(owner), funds - price);
    let paid = w.snapshot();
    assert_eq!(w.issue(owner, courier), Err(Error::QueueFull));
    assert!(w.issue(owner, ground).is_err());
    assert!(w.issue(owner, repeat(true)).is_err());
    assert_eq!(w.snapshot(), paid);
    w.step()?;
    w.issue(owner, power(false))?;
    w.step()?;
    let save = w.snapshot();
    let mut w = World::restore(w.land().clone(), &save)?;
    assert_eq!(w.snapshot(), save);
    assert!(!w.powered(unit));
    assert!(w.courier_queued(unit));
    assert_eq!(w.unit(unit).unwrap().production(), Some((1, 299)));
    w.issue(owner, cancel)?;
    assert!(!w.courier_queued(unit));
    assert_eq!(w.unit(unit).unwrap().production(), Some((0, 0)));
    assert_eq!(w.credits(owner), funds);
    assert_eq!(w.issue(owner, courier), Err(Error::NoPower));
    w.issue(owner, power(true))?;
    let save = w.snapshot();
    assert_eq!(World::restore(w.land().clone(), &save)?.snapshot(), save);
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_aegeansea_courier_sites_and_exclusive_queues() -> Result<(), Box<dyn std::error::Error>>
{
    let (mission, land) = installed("Levels.wd")?.mission("aegeansea")?;
    for (name, price) in CATALOGS {
        let params = installed(name)?.parameters()?;
        let (mut w, roster) = Deployment::read(land.clone(), &mission, &params, 12)?.deploy(4)?;
        w.set_teams(&TEAMS)?;
        let mut sites = [0; 4];
        for (unit, owner, art) in roster {
            let airfield =
                art.hull.eq_ignore_ascii_case("UCSBBA") || art.hull.eq_ignore_ascii_case("EDBBA");
            let eligible = airfield || art.hull.eq_ignore_ascii_case("LCBBF");
            assert_eq!(w.is_airfield(unit), airfield, "{name} {}", art.hull);
            assert_eq!(
                w.courier_terms(unit),
                eligible.then_some((price, 300)),
                "{name} {unit:?}"
            );
            if eligible {
                assert_eq!(airfield, owner != Player(2));
                sites[usize::from(owner.0)] += 1;
                check_queue(w.clone(), owner, unit, price)?;
            }
        }
        assert_eq!(sites, [2, 2, 4, 2], "{name}");
    }
    Ok(())
}

fn submit(game: &Session, host: &mut Host<Command>, owner: Player, order: Command) {
    let sequence = game.next_sequences()[usize::from(owner.0)];
    let mut source = OrderSource::new(MachineId(owner.0), sequence).unwrap();
    assert!(host.submit(source.issue(order).unwrap()).unwrap());
}

fn launch(
    mut game: Session,
    buyers: &[u8],
    price: u32,
) -> Result<Session, Box<dyn std::error::Error>> {
    let opening = game.world().clone();
    let mut host = Host::new(4)?;
    let mut sites = Vec::new();
    for &slot in buyers {
        let owner = Player(slot);
        let site = opening
            .units()
            .find(|u| u.player() == owner && opening.courier_terms(u.id()).is_some())
            .unwrap();
        sites.push((owner, site.id()));
        if price > 600 {
            submit(
                &game,
                &mut host,
                Player(slot ^ 1),
                Command::Give {
                    to: owner,
                    amount: price - 600,
                },
            );
        }
    }
    game.advance(host.seal()?)?;
    for &(owner, unit) in &sites {
        submit(&game, &mut host, owner, Command::ProduceCourier { unit });
    }
    let mut aircraft = Vec::new();
    // Pay at tick 5. Restore after payment, just before launch, on the
    // grounded launch tick, during takeoff and at cruising altitude.
    for tick in [10, 300, 305, 310, 340] {
        while game.world().tick() < tick {
            assert!(!game.finished());
            game.advance(host.seal()?)?;
        }
        let save = game.save();
        game = Session::restore(opening.land().clone(), &save)?;
        assert_eq!(game.save(), save);
        let w = game.world();
        assert!(w.matches_skirmish_placements(&opening));
        for &(owner, site) in &sites {
            let remaining = 305_u64.saturating_sub(tick) as u16;
            assert_eq!(w.credits(owner), 600_u32.saturating_sub(price));
            assert_eq!(w.courier_queued(site), remaining != 0);
            assert_eq!(
                w.unit(site).unwrap().production(),
                Some((u8::from(remaining != 0), remaining))
            );
            if tick == 305 {
                let u = w
                    .units()
                    .find(|u| u.player() == owner && u.id().get() > opening.last_issued())
                    .unwrap();
                assert!(w.placed_courier(u.id()) && u.is_aircraft());
                assert_eq!(u.flight_phase(), Some(FlightPhase::Grounded));
                assert_eq!(u.self_repair(), u16::from(owner == Player(2)));
                let expected = if price == 800 {
                    (1000, 25, 1)
                } else {
                    (900, 0, 2)
                };
                assert_eq!((u.hp(), u.armor(), u.sight()), expected);
                assert_eq!(u.weapon_damage(), None);
                assert_eq!(u.anti_air_damage(), None);
                assert!(!w.can_attack_move(u.id()));
                aircraft.push(u.id());
                let to = Pos {
                    x: w.land().width() / 2,
                    y: w.land().height() / 2,
                };
                submit(&game, &mut host, owner, Command::Move { unit: u.id(), to });
            }
        }
        assert_eq!(
            w.units().filter(|u| w.placed_courier(u.id())).count(),
            aircraft.len()
        );
        if tick == 310 {
            for &id in &aircraft {
                let u = w.unit(id).unwrap();
                let phase = if u.player() == Player(1) {
                    FlightPhase::SpinUp
                } else {
                    FlightPhase::Rising
                };
                assert_eq!(u.flight_phase(), Some(phase));
            }
        }
    }
    for unit in aircraft {
        assert!(game.world().unit(unit).unwrap().in_flight());
    }
    Ok(game)
}

#[test]
#[ignore = "set MOON_WD to local WDFiles and run in release for 340 ticks per opening"]
fn installed_aegeansea_courier_launches_and_flight() -> Result<(), Box<dyn std::error::Error>> {
    let (mission, land) = installed("Levels.wd")?.mission("aegeansea")?;
    for (name, price) in CATALOGS {
        let params = installed(name)?.parameters()?;
        let load = || Deployment::read(land.clone(), &mission, &params, 12);
        // In Update 21 each partner takes a turn funding the other.
        let groups: &[&[u8]] = if price > 600 {
            &[&[0, 2], &[1, 3]]
        } else {
            &[&[0, 1, 2, 3]]
        };
        for buyers in groups {
            let game = load()?.start(4)?.with_teams(&TEAMS)?;
            let roster = load()?.matching_roster(&game)?;
            let end = launch(game, buyers, price)?;
            assert_eq!(load()?.matching_roster(&end)?, roster);
        }
    }
    Ok(())
}
