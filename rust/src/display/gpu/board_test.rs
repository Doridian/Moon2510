//! Present a real turn on the same surface and GPU buffers. A site
//! completes on the last tick. A second, identical site stays under fog.
use super::*;
use crate::display::{App, art, tests::client};
use moon2510::{
    session::TICKS_PER_TURN,
    skirmish,
    turns::{Host, MachineId, OrderNo, OrderSource},
    world::{Building, Command, Player, Pos},
};

#[test]
#[ignore = "requires a GPU adapter"]
fn offscreen_triangle_basin_construction_and_fog() -> Result<()> {
    let mut state = client().state.unwrap();
    state.game = skirmish::builders(2, 12)?.with_fog()?;
    let mut control = skirmish::builders(2, 12)?.with_fog()?;
    let mut host = Host::new(2)?;
    let near = Pos { x: 9, y: 8 };
    let far = Pos { x: 54, y: 53 };
    for (slot, at) in [(0, near), (1, far)] {
        let mut source = OrderSource::new(MachineId(slot), OrderNo(0))?;
        let builder = state
            .game
            .world()
            .units()
            .find(|u| u.player() == Player(slot) && u.is_builder())
            .unwrap();
        host.submit(source.issue(Command::Construct {
            unit: builder.id(),
            building: Building::PowerPlant,
            at,
        })?)?;
    }
    let mut app = App::new(state);
    app.camera.following = None;
    app.camera.zoom = 3.;
    let (mut renderer, target) = board_target(&app)?;
    for _ in 0..4 {
        let turn = host.seal()?;
        let expected = control.advance(turn.clone())?;
        let actual = app.state.as_mut().unwrap().game.advance(turn)?;
        assert_eq!(actual, expected);
    }
    for (index, at) in [
        (TICKS_PER_TURN - 2, near),
        (TICKS_PER_TURN - 1, near),
        (TICKS_PER_TURN - 1, far),
    ] {
        app.show_frame(index);
        app.camera.focus = [f32::from(at.x) + 0.5, f32::from(at.y) + 0.5];
        let state = app.state.as_ref().unwrap();
        let world = app.visible_world(state);
        let complete = index == TICKS_PER_TURN - 1;
        assert_eq!(world.unit_at(at).is_some(), complete);
        assert_eq!(world.visible(state.player, at), at == near);
        let mut c = Canvas::new(target.width(), target.height());
        app.frame(&mut c, state);
        renderer.draw(&target, &c.vertices, Some(&c.placements))?;
        let frame = read_frame(&renderer, &target)?;
        let [x, y] = app
            .board_view(&c, world)
            .center(at)
            .map(|v| (v * c.scale).round() as usize);
        let row = target.width() as usize * 4;
        // Sample only the interior of the cell to ignore edge coverage.
        // Count solid colors instead of comparing driver-specific images.
        let count = |rgb: u32| {
            let [_, r, g, b] = rgb.to_be_bytes();
            frame
                .chunks_exact(row)
                .skip(y - 28)
                .take(56)
                .flat_map(|line| line[(x - 28) * 4..(x + 28) * 4].as_chunks::<4>().0)
                .filter(|p| p[..3] == [r, g, b])
                .count()
        };
        if at == far {
            assert_eq!(count(0x0f1b27), 56 * 56);
        } else {
            assert!(count(art::team(state.player)) > 24);
            assert_eq!(
                count(0x936423) > 24,
                !complete,
                "scaffold at tick {}",
                world.tick()
            );
            assert_eq!(
                count(0x53697a) > 24,
                complete,
                "plant at tick {}",
                world.tick()
            );
        }
        assert!(state.game.save() == control.save());
    }
    Ok(())
}

