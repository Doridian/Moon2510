use super::*;
use crate::display::{App, MouseButton, PhysicalSize, TICKS_PER_TURN, tests::client};
use moon2510::skirmish;

#[test]
fn sprite_and_mesh_muzzle_flashes_follow_the_camera_exactly_once() -> crate::Result<()> {
    use crate::display::{facing::Facing, models::Models};
    use std::f32::consts::{FRAC_PI_2, PI};

    let mut world = World::new(moon2510::land::Land::flat(32, 32)?, 12);
    let unit = world.spawn(Player(0), Pos { x: 14, y: 16 })?;
    let target = world.spawn(Player(1), Pos { x: 16, y: 16 })?;
    let mut models = Models::default();
    models.add_skirmish_models(&world);
    let mut state = client().state.unwrap();
    state.game = crate::Session::new(world, 2)?.with_fog()?;
    let mut app = App::new(state);
    app.model = Some(std::sync::Arc::new(models));
    app.queue(&[Command::Attack { unit, target }])?;
    app.submit()?;
    let state = app.state.as_ref().unwrap();
    let world = app.visible_world(state);
    let shooter = world.unit(unit).unwrap();
    let victim = world.unit(target).unwrap();
    assert!(
        world
            .visual_shots_with_source(Layer::Surface)
            .any(|(id, ..)| id == unit)
    );
    let local = app.headings.sample(unit, app.phase);
    let models = app.model.as_ref().unwrap();
    let index = models.visible_index(shooter, world, state.player).unwrap();
    for (perspective, yaw) in [(false, PI), (true, FRAC_PI_2), (true, PI)] {
        app.camera.perspective = perspective;
        app.camera.yaw = yaw;
        for symbols in [true, false] {
            app.symbols_only = symbols;
            let mut c = Canvas::new(1200, 740);
            c.no_hud = true;
            app.frame(&mut c, state);
            let view = app.board_view(&c, world);
            let (center, size) = view.unit_symbol(shooter);
            let (end, other) = view.unit_symbol(victim);
            let tip = if symbols {
                let angle = if perspective { yaw } else { 0. };
                let screen = Facing {
                    hull: local.hull + angle,
                    turret: local.turret + angle,
                };
                art::vehicle_muzzle(center, size, screen)
            } else {
                assert!(c.placements.instances.contains_key(&index));
                models
                    .projected_muzzle(&c, (center, size), index, unit, local, 0)
                    .unwrap()
            };
            let mut expected = Canvas::new(1200, 740);
            art::shot(&mut expected, center, end, size.min(other), Some(tip), None);
            assert!(
                c.vertices[c.placements.split..]
                    .windows(expected.vertices.len())
                    .any(|row| {
                        row.iter()
                            .zip(&expected.vertices)
                            .all(|(a, b)| a.pos == b.pos && a.color == b.color)
                    }),
                "perspective={perspective}, yaw={yaw}, symbols={symbols}"
            );
        }
    }
    Ok(())
}

