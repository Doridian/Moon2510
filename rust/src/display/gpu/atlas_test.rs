use super::*;
use terrain::{HEIGHT, SIDE, WIDTH};

const FRAME: usize = 256;

fn tile(vertices: &mut Vec<Vertex>, [col, row]: [usize; 2], x: f32, y: f32, size: f32) {
    let corners = [[0., 0.], [1., 0.], [1., 1.], [0., 1.]];
    for i in [0, 1, 2, 0, 2, 3] {
        let [s, t] = corners[i];
        let texel = |index: usize, f: f32| (index * SIDE) as f32 + 0.5 + f * (SIDE - 1) as f32;
        vertices.push(Vertex {
            depth_ratio: 1.,
            pos: [
                2. * (x + s * size) / FRAME as f32 - 1.,
                1. - 2. * (y + t * size) / FRAME as f32,
            ],
            color: [1.; 4],
            uv: [texel(col, s) / WIDTH as f32, texel(row, t) / HEIGHT as f32],
        });
    }
}

#[test]
#[ignore = "requires a working GPU adapter or software Vulkan"]
fn offscreen_triangle_terrain_minification() -> Result<()> {
    let mut pixels = [255, 0, 255, 255].repeat(WIDTH * HEIGHT);
    let mut vertices = Vec::new();
    let middle = [17, 8];
    for (i, [col, row]) in [[0, 0], middle, [31, 15]].into_iter().enumerate() {
        for y in 0..SIDE {
            for x in 0..SIDE {
                let at = ((row * SIDE + y) * WIDTH + col * SIDE + x) * 4;
                pixels[at..at + 3].fill(if (x ^ y) & 1 == 0 { 0 } else { 255 });
            }
        }
        // First and last sample centers come within 1/16 pixel of the edges.
        for (j, pan) in [0.4375, -0.4375].into_iter().enumerate() {
            let x = (16 * i + 4) as f32 + pan;
            let y = (16 * j + 4) as f32 + pan;
            tile(&mut vertices, [col, row], x, y, 11.);
        }
    }
    // At one pixel per tile the pixel center and a covered sample can
    // belong to different triangles. Surround the test tile with the
    // same checkerboard so all the samples must still average to gray.
    for y in 35..=37 {
        for x in 3..=5 {
            tile(
                &mut vertices,
                middle,
                x as f32 + 0.4375,
                y as f32 + 0.4375,
                1.,
            );
        }
    }
    tile(&mut vertices, middle, 64.5, 4.5, 45.);
    tile(&mut vertices, middle, 4.5, 64.5, 126.);
    // The untouched magenta tile supplies opaque blue water, then a
    // red bed with quarter coverage. Dry surfaces keep full coverage.
    for color in [[0., 0., 1., 1.], [1., 0., 0., 0.25]] {
        let start = vertices.len();
        tile(&mut vertices, [2, 3], 160., 160., 32.);
        for v in &mut vertices[start..] {
            v.color = color;
        }
    }

    let instance = wgpu::Instance::default();
    for (format, samples) in [TextureFormat::Rgba8Unorm, TextureFormat::Rgba8UnormSrgb]
        .into_iter()
        .flat_map(|format| [1, 4].map(|samples| (format, samples)))
    {
        let adapter = block_on(instance.request_adapter(&Default::default()))?;
        let mut renderer = Renderer::with_samples(&adapter, format, Some(&pixels), None, samples)?;
        let target = renderer.device.create_texture(&wgpu::TextureDescriptor {
            label: Some("offscreen terrain"),
            size: wgpu::Extent3d {
                width: FRAME as u32,
                height: FRAME as u32,
                depth_or_array_layers: 1,
            },
            mip_level_count: 1,
            sample_count: 1,
            dimension: wgpu::TextureDimension::D2,
            texture_binding_view_dimension: None,
            format,
            usage: wgpu::TextureUsages::RENDER_ATTACHMENT | wgpu::TextureUsages::COPY_SRC,
            view_formats: &[],
        });
        renderer.draw(&target, &vertices, None)?;
        let frame = read_frame(&renderer, &target)?;
        let check = |x: usize, y: usize, expected: u8| {
            let at = (y * FRAME + x) * 4;
            let rgb = &frame[at..at + 3];
            assert!(
                rgb.iter().all(|v| v.abs_diff(expected) <= 3),
                "{format:?} ({x},{y}) was {rgb:?}, expected gray {expected}"
            );
        };
        // The outer pixel of an isolated quad has partial coverage
        // under MSAA and correctly contains some background color.
        let inset = usize::from(renderer.samples > 1);
        for left in [4, 20, 36] {
            for top in [4, 20] {
                for y in top + inset..top + 11 - inset {
                    for x in left + inset..left + 11 - inset {
                        check(x, y, 128);
                    }
                }
            }
        }
        check(4, 36, 128);
        // Exact black and white texel centers blended toward gray by log2(63/45).
        check(74, 14, 62);
        check(79, 14, 193);
        // The same centers stay sharp under magnification.
        check(32, 92, 0);
        check(46, 92, 255);
        let bed = frame.as_chunks::<4>().0[176 * FRAME + 176];
        let expected = if format.has_srgb_suffix() {
            [137, 0, 225, 255]
        } else {
            [64, 0, 191, 255]
        };
        for (value, channel) in bed.into_iter().zip(expected) {
            assert!(value.abs_diff(channel) <= 2, "{format:?} bed {bed:?}");
        }
    }
    Ok(())
}
