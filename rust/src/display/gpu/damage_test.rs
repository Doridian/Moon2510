use super::*;
use crate::display::facing::Facing;
use moon2510::{
    skirmish,
    world::{Building, Player},
};

#[test]
#[ignore = "requires a GPU adapter and the repository art/models directory"]
fn offscreen_triangle_basin_damage_is_per_instance() -> Result<()> {
    let game = skirmish::builders(2, 12)?;
    let mut catalog = models::Models::built_in(&game).expect("Basin models");
    let index = catalog.preview_index(Player(0), Building::Base).unwrap();
    let model = &catalog.meshes[index];
    let [left, right] = [-0.5, 0.5].map(|x| model.instance([x, 0., 0.9, -1.8], Facing::default()));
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

        // Compare mixed draws to uniform draws at the same pixel positions.
        let mut frames = Vec::new();
        for damage in 0..=3 {
            let a = models::Instance { damage, ..left };
            let b = models::Instance { damage, ..right };
            let both = render(a, b)?;
            assert!(
                !frames.contains(&both),
                "{format:?}: repeated stage {damage}"
            );
            frames.push(both);
            for (mixed, expected) in [
                (render(a, right)?, [&frames[damage as usize], &frames[0]]),
                (render(left, b)?, [&frames[0], &frames[damage as usize]]),
            ] {
                for (i, half) in mixed.as_chunks::<{ 256 * 4 }>().0.iter().enumerate() {
                    let start = i * half.len();
                    assert!(
                        half == &expected[i % 2][start..start + half.len()],
                        "{format:?}: stage {damage} leaked across the batch at row {}",
                        i / 2
                    );
                }
            }
        }
        assert!(
            render(left, right)? == frames[0],
            "{format:?}: stale damage"
        );
        let ghost = left.preview();
        let site = right.constructing(0.6);
        let clean = render(ghost, site)?;
        let marked = render(
            models::Instance { damage: 3, ..ghost },
            models::Instance { damage: 2, ..site },
        )?;
        assert!(clean == marked, "{format:?}: damaged preview or site");
    }
    check_two_images(&adapter, &mut catalog.meshes[index])
}

fn check_two_images(adapter: &wgpu::Adapter, model: &mut models::Model) -> Result<()> {
    for frames in model.damage.values_mut() {
        let worn = &frames[2];
        *frames = Arc::from([models::Picture::new(worn.size, worn.pixels.clone())]);
    }
    let base = model.instance([0., 0., 1.8, -1.8], Facing::default());
    let format = TextureFormat::Rgba8Unorm;
    let mut renderer =
        Renderer::with_samples(adapter, format, None, Some(std::slice::from_ref(model)), 1)?;
    let target = renderer.capture_target(256, 256, format)?;
    let mut render = |damage| {
        let unit = models::Instance { damage, ..base };
        let draws = models::Placements {
            instances: [(0, vec![unit])].into(),
            ..Default::default()
        };
        renderer.draw(&target, &[], Some(&draws))?;
        read_frame(&renderer, &target)
    };
    let intact = render(0)?;
    assert!(render(1)? == intact);
    let worn = render(2)?;
    assert!(worn != intact);
    assert!(render(3)? == worn);
    assert!(render(4)? == intact);
    Ok(())
}
