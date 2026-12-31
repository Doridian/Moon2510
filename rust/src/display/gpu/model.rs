//! A depth-tested pass between the map and the tactical overlay. Shadows
//! and opaque units share a static mesh and the same visible placements.
//! Translucent unlit faces blend last against the opaque depth buffer.
use super::{Renderer, Result};
use crate::display::models::{Instance, Model, Picture, Placements, Portrait, Stage};
use std::collections::BTreeMap;
use std::ops::Range;
use std::sync::Arc;
use wgpu::TextureFormat;

pub(super) const DEPTH: TextureFormat = TextureFormat::Depth24PlusStencil8;
// Hull, angles, bounds, shadow, lights, ground, build stage, bay signal and camera.
const INSTANCE_STRIDE: u64 = (16 + 9 + 2 + 3 + 4 + 3) * 4;

pub(super) enum Scene<'a> {
    Board(&'a Placements, &'a wgpu::Buffer),
    Portrait(&'a Portrait),
}

fn scissor([x, y, w, h]: [f32; 4], size: wgpu::Extent3d) -> Option<[u32; 4]> {
    if ![x, y, w, h].into_iter().all(f32::is_finite) {
        return None;
    }
    let edge = |p: f32, span: u32| (p.clamp(0., 1.) * span as f32).round() as u32;
    let [left, right] = [x, x + w].map(|p| edge(p, size.width));
    let [top, bottom] = [y, y + h].map(|p| edge(p, size.height));
    (right > left && bottom > top).then(|| [left, top, right - left, bottom - top])
}

struct Batch {
    ground: f32,
    height: f32,
    vertices: Range<u32>,
    parts: Vec<Part>,
}

struct Part {
    vertices: Range<u32>,
    lamp: bool,
    intact: wgpu::BindGroup,
    damage: Option<Arc<[wgpu::BindGroup]>>,
}

impl Part {
    fn texture(&self, instance: &Instance) -> &wgpu::BindGroup {
        // Two-image sheets use only the high bit of the damage stage.
        match (self.damage.as_deref(), instance.stage, instance.damage) {
            (Some([worn]), Stage::Complete, 2..=3) => worn,
            (Some(frames @ [_, _, _]), Stage::Complete, n @ 1..=3) => &frames[usize::from(n - 1)],
            _ => &self.intact,
        }
    }

    fn draw(
        &self,
        pass: &mut wgpu::RenderPass<'_>,
        lamps: bool,
        instances: &Range<u32>,
        placements: &[Instance],
    ) {
        if !self.lamp {
            if lamps {
                return;
            }
            if self.damage.is_none() {
                pass.set_bind_group(0, &self.intact, &[]);
                pass.draw(self.vertices.clone(), instances.clone());
                return;
            }
        }
        // Previews and partially built models retain their original masks
        // and opaque depth writes. Keep contiguous runs in submission order.
        let texture = |i: &Instance| {
            (lamps == (self.lamp && i.stage == Stage::Complete)).then(|| self.texture(i))
        };
        let mut start = instances.start;
        for run in placements.chunk_by(|a, b| texture(a) == texture(b)) {
            let end = start + run.len() as u32;
            if let Some(group) = texture(&run[0]) {
                pass.set_bind_group(0, group, &[]);
                pass.draw(self.vertices.clone(), start..end);
            }
            start = end;
        }
    }
}

pub(super) struct Pass {
    surface: wgpu::RenderPipeline,
    pipeline: wgpu::RenderPipeline,
    lamps: wgpu::RenderPipeline,
    shadow: wgpu::RenderPipeline,
    samples: u32,
    srgb: bool,
    batches: Vec<Batch>,
    mesh: wgpu::Buffer,
    placement: wgpu::Buffer,
    // Both writes run before the frame's command buffer. Never overwrite
    // the first battlefield instance with the dock's camera and lighting.
    portrait: wgpu::Buffer,
    depth: Option<wgpu::Texture>,
}

