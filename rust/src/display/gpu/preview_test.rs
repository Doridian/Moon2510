use super::*;
use crate::display::facing::{COS, Facing};

struct Fin {
    renderer: Renderer,
    target: wgpu::Texture,
    placement: models::Instance,
}

impl Fin {
    fn new(format: TextureFormat, side: u32) -> Result<Self> {
        // A raised red fin casts its shadow to the left of the mesh.
        let model = models::Model {
            vertices: [[-0.1, -0.35, -0.3], [-0.1, 0.35, -0.3], [0.21, 0., 0.]]
                .map(|[x, y, z]| [x, y, z, 0., 0., 1., 0., 0., 0., 0., 0.])
                .to_vec(),
            bounds: [0., 0.3 * COS, 0.21, 1.],
            muzzles: vec![],
            damage: Default::default(),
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
        let adapter = block_on(instance.request_adapter(&Default::default()))?;
        let mut renderer = Renderer::with_samples(
            &adapter,
            format,
            None,
            Some(std::slice::from_ref(&model)),
            1,
        )?;
        renderer.clear = wgpu::Color::WHITE;
        let target = renderer.capture_target(side, side, format)?;
        Ok(Self {
            renderer,
            target,
            placement,
        })
    }

    fn render(&mut self, unit: models::Instance) -> Result<Vec<u8>> {
        let mut draws = models::Placements {
            instances: [(0, vec![unit])].into(),
            ..Default::default()
        };
        draws.light.direction = [1., 0., 0.];
        self.renderer.draw(&self.target, &[], Some(&draws))?;
        read_frame(&self.renderer, &self.target)
    }
}

#[test]
#[ignore = "requires a working GPU adapter or software Vulkan"]
fn offscreen_triangle_preview() -> Result<()> {
    for format in [TextureFormat::Rgba8Unorm, TextureFormat::Rgba8UnormSrgb] {
        let mut fin = Fin::new(format, 128)?;
        let normal = fin.render(fin.placement)?;
        let preview = fin.render(fin.placement.preview())?;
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

#[test]
#[ignore = "requires a working GPU adapter or software Vulkan"]
fn offscreen_triangle_construction() -> Result<()> {
    const SIDE: usize = 512;
    for format in [TextureFormat::Rgba8Unorm, TextureFormat::Rgba8UnormSrgb] {
        let mut fin = Fin::new(format, SIDE as u32)?;
        let normal = fin.render(fin.placement)?;
        let normal = normal.as_chunks::<4>().0;
        assert!(
            normal.iter().any(|p| (1..255).contains(&p[1])),
            "expected a cast shadow"
        );
        let mut previous = 0;
        for progress in [0.25, 0.5, 0.75] {
            let building = fin.render(fin.placement.constructing(progress))?;
            let building = building.as_chunks::<4>().0;
            let mut covered = 0;
            let mut amber = 0;
            for (i, &pixel) in normal.iter().enumerate() {
                let shown = building[i];
                if pixel[1] != 0 {
                    assert_eq!(shown, [255; 4], "unexpected construction shadow at {i}");
                    continue;
                }
                // The fin rises from z=-0.3 at x=-0.1 to z=0 at x=0.21.
                // Height varies along screen X alone, independent of screen Y.
                let x = (2. * (i % SIDE) as f32 + 1.) / SIDE as f32 - 1.;
                let depth = progress - (x + 0.1) / 0.31;
                if depth < 0. {
                    assert_eq!(shown, [255; 4], "mesh above cut at {i}");
                    continue;
                }
                covered += 1;
                if shown == pixel {
                    assert!(depth > 0.03, "missing amber edge at {i}");
                } else {
                    let [r, g, b, a] = shown;
                    assert!(
                        depth < 0.04 && r > 240 && (165..205).contains(&g) && b < 65 && a == 255,
                        "{format:?} progress {progress} depth {depth} got {shown:?}"
                    );
                    amber += 1;
                }
            }
            assert!(amber > 20 && covered > amber);
            assert!(covered > previous, "mesh did not grow at {progress}");
            previous = covered;
        }
    }
    Ok(())
}
