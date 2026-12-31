use super::*;
use crate::Result;
use moon2510::{
    land::Land,
    research::{Mode, Queue},
    skirmish,
};

fn prompt(w: &World, player: Player) -> Result<String> {
    let mut out = Vec::new();
    read_turn(w, player, &b"\n"[..], &mut out)?;
    Ok(String::from_utf8(out)?)
}

fn factory_row(text: &str, unit: UnitId) -> &str {
    let number = unit.get().to_string();
    text.split_once("Shield  Unit\n")
        .unwrap()
        .1
        .lines()
        .find(|line| line.split_whitespace().next() == Some(number.as_str()))
        .unwrap()
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_aegean_separation_warning_keeps_the_first_order() -> Result<()> {
    let data = crate::archive(std::env::var("MOON_WD")?)?;
    let (mission, land) = data.mission("aegeansea")?;
    let params = data.parameters()?;
    for players in [2, 3, 4] {
        let game = crate::Deployment::read(land.clone(), &mission, &params, 12)?
            .start(players)?
            .with_fog()?;
        let w = game.world();
        let before = w.snapshot();
        for viewer in w.players() {
            let unit = w
                .units()
                .find(|u| u.player() == viewer && u.is_factory() && !w.is_airfield(u.id()))
                .unwrap()
                .id();
            let input = format!("build {}\n", unit.get());
            let mut out = Vec::new();
            let orders = read_turn(w, viewer, input.as_bytes(), &mut out)?;
            assert_eq!(orders, Some(vec![Command::Produce { unit }]));
            let text = String::from_utf8(out)?;
            assert_eq!(
                text.matches("No land route").count(),
                usize::from(players == 2)
            );
            assert_eq!(text.contains("stalemate"), players == 2);
            assert_eq!(
                text.contains("restart on a connected map or with LC hovercraft"),
                players == 2
            );
        }
        assert_eq!(w.snapshot(), before);
        if players == 2 {
            let mut later = w.clone();
            later.step()?;
            assert!(!prompt(&later, Player(0))?.contains("No land route"));
        }
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_sixteen_builders_show_team_and_shared_design_for_slot_fifteen() -> Result<()> {
    let data = crate::archive(std::env::var("MOON_WD")?)?;
    let params = data.parameters()?;
    let (mission, land) = data.mission("marenectaris")?;
    let start = skirmish::installed_builders(land, &mission, &params, 16, 12)?;
    let owner = Player(15);
    let default = start.world().factory_terms_for(owner).unwrap();
    let queue = Queue::new(2, Mode::Skirmish)?;
    let design = params
        .ground_designs(&queue)?
        .find(|d| (d.price(), d.ticks()) != default)
        .unwrap();
    let teams = std::array::from_fn::<_, 16, _>(|slot| (slot % 2) as u8);
    let game = start
        .with_builder_design(&params, design.ids)?
        .with_teams(&teams)?
        .with_fog()?;
    let w = game.world();
    let unit = w
        .units()
        .find(|u| u.player() == owner && u.is_builder())
        .unwrap()
        .id();
    let text = prompt(w, owner)?;
    assert!(
        text.contains("P15 T1 YOU")
            && text.contains("P13 T1 ALLY")
            && text.contains("P14 T0 ENEMY")
    );
    assert!(text.contains(&format!(
        "All players share one factory design ({} credits, {} powered ticks)",
        design.price(),
        design.ticks()
    )));
    assert!(!text.contains("design UNIT"));
    let at = build_sites(w, unit, Building::PowerPlant)[0];
    let line = format!("plant {} {} {}", unit.get(), at.x, at.y);
    assert_eq!(
        commands(w, owner, &line).unwrap(),
        [Command::Construct {
            unit,
            building: Building::PowerPlant,
            at
        }]
    );
    assert!(
        commands(w, Player(13), &line)
            .unwrap_err()
            .contains("unknown player unit")
    );
    let error = commands(w, owner, &format!("design {} alternate", unit.get())).unwrap_err();
    assert!(error.contains("--factory-slots"), "{error}");
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_sixteen_builders_can_switch_slot_fifteen_without_changing_its_ally() -> Result<()> {
    let data = crate::archive(std::env::var("MOON_WD")?)?;
    let params = data.parameters()?;
    let (mission, land) = data.mission("marenectaris")?;
    let start = skirmish::installed_builders(land, &mission, &params, 16, 12)?;
    let owner = Player(15);
    let ally = Player(13);
    let default = start.world().factory_terms_for(owner).unwrap();
    let queue = Queue::new(2, Mode::Skirmish)?;
    let design = params
        .ground_designs(&queue)?
        .find(|d| (d.price(), d.ticks()) != default)
        .unwrap();
    let teams = std::array::from_fn::<_, 16, _>(|slot| (slot % 2) as u8);
    let game = start
        .with_builder_design_slots(&params, design.ids, 0xa001)?
        .with_teams(&teams)?
        .with_fog()?;
    let mut w = game.world().clone();
    let alternate = format!(
        "Your factory design is alternate ({} credits, {} powered ticks)",
        design.price(),
        design.ticks()
    );
    for player in [owner, ally, Player(0)] {
        let text = prompt(&w, player)?;
        assert!(
            text.contains(&alternate) && !text.contains("All players share one factory design")
        );
    }
    assert!(prompt(&w, Player(14))?.contains("Your factory design is default"));
    let unit = build_factory(&mut w, owner)?;
    assert!(prompt(&w, owner)?.contains("design UNIT alternate"));
    let line = format!("design {} default", unit.get());
    assert!(commands(&w, ally, &line).is_err());
    let orders = commands(&w, owner, &line).unwrap();
    assert_eq!(
        orders,
        [Command::FactoryDesign {
            unit,
            alternate: false
        }]
    );
    w.issue(owner, orders[0])?;
    assert_eq!(w.factory_terms_for(owner), Some(default));
    assert!(prompt(&w, owner)?.contains("Your factory design is default"));
    assert!(prompt(&w, ally)?.contains(&alternate));
    Ok(())
}

#[test]
fn vehicle_ammunition_keeps_ground_and_shared_guns_distinct() {
    assert_eq!(
        vehicle_ammo_status(false, (0, 60), 1, 1, 2, 1),
        "GROUND AMMO 0/60 EMPTY R2T AIM1T"
    );
    assert_eq!(
        vehicle_ammo_status(true, (3, 100), 1, 1, 0, 0),
        "SHARED AMMO 3/100"
    );
    assert_eq!(
        vehicle_ammo_status(true, (2, 100), 2, 4, 0, 0),
        "SHARED AMMO/GUN 2/100 2/SHOT"
    );
    assert_eq!(
        vehicle_ammo_status(false, (1, 60), 2, 1, 4, 1),
        "GROUND AMMO 1/60 2/SHOT EMPTY R4T AIM1T"
    );
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_preplaced_per_gun_costs_and_stocks_are_private() -> Result<()> {
    let data = crate::archive(std::env::var("MOON_WD")?)?;
    let (mission, land) = data.mission("marevaporum")?;
    let placement = crate::Deployment::read(land, &mission, &data.parameters()?, 12)?;
    let players = u8::try_from(placement.slots().len())?;
    let vaporum = placement.start(players)?;
    for (game, expected) in [(placed_magazines()?, [0, 12, 3]), (vaporum, [6, 6, 0])] {
        let w = game.world();
        assert!(!w.fog_enabled());
        let mut counts = [0; 3];
        for unit in w.units().filter(|u| u.building().is_none()) {
            match (unit.placed_ammo_cost(), unit.linked_guns()) {
                (Some(1), 1) => counts[0] += 1,
                (Some(2), 1) => counts[1] += 1,
                (Some(2), 4) => counts[2] += 1,
                (None, _) => continue,
                unexpected => panic!("unexpected mobile magazine {unexpected:?}"),
            }
        }
        assert_eq!(counts, expected);
        for viewer in w.players() {
            let text = prompt(w, viewer)?;
            let mut has_two = false;
            let mut has_mobile = false;
            for u in w.units().filter(|u| u.building().is_none()) {
                let Some((left, capacity)) = u.placed_ammo() else {
                    continue;
                };
                let row = factory_row(&text, u.id());
                let own = viewer == u.player();
                let two = u.placed_ammo_cost() == Some(2);
                let linked = u.linked_guns() == 4;
                has_mobile |= own;
                has_two |= own && two;
                assert_eq!(left, capacity);
                let kind = if u.shared_anti_air() {
                    "SHARED"
                } else {
                    "GROUND"
                };
                let per_gun = if linked { "/GUN" } else { "" };
                let stock = format!("{kind} AMMO{per_gun} {left}/{capacity}");
                assert_eq!(row.contains(&stock), own, "{row}");
                assert_eq!(row.contains("AMMO"), own, "{row}");
                assert_eq!(row.contains("2/SHOT"), own && two, "{row}");
                assert_eq!(row.contains("AMMO/GUN"), own && linked, "{row}");
                assert_eq!(row.contains("4 LINKED GUNS"), own && linked, "{row}");
                assert!(!row.contains("EMPTY") && !row.contains("AUTO"), "{row}");
            }
            assert_eq!(text.contains("2/SHOT costs"), has_two);
            assert_eq!(text.contains("Vehicles cannot restock"), has_mobile);
        }
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles and run in release for 1200 ticks"]
fn installed_factory_vehicles_show_private_magazines_without_tower_labels() -> Result<()> {
    let (w, products) = armed_products()?;
    assert!(!w.fog_enabled());
    for viewer in w.players() {
        let text = prompt(&w, viewer)?;
        for id in products {
            let vehicle = w.unit(id).unwrap();
            let own = vehicle.player() == viewer;
            let expected = if vehicle.player() == Player(1) {
                "GROUND AMMO 60/60"
            } else {
                "SHARED AMMO 100/100"
            };
            let row = factory_row(&text, id);
            assert_eq!(
                aa_status(vehicle, viewer).as_deref(),
                own.then_some(expected)
            );
            assert_eq!(row.contains(expected), own, "{row}");
            assert_eq!(row.matches("AMMO").count(), usize::from(own), "{row}");
            assert!(!row.contains("AUTO") && !row.contains("Ammo "), "{row}");
        }
    }
    Ok(())
}

#[test]
fn factory_design_syntax_and_hidden_ids() -> Result<()> {
    let unit = UnitId::new(2).unwrap();
    for (name, alternate) in [("default", false), ("alternate", true)] {
        assert_eq!(
            parse_command(&format!("design 2 {name}"), |_| None, |_, _| None),
            Ok(Command::FactoryDesign { unit, alternate })
        );
    }
    for input in [
        "design",
        "design 2",
        "design 0 default",
        "design 2 custom",
        "design 2 default now",
    ] {
        assert!(
            parse_command(input, |_| None, |_, _| None).is_err(),
            "{input}"
        );
    }
    let game = skirmish::start(Land::arena(), None, 12)?.with_fog()?;
    let w = game.world();
    let owner = Player(0);
    let factory = w
        .units()
        .find(|u| u.is_factory() && u.player() == owner)
        .unwrap()
        .id();
    let order = format!("design {} alternate", factory.get());
    assert!(commands(w, owner, &order).is_err());
    assert!(!prompt(w, owner)?.contains("design UNIT"));
    assert_eq!(
        commands(w, Player(1), &order).unwrap_err(),
        commands(w, Player(1), "design 9999 alternate").unwrap_err()
    );
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_placed_factory_terms_and_queue_are_private() -> Result<()> {
    let game = placed_solar_fixture()?;
    for (slot, faction, price, ticks, targets) in [
        (0, "UCS", 400, 700, "GROUND + AIR"),
        (1, "ED", 600, 1200, "GROUND ONLY"),
        (2, "LC", 400, 500, "GROUND + AIR"),
        (3, "UCS", 400, 700, "GROUND + AIR"),
    ] {
        let mut w = game.world().clone();
        let owner = Player(slot);
        let factory = w
            .units()
            .find(|u| u.player() == owner && u.is_factory() && !w.is_airfield(u.id()))
            .unwrap()
            .id();
        let id = factory.get();
        // The base catalog predates the higher LC production costs in Update 21.
        let (price, ticks) = if slot == 2 && w.vehicle_cost(factory) == 300 {
            (300, 400)
        } else {
            (price, ticks)
        };
        assert_eq!(w.credits(owner), 600);
        assert!(commands(&w, owner, &format!("design {id} alternate")).is_err());
        let order = commands(&w, owner, &format!("build {id}")).unwrap();
        assert_eq!(order, [Command::Produce { unit: factory }]);
        w.issue(owner, order[0])?;
        assert_eq!(w.credits(owner), 600 - price);
        let profile = w.factory_profile(owner, factory).unwrap();
        for viewer in w.players() {
            let text = prompt(&w, viewer)?;
            assert!(!text.contains("design UNIT"));
            let row = factory_row(&text, factory);
            let magazine = if slot == 1 {
                "GROUND AMMO 60"
            } else {
                "SHARED AMMO 100"
            };
            assert_eq!(row.contains(magazine), owner == viewer, "{row}");
            if owner == viewer {
                let demand = if slot == 2 { 100 } else { 50 };
                assert!(
                    row.contains(&format!("Power switch on  Demand {demand} PWR")),
                    "{row}"
                );
                assert!(!row.contains("Sale value"));
                assert!(
                    row.contains(&format!(
                        "{faction} VEHICLE ({price} credits, {ticks} ticks)  {targets}"
                    )),
                    "{row}"
                );
                assert!(
                    row.contains(&format!(
                        "RANGE {}  VOLLEY {}",
                        profile.range_text(),
                        profile.damage
                    )),
                    "{row}"
                );
                assert!(row.contains(&format!("{ticks} ticks left")), "{row}");
            } else {
                assert!(placed_factory_status(&w, viewer, factory).is_none());
                assert!(
                    !row.contains("Power switch") && !row.contains("Demand"),
                    "{row}"
                );
                assert!(
                    row.ends_with("Factory") && !row.contains("VEHICLE") && !row.contains("queued"),
                    "{row}"
                );
            }
        }
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_placed_courier_controls_and_queues_are_private() -> Result<()> {
    let game = placed_solar_fixture()?;
    // UCS and LC share a team so either can fund the other's Update 21 order.
    for (owner, ally, airfield) in [(Player(0), Player(2), true), (Player(2), Player(0), false)] {
        let mut w = game.world().clone();
        let unit = w
            .units()
            .find(|u| u.player() == owner && w.courier_terms(u.id()).is_some())
            .unwrap()
            .id();
        assert_eq!(w.is_airfield(unit), airfield);
        let (price, ticks) = w.courier_terms(unit).unwrap();
        assert!(matches!(price, 400 | 800));
        assert_eq!(ticks, 300);
        let id = unit.get();
        let order = format!("courier {id}");
        if price > w.credits(owner) {
            assert!(commands(&w, owner, &order).is_err());
        }
        w.issue(
            ally,
            Command::Give {
                to: owner,
                amount: 600,
            },
        )?;
        let credits = w.credits(owner);
        for action in [format!("build {id}"), format!("repeat {id} on")] {
            if airfield {
                assert!(
                    commands(&w, owner, &action)
                        .unwrap_err()
                        .contains("use courier")
                );
            } else {
                assert!(commands(&w, owner, &action).is_ok());
                let err = commands(&w, owner, &format!("{action}, {order}")).unwrap_err();
                assert!(err.contains("turn repeat off"), "{err}");
                assert!(commands(&w, owner, &format!("{order}, {action}")).is_err());
            }
        }
        let buy = commands(&w, owner, &order).unwrap();
        assert_eq!(buy, [Command::ProduceCourier { unit }]);
        w.issue(owner, buy[0])?;
        assert_eq!(w.credits(owner), credits - price);
        assert!(w.courier_queued(unit));
        assert!(
            commands(&w, owner, &order)
                .unwrap_err()
                .contains("empty the")
        );
        for viewer in w.players() {
            let text = prompt(&w, viewer)?;
            let row = factory_row(&text, unit);
            if viewer == owner {
                let help = if airfield {
                    "courier AIRFIELD_ID"
                } else {
                    "courier FACTORY_ID"
                };
                assert!(text.contains(help) && text.contains("Couriers launch empty"));
                assert!(text.contains("move COURIER_ID X Y"));
                assert!(text.contains("supply COURIER_ID TARGET_ID"));
                assert!(
                    text.contains("40 powered ticks")
                        && text.contains("30 ticks near your depleted tower")
                        && text.contains("stationary vehicle")
                );
                assert!(
                    row.contains(&format!("COURIER ({price} credits, 300 ticks)")),
                    "{row}"
                );
                assert!(
                    row.contains("building, courier queued, 300 ticks left"),
                    "{row}"
                );
                assert_eq!(row.contains("VEHICLE"), !airfield, "{row}");
                assert!(!row.contains("Repeat"), "{row}");
            } else {
                let label = if airfield { "Airfield" } else { "Factory" };
                assert!(row.ends_with(label), "{row}");
                assert!(!row.contains("queued") && !row.contains("COURIER"), "{row}");
            }
        }
        w.issue(owner, Command::PauseProduction { paused: true })?;
        assert!(factory_row(&prompt(&w, owner)?, unit).contains("paused, courier queued"));
        let cancel = commands(&w, owner, &format!("cancel {id}")).unwrap();
        w.issue(owner, cancel[0])?;
        assert!(!w.courier_queued(unit));
        assert_eq!(w.credits(owner), credits);
        assert_eq!(
            factory_row(&prompt(&w, owner)?, unit).contains("Repeat off"),
            !airfield
        );
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_courier_load_target_and_progress_stay_private() -> Result<()> {
    let (mut w, courier) = loading_courier()?;
    let owner = Player(0);
    assert!(!w.fog_enabled());
    let (center, elapsed, ticks) = w.courier_service(courier).unwrap();
    assert!(w.unit(center).unwrap().is_supply_center());
    assert_eq!(ticks, 40);
    let id = courier.get();
    let before = w.snapshot();
    let unknown = commands(&w, owner, &format!("supply {id} 9999")).unwrap_err();
    assert_eq!(unknown, "Command 1, unknown player unit");
    for site in w
        .units()
        .filter(|u| u.is_supply_center() && u.player() != owner)
    {
        let order = format!("supply {id} {}", site.id().get());
        // A real allied or enemy site, or the courier seen from that player's
        // terminal, must produce the same error as an unknown ID.
        for player in [owner, site.player()] {
            assert_eq!(commands(&w, player, &order).unwrap_err(), unknown);
        }
    }
    assert_eq!(w.snapshot(), before);
    let status = format!("COURIER LOAD 0/500  LOAD #{} {elapsed}/40T", center.get());
    for viewer in w.players() {
        let text = prompt(&w, viewer)?;
        let row = factory_row(&text, courier);
        if viewer == owner {
            assert!(row.contains(&status), "{row}");
        } else {
            assert!(row.ends_with("Courier") && !row.contains("LOAD"), "{row}");
        }
    }
    for _ in 0..ticks {
        w.step()?;
    }
    assert_eq!(w.courier_service(courier), None);
    let before = w.snapshot();
    let batch = format!("stop {id}, supply {id} {}", center.get());
    let error = commands(&w, owner, &batch).unwrap_err();
    assert!(
        error.contains("Command 2, no supply landing available"),
        "{error}"
    );
    assert_eq!(w.snapshot(), before);
    for viewer in w.players() {
        assert_eq!(
            supply_status(&w, w.unit(courier).unwrap(), viewer),
            (viewer == owner).then(|| "COURIER LOAD 500/500".to_owned())
        );
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_placed_factory_switches_preserve_paid_work_and_show_released_power() -> Result<()> {
    let game = placed_solar_fixture()?;
    let mut w = game.world().clone();
    let solar = Player(2);
    let spare = w.spare_power(solar).unwrap();
    let factories: Vec<_> = w
        .units()
        .filter(|u| u.is_factory())
        .map(|u| (u.player(), u.id()))
        .collect();
    assert_eq!(factories.len(), 19);
    assert_eq!(w.grid_power().len(), 314);
    let unit = factories
        .iter()
        .find(|(owner, _)| *owner == solar)
        .unwrap()
        .1;
    let id = unit.get();
    let ticks = w.vehicle_ticks(unit);
    let batch = format!("power {id} off, build {id}");
    assert!(
        commands(&w, solar, &batch)
            .unwrap_err()
            .contains("Command 2, production requires power")
    );
    assert!(w.power_enabled(unit));
    for action in ["sell", "unsell"] {
        assert!(
            commands(&w, solar, &format!("{action} {id}"))
                .unwrap_err()
                .contains("cannot be sold")
        );
    }
    let buy = commands(&w, solar, &format!("build {id}")).unwrap();
    w.issue(solar, buy[0])?;
    for &(owner, factory) in &factories {
        let off = commands(&w, owner, &format!("power {} off", factory.get())).unwrap();
        assert_eq!(
            off,
            [Command::Power {
                unit: factory,
                enabled: false
            }]
        );
        w.issue(owner, off[0])?;
    }
    assert_eq!(w.grid_power().len(), 299);
    assert_eq!(w.spare_power(solar), Some(spare + 400));
    for viewer in w.players() {
        let text = prompt(&w, viewer)?;
        let grid = placed_grid(&w, viewer);
        assert_eq!(
            text.contains(&format!("Spare power {}", spare + 400)),
            viewer == solar
        );
        for &(owner, factory) in &factories {
            let row = factory_row(&text, factory);
            let demand = if owner == solar { 100 } else { 50 };
            assert_eq!(
                row.contains(&format!("Power switch off  Demand {demand} PWR")),
                owner == viewer,
                "{row}"
            );
            assert_eq!(
                grid.as_ref()
                    .and_then(|g| g.factory_power(w.unit(factory).unwrap())),
                (owner == viewer && owner != solar).then_some(false)
            );
            assert_eq!(row.contains("without power"), owner == viewer, "{row}");
            assert_eq!(
                row.contains(&format!("1 queued, {ticks} ticks left")),
                viewer == solar && factory == unit,
                "{row}"
            );
        }
    }
    let on = commands(&w, solar, &format!("power {id} on")).unwrap();
    w.issue(solar, on[0])?;
    assert_eq!(w.spare_power(solar), Some(spare + 300));
    let text = prompt(&w, solar)?;
    let row = factory_row(&text, unit);
    assert!(row.contains("Power switch on  Demand 100 PWR"), "{row}");
    assert!(
        row.contains(&format!("Factory building, 1 queued, {ticks} ticks left")),
        "{row}"
    );
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_factory_design_preview_and_build_use_the_same_terms() -> Result<()> {
    let data = crate::archive(std::env::var("MOON_WD")?)?;
    let params = data.parameters()?;
    let (mission, land) = data.mission("Every Army")?;
    let game = skirmish::installed_builders(land, &mission, &params, 2, 12)?;
    let owner = Player(0);
    let default = game.world().factory_terms_for(owner).unwrap();
    let queue = Queue::new(2, Mode::Skirmish)?;
    let alt = params
        .ground_designs(&queue)?
        .filter(|d| (d.price(), d.ticks()) != default)
        .min_by_key(|d| d.price())
        .unwrap();
    let game = game.with_builder_design_slots(&params, alt.ids, 0b10)?;
    let mut w = game.world().clone();
    let unit = build_factory(&mut w, owner)?;
    let id = unit.get();
    let old = format!(
        "Design default ({} credits, {} powered ticks)",
        default.0, default.1
    );
    let new = format!(
        "Design alternate ({} credits, {} powered ticks)",
        alt.price(),
        alt.ticks()
    );
    let view = prompt(&w, owner)?;
    assert!(view.contains(&old) && view.contains("design UNIT alternate"));
    let switch = format!("design {id} alternate");
    let before = w.snapshot();
    for (input, reason) in [
        (format!("build {id}, {switch}"), "empty the queue"),
        (format!("repeat {id} on, {switch}"), "turn repeat off"),
        (format!("sell {id}, {switch}"), "unsell"),
    ] {
        let error = commands(&w, owner, &input).unwrap_err();
        assert!(
            error.contains("Command 2") && error.contains(reason),
            "{error}"
        );
    }
    let input =
        format!("build {id}, cancel {id}, repeat {id} on, repeat {id} off, {switch}, build {id}");
    let orders = commands(&w, owner, &input).unwrap();
    assert_eq!(w.snapshot(), before);
    let credits = w.credits(owner);
    for order in orders {
        w.issue(owner, order)?;
    }
    assert_eq!(w.credits(owner), credits - alt.price());
    assert_eq!(w.unit(unit).unwrap().production(), Some((1, alt.ticks())));
    assert!(prompt(&w, owner)?.contains(&new));
    let other = prompt(&w, Player(1))?;
    assert!(other.contains("Factory") && !other.contains(&new));
    for _ in 0..alt.ticks() {
        w.step()?;
    }
    for order in commands(&w, owner, &format!("design {id} default")).unwrap() {
        w.issue(owner, order)?;
    }
    let view = prompt(&w, owner)?;
    assert!(view.contains(&old) && view.contains("Alternate design"));
    assert!(!prompt(&w, Player(1))?.contains("Alternate design"));
    Ok(())
}

fn build_factory(w: &mut World, owner: Player) -> Result<UnitId> {
    let builder = w
        .units()
        .find(|u| u.player() == owner && u.is_builder())
        .unwrap()
        .id();
    for building in [Building::PowerPlant, Building::Factory] {
        let at = build_sites(w, builder, building)[0];
        w.issue(
            owner,
            Command::Construct {
                unit: builder,
                building,
                at,
            },
        )?;
        for _ in 0..w.construction_ticks(building).unwrap() {
            w.step()?;
        }
    }
    let unit = w
        .units()
        .find(|u| u.is_factory() && u.player() == owner)
        .unwrap()
        .id();
    Ok(unit)
}
