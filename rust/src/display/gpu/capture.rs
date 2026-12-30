//! Offscreen targets for both the window capture and the board exporter.
//! Submit the draw while the live renderer has the right meshes and light.
//! Everything after that can run independently of future window frames.
use super::{Canvas, Capture, Renderer, Result, TextureFormat, check_error};
use std::{
    sync::{OnceLock, mpsc},
    time::Duration,
};

const MAX_PIXELS: u64 = 16_777_216;

struct FrameLayout {
    row_bytes: u32,
    pitch: u32,
    buffer_bytes: u64,
    bgra: bool,
}

impl FrameLayout {
    fn new(width: u32, height: u32, format: TextureFormat, limits: &wgpu::Limits) -> Result<Self> {
        let bgra = match format {
            TextureFormat::Bgra8Unorm | TextureFormat::Bgra8UnormSrgb => true,
            TextureFormat::Rgba8Unorm | TextureFormat::Rgba8UnormSrgb => false,
            _ => return Err(format!("unsupported screenshot format {format:?}").into()),
        };
        if width == 0 || height == 0 {
            return Err("cannot capture an empty window".into());
        }
        if u64::from(width) * u64::from(height) > MAX_PIXELS {
            return Err("screenshot exceeds 16,777,216 pixels".into());
        }
        if width.max(height) > limits.max_texture_dimension_2d {
            return Err("screenshot exceeds GPU texture limit".into());
        }
        // The pixel cap also bounds the row size before alignment.
        let row_bytes = width * 4;
        let pitch = row_bytes.next_multiple_of(wgpu::COPY_BYTES_PER_ROW_ALIGNMENT);
        let buffer_bytes = u64::from(pitch) * u64::from(height);
        if buffer_bytes > limits.max_buffer_size {
            return Err("screenshot exceeds GPU readback limit".into());
        }
        Ok(Self {
            row_bytes,
            pitch,
            buffer_bytes,
            bgra,
        })
    }

    fn rgba(&self, bytes: &[u8]) -> Vec<u8> {
        let rows = bytes.chunks_exact(self.pitch as usize);
        let mut pixels = Vec::with_capacity(rows.len() * self.row_bytes as usize);
        for row in rows {
            pixels.extend_from_slice(&row[..self.row_bytes as usize]);
        }
        // The renderer already handles the sRGB transfer on output. Only
        // the channel order differs between the supported attachment types.
        if self.bgra {
            for pixel in pixels.as_chunks_mut::<4>().0 {
                pixel.swap(0, 2);
            }
        }
        pixels
    }
}

// A screenshot is optional. Scope its additional allocations so failure
// does not poison the live renderer. Device loss still reaches check_error.
fn allocate<T>(device: &wgpu::Device, create: impl FnOnce() -> T) -> Result<T> {
    let scope = device.push_error_scope(wgpu::ErrorFilter::OutOfMemory);
    let resource = create();
    if let Some(error) = pollster::block_on(scope.pop()) {
        return Err(error.into());
    }
    Ok(resource)
}

impl Renderer {
    pub(super) fn capture_target(
        &self,
        width: u32,
        height: u32,
        format: TextureFormat,
    ) -> Result<wgpu::Texture> {
        self.check()?;
        FrameLayout::new(width, height, format, &self.device.limits())?;
        let target = allocate(&self.device, || {
            self.device.create_texture(&wgpu::TextureDescriptor {
                label: Some("offscreen frame"),
                size: wgpu::Extent3d {
                    width,
                    height,
                    depth_or_array_layers: 1,
                },
                mip_level_count: 1,
                sample_count: 1,
                dimension: wgpu::TextureDimension::D2,
                texture_binding_view_dimension: None,
                format,
                usage: wgpu::TextureUsages::RENDER_ATTACHMENT | wgpu::TextureUsages::COPY_SRC,
                view_formats: &[],
            })
        })?;
        self.check()?;
        Ok(target)
    }

    pub(super) fn capture(&mut self, canvas: &Canvas, target: wgpu::Texture) -> Result<Capture> {
        self.draw(&target, &canvas.vertices, Some(&canvas.placements))?;
        Ok(Capture {
            target,
            device: self.device.clone(),
            queue: self.queue.clone(),
            error: self.error.clone(),
        })
    }
}

impl Capture {
    pub(in crate::display) fn png(self) -> Result<Vec<u8>> {
        let (width, height) = (self.target.width(), self.target.height());
        let pixels = readback(&self.device, &self.queue, &self.error, &self.target)?;
        drop(self);
        let mut output = Vec::new();
        let mut encoder = png::Encoder::new(&mut output, width, height);
        encoder.set_color(png::ColorType::Rgba);
        encoder.set_depth(png::BitDepth::Eight);
        let mut writer = encoder.write_header()?;
        writer.write_image_data(&pixels)?;
        writer.finish()?;
        Ok(output)
    }
}

