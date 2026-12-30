use super::*;
use crate::display::{facing::Facing, light::heat_glow};
use moon2510::{land::Land, skirmish};

#[test]
#[ignore = "requires a working GPU adapter or software Vulkan"]
fn offscreen_triangle_heat_glow_is_per_finished_hull() -> Result<()> {
    let game = skirmish::start(Land::arena(), None, 12)?;
    let world = game.world();
    let tank = world.units().find(|u| !u.is_factory()).unwrap();
    let owner = tank.player();
    let mut catalog = models::Models::default();
    catalog.add_skirmish_models(world);
    let index = catalog.visible_index(tank, world, owner).unwrap();
    let model = &catalog.meshes[index];
    let [left, right] = [-0.5, 0.5].map(|x| model.instance([x, 0., 0.9, -1.8], Facing::default()));
    let hot = |unit| models::Instance {
        heat_glow: heat_glow(owner, owner, Some((90, 100))),
        ..unit
    };
    let instance = wgpu::Instance::default();
    let adapter = block_on(instance.request_adapter(&Default::default()))?;
    for format in [TextureFormat::Rgba8Unorm, TextureFormat::Rgba8UnormSrgb] {
        let mut renderer =
            Renderer::with_samples(&adapter, format, None, Some(std::slice::from_ref(model)), 1)?;
        let target = renderer.capture_target(512, 256, format)?;
        let mut render = |a, b| {
            let draws = models::Placements {
                instances: [(0, vec![a, b])].into(),
                ..Default::default()
            };
            renderer.draw(&target, &[], Some(&draws))?;
            read_frame(&renderer, &target)
        };
        let cold = render(left, right)?;
        let mixed = render(hot(left), right)?;
        let mut warmer = 0;
        for (i, (a, b)) in cold
            .as_chunks::<4>()
            .0
            .iter()
            .zip(mixed.as_chunks::<4>().0)
            .enumerate()
        {
            if a != b {
                assert!(i % 512 < 256, "{format:?}: heat leaked to the next hull");
                assert_eq!(&a[1..], &b[1..]);
                assert!(a[0] < b[0]);
                warmer += 1;
            }
        }
        assert!(warmer > 128, "{format:?}: only {warmer} red pixels");
        assert!(cold == render(left, right)?, "{format:?}: stale heat");
        let ghost = left.preview();
        let site = right.constructing(0.6);
        assert!(
            render(ghost, site)? == render(hot(ghost), hot(site))?,
            "{format:?}: heat on a preview or site"
        );
    }
    Ok(())
}