impl Pass {
    pub fn new(
        device: &wgpu::Device,
        queue: &wgpu::Queue,
        format: TextureFormat,
        shader: &wgpu::ShaderModule,
        models: &[Model],
        samples: u32,
    ) -> Result<Self> {
        let buffers = [
            Some(wgpu::VertexBufferLayout {
                array_stride: 44,
                step_mode: wgpu::VertexStepMode::Vertex,
                attributes: &wgpu::vertex_attr_array![
                    0 => Float32x3, 1 => Float32x3, 2 => Float32x2, 3 => Float32x3
                ],
            }),
            Some(wgpu::VertexBufferLayout {
                array_stride: INSTANCE_STRIDE,
                step_mode: wgpu::VertexStepMode::Instance,
                attributes: &wgpu::vertex_attr_array![
                    4 => Float32x4, 5 => Float32x4, 6 => Float32x4, 11 => Float32x4,
                    7 => Float32x3, 8 => Float32x3, 9 => Float32x3, 10 => Float32x2, 12 => Float32x3,
                    13 => Float32x4, 14 => Float32x3
                ],
            }),
        ];
        // Completed lamps and their ordinary construction/preview geometry
        // share the same uploaded images. Implicit layouts are pipeline-local.
        let texture = device.create_bind_group_layout(&wgpu::BindGroupLayoutDescriptor {
            label: Some("unit texture"),
            entries: &[
                wgpu::BindGroupLayoutEntry {
                    binding: 0,
                    visibility: wgpu::ShaderStages::FRAGMENT,
                    ty: wgpu::BindingType::Texture {
                        sample_type: wgpu::TextureSampleType::Float { filterable: true },
                        view_dimension: wgpu::TextureViewDimension::D2,
                        multisampled: false,
                    },
                    count: None,
                },
                wgpu::BindGroupLayoutEntry {
                    binding: 1,
                    visibility: wgpu::ShaderStages::FRAGMENT,
                    ty: wgpu::BindingType::Sampler(wgpu::SamplerBindingType::Filtering),
                    count: None,
                },
            ],
        });
        let layout = device.create_pipeline_layout(&wgpu::PipelineLayoutDescriptor {
            label: Some("unit passes"),
            bind_group_layouts: &[Some(&texture)],
            ..Default::default()
        });
        enum Layer {
            Surface,
            Shadow,
            Opaque,
            Lamps,
        }
        let board = [Some(super::BOARD_VERTICES)];
        let make_pipeline = |label, vertex, fragment, layer| {
            let surface = matches!(layer, Layer::Surface);
            let blend = matches!(layer, Layer::Shadow | Layer::Lamps)
                .then_some(wgpu::BlendState::ALPHA_BLENDING);
            let stencil = if matches!(layer, Layer::Shadow) {
                // Only the first non-discarded, terrain-visible fragment
                // shades each sample. Keep its depth clear for the hull.
                let face = wgpu::StencilFaceState {
                    compare: wgpu::CompareFunction::Equal,
                    pass_op: wgpu::StencilOperation::IncrementClamp,
                    ..Default::default()
                };
                wgpu::StencilState {
                    front: face,
                    back: face,
                    read_mask: 1,
                    write_mask: 1,
                }
            } else {
                Default::default()
            };
            device.create_render_pipeline(&wgpu::RenderPipelineDescriptor {
                label: Some(label),
                layout: matches!(layer, Layer::Opaque | Layer::Lamps).then_some(&layout),
                vertex: wgpu::VertexState {
                    module: shader,
                    entry_point: Some(vertex),
                    compilation_options: Default::default(),
                    buffers: if surface { &board } else { &buffers },
                },
                fragment: Some(wgpu::FragmentState {
                    module: shader,
                    entry_point: Some(fragment),
                    compilation_options: Default::default(),
                    targets: &[Some(wgpu::ColorTargetState {
                        format,
                        blend,
                        write_mask: if surface {
                            wgpu::ColorWrites::empty()
                        } else {
                            wgpu::ColorWrites::ALL
                        },
                    })],
                }),
                primitive: Default::default(),
                depth_stencil: Some(wgpu::DepthStencilState {
                    format: DEPTH,
                    depth_write_enabled: Some(matches!(layer, Layer::Surface | Layer::Opaque)),
                    depth_compare: Some(wgpu::CompareFunction::Less),
                    stencil,
                    bias: Default::default(),
                }),
                multisample: wgpu::MultisampleState {
                    count: samples,
                    ..Default::default()
                },
                multiview_mask: None,
                cache: None,
            })
        };
        let srgb = format.has_srgb_suffix();
        let surface = make_pipeline(
            "terrain depth",
            "surface_vertex",
            "surface_depth",
            Layer::Surface,
        );
        let pipeline = make_pipeline(
            "unit mesh",
            "model_vertex",
            if srgb { "linear_color" } else { "encoded" },
            Layer::Opaque,
        );
        let lamps = make_pipeline(
            "unit light cards",
            "model_vertex",
            if srgb { "lamp_linear" } else { "lamp_encoded" },
            Layer::Lamps,
        );
        let shadow = make_pipeline(
            "unit ground shadow",
            "shadow_vertex",
            "shadow_color",
            Layer::Shadow,
        );
        let mut batches = Vec::new();
        let mut bytes = Vec::new();
        let mut offset = 0;
        let upload = |picture: &Picture| {
            Renderer::upload(
                device,
                queue,
                &pipeline,
                picture.size,
                &picture.pixels,
                super::TextureKind::Model,
            )
        };
        // Owners can share a set of damage images. The catalog holds every
        // Arc for this whole loop, so its address identifies one live set.
        let mut uploaded = BTreeMap::new();
        for model in models {
            let mut parts = Vec::new();
            for (index, (range, picture)) in model.batches.iter().enumerate() {
                let damage = model
                    .damage
                    .get(&index)
                    .filter(|frames| matches!(frames.len(), 1 | 3))
                    .map(|frames| {
                        let groups = uploaded
                            .entry(frames.as_ptr())
                            .or_insert_with(|| frames.iter().map(upload).collect());
                        Arc::clone(groups)
                    });
                parts.push(Part {
                    vertices: offset + range.start..offset + range.end,
                    lamp: picture.lamp,
                    intact: upload(picture),
                    damage,
                });
            }
            let ground = model
                .vertices
                .iter()
                .map(|v| v[2])
                .reduce(f32::min)
                .ok_or("empty unit mesh")?;
            let end = offset + u32::try_from(model.vertices.len())?;
            let roof = model.vertices.iter().map(|v| v[2]).fold(ground, f32::max);
            batches.push(Batch {
                ground,
                height: (roof - ground).max(f32::EPSILON),
                vertices: offset..end,
                parts,
            });
            bytes.extend(
                model
                    .vertices
                    .as_flattened()
                    .iter()
                    .flat_map(|n| n.to_ne_bytes()),
            );
            offset = end;
        }
        let size = u64::try_from(bytes.len())?;
        if size == 0 || size > device.limits().max_buffer_size {
            return Err("invalid model vertex buffer size".into());
        }
        let mesh = Renderer::buffer(device, size);
        queue.write_buffer(&mesh, 0, &bytes);
        Ok(Self {
            surface,
            pipeline,
            lamps,
            shadow,
            samples,
            srgb,
            batches,
            mesh,
            placement: Renderer::buffer(device, INSTANCE_STRIDE),
            portrait: Renderer::buffer(device, INSTANCE_STRIDE),
            depth: None,
        })
    }

