use super::*;
use crate::{
    Archive, Result,
    display::{App, MouseButton, PhysicalSize, models::Models, tests::client},
    terminal::aircraft_stack,
};
use std::sync::Arc;

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_air_stack_selection_models_and_attacks() -> Result<()> {
    let path = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
    let data = Archive::open(&path)?;
    let (mission, _) = data.mission("!ds_lcmission2")?;
    let (game, plane, tank) = aircraft_stack(&data, false)?;
    let models = Models::load(&data, &game, &mission)?;
    let mut state = client().state.unwrap();
    state.game = game;
    state.player = Player(1);
    let mut app = App::new(state);
    app.model = Some(Arc::new(models));
    let state = app.state.as_ref().unwrap();
    let w = state.game.world();
    let at = w.unit(tank).unwrap().pos();
    app.camera.focus = [f32::from(at.x) + 0.5, f32::from(at.y) + 0.5];
    app.camera.zoom = 2.;
    let mut canvas = Canvas::new(1200, 740);
    let view = app.camera.view(&canvas, w);
    let stacks = view.stacks(w, state.player);
    assert!(stacks.contains(&at));
    app.frame(&mut canvas, state);
    let [top, bottom] = [plane, tank].map(|id| {
        let u = w.unit(id).unwrap();
        let (center, _) = view.placement(u, &stacks);
        let index = app.model.as_ref().unwrap().resolve(u, w).unwrap();
        // The mesh and click target must move together at any zoom.
        assert!(canvas.placements.instances[&index].iter().any(|r| {
            (r[0] - (2. * center[0] / canvas.w - 1.)).abs() < 1e-5
                && (r[1] - (1. - 2. * center[1] / canvas.h)).abs() < 1e-5
        }));
        center.map(|x| x * canvas.scale)
    });
    assert!(top[1] < bottom[1]);
    let aa = w
        .units()
        .find(|u| {
            u.player() == Player(0) && u.anti_air_damage().is_some() && !u.can_attack_ground()
        })
        .unwrap()
        .id();
    let ground = w
        .units()
        .find(|u| {
            u.player() == Player(0) && u.weapon_damage().is_some() && u.anti_air_damage().is_none()
        })
        .unwrap()
        .id();
    let support = w
        .units()
        .find(|u| {
            u.player() == Player(0)
                && u.building().is_none()
                && !u.is_aircraft()
                && u.weapon_damage().is_none()
                && u.anti_air_damage().is_none()
        })
        .expect("unarmed ground vehicle")
        .id();
    assert!(selected_text(w, Some(support), None).contains("UNARMED"));
    assert!(selected_text(w, Some(aa), None).contains("AA ONLY"));
    assert!(selected_text(w, Some(tank), None).contains("DUAL"));
    assert!(selected_text(w, Some(plane), None).contains("FLYING ALT 8/8"));

    let size = PhysicalSize::new(1200, 740);
    for (cursor, id) in [(top, plane), (bottom, tank)] {
        app.cursor = cursor;
        app.click(size, MouseButton::Left)?;
        assert_eq!(app.single(), Some(id));
    }
    app.state.as_mut().unwrap().player = Player(0);
    for (cursor, attacker, target) in [(top, aa, plane), (bottom, ground, tank)] {
        app.inputs.clear();
        app.selected = [aa, ground, support].into();
        app.cursor = cursor;
        app.click(size, MouseButton::Right)?;
        assert_eq!(
            app.inputs,
            [Command::Attack {
                unit: attacker,
                target
            }]
        );
        // With just one compatible weapon the other half is a fallback.
        app.inputs.clear();
        app.selected = [attacker].into();
        app.cursor = if target == tank { top } else { bottom };
        app.click(size, MouseButton::Right)?;
        assert_eq!(
            app.inputs,
            [Command::Attack {
                unit: attacker,
                target
            }]
        );
    }
    let (game, _, _) = aircraft_stack(&data, true)?;
    app.state.as_mut().unwrap().game = game;
    app.inputs.clear();
    app.cursor = top;
    app.click(size, MouseButton::Right)?;
    assert_eq!(
        app.inputs,
        [Command::Move {
            unit: ground,
            to: at
        }]
    );
    let hidden = app.state.as_ref().unwrap();
    assert!(
        !view
            .stacks(hidden.game.world(), hidden.player)
            .contains(&at)
    );
    Ok(())
}
