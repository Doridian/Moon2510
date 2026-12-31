use super::*;
use crate::display::{
    facing::{COS, Facing, SIN},
    light::Light,
};

fn face(depth: f32, rgba: [u8; 4], lamp: bool) -> models::Model {
    // Invert the projection so faces at different depths share a silhouette.
    let vertices = [[-0.4, -0.4], [0.4, -0.4], [0., 0.4]]
        .map(|[x, y]| {
            let y = y - 0.09;
            [
                x,
                SIN * y - COS * depth,
                -COS * y - SIN * depth,
                0.,
                0.,
                1.,
                0.,
                0.,
                0.,
                0.,
                0.,
            ]
        })
        .to_vec();
    let mut image = models::Picture::new([1, 1], rgba.to_vec());
    image.lamp = lamp;
    models::Model {
        vertices,
        bounds: [0., 0., 0., 1.],
        muzzles: vec![],
        damage: Default::default(),
        batches: vec![(0..3, image)],
    }
}

#[test]
#[ignore = "requires a working GPU adapter or software Vulkan"]
fn offscreen_triangle_unlit_lamp_coverage_depth_and_masks() -> Result<()> {
    let amber = [206, 91, 16, 255];
    let meshes = [
        face(-0.2, [255, 0, 0, 0], true),
        face(-0.2, [255, 0, 0, 128], true),
        face(0.2, amber, true),
        face(0., [0, 0, 0, 255], false),
        face(0.2, amber, false),
    ];
    let unit = meshes[0].instance(
        [0., 0., 1., -1.],
        Facing {
            hull: std::f32::consts::FRAC_PI_2,
            turret: 0.,
        },
    );
    let gpu = wgpu::Instance::default();
    for format in [TextureFormat::Rgba8Unorm, TextureFormat::Rgba8UnormSrgb] {
        let adapter = block_on(gpu.request_adapter(&Default::default()))?;
        let mut renderer = Renderer::with_samples(&adapter, format, None, Some(&meshes), 1)?;
        renderer.clear = wgpu::Color::WHITE;
        let target = renderer.capture_target(64, 64, format)?;
        let mut render = |hour, indices: &[usize], instances: &[models::Instance]| {
            let draws = models::Placements {
                light: Light::phase(hour),
                instances: indices.iter().map(|&i| (i, instances.to_vec())).collect(),
                ..Default::default()
            };
            renderer.draw(&target, &[], Some(&draws))?;
            read_frame(&renderer, &target)
        };
        let center = |frame: &[u8]| frame.as_chunks::<4>().0[32 * 64 + 32];
        for hour in [0, 128] {
            let clear = render(hour, &[0], &[unit])?;
            assert!(clear.iter().all(|&v| v == 255), "clear card cast a shadow");
            // A transparent face must not write depth over a later lamp.
            let visible = center(&render(hour, &[0, 2], &[unit])?);
            for (value, expected) in visible.into_iter().zip(amber) {
                assert!(
                    value.abs_diff(expected) <= 1,
                    "{format:?} {hour} {visible:?}"
                );
            }
            // The same lamp behind an opaque hull is occluded.
            assert_eq!(center(&render(hour, &[2, 3], &[unit])?), [0, 0, 0, 255]);
            let [red, g, b, a] = center(&render(hour, &[1, 3], &[unit])?);
            let expected = if format.has_srgb_suffix() { 188 } else { 128 };
            assert!(red.abs_diff(expected) <= 2, "{format:?} {hour} {red}");
            assert_eq!([g, b, a], [0, 0, 255]);
        }
        // The same preview and construction cuts as an opaque surface,
        // even when one completed lamp sits between them in the instance list.
        let at = |x| models::Instance {
            rect: [x, 0., 0.7, -1.],
            ..unit
        };
        let masks = [at(-0.65).preview(), at(0.65).constructing(0.6)];
        let mixed = render(0, &[2], &[masks[0], at(0.).with_shadow([0.; 4]), masks[1]])?;
        let reference = render(0, &[4], &masks)?;
        for (i, (pixel, expected)) in mixed
            .as_chunks::<4>()
            .0
            .iter()
            .zip(reference.as_chunks::<4>().0)
            .enumerate()
        {
            if !(20..44).contains(&(i % 64)) {
                assert_eq!(pixel, expected, "{format:?} mask changed at {i}");
            }
        }
        assert_ne!(center(&mixed), [255; 4]);
    }
    Ok(())
}

#[test]
#[ignore = "requires a working GPU adapter or software Vulkan"]
fn offscreen_triangle_foliage_discards_holes_without_masking_ordinary_hulls() -> Result<()> {
    let meshes = [
        face(-0.2, [0, 255, 0, 127], false),
        face(-0.2, [0, 255, 0, 128], false),
        face(0.2, [200, 0, 0, 255], false),
    ];
    let hull = meshes[0]
        .instance(
            [0., 0., 1., -1.],
            Facing {
                hull: std::f32::consts::FRAC_PI_2,
                turret: 0.,
            },
        )
        .with_shadow([0.; 4]);
    let leaves = models::Instance {
        stage: models::Stage::Foliage,
        ..hull
    };
    let gpu = wgpu::Instance::default();
    for format in [TextureFormat::Rgba8Unorm, TextureFormat::Rgba8UnormSrgb] {
        let adapter = block_on(gpu.request_adapter(&Default::default()))?;
        let mut renderer = Renderer::with_samples(&adapter, format, None, Some(&meshes), 1)?;
        let target = renderer.capture_target(64, 64, format)?;
        let mut render = |index, front| -> Result<[u8; 4]> {
            let draws = models::Placements {
                light: Light::phase(128),
                instances: [(index, vec![front]), (2, vec![hull])].into(),
                ..Default::default()
            };
            renderer.draw(&target, &[], Some(&draws))?;
            Ok(read_frame(&renderer, &target)?.as_chunks::<4>().0[32 * 64 + 32])
        };
        let [r, g, b, a] = render(0, leaves)?;
        assert!(r > 0 && [g, b, a] == [0, 0, 255]);
        let opaque = render(0, hull)?;
        assert!(opaque[1] > 0 && opaque[0] == 0);
        assert_eq!(opaque, render(1, leaves)?);
    }
    Ok(())
}
