use super::*;
use crate::display::facing::{COS, Facing};

#[test]
#[ignore = "requires a working GPU adapter or software Vulkan"]
fn offscreen_triangle_preview() -> Result<()> {
    // A raised red fin casts its shadow to the left of the mesh.
    let model = models::Model {
        vertices: [[-0.1, -0.35, -0.3], [-0.1, 0.35, -0.3], [0.21, 0., 0.]]
            .map(|[x, y, z]| [x, y, z, 0., 0., 1., 0., 0., 0., 0., 0.])
            .to_vec(),
        bounds: [0., 0.3 * COS, 0.21, 1.],
        muzzles: vec![],
        batches: vec![(
            0..3,
            models::Picture {
                size: [1, 1],
                pixels: vec![255, 0, 0, 255],
            },
        )],
    };
    let placement = model.instance(
        [0., 0., 1., -1.],
        Facing {
            hull: std::f32::consts::FRAC_PI_2,
            turret: 0.,
        },
    );
    let instance = wgpu::Instance::default();
    for format in [TextureFormat::Rgba8Unorm, TextureFormat::Rgba8UnormSrgb] {
        let adapter = block_on(instance.request_adapter(&Default::default()))?;
        let mut renderer = Renderer::with_samples(
            &adapter,
            format,
            None,
            Some(std::slice::from_ref(&model)),
            1,
        )?;
        renderer.clear = wgpu::Color::WHITE;
        let target = renderer.capture_target(128, 128, format)?;
        let mut render = |unit| {
            let mut draws = models::Placements {
                instances: [(0, vec![unit])].into(),
                ..Default::default()
            };
            draws.light.direction = [1., 0., 0.];
            renderer.draw(&target, &[], Some(&draws))?;
            read_frame(&renderer, &target)
        };
        let normal = render(placement)?;
        let preview = render(placement.preview())?;
        // Classify the silhouette from the normal draw so edge coverage
        // can vary between adapters.
        let mut shadow = 0;
        let mut cyan = 0usize;
        let mut holes = 0usize;
        let preview = preview.as_chunks::<4>().0;
        for (i, &pixel) in normal.as_chunks::<4>().0.iter().enumerate() {
            let shown = preview[i];
            if pixel[1] != 0 {
                shadow += usize::from(pixel != [255; 4]);
                assert_eq!(shown, [255; 4], "{format:?} preview outside mesh at {i}");
            } else if (i / 128 + i % 128) % 2 == 1 {
                assert_eq!(
                    shown, [255; 4],
                    "{format:?} expected clear background at {i}"
                );
                holes += 1;
            } else {
                let [r, g, b, a] = shown;
                assert!(
                    g.min(b) > 110 && r < 85 && a == 255,
                    "{format:?} expected cyan at {i}, got {shown:?}"
                );
                cyan += 1;
            }
        }
        assert!(shadow > 64, "normal mesh must cast a visible shadow");
        assert!(cyan > 64 && cyan.abs_diff(holes) < cyan / 8);
    }
    Ok(())
}
