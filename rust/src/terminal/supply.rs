use super::*;
use crate::Result;

fn prompt(w: &World, viewer: Player) -> Result<String> {
    let mut out = Vec::new();
    read_turn(w, viewer, &b"\n"[..], &mut out)?;
    Ok(String::from_utf8(out)?)
}

#[test]
fn supply_shortcut_resolves_owned_ids_to_a_single_move() {
    let unit = UnitId::new(4).unwrap();
    let target = UnitId::new(8).unwrap();
    let to = Pos { x: 21, y: 23 };
    let owned = |id| (id == unit || id == target).then_some(Pos { x: 8, y: 9 });
    assert_eq!(
        parse_command("supply 4 8", owned, |craft, site| {
            assert_eq!((craft, site), (unit, target));
            Some(to)
        }),
        Ok(Command::Move { unit, to })
    );
    for input in [
        "supply",
        "supply 4",
        "supply 0 8",
        "supply 4 -1",
        "supply 4 8 9",
    ] {
        assert!(
            parse_command(input, owned, |_, _| Some(to)).is_err(),
            "{input}"
        );
    }
    for input in ["supply 6 8", "supply 4 6"] {
        assert_eq!(
            parse_command(input, owned, |_, _| panic!("queried non-owned ID")),
            Err("unknown player unit")
        );
    }
}

#[test]
fn supply_masks_hidden_and_other_layer_ids() {
    let w = tunnel_fixture();
    let owner = Player(0);
    let unknown = commands(&w, owner, "supply 1 9999").unwrap_err();
    assert_eq!(unknown, "Command 1, unknown player unit");
    // Unit 2 belongs to the player underground. Unit 3 is hidden by fog.
    for input in ["supply 1 2", "supply 2 1", "supply 1 3", "supply 3 1"] {
        assert_eq!(commands(&w, owner, input).unwrap_err(), unknown);
    }
}

#[test]
fn public_courier_reports_stock_target_and_elapsed_ticks() {
    let site = UnitId::new(26).unwrap();
    assert_eq!(courier_line(0, None), "COURIER LOAD 0/500");
    assert_eq!(
        courier_line(110, Some((site, true, 39, World::COURIER_LOAD_TICKS))),
        "COURIER LOAD 110/500  LOAD #26 39/40T"
    );
    assert_eq!(
        courier_line(500, Some((site, false, 5, World::COURIER_DELIVERY_TICKS))),
        "COURIER LOAD 500/500  DELIVER #26 5/30T"
    );
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_mare_nectaris_offers_supply_switches_without_factories() -> Result<()> {
    let data = crate::archive(std::env::var("MOON_WD")?)?;
    let (mission, land) = data.mission("marenectaris")?;
    let game = crate::Deployment::read(land, &mission, &data.parameters()?, 12)?.start(5)?;
    let w = game.world();
    assert_eq!(w.units().count(), 43);
    for viewer in w.players() {
        let text = prompt(w, viewer)?;
        assert!(!text.contains("pauses a placed factory"));
        assert!(!text.contains("Grid guns powered") && !text.contains("Powered defense towers"));
        assert_eq!(text.contains("Spare power"), viewer == Player(4));
        assert_eq!(text.contains("switch a supply center"), viewer != Player(2));
        assert_eq!(text.contains("Demand 50 PWR"), viewer != Player(2));
        let Some(center) = w
            .units()
            .find(|u| u.player() == viewer && u.is_supply_center())
        else {
            assert_eq!(viewer, Player(2));
            continue;
        };
        let id = center.id().get();
        assert!(w.powered(center.id()));
        assert!(commands(w, viewer, &format!("power {id} off")).is_ok());
        assert!(
            commands(w, viewer, &format!("sell {id}"))
                .unwrap_err()
                .contains("cannot be sold")
        );
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_supply_center_loads_and_switches_are_private_even_without_fog() -> Result<()> {
    let mut w = placed_solar_fixture()?.world().clone();
    let solar = Player(2);
    let spare = w.spare_power(solar).unwrap();
    let centers: Vec<_> = w
        .units()
        .filter(|u| u.is_supply_center())
        .map(|u| (u.player(), u.id()))
        .collect();
    assert_eq!(centers.len(), 8);
    assert!(!w.fog_enabled());
    assert_eq!(w.units().filter(|u| u.grid_kind().is_some()).count(), 306);
    assert_eq!(w.units().filter(|u| u.lc_kind().is_some()).count(), 128);
    for &(owner, unit) in &centers {
        assert!(w.power_enabled(unit) && w.powered(unit));
        let id = unit.get();
        for action in ["sell", "unsell"] {
            assert!(
                commands(&w, owner, &format!("{action} {id}"))
                    .unwrap_err()
                    .contains("cannot be sold")
            );
        }
        assert!(commands(&w, owner, &format!("courier {id}")).is_err());
        let other = Player((owner.0 + 1) % 4);
        assert!(commands(&w, other, &format!("power {id} off")).is_err());
    }

    for (setting, status, powered, released) in
        [("off", "offline", 308, 100), ("on", "powered", 314, 0)]
    {
        for &(owner, unit) in &centers {
            let line = format!("power {} {setting}", unit.get());
            let orders = commands(&w, owner, &line).unwrap();
            assert_eq!(
                orders,
                [Command::Power {
                    unit,
                    enabled: setting == "on"
                }]
            );
            w.issue(owner, orders[0])?;
        }
        assert_eq!(w.grid_power().len(), powered);
        assert_eq!(w.spare_power(solar), Some(spare + released));
        for viewer in w.players() {
            let text = prompt(&w, viewer)?;
            let owns = centers.iter().any(|&(p, _)| p == viewer);
            assert_eq!(text.contains("switch a supply center"), owns);
            assert_eq!(text.contains("Supply centers load landed couriers"), owns);
            assert_eq!(
                text.contains(&format!("Spare power {}", spare + released)),
                viewer == solar
            );
            let rows = text.split_once("Shield  Unit\n").unwrap().1;
            for &(owner, unit) in &centers {
                let name = match owner.0 {
                    0 | 3 => "UCS SUPPLY CENTER",
                    1 => "ED SUPPLY CENTER",
                    2 => "LC SUPPLY CENTER",
                    _ => unreachable!(),
                };
                let id = unit.get().to_string();
                let row = rows
                    .lines()
                    .find(|r| r.split_whitespace().next() == Some(id.as_str()))
                    .unwrap();
                assert!(
                    !row.contains("Sale value") && !row.contains("AMMO"),
                    "{row}"
                );
                if owner == viewer {
                    assert!(
                        row.ends_with(&format!(
                            "Power switch {setting}  Demand 50 PWR  {name} {status}"
                        )),
                        "{row}"
                    );
                } else {
                    assert!(row.ends_with(name), "{row}");
                    assert!(
                        !row.contains("Power switch") && !row.contains("Demand"),
                        "{row}"
                    );
                }
            }
        }
    }
    Ok(())
}
