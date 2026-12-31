//! ED Lost Souls mission 2. Keep the scripted UCS base marker distinct
//! from live unit counts, which always use the current viewer's sight.
use super::{Canvas, MUTED, PAPER, Player, World, conquest::Guide};
use moon2510::{objective::Ed2, world::Unit};

const HUMAN: Player = Player(1);
pub(super) const FACTORY_BOX: [f32; 4] = [514., 35., 116., 23.];

impl Guide {
    pub(super) fn ed2(world: &World, goal: Ed2) -> Self {
        let target = goal.point(1);
        let mut buildings = 0;
        let mut vehicles = 0;
        for unit in world.visible_units(HUMAN).filter(|u| u.player() != HUMAN) {
            if unit.building().is_some() {
                buildings += 1;
            } else {
                vehicles += 1;
            }
        }
        let location = target.map_or(String::new(), |p| format!("{},{}", p.x, p.y));
        Self {
            target,
            label: format!("ED 2  UCS {location}   IN SIGHT {vehicles} VEH {buildings} BLDG"),
        }
    }
}

pub(super) fn factory_button(c: &mut Canvas, world: &World) {
    let [x, y, w, h] = FACTORY_BOX;
    let active = world.units().any(|u| u.player() == HUMAN && u.is_factory());
    c.rect(x, y, w, h, 0x172833);
    c.text(
        x + 8.,
        y + 6.,
        "6 FACTORY",
        1.23,
        if active { PAPER } else { MUTED },
    );
}

