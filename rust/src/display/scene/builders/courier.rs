use super::{tests::click, *};
use crate::display::{scene::factory_line, tests::client};
use moon2510::{
    session::TICKS_PER_TURN,
    turns::{Host, MachineId, OrderNo, OrderSource},
};

fn hit(app: &App, slot: usize) -> Option<KeyCode> {
    let c = Canvas::new(800, 500);
    let [x, y, ..] = producer_box(&c, slot);
    app.builder_hud_hit(&c, app.state.as_ref().unwrap(), [x + 5., y + 5.])
}

fn world(app: &App) -> &World {
    app.visible_world(app.state.as_ref().unwrap())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_airfields_only_offer_couriers_to_the_owner() -> Result<()> {
    let mut state = client().state.unwrap();
    state.game = crate::terminal::placed_solar_fixture()?;
    let mut app = App::new(state);
    let c = Canvas::new(800, 500);
    let fields: Vec<_> = world(&app)
        .units()
        .filter(|u| world(&app).is_airfield(u.id()))
        .map(|u| (u.id(), u.player()))
        .collect();
    assert_eq!(fields.len(), 6);
    for (unit, owner) in fields {
        app.selected = [unit].into();
        app.state.as_mut().unwrap().player = Player(2);
        assert_eq!(hit(&app, 0), None);
        assert!(app.key(KeyCode::KeyC).is_err());
        assert!(factory_line(world(&app), Player(2), unit, "GROUND").is_none());
        app.state.as_mut().unwrap().player = owner;
        assert_eq!(hit(&app, 0), Some(KeyCode::KeyC));
        assert_eq!(hit(&app, 2), Some(KeyCode::KeyX));
        assert_eq!(hit(&app, 3), None);
        assert!(app.key(KeyCode::KeyB).is_err());
        assert!(app.key(KeyCode::KeyV).is_err());
        let w = world(&app);
        let (price, ticks) = w.courier_terms(unit).unwrap();
        assert_eq!(
            factory_line(w, owner, unit, "GROUND"),
            Some(format!("COURIER   {price} CR   {ticks} TICKS"))
        );
        let mut panel = Canvas::new(800, 500);
        app.producer_panel(&mut panel, w, w.unit(unit).unwrap(), true, None);
        if price > w.credits(owner) {
            assert!(app.key(KeyCode::KeyC).is_err());
        } else {
            click(&mut app, producer_box(&c, 0));
            assert_eq!(app.inputs, [Command::ProduceCourier { unit }]);
            assert_eq!(app.planned_cost(world(&app)), price);
            click(&mut app, producer_box(&c, 1));
        }
        assert!(app.inputs.is_empty());
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_mixed_courier_refunds_follow_the_product_in_gesture_order() -> Result<()> {
    use KeyCode::{Backspace, KeyB, KeyC, KeyV, KeyX};
    let dir = std::path::PathBuf::from(std::env::var("MOON_WD")?);
    let (mission, land) = crate::Archive::open(&dir)?.mission("aegeansea")?;
    let owner = Player(2);
    let c = Canvas::new(800, 500);
    for (file, price) in [("Parameters.wd", 400), ("Update21.wd", 800)] {
        let params = crate::Archive::parse(std::fs::read(dir.join(file))?)?.parameters()?;
        let mut state = client().state.unwrap();
        state.player = owner;
        state.game = crate::Deployment::read(land.clone(), &mission, &params, 12)?
            .start(4)?
            .with_teams(&[1, 2, 1, 3])?;
        let mut host = Host::new(4)?;
        let mut giver = OrderSource::new(MachineId(0), OrderNo(0))?;
        host.submit(giver.issue(Command::Give {
            to: owner,
            amount: 200,
        })?)?;
        state.game.advance(host.seal()?)?;
        let mut app = App::new(state);
        let w = world(&app);
        let unit = w
            .units()
            .find(|u| u.player() == owner && u.is_factory())
            .unwrap()
            .id();
        let (ground, duration) = (w.vehicle_cost(unit), w.vehicle_ticks(unit));
        assert_eq!(w.credits(owner), 800);
        assert_eq!(w.courier_terms(unit), Some((price, 300)));
        app.selected = [unit].into();
        assert_eq!(hit(&app, 0), Some(KeyB));
        assert_eq!(hit(&app, 1), Some(KeyC));
        assert_eq!(hit(&app, 2), Some(KeyX));
        assert_eq!(hit(&app, 3), Some(KeyV));
        app.key(KeyV)?;
        assert!(app.key(KeyC).is_err());
        app.key(Backspace)?;
        click(&mut app, producer_box(&c, 1));
        assert_eq!(hit(&app, 3), None);
        assert_eq!(hit(&app, 4), Some(Backspace));
        assert!(app.key(KeyV).is_err());
        assert!(app.key(KeyB).is_err());
        assert!(app.key(KeyC).is_err());
        assert_eq!(app.planned_cost(world(&app)), price);
        let plan = |app: &App| app.planned_queue_line(world(app), owner, unit, Some("GROUND"));
        assert_eq!(
            plan(&app).as_deref(),
            Some("COURIER   PLAN START 0/300 TICKS")
        );
        assert!(
            app.planned_queue_line(world(&app), Player(0), unit, None)
                .is_none()
        );
        click(&mut app, producer_box(&c, 2));
        assert_eq!(app.available(world(&app), owner), 800);
        assert_eq!(plan(&app).as_deref(), Some("PLAN EMPTY"));
        assert_eq!(hit(&app, 3), Some(KeyV));
        click(&mut app, producer_box(&c, 0));
        assert_eq!(app.planned_cost(world(&app)), ground);
        assert!(app.key(KeyC).is_err());
        app.key(KeyX)?;
        assert_eq!(app.available(world(&app), owner), 800);
        app.key(KeyC)?;
        click(&mut app, producer_box(&c, 4));
        assert_eq!(app.available(world(&app), owner), 800);
        app.key(KeyC)?;
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        let w = world(&app);
        assert!(w.courier_queued(unit));
        assert_eq!(w.credits(owner), 800 - price);
        assert_eq!(
            factory_line(w, owner, unit, "GROUND"),
            Some(format!("COURIER   {price} CR   {TICKS_PER_TURN}/300 TICKS"))
        );
        assert_eq!(
            art::factory_signal(w, w.unit(unit).unwrap(), Player(0)),
            [0.; 4]
        );
        app.key(KeyX)?;
        assert_eq!(app.available(world(&app), owner), 800);
        app.key(KeyB)?;
        assert_eq!(
            plan(&app),
            Some(format!(
                "GROUND   PLAN RESTART 0/{duration} TICKS   SHARED AMMO 100"
            ))
        );
        assert_eq!(app.available(world(&app), owner), 800 - ground);
        app.key(KeyX)?;
        assert_eq!(app.available(world(&app), owner), 800);
        app.key(Backspace)?;
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        assert_eq!(world(&app).credits(owner), 800 - ground);
        assert!(!world(&app).courier_queued(unit));
    }
    Ok(())
}
