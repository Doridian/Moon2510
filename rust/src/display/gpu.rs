//! Draw the display's triangles in submission order. The simulation never
//! reads GPU state or depends on whether the window can present a frame.

mod model;

use super::{Canvas, Vertex, models, terrain};
use pollster::block_on;
use std::sync::{Arc, OnceLock};
use wgpu::{CurrentSurfaceTexture as Frame, TextureFormat};
use winit::{dpi::PhysicalSize, window::Window};

type Result<T> = std::result::Result<T, Box<dyn std::error::Error>>;
const STRIDE: u64 = 8 * 4;
const SHADER: &str = r#"
@group(0) @binding(0) var atlas: texture_2d<f32>;
@group(0) @binding(1) var filtering: sampler;

struct Varyings {
    @builtin(position) position: vec4f,
    @location(0) color: vec4f,
    @location(1) uv: vec3f,
}

@vertex fn vertex(@location(0) pos: vec2f, @location(1) color: vec4f,
                  @location(2) uv: vec2f) -> Varyings {
    return Varyings(vec4f(pos, 0.0, 1.0), color, vec3f(uv, uv.x));
}

@vertex fn model_vertex(@location(0) pos: vec3f, @location(1) light: vec3f,
                       @location(2) uv: vec2f, @location(3) rect: vec4f) -> Varyings {
    // Model UVs can wrap through negative coordinates.
    let point = rect.xy + pos.xy * rect.zw;
    return Varyings(vec4f(point, pos.z, 1.0), vec4f(light, 1.0), vec3f(uv, 1.0));
}

fn paint(v: Varyings) -> vec4f {
    if v.uv.z < 0.0 {
        return v.color;
    }
    let texel = textureSampleLevel(atlas, filtering, v.uv.xy, 0.0);
    return vec4f(v.color.rgb * texel.rgb, 1.0);
}

@fragment fn encoded(v: Varyings) -> @location(0) vec4f {
    return paint(v);
}

// sRGB attachments apply the transfer function on store. Decode first so
// the display's authored sRGB values reach the screen exactly once.
@fragment fn linear_color(v: Varyings) -> @location(0) vec4f {
    let color = paint(v);
    let c = color.rgb;
    let high = pow((c + 0.055) / 1.055, vec3f(2.4));
    return vec4f(select(high, c / 12.92, c <= vec3f(0.04045)), color.a);
}
"#;

pub(super) struct Gpu {
    window: Arc<Window>,
    surface: Option<wgpu::Surface<'static>>,
    config: wgpu::SurfaceConfiguration,
    renderer: Renderer,
    terrain: Option<Arc<terrain::Terrain>>,
    model: Option<Arc<models::Models>>,
}

impl Gpu {
    pub(super) fn new(
        window: Arc<Window>,
        terrain: Option<Arc<terrain::Terrain>>,
        model: Option<Arc<models::Models>>,
    ) -> Result<Self> {
        let instance = wgpu::Instance::default();
        let surface = instance.create_surface(window.clone())?;
        let adapter = block_on(instance.request_adapter(&wgpu::RequestAdapterOptions {
            compatible_surface: Some(&surface),
            ..Default::default()
        }))?;
        let mut config = surface
            .get_default_config(&adapter, 1, 1)
            .ok_or("no compatible window surface format")?;
        if let Some(format) = surface
            .get_capabilities(&adapter)
            .formats
            .into_iter()
            .find(|f| matches!(f, TextureFormat::Bgra8Unorm | TextureFormat::Rgba8Unorm))
        {
            config.format = format;
        }
        let renderer = Renderer::new(
            &adapter,
            config.format,
            terrain.as_ref().map(|t| t.pixels.as_slice()),
            model.as_ref().map(|m| m.meshes.as_slice()),
        )?;
        let size = window.inner_size();
        let mut gpu = Self {
            window,
            surface: Some(surface),
            config,
            renderer,
            terrain,
            model,
        };
        gpu.resize(size);
        gpu.renderer.check()?;
        Ok(gpu)
    }

    pub(super) fn resize(&mut self, size: PhysicalSize<u32>) {
        let max = self.renderer.device.limits().max_texture_dimension_2d;
        self.config.width = size.width.min(max);
        self.config.height = size.height.min(max);
        if size.width > 0
            && size.height > 0
            && let Some(surface) = &self.surface
        {
            surface.configure(&self.renderer.device, &self.config);
        }
    }