// The barrel, the tracer and the tiles have to agree on one direction. A
// target due east hides a mistake in the foreshortening, a diagonal doesn't.
#[test]
fn diagonal_barrels_point_at_their_target_on_both_boards() -> crate::Result<()> {
    use crate::display::models::Models;
    use std::f32::consts::FRAC_PI_4;

    for (dx, dy) in [(2, -2), (2, 2), (-2, 2), (-2, -2), (1, -2), (2, -1)] {
        let at = |dx: i32, dy: i32| Pos {
            x: (16 + dx) as u16,
            y: (16 + dy) as u16,
        };
        let mut world = World::new(moon2510::land::Land::flat(32, 32)?, 12);
        let unit = world.spawn(Player(0), at(0, 0))?;
        let target = world.spawn(Player(1), at(dx, dy))?;
        let mut models = Models::default();
        models.add_skirmish_models(&world);
        let mut state = client().state.unwrap();
        state.game = crate::Session::new(world, 2)?.with_fog()?;
        let mut app = App::new(state);
        app.model = Some(std::sync::Arc::new(models));
        app.queue(&[Command::Attack { unit, target }])?;
        app.submit()?;
        let state = app.state.as_ref().unwrap();
        let world = app.visible_world(state);
        let (shooter, victim) = (world.unit(unit).unwrap(), world.unit(target).unwrap());
        app.camera.focus = [16.5, 16.5];
        let models = app.model.as_ref().unwrap();
        let index = models.visible_index(shooter, world, state.player).unwrap();
        for (perspective, yaw) in [(false, 0.), (true, 0.), (true, FRAC_PI_4), (true, -2.)] {
            app.camera.perspective = perspective;
            app.camera.yaw = yaw;
            app.symbols_only = false;
            let mut c = Canvas::new(1200, 740);
            c.no_hud = true;
            app.frame(&mut c, state);
            let view = app.board_view(&c, world);
            let ([x, y], size) = view.unit_symbol(shooter);
            let ([ex, ey], _) = view.unit_symbol(victim);
            let facing = view.facing(app.headings.sample(unit, app.phase));
            let mut turned = facing;
            turned.turret += view.yaw();
            let [mx, my] = art::vehicle_muzzle([x, y], size, turned);
            let [instance] = c.placements.instances[&index].as_slice() else {
                panic!("expected only the shooter's mesh")
            };
            let (sin, cos) = turned.turret.sin_cos();
            let drawn = instance.angles.as_chunks::<2>().0;
            assert!(
                drawn
                    .iter()
                    .any(|[s, c]| (s - sin).abs() < 0.001 && (c - cos).abs() < 0.001),
                "mesh {dx},{dy} perspective={perspective} yaw={yaw}: {drawn:?}"
            );
            {
                let (a, b) = ((my - y).atan2(mx - x), (ey - y).atan2(ex - x));
                let off = (a - b + std::f32::consts::PI).rem_euclid(std::f32::consts::TAU)
                    - std::f32::consts::PI;
                assert!(
                    off.to_degrees().abs() < 3.,
                    "symbol {dx},{dy} perspective={perspective} yaw={yaw}: {} degrees off",
                    off.to_degrees()
                );
            }
        }
    }
    Ok(())
}

#[test]
fn heavy_volley_selects_the_center_flanks_or_all_three_per_source() {
    let [center, flanks, all, other] = [1, 2, 3, 4].map(|n| UnitId::new(n).unwrap());
    // Interleave several batteries with a conventional two-gun tower.
    // Only the ED heavy tower's two-shot volley skips the center mount.
    let shots = [all, flanks, other, center, all, other, flanks, all];
    let next = muzzle_slots(shots.into_iter().filter(|&id| id != other));
    assert_eq!(shots.map(next), [0, 1, 0, 0, 1, 1, 2, 2]);
}

