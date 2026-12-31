use super::*;

#[test]
#[ignore = "requires a working GPU adapter or software Vulkan"]
fn offscreen_triangle_msaa_resolves_the_diagonal_and_clears_after_resize() -> Result<()> {
    let instance = wgpu::Instance::default();
    let format = TextureFormat::Rgba8Unorm;
    let triangle = [[-1., 1.], [1., 1.], [-1., -1.]].map(|pos| Vertex {
        depth_ratio: 1.,
        pos,
        color: [1.; 4],
        uv: [-1.; 2],
    });
    for requested in [1, 4] {
        let adapter = block_on(instance.request_adapter(&Default::default()))?;
        let mut renderer = Renderer::with_samples(&adapter, format, None, None, requested)?;
        if requested == 4 && renderer.samples == 1 {
            return Ok(());
        }
        assert_eq!(renderer.samples, requested);
        renderer.clear = wgpu::Color::BLACK;

        // Reuse the renderer across both growing and shrinking targets.
        // Width 65 also crosses the 256-byte readback pitch boundary.
        for (width, height) in [(32, 32), (65, 37), (29, 53)] {
            let target = renderer.capture_target(width, height, format)?;
            renderer.draw(&target, &triangle, None)?;
            let frame = read_frame(&renderer, &target)?;
            let (w, h) = (width as usize, height as usize);
            assert_eq!(frame.len(), w * h * 4);
            let mut partial = 0;
            for (i, &[r, g, b, a]) in frame.as_chunks::<4>().0.iter().enumerate() {
                assert_eq!([g, b, a], [r, r, 255]);
                // The triangle covers x/w + y/h < 1. Only pixels cut by
                // this line may resolve to anything other than black or white.
                let corner = (i % w) * h + (i / w) * w;
                if corner + w + h <= w * h {
                    assert_eq!(r, 255);
                } else if corner >= w * h {
                    assert_eq!(r, 0);
                } else if r != 0 && r != 255 {
                    assert!(matches!(r, 63..=65 | 127..=129 | 190..=192), "{r}");
                    partial += 1;
                }
            }
            if requested == 1 {
                assert_eq!(partial, 0);
            } else {
                assert!(partial >= w.min(h) / 2, "{w}x{h}: {partial} mixed pixels");
            }

            renderer.draw(&target, &[], None)?;
            let empty = read_frame(&renderer, &target)?;
            assert_eq!(empty.len(), frame.len());
            assert!(
                empty
                    .as_chunks::<4>()
                    .0
                    .iter()
                    .all(|p| *p == [0, 0, 0, 255])
            );
        }
    }
    Ok(())
}
