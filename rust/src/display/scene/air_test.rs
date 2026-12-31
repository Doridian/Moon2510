use super::*;
use crate::{
    Archive, Result,
    display::{App, MouseButton, PhysicalSize, models::Models, tests::client},
    terminal::aircraft_stack,
};
use std::sync::Arc;

#[test]
fn direct_shots_follow_only_the_visible_recorded_endpoints() {
    let player = Player(0);
    let from = Pos { x: 4, y: 4 };
    let to = Pos { x: 6, y: 4 };
    let dark = Pos { x: 24, y: 4 };
    let mut w = World::new(moon2510::land::Land::flat(32, 16).unwrap(), 12);
    let shooter = w.spawn(player, from).unwrap();
    let target = w.spawn(Player(1), to).unwrap();
    let hidden = w.spawn(Player(1), dark).unwrap();
    w.enable_fog().unwrap();
    let mut view = Camera::new(&w, player).view(&Canvas::new(1200, 740), &w);
    view.offsets.insert(shooter, [-0.25, 0.]);
    view.offsets.insert(target, [0., 0.25]);
    let stacks = view.stacks(&w, player);
    let project = |a, b| view.shot_endpoints(&w, player, &stacks, a, b);
    let start = view.unit_symbol(w.unit(shooter).unwrap()).0;
    let end = view.unit_symbol(w.unit(target).unwrap()).0;
    assert_ne!(start, view.center(from));
    assert_ne!(end, view.center(to));
    assert_eq!(
        project((shooter, from), (Some(target), to)),
        Some((start, end, view.size))
    );
    // Neither a vanished unit nor an area hit can borrow an occupant's motion.
    let gone = UnitId::new(900).unwrap();
    for victim in [None, Some(gone), Some(shooter)] {
        assert_eq!(
            project((gone, from), (victim, to)),
            Some((view.center(from), view.center(to), view.size))
        );
    }
    assert_eq!(project((shooter, from), (Some(hidden), dark)), None);
    assert_eq!(project((hidden, dark), (Some(shooter), from)), None);
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_direct_shots_use_the_correct_half_of_air_stacks() -> Result<()> {
    let path = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
    let data = Archive::open(&path)?;
    let (game, plane, tank) = aircraft_stack(&data, false)?;
    let w = game.world();
    let player = Player(1);
    let at = w.unit(tank).unwrap().pos();
    let view = Camera::new(w, player).view(&Canvas::new(1200, 740), w);
    let stacks = view.stacks(w, player);
    assert!(stacks.contains(&at));
    let other = w.units().find(|u| u.pos() != at).unwrap();
    let project = |a, b| view.shot_endpoints(w, player, &stacks, a, b).unwrap();
    let [x, y] = view.center(at);
    for (id, dy) in [(plane, -0.25), (tank, 0.25)] {
        let (start, _, scale) = project((id, at), (Some(other.id()), other.pos()));
        let (_, end, _) = project((other.id(), other.pos()), (Some(id), at));
        assert_eq!(start, [x, y + dy * view.size]);
        assert_eq!(end, start);
        assert_eq!(scale, view.size * 0.5);
    }
    assert_eq!(
        project((plane, at), (Some(tank), at)),
        ([x, y], [x, y], view.size)
    );
    Ok(())
}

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
    // At normal zoom a full tile qualifies for a mesh but neither half
    // of the stack does. Cap the tile size for smaller map revisions.
    let mut far = Canvas::new(1200, 740);
    app.camera.zoom = 1.;
    app.camera.zoom = (24. / app.camera.view(&far, w).size).min(1.);
    let view = app.camera.view(&far, w);
    assert!(view.size >= 16.);
    let stacks = view.stacks(w, state.player);
    app.frame(&mut far, state);
    for id in [plane, tank] {
        let u = w.unit(id).unwrap();
        let (center, size) = view.placement(u, &stacks);
        assert!(size < 16.);
        let rect = far.model_rect(center, size);
        assert!(
            far.placements
                .instances
                .values()
                .flatten()
                .all(|item| item.rect != rect)
        );

        // Check the sprite body itself, so a missing unit with just a
        // status bar would fail even if the mesh was correctly culled.
        let mut sprite = Canvas::new(1200, 740);
        sprite.no_hud = true;
        art::unit(
            &mut sprite,
            w,
            u,
            state.player,
            (center, size),
            art::UnitStyle {
                facing: Some(view.facing(app.headings.sample(id, app.phase))),
                ..Default::default()
            },
        );
        assert!(!sprite.vertices.is_empty());
        assert!(
            far.vertices[far.placements.split..]
                .windows(sprite.vertices.len())
                .any(|window| {
                    window
                        .iter()
                        .zip(&sprite.vertices)
                        .all(|(a, b)| a.pos == b.pos && a.color == b.color)
                })
        );
    }
    app.camera.zoom = 2.;
    let mut canvas = Canvas::new(1200, 740);
    let view = app.camera.view(&canvas, w);
    let stacks = view.stacks(w, state.player);
    assert!(stacks.contains(&at));
    app.frame(&mut canvas, state);
    let map = Minimap::new(&canvas, w.land());
    let [x, y] = map.center(at);
    for (id, above) in [(plane, true), (tank, false)] {
        let mut mini = Canvas::new(1200, 740);
        map.draw(&mut mini, w, state.player, &view, &stacks, &[id].into());
        let paper = [16, 8, 0].map(|shift| ((PAPER >> shift) & 255u32) as f32 / 255.);
        let accent = mini
            .vertices
            .as_chunks::<6>()
            .0
            .iter()
            .rfind(|q| q[0].color[..3] == paper)
            .unwrap();
        let left = (1. + accent[0].pos[0]) * mini.w * 0.5;
        let right = (1. + accent[2].pos[0]) * mini.w * 0.5;
        let top = (1. - accent[0].pos[1]) * mini.h * 0.5;
        let bottom = (1. - accent[2].pos[1]) * mini.h * 0.5;
        assert!(((left + right) / 2. - x).abs() < 0.001);
        assert!(((right - left) / 2. - (bottom - top)).abs() < 0.001);
        let seam = if above { bottom } else { top };
        assert!((seam - y).abs() < 0.001);
    }
    let [top, bottom] = [plane, tank].map(|id| {
        let u = w.unit(id).unwrap();
        let (center, size) = view.placement(u, &stacks);
        assert!(size >= 16.);
        let index = app.model.as_ref().unwrap().resolve(u, w).unwrap();
        // The mesh and click target must move together at any zoom.
        let rect = canvas.model_rect(center, size);
        let placed = canvas.placements.instances[&index]
            .iter()
            .find(|item| item.rect == rect)
            .expect("visible stack member");
        assert_eq!(placed.shadow, if id == plane { [0.; 4] } else { rect });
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

    let mut rings = Canvas::new(1200, 740);
    view.weapon_reach(&mut rings, w, Player(1), w.unit(tank).unwrap());
    for color in [GOLD, MOVE] {
        let rgb = [16_u32, 8, 0].map(|shift| ((color >> shift) & 255) as f32 / 255.);
        assert!(rings.vertices.iter().any(|v| v.color[..3] == rgb));
    }
    app.selected.clear();
    for (upper, id) in [(true, plane), (false, tank)] {
        assert_eq!(
            app.hover_unit(w, Player(0), at, upper).map(Unit::id),
            Some(id)
        );
    }
    let size = PhysicalSize::new(1200, 740);
    for (cursor, id) in [(top, plane), (bottom, tank)] {
        app.cursor = cursor;
        app.click(size, MouseButton::Left)?;
        assert_eq!(app.single(), Some(id));
    }
    let saved_camera = app.camera;
    app.camera.perspective = true;
    app.camera.following = None;
    app.camera.zoom = 1.;
    for angle in [0_f32, 45., 90., 180.] {
        app.camera.yaw = angle.to_radians();
        let [dx, dy] = app.camera.camera_delta([0., 4.]);
        app.camera.focus = [f32::from(at.x) + 0.5 + dx, f32::from(at.y) + 0.5 + dy];
        for id in [plane, tank] {
            let w = app.state.as_ref().unwrap().game.world();
            let c = Canvas::new(1200, 740);
            let view = app.board_view(&c, w);
            let (center, _) = view.placement(w.unit(id).unwrap(), &stacks);
            assert_eq!(
                view.pick(&c, w, center),
                Some(at),
                "angle={angle} center={center:?} id={id:?}"
            );
            app.cursor = center;
            app.click(size, MouseButton::Left)?;
            assert_eq!(app.single(), Some(id));
        }
    }
    app.camera = saved_camera;
    app.state.as_mut().unwrap().player = Player(0);
    let aircraft: Vec<_> = app
        .state
        .as_ref()
        .unwrap()
        .game
        .world()
        .units()
        .filter(|u| u.is_aircraft() && u.player() == Player(0))
        .map(Unit::id)
        .collect();
    assert!(!aircraft.is_empty());
    for &id in aircraft.iter().chain(aircraft.first()) {
        app.key(KeyCode::Digit9)?;
        assert_eq!(app.single(), Some(id));
    }
    // The scout can fly over a hostile stack without trying to shoot.
    app.camera.focus = [f32::from(at.x) + 0.5, f32::from(at.y) + 0.5];
    app.cursor = bottom;
    app.shift = true;
    app.click(size, MouseButton::Right)?;
    assert_eq!(
        app.inputs,
        [Command::Move {
            unit: aircraft[0],
            to: at
        }]
    );
    app.key(KeyCode::Backspace)?;
    app.shift = false;
    assert!(app.inputs.is_empty());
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

fn check_wash(app: &App, id: UnitId, pad: Pos, ascending: bool) {
    use moon2510::world::FlightPhase::{Landing, Rising};

    let state = app.state.as_ref().unwrap();
    let w = app.visible_world(state);
    let plane = w.unit(id).unwrap();
    let phase = if ascending { Rising } else { Landing };
    assert_eq!(plane.flight_phase(), Some(phase));
    assert_eq!(plane.pos(), pad);
    for clean in [false, true] {
        let mut c = Canvas::new(1200, 740);
        c.no_hud = clean;
        let view = app.board_view(&c, w);
        app.frame(&mut c, state);
        let mut wash = Canvas::new(1200, 740);
        wash.placements.light = c.placements.light;
        air_wash::draw(
            &mut wash,
            view.center(pad),
            view.size,
            phase,
            plane.altitude(),
            w.tick(),
        );
        assert!(!wash.vertices.is_empty());
        assert!(
            c.vertices[..c.placements.split]
                .windows(wash.vertices.len())
                .any(|row| {
                    row.iter().zip(&wash.vertices).all(|(a, b)| {
                        a.color == b.color
                            && (a.pos[0] - b.pos[0]).abs() < 1e-5
                            && (a.pos[1] - b.pos[1]).abs() < 1e-5
                    })
                })
        );
        let ([x, y], size) = view.unit_symbol(plane);
        let rgb = if ascending {
            [191., 247., 255.]
        } else {
            [255., 205., 113.]
        };
        let marker = c.vertices[c.placements.split..]
            .iter()
            .filter(|v| {
                let u = (1. + v.pos[0]) * c.w * 0.5;
                let t = (1. - v.pos[1]) * c.h * 0.5;
                v.color[..3] == rgb.map(|k| k / 255.)
                    && (u - x + size * 0.44).abs() < size * 0.08
                    && (t - y + size * 0.25).abs() < size * 0.08
            })
            .count();
        assert_eq!(marker, if clean { 0 } else { 3 });
    }
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_aircraft_shadow_stays_on_the_pad_during_liftoff() -> Result<()> {
    use moon2510::turns::{Host, MachineId, OrderNo, OrderSource};
    let path = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
    let data = Archive::open(&path)?;
    let (mission, land) = data.mission("!ds_lcmission2")?;
    let mut state = client().state.unwrap();
    state.game = crate::Deployment::read(land, &mission, &data.parameters()?, 12)?.start(2)?;
    state.player = Player(1);
    let w = state.game.world();
    let plane = w
        .units()
        .find(|u| u.player() == state.player && u.is_aircraft() && !u.can_attack_ground())
        .unwrap();
    assert!(!plane.airborne());
    let (unit, pad) = (plane.id(), plane.pos());
    let to = w
        .units()
        .find(|u| {
            u.player() == state.player
                && !u.is_aircraft()
                && u.can_attack_ground()
                && u.anti_air_damage().is_some()
        })
        .unwrap()
        .pos();
    let models = Models::load(&data, &state.game, &mission)?;
    let mut host = Host::new(2)?;
    let mut source = OrderSource::new(MachineId(state.player.0), OrderNo(0))?;
    host.submit(source.issue(Command::Move { unit, to })?)?;
    let mut app = App::new(state);
    app.model = Some(Arc::new(models));
    app.camera.focus = [f32::from(pad.x) + 0.5, f32::from(pad.y) + 0.5];
    app.camera.zoom = 2.;
    for _ in 0..8 {
        let state = app.state.as_ref().unwrap();
        let w = state.game.world();
        let u = w.unit(unit).unwrap();
        assert_eq!(u.pos(), pad);
        let mut c = Canvas::new(1200, 740);
        let view = app.board_view(&c, w);
        app.frame(&mut c, state);
        let (at, size) = view.unit_symbol(u);
        let index = app.model.as_ref().unwrap().resolve(u, w).unwrap();
        let placed = c.placements.instances[&index]
            .iter()
            .find(|item| item.rect == c.model_rect(at, size))
            .expect("aircraft mesh");
        if u.airborne() {
            // Lift changes both endpoints even before the first horizontal step.
            let stacks = view.stacks(w, state.player);
            assert!(!stacks.contains(&pad) && !view.offsets.contains_key(&unit));
            assert!(at[1] < view.center(pad)[1]);
            let other = w.unit_at(to).unwrap().id();
            let project = |a, b| view.shot_endpoints(w, state.player, &stacks, a, b).unwrap();
            assert_eq!(project((unit, pad), (Some(other), to)).0, at);
            assert_eq!(project((other, to), (Some(unit), pad)).1, at);
            let ground = c.model_rect(view.center(pad), view.size);
            // The shrinking shadow moves away from the hull without
            // reaching another tile, even as the light direction changes.
            for i in 0..2 {
                let edge = (placed.shadow[i] - ground[i]).abs() + placed.shadow[i + 2].abs() * 0.5;
                assert!(edge < ground[i + 2].abs() * 0.5);
            }
            assert!(placed.shadow[1] < ground[1] && ground[1] < placed.rect[1]);
            assert!(placed.rect[2] < placed.shadow[2] && placed.shadow[2] < ground[2]);
            check_wash(&app, unit, pad, true);
            // Stop before horizontal movement. The aircraft finishes
            // climbing, then descends onto the same pad in symbol mode.
            host.submit(source.issue(Command::Stop { unit })?)?;
            app.symbols_only = true;
            for _ in 0..2 {
                let game = &mut app.state.as_mut().unwrap().game;
                game.advance(host.seal()?)?;
                if game.world().unit(unit).unwrap().flight_phase()
                    == Some(moon2510::world::FlightPhase::Landing)
                {
                    break;
                }
            }
            check_wash(&app, unit, pad, false);
            return Ok(());
        }
        assert_eq!(placed.shadow, placed.rect);
        app.state.as_mut().unwrap().game.advance(host.seal()?)?;
    }
    Err("aircraft never lifted off".into())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_ucs7_bomber_over_building_cells() -> Result<()> {
    use moon2510::turns::{Host, MachineId, OrderNo, OrderSource};
    let path = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
    let data = Archive::open(&path)?;
    let (mission, land) = data.mission("!ds_ucsmission7")?;
    let mut game =
        crate::Session::ucs7(land, &mission, &data.parameters()?, &data, 12)?.with_fog()?;
    let human = Player(1);
    let field = game.world().ucs7_airfield().unwrap();
    let ground = game
        .world()
        .units()
        .filter(|u| u.player() == human && u.tiles().count() > 1)
        .min_by_key(|u| {
            let p = game.world().unit(field).unwrap().pos();
            u.pos().x.abs_diff(p.x) + u.pos().y.abs_diff(p.y)
        })
        .ok_or("no multi-cell structure")?;
    let building = ground.id();
    let at = ground.tiles().find(|&p| p != ground.pos()).unwrap();
    let mut source = OrderSource::new(MachineId(human.0), OrderNo(0))?;
    let mut host = Host::new(3)?;
    // Wait for the opening camera sequence, then launch an actual bomber.
    while game.world().tick() < 330 {
        game.advance(host.seal()?)?;
    }
    let duration = game.world().vehicle_ticks(field);
    host.submit(source.issue(Command::Produce { unit: field })?)?;
    for _ in (0..duration).step_by(moon2510::session::TICKS_PER_TURN) {
        game.advance(host.seal()?)?;
    }
    let plane = game
        .world()
        .units()
        .find(|u| u.is_aircraft())
        .ok_or("no bomber")?
        .id();
    host.submit(source.issue(Command::Move {
        unit: plane,
        to: at,
    })?)?;
    for _ in 0..80 {
        if game.world().unit(plane).unwrap().pos() == at {
            break;
        }
        game.advance(host.seal()?)?;
    }
    let mut state = client().state.unwrap();
    state.game = game;
    state.player = human;
    let mut app = App::new(state);
    let state = app.state.as_ref().unwrap();
    let w = state.game.world();
    assert_eq!(w.visible_aircraft_at(human, at).unwrap().id(), plane);
    assert_eq!(w.visible_unit_at(human, at).unwrap().id(), building);
    app.camera.focus = [f32::from(at.x) + 0.5, f32::from(at.y) + 0.5];
    app.camera.zoom = 2.;
    let mut c = Canvas::new(1200, 740);
    let view = app.camera.view(&c, w);
    let stacks = view.stacks(w, human);
    assert!(stacks.contains(&at));
    assert!(!view.stacks(w, Player(0)).contains(&at));
    assert!(!view.stacks(w, Player(2)).contains(&at));
    // Both friendly markers must survive the minimap projection.
    let map = view.minimap.as_ref().unwrap();
    map.draw(&mut c, w, human, &view, &stacks, &[plane, building].into());
    let [x, y] = map.center(at);
    for (id, above) in [(plane, true), (building, false)] {
        let rgb = art::unit_color(w.unit(id).unwrap());
        let color = [16, 8, 0].map(|shift| ((rgb >> shift) & 255u32) as f32 / 255.);
        assert!(c.vertices.as_chunks::<6>().0.iter().any(|rect| {
            let left = (rect[0].pos[0] + 1.) * c.w * 0.5;
            let right = (rect[2].pos[0] + 1.) * c.w * 0.5;
            let edge = (1. - rect[if above { 2 } else { 0 }].pos[1]) * c.h * 0.5;
            let offset = if above { y - edge } else { edge - y };
            rect[0].color[..3] == color
                && ((left + right) * 0.5 - x).abs() < 0.01
                && (0.25..0.75).contains(&offset)
        }));
    }
    let [top, bottom] = [plane, building].map(|id| view.placement(w.unit(id).unwrap(), &stacks).0);
    assert!(top[1] < view.center(at)[1] && bottom[1] > view.center(at)[1]);
    for (cursor, id) in [(top, plane), (bottom, building)] {
        app.cursor = cursor.map(|v| v * c.scale);
        app.click(PhysicalSize::new(1200, 740), MouseButton::Left)?;
        assert_eq!(app.single(), Some(id));
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_aa_shortcut_uses_only_owned_surface_units() -> Result<()> {
    use crate::Session;
    let dir = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
    let data = Archive::open(&dir)?;
    let p = data.parameters()?;
    for name in [
        "!ds_ucsmission2",
        "!ds_lcmission1",
        "!ds_edmission5",
        "!ds_edmission10",
    ] {
        let (m, l) = data.mission(name)?;
        let mut state = client().state.unwrap();
        state.player = Player(1);
        state.game = match name {
            "!ds_ucsmission2" => Session::ucs_defense(l, &m, &p, &data.script("ls_ucs_m02")?, 12)?,
            "!ds_lcmission1" => Session::lc(l, &m, &p, &data, 12)?,
            "!ds_edmission5" => Session::ed5(l, &m, &p, &data, 12)?,
            _ => Session::ed10(l, &m, &p, &data, 12)?,
        }
        .with_fog()?;
        let w = state.game.world();
        for aircraft in w.units().filter(|u| u.is_aircraft()) {
            let phase = crate::terminal::flight_status(aircraft).unwrap();
            assert!(selected_text(w, Some(aircraft.id()), None).contains(&phase));
        }
        let ids: Vec<_> = w
            .units()
            .filter(|u| {
                u.player() == state.player
                    && u.layer() == Layer::Surface
                    && u.anti_air_damage().is_some()
            })
            .map(Unit::id)
            .collect();
        if name == "!ds_ucsmission2" {
            assert_eq!(ids.len(), 10);
        }
        if name == "!ds_lcmission1" {
            assert_eq!(ids.len(), 20);
        }
        let mut app = App::new(state);
        app.selected.clear();
        if ids.is_empty() {
            assert!(app.key(KeyCode::Digit8).is_err());
            assert!(app.selected.is_empty());
            continue;
        }
        for &id in ids.iter().chain(ids.first()) {
            app.key(KeyCode::Digit8)?;
            assert_eq!(app.single(), Some(id));
            let state = app.state.as_ref().unwrap();
            let w = app.visible_world(state);
            let unit = w.unit(id).unwrap();
            assert_eq!(app.camera.focus, symbol(unit).0);
            assert!(
                selected_text(w, Some(id), None)
                    .contains(&format!("R{}", unit.anti_air_range().unwrap()))
            );
            if name == "!ds_lcmission1" {
                assert_eq!(
                    crate::terminal::aa_status(unit, state.player).as_deref(),
                    Some("AUTO AA")
                );
                assert!(crate::terminal::aa_status(unit, Player(0)).is_none());
            }
        }
        if name == "!ds_lcmission1" {
            app.cursor = [600., 370.];
            let err = app
                .click(PhysicalSize::new(1200, 740), MouseButton::Right)
                .unwrap_err();
            assert!(err.to_string().contains("automatically"));
        }
        assert!(app.inputs.is_empty());
    }
    Ok(())
}
