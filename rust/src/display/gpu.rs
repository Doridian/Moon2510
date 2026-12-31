//! Draw the display's triangles in submission order. The simulation never
//! reads GPU state or depends on whether the window can present a frame.

#[cfg(test)]
mod atlas_test;
#[cfg(test)]
mod board_test;
mod capture;
#[cfg(test)]
mod damage_test;
#[cfg(test)]
mod factory_test;
#[cfg(test)]
mod flash_test;
#[cfg(test)]
mod heat_test;
#[cfg(test)]
mod interface_test;
#[cfg(test)]
mod lamp_test;
mod mip;
mod model;
mod msaa;
#[cfg(test)]
mod msaa_test;
#[cfg(test)]
mod preview_test;

use super::{Canvas, Vertex, interface::Sheet, models, terrain};
use pollster::block_on;
use std::sync::{Arc, OnceLock};
use wgpu::{CurrentSurfaceTexture as Frame, TextureFormat};
use winit::{dpi::PhysicalSize, window::Window};

type Result<T> = std::result::Result<T, Box<dyn std::error::Error>>;
const STRIDE: u64 = 9 * 4;
const BOARD_VERTICES: wgpu::VertexBufferLayout<'static> = wgpu::VertexBufferLayout {
    array_stride: STRIDE,
    step_mode: wgpu::VertexStepMode::Vertex,
    attributes: &wgpu::vertex_attr_array![
        0 => Float32x2, 1 => Float32x4, 2 => Float32x2, 3 => Float32
    ],
};
const SHADER: &str = r#"
@group(0) @binding(0) var atlas: texture_2d<f32>;
@group(0) @binding(1) var filtering: sampler;
@group(1) @binding(0) var sheet: texture_2d<f32>;
@group(1) @binding(1) var clamped: sampler;

struct Varyings {
    @builtin(position) position: vec4f,
    @location(0) color: vec4f,
    @location(1) uv: vec3f,
    // A partly covered MSAA pixel can have its center outside the
    // triangle. Select the atlas tile from a vertex inside it. Keep
    // center interpolation for stable derivatives and procedural detail.
    @location(2) @interpolate(flat) tile_uv: vec2f,
}

@vertex fn vertex(@location(0) pos: vec2f, @location(1) color: vec4f,
                  @location(2) uv: vec2f, @location(3) depth_ratio: f32) -> Varyings {
    // The CPU already projected these corners. Restore homogeneous W so
    // interpolation follows the ground plane across both triangles. Flat
    // views and UI use W = 1, and the atlas tile stays constant per face.
    let clip = vec4f(pos * depth_ratio, 0.0, depth_ratio);
    return Varyings(clip, color, vec3f(uv, min(uv.x, 0.0)), uv);
}

const NEAR = 0.0625;

@vertex fn surface_vertex(@location(0) pos: vec2f, @location(3) depth_ratio: f32)
        -> @builtin(position) vec4f {
    // Reuse the exact projected corners. Move the depth surface about
    // one percent farther away to let level hulls rest on shallow slopes.
    return vec4f(pos * depth_ratio, depth_ratio - NEAR * 0.99, depth_ratio);
}

@fragment fn surface_depth() -> @location(0) vec4f {
    // The pass shares the color attachment but masks all color writes.
    return vec4f(0.0);
}

// Mesh local +X points forward, +Y right. Headings are (sin, cos)
// clockwise from map north. See facing.rs and models::project.
fn rotate(p: vec2f, heading: vec2f) -> vec2f {
    return vec2f(dot(p, heading), dot(p, vec2f(-heading.y, heading.x)));
}

fn orient(hull: vec3f, gun: vec3f, angles: vec4f) -> vec2f {
    return rotate(hull.xy, angles.xy) + rotate(gun.xy, angles.zw);
}

const PITCH_SIN = 0.70016196;
const PITCH_COS = 0.7139841;

fn project(p: vec2f, z: f32, bounds: vec4f) -> vec3f {
    let projected = vec3f(p.x, PITCH_SIN * p.y - PITCH_COS * z, -PITCH_COS * p.y - PITCH_SIN * z);
    return (projected - bounds.xyz) * bounds.w + vec3f(0.0, 0.09, 0.5);
}

fn model_position(rect: vec4f, local: vec3f, elevation: f32, lens: vec3f) -> vec4f {
    let point = rect.xy + local.xy * rect.zw;
    if lens.y == 0.0 {
        return vec4f(point, local.z, 1.0);
    }
    // local.y = sin(pitch) * south - cos(pitch) * elevation. Recover
    // the depth offset from the ground contact, in fitted mesh units.
    // The projected span in pixels divided by focal length converts it
    // to a fraction of the anchor depth, even for multi-cell buildings.
    let offset = -(PITCH_COS * local.y + elevation) / PITCH_SIN;
    let delta = offset * abs(rect.w) * lens.y;
    // The anchor is already projected. Only the offset changes its divisor
    // about the board center. Use one near plane for every mesh, measured
    // in fractions of the camera's focus distance, with an infinite far plane.
    let depth = (1.0 + delta) * lens.z;
    let xy = (point + vec2f(0.0, lens.x * delta)) * lens.z;
    return vec4f(xy, depth - NEAR, depth);
}

// Rolling door slats retract under the lintel. Both passes use the
// same displacement. The fixed roof still sets the instance bounds.
fn model_height(z: f32, part: f32, opening: f32) -> f32 {
    return select(z, min(z + 0.48 * opening, 0.64), part == -1.0);
}

struct Shadow {
    @builtin(position) position: vec4f,
    @location(0) local: vec3f,
}

@vertex fn shadow_vertex(@location(0) hull: vec3f, @location(3) gun: vec3f,
                         @location(11) rect: vec4f, @location(5) angles: vec4f,
                         @location(6) bounds: vec4f, @location(7) direction: vec3f,
                         @location(10) ground: vec2f, @location(13) bay: vec4f,
                         @location(14) lens: vec3f) -> Shadow {
    // Cast away from the light onto the mesh's lowest plane. At the
    // horizon limit travel to twice the vertex's height above that plane.
    let slope = direction.xy / max(direction.z, 0.5);
    let height = model_height(hull.z, gun.z, bay.x);
    let xy = orient(hull, gun, angles) - slope * (height - ground.x);
    let local = project(xy, ground.x, bounds);
    let clip = model_position(rect, local, 0.0, lens);
    // A ridge can hide a shadow too. Stencil limits coverage to one
    // blend per sample even when several shadow triangles overlap.
    let position = select(vec4f(clip.xy, 0.99999, 1.0), clip, lens.y != 0.0);
    return Shadow(position, vec3f(local.xy, ground.y));
}

@fragment fn shadow_color(v: Shadow) -> @location(0) vec4f {
    // Fade before crossing the unit's tile or a neighbouring fog boundary.
    let edge = max(abs(v.local.x), abs(v.local.y));
    if edge >= 0.5 {
        discard;
    }
    return vec4f(0.0, 0.0, 0.0, v.local.z * (1.0 - smoothstep(0.4, 0.5, edge)));
}