    pub(super) fn draw(&mut self, canvas: &Canvas) -> Result<()> {
        self.renderer.check()?;
        if self.config.width == 0 || self.config.height == 0 {
            return Ok(());
        }
        let surface = self.surface.as_ref().ok_or("missing GPU surface")?;
        let (frame, suboptimal) = match surface.get_current_texture() {
            Frame::Success(frame) => (frame, false),
            Frame::Suboptimal(frame) => (frame, true),
            Frame::Timeout | Frame::Occluded => return Ok(()),
            Frame::Outdated => {
                self.resize(self.window.inner_size());
                self.window.request_redraw();
                return self.renderer.check();
            }
            Frame::Lost => {
                // Release the old swapchain before attaching to this window again.
                self.surface.take();
                *self = Self::new(
                    self.window.clone(),
                    self.terrain.clone(),
                    self.model.clone(),
                )?;
                self.window.request_redraw();
                return Ok(());
            }
            Frame::Validation => return Err("invalid GPU surface configuration".into()),
        };
        self.renderer
            .draw(&frame.texture, &canvas.vertices, Some(&canvas.placements))?;
        self.window.pre_present_notify();
        self.renderer.queue.present(frame);
        if suboptimal {
            self.resize(self.window.inner_size());
        }
        self.renderer.check()
    }
}

struct Renderer {
    device: wgpu::Device,
    queue: wgpu::Queue,
    pipeline: wgpu::RenderPipeline,
    atlas: wgpu::BindGroup,
    model: Option<model::Pass>,
    clear: wgpu::Color,
    vertices: wgpu::Buffer,
    packed: Vec<u8>,
    error: Arc<OnceLock<String>>,
}

impl Renderer {
    fn new(
        adapter: &wgpu::Adapter,
        format: TextureFormat,
        pixels: Option<&[u8]>,
        model: Option<&[models::Model]>,
    ) -> Result<Self> {
        let (device, queue) = block_on(adapter.request_device(&wgpu::DeviceDescriptor {
            required_limits: wgpu::Limits::downlevel_defaults().using_resolution(adapter.limits()),
            ..Default::default()
        }))?;
        // Return a diagnostic to the event loop instead of panicking in a
        // driver callback. Preserve the first error if later calls also fail.
        let error = Arc::new(OnceLock::new());
        let uncaptured = error.clone();
        device.on_uncaptured_error(Arc::new(move |e| {
            let _ = uncaptured.set(format!("GPU error: {e}"));
        }));
        let lost = error.clone();
        device.set_device_lost_callback(move |reason, message| {
            let _ = lost.set(format!("GPU device lost ({reason:?}): {message}"));
        });
        let shader = device.create_shader_module(wgpu::ShaderModuleDescriptor {
            label: Some("map and overlay"),
            source: wgpu::ShaderSource::Wgsl(SHADER.into()),
        });
        let srgb = format.has_srgb_suffix();
        let pipeline = device.create_render_pipeline(&wgpu::RenderPipelineDescriptor {
            label: Some("colored triangles"),
            layout: None,
            vertex: wgpu::VertexState {
                module: &shader,
                entry_point: Some("vertex"),
                compilation_options: Default::default(),
                buffers: &[Some(wgpu::VertexBufferLayout {
                    array_stride: STRIDE,
                    step_mode: wgpu::VertexStepMode::Vertex,
                    attributes: &wgpu::vertex_attr_array![0 => Float32x2, 1 => Float32x4, 2 => Float32x2],
                })],
            },
            fragment: Some(wgpu::FragmentState {
                module: &shader,
                entry_point: Some(if srgb { "linear_color" } else { "encoded" }),
                compilation_options: Default::default(),
                targets: &[Some(wgpu::ColorTargetState {
                    format,
                    blend: Some(wgpu::BlendState::ALPHA_BLENDING),
                    write_mask: wgpu::ColorWrites::ALL,
                })],
            }),
            primitive: Default::default(),
            depth_stencil: None,
            multisample: Default::default(),
            multiview_mask: None,
            cache: None,
        });
        let [r, g, b] = [0.045_f64, 0.078, 0.14].map(|c| {
            if srgb {
                ((c + 0.055) / 1.055).powf(2.4)
            } else {
                c
            }
        });
        let vertices = Self::buffer(&device, 4096);
        // A white texel keeps the same shader layout with synthetic maps.
        let (size, pixels) = match pixels {
            Some(data) => ([terrain::WIDTH as u32, terrain::HEIGHT as u32], data),
            None => ([1, 1], &[255; 4][..]),
        };
        let atlas = Self::upload(&device, &queue, &pipeline, size, pixels);
        let model = model
            .map(|m| model::Pass::new(&device, &queue, format, &shader, m))
            .transpose()?;
        let renderer = Self {
            device,
            queue,
            pipeline,
            atlas,
            model,
            vertices,
            packed: Vec::new(),
            clear: wgpu::Color { r, g, b, a: 1.0 },
            error,
        };
        renderer.check()?;
        Ok(renderer)
    }

