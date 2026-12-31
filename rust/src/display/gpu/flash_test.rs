use super::*;

#[test]
#[ignore = "requires a working GPU adapter or software Vulkan"]
fn offscreen_triangle_flash() -> Result<()> {
    // An odd width puts the center pixel on both the peak and the quad seam.
    const SIDE: u32 = 65;
    let mut canvas = Canvas::new(SIDE, SIDE);
    let color = [1., 0.75, 0.5, 0.8];
    for [x, y] in [
        [-1., 1.],
        [1., 1.],
        [1., -1.],
        [-1., 1.],
        [1., -1.],
        [-1., -1.],
    ] {
        canvas.vertices.push(Vertex {
            depth_ratio: 1.,
            pos: [x, y],
            color,
            uv: [0.5 + 0.5 * x, -2.5 - 0.5 * y],
        });
    }

    let instance = wgpu::Instance::default();
    let format = TextureFormat::Rgba8Unorm;
    for requested in [1, 4] {
        let adapter = block_on(instance.request_adapter(&Default::default()))?;
        let mut renderer = Renderer::with_samples(&adapter, format, None, None, requested)?;
        if requested == 4 && renderer.samples == 1 {
            continue;
        }
        assert_eq!(renderer.samples, requested);
        renderer.clear = wgpu::Color::BLACK;
        let target = renderer.capture_target(SIDE, SIDE, format)?;
        renderer.draw(&target, &canvas.vertices, None)?;
        let frame = read_frame(&renderer, &target)?;
        assert_eq!(frame.len(), (SIDE * SIDE * 4) as usize);

        // Check the entire radial profile through the rim and into the
        // black corners, allowing for rounding during blending and resolve.
        let position = |pixel: usize| (2. * pixel as f32 + 1.) / SIDE as f32 - 1.;
        for (i, rgba) in frame.as_chunks::<4>().0.iter().enumerate() {
            let x = position(i % SIDE as usize);
            let y = position(i / SIDE as usize);
            let alpha = color[3] * (1. - x * x - y * y).max(0.).powi(2);
            let expected = [alpha, alpha * 0.75, alpha * 0.5, 1.];
            for (&value, channel) in rgba.iter().zip(expected) {
                assert!(
                    (f32::from(value) - 255. * channel).abs() <= 4.,
                    "{requested}x at ({x}, {y}) got {rgba:?}, expected {expected:?}"
                );
            }
        }
    }
    Ok(())
}
