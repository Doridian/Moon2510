use super::*;
use crate::display::{App, MouseButton, PhysicalSize, TICKS_PER_TURN, tests::client};
use moon2510::skirmish;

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
