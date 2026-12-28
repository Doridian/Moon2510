//! One depth-tested pass between the map and the tactical overlay. The
//! vertex buffer is static; panning and zooming only change the placement.
use super::{Renderer, Result};
use crate::display::models::{Model, Placements};
use std::ops::Range;
use wgpu::TextureFormat;

const DEPTH: TextureFormat = TextureFormat::Depth24Plus;

pub(super) struct Pass {
    pipeline: wgpu::RenderPipeline,
    batches: Vec<Vec<(Range<u32>, wgpu::BindGroup)>>,
    mesh: wgpu::Buffer,
    placement: wgpu::Buffer,
    depth: Option<wgpu::Texture>,
}

impl Pass {
    pub fn new(
        device: &wgpu::Device,
        queue: &wgpu::Queue,
        format: TextureFormat,
        shader: &wgpu::ShaderModule,
        models: &[Model],
    ) -> Result<Self> {
        let pipeline = device.create_render_pipeline(&wgpu::RenderPipelineDescriptor {
            label: Some("unit mesh"),
            layout: None,
            vertex: wgpu::VertexState {
                module: shader,
                entry_point: Some("model_vertex"),
                compilation_options: Default::default(),
                buffers: &[
                    Some(wgpu::VertexBufferLayout {
                        array_stride: 44,
                        step_mode: wgpu::VertexStepMode::Vertex,
                        attributes: &wgpu::vertex_attr_array![0 => Float32x3, 1 => Float32x3, 2 => Float32x2, 3 => Float32x3],
                    }),
                    Some(wgpu::VertexBufferLayout {
                        array_stride: 84,
                        step_mode: wgpu::VertexStepMode::Instance,
                        attributes: &wgpu::vertex_attr_array![4 => Float32x4, 5 => Float32x4, 6 => Float32x4, 7 => Float32x3, 8 => Float32x3, 9 => Float32x3],
                    }),
                ],
            },
            fragment: Some(wgpu::FragmentState {
                module: shader,
                entry_point: Some(if format.has_srgb_suffix() {"linear_color"} else {"encoded"}),
                compilation_options: Default::default(),
                targets: &[Some(wgpu::ColorTargetState {
                    format,
                    blend: None,
                    write_mask: wgpu::ColorWrites::ALL,
                })],
            }),
            primitive: Default::default(),
            depth_stencil: Some(wgpu::DepthStencilState {
                format: DEPTH,
                depth_write_enabled: Some(true),
                depth_compare: Some(wgpu::CompareFunction::Less),
                stencil: Default::default(),
                bias: Default::default(),
            }),
            multisample: Default::default(),
            multiview_mask: None,
            cache: None,
        });
        let mut batches = Vec::new();
        let mut bytes = Vec::new();
        let mut offset = 0;
        for model in models {
            let mut parts = Vec::new();
            for (range, picture) in &model.batches {
                let texture =
                    Renderer::upload(device, queue, &pipeline, picture.size, &picture.pixels);
                parts.push((offset + range.start..offset + range.end, texture));
            }
            batches.push(parts);
            bytes.extend(
                model
                    .vertices
                    .as_flattened()
                    .iter()
                    .flat_map(|n| n.to_ne_bytes()),
            );
            offset += u32::try_from(model.vertices.len())?;
        }
        let size = u64::try_from(bytes.len())?;
        if size == 0 || size > device.limits().max_buffer_size {
            return Err("invalid model vertex buffer size".into());
        }
        let mesh = Renderer::buffer(device, size);
        queue.write_buffer(&mesh, 0, &bytes);
        Ok(Self {
            pipeline,
            batches,
            mesh,
            placement: Renderer::buffer(device, 84),
            depth: None,
        })
    }

    pub fn draw(
        &mut self,
        device: &wgpu::Device,
        queue: &wgpu::Queue,
        encoder: &mut wgpu::CommandEncoder,
        view: &wgpu::TextureView,
        size: wgpu::Extent3d,
        placements: &Placements,
    ) -> Result<()> {
        let light = placements.light;
        let sky = [light.direction, light.ambient, light.sun];
        let bytes = placements
            .instances
            .values()
            .flatten()
            .flat_map(|instance| instance.iter().chain(sky.as_flattened()))
            .flat_map(|n| n.to_ne_bytes())
            .collect::<Vec<_>>();
        let len = u64::try_from(bytes.len())?;
        if len > self.placement.size() {
            if len > device.limits().max_buffer_size {
                return Err("model placements exceed buffer limit".into());
            }
            self.placement = Renderer::buffer(device, len);
        }
        queue.write_buffer(&self.placement, 0, &bytes);
        self.depth.take_if(|t| t.size() != size);
        let depth = self.depth.get_or_insert_with(|| {
            device.create_texture(&wgpu::TextureDescriptor {
                label: Some("unit depth"),
                size,
                mip_level_count: 1,
                sample_count: 1,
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
                stencil_ops: None,
            }),
            ..Default::default()
        });
        pass.set_pipeline(&self.pipeline);
        pass.set_vertex_buffer(0, self.mesh.slice(..));
        pass.set_vertex_buffer(1, self.placement.slice(..));
        let mut first = 0;
        for (index, instances) in &placements.instances {
            let end = first + u32::try_from(instances.len())?;
            for (range, texture) in self.batches.get(*index).ok_or("missing model batch")? {
                pass.set_bind_group(0, texture, &[]);
                pass.draw(range.clone(), first..end);
            }
            first = end;
        }
        Ok(())
    }
}