    fn upload(
        device: &wgpu::Device,
        queue: &wgpu::Queue,
        pipeline: &wgpu::RenderPipeline,
        [width, height]: [u32; 2],
        pixels: &[u8],
    ) -> wgpu::BindGroup {
        let size = wgpu::Extent3d {
            width,
            height,
            depth_or_array_layers: 1,
        };
        let texture = device.create_texture(&wgpu::TextureDescriptor {
            label: Some("local texture"),
            size,
            mip_level_count: 1,
            sample_count: 1,
            dimension: wgpu::TextureDimension::D2,
            texture_binding_view_dimension: None,
            format: TextureFormat::Rgba8Unorm,
            usage: wgpu::TextureUsages::COPY_DST | wgpu::TextureUsages::TEXTURE_BINDING,
            view_formats: &[],
        });
        queue.write_texture(
            texture.as_image_copy(),
            pixels,
            wgpu::TexelCopyBufferLayout {
                bytes_per_row: Some(width * 4),
                ..Default::default()
            },
            size,
        );
        let sampler = device.create_sampler(&wgpu::SamplerDescriptor {
            address_mode_u: wgpu::AddressMode::Repeat,
            address_mode_v: wgpu::AddressMode::Repeat,
            mag_filter: wgpu::FilterMode::Linear,
            min_filter: wgpu::FilterMode::Linear,
            ..Default::default()
        });
        device.create_bind_group(&wgpu::BindGroupDescriptor {
            label: Some("texture"),
            layout: &pipeline.get_bind_group_layout(0),
            entries: &[
                wgpu::BindGroupEntry {
                    binding: 0,
                    resource: wgpu::BindingResource::TextureView(
                        &texture.create_view(&Default::default()),
                    ),
                },
                wgpu::BindGroupEntry {
                    binding: 1,
                    resource: wgpu::BindingResource::Sampler(&sampler),
                },
            ],
        })
    }

    fn check(&self) -> Result<()> {
        if let Some(message) = self.error.get() {
            return Err(message.clone().into());
        }
        Ok(())
    }

    fn buffer(device: &wgpu::Device, size: u64) -> wgpu::Buffer {
        device.create_buffer(&wgpu::BufferDescriptor {
            label: Some("vertices"),
            size,
            usage: wgpu::BufferUsages::VERTEX | wgpu::BufferUsages::COPY_DST,
            mapped_at_creation: false,
        })
    }