    pub fn draw(
        &mut self,
        device: &wgpu::Device,
        queue: &wgpu::Queue,
        encoder: &mut wgpu::CommandEncoder,
        view: &wgpu::TextureView,
        scene: Scene<'_>,
    ) -> Result<()> {
        let size = view.texture().size();
        let mut draws = Vec::new();
        let (buffer, light, perspective) = match scene {
            Scene::Board(p, _) => {
                if p.surface.start > p.surface.end || p.surface.end > p.split {
                    return Err("invalid terrain range".into());
                }
                draws.reserve(p.instances.len());
                let mut first = 0u32;
                for (&index, instances) in &p.instances {
                    let batch = self.batches.get(index).ok_or("missing model batch")?;
                    let end = first
                        .checked_add(u32::try_from(instances.len())?)
                        .ok_or("too many instances")?;
                    draws.push((batch, first..end, instances.as_slice()));
                    first = end;
                }
                (&mut self.placement, p.light, p.perspective)
            }
            Scene::Portrait(p) => {
                let batch = self.batches.get(p.index).ok_or("missing portrait batch")?;
                draws.push((batch, 0..1, std::slice::from_ref(&p.instance)));
                (&mut self.portrait, Default::default(), None)
            }
        };
        let [center, scale] =
            perspective.map_or([0.; 2], |[y, focal, height]| [y, height / (2. * focal)]);
        // The warm component falls from 0.65 in daylight to 0.25 at night.
        // Compensate for blending in linear space on sRGB attachments.
        let mut opacity = light.sun[0] * 0.5;
        if self.srgb {
            opacity = 1. - (1. - opacity).powf(2.2);
        }
        let mut bytes = Vec::new();
        for (batch, _, instances) in &draws {
            for instance in *instances {
                let mut ambient = light.ambient;
                let (tag, progress) = match instance.stage {
                    Stage::Complete => {
                        ambient[0] += instance.heat_glow;
                        (1., 1.)
                    }
                    Stage::Foliage => (4., 1.),
                    Stage::Preview => (2., 0.),
                    Stage::Constructing(fraction) => (3., fraction),
                };
                let sky = [light.direction, ambient, light.sun];
                let bounds = if perspective.is_some() {
                    crate::display::models::grounded_bounds(instance.bounds, batch.ground)
                } else {
                    instance.bounds
                };
                bytes.extend(
                    instance
                        .rect
                        .iter()
                        .chain(&instance.angles)
                        .chain(&bounds)
                        .chain(&instance.shadow)
                        .chain(sky.as_flattened())
                        .chain(&[batch.ground, opacity, tag, progress, batch.height])
                        .chain(&instance.signal)
                        .chain(&[center, scale, instance.depth_ratio])
                        .flat_map(|n| n.to_ne_bytes()),
                );
            }
        }
        let len = u64::try_from(bytes.len())?;
        if len > buffer.size() {
            if len > device.limits().max_buffer_size {
                return Err("model placements exceed buffer limit".into());
            }
            *buffer = Renderer::buffer(device, len);
        }
        queue.write_buffer(buffer, 0, &bytes);
        self.depth.take_if(|t| t.size() != size);
        let depth = self.depth.get_or_insert_with(|| {
            device.create_texture(&wgpu::TextureDescriptor {
                label: Some("unit depth"),
                size,
                mip_level_count: 1,
                sample_count: self.samples,
                dimension: wgpu::TextureDimension::D2,
                texture_binding_view_dimension: None,
                format: DEPTH,
                usage: wgpu::TextureUsages::RENDER_ATTACHMENT,
                view_formats: &[],
            })
        });
        let mut pass = encoder.begin_render_pass(&wgpu::RenderPassDescriptor {
            label: Some("units"),
            color_attachments: &[Some(wgpu::RenderPassColorAttachment {
                view,
                depth_slice: None,
                resolve_target: None,
                ops: wgpu::Operations {
                    load: wgpu::LoadOp::Load,
                    store: wgpu::StoreOp::Store,
                },
            })],
            depth_stencil_attachment: Some(wgpu::RenderPassDepthStencilAttachment {
                view: &depth.create_view(&Default::default()),
                depth_ops: Some(wgpu::Operations {
                    load: wgpu::LoadOp::Clear(1.),
                    store: wgpu::StoreOp::Discard,
                }),
                stencil_ops: Some(wgpu::Operations {
                    load: wgpu::LoadOp::Clear(0),
                    store: wgpu::StoreOp::Discard,
                }),
            }),
            ..Default::default()
        });
        if let Scene::Board(p, terrain) = scene
            && perspective.is_some()
            && !p.surface.is_empty()
        {
            let range = &p.surface;
            pass.set_pipeline(&self.surface);
            pass.set_vertex_buffer(0, terrain.slice(..));
            pass.draw(u32::try_from(range.start)?..u32::try_from(range.end)?, 0..1);
        }
        pass.set_vertex_buffer(0, self.mesh.slice(..));
        pass.set_vertex_buffer(1, buffer.slice(..));
        if let Scene::Portrait(p) = scene {
            let Some([x, y, w, h]) = scissor(p.clip, size) else {
                return Ok(());
            };
            pass.set_scissor_rect(x, y, w, h);
        } else {
            pass.set_pipeline(&self.shadow);
            pass.set_stencil_reference(0);
            for (batch, instances, _) in &draws {
                if batch.parts.iter().any(|part| part.lamp) {
                    for part in batch.parts.iter().filter(|p| !p.lamp) {
                        pass.draw(part.vertices.clone(), instances.clone());
                    }
                } else {
                    pass.draw(batch.vertices.clone(), instances.clone());
                }
            }
        }
        for (pipeline, lamps) in [(&self.pipeline, false), (&self.lamps, true)] {
            pass.set_pipeline(pipeline);
            for (batch, instances, placements) in &draws {
                for part in &batch.parts {
                    part.draw(&mut pass, lamps, instances, placements);
                }
            }
        }
        Ok(())
    }
}