@vertex fn model_vertex(@location(0) hull: vec3f, @location(1) normal: vec3f,
                        @location(2) uv: vec2f, @location(3) gun: vec3f,
                        @location(4) rect: vec4f, @location(5) angles: vec4f,
                        @location(6) bounds: vec4f, @location(7) direction: vec3f,
                        @location(8) ambient: vec3f, @location(9) sunlight: vec3f,
                        @location(10) ground: vec2f, @location(12) stage: vec3f,
                        @location(13) bay: vec4f, @location(14) lens: vec3f) -> Varyings {
    let height = model_height(hull.z, gun.z, bay.x);
    let pos = project(orient(hull, gun, angles), height, bounds);
    let heading = select(angles.xy, angles.zw, gun.z > 0.0);
    let n = vec3f(rotate(normal.xy, heading), normal.z);
    let light = ambient + sunlight * clamp(dot(n, direction), 0.0, 1.0);
    let clip = model_position(rect, pos, (height - ground.x) * bounds.w, lens);
    if gun.z == -2.0 && any(bay.yzw > vec3f(0.0)) {
        // Signal lamps emit the same color by day and night.
        return Varyings(clip, vec4f(bay.yzw, 1.0), vec3f(uv, 0.5), uv);
    }
    // Measure roof height in model coordinates. The cut follows the
    // actual geometry as the camera moves, including sloping faces.
    let below_cut = stage.y - (hull.z - ground.x) / stage.z;
    return Varyings(clip, vec4f(light, below_cut), vec3f(uv, stage.x), uv);
}

// Generated terrain uses map coordinates. Neither the camera position
// nor the simulation RNG participates in surface detail.
fn grain(cell: vec2i) -> f32 {
    let k = bitcast<vec2u>(cell);
    var h = k.x * 0x9e3779b9u + k.y * 0x85ebca6bu;
    h = (h ^ (h >> 16u)) * 0x7feb352du;
    h = (h ^ (h >> 15u)) * 0x846ca68bu;
    return f32(h >> 8u) / 8388608.0 - 1.0;
}

fn octave(p: vec2f, footprint: f32) -> f32 {
    // Fade the finest band before its lattice becomes subpixel.
    if footprint >= 1.0 { return 0.0; }
    let at = vec2i(floor(p));
    let f = fract(p);
    let t = f * f * (3.0 - 2.0 * f);
    let north = mix(grain(at), grain(at + vec2i(1,0)), t.x);
    let south = mix(grain(at + vec2i(0,1)), grain(at + vec2i(1,1)), t.x);
    return mix(north, south, t.y) * (1.0 - smoothstep(0.4, 1.0, footprint));
}

fn ground(base: vec3f, p: vec2f, footprint: f32) -> vec3f {
    let q = vec2f(p.x * 0.8 + p.y * 0.6, p.y * 0.8 - p.x * 0.6);
    let broad = octave(q * 1.65, footprint * 1.65);
    let drift = octave(p * 4.3, footprint * 4.3);
    let seams = octave(q * vec2f(6.0, 13.0) + drift, footprint * 13.0);
    let chips = octave(p * 26.5, footprint * 26.5);
    let grit = octave(q * 57.0, footprint * 57.0);
    let detail = 0.09 * broad + 0.06 * drift + 0.10 * seams + 0.12 * chips + 0.13 * grit;
    return base * (vec3f(1.0 + detail) + vec3f(0.05, 0.01, -0.05) * broad);
}

// Base water has two negative coordinates. Its fourth color channel
// carries the fraction of the 4096-tick cycle. The alpha output is opaque.
// All drift frequencies are whole cycles so frame 4095 flows back into 0.
fn water(base: vec3f, p: vec2f, phase: f32, footprint: f32) -> vec3f {
    let t = phase * 6.28318530718;
    let tide = vec2f(cos(t * 11.0), sin(t * 11.0));
    let swell = octave(p * vec2f(1.8, 4.0) + 1.45 * tide, footprint * 4.0);
    let cross = octave(p * vec2f(4.8, 7.5) - 1.8 * tide.yx, footprint * 7.5);
    let drift = vec2f(sin(t * 23.0), cos(t * 17.0));
    let bend = 0.85 * swell + 0.45 * cross;
    let crests = octave(p * vec2f(5.2, 21.0) + vec2f(cross, bend) + drift, footprint * 21.0);
    let flecks = octave(p * vec2f(11.0, 49.0) + bend - drift.yx, footprint * 49.0);
    let glint = smoothstep(0.36, 0.96, crests + 0.37 * flecks + 0.14 * cross);
    let shade = 1.0 + 0.085 * swell + 0.064 * cross + 0.085 * crests + 0.07 * flecks;
    // Modulate by the lit surface so that highlights recede after dusk.
    return base * shade + vec3f(0.55, 0.85, 0.95) * base.g * glint * 0.34;
}

// The last atlas level has one texel per tile. Clamp each bilinear
// footprint separately before blending levels. A single inset for the
// coarser level would move the edge as the camera crosses an integer LOD.
fn tile_sample(uv: vec2f, tile: vec2f, grid: vec2f, level: u32) -> vec3f {
    let inset = 0.5 / vec2f(textureDimensions(atlas, level));
    let p = clamp(uv, tile / grid + inset, (tile + 1.0) / grid - inset);
    return textureSampleLevel(atlas, filtering, p, f32(level)).rgb;
}

fn terrain_color(uv: vec2f, tile_uv: vec2f, dx: vec2f, dy: vec2f) -> vec3f {
    let size = vec2f(textureDimensions(atlas, 0));
    let footprint = max(length(dx * size), length(dy * size));
    let last = textureNumLevels(atlas) - 1u;
    let grid = vec2f(textureDimensions(atlas, last));
    let tile = floor(tile_uv * grid);
    let lod = min(log2(max(1.0, footprint)), f32(last));
    let lo = u32(lod);
    let base = tile_sample(uv, tile, grid, lo);
    if fract(lod) == 0.0 {
        return base;
    }
    return mix(base, tile_sample(uv, tile, grid, lo + 1u), fract(lod));
}

fn board(v: Varyings) -> vec4f {
    let dx = dpdx(v.uv.xy);
    let dy = dpdy(v.uv.xy);
    // Ground starts at -2. Plain UI triangles carry -1.
    if v.uv.z < -1.5 {
        if v.uv.y < -1.5 {
            let pos = -v.uv.xy - vec2f(2.0);
            let rgb = water(v.color.rgb, pos, v.color.a, max(length(dx), length(dy)));
            return vec4f(rgb, 1.0);
        }
        let p = vec2f(-2.0 - v.uv.x, v.uv.y);
        return vec4f(ground(v.color.rgb, p, max(length(dx), length(dy))), v.color.a);
    }
    if v.uv.z < 0.0 {
        return v.color;
    }
    // Nonnegative U selects textures or flashes. Test the flat V tag
    // so partial coverage on MSAA edges cannot change texture sources.
    if v.tile_uv.y >= 2.0 {
        let uv = v.uv.xy - vec2f(0.0, 2.0);
        return v.color * textureSampleLevel(sheet, clamped, uv, 0.0);
    }
    if v.tile_uv.y < -1.5 {
        let p = (v.uv.xy - vec2f(0.5, -2.5)) * 2.0;
        let fade = max(0.0, 1.0 - dot(p, p));
        return vec4f(v.color.rgb, v.color.a * fade * fade);
    }
    // Dry ground is opaque. Shallow beds blend with the animated water.
    return vec4f(v.color.rgb * terrain_color(v.uv.xy, v.tile_uv, dx, dy), v.color.a);
}

