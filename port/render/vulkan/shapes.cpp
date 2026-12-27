// The picture of flat shapes (device.h's Shape), which the pass that has them lays on the
// game's. It's drawn anew for each such pass, and there's none until there's a shape.
#include "vulkan.h"
#include "../shaders/shaders.h"

namespace render {

bool VulkanDevice::make_shapes_pipeline()
{
    VkShaderModule vertex = make_shader(shape_vert, sizeof shape_vert);
    VkShaderModule fragment = make_shader(flat_frag, sizeof flat_frag);
    if (vertex && fragment)
        shape = make_pipeline(vertex, fragment, models_layout, nullptr, PICTURE_FORMAT, 1, true);
    vkDestroyShaderModule(device, vertex, nullptr);
    vkDestroyShaderModule(device, fragment, nullptr);
    return shape != VK_NULL_HANDLE;
}

// Once the submission has the pass's models, and before the pass is begun. Its first Common
// is where the numbers are that all of them have
bool VulkanDevice::draw_shapes(const Submission *submission, const Pass &pass)
{
    if (!shapes.image) {
        if (!make_image(&shapes, picture_size, 1, PICTURE_FORMAT,
                        VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_COLOR_BIT,
                        false))
            return false;
        VkDescriptorImageInfo is = {VK_NULL_HANDLE, shapes.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        VkWriteDescriptorSet write = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, shapes_set, 0, 0, 1,
                                      VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, &is, nullptr, nullptr};
        vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
    }
    VkCommandBuffer commands = submission->commands;
    // (what's in it is of no use any more, but an earlier pass may still be reading it)
    change(commands, &shapes, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
           VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, 0,
           VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    VkRenderingAttachmentInfo colour = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView = shapes.view;
    colour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colour.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    VkRenderingInfo about = {VK_STRUCTURE_TYPE_RENDERING_INFO};
    about.renderArea = {{0, 0}, {(uint32_t)picture_size.width, (uint32_t)picture_size.height}};
    about.layerCount = 1;
    about.colorAttachmentCount = 1;
    about.pColorAttachments = &colour;
    vkCmdBeginRendering(commands, &about);
    VkViewport view = {0, 0, (float)picture_size.width, (float)picture_size.height, 0, 1};
    vkCmdSetViewport(commands, 0, 1, &view);
    vkCmdBindPipeline(commands, VK_PIPELINE_BIND_POINT_GRAPHICS, shape);
    const VkDescriptorSet sets[] = {submission->common_set, submission->models_set};
    const uint32_t first_common = 0;
    vkCmdBindDescriptorSets(commands, VK_PIPELINE_BIND_POINT_GRAPHICS, models_layout, 2, 2, sets, 1, &first_common);
    VkBuffer corners = VK_NULL_HANDLE;
    for (uint32_t i = 0; i < pass.shape_view_count; i++) {
        const ShapeView &part = pass.shape_views[i];
        const VkRect2D place = {{part.left, part.bottom}, {(uint32_t)part.width, (uint32_t)part.height}};
        vkCmdSetScissor(commands, 0, 1, &place);
        if (i) {                        // it lies in one before it, whose shapes may be there
            const VkClearAttachment nothing = {VK_IMAGE_ASPECT_COLOR_BIT, 0, {}};
            const VkClearRect there = {place, 0, 1};
            vkCmdClearAttachments(commands, 1, &nothing, 1, &there);
        }
        for (uint32_t j = part.first; j < part.first + part.count; j++) {
            const Model &model = models[pass.shapes[j].model - 1];
            VkBuffer its_corners = model_blocks[model.block].buffer.buffer;
            if (its_corners != corners) {
                VkDeviceSize start = 0;
                vkCmdBindVertexBuffers(commands, 0, 1, &(corners = its_corners), &start);
                vkCmdBindIndexBuffer(commands, corners, 0, VK_INDEX_TYPE_UINT32);
            }
            vkCmdDrawIndexed(commands, model.index_count, 1, model.first_index, model.first_corner,
                             pass.shapes[j].place);
        }
    }
    vkCmdEndRendering(commands);
    change(commands, &shapes, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
           VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
           VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
           VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    return true;
}

}
