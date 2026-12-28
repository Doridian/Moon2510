//! One depth-tested pass between the map and the tactical overlay. The
//! vertex buffer is static; panning and zooming only change the placement.
use super::{Renderer, Result};
use crate::display::models::Model;
use std::ops::Range;
use wgpu::TextureFormat;

const DEPTH: TextureFormat = TextureFormat::Depth24Plus;

pub(super) struct Pass {
    pipeline: wgpu::RenderPipeline,
    batches: Vec<(Range<u32>, wgpu::BindGroup)>,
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
        model: &Model,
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
                        array_stride: 32,
                        step_mode: wgpu::VertexStepMode::Vertex,
                        attributes: &wgpu::vertex_attr_array![0 => Float32x3, 1 => Float32x3, 2 => Float32x2],
                    }),
                    Some(wgpu::VertexBufferLayout {
                        array_stride: 16,
                        step_mode: wgpu::VertexStepMode::Instance,
                        attributes: &wgpu::vertex_attr_array![3 => Float32x4],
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
        for (range, picture) in &model.batches {
            let texture = Renderer::upload(device, queue, &pipeline, picture.size, &picture.pixels);
            batches.push((range.clone(), texture));
        }
        let bytes = model
            .vertices
            .as_flattened()
            .iter()
            .flat_map(|n| n.to_ne_bytes())
            .collect::<Vec<_>>();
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
            placement: Renderer::buffer(device, 16),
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
        rect: [f32; 4],
    ) {
        queue.write_buffer(
            &self.placement,
            0,
            rect.map(f32::to_ne_bytes).as_flattened(),
        );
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
        for (range, texture) in &self.batches {
            pass.set_bind_group(0, texture, &[]);
            pass.draw(range.clone(), 0..1);
        }
    }
}
