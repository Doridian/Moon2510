use super::*;

#[test]
#[ignore = "requires a working GPU adapter or software Vulkan"]
fn offscreen_triangle_interface_keeps_order_and_replaces_the_sheet() -> Result<()> {
    let instance = wgpu::Instance::default();
    let mut vertices = Vec::new();
    // Over a black panel, cover the sheet with a blue label, then draw a
    // tinted sprite over the middle of that label. Draw all in one batch.
    for (w, h, color, uv, span) in [
        (1., 1., [0., 0., 0., 1.], [-1.; 2], 0.),
        (1., 1., [1.; 4], [0., 2.], 1.),
        (1., 0.2, [0., 0., 1., 1.], [-1.; 2], 0.),
        (0.2, 0.2, [0.5, 1., 1., 1.], [0., 2.], 0.),
    ] {
        for i in [0, 1, 2, 0, 2, 3] {
            let [x, y] = [[0., 0.], [1., 0.], [1., 1.], [0., 1.]][i];
            vertices.push(Vertex {
                pos: [w * (2. * x - 1.), h * (1. - 2. * y)],
                depth_ratio: 1.,
                color,
                uv: [uv[0] + span * x, uv[1] + span * y],
            });
        }
    }
    for (format, samples, half) in [
        (TextureFormat::Rgba8Unorm, 1, 128),
        (TextureFormat::Rgba8UnormSrgb, 4, 188),
    ] {
        let adapter = block_on(instance.request_adapter(&Default::default()))?;
        let mut renderer = Renderer::with_samples(&adapter, format, None, None, samples)?;
        let target = renderer.capture_target(65, 65, format)?;
        let mut draws = models::Placements {
            interface: Some(Arc::new(Sheet {
                size: [2, 2],
                pixels: vec![
                    180, 90, 50, 255, 0, 254, 0, 255, 255, 255, 255, 0, 0, 255, 0, 128,
                ],
            })),
            ..Default::default()
        };
        renderer.draw(&target, &vertices, Some(&draws))?;
        let cached = renderer.interface.1.clone();
        renderer.draw(&target, &vertices, Some(&draws))?;
        assert_eq!(cached, renderer.interface.1);
        let frame = read_frame(&renderer, &target)?;
        let check = |frame: &[u8], x: usize, y: usize, expected: [u8; 4]| {
            let pixel = frame.as_chunks::<4>().0[y * 65 + x];
            assert!(
                pixel.iter().zip(expected).all(|(a, b)| a.abs_diff(b) <= 3),
                "{format:?} ({x}, {y}) got {pixel:?}, expected {expected:?}"
            );
        };
        check(&frame, 1, 1, [180, 90, 50, 255]); // clamp at outer edges
        check(&frame, 32, 1, [90, 172, 25, 255]); // bilinear midpoint
        check(&frame, 1, 63, [0, 0, 0, 255]);
        check(&frame, 63, 63, [0, half, 0, 255]);
        check(&frame, 1, 32, [0, 0, 255, 255]);
        check(&frame, 32, 32, [90, 90, 50, 255]);

        draws.interface = Some(Arc::new(Sheet {
            size: [1, 1],
            pixels: vec![255; 4],
        }));
        renderer.draw(&target, &vertices, Some(&draws))?;
        check(&read_frame(&renderer, &target)?, 1, 1, [255; 4]);
        renderer.draw(&target, &vertices, None)?;
        let frame = read_frame(&renderer, &target)?;
        check(&frame, 1, 1, [0, 0, 0, 255]);
        check(&frame, 32, 32, [0, 0, 255, 255]);
    }
    Ok(())
}