    fn draw(
        &mut self,
        target: &wgpu::Texture,
        vertices: &[Vertex],
        placement: Option<&models::Placements>,
    ) -> Result<()> {
        let count = u32::try_from(vertices.len())?;
        let bytes = u64::from(count) * STRIDE;
        if bytes > self.vertices.size() {
            let limit = self.device.limits().max_buffer_size;
            if bytes > limit {
                return Err("frame exceeds GPU vertex buffer limit".into());
            }
            self.vertices = Self::buffer(&self.device, bytes.next_power_of_two().min(limit));
            self.check()?;
        }
        self.packed.clear();
        self.packed.reserve(bytes as usize);
        for v in vertices {
            self.packed
                .extend_from_slice(v.pos.map(f32::to_ne_bytes).as_flattened());
            self.packed
                .extend_from_slice(v.color.map(f32::to_ne_bytes).as_flattened());
            self.packed
                .extend_from_slice(v.uv.map(f32::to_ne_bytes).as_flattened());
        }
        if count > 0 {
            self.queue.write_buffer(&self.vertices, 0, &self.packed);
        }
        let view = target.create_view(&Default::default());
        let mut encoder = self.device.create_command_encoder(&Default::default());
        let layer = |encoder: &mut wgpu::CommandEncoder, range, load| {
            let mut pass = encoder.begin_render_pass(&wgpu::RenderPassDescriptor {
                color_attachments: &[Some(wgpu::RenderPassColorAttachment {
                    view: &view,
                    depth_slice: None,
                    resolve_target: None,
                    ops: wgpu::Operations {
                        load,
                        store: wgpu::StoreOp::Store,
                    },
                })],
                ..Default::default()
            });
            pass.set_pipeline(&self.pipeline);
            pass.set_bind_group(0, &self.atlas, &[]);
            pass.set_vertex_buffer(0, self.vertices.slice(..));
            pass.draw(range, 0..1);
        };
        if let Some(p) = placement.filter(|p| !p.instances.is_empty()) {
            let split = u32::try_from(p.split)?;
            let model = self.model.as_mut().ok_or("missing unit geometry")?;
            layer(&mut encoder, 0..split, wgpu::LoadOp::Clear(self.clear));
            model.draw(
                &self.device,
                &self.queue,
                &mut encoder,
                &view,
                target.size(),
                p,
            )?;
            layer(&mut encoder, split..count, wgpu::LoadOp::Load);
        } else {
            layer(&mut encoder, 0..count, wgpu::LoadOp::Clear(self.clear));
        }
        let submission = self.queue.submit([encoder.finish()]);
        self.check()?;
        submission.ok_or("GPU rejected draw submission")?;
        Ok(())
    }
}

#[cfg(test)]
fn read_frame(renderer: &Renderer, target: &wgpu::Texture) -> Result<Vec<u8>> {
    use std::{sync::mpsc, time::Duration};
    let device = &renderer.device;
    let width = target.width() * 4;
    let pitch = width.next_multiple_of(wgpu::COPY_BYTES_PER_ROW_ALIGNMENT);
    let readback = device.create_buffer(&wgpu::BufferDescriptor {
        label: Some("frame readback"),
        size: u64::from(pitch) * u64::from(target.height()),
        usage: wgpu::BufferUsages::COPY_DST | wgpu::BufferUsages::MAP_READ,
        mapped_at_creation: false,
    });
    let mut encoder = device.create_command_encoder(&Default::default());
    encoder.copy_texture_to_buffer(
        target.as_image_copy(),
        wgpu::TexelCopyBufferInfo {
            buffer: &readback,
            layout: wgpu::TexelCopyBufferLayout {
                bytes_per_row: Some(pitch),
                ..Default::default()
            },
        },
        target.size(),
    );
    let submission_index = renderer.queue.submit([encoder.finish()]);
    let (tx, rx) = mpsc::channel();
    readback.map_async(wgpu::MapMode::Read, .., move |result| {
        let _ = tx.send(result);
    });
    device.poll(wgpu::PollType::Wait {
        submission_index,
        timeout: Some(Duration::from_secs(10)),
    })?;
    renderer.check()?;
    rx.recv_timeout(Duration::from_secs(1))??;

    let frame = readback.get_mapped_range(..)?;
    let pixels = frame
        .chunks(pitch as usize)
        .flat_map(|row| row[..width as usize].iter().copied())
        .collect();
    drop(frame);
    readback.unmap();
    Ok(pixels)
}

