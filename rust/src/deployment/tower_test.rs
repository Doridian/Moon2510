use super::*;
use crate::archive::Archive;
use crate::mission::tests::fixture_with_body;
use crate::parameters::{ED_TOWER, ED_TOWER_GUN, UCS_TOWER, UCS_TOWER_GUN};
use crate::turns::Host;
use crate::world::Building;

mod vehicles;

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_placed_ammo_is_per_barrel_even_without_power() -> Result<(), Box<dyn std::error::Error>>
{
    let wd = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
    let levels = Archive::parse(std::fs::read(wd.join("Levels.wd"))?)?;
    // LCCSR1 loses ten rounds in Update 21. Mare Vaporum has no LC
    // controller, but the original LC defenses draw zero power there.
    for (archive, rockets, aegean, mare) in [
        ("Parameters.wd", 100, 143_700, (6_400, 4_000)),
        ("Update21.wd", 90, 142_900, (6_360, 1_200)),
    ] {
        let params = Archive::parse(std::fs::read(wd.join(archive))?)?.parameters()?;
        for (name, expected) in [
            // Offline stock includes four UCS barrels, one ED cannon
            // and four ED heavy towers with all three barrels loaded.
            ("aegeansea", (543, 809, aegean, aegean - 2_900)),
            ("marevaporum", (20, 34, mare.0, mare.1)),
            ("marenectaris", (0, 0, 0, 0)),
        ] {
            let (mission, land) = levels.mission(name)?;
            let deployment = Deployment::read(land, &mission, &params, 12)?;
            let players = u8::try_from(deployment.slots().len())?;
            let (world, roster) = deployment.deploy(players)?;
            vehicles::check_stock(&world, &roster, name, archive == "Update21.wd")?;
            let (mut sites, mut mounts, mut total, mut powered) = (0, 0, 0, 0);
            for (id, _, design) in roster {
                let u = world.unit(id).unwrap();
                if u.building().is_none() {
                    continue;
                }
                let heavy = design.hull.eq_ignore_ascii_case("EDBHT");
                assert_eq!(u.flank_ammo(), heavy.then_some((200, 200)));
                let (barrels, capacity) = match design.hull.to_ascii_uppercase().as_str() {
                    "EDBST" | "UCSBST" | "UCSBBT" => (1, 200),
                    "EDBBT" | "EDBPB" => (1, 100),
                    "EDBHT" => (3, 100),
                    "UCSBHT" => (3, 200),
                    "UCSBFO" => (4, 200),
                    "LCBNE" => (1, rockets),
                    "LCBGA" => (2, rockets),
                    "LCBDE" => (2, 200),
                    _ => {
                        assert_eq!(u.placed_ammo(), None, "{archive} {name} {design:?}");
                        continue;
                    }
                };
                assert_eq!(design.parts.iter().flatten().count(), usize::from(barrels));
                let guns = match u.grid_kind() {
                    Some(kind) => kind.guns(),
                    None if u.lc_kind().is_some() => u.lc_guns(),
                    None => 1,
                };
                assert_eq!(guns, barrels);
                assert_eq!(
                    u.placed_ammo(),
                    Some((capacity, capacity)),
                    "{archive} {name} {design:?}"
                );
                let secondary = u.flank_ammo().map_or(capacity, |(left, _)| left);
                let rounds = u32::from(capacity) + u32::from(guns - 1) * u32::from(secondary);
                sites += 1;
                mounts += u32::from(guns);
                total += rounds;
                if world.powered(id) {
                    powered += rounds;
                }
            }
            assert_eq!(
                (sites, mounts, total, powered),
                expected,
                "{archive} {name}"
            );
        }
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_public_towers_follow_existing_ids_and_survive_restore()
-> Result<(), Box<dyn std::error::Error>> {
    let dir = std::env::var_os("MOON_WD").unwrap();
    let data = Archive::open(std::path::Path::new(&dir))?;
    let params = data.parameters()?;
    for (name, original, lc_start, grid_start, total) in [
        ("aegeansea", 19, 260, 386, 700),
        ("marevaporum", 26, 32, 42, 46),
    ] {
        let (mission, land) = data.mission(name)?;
        let load = || Deployment::read(land.clone(), &mission, &params, 12);
        let deployment = load()?;
        let players = u8::try_from(deployment.slots().len())?;
        if name == "aegeansea" {
            assert_eq!(deployment.slots(), [1, 2, 3, 4]);
        }
        assert_eq!(deployment.unit_count(), total, "{name}");
        let mut game = deployment.start(players)?;
        let (roster, bearings) = load()?.matching_placements(&game)?;
        assert_eq!(roster.len(), total);
        let mut occupied = BTreeSet::new();
        let mut grid_counts = BTreeMap::new();
        let powered = game.world().grid_power();
        let mut offline = BTreeSet::new();
        for (i, (id, owner, design)) in roster.iter().enumerate() {
            let u = game.world().unit(*id).unwrap();
            assert_eq!(id.get() as usize, i + 1);
            assert_eq!(u.player(), *owner);
            assert!(u.tiles().all(|tile| occupied.insert(tile)));
            let tower = (original..lc_start).contains(&i);
            let solar = (lc_start..grid_start).contains(&i) || (688..690).contains(&i);
            assert_eq!(u.lc_kind().is_some(), solar);
            assert_eq!(
                u.grid_site().is_some(),
                (grid_start..694).contains(&i) && !solar
            );
            assert_eq!(u.is_supply_center(), (686..694).contains(&i));
            assert_eq!(game.world().is_airfield(*id), i >= 694);
            if i >= 694 {
                let (expected, hull, cells) =
                    [(1, "EDBBA", 4), (0, "UCSBBA", 6), (3, "UCSBBA", 6)][(i - 694) / 2];
                assert_eq!(*owner, Player(expected));
                assert_eq!(design.hull, hull);
                assert_eq!(u.tiles().count(), cells);
                assert!(u.is_factory() && powered.contains(id));
            }
            if u.is_supply_center() {
                let (expected, hull, cells) = [
                    (1, "EDBAB", 3),
                    (2, "LCBAB", 6),
                    (0, "UCSBAB", 4),
                    (3, "UCSBAB", 4),
                ][(i - 686) / 2];
                assert_eq!(*owner, Player(expected));
                assert_eq!(design.hull, hull);
                assert_eq!(u.tiles().count(), cells);
                assert_eq!(u.lc_kind(), solar.then_some(8));
                assert!(game.world().power_enabled(*id) && game.world().powered(*id));
                assert!(u.production().is_none() && u.weapon_damage().is_none());
            }
            if let Some(site) = u.grid_site() {
                *grid_counts.entry(owner.0).or_insert(0) += 1;
                assert_eq!(u.footprint(), site.footprint);
                let mounts: Vec<_> = design.parts.iter().flatten().collect();
                assert_eq!(mounts.len(), usize::from(site.kind.guns()));
                if site.kind == GridKind::EdHeavy {
                    assert_eq!(*owner, Player(1));
                    assert_eq!(design.hull, "EDBHT");
                    assert_eq!(
                        design.parts.each_ref().map(Option::as_deref),
                        [Some("EDCCA1"), Some("EDCCH1"), Some("EDCCH1"), None]
                    );
                    assert_eq!(site.kind.demand(), 20);
                    assert!(u.shared_anti_air());
                } else {
                    assert!(mounts.windows(2).all(|pair| pair[0] == pair[1]));
                }
                assert_eq!(u.weapon_damage().is_some(), site.kind.guns() != 0);
                if name == "marevaporum" {
                    assert!(design.hull.eq_ignore_ascii_case("UCSBHT"));
                    assert!(!game.world().powered(*id));
                } else if !powered.contains(id) {
                    assert!(!game.world().powered(*id));
                    offline.insert((owner.0, design.hull.as_str(), u.pos()));
                }
            }
            if i < lc_start {
                assert_eq!(u.building() == Some(Building::Tower), tower);
            }
            if tower {
                let gun = if design.hull.eq_ignore_ascii_case(ED_TOWER) {
                    ED_TOWER_GUN
                } else {
                    assert!(design.hull.eq_ignore_ascii_case(UCS_TOWER));
                    UCS_TOWER_GUN
                };
                assert_eq!(design.parts, [Some(gun.into()), None, None, None]);
                assert!(u.shared_anti_air());
                assert!(u.weapon_damage().is_some());
            }
        }
        let guns = || game.world().units().filter(|u| u.lc_kind() == Some(0));
        assert!(guns().all(|u| u.shared_anti_air() && u.weapon_damage().is_some()));
        if name == "marevaporum" {
            assert!(powered.is_empty());
            assert_eq!(grid_counts.values().copied().collect::<Vec<_>>(), [2, 2]);
            assert_eq!(guns().count(), 10);
            assert!(guns().all(|u| !game.world().powered(u.id())));
        } else {
            assert_eq!(occupied.len(), 936);
            assert_eq!(grid_counts, BTreeMap::from([(0, 127), (1, 118), (3, 61)]));
            assert_eq!(
                game.world()
                    .units()
                    .filter(|u| u.lc_kind().is_some())
                    .count(),
                128
            );
            // Nine ED/UCS vehicle factories and six airfields draw from
            // the same networks as the 299 powered grid sites.
            assert_eq!(powered.len(), 314);
            for factory in game.world().units().filter(|u| u.is_factory()) {
                assert_eq!(
                    powered.contains(&factory.id()),
                    factory.player() != Player(2)
                );
            }
            let heavy = || {
                game.world()
                    .units()
                    .filter(|u| u.grid_kind() == Some(GridKind::EdHeavy))
            };
            assert_eq!(heavy().count(), 33);
            assert_eq!(heavy().filter(|u| powered.contains(&u.id())).count(), 29);
            assert_eq!(roster[grid_start].2.hull, "EDBHT");
            assert_eq!(
                offline,
                BTreeSet::from([
                    (1, "EDBHT", Pos { x: 154, y: 29 }),
                    (1, "EDBPB", Pos { x: 149, y: 32 }),
                    (1, "EDBHT", Pos { x: 160, y: 34 }),
                    (1, "EDBHT", Pos { x: 132, y: 44 }),
                    (1, "EDBHT", Pos { x: 166, y: 47 }),
                    (3, "UCSBHT", Pos { x: 147, y: 194 }),
                    (3, "UCSBBT", Pos { x: 148, y: 196 }),
                ])
            );
            assert!(guns().any(|u| game.world().powered(u.id())));
            assert!(
                roster[lc_start..grid_start]
                    .iter()
                    .all(|(_, owner, _)| *owner == Player(2))
            );
            assert!(
                load()?
                    .start(2)?
                    .world()
                    .units()
                    .all(|u| u.lc_kind().is_none())
            );
        }
        let mut host = Host::new(players)?;
        game.advance(host.seal()?)?;
        let saved = game.save();
        let restored = Session::restore(land.clone(), &saved)?;
        assert_eq!(restored.save(), saved);
        let (reloaded, fixed) = load()?.matching_placements(&restored)?;
        assert_eq!(reloaded, roster);
        for (id, _, _) in &roster[original..] {
            if restored.world().unit(*id).is_some() {
                assert_eq!(fixed[id], bearings[id]);
            }
        }
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_towers_respect_active_slots_occupied_tiles_and_script_boundaries()
-> Result<(), Box<dyn std::error::Error>> {
    let dir = std::env::var_os("MOON_WD").unwrap();
    let params = Archive::open(std::path::Path::new(&dir))?.parameters()?;
    let bytes = fixture_with_body(
        false,
        &[],
        &[
            b"8,9,0,0,2,100,0,0,-1 EDBST",   // later factory takes precedence
            b"7,9,0,0,15,100,0,0,-1 UCSBST", // later vehicle takes precedence
            b"6,9,0,64,2,50,0,0,-1 EDBST",
            b"6,9,0,0,15,100,0,0,-1 UCSBST", // first tower wins
            b"5,9,0,0,4,100,0,0,-1 EDBST",   // inactive slot
            b"4,9,1,0,2,100,0,0,-1 EDBST",   // underground
            b"3,9,0,0,2,0,0,0,-1 EDBST",     // destroyed
            b"8,9,0,0,15,100,0,0,-1 UCSBFA",
            b"7,9,0,0,2,100,0,0,-1 EDUBU1",
        ],
    );
    let land = Land::flat(32, 64)?;
    let read = |name, slots| {
        Deployment::read_for(
            land.clone(),
            &Mission::from_member(&bytes, 0, name)?,
            &params,
            12,
            slots,
        )
    };
    let public = "Maps\\skirmish.mis";
    let d = read(public, None)?;
    assert_eq!(d.slots(), [2, 15]);
    let game = d.start(2)?;
    let (roster, bearings) = read(public, None)?.matching_placements(&game)?;
    assert_eq!(roster.len(), 3);
    assert_eq!(roster[0].2.hull, "EDUBU1");
    assert_eq!(roster[1].2.hull, "UCSBFA");
    let (id, owner, design) = &roster[2];
    assert_eq!(*owner, Player(0));
    assert_eq!(design.hull, ED_TOWER);
    assert_eq!(bearings[id], 64);
    let unit = game.world().unit(*id).unwrap();
    assert_eq!(unit.hp(), unit.max_hp() / 2);
    assert_eq!(unit.pos(), Pos { x: 6, y: 9 });
    assert_eq!(read("Maps\\!script.mis", None)?.unit_count(), 2);
    assert_eq!(read(public, None)?.deploy_tutorial()?.1.len(), 2);
    assert!(
        read(public, Some(&[2, 15]))?
            .spawns
            .iter()
            .all(|s| s.kind.tutorial())
    );
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_lc_sites_reserve_whole_footprints_and_keep_file_order()
-> Result<(), Box<dyn std::error::Error>> {
    let dir = std::env::var_os("MOON_WD").unwrap();
    let params = Archive::open(std::path::Path::new(&dir))?.parameters()?;
    let bytes = fixture_with_body(
        false,
        &[],
        &[
            // A later ED tower blocks the second tile of this gun. Its
            // first tile stays available for the other owner's battery.
            b"8,12,0,64,15,100,0,0,-1 LCBDE",
            b"8,12,0,64,2,100,0,0,-1 LCBBA",
            b"18,12,0,64,15,100,0,0,-1 LCBPP", // no surviving defense
            b"12,12,0,64,2,100,0,0,-1 LCBPP",  // second tile under the twin gun
            b"13,12,0,64,2,50,0,0,-1 LCBGA",
            b"13,13,0,0,2,100,0,0,-1 LCBNE", // occupied by the twin gun
            b"22,12,0,0,4,100,0,0,-1 LCBNE", // inactive owner
            b"8,13,0,0,2,100,0,0,-1 EDBST",
            b"8,9,0,0,15,100,0,0,-1 UCSBFA",
            b"7,9,0,0,2,100,0,0,-1 EDUBU1",
        ],
    );
    let read = |name, slots| {
        Deployment::read_for(
            Land::flat(32, 64).unwrap(),
            &Mission::from_member(&bytes, 0, name)?,
            &params,
            12,
            slots,
        )
    };
    let public = "Maps\\solar.mis";
    let (world, roster) = read(public, None)?.deploy(2)?;
    let hulls: Vec<_> = roster
        .iter()
        .map(|(_, _, design)| design.hull.as_str())
        .collect();
    assert_eq!(hulls, ["EDUBU1", "UCSBFA", "EDBST", "LCBBA", "LCBGA"]);
    let battery = world.unit(roster[3].0).unwrap();
    assert!(battery.occupies(Pos { x: 9, y: 12 }));
    let (charge, capacity) = battery.battery().unwrap();
    assert_eq!(charge, capacity);
    let (id, owner, design) = &roster[4];
    let gun = world.unit(*id).unwrap();
    assert_eq!(*owner, Player(0));
    assert!(gun.occupies(Pos { x: 13, y: 13 }));
    assert_eq!(gun.hp(), gun.max_hp() / 2);
    assert!(design.parts[..2].iter().all(|part| {
        part.as_ref()
            .is_some_and(|p| p.eq_ignore_ascii_case("LCCSR1"))
    }));
    assert!(!world.powered(*id)); // No controller connects the battery.
    assert_eq!(read("Maps\\!solar.mis", None)?.unit_count(), 2);
    assert_eq!(read(public, None)?.deploy_tutorial()?.1.len(), 2);
    assert!(
        read(public, Some(&[2, 15]))?
            .spawns
            .iter()
            .all(|s| s.kind.tutorial())
    );
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_grids_keep_owner_and_faction_separate_after_reservations()
-> Result<(), Box<dyn std::error::Error>> {
    let dir = std::env::var_os("MOON_WD").unwrap();
    let params = Archive::open(std::path::Path::new(&dir))?.parameters()?;
    let bytes = fixture_with_body(
        false,
        &[],
        &[
            // Slot 2's only UCS gun loses its fourth cell to a later LC
            // placement, leaving the first two free for the ED plant.
            b"12,12,0,64,2,100,0,0,-1 UCSBFO",
            b"12,12,0,64,2,100,0,0,-1 EDBPP",
            b"18,12,0,64,2,100,0,0,-1 UCSBPP", // another owner's guns cannot use it
            b"18,30,0,64,15,100,0,0,-1 EDBPP", // only UCS on this slot
            b"12,30,0,64,15,100,0,0,-1 UCSBPP",
            b"14,12,0,64,2,100,0,0,-1 EDBPP", // later defense takes cell two
            b"22,12,0,64,2,100,0,0,-1 EDBPP", // likewise for a heavy tower
            b"15,12,0,64,2,100,0,0,-1 EDBHT", // preexisting cannon wins below
            b"23,12,0,64,2,100,0,0,-1 EDBHT", // keeps its file order
            b"15,12,0,64,2,50,0,0,-1 EDBBT",
            b"15,30,0,64,15,100,0,0,-1 UCSBFO",
            b"16,31,0,64,15,100,0,0,-1 UCSBHT", // occupied by the four-cell defense
            b"22,12,0,64,4,100,0,0,-1 EDBBT",   // inactive owner
            b"13,13,0,0,2,100,0,0,-1 LCBNE",
            b"8,9,0,0,15,100,0,0,-1 UCSBFA",
            b"7,9,0,0,2,100,0,0,-1 EDUBU1",
        ],
    );
    let read = |name, slots| {
        Deployment::read_for(
            Land::flat(32, 64).unwrap(),
            &Mission::from_member(&bytes, 0, name)?,
            &params,
            12,
            slots,
        )
    };
    let public = "Maps\\grid.mis";
    let deployment = read(public, None)?;
    assert_eq!(deployment.slots(), [2, 15]);
    let (world, roster) = deployment.deploy(2)?;
    let hulls: Vec<_> = roster.iter().map(|(_, _, art)| art.hull.as_str()).collect();
    assert_eq!(
        hulls,
        [
            "EDUBU1", "UCSBFA", "LCBNE", "EDBPP", "UCSBPP", "EDBHT", "EDBBT", "UCSBFO"
        ]
    );
    for &(id, owner, _) in &roster[3..] {
        let u = world.unit(id).unwrap();
        assert_eq!(u.grid_site().unwrap().kind.ed(), owner == Player(0));
    }
    assert!(
        world
            .unit(roster[3].0)
            .unwrap()
            .occupies(Pos { x: 13, y: 12 })
    );
    assert!(
        world
            .unit(roster[7].0)
            .unwrap()
            .occupies(Pos { x: 16, y: 31 })
    );
    assert_eq!(world.unit(roster[5].0).unwrap().pos(), Pos { x: 23, y: 12 });
    let ed = world.unit(roster[6].0).unwrap();
    assert_eq!(ed.hp(), ed.max_hp() / 2);
    assert_eq!(read("Maps\\!grid.mis", None)?.unit_count(), 2);
    assert_eq!(read(public, None)?.deploy_tutorial()?.1.len(), 2);
    // The campaign path also excludes the unarmed ED builder.
    let campaign = read(public, Some(&[2, 15]))?;
    assert_eq!(campaign.unit_count(), 1);
    assert_eq!(campaign.spawns[0].design.hull, "UCSBFA");
    Ok(())
}