fn paint(v: Varyings) -> vec4f {
    let dx = dpdx(v.uv.xy);
    let dy = dpdy(v.uv.xy);
    if v.uv.z < 0.75 {
        return v.color;
    }
    let texel = textureSampleGrad(atlas, filtering, v.uv.xy, dx, dy);
    let lit = v.color.rgb * texel.rgb;
    if v.uv.z > 3.5 {
        // Foliage uses cutout cards. Discarding a hole keeps both the
        // underlying color and its depth intact for later geometry.
        if texel.a < 0.5 {
            discard;
        }
        return vec4f(lit, 1.0);
    }
    if v.uv.z > 2.5 {
        if v.color.a < 0.0 {
            discard;
        }
        if v.color.a < 0.035 {
            return vec4f(1.0, 0.72, 0.18, 1.0);
        }
        return vec4f(lit, 1.0);
    }
    if v.uv.z > 1.5 {
        // Coverage is screen-aligned so overlapping faces leave the same
        // holes. The terrain remains visible without sorting triangles.
        if ((u32(v.position.x) + u32(v.position.y)) & 1u) != 0u {
            discard;
        }
        let shade = dot(lit, vec3f(0.2126, 0.7152, 0.0722));
        // Preserve facets on dark roof textures against the bright site rim.
        let luminance = 0.38 + 0.62 * smoothstep(0.02, 0.39, shade);
        return vec4f(vec3f(0.24, 0.95, 1.0) * luminance, 1.0);
    }
    return vec4f(lit, 1.0);
}

@fragment fn encoded(v: Varyings) -> @location(0) vec4f {
    return paint(v);
}

// sRGB attachments apply the transfer function on store. Decode first so
// the display's authored sRGB values reach the screen exactly once.
fn linearize(color: vec4f) -> vec4f {
    let c = color.rgb;
    let high = pow((c + 0.055) / 1.055, vec3f(2.4));
    return vec4f(select(high, c / 12.92, c <= vec3f(0.04045)), color.a);
}

@fragment fn linear_color(v: Varyings) -> @location(0) vec4f {
    return linearize(paint(v));
}

@fragment fn board_encoded(v: Varyings) -> @location(0) vec4f {
    return board(v);
}

@fragment fn board_linear(v: Varyings) -> @location(0) vec4f {
    return linearize(board(v));
}

// Only completed, unlit light cards use these fragments. The authored
// RGB and coverage are independent of sunlight and hull heat.
@fragment fn lamp_encoded(v: Varyings) -> @location(0) vec4f {
    return textureSample(atlas, filtering, v.uv.xy);
}

