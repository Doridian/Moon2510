use super::*;
use crate::world::{Command, ProjectileKind};

pub(super) fn check_stock(
    w: &World,
    roster: &Roster,
    name: &str,
    updated: bool,
) -> Result<(), Box<dyn std::error::Error>> {
    let saved = w.snapshot();
    let restored = World::restore(w.land().clone(), &saved)?;
    assert_eq!(restored.snapshot(), saved);
    let mut counts = [0; 5];
    let lc = if updated { 100 } else { 110 };
    for (id, _, design) in roster {
        let unit = restored.unit(*id).unwrap();
        if unit.building().is_some() {
            continue;
        }
        let hull = design.hull.to_ascii_uppercase();
        let gun = design.parts[0]
            .as_deref()
            .unwrap_or_default()
            .to_ascii_uppercase();
        let (index, guns, cost, capacity, delay) = match (hull.as_str(), gun.as_str()) {
            ("LCUMO3", "LCWSR3") => (0, 1, 2, lc, 18),
            ("LCUFG3", "LCWSR3") => (1, 4, 2, lc, 18),
            ("UCSUSL1", "UCSWTSR1") => (2, 1, 2, 50, if updated { 32 } else { 40 }),
            ("UCSUSL1", "UCSWTSC2") => (3, 1, 2, if updated { 120 } else { 200 }, 26),
            ("UCSUML1", "UCSWSSR1") => (4, 1, 1, 50, if updated { 13 } else { 20 }),
            _ => {
                assert_eq!(unit.placed_ammo(), None, "{name} {design:?}");
                continue;
            }
        };
        counts[index] += 1;
        assert_eq!(design.parts.iter().flatten().count(), usize::from(guns));
        assert!(
            design
                .parts
                .iter()
                .flatten()
                .all(|p| p.eq_ignore_ascii_case(&gun))
        );
        assert_eq!(unit.linked_guns(), guns);
        assert_eq!(unit.fire_delay(), delay);
        assert_eq!(unit.shared_anti_air(), gun != "UCSWTSC2");
        assert_eq!(
            (unit.ammo(), unit.anti_air_ammo(), unit.flank_ammo()),
            (None, None, None)
        );
        assert_eq!(unit.placed_ammo_cost(), Some(cost));
        assert_eq!(
            unit.placed_ammo(),
            Some((capacity, capacity)),
            "{name} {design:?}"
        );
    }
    let expected = match name {
        "marevaporum" => [6, 0, 0, 0, 6],
        "marenectaris" => [3, 3, 6, 3, 0],
        "aegeansea" => [0; 5],
        _ => unreachable!(),
    };
    assert_eq!(counts, expected, "{name} updated={updated}");
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_placed_ammo_spends_one_volley_per_barrel_before_rocket_impact()
-> Result<(), Box<dyn std::error::Error>> {
    // Put the five installed designs in separate lanes so all fire at
    // once. Four linked launchers share a trail and each spends two rounds.
    let bytes = fixture_with_body(
        false,
        &[],
        &[
            b"5,5,0,0,2,100,0,0,-1 LCUMO3 # LCWSR3",
            b"5,10,0,0,2,100,0,0,-1 LCUFG3 # LCWSR3 LCWSR3 LCWSR3 LCWSR3",
            b"5,15,0,0,2,100,0,0,-1 UCSUSL1 # UCSWTSR1",
            b"5,20,0,0,2,100,0,0,-1 UCSUSL1 # UCSWTSC2",
            b"5,25,0,0,2,100,0,0,-1 UCSUML1 # UCSWSSR1",
            b"7,5,0,0,15,100,0,0,-1 EDUBU1",
            b"7,10,0,0,15,100,0,0,-1 EDUBU1",
            b"7,15,0,0,15,100,0,0,-1 EDUBU1",
            b"7,20,0,0,15,100,0,0,-1 EDUBU1",
            b"7,25,0,0,15,100,0,0,-1 EDUBU1",
        ],
    );
    let mission = Mission::from_member(&bytes, 0, "Maps\\volley.mis")?;
    let wd = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
    for (archive, lc, traced) in [("Parameters.wd", 110, 200), ("Update21.wd", 100, 120)] {
        let params = Archive::parse(std::fs::read(wd.join(archive))?)?.parameters()?;
        let (mut w, roster) =
            Deployment::read(Land::flat(32, 64)?, &mission, &params, 12)?.deploy(2)?;
        assert_eq!(roster.len(), 10);
        let (guns, targets) = roster.split_at(5);
        for (&(unit, owner, _), &(target, _, _)) in guns.iter().zip(targets) {
            w.issue(owner, Command::Attack { unit, target })?;
        }
        w.step()?;
        w.step()?;
        let mut copy = World::restore(w.land().clone(), &w.snapshot())?;
        assert!(copy.projectile_segments().eq(w.projectile_segments()));
        assert_eq!(
            copy.projectile_segments()
                .map(|s| s.kind)
                .collect::<Vec<_>>(),
            [ProjectileKind::Rocket; 4]
        );
        let spending = [(lc, 2), (lc, 2), (50, 2), (traced, 2), (50, 1)];
        for (&(id, _, _), (capacity, cost)) in guns.iter().zip(spending) {
            let unit = copy.unit(id).unwrap();
            assert_eq!(unit.placed_ammo(), Some((capacity - cost, capacity)));
        }
        let mut hits = 0;
        while w.tick() < 13 {
            w.step()?;
            copy.step()?;
            assert_eq!(copy.snapshot(), w.snapshot());
            hits += copy.projectile_impacts().len();
        }
        assert_eq!(hits, 4);
    }
    Ok(())
}