#[test]
#[ignore = "requires a working GPU adapter or software Vulkan"]
fn offscreen_triangle_water_is_opaque_animated_and_anchored_to_the_map() -> Result<()> {
    let instance = wgpu::Instance::default();
    let adapter = block_on(instance.request_adapter(&Default::default()))?;
    let format = TextureFormat::Rgba8Unorm;
    let mut renderer = Renderer::new(&adapter, format, None, None)?;
    // A transparent background exposes any phase accidentally used as alpha.
    renderer.clear = wgpu::Color {
        r: 0.,
        g: 0.,
        b: 0.,
        a: 0.,
    };
    let target = renderer.capture_target(256, 256, format)?;
    let mut render = |tick: u16, pan: [usize; 2]| {
        let mut vertices = Vec::new();
        // A single 100px water tile at (10, 9), its dry-ground counterpart,
        // and a plain translucent UI quad. Only the water tile moves.
        for ([x, y], [u, v], [du, dv], color) in [
            (
                [8 + pan[0], 8 + pan[1]],
                [-12., -11.],
                [-1., -1.],
                [0.13, 0.32, 0.4, f32::from(tick) / 4096.],
            ),
            ([136, 8], [-12., 9.], [-1., 1.], [0.13, 0.32, 0.4, 1.]),
            ([8, 136], [-1.; 2], [0.; 2], [1., 0., 0., 0.5]),
        ] {
            let corners = [[0., 0.], [1., 0.], [1., 1.], [0., 1.]];
            for i in [0, 1, 2, 0, 2, 3] {
                let [a, b] = corners[i];
                vertices.push(Vertex {
                    depth_ratio: 1.,
                    pos: [
                        (x as f32 + 100. * a) / 128. - 1.,
                        1. - (y as f32 + 100. * b) / 128.,
                    ],
                    color,
                    uv: [u + a * du, v + b * dv],
                });
            }
        }
        renderer.draw(&target, &vertices, None)?;
        read_frame(&renderer, &target)
    };
    let first = render(0, [0, 0])?;
    let later = render(73, [0, 0])?;
    let shifted = render(73, [13, 7])?;
    let pixel = |frame: &[u8], x: usize, y: usize| frame.as_chunks::<4>().0[y * 256 + x];
    let (mut low, mut high) = (u8::MAX, 0);
    let (mut dry_low, mut dry_high) = (u8::MAX, 0);
    let mut animated = 0;
    let mut pan_errors = 0;
    for y in 10..106 {
        for x in 10..106 {
            let a = pixel(&first, x, y);
            let b = pixel(&later, x, y);
            let c = pixel(&shifted, x + 13, y + 7);
            assert_eq!([a[3], b[3], c[3]], [255; 3]);
            low = low.min(a[2]);
            high = high.max(a[2]);
            animated += usize::from(a[2].abs_diff(b[2]) > 3);
            pan_errors += usize::from(b.iter().zip(c).any(|(p, q)| p.abs_diff(q) > 2));
            let ground = pixel(&first, x + 128, y);
            dry_low = dry_low.min(ground[2]);
            dry_high = dry_high.max(ground[2]);
            assert_eq!(ground, pixel(&later, x + 128, y));
            assert_eq!(ground, pixel(&shifted, x + 128, y));
            assert_eq!(ground[3], 255);
        }
    }
    assert!(high - low > 12, "flat water: blue range {low}..{high}");
    assert!(dry_high - dry_low > 12, "missing ground detail");
    assert!(animated > 96 * 96 / 4, "only {animated} pixels changed");
    assert!(pan_errors < 96, "{pan_errors} pixels drifted during pan");
    let [r, g, b, alpha] = pixel(&first, 50, 180);
    assert_eq!((g, b), (0, 0));
    assert!(r.abs_diff(128) <= 1 && alpha.abs_diff(128) <= 1);
    Ok(())
}

#[test]
#[ignore = "requires a GPU adapter"]
fn offscreen_triangle_ship_wake_changes_the_water_behind_a_moving_ship() -> Result<()> {
    let mut state = client().state.unwrap();
    state.game = crate::terminal::ship_fixture()?;
    let mut host = Host::new(2)?;
    let mut source = OrderSource::new(MachineId(0), OrderNo(0))?;
    let from = Pos { x: 11, y: 9 };
    let unit = state.game.world().unit_at(from).unwrap().id();
    host.submit(source.issue(Command::Move {
        unit,
        to: Pos { x: 18, y: 9 },
    })?)?;
    let mut app = App::new(state);
    app.camera.focus = [14., 8.];
    app.camera.zoom = 2.4;
    app.camera.following = None;
    let (mut renderer, target) = board_target(&app)?;
    let mut c = board_canvas();
    c.no_hud = true;
    for _ in 0..8 {
        app.state.as_mut().unwrap().game.advance(host.seal()?)?;
        for index in 0..TICKS_PER_TURN {
            app.show_frame(index);
            let state = app.state.as_ref().unwrap();
            let world = app.visible_world(state);
            let ship = world.unit(unit).unwrap();
            if ship.pos().x < 15 {
                continue;
            }
            let at = app
                .headings
                .trails(state.player, world.tick(), ship.layer())
                .iter()
                .find(|step| step.ship && step.to == ship.pos())
                .unwrap()
                .from;
            let view = app.board_view(&c, world);
            let [x, y] = view.center(at).map(|v| (v * c.scale).round() as usize);
            let pitch = view.center(Pos { x: at.x + 1, ..at })[0] - view.center(at)[0];
            let r = (pitch * c.scale * 0.4) as usize;
            // Hold tick and shader phase fixed. Resetting observations
            // removes the wake. Sample inside the vacated tile so changes
            // in the ship's heading cannot make this test pass.
            app.frame(&mut c, state);
            renderer.draw(&target, &c.vertices, Some(&c.placements))?;
            let moving = read_frame(&renderer, &target)?;
            app.headings = Default::default();
            app.headings.observe(world, state.player, ship.layer());
            let mut still = board_canvas();
            still.no_hud = true;
            app.frame(&mut still, state);
            renderer.draw(&target, &still.vertices, Some(&still.placements))?;
            let settled = read_frame(&renderer, &target)?;
            let diff = (y - r..y + r)
                .map(|row| {
                    let offset = 4 * (row * target.width() as usize + x);
                    (offset - 4 * r..offset + 4 * r)
                        .step_by(4)
                        .filter(|i| moving[*i..*i + 3] != settled[*i..*i + 3])
                        .count()
                })
                .sum::<usize>();
            assert!(diff > 20, "only {diff} wake pixels");
            return Ok(());
        }
    }
    panic!("ship never crossed the sampling area");
}