#[test]
#[ignore = "requires a working GPU adapter or software Vulkan"]
fn offscreen_triangle() -> Result<()> {
    // A nearer red triangle submitted before a farther green one.
    let mut faces = Vec::new();
    for [depth, r, g] in [[0.2, 1., 0.], [0.7, 0., 1.]] {
        for [x, y] in [[-1., -1.], [1., -1.], [0., 1.]] {
            faces.push([x, y, depth, r, g, 0., -0.5, 0.5]);
        }
    }
    let model = models::Model {
        vertices: faces,
        batches: vec![(
            0..6,
            models::Picture {
                size: [1, 1],
                pixels: vec![255; 4],
            },
        )],
    };
    let instance = wgpu::Instance::default();
    for (format, textured) in [
        (TextureFormat::Rgba8Unorm, false),
        (TextureFormat::Rgba8UnormSrgb, false),
        (TextureFormat::Rgba8Unorm, true),
        (TextureFormat::Rgba8UnormSrgb, true),
    ] {
        let adapter = block_on(instance.request_adapter(&Default::default()))?;
        let pixels = textured.then(|| {
            let mut bytes = vec![0; terrain::WIDTH * terrain::HEIGHT * 4];
            bytes[..4].copy_from_slice(&[64, 128, 191, 255]);
            bytes
        });
        let mut renderer = Renderer::new(
            &adapter,
            format,
            pixels.as_deref(),
            Some(std::slice::from_ref(&model)),
        )?;
        let device = renderer.device.clone();
        let target = device.create_texture(&wgpu::TextureDescriptor {
            label: Some("offscreen"),
            size: wgpu::Extent3d {
                width: 16,
                height: 16,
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
        // A transparent second triangle must leave the first one's color intact.
        let mut vertices = Vec::new();
        let base = if textured {
            (
                [1.; 4],
                [0.5 / terrain::WIDTH as f32, 0.5 / terrain::HEIGHT as f32],
            )
        } else {
            ([0.25, 0.5, 0.75, 1.0], [-1.; 2])
        };
        for (color, uv) in [base, ([1.0, 0.0, 0.0, 0.0], [-1.; 2])] {
            for pos in [[-1.0, -1.0], [1.0, -1.0], [0.0, 1.0]] {
                vertices.push(Vertex { pos, color, uv });
            }
        }
        renderer.draw(&target, &vertices, None)?;
        let frame = read_frame(&renderer, &target)?;
        let at = (8 * 16 + 8) * 4;
        let pixel = &frame[at..at + 4];
        for (value, expected) in pixel.iter().zip([64, 128, 191, 255]) {
            assert!(
                value.abs_diff(expected) <= 1,
                "{format:?} center pixel was {:?}",
                pixel
            );
        }
        let draws = models::Placements {
            split: 3,
            instances: [(0, vec![[0., 0., 1., 1.]])].into(),
        };
        let placement = Some(&draws);
        renderer.draw(&target, &vertices, placement)?;
        let frame = read_frame(&renderer, &target)?;
        assert_eq!(&frame[at..at + 4], [255, 0, 0, 255]);
        // A tactical symbol at the same pixel must cover the model.
        for v in &mut vertices[3..] {
            v.color = [0., 0., 1., 1.];
        }
        renderer.draw(&target, &vertices, placement)?;
        let frame = read_frame(&renderer, &target)?;
        assert_eq!(&frame[at..at + 4], [0, 0, 255, 255]);
    }
    Ok(())
}

#[cfg(test)]
fn installed_target(app: &super::App) -> Result<(Renderer, wgpu::Texture)> {
    let instance = wgpu::Instance::default();
    let adapter = block_on(instance.request_adapter(&Default::default()))?;
    let format = TextureFormat::Rgba8Unorm;
    let renderer = Renderer::new(
        &adapter,
        format,
        app.terrain.as_ref().map(|t| t.pixels.as_slice()),
        app.model.as_ref().map(|m| m.meshes.as_slice()),
    )?;
    let target = renderer.device.create_texture(&wgpu::TextureDescriptor {
        label: Some("installed tactical frame"),
        size: wgpu::Extent3d {
            width: 1280,
            height: 768,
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
    Ok((renderer, target))
}

#[test]
#[ignore = "requires a GPU adapter and MOON_WD"]
fn installed_command_offscreen() -> Result<()> {
    let mut app = super::tests::installed_defense()?;
    let (mut renderer, target) = installed_target(&app)?;
    let mut last = 0;
    for zoom in [1., 3.] {
        app.camera.zoom = zoom;
        let mut canvas = Canvas::new(target.width(), target.height());
        app.frame(&mut canvas, app.state.as_ref().unwrap());
        let placement = &canvas.placements;
        let unit = app
            .state
            .as_ref()
            .unwrap()
            .game
            .world()
            .unit(app.single().unwrap())
            .unwrap();
        let index = app.model.as_ref().unwrap().index(unit).unwrap();
        renderer.draw(&target, &canvas.vertices, None)?;
        let base = read_frame(&renderer, &target)?;
        renderer.draw(&target, &canvas.vertices, Some(placement))?;
        let frame = read_frame(&renderer, &target)?;
        let mut changed = 0;
        let mut shield = 0;
        let [cx, cy, w, h] = placement.instances[&index][0];
        for (i, (before, after)) in base
            .as_chunks::<4>()
            .0
            .iter()
            .zip(frame.as_chunks::<4>().0)
            .enumerate()
        {
            let x = 2. * ((i % 1280) as f32 + 0.5) / 1280. - 1.;
            let y = 1. - 2. * ((i / 1280) as f32 + 0.5) / 768.;
            let tile = (x - cx).abs() <= w * 0.5 && (y - cy).abs() <= h.abs() * 0.5;
            if before != after {
                assert!(
                    placement
                        .instances
                        .values()
                        .flatten()
                        .any(|[cx, cy, w, h]| (x - cx).abs() <= w * 0.5
                            && (y - cy).abs() <= h.abs() * 0.5),
                    "geometry spilled outside its tile"
                );
                changed += usize::from(tile);
            }
            if tile && *after == [85, 187, 255, 255] {
                shield += 1;
            }
        }
        // Textured geometry must cover real pixels and scale with camera zoom.
        assert!(changed > 30 && changed > last * 5 && shield > 0);
        last = changed;
    }
    Ok(())
}

#[test]
#[ignore = "requires a GPU adapter and MOON_WD"]
fn installed_conquest_offscreen() -> Result<()> {
    use moon2510::world::Player;
    let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
    let data = crate::Archive::open(&wd)?;
    let (mission, land) = data.mission("!ds_ucsmission3")?;
    let mut state = super::tests::client().state.unwrap();
    state.game = crate::Session::ucs_conquest(land, &mission, &data.parameters()?, &data, 12)?;
    state.player = Player(1);
    let mut app = super::App::new(state);
    let state = app.state.as_ref().unwrap();
    let w = state.game.world();
    app.model = Some(Arc::new(models::Models::load(
        &data,
        &state.game,
        &mission,
    )?));
    app.terrain = Some(Arc::new(terrain::Terrain::load(&data, w.land())?));
    let (mut renderer, target) = installed_target(&app)?;
    let mut batched = false;
    for unit in [
        w.units().find(|u| u.player() == state.player).unwrap(),
        w.units()
            .find(|u| u.is_outpost() && !u.is_dormant())
            .unwrap(),
        w.units().find(|u| u.is_dormant()).unwrap(),
    ] {
        app.camera.focus = [unit.pos().x as f32 + 0.5, unit.pos().y as f32 + 0.5];
        let mut c = Canvas::new(target.width(), target.height());
        let view = app.camera.view(&c, w);
        app.frame(&mut c, state);
        let drawn: usize = c.placements.instances.values().map(Vec::len).sum();
        assert!(drawn < w.units().count());
        assert_eq!(
            drawn,
            w.units()
                .filter(|u| view.on_board(&c, view.center(u.pos())))
                .count()
        );
        batched |= drawn > c.placements.instances.len();
        renderer.draw(&target, &c.vertices, None)?;
        let base = read_frame(&renderer, &target)?;
        renderer.draw(&target, &c.vertices, Some(&c.placements))?;
        let frame = read_frame(&renderer, &target)?;
        let [x, y] = view.center(unit.pos()).map(|v| v * c.scale);
        let radius =
            c.placements.instances.values().next().unwrap()[0][2] * target.width() as f32 * 0.25;
        let changed = base
            .as_chunks::<4>()
            .0
            .iter()
            .zip(frame.as_chunks::<4>().0)
            .enumerate()
            .filter(|(i, (before, after))| {
                let dx = (*i % 1280) as f32 + 0.5 - x;
                let dy = (*i / 1280) as f32 + 0.5 - y;
                dx.abs().max(dy.abs()) <= radius && before != after
            })
            .count();
        assert!(changed > 30, "no artwork for {:?}", unit.id());
    }
    assert!(batched);
    Ok(())
}
