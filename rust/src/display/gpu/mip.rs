//! Independent model textures repeat at their borders. The terrain atlas
//! must keep its single level so adjacent tiles cannot bleed together.
use wgpu::{Extent3d, Queue, Texture};

fn half([w, h]: [u32; 2]) -> [u32; 2] {
    [w, h].map(|n| (n / 2).max(1))
}

// Average the same display-encoded channels as the base-level sampler.
// Each parent owns a disjoint box. Include the final row and column of
// odd sizes and keep filtering once either dimension reaches one.
fn reduce(pixels: &[u8], [width, height]: [u32; 2]) -> Vec<u8> {
    let [w, h] = half([width, height]);
    let mut out = Vec::with_capacity((w * h * 4) as usize);
    for row in 0..h {
        let y0 = row * height / h;
        let y1 = (row + 1) * height / h;
        for col in 0..w {
            let x0 = col * width / w;
            let x1 = (col + 1) * width / w;
            let count = ((x1 - x0) * (y1 - y0)) as u16;
            let mut sum = [0u16; 4];
            for y in y0..y1 {
                for x in x0..x1 {
                    let start = ((y * width + x) * 4) as usize;
                    for i in 0..4 {
                        sum[i] += u16::from(pixels[start + i]);
                    }
                }
            }
            out.extend(sum.map(|n| ((n + count / 2) / count) as u8));
        }
    }
    out
}

pub(super) fn upload(queue: &Queue, texture: &Texture, base: &[u8]) {
    let mut size = [texture.width(), texture.height()];
    let mut pixels = std::borrow::Cow::Borrowed(base);
    for mip_level in 0..texture.mip_level_count() {
        if mip_level > 0 {
            pixels = std::borrow::Cow::Owned(reduce(&pixels, size));
            size = half(size);
        }
        let [width, height] = size;
        queue.write_texture(
            wgpu::TexelCopyTextureInfo {
                mip_level,
                ..texture.as_image_copy()
            },
            &pixels,
            wgpu::TexelCopyBufferLayout {
                bytes_per_row: Some(width * 4),
                ..Default::default()
            },
            Extent3d {
                width,
                height,
                depth_or_array_layers: 1,
            },
        );
    }
}

#[test]
fn rectangular_levels_include_odd_edges_and_round_each_channel() {
    let mut source = vec![0; 5 * 3 * 4];
    source[56..].copy_from_slice(&[255, 90, 36, 9]);
    let level = reduce(&source, [5, 3]);
    assert_eq!(level, [0, 0, 0, 0, 28, 10, 4, 1]);
    for shape in [[2, 1], [1, 2]] {
        assert_eq!(reduce(&level, shape), [14, 5, 2, 1]);
    }
    assert_eq!(
        reduce(
            &[
                0, 0, 0, 255, 255, 255, 255, 255, 255, 255, 255, 255, 0, 0, 0, 255
            ],
            [2, 2]
        ),
        [128, 128, 128, 255]
    );
}
