use super::*;
use crate::display::{facing::Facing, light::Light};

#[test]
#[ignore = "requires a working GPU adapter or software Vulkan"]
fn offscreen_triangle_portrait_has_independent_depth_camera_and_scissor() -> Result<()> {
    let quad = [
        [-1., -1.],
        [1., -1.],
        [1., 1.],
        [-1., -1.],
        [1., 1.],
        [-1., 1.],
    ];
    let pad = |depth, color| models::Model {
        vertices: quad
            .map(|[x, y]| [x * 0.29, y * 0.44, 0., 0., 0., 1., 0., 0., 0., 0., 0.])
            .to_vec(),
        bounds: [0., 0.09, depth, 1.],
        muzzles: vec![],
        damage: Default::default(),
        batches: vec![(0..6, models::Picture::new([1, 1], color))],
    };
    // The board's green model lies closer than the red portrait. A fresh
    // depth clear must let the portrait cover it after the white panel.
    let meshes = [
        pad(0.1, vec![0, 255, 0, 255]),
        pad(-0.1, vec![255, 0, 0, 255]),
    ];
    let facing = Facing {
        hull: std::f32::consts::FRAC_PI_2,
        turret: 0.,
    };
    let unit = meshes[0].instance([0., 0., 2.2, -1.5], facing);
    let instance = meshes[1]
        .instance([0., 0., 1.8, -0.62], facing)
        .with_shadow([0., 0.3, 1.8, -0.25]);
    let rect = |w, h, color| {
        quad.map(|[x, y]| Vertex {
            pos: [w * x, h * y],
            color,
            uv: [-1.; 2],
            depth_ratio: 0.25,
        })
    };
    let layers = [
        rect(1., 1., [0., 0., 0., 1.]),
        rect(0.5, 0.5, [1.; 4]),
        rect(0.7, 0.0625, [0., 0., 1., 1.]),
    ];
    let gpu = wgpu::Instance::default();
    let format = TextureFormat::Rgba8Unorm;
    for samples in [1, 4] {
        let adapter = block_on(gpu.request_adapter(&Default::default()))?;
        let mut renderer = Renderer::with_samples(&adapter, format, None, Some(&meshes), samples)?;
        let target = renderer.capture_target(128, 128, format)?;
        let mut draws = models::Placements {
            instances: [(0, vec![unit])].into(),
            light: Light::tunnel(),
            surface: 0..6,
            split: 6,
            portrait: Some(models::Portrait {
                index: 1,
                instance,
                split: 12,
                clip: [0.375, 0.3125, 0.25, 0.25], // x 48..80, y 40..72
            }),
            ..Default::default()
        };
        for scene in 0..3 {
            if scene == 1 {
                draws.perspective = Some([0., 256., 128.]);
            } else if scene == 2 {
                draws.instances.clear();
            }
            renderer.draw(&target, layers.as_flattened(), Some(&draws))?;
            let frame = read_frame(&renderer, &target)?;
            let pixel = |x: usize, y: usize| frame.as_chunks::<4>().0[y * 128 + x];
            let red = pixel(64, 55);
            assert!(red[0] > 230 && red[1..] == [0, 0, 255], "{red:?}");
            assert_eq!(pixel(64, 64), [0, 0, 255, 255]); // menu covers portrait
            assert_eq!(pixel(64, 45), [255; 4]); // no portrait shadow
            assert_eq!(pixel(42, 55), [255; 4]); // clipped left
            assert_eq!(pixel(64, 74), [255; 4]); // clipped bottom
            let outside = pixel(28, 55);
            if scene == 0 {
                // The battlefield still has its original position and tunnel light.
                assert!(outside[1].abs_diff(184) <= 2 && outside[0] == 0);
            } else {
                // Near terrain hides the model, then there are no board instances.
                assert_eq!(outside, [0, 0, 0, 255]);
            }
        }
    }
    Ok(())
}