pub(super) fn readback(
    device: &wgpu::Device,
    queue: &wgpu::Queue,
    error: &OnceLock<String>,
    target: &wgpu::Texture,
) -> Result<Vec<u8>> {
    check_error(error)?;
    let layout = FrameLayout::new(
        target.width(),
        target.height(),
        target.format(),
        &device.limits(),
    )?;
    let readback = allocate(device, || {
        device.create_buffer(&wgpu::BufferDescriptor {
            label: Some("frame readback"),
            size: layout.buffer_bytes,
            usage: wgpu::BufferUsages::COPY_DST | wgpu::BufferUsages::MAP_READ,
            mapped_at_creation: false,
        })
    })?;
    check_error(error)?;
    let mut encoder = device.create_command_encoder(&Default::default());
    encoder.copy_texture_to_buffer(
        target.as_image_copy(),
        wgpu::TexelCopyBufferInfo {
            buffer: &readback,
            layout: wgpu::TexelCopyBufferLayout {
                bytes_per_row: Some(layout.pitch),
                ..Default::default()
            },
        },
        target.size(),
    );
    let submission_index = queue.submit([encoder.finish()]);
    check_error(error)?;
    let submission = submission_index.ok_or("GPU rejected readback submission")?;
    let (tx, rx) = mpsc::channel();
    readback.map_async(wgpu::MapMode::Read, .., move |result| {
        let _ = tx.send(result);
    });
    device.poll(wgpu::PollType::Wait {
        submission_index: Some(submission),
        timeout: Some(Duration::from_secs(10)),
    })?;
    check_error(error)?;
    rx.recv_timeout(Duration::from_secs(1))??;

    let pixels = {
        let frame = readback.get_mapped_range(..)?;
        layout.rgba(&frame)
    };
    readback.unmap();
    Ok(pixels)
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::io::Cursor;

    #[test]
    fn screenshot_limits_include_padded_rows_before_texture_creation() {
        let mut limits = wgpu::Limits {
            max_texture_dimension_2d: 8192,
            max_buffer_size: MAX_PIXELS * 4,
            ..Default::default()
        };
        let format = TextureFormat::Rgba8Unorm;
        assert!(FrameLayout::new(4096, 4096, format, &limits).is_ok());
        for (width, height) in [
            (0, 4),
            (4, 0),
            (8193, 1),
            (1, 8193),
            (4096, 4097),
            (u32::MAX, u32::MAX),
        ] {
            assert!(FrameLayout::new(width, height, format, &limits).is_err());
        }
        assert!(FrameLayout::new(3, 2, TextureFormat::Rgba16Float, &limits).is_err());
        limits.max_buffer_size = 511;
        assert!(FrameLayout::new(3, 2, format, &limits).is_err());
    }

    #[test]
    fn readback_removes_padding_and_preserves_alpha_and_transfer_function() -> Result<()> {
        let mut bytes = vec![0xad; 512];
        bytes[..4].copy_from_slice(&[13, 24, 35, 46]);
        bytes[256..260].copy_from_slice(&[200, 100, 50, 25]);
        for (format, expected) in [
            (
                TextureFormat::Rgba8Unorm,
                [13, 24, 35, 46, 200, 100, 50, 25],
            ),
            (
                TextureFormat::Rgba8UnormSrgb,
                [13, 24, 35, 46, 200, 100, 50, 25],
            ),
            (
                TextureFormat::Bgra8Unorm,
                [35, 24, 13, 46, 50, 100, 200, 25],
            ),
            (
                TextureFormat::Bgra8UnormSrgb,
                [35, 24, 13, 46, 50, 100, 200, 25],
            ),
        ] {
            let layout = FrameLayout::new(1, 2, format, &wgpu::Limits::default())?;
            assert_eq!(layout.rgba(&bytes), expected);
        }
        Ok(())
    }

    #[test]
    #[ignore = "requires a working GPU adapter or software Vulkan"]
    fn offscreen_triangle_capture_bgra_odd_width() -> Result<()> {
        let instance = wgpu::Instance::default();
        for format in [TextureFormat::Bgra8Unorm, TextureFormat::Bgra8UnormSrgb] {
            let adapter = pollster::block_on(instance.request_adapter(&Default::default()))?;
            let mut renderer = Renderer::new(&adapter, format, None, None)?;
            // 65 pixels cross the 256-byte alignment boundary by one pixel.
            let target = renderer.capture_target(65, 6, format)?;
            let mut c = Canvas::new(1200, 740);
            c.rect(0., 0., c.w, c.h * 0.5, 0xed4221);
            c.rect(0., c.h * 0.5, c.w, c.h * 0.5, 0x1164d5);
            let first = renderer.capture(&c, target)?;

            // Reuse the live vertex buffer before the worker reads the first
            // texture. Later draws must not contaminate an earlier capture.
            c.vertices.clear();
            c.rect(0., 0., c.w, c.h, 0x22ff22);
            let next = renderer.capture_target(65, 6, format)?;
            renderer.draw(&next, &c.vertices, None)?;
            drop(renderer);
            let bytes = std::thread::spawn(move || first.png().map_err(|e| e.to_string()))
                .join()
                .map_err(|_| "capture worker failed")??;
            let mut reader = png::Decoder::new(Cursor::new(bytes)).read_info()?;
            let mut rgba = vec![0; 65 * 6 * 4];
            let frame = reader.next_frame(&mut rgba)?;
            assert_eq!((frame.width, frame.height), (65, 6));
            assert_eq!(frame.color_type, png::ColorType::Rgba);
            for (y, row) in rgba.as_chunks::<{ 65 * 4 }>().0.iter().enumerate() {
                let expected = if y < 3 {
                    [237, 66, 33, 255]
                } else {
                    [17, 100, 213, 255]
                };
                for pixel in row.as_chunks::<4>().0 {
                    assert!(
                        pixel
                            .iter()
                            .zip(expected)
                            .all(|(actual, want)| actual.abs_diff(want) <= 1),
                        "{format:?} row {y}: {pixel:?}"
                    );
                }
            }
        }
        Ok(())
    }
}
