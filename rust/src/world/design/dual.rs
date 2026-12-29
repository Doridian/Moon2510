//! Installed factory qualifications. Keep the same hull, mount, price and
//! combat product when moving between eligible and ground-only missions.
use super::*;
use crate::research::{Mode, Queue};
use crate::session::Session;
use crate::turns::{MachineId, OrderSource, Turn};
use crate::world::{AirWeapon, Command, Player};
use crate::{archive::Archive, deployment::Roster, land::Land, mission::Mission};

const HUMAN: Player = Player(1);

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_factory_air_permission_is_bound_to_mission_and_mount() -> io::Result<()> {
    let dir = std::env::var_os("MOON_WD").unwrap();
    let data = Archive::open(std::path::Path::new(&dir))?;
    let p = data.parameters()?;
    type Launch = fn(Land, &Mission, &Parameters, &Archive, u64) -> io::Result<(Session, Roster)>;
    for (race, name, launch, enabled) in [
        (2, "ed3", Session::ed3_with_roster as Launch, false),
        (2, "ed2", Session::ed2_with_roster, true),
        (2, "ed4", Session::ed4_with_roster, true),
        (2, "ed5", Session::ed5_with_roster, true),
        (2, "ed6", Session::ed6_with_roster, true),
        (2, "ed7", Session::ed7_with_roster, true),
        (2, "ed8", Session::ed8_with_roster, true),
        (2, "ed9", Session::ed9_with_roster, false),
        (2, "ed10", Session::ed10_with_roster, true),
        (1, "ucs3", Session::ucs_conquest_with_roster, true),
        (1, "ucs4", Session::ucs_siege_with_roster, true),
        (1, "ucs5", Session::ucs5_with_roster, false),
        (1, "ucs6", Session::ucs6_with_roster, false),
        (1, "ucs7", Session::ucs7_with_roster, true),
        (1, "ucs8", Session::ucs8_with_roster, true),
        (1, "ucs9", Session::ucs9_with_roster, true),
        (1, "ucs10", Session::ucs10_with_roster, true),
        (3, "lc1", Session::lc_with_roster, true),
        (3, "lc2", Session::lc2_with_roster, true),
        (3, "lc3", Session::lc3_with_roster, false),
        (3, "lc7", Session::lc7_with_roster, true),
        (3, "lc8", Session::lc8_with_roster, true),
        (3, "lc9", Session::lc9_with_roster, true),
        (3, "lc10", Session::lc10_with_roster, true),
    ] {
        let (side, index) = name.split_at(if race == 1 { 3 } else { 2 });
        let (m, l) = data.mission(&format!("!ds_{side}mission{index}"))?;
        let (game, _) = launch(l, &m, &p, &data, 12)?;
        check_designs(game, &p, race, name, enabled)?;
    }
    let (m, l) = data.mission("!ds_ucsmission2")?;
    let game = Session::ucs_defense(l, &m, &p, &data.script("ls_ucs_m02")?, 12)?;
    check_designs(game, &p, 1, "ucs2", true)
}

fn check_designs(
    game: Session,
    p: &Parameters,
    race: u8,
    name: &str,
    enabled: bool,
) -> io::Result<()> {
    let queue = Queue::new(race, Mode::Campaign).unwrap();
    let game = game.with_fog()?;
    let mut original = game.world().clone();
    original.factory_aa = true;
    assert!(
        World::restore(original.land().clone(), &original.snapshot()).is_err(),
        "{name}"
    );
    let mut checked_dual = false;
    for design in p.ground_designs(&queue)? {
        checked_dual |= design.can_attack_air();
        let start = game.fork().with_factory_design(p, &queue, design.ids);
        if matches!(name, "ed3" | "lc3") {
            assert!(start.is_err(), "{name}");
            continue;
        }
        let game = start?;
        let session = Session::restore(game.world().land().clone(), &game.save())?;
        let w = session.world();
        let aa = enabled && design.can_attack_air();
        assert_eq!(w.factory_aa, aa, "{name}");
        assert!(w.matches_factory_design(&design));
        assert!(w.matches_factory_economy(p)?);
        let allowed = |world: &World| -> io::Result<bool> {
            Ok(p.installed_ground_designs(design.ids)?
                .any(|d| world.matches_factory_design(&d)))
        };
        assert!(allowed(w)?);
        // The raw product has no target mask. The installed catalog must
        // catch either a stripped or an invented permission before launch.
        let mut bad = w.clone();
        bad.factory_aa = !aa;
        assert!(!bad.matches_factory_design(&design), "{name}");
        assert!(!allowed(&bad)?, "{name}");
        if !enabled {
            assert!(
                World::restore(bad.land().clone(), &bad.snapshot()).is_err(),
                "{name}"
            );
        }
        if design.can_attack_air() {
            match name {
                "ed7" => deliver(session, 880, design, aa)?,
                "ucs2" | "ed6" | "lc1" => deliver(session, 65, design, aa)?,
                _ => {}
            }
            if race == 3 {
                break;
            }
        }
    }
    assert!(checked_dual);
    Ok(())
}
fn deliver(mut game: Session, at: u64, design: GroundDesign<'_>, aa: bool) -> io::Result<()> {
    let until = at + u64::from(design.ticks());
    let mut initial = 0;
    while game.world().tick() < until {
        let w = game.world();
        let mut orders = vec![];
        if w.tick() == at {
            initial = w.last_issued();
            let unit = w
                .units()
                .find(|u| u.player() == HUMAN && u.is_factory() && w.powered(u.id()))
                .unwrap()
                .id();
            let mut source = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
            orders.push(source.issue(Command::Produce { unit }).unwrap());
        }
        game.advance(Turn {
            number: game.next_turn(),
            orders,
        })?;
    }
    let saved = game.save();
    let loaded = Session::restore(game.world().land().clone(), &saved)?;
    assert!(saved == loaded.save());
    let w = loaded.world();
    let u = w
        .units()
        .find(|u| {
            u.player() == HUMAN && u.id().get() > initial && u.combat == design.product.combat
        })
        .expect("factory delivered selected defender");
    assert_eq!(
        u.air.weapon,
        if aa {
            AirWeapon::Shared
        } else {
            AirWeapon::None
        }
    );
    assert_eq!(u.anti_air_damage(), aa.then_some(design.damage()));
    let mut bad = w.clone();
    bad.units.get_mut(&u.id()).unwrap().air.weapon = if aa {
        AirWeapon::None
    } else {
        AirWeapon::Shared
    };
    assert!(World::restore(bad.land().clone(), &bad.snapshot()).is_err());
    Ok(())
}
