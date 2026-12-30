use super::*;
use crate::display::facing::Facing;
use moon2510::{land::Land, skirmish};

#[test]
#[ignore = "requires a working GPU adapter or software Vulkan"]
fn offscreen_triangle_factory_shutter_and_lamps_are_independent() -> Result<()> {
    let game = skirmish::start(Land::arena(), None, 12)?;
    let world = game.world();
    let factory = world.units().find(|u| u.is_factory()).unwrap();
    let mut catalog = models::Models::default();
    catalog.add_skirmish_models(world);
    let index = catalog
        .visible_index(factory, world, factory.player())
        .unwrap();
    let model = &catalog.meshes[index];
    let hall = model.instance([0., 0., 1.8, -1.8], Facing::default());
    assert_eq!(hall.signal, [0.; 4]);

    let instance = wgpu::Instance::default();
    let adapter = block_on(instance.request_adapter(&Default::default()))?;
    for format in [TextureFormat::Rgba8Unorm, TextureFormat::Rgba8UnormSrgb] {
        let mut renderer =
            Renderer::with_samples(&adapter, format, None, Some(std::slice::from_ref(model)), 1)?;
        let target = renderer.capture_target(384, 384, format)?;
        let mut render = |signal| {
            let unit = models::Instance { signal, ..hall };
            let draws = models::Placements {
                instances: [(0, vec![unit])].into(),
                ..Default::default()
            };
            renderer.draw(&target, &[], Some(&draws))?;
            read_frame(&renderer, &target)
        };
        let closed = render(hall.signal)?;
        let half = render([0.5, 1., 0., 0.])?;
        let red = render([1., 1., 0., 0.])?;
        let green = render([1., 0., 1., 0.])?;

        // Locate the lamps by their response to color alone. The shutter
        // must change other pixels, even with the same red signal.
        let mut lights = 0;
        let mut exposed = 0;
        let mut moving = 0;
        for (i, &open) in red.as_chunks::<4>().0.iter().enumerate() {
            let go = green.as_chunks::<4>().0[i];
            if open != go {
                assert!(
                    open[0] > 240 && open[1] < 15 && go[1] > 240 && go[0] < 15,
                    "{format:?}: unexpected change at pixel {i}: {open:?} to {go:?}"
                );
                lights += 1;
                continue;
            }
            // The dark interior replaces the blue-gray shutter slats.
            let shut = closed.as_chunks::<4>().0[i];
            let midway = half.as_chunks::<4>().0[i];
            exposed += usize::from(shut[2] > open[2].saturating_add(16));
            moving += usize::from(midway[2].abs_diff(open[2]) > 16);
        }
        assert!(
            (12..1024).contains(&lights),
            "{format:?}: {lights} lamp pixels switched"
        );
        assert!(
            exposed > 128,
            "{format:?}: {exposed} shutter pixels exposed"
        );
        assert!(
            moving > 64,
            "{format:?}: {moving} pixels changed after halfway"
        );
        // Reuse both the instance buffer and depth target after the active draw.
        assert!(
            render(hall.signal)? == closed,
            "{format:?}: stale factory signal"
        );
    }
    Ok(())
}