#[test]
fn tower_shortcut_has_its_own_slot_only_for_equipped_builders() -> crate::Result<()> {
    let game = skirmish::builders(2, 12)?;
    let world = game.world();
    assert_eq!(build_key(world, KeyCode::KeyK), None);
    assert_eq!(build_menu(world), &TOWER_MENU[..5]);
    let (shortcut, label, building) = TOWER_MENU[5];
    assert_eq!(
        (shortcut, label, building),
        (KeyCode::KeyK, "K", Building::Tower)
    );
    assert!(TOWER_MENU[..5].iter().all(|&(k, _, _)| k != shortcut));
    for (width, height) in [(800, 500), (1200, 740), (1800, 740)] {
        let c = Canvas::new(width, height);
        let [x, y, w] = button_bounds(&c, &TOWER_MENU, 5);
        assert!(x + w < 880.);
        assert!(speed_button(&c, [x + w / 2., y]).is_none());
        assert!(power_box(&c)[1] + power_box(&c)[3] < y);
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_builder_places_repeated_towers_and_inspects_the_shared_gun() -> crate::Result<()> {
    let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
    let data = crate::Archive::open(&wd)?;
    let (map, land) = data.mission("Every Army")?;
    let mut state = client().state.unwrap();
    state.game = skirmish::installed_builders(land, &map, &data.parameters()?, 2, 12)?;
    state.remaining = 4000;
    let player = state.player;
    let mut app = App::new(state);
    let size = PhysicalSize::new(1200, 740);
    let mut c = Canvas::new(size.width, size.height);
    let building = Building::Tower;
    let unit = app.single().expect("starting builder");
    let mut towers = Vec::new();
    for pointer in [false, true] {
        let world = app.state.as_ref().unwrap().game.world();
        let price = world.construction_cost(building).unwrap();
        let ticks = world.construction_ticks(building).unwrap();
        let credits = world.credits(player);
        assert_eq!(build_menu(world), TOWER_MENU);
        assert_eq!(build_key(world, KeyCode::KeyZ), None);
        assert_eq!(world.construction_demand(building), Some(0));
        assert!(!already_built(world, player, building));
        app.selected = [unit].into();
        if pointer {
            let [x, y, width] = button_bounds(&c, &TOWER_MENU, 5);
            app.cursor = [x + width / 2., y + BUTTON_HEIGHT / 2.];
            app.click(size, MouseButton::Left)?;
        } else {
            app.key(KeyCode::KeyK)?;
        }
        assert_eq!(app.placing, Some(building));
        let state = app.state.as_ref().unwrap();
        let at = app.sites(state)[0];
        let view = app.board_view(&c, state.game.world());
        app.cursor = view.center(at);
        app.frame(&mut c, state);
        app.click(size, MouseButton::Right)?;
        assert_eq!(app.inputs, [Command::Construct { unit, at, building }]);
        assert_eq!(app.placing, None);
        for _ in (0..ticks).step_by(TICKS_PER_TURN) {
            app.submit()?;
        }
        app.show_frame(TICKS_PER_TURN);
        let state = app.state.as_ref().unwrap();
        let world = state.game.world();
        assert_eq!(world.credits(player), credits - price);
        let tower = world.unit_at(at).unwrap();
        assert_eq!(tower.building(), Some(building));
        assert_eq!(tower.placed_ammo(), None);
        assert!(tower.shared_anti_air() && tower.can_attack_ground());
        assert!(world.powered(tower.id()));
        let label = selected_text(world, Some(tower.id()), None);
        assert!(label.contains("SMALL TOWER"), "{label}");
        c.vertices.clear();
        view.weapon_reach(&mut c, world, Player(1), tower);
        assert!(c.vertices.is_empty());
        view.weapon_reach(&mut c, world, player, tower);
        assert!(!c.vertices.is_empty());
        towers.push(tower.id());
    }
    app.selected.clear();
    for &id in &towers {
        app.key(KeyCode::Digit8)?;
        assert_eq!(app.single(), Some(id));
        app.show_range = true;
        app.frame(&mut c, app.state.as_ref().unwrap());
    }
    app.key(KeyCode::KeyO)?;
    assert_eq!(
        app.inputs,
        [Command::Power {
            unit: towers[1],
            enabled: false
        }]
    );
    app.submit()?;
    app.show_frame(TICKS_PER_TURN);
    let state = app.state.as_ref().unwrap();
    assert_eq!(app.power_switch(state).unwrap().status, "MANUAL OFF");
    assert!(state.game.world().powered(towers[0]));
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_placed_defense_ammo_follows_the_selected_viewer() -> crate::Result<()> {
    let mut state = client().state.unwrap();
    state.game = crate::terminal::placed_solar_fixture()?;
    let world = state.game.world();
    let ids = [
        world
            .units()
            .find(|u| u.building() == Some(Building::Tower)),
        world.units().find(|u| u.lc_kind() == Some(0)),
        world
            .units()
            .find(|u| u.grid_kind() == Some(GridKind::EdTower)),
        world
            .units()
            .find(|u| u.grid_kind() == Some(GridKind::EdHeavy)),
        world
            .units()
            .find(|u| u.grid_kind() == Some(GridKind::UcsTriple)),
    ]
    .map(|u| u.unwrap().id());
    let mut app = App::new(state);
    for id in ids {
        app.selected = [id].into();
        for viewer in [Player(0), Player(1), Player(2), Player(3)] {
            app.state.as_mut().unwrap().player = viewer;
            let state = app.state.as_ref().unwrap();
            let site = app.visible_world(state).unit(id).unwrap();
            let status = crate::terminal::aa_status(site, site.player()).unwrap();
            let (rounds, capacity) = site.placed_ammo().unwrap();
            assert!(status.contains(&format!("AMMO/GUN {rounds}/{capacity}")));
            if site.grid_kind() == Some(GridKind::EdHeavy) {
                let (left, max) = site.flank_ammo().unwrap();
                assert!(status.contains(&format!("{left}/{max} DUAL")), "{status}");
            }
            let mut c = Canvas::new(1200, 740);
            app.frame(&mut c, state);
            let mut expected = Canvas::new(1200, 740);
            let scale = (600. / (9. * status.len() as f32)).min(1.18);
            expected.text(24., c.h - BOTTOM + 26., &status, scale, MUTED);
            let present = c.vertices.windows(expected.vertices.len()).any(|vertices| {
                vertices
                    .iter()
                    .zip(&expected.vertices)
                    .all(|(a, b)| a.pos == b.pos && a.color == b.color)
            });
            assert_eq!(present, viewer == site.player(), "{viewer:?} {status}");
        }
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_supply_centers_only_offer_power_to_the_owner() -> crate::Result<()> {
    let mut state = client().state.unwrap();
    state.game = crate::terminal::placed_solar_fixture()?;
    let mut app = App::new(state);
    let canvas = Canvas::new(800, 500);
    let [x, y, w, h] = power_box(&canvas);
    let point = [x + w / 2., y + h / 2.];
    for (kind, name) in [
        (Some(GridKind::EdSupply), "ED SUPPLY CENTER"),
        (Some(GridKind::UcsSupply), "UCS SUPPLY CENTER"),
        (None, "LC SUPPLY CENTER"),
    ] {
        let world = app.state.as_ref().unwrap().game.world();
        let center = world
            .units()
            .find(|u| u.is_supply_center() && u.grid_kind() == kind)
            .unwrap();
        let unit = center.id();
        let owner = center.player();
        let details = selected_text(world, Some(unit), None);
        assert!(details.ends_with(name), "{details}");
        assert!(center.production().is_none() && center.placed_ammo().is_none());
        app.selected = [unit].into();
        for viewer in [Player(0), Player(1), Player(2), Player(3)] {
            app.state.as_mut().unwrap().player = viewer;
            let state = app.state.as_ref().unwrap();
            assert!(app.sale_control(state).is_none());
            assert_eq!(app.power_switch(state).is_some(), owner == viewer);
            assert_eq!(
                app.builder_hud_hit(&canvas, state, point),
                (owner == viewer).then_some(KeyCode::KeyO)
            );
        }
        app.state.as_mut().unwrap().player = owner;
        app.cursor = point.map(|v| v * canvas.scale);
        app.click(PhysicalSize::new(800, 500), MouseButton::Left)?;
        assert_eq!(
            app.inputs,
            [Command::Power {
                unit,
                enabled: false
            }]
        );
        let state = app.state.as_ref().unwrap();
        assert_eq!(app.power_switch(state).unwrap().status, "POWER OFF QUEUED");
        let mut frame = Canvas::new(800, 500);
        app.frame(&mut frame, state);
        let mut expected = Canvas::new(800, 500);
        let repair = if kind.is_none() {
            "  REPAIR +1/16T"
        } else {
            ""
        };
        let details = format!("{details}{repair}  50 PWR  POWER OFF QUEUED");
        let scale = (600. / (9. * details.len() as f32)).min(1.65);
        expected.text(24., frame.h - BOTTOM + 19., &details, scale, PAPER);
        assert!(
            frame
                .vertices
                .windows(expected.vertices.len())
                .any(|row| row
                    .iter()
                    .zip(&expected.vertices)
                    .all(|(a, b)| a.pos == b.pos && a.color == b.color)),
            "{details}"
        );
        app.key(KeyCode::Backspace)?;
        assert!(app.inputs.is_empty());
        assert_eq!(
            app.power_switch(app.state.as_ref().unwrap())
                .unwrap()
                .status,
            "POWERED"
        );
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_placed_grid_uses_the_owners_power_and_weapon_reach() -> crate::Result<()> {
    let mut state = client().state.unwrap();
    state.game = crate::terminal::placed_solar_fixture()?;
    let power = state.game.world().grid_power();
    let mut app = App::new(state);
    for (kind, powered) in [
        (GridKind::EdTower, true),
        (GridKind::EdHeavy, true),
        (GridKind::EdHeavy, false),
        (GridKind::UcsPlant, true),
        (GridKind::UcsTriple, false),
    ] {
        let site = app
            .state
            .as_ref()
            .unwrap()
            .game
            .world()
            .units()
            .find(|u| u.grid_kind() == Some(kind) && power.contains(&u.id()) == powered)
            .unwrap();
        let id = site.id();
        let owner = site.player();
        app.selected = [id].into();
        app.camera.focus = symbol(site).0;
        for viewer in [owner, Player(2)] {
            app.state.as_mut().unwrap().player = viewer;
            let state = app.state.as_ref().unwrap();
            let world = app.visible_world(state);
            let site = world.unit(id).unwrap();
            assert!(app.power_switch(state).is_none() && app.sale_control(state).is_none());
            let resources = crate::display::light::resources(world, viewer);
            assert_eq!(resources.contains("GRID "), viewer == owner, "{resources}");
            let mut c = Canvas::new(1200, 740);
            let view = app.board_view(&c, world);
            view.weapon_reach(&mut c, world, viewer, site);
            assert_eq!(!c.vertices.is_empty(), viewer == owner && kind.guns() != 0);
            c.vertices.clear();
            app.frame(&mut c, state);
            let mut details = selected_text(world, Some(id), None);
            assert!(
                details.contains(crate::terminal::grid_site_name(kind)),
                "{details}"
            );
            if kind == GridKind::EdHeavy {
                assert!(details.contains("30 GND 2x15 DUAL"), "{details}");
            }
            details.push_str(if powered { "  POWERED" } else { "  OFFLINE" });
            let offset = if kind.guns() == 0 { 19. } else { 8. };
            let scale = (600. / (9. * details.len() as f32)).min(1.65);
            let mut expected = Canvas::new(1200, 740);
            expected.text(24., c.h - BOTTOM + offset, &details, scale, PAPER);
            let present = c.vertices.windows(expected.vertices.len()).any(|vertices| {
                vertices
                    .iter()
                    .zip(&expected.vertices)
                    .all(|(a, b)| a.pos == b.pos && a.color == b.color)
            });
            assert_eq!(present, viewer == owner, "{viewer:?} {details}");
        }
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_solar_grid_keeps_harvesting_and_owner_only_battery_details() -> crate::Result<()> {
    let mut state = client().state.unwrap();
    state.game = crate::terminal::placed_solar_fixture()?;
    let owner = Player(2);
    state.player = owner;
    let mut app = App::new(state);
    let state = app.state.as_ref().unwrap();
    let world = app.visible_world(state);
    assert!(!world.lc() && !construction_grid(world, owner));
    let (stored, capacity) = crate::terminal::placed_solar(world, owner).unwrap();
    let label = format!("BAT {}%", stored * 100 / capacity);
    let battery = world.units().find(|u| u.battery().is_some()).unwrap();
    let battery_id = battery.id();
    let (energy, room) = battery.battery().unwrap();
    for kind in [0, 2, 4, 23] {
        let site = world.units().find(|u| u.lc_kind() == Some(kind)).unwrap();
        let id = site.id();
        assert_eq!(site.player(), owner);
        app.selected = [id].into();
        assert!(app.power_switch(state).is_none());
        assert!(app.sale_control(state).is_none());
        let details = selected_text(world, Some(id), None);
        assert!(
            details.contains(crate::terminal::lc_site_name(kind)),
            "{details}"
        );
        if kind == 0 {
            assert!(details.contains("DUAL  AIR"), "{details}");
            let mut c = Canvas::new(1200, 740);
            app.camera.focus = symbol(site).0;
            let view = app.board_view(&c, world);
            view.weapon_reach(&mut c, world, owner, site);
            assert!(!c.vertices.is_empty());
        }
    }
    // Retaining a selection while changing replay viewers must never
    // reveal the battery's charge, even to an ally with shared sight.
    app.selected = [battery_id].into();
    for viewer in [owner, Player(0), Player(1)] {
        app.state.as_mut().unwrap().player = viewer;
        let state = app.state.as_ref().unwrap();
        let world = app.visible_world(state);
        let resources = crate::display::light::resources(world, viewer);
        assert_eq!(resources.contains("SUN "), viewer == owner);
        assert_eq!(resources.contains(&label), viewer == owner);
        let mut c = Canvas::new(1200, 740);
        app.frame(&mut c, state);
        let details = format!(
            "{}  REPAIR +1/16T",
            selected_text(world, Some(battery_id), None)
        );
        assert!(details.contains(&format!("BATTERY  {energy}/{room}")));
        let scale = (600. / (9. * details.len() as f32)).min(1.65);
        let mut expected = Canvas::new(1200, 740);
        expected.text(24., c.h - BOTTOM + 19., &details, scale, PAPER);
        let present = c.vertices.windows(expected.vertices.len()).any(|vertices| {
            vertices
                .iter()
                .zip(&expected.vertices)
                .all(|(a, b)| a.pos == b.pos && a.color == b.color)
        });
        assert_eq!(present, viewer == owner);
    }
    Ok(())
}