pub(super) fn help(selected: Option<&Unit>) -> &'static str {
    if selected.is_some_and(Unit::is_carrier) {
        "RMB MINE TO HAUL   4 NEXT CARRIER   S STOP"
    } else {
        "2 ARMY  5 UCS  RMB ATTACK   LEAVE <10 VEHICLES AND <5 BUILDINGS"
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{
        Result,
        display::{
            App, KeyCode, MouseButton, PhysicalSize, TICKS_PER_TURN,
            tests::{client, markers},
        },
    };
    use moon2510::world::{Building, Command};

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed2_right_click_on_a_platform_over_water() -> Result<()> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_edmission2")?;
        let mut state = client().state.unwrap();
        state.game = crate::Session::ed2(land, &mission, &data.parameters()?, &data, 12)?;
        state.player = HUMAN;
        let world = state.game.world();
        let (target, at) = world
            .units()
            .filter(|unit| unit.is_outpost())
            .find_map(|unit| {
                unit.tiles()
                    .find(|&p| !world.standable(p))
                    .map(|p| (unit.id(), p))
            })
            .unwrap();
        assert_ne!(at, world.unit(target).unwrap().pos());
        let mut app = App::new(state);
        app.key(KeyCode::Digit2)?;
        app.camera.following = None;
        app.camera.focus = [at.x as f32 + 0.5, at.y as f32 + 0.5];
        let mut c = Canvas::new(1200, 740);
        let world = app.state.as_ref().unwrap().game.world();
        let view = app.camera.view(&c, world);
        view.foundations(&mut c, world, HUMAN);
        assert!(!c.vertices.is_empty());
        app.cursor = view.center(at);
        app.click(PhysicalSize::new(1200, 740), MouseButton::Right)?;
        assert_eq!(app.inputs.len(), 6);
        assert!(app.inputs.iter().all(|input| matches!(
            input, Command::Attack {target: id, ..} if *id == target
        )));
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed_pad_shortcuts_match_the_construction_menu() -> Result<()> {
        use super::super::{build_button, build_key, build_menu, button_bounds};
        use crate::Surface::*;
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        for map in [Ed1, Ed2, Ed3, Ed4, Ed5, Ed6, Ed7, Ed8, Ed9, Ed10] {
            let (mission, land) = data.mission(map.name())?;
            let game = map.start(&data, land, &mission, 12)?;
            let world = game.world();
            let allowed = matches!(map, Ed2 | Ed5 | Ed6 | Ed8 | Ed9 | Ed10);
            let menu = build_menu(world);
            assert_eq!(
                build_key(world, KeyCode::KeyZ),
                allowed.then_some(Building::LandingZone),
                "{}",
                map.name()
            );
            assert_eq!(menu.len(), if allowed { 6 } else { 5 });
            for (width, height) in [(800, 500), (1200, 740)] {
                let c = Canvas::new(width, height);
                for (i, &(key, _, kind)) in menu.iter().enumerate() {
                    let [x, y, w] = button_bounds(&c, menu, i);
                    assert!(x + w < 880.);
                    assert_eq!(build_key(world, key), Some(kind));
                    assert_eq!(build_button(world, &c, [x + w / 2., y + 21.]), Some(kind));
                    assert_eq!(build_button(world, &c, [x + w, y + 21.]), None);
                }
            }
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed2_pad_placement_loads_the_ed_model() -> Result<()> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_edmission2")?;
        let mut state = client().state.unwrap();
        state.game = crate::Session::ed2(land, &mission, &data.parameters()?, &data, 12)?
            .with_pad_manifest(1250, 2)?
            .with_fog()?;
        state.player = HUMAN;
        state.remaining = 500;
        let mut app = App::new(state);
        app.key(KeyCode::Digit1)?;
        let unit = app.single().unwrap();
        let building = Building::LandingZone;
        app.key(KeyCode::KeyZ)?;
        assert_eq!(app.placing, Some(building));
        app.key(KeyCode::Backspace)?;
        app.cursor = [790., 710.];
        app.click(PhysicalSize::new(1200, 740), MouseButton::Left)?;
        assert_eq!(app.placing, Some(building));
        let state = app.state.as_ref().unwrap();
        let at = app.sites(state)[0];
        let w = state.game.world();
        use super::super::shipment;
        assert_eq!(
            shipment(w, HUMAN, false).as_deref(),
            Some("1250 CR   2 CARRIERS   WAITING FOR PAD")
        );
        assert_eq!(
            shipment(w, HUMAN, true).as_deref(),
            Some("1250 CR   2 CARRIERS   RETURNING HOME")
        );
        assert_eq!(shipment(w, Player(0), false), None);
        let ticks = w.construction_ticks(building).unwrap();
        let after = w.credits(HUMAN) - w.construction_cost(building).unwrap();
        let mut c = Canvas::new(800, 500);
        app.frame(&mut c, state);
        app.cursor = app.camera.view(&c, w).center(at).map(|v| v * c.scale);
        app.click(PhysicalSize::new(800, 500), MouseButton::Right)?;
        assert_eq!(app.inputs, [Command::Construct { unit, building, at }]);
        for _ in (0..ticks).step_by(TICKS_PER_TURN) {
            app.submit()?;
        }
        app.show_frame(TICKS_PER_TURN);
        let game = &app.state.as_ref().unwrap().game;
        let world = game.world();
        let id = world.ed_pad().unwrap();
        let pad = world.unit(id).unwrap();
        assert_eq!(pad.pos(), at);
        assert_eq!(world.credits(HUMAN), after);
        assert!(super::super::selected_text(world, Some(id), None).contains("LANDING PAD"));
        let models = crate::display::models::Models::load(&data, game, &mission)?;
        assert!(models.resolve(pad, world).is_some());
        assert_eq!(
            shipment(world, HUMAN, false).as_deref(),
            Some("1250 CR   2 CARRIERS   FLIGHT   60 TICKS LEFT")
        );
        assert!(app.key(KeyCode::KeyZ).is_err());
        for _ in (0..60).step_by(TICKS_PER_TURN) {
            app.submit()?;
        }
        app.show_frame(TICKS_PER_TURN);
        let world = app.visible_world(app.state.as_ref().unwrap());
        assert_eq!(world.credits(HUMAN), after + 1250);
        assert_eq!(
            shipment(world, HUMAN, false).as_deref(),
            Some("1250 CR PAID   1 OF 2 CARRIERS ABOARD   KEEP EXIT CLEAR")
        );
        assert_eq!(
            shipment(world, HUMAN, true).as_deref(),
            Some("1250 CR PAID   1 OF 2 CARRIERS ABOARD   RETURNING HOME")
        );
        assert_eq!(shipment(world, Player(0), false), None);
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        let world = app.visible_world(app.state.as_ref().unwrap());
        assert_eq!(world.credits(HUMAN), after + 1250);
        for i in 0..2 {
            let carrier = world.unit(world.pad_carrier_id(i).unwrap()).unwrap();
            assert!(carrier.is_carrier());
            assert!(models.resolve(carrier, world).is_some());
        }
        assert_eq!(
            shipment(world, HUMAN, false).as_deref(),
            Some("1250 CR   2 CARRIERS   DELIVERED")
        );
        assert_eq!(shipment(world, Player(0), false), None);
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed2_builder_army_and_factory() -> Result<()> {
        ed2_factory(false)?;
        ed2_factory(true)
    }

    fn ed2_factory(custom: bool) -> Result<()> {
        use super::super::{factory_key, factory_line};
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_edmission2")?;
        let mut state = client().state.unwrap();
        let params = data.parameters()?;
        state.game = crate::Session::ed2(land, &mission, &params, &data, 12)?.with_fog()?;
        let default = params.ed_vehicle_design(false)?;
        let (hull, gun) = if custom {
            use moon2510::research::{Mode, Queue};
            let queue = Queue::new(2, Mode::Campaign)?;
            let d = params
                .ground_designs(&queue)?
                .find(|d| (d.hull, d.weapon) != default)
                .expect("alternative ground design");
            state.game = state.game.with_factory_design(&params, &queue, d.ids)?;
            (d.hull, d.weapon)
        } else {
            default
        };
        state.player = Player(0);
        assert!(factory_key(&data, &state).is_none());
        state.player = HUMAN;
        state.remaining = 500;
        let crate::Objective::Ed2(goal) = state.game.objective() else {
            panic!()
        };
        let target = goal.point(1).unwrap();
        let mut app = crate::display::with_assets(crate::Prepared {
            rolled_back_from: None,
            yaw: None,
            state,
            sound: None,
            wd_dir: Some(wd),
            mission: Some(mission),
            stock_member: None,
        });
        let key = format!("{hull} + {gun}");
        assert_eq!(
            app.factory_label(app.state.as_ref().unwrap()),
            Some(key.as_str())
        );
        app.key(KeyCode::Digit2)?;
        assert_eq!(app.selected.len(), 6);
        app.key(KeyCode::Digit5)?;
        assert_eq!(
            app.camera.focus,
            [target.x as f32 + 0.5, target.y as f32 + 0.5]
        );
        assert_eq!(markers(&app), (true, true));
        let label = app
            .mission_guide(app.state.as_ref().unwrap())
            .unwrap()
            .label;
        assert!(label.contains("IN SIGHT 0 VEH 0 BLDG"));
        app.key(KeyCode::Digit1)?;
        let unit = app.single().unwrap();
        assert!(app.key(KeyCode::Digit6).is_err());
        for building in [Building::PowerPlant, Building::Factory] {
            app.choose_building(building)?;
            let state = app.state.as_ref().unwrap();
            let at = app.sites(state)[0];
            let ticks = state.game.world().construction_ticks(building).unwrap();
            let c = Canvas::new(800, 500);
            app.cursor = app
                .camera
                .view(&c, app.visible_world(state))
                .center(at)
                .map(|v| v * c.scale);
            app.click(PhysicalSize::new(800, 500), MouseButton::Right)?;
            assert_eq!(app.inputs, [Command::Construct { unit, building, at }]);
            for _ in (0..ticks).step_by(TICKS_PER_TURN) {
                app.submit()?;
            }
            app.show_frame(TICKS_PER_TURN);
        }
        let [x, y, w, h] = FACTORY_BOX;
        app.cursor = [x + w * 0.5, y + h * 0.5];
        app.click(PhysicalSize::new(1200, 740), MouseButton::Left)?;
        let factory = app.single().unwrap();
        let world = app.state.as_ref().unwrap().game.world();
        let price = world.vehicle_cost(factory);
        let ticks = world.vehicle_ticks(factory);
        assert!(factory_line(world, HUMAN, unit, &key).is_none());
        assert!(factory_line(world, Player(0), factory, &key).is_none());
        assert_eq!(
            factory_line(world, HUMAN, factory, &key),
            Some(format!("{key}   {price} CR   {ticks} TICKS"))
        );
        app.key(KeyCode::KeyB)?;
        assert_eq!(app.inputs, [Command::Produce { unit: factory }]);
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        let state = app.state.as_ref().unwrap();
        let current = app.visible_world(state);
        assert_eq!(
            factory_line(current, HUMAN, factory, &key),
            Some(format!(
                "{key}   {price} CR   {TICKS_PER_TURN}/{ticks} TICKS"
            ))
        );
        app.frame(&mut Canvas::new(800, 500), state);
        Ok(())
    }
}