@fragment fn lamp_linear(v: Varyings) -> @location(0) vec4f {
    return linearize(textureSample(atlas, filtering, v.uv.xy));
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

// No window, surface or borrowed canvas needs to travel to the PNG worker.
pub(super) struct Capture {
    target: wgpu::Texture,
    device: wgpu::Device,
    queue: wgpu::Queue,
    error: Arc<OnceLock<String>>,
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

    pub(super) fn set_menu_model(&mut self, next: Option<&Arc<models::Models>>) -> Result<()> {
        let next = next.filter(|catalog| !catalog.meshes.is_empty());
        match (&self.model, next) {
            (None, None) => return Ok(()),
            (Some(current), Some(next)) if Arc::ptr_eq(current, next) => return Ok(()),
            _ => {}
        }
        self.renderer
            .replace_model(self.config.format, next.map(|m| m.meshes.as_slice()))?;
        // Surface recovery must restore the most recently selected catalog.
        self.model = next.cloned();
        Ok(())
    }

    pub(super) fn capture(&mut self, canvas: &Canvas) -> Result<Capture> {
        let target = self.renderer.capture_target(
            self.config.width,
            self.config.height,
            self.config.format,
        )?;
        self.renderer.capture(canvas, target)
    }

    // A skipped surface frame must not trigger its sound effects.
    pub(super) fn draw(&mut self, canvas: &Canvas) -> Result<bool> {
        self.renderer.check()?;
        if self.config.width == 0 || self.config.height == 0 {
            return Ok(false);
        }
        let surface = self.surface.as_ref().ok_or("missing GPU surface")?;
        let (frame, suboptimal) = match surface.get_current_texture() {
            Frame::Success(frame) => (frame, false),
            Frame::Suboptimal(frame) => (frame, true),
            Frame::Timeout | Frame::Occluded => return Ok(false),
            Frame::Outdated => {
                self.resize(self.window.inner_size());
                self.window.request_redraw();
                return self.renderer.check().map(|()| false);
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
                return Ok(false);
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
        self.renderer.check().map(|()| true)
    }
}

enum TextureKind {
    Terrain,
    Model,
    Interface,
}

struct Renderer {
    device: wgpu::Device,
    queue: wgpu::Queue,
    shader: wgpu::ShaderModule,
    pipeline: wgpu::RenderPipeline,
    atlas: wgpu::BindGroup,
    interface: (Option<Arc<Sheet>>, wgpu::BindGroup),
    model: Option<model::Pass>,
    samples: u32,
    multisampled: Option<wgpu::Texture>,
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
        Self::with_samples(adapter, format, pixels, model, msaa::requested()?)
    }

    fn with_samples(
        adapter: &wgpu::Adapter,
        format: TextureFormat,
        pixels: Option<&[u8]>,
        model: Option<&[models::Model]>,
        requested: u32,
    ) -> Result<Self> {
        let samples = msaa::supported(adapter, format, requested);
        if samples != requested {
            eprintln!("4x MSAA unavailable on this adapter. Using one sample per pixel.");
        }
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
                buffers: &[Some(BOARD_VERTICES)],
            },
            fragment: Some(wgpu::FragmentState {
                module: &shader,
                entry_point: Some(if srgb {
                    "board_linear"
                } else {
                    "board_encoded"
                }),
                compilation_options: Default::default(),
                targets: &[Some(wgpu::ColorTargetState {
                    format,
                    blend: Some(wgpu::BlendState::ALPHA_BLENDING),
                    write_mask: wgpu::ColorWrites::ALL,
                })],
            }),
            primitive: Default::default(),
            depth_stencil: None,
            multisample: wgpu::MultisampleState {
                count: samples,
                ..Default::default()
            },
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
        let atlas = Self::upload(
            &device,
            &queue,
            &pipeline,
            size,
            pixels,
            TextureKind::Terrain,
        );
        let transparent = Self::upload(
            &device,
            &queue,
            &pipeline,
            [1, 1],
            &[0; 4],
            TextureKind::Interface,
        );
        let mut renderer = Self {
            device,
            queue,
            shader,
            pipeline,
            atlas,
            interface: (None, transparent),
            model: None,
            samples,
            multisampled: None,
            vertices,
            packed: Vec::new(),
            clear: wgpu::Color { r, g, b, a: 1.0 },
            error,
        };
        renderer.replace_model(format, model)?;
        Ok(renderer)
    }

    fn replace_model(
        &mut self,
        format: TextureFormat,
        meshes: Option<&[models::Model]>,
    ) -> Result<()> {
        self.model = meshes
            .map(|models| {
                model::Pass::new(
                    &self.device,
                    &self.queue,
                    format,
                    &self.shader,
                    models,
                    self.samples,
                )
            })
            .transpose()?;
        self.check()
    }

    fn set_interface(&mut self, sheet: Option<&Arc<Sheet>>) {
        // A missing or unsupported optional sheet leaves text and solid
        // controls intact. Never draw sprites from a previous menu.
        let sheet = sheet.filter(|s| {
            let [w, h] = s.size;
            w.min(h) > 0
                && w.max(h) <= self.device.limits().max_texture_dimension_2d
                && u64::from(w) * u64::from(h) * 4 == s.pixels.len() as u64
        });
        match (&self.interface.0, sheet) {
            (None, None) => return,
            (Some(old), Some(next)) if Arc::ptr_eq(old, next) => return,
            _ => {}
        }
        let (size, pixels) = match sheet {
            Some(s) => (s.size, s.pixels.as_slice()),
            None => ([1, 1], &[0; 4][..]),
        };
        let group = Self::upload(
            &self.device,
            &self.queue,
            &self.pipeline,
            size,
            pixels,
            TextureKind::Interface,
        );
        self.interface = (sheet.cloned(), group);
    }

    fn upload(
        device: &wgpu::Device,
        queue: &wgpu::Queue,
        pipeline: &wgpu::RenderPipeline,
        [width, height]: [u32; 2],
        pixels: &[u8],
        kind: TextureKind,
    ) -> wgpu::BindGroup {
        let size = wgpu::Extent3d {
            width,
            height,
            depth_or_array_layers: 1,
        };
        let texture = device.create_texture(&wgpu::TextureDescriptor {
            label: Some("local texture"),
            size,
            mip_level_count: match kind {
                TextureKind::Model => width.max(height).ilog2() + 1,
                TextureKind::Terrain => mip::atlas_levels([width, height]),
                TextureKind::Interface => 1,
            },
            sample_count: 1,
            dimension: wgpu::TextureDimension::D2,
            texture_binding_view_dimension: None,
            format: TextureFormat::Rgba8Unorm,
            usage: wgpu::TextureUsages::COPY_DST | wgpu::TextureUsages::TEXTURE_BINDING,
            view_formats: &[],
        });
        mip::upload(queue, &texture, pixels);
        let (group, address) = match kind {
            TextureKind::Interface => (1, wgpu::AddressMode::ClampToEdge),
            _ => (0, wgpu::AddressMode::Repeat),
        };
        let sampler = device.create_sampler(&wgpu::SamplerDescriptor {
            address_mode_u: address,
            address_mode_v: address,
            mag_filter: wgpu::FilterMode::Linear,
            min_filter: wgpu::FilterMode::Linear,
            mipmap_filter: wgpu::MipmapFilterMode::Linear,
            ..Default::default()
        });
        device.create_bind_group(&wgpu::BindGroupDescriptor {
            label: Some("texture"),
            layout: &pipeline.get_bind_group_layout(group),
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
        check_error(&self.error)
    }

    fn buffer(device: &wgpu::Device, size: u64) -> wgpu::Buffer {
        device.create_buffer(&wgpu::BufferDescriptor {
            label: Some("vertices"),
            size,
            usage: wgpu::BufferUsages::VERTEX | wgpu::BufferUsages::COPY_DST,
            mapped_at_creation: false,
        })
    }

    // The surface and PNG readback stay single-sampled. The map, depth
    // pass and overlay share one multisampled color attachment. Resolve
    // once, after the overlay, including when the final range is empty.
    fn color_buffer(&mut self, target: &wgpu::Texture) -> Option<wgpu::TextureView> {
        if self.samples == 1 {
            return None;
        }
        self.multisampled
            .take_if(|t| t.size() != target.size() || t.format() != target.format());
        let buffer = self.multisampled.get_or_insert_with(|| {
            self.device.create_texture(&wgpu::TextureDescriptor {
                label: Some("multisampled frame"),
                size: target.size(),
                mip_level_count: 1,
                sample_count: self.samples,
                dimension: wgpu::TextureDimension::D2,
                texture_binding_view_dimension: None,
                format: target.format(),
                usage: wgpu::TextureUsages::RENDER_ATTACHMENT,
                view_formats: &[],
            })
        });
        Some(buffer.create_view(&Default::default()))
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
            self.packed.extend_from_slice(&v.depth_ratio.to_ne_bytes());
        }
        if count > 0 {
            self.queue.write_buffer(&self.vertices, 0, &self.packed);
        }
        self.set_interface(placement.and_then(|p| p.interface.as_ref()));
        let output = target.create_view(&Default::default());
        let msaa = self.color_buffer(target);
        let view = msaa.as_ref().unwrap_or(&output);
        let mut encoder = self.device.create_command_encoder(&Default::default());
        let layer = |encoder: &mut wgpu::CommandEncoder, range, load, last: bool| {
            let resolve = last && msaa.is_some();
            let mut pass = encoder.begin_render_pass(&wgpu::RenderPassDescriptor {
                color_attachments: &[Some(wgpu::RenderPassColorAttachment {
                    view,
                    depth_slice: None,
                    resolve_target: resolve.then_some(&output),
                    ops: wgpu::Operations {
                        load,
                        store: if resolve {
                            wgpu::StoreOp::Discard
                        } else {
                            wgpu::StoreOp::Store
                        },
                    },
                })],
                ..Default::default()
            });
            pass.set_pipeline(&self.pipeline);
            pass.set_bind_group(0, &self.atlas, &[]);
            pass.set_bind_group(1, &self.interface.1, &[]);
            pass.set_vertex_buffer(0, self.vertices.slice(..));
            pass.draw(range, 0..1);
        };
        if let Some(p) = placement.filter(|p| !p.instances.is_empty()) {
            if p.split > vertices.len()
                || p.surface.start > p.surface.end
                || p.surface.end > p.split
            {
                return Err("invalid terrain or overlay range".into());
            }
            let split = u32::try_from(p.split)?;
            let model = self.model.as_mut().ok_or("missing unit geometry")?;
            layer(
                &mut encoder,
                0..split,
                wgpu::LoadOp::Clear(self.clear),
                false,
            );
            model.draw(
                &self.device,
                &self.queue,
                &mut encoder,
                view,
                &self.vertices,
                p,
            )?;
            layer(&mut encoder, split..count, wgpu::LoadOp::Load, true);
        } else {
            layer(
                &mut encoder,
                0..count,
                wgpu::LoadOp::Clear(self.clear),
                true,
            );
        }
        let submission = self.queue.submit([encoder.finish()]);
        self.check()?;
        submission.ok_or("GPU rejected draw submission")?;
        Ok(())
    }
}

fn check_error(error: &OnceLock<String>) -> Result<()> {
    if let Some(message) = error.get() {
        return Err(message.clone().into());
    }
    Ok(())
}

fn read_frame(renderer: &Renderer, target: &wgpu::Texture) -> Result<Vec<u8>> {
    capture::readback(&renderer.device, &renderer.queue, &renderer.error, target)
}

#[test]
#[ignore = "requires a working GPU adapter or software Vulkan"]
fn offscreen_triangle_menu_model_switch_and_clear() -> Result<()> {
    use super::facing::Facing;
    let instance = wgpu::Instance::default();
    let adapter = block_on(instance.request_adapter(&Default::default()))?;
    let format = TextureFormat::Rgba8Unorm;
    let mut renderer = Renderer::new(&adapter, format, None, None)?;
    let target = renderer.capture_target(128, 128, format)?;
    renderer.draw(&target, &[], None)?;
    let plain = read_frame(&renderer, &target)?;

    // Both catalogs use index zero. Reusing this same target also checks
    // that switching the picker did not move the pass to another device.
    for channel in [0, 1] {
        let mut color = vec![0, 0, 0, 255];
        color[channel] = 255;
        let mesh = models::Model {
            vertices: [[-0.4, -0.4], [0.4, -0.4], [0., 0.4]]
                .map(|[x, y]| [x, y, 0., 0., 0., 1., 0., 0., 0., 0., 0.])
                .to_vec(),
            bounds: [0., 0., 0., 1.],
            muzzles: vec![],
            damage: Default::default(),
            batches: vec![(0..3, models::Picture::new([1, 1], color))],
        };
        let unit = mesh.instance([0., 0., 1., -1.], Facing::default());
        let placement = models::Placements {
            instances: [(0, vec![unit])].into(),
            ..Default::default()
        };
        renderer.replace_model(format, Some(&[mesh]))?;
        renderer.draw(&target, &[], Some(&placement))?;
        let pixels = read_frame(&renderer, &target)?;
        assert!(
            pixels
                .as_chunks::<4>()
                .0
                .iter()
                .filter(|p| p[channel] > 0 && p[1 - channel] == 0)
                .count()
                > 64
        );
    }
    renderer.replace_model(format, None)?;
    assert!(renderer.model.is_none());
    renderer.draw(&target, &[], None)?;
    assert!(read_frame(&renderer, &target)? == plain);
    Ok(())
}

#[test]
#[ignore = "requires a working GPU adapter or software Vulkan"]
fn offscreen_triangle_projected_terrain_keeps_uvs_across_either_diagonal() -> Result<()> {
    use terrain::{HEIGHT, SIDE, WIDTH};
    // Put independent red and green gradients in one tile. Sampling a
    // neighboring tile would introduce blue at the seam.
    let mut atlas = [0, 0, 255, 255].repeat(WIDTH * HEIGHT);
    for y in 0..SIDE {
        for x in 0..SIDE {
            let offset = 4 * (y * WIDTH + x);
            atlas[offset..offset + 3].copy_from_slice(&[4 * x as u8, 4 * y as u8, 0]);
        }
    }
    let gpu = wgpu::Instance::default();
    let adapter = block_on(gpu.request_adapter(&Default::default()))?;
    let format = TextureFormat::Rgba8Unorm;
    let mut renderer = Renderer::with_samples(&adapter, format, Some(&atlas), None, 1)?;
    let target = renderer.capture_target(128, 128, format)?;
    // The far edge is twice as distant and half as wide. At vertical
    // screen fraction t the texture fraction is 2t / (1 + t).
    let corners = [[0., 0.], [1., 0.], [1., 1.], [0., 1.]];
    let texel = |v: f32| 0.5 + v * (SIDE - 1) as f32;
    for order in [[0, 1, 2, 0, 2, 3], [0, 1, 3, 1, 2, 3]] {
        let vertices = order.map(|index| {
            let [u, v] = corners[index];
            let depth_ratio = 2. - v;
            Vertex {
                pos: [(2. * u - 1.) / depth_ratio, 1. - 2. * v],
                color: [1.; 4],
                uv: [texel(u) / WIDTH as f32, texel(v) / HEIGHT as f32],
                depth_ratio,
            }
        });
        renderer.draw(&target, &vertices, None)?;
        let frame = read_frame(&renderer, &target)?;
        for y in [40, 64, 88] {
            let t = (y as f32 + 0.5) / 128.;
            for x in 35..93 {
                let u = 0.5 + ((x as f32 + 0.5) / 64. - 1.) / (1. + t);
                let v = 2. * t / (1. + t);
                let pixel = frame.as_chunks::<4>().0[y * 128 + x];
                for (value, expected) in pixel.into_iter().zip([252. * u, 252. * v, 0., 255.]) {
                    assert!(
                        (f32::from(value) - expected).abs() < 2.,
                        "{x},{y}: {pixel:?}"
                    );
                }
            }
        }
    }
    Ok(())
}

#[test]
#[ignore = "requires a working GPU adapter or software Vulkan"]
fn offscreen_triangle_ridge_hides_mesh_and_shadow_but_leaves_overlays() -> Result<()> {
    use super::facing::Facing;
    let quad = [
        [-1., -1.],
        [1., -1.],
        [1., 1.],
        [-1., -1.],
        [1., 1.],
        [-1., 1.],
    ];
    let model = models::Model {
        vertices: quad
            .map(|[x, y]| [x * 0.28, y * 0.4, 0., 0., 0., 1., 0., 0., 0., 0., 0.])
            .to_vec(),
        bounds: [0., 0., 0., 1.],
        muzzles: vec![],
        damage: Default::default(),
        batches: vec![(0..6, models::Picture::new([1, 1], vec![255, 0, 0, 255]))],
    };
    let pad = model.instance(
        [0., 0., 1., -1.],
        Facing {
            hull: std::f32::consts::FRAC_PI_2,
            turret: 0.,
        },
    );
    // Overlapping copies cast two identical shadows on each side of
    // the ridge. Only the exposed shadow should blend, exactly once.
    let left = pad.with_shadow([-0.5, 0., 1., -1.]);
    let right = pad.with_shadow([0.5, 0., 1., -1.]);
    let mut draws = models::Placements {
        instances: [(0, vec![left, right, left, right])].into(),
        surface: 6..18,
        split: 18,
        ..Default::default()
    };
    let strip = |center: f32, half: f32, depth_ratio, color| {
        quad.map(|[x, y]| Vertex {
            pos: [center + half * x, y],
            depth_ratio,
            uv: [-1.; 2],
            color,
        })
    };
    let board = [
        strip(0., 1., 0.1, [1.; 4]), // backdrop outside the terrain range
        strip(-0.5, 0.5, 0.6, [1.; 4]),
        strip(0.5, 0.5, 0.995, [1.; 4]), // within the ground contact bias
        strip(0., 0.05, 1., [0., 0., 1., 1.]), // tactical overlay
    ];
    let gpu = wgpu::Instance::default();
    let format = TextureFormat::Rgba8Unorm;
    for samples in [1, 4] {
        let adapter = block_on(gpu.request_adapter(&Default::default()))?;
        let mut renderer = Renderer::with_samples(
            &adapter,
            format,
            None,
            Some(std::slice::from_ref(&model)),
            samples,
        )?;
        let target = renderer.capture_target(128, 128, format)?;
        for perspective in [true, false] {
            draws.perspective = perspective.then_some([0., 256., 128.]);
            renderer.draw(&target, board.as_flattened(), Some(&draws))?;
            let frame = read_frame(&renderer, &target)?;
            let pixel = |x: usize| frame.as_chunks::<4>().0[64 * 128 + x];
            assert_eq!(pixel(64), [0, 0, 255, 255]);
            let red = pixel(74);
            assert!(red[0] > 128 && red[1..] == [0, 0, 255]);
            let shade = pixel(96);
            assert!(shade[0].abs_diff(172) <= 4, "{shade:?}");
            assert_eq!(shade, [shade[0], shade[0], shade[0], 255]);
            assert_eq!(pixel(54), if perspective { [255; 4] } else { red });
            assert_eq!(pixel(32), if perspective { [255; 4] } else { shade });
        }
    }
    Ok(())
}

#[test]
#[ignore = "requires a working GPU adapter or software Vulkan"]
fn offscreen_triangle_perspective_shares_depth_across_meshes() -> Result<()> {
    use super::facing::{COS, Facing, SIN};
    // A flat red pad and a green ramp. Offset the ramp south by its
    // foreshortening so their silhouettes coincide in the tactical view.
    let pad = |color, rise: f32, depth| models::Model {
        vertices: [
            [-0.25, -0.4],
            [0.25, -0.4],
            [0.25, 0.4],
            [0.25, 0.4],
            [-0.25, 0.4],
            [-0.25, -0.4],
        ]
        .map(|[x, y]| {
            let z = rise * (x + 0.25);
            [x, y + COS * z / SIN, z, 0., 0., 1., 0., 0., 0., 0., 0.]
        })
        .to_vec(),
        bounds: [0., 0.09, depth, 1.],
        muzzles: vec![],
        damage: Default::default(),
        batches: vec![(0..6, models::Picture::new([1, 1], color))],
    };
    let meshes = [
        pad(vec![255, 0, 0, 255], 0., 0.1),
        pad(vec![0, 255, 0, 255], 0.25, -0.1),
        pad(vec![255, 0, 0, 255], 0., 0.1),
    ];
    let gpu = wgpu::Instance::default();
    let adapter = block_on(gpu.request_adapter(&Default::default()))?;
    let format = TextureFormat::Rgba8Unorm;
    let mut renderer = Renderer::with_samples(&adapter, format, None, Some(&meshes), 1)?;
    renderer.clear = wgpu::Color::BLACK;
    let target = renderer.capture_target(128, 128, format)?;
    let [red, mut green, _] = meshes.each_ref().map(|mesh| {
        mesh.instance(
            [0.25, 0.125, 1., -1.],
            Facing {
                hull: std::f32::consts::FRAC_PI_2,
                turret: 0.,
            },
        )
        .with_shadow([0.; 4])
    });
    green.depth_ratio = 1.095;
    let mut draws = models::Placements {
        instances: [(0, vec![red]), (1, vec![green])].into(),
        ..Default::default()
    };
    let mut render = |draws: &models::Placements| {
        renderer.draw(&target, &[], Some(draws))?;
        read_frame(&renderer, &target)
    };
    let pixel = |frame: &[u8], x: usize, y: usize| frame.as_chunks::<4>().0[y * 128 + x];
    let flat = render(&draws)?;
    for x in [70, 91] {
        assert!(pixel(&flat, x, 56)[0] > 128);
    }
    // With a common near plane the ramp starts behind the pad, then
    // crosses through it. Neither mesh order nor anchor sorting suffices.
    draws.perspective = Some([0.125, 64., 128.]);
    for index in [0, 2] {
        draws.instances.remove(&0);
        draws.instances.insert(index, vec![red]);
        let crossing = render(&draws)?;
        assert!(pixel(&crossing, 70, 56)[0] > 128);
        assert!(pixel(&crossing, 91, 56)[1] > 128);
    }
    // The pad's off-axis right edge widens toward the camera. Its
    // center row still passes through the original screen-space anchor.
    draws.instances.remove(&1);
    let projected = render(&draws)?;
    assert_eq!(pixel(&projected, 96, 46), [0, 0, 0, 255]);
    assert!(pixel(&projected, 94, 56)[0] > 128);
    assert!(pixel(&projected, 96, 66)[0] > 128);
    Ok(())
}

#[test]
#[ignore = "requires a working GPU adapter or software Vulkan"]
fn offscreen_triangle() -> Result<()> {
    // A nearer red triangle submitted before a farther green one.
    let mut faces = Vec::new();
    use super::facing::{COS, Facing, SIN};
    for depth in [-0.3, 0.2] {
        for [x, y] in [[-1., -1.], [1., -1.], [0., 1.]] {
            let y = y - 0.09;
            faces.push([
                x,
                SIN * y - COS * depth,
                -COS * y - SIN * depth,
                0.,
                0.,
                1.,
                // One texture repeat per screen pixel, centered on a
                // dark blue stripe if the sampler ignores mip levels.
                8. * x + 0.5 / 32.,
                0.5,
                0.,
                0.,
                0.,
            ]);
        }
    }
    let tint = |pixels| models::Picture::new([1, 1], pixels);
    let stripes = models::Picture::new([32, 8], [255, 0, 0, 255, 255, 0, 255, 255].repeat(128));
    let model = models::Model {
        vertices: faces,
        bounds: [0., 0., 0., 1.],
        muzzles: vec![],
        damage: Default::default(),
        batches: vec![(0..3, stripes), (3..6, tint(vec![0, 255, 0, 255]))],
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
                vertices.push(Vertex {
                    pos,
                    color,
                    uv,
                    depth_ratio: 1.,
                });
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
        let mut draws = models::Placements {
            split: 3,
            instances: [(
                0,
                vec![model.instance(
                    [0., 0., 1., 1.],
                    Facing {
                        hull: std::f32::consts::FRAC_PI_2,
                        turret: 0.,
                    },
                )],
            )]
            .into(),
            ..Default::default()
        };
        let placement = Some(&draws);
        renderer.draw(&target, &vertices, placement)?;
        let frame = read_frame(&renderer, &target)?;
        assert!(frame[at] > 230);
        assert_eq!([frame[at + 1], frame[at + 3]], [0, 255]);
        assert!(
            (110..155).contains(&frame[at + 2]),
            "minified blue channel {}",
            frame[at + 2]
        );
        draws.light = super::light::Light::phase(0);
        let placement = Some(&draws);
        renderer.draw(&target, &vertices, placement)?;
        let night = read_frame(&renderer, &target)?;
        assert!((100..180).contains(&night[at]));
        assert_eq!([night[at + 1], night[at + 3]], [0, 255]);
        assert!((60..125).contains(&night[at + 2]));
        // A tactical symbol at the same pixel must cover the model.
        for v in &mut vertices[3..] {
            v.color = [0., 0., 1., 1.];
        }
        renderer.draw(&target, &vertices, placement)?;
        let frame = read_frame(&renderer, &target)?;
        assert_eq!(&frame[at..at + 4], [0, 0, 255, 255]);
        // The ground pattern must pan with the map. Exercise the same
        // coordinates on opposite triangle halves, with or without an atlas.
        let mut sample = |offset: f32| -> Result<Vec<u8>> {
            let surface = [
                (-1., 1.),
                (-1., -1.),
                (1., -1.),
                (-1., 1.),
                (1., -1.),
                (1., 1.),
            ]
            .map(|(x, y)| Vertex {
                pos: [x, y],
                color: [0.5, 0.5, 0.5, 1.],
                uv: [-4. - offset - (x + 1.) * 0.125, 3. + (1. - y) * 0.125],
                depth_ratio: 1.,
            });
            renderer.draw(&target, &surface, None)?;
            read_frame(&renderer, &target)
        };
        let left = sample(0.)?;
        let right = sample(0.125)?;
        let mut range = (u8::MAX, 0u8);
        for y in 0..16 {
            for x in 0..8 {
                let index = (y * 16 + x) * 4;
                let value = left[index + 32];
                assert!(value.abs_diff(right[index]) <= 1);
                range = (range.0.min(value), range.1.max(value));
            }
        }
        assert!(
            range.1 - range.0 > 8,
            "missing terrain detail on {format:?}"
        );
    }
    Ok(())
}

#[test]
#[ignore = "requires a working GPU adapter or software Vulkan"]
fn offscreen_triangle_projected_shadow() -> Result<()> {
    use super::facing::{COS, Facing};
    use super::light::Light;
    // A tilted fin with its tip at z=0, above a negative ground plane.
    // Duplicate the face to catch shadows that accumulate across triangles.
    let face = [[0., -0.35, -0.3], [0., 0.35, -0.3], [0.14, 0., 0.]]
        .map(|[x, y, z]| [x, y, z, 0., 0., 1., 0., 0., 0., 0., 0.]);
    let model = models::Model {
        vertices: face.repeat(2),
        bounds: [0., 0.3 * COS, 0.21, 1.],
        muzzles: vec![],
        damage: Default::default(),
        batches: vec![(0..6, models::Picture::new([1, 1], vec![255, 0, 0, 255]))],
    };
    let ground = [0., 0., 1., -1.];
    let facing = Facing {
        hull: std::f32::consts::FRAC_PI_2,
        turret: 0.,
    };
    let placement = model.instance(ground, facing);
    let raised = model.instance([0., 0.5, 1., -1.], facing);
    let instance = wgpu::Instance::default();
    for (format, samples) in [TextureFormat::Rgba8Unorm, TextureFormat::Rgba8UnormSrgb]
        .into_iter()
        .flat_map(|format| [1, 4].map(|samples| (format, samples)))
    {
        let adapter = block_on(instance.request_adapter(&Default::default()))?;
        let mut renderer = Renderer::with_samples(
            &adapter,
            format,
            None,
            Some(std::slice::from_ref(&model)),
            samples,
        )?;
        renderer.clear = wgpu::Color::WHITE;
        let target = renderer.device.create_texture(&wgpu::TextureDescriptor {
            label: Some("offscreen shadows"),
            size: wgpu::Extent3d {
                width: 64,
                height: 64,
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
        let mut draws = models::Placements {
            instances: [(0, vec![placement])].into(),
            ..Default::default()
        };
        for (phase, east, shaded, clear) in [(128, 1., 22, 41), (128, -1., 41, 22), (0, 1., 22, 41)]
        {
            draws.light = Light::phase(phase);
            draws.light.direction = [east, 0., 0.];
            renderer.draw(&target, &[], Some(&draws))?;
            let frame = read_frame(&renderer, &target)?;
            let pixel = |x: usize, y: usize| &frame[(y * 64 + x) * 4..][..4];
            let shade = pixel(shaded, 34);
            let expected = if phase == 0 { 223 } else { 172 };
            assert!(
                shade[0].abs_diff(expected) <= 4,
                "{format:?} {phase} {shade:?}"
            );
            assert_eq!(shade, &[shade[0], shade[0], shade[0], 255]);
            assert_eq!(pixel(clear, 34), &[255; 4]);
            assert_eq!(pixel(49, 34), &[255; 4], "shadow crossed tile boundary");
            // The red fin remains opaque even when the shadow falls under it.
            assert_eq!(&pixel(33, 32)[1..], &[0, 0, 255]);
            if phase == 128 && east > 0. {
                // Lift the hull by 16 pixels. Its shadow must remain on
                // the ground, or disappear entirely for a zero-area rect.
                let hull = pixel(33, 32);
                assert!(hull[0] > 0);
                for (shadow, ground_color) in [(ground, shade), ([0.; 4], &[255; 4])] {
                    draws.instances.insert(0, vec![raised.with_shadow(shadow)]);
                    renderer.draw(&target, &[], Some(&draws))?;
                    let lifted = read_frame(&renderer, &target)?;
                    let at = |x: usize, y: usize| &lifted[(y * 64 + x) * 4..][..4];
                    assert_eq!(at(33, 16), hull, "lifted hull changed opacity");
                    assert_eq!(at(33, 32), &[255; 4], "hull stayed on the ground");
                    assert_eq!(at(shaded, 34), ground_color);
                    assert_eq!(at(shaded, 18), &[255; 4], "shadow followed the hull");
                }
                draws.instances.insert(0, vec![placement]);
            }
        }
        // Even a mesh submitted with a nonzero shadow rectangle cannot
        // cast a sun shadow under the tunnel's uniform ambient light.
        draws.light = Light::tunnel();
        renderer.draw(&target, &[], Some(&draws))?;
        let underground = read_frame(&renderer, &target)?;
        let pixel = |x: usize, y: usize| &underground[(y * 64 + x) * 4..][..4];
        let fin = pixel(33, 32);
        assert_eq!(&fin[1..], &[0, 0, 255]);
        assert!(fin[0].abs_diff((255. * draws.light.ambient[0]).round() as u8) <= 2);
        assert_eq!(pixel(22, 34), &[255; 4]);
        assert_eq!(pixel(41, 34), &[255; 4]);
        draws.instances.clear();
        renderer.draw(&target, &[], Some(&draws))?;
        assert!(read_frame(&renderer, &target)?.iter().all(|&b| b == 255));
    }
    Ok(())
}

const BOARD_WIDTH: u32 = 1280;
const BOARD_HEIGHT: u32 = 768;

pub(super) fn board_canvas() -> Canvas {
    Canvas::new(BOARD_WIDTH, BOARD_HEIGHT)
}

/// Keep the app's uploaded terrain, models and offscreen texture resident
/// for a sequence of board frames. Each read finishes before the next draw.
pub(super) struct BoardRenderer {
    renderer: Renderer,
    target: wgpu::Texture,
}

impl BoardRenderer {
    pub(super) fn new(app: &super::App) -> Result<Self> {
        let (renderer, target) = board_target(app)?;
        Ok(Self { renderer, target })
    }

    pub(super) fn rgba(&mut self, canvas: &Canvas) -> Result<Vec<u8>> {
        self.renderer
            .draw(&self.target, &canvas.vertices, Some(&canvas.placements))?;
        read_frame(&self.renderer, &self.target)
    }
}

pub(super) fn board_png(app: &super::App, canvas: &Canvas) -> Result<Vec<u8>> {
    let (mut renderer, target) = board_target(app)?;
    renderer.capture(canvas, target)?.png()
}

fn board_target(app: &super::App) -> Result<(Renderer, wgpu::Texture)> {
    let instance = wgpu::Instance::default();
    let adapter = block_on(instance.request_adapter(&Default::default()))?;
    let format = TextureFormat::Rgba8Unorm;
    let renderer = Renderer::new(
        &adapter,
        format,
        app.terrain.as_ref().map(|t| t.pixels.as_slice()),
        app.model.as_ref().map(|m| m.meshes.as_slice()),
    )?;
    let target = renderer.capture_target(BOARD_WIDTH, BOARD_HEIGHT, format)?;
    Ok((renderer, target))
}

#[test]
#[ignore = "requires a working GPU adapter or software Vulkan"]
fn offscreen_triangle_board_frames_are_independent() -> Result<()> {
    let mut board = BoardRenderer::new(&super::tests::client())?;
    let mut canvas = board_canvas();
    canvas.rect(0., 0., canvas.w, canvas.h, 0xff0000);
    let red = board.rgba(&canvas)?;
    canvas.vertices.clear();
    canvas.rect(0., 0., canvas.w, canvas.h, 0x0000ff);
    let blue = board.rgba(&canvas)?;
    for (frame, pixel) in [(red, [255, 0, 0, 255]), (blue, [0, 0, 255, 255])] {
        assert_eq!(frame.len(), 1280 * 768 * 4);
        assert!(frame.as_chunks::<4>().0.iter().all(|p| *p == pixel));
    }
    Ok(())
}

#[test]
#[ignore = "requires a GPU adapter and MOON_WD"]
fn installed_air_stack_offscreen() -> Result<()> {
    let wd = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
    let data = crate::Archive::open(&wd)?;
    let (mission, _) = data.mission("!ds_lcmission2")?;
    let (game, plane, tank) = crate::terminal::aircraft_stack(&data, false)?;
    let models = models::Models::load(&data, &game, &mission)?;
    let at = game.world().unit(plane).unwrap().pos();
    let mut state = super::tests::client().state.unwrap();
    state.game = game;
    state.player = crate::Player(1);
    let mut app = super::App::new(state);
    app.model = Some(Arc::new(models));
    app.camera.focus = [at.x as f32 + 0.5, at.y as f32 + 0.5];
    app.camera.zoom = 3.;
    let (mut renderer, target) = board_target(&app)?;
    let state = app.state.as_ref().unwrap();
    let w = state.game.world();
    let mut canvas = Canvas::new(target.width(), target.height());
    let view = app.camera.view(&canvas, w);
    let stacks = view.stacks(w, state.player);
    app.frame(&mut canvas, state);
    renderer.draw(&target, &canvas.vertices, None)?;
    let base = read_frame(&renderer, &target)?;
    renderer.draw(&target, &canvas.vertices, Some(&canvas.placements))?;
    let frame = read_frame(&renderer, &target)?;
    for id in [plane, tank] {
        let (center, size) = view.placement(w.unit(id).unwrap(), &stacks);
        let [cx, cy] = center.map(|v| v * canvas.scale);
        let radius = size * canvas.scale * 0.5;
        let width = target.width() as usize;
        assert!(
            base.as_chunks::<4>()
                .0
                .iter()
                .zip(frame.as_chunks::<4>().0)
                .enumerate()
                .any(|(i, (a, b))| {
                    a != b
                        && ((i % width) as f32 - cx).abs() < radius
                        && ((i / width) as f32 - cy).abs() < radius
                }),
            "missing model in stack for unit {id:?}"
        );
    }
    Ok(())
}

#[test]
#[ignore = "requires a GPU adapter and MOON_WD"]
fn installed_command_offscreen() -> Result<()> {
    let mut app = super::tests::installed_defense()?;
    let (mut renderer, target) = board_target(&app)?;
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
        let [cx, cy, w, h] = placement.instances[&index][0].rect;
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
                        .flat_map(|instance| [instance.rect, instance.shadow])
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
    let (mut renderer, target) = board_target(&app)?;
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
        let stacks = view.stacks(w, state.player);
        assert_eq!(
            drawn,
            w.units()
                .map(|u| view.placement(u, &stacks))
                .filter(|&symbol| symbol.1 >= 16. && view.symbol_visible(&c, symbol))
                .count()
        );
        batched |= drawn > c.placements.instances.len();
        renderer.draw(&target, &c.vertices, None)?;
        let base = read_frame(&renderer, &target)?;
        renderer.draw(&target, &c.vertices, Some(&c.placements))?;
        let frame = read_frame(&renderer, &target)?;
        let (center, size) = view.unit_symbol(unit);
        let [x, y] = center.map(|v| v * c.scale);
        let radius = size * c.scale / 2.;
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

#[test]
#[ignore = "requires a GPU adapter and MOON_WD"]
fn installed_ucs5_offscreen_visibility() -> Result<()> {
    verify_ucs_visibility(crate::Surface::Ucs5)
}

#[test]
#[ignore = "requires a GPU adapter and MOON_WD"]
fn installed_ucs6_offscreen_visibility() -> Result<()> {
    verify_ucs_visibility(crate::Surface::Ucs6)
}

#[cfg(test)]
fn verify_ucs_visibility(surface: crate::Surface) -> Result<()> {
    use moon2510::world::Player;
    let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
    let data = crate::Archive::open(&wd)?;
    let (mission, land) = data.mission(surface.name())?;
    let mut state = super::tests::client().state.unwrap();
    state.game = surface.start(&data, land, &mission, 12)?.with_fog()?;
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
    let (mut renderer, target) = board_target(&app)?;
    for side in [Player(1), Player(0), Player(2)] {
        let unit = w.units().find(|u| u.player() == side).unwrap();
        app.camera.following = None;
        app.camera.layer = unit.layer();
        app.camera.focus = [unit.pos().x as f32 + 0.5, unit.pos().y as f32 + 0.5];
        let mut c = Canvas::new(target.width(), target.height());
        app.frame(&mut c, state);
        // At launch the human side has no contacts. Panning to either
        // rival must submit no models, even with terrain in memory.
        assert_eq!(c.placements.instances.is_empty(), side != state.player);
        renderer.draw(&target, &c.vertices, None)?;
        let base = read_frame(&renderer, &target)?;
        renderer.draw(&target, &c.vertices, Some(&c.placements))?;
        let frame = read_frame(&renderer, &target)?;
        assert_eq!(base != frame, side == state.player);
    }
    Ok(())
}

#[test]
#[ignore = "requires a GPU adapter and MOON_WD"]
fn installed_facing_offscreen() -> Result<()> {
    use super::facing::Facing;
    use std::f32::consts::FRAC_PI_2;
    let app = super::tests::installed_defense()?;
    let w = app.state.as_ref().unwrap().game.world();
    let before = w.snapshot();
    let models = app.model.as_ref().unwrap();
    let index = models
        .index(w.unit(app.single().unwrap()).unwrap())
        .unwrap();
    let model = &models.meshes[index];
    let (mut renderer, target) = board_target(&app)?;
    let cameras = [
        Facing {
            hull: 0.,
            turret: 0.,
        },
        Facing {
            hull: 0.,
            turret: FRAC_PI_2,
        },
        Facing {
            hull: FRAC_PI_2,
            turret: FRAC_PI_2,
        },
    ];
    // Three placements share one uploaded mesh. Turn only the turret,
    // then only the chassis. Each pose must change the rendered pixels.
    let positions = [240, 640, 1040];
    let mut draws = models::Placements::default();
    for (&center, f) in positions.iter().zip(cameras) {
        let rect = [center as f32 / 640. - 1., 0., 0.5, -320. / 384.];
        draws
            .instances
            .entry(index)
            .or_default()
            .push(model.instance(rect, f));
    }
    renderer.draw(&target, &[], Some(&draws))?;
    let frame = read_frame(&renderer, &target)?;
    let pixel = |x: usize, y: usize| &frame[(y * 1280 + x) * 4..][..4];
    for pair in positions.windows(2) {
        let changed = (224..544)
            .map(|y| {
                (0..320)
                    .filter(|&dx| pixel(pair[0] - 160 + dx, y) != pixel(pair[1] - 160 + dx, y))
                    .count()
            })
            .sum::<usize>();
        assert!(changed > 500, "only {changed} pixels turned");
    }
    for (&center, f) in positions.iter().zip(cameras) {
        let [dx, dy] = model.muzzle(f, 0).expect("armed command vehicle");
        let x = (center as f32 + 320. * dx) as usize;
        let y = (384. + 320. * dy) as usize;
        assert!(
            (x - 8..=x + 8).any(|i| (y - 8..=y + 8).any(|j| pixel(i, j) != pixel(0, 0))),
            "no barrel near projected muzzle {x},{y}"
        );
    }
    assert_eq!(w.snapshot(), before);
    Ok(())
}
