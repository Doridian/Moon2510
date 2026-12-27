// The picture the game is drawn on, passes, and reading it back.
#include "vulkan.h"
#include "../../platform/error.h"
#include <algorithm>
#include <string.h>

namespace render {

// --- memory, buffers and images ---------------------------------------------------------

// Whether it worked. What fails while the game is drawn is the card lost, or as
// bad: what's there can't be trusted to be whole any more
bool VulkanDevice::good(VkResult result, const char *what)
{
    if (result == VK_SUCCESS)
        return true;
    if (!lost)
        platform::log_line("Vulkan: %s failed (%d)%s", what, (int)result,
                           result == VK_ERROR_DEVICE_LOST ? ": the card is lost" : "");
    lost = true;
    return false;
}

int VulkanDevice::memory_type(uint32_t allowed, VkMemoryPropertyFlags wanted)
{
    for (uint32_t i = 0; i < memories.memoryTypeCount; i++)
        if (allowed >> i & 1 && (memories.memoryTypes[i].propertyFlags & wanted) == wanted)
            return (int)i;
    return -1;
}

// One the program writes and reads directly
bool VulkanDevice::make_buffer(Buffer *buffer, VkDeviceSize size, VkBufferUsageFlags usage)
{
    *buffer = {};
    VkBufferCreateInfo make = {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, nullptr, 0, size, usage};
    if (vkCreateBuffer(device, &make, nullptr, &buffer->buffer) != VK_SUCCESS)
        return false;
    VkMemoryRequirements wanted;
    vkGetBufferMemoryRequirements(device, buffer->buffer, &wanted);
    // Read back from memory that's quick to read, where there is some
    const VkMemoryPropertyFlags plain = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    // and what's written once and drawn often in the card's own, where the program can write to it
    int type = usage & VK_BUFFER_USAGE_TRANSFER_DST_BIT
        ? memory_type(wanted.memoryTypeBits, plain | VK_MEMORY_PROPERTY_HOST_CACHED_BIT)
        : usage & VK_BUFFER_USAGE_INDEX_BUFFER_BIT
        ? memory_type(wanted.memoryTypeBits, plain | VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) : -1;
    if (type < 0)
        type = memory_type(wanted.memoryTypeBits, plain);
    VkMemoryAllocateInfo take = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, nullptr, wanted.size, (uint32_t)type};
    if (type < 0 || vkAllocateMemory(device, &take, nullptr, &buffer->memory) != VK_SUCCESS
        || vkBindBufferMemory(device, buffer->buffer, buffer->memory, 0) != VK_SUCCESS
        || vkMapMemory(device, buffer->memory, 0, VK_WHOLE_SIZE, 0, &buffer->mapped) != VK_SUCCESS) {
        drop_buffer(buffer);
        return false;
    }
    buffer->size = size;
    return true;
}

void VulkanDevice::drop_buffer(Buffer *buffer)
{
    vkDestroyBuffer(device, buffer->buffer, nullptr);
    vkFreeMemory(device, buffer->memory, nullptr);
    *buffer = {};
}

bool VulkanDevice::make_image(Image *image, Size size, int levels, VkFormat format, VkImageUsageFlags usage,
                              VkImageAspectFlags aspect, bool of_pool, int samples_a_pixel)
{
    *image = {};
    VkImageCreateInfo make = {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    make.imageType = VK_IMAGE_TYPE_2D;
    make.format = format;
    make.extent = {(uint32_t)size.width, (uint32_t)size.height, 1};
    make.mipLevels = (uint32_t)levels;
    make.arrayLayers = 1;
    make.samples = (VkSampleCountFlagBits)samples_a_pixel;
    make.tiling = VK_IMAGE_TILING_OPTIMAL;
    make.usage = usage;
    if (vkCreateImage(device, &make, nullptr, &image->image) != VK_SUCCESS)
        return false;
    VkMemoryRequirements wanted;
    vkGetImageMemoryRequirements(device, image->image, &wanted);
    int type = memory_type(wanted.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    VkResult bound = VK_ERROR_OUT_OF_DEVICE_MEMORY;
    if (type >= 0 && of_pool) {
        image->piece = pool.take(wanted, (uint32_t)type);
        if (image->piece.block)
            bound = vkBindImageMemory(device, image->image, image->piece.block->memory, image->piece.place);
    } else if (type >= 0) {
        VkMemoryAllocateInfo take = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, nullptr, wanted.size, (uint32_t)type};
        if (vkAllocateMemory(device, &take, nullptr, &image->memory) == VK_SUCCESS)
            bound = vkBindImageMemory(device, image->image, image->memory, 0);
    }
    VkImageViewCreateInfo view = {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    view.image = image->image;
    view.viewType = VK_IMAGE_VIEW_TYPE_2D;
    view.format = format;
    view.subresourceRange = {aspect, 0, (uint32_t)levels, 0, 1};
    if (bound != VK_SUCCESS || vkCreateImageView(device, &view, nullptr, &image->view) != VK_SUCCESS) {
        drop_image(image);
        return false;
    }
    return true;
}

void VulkanDevice::drop_image(Image *image)
{
    vkDestroyImageView(device, image->view, nullptr);
    vkDestroyImage(device, image->image, nullptr);
    vkFreeMemory(device, image->memory, nullptr);
    if (image->piece.block)
        pool.give_back(image->piece);
    *image = {};
}

// --- what's given to the card -------------------------------------------------------------

// The card's clock, as all that was recorded before is done: what comes next is this
// part's. (The next draws may have begun by then: a part's time is what it adds)
void VulkanDevice::stamp_time(Submission *submission, Part part)
{
    if (!submission->times || submission->parts.size() == STAMPS)
        return;
    vkCmdWriteTimestamp2(submission->commands, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, submission->times,
                         (uint32_t)submission->parts.size());
    submission->parts.push_back(part);
}

void VulkanDevice::take_times(Submission *submission)
{
    uint64_t at[STAMPS];
    uint32_t count = (uint32_t)submission->parts.size();
    if (count > 1 && vkGetQueryPoolResults(device, submission->times, 0, count, count * sizeof *at, at, sizeof *at,
                                           VK_QUERY_RESULT_64_BIT) == VK_SUCCESS) {
        double by_part[FRAME_PARTS] = {};
        for (uint32_t i = 0; i + 1 < count; i++)
            by_part[(int)submission->parts[i]] += (double)(at[i + 1] - at[i]) * properties.limits.timestampPeriod / 1e6;
        times_of_card(by_part);
    }
    submission->parts.clear();
}

void VulkanDevice::finish(Submission *submission)
{
    take_times(submission);
    for (Buffer &buffer : submission->uploads)
        drop_buffer(&buffer);
    submission->uploads.clear();
    for (uint32_t texture : submission->textures)
        drop_texture(texture);
    submission->textures.clear();
    for (uint32_t model : submission->models)
        drop_model(model);
    submission->models.clear();
    submission->given = false;
}

Submission *VulkanDevice::start_submission()
{
    if (lost)
        return nullptr;
    last_submission = (last_submission + 1) % SUBMISSIONS;
    Submission *next = &submissions[last_submission];
    if (next->given) {
        Timed timed(Part::Waiting);
        if (!good(vkWaitForFences(device, 1, &next->done, VK_TRUE, UINT64_MAX), "waiting for the card"))
            return nullptr;
    }
    finish(next);
    VkCommandBufferBeginInfo begin = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    if (!good(vkResetCommandPool(device, next->pool, 0), "starting anew")
        || !good(vkBeginCommandBuffer(next->commands, &begin), "starting to record"))
        return nullptr;
    return next;
}

bool VulkanDevice::end_submission(Submission *submission, VkSemaphore wait, VkSemaphore signal)
{
    if (!good(vkEndCommandBuffer(submission->commands), "recording")
        || !good(vkResetFences(device, 1, &submission->done), "starting anew"))
        return false;
    VkCommandBufferSubmitInfo commands = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO};
    commands.commandBuffer = submission->commands;
    VkSemaphoreSubmitInfo before = {VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO};
    before.semaphore = wait;
    before.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSemaphoreSubmitInfo after = {VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO};
    after.semaphore = signal;
    after.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    VkSubmitInfo2 all = {VK_STRUCTURE_TYPE_SUBMIT_INFO_2};
    all.commandBufferInfoCount = 1;
    all.pCommandBufferInfos = &commands;
    all.waitSemaphoreInfoCount = wait != VK_NULL_HANDLE;
    all.pWaitSemaphoreInfos = &before;
    all.signalSemaphoreInfoCount = signal != VK_NULL_HANDLE;
    all.pSignalSemaphoreInfos = &after;
    if (!good(vkQueueSubmit2(queue, 1, &all, submission->done), "giving the card its work"))
        return false;
    submission->given = true;
    // (what was let go of may still have been drawn with in this one)
    submission->textures.insert(submission->textures.end(), waiting_textures.begin(), waiting_textures.end());
    waiting_textures.clear();
    submission->models.insert(submission->models.end(), waiting_models.begin(), waiting_models.end());
    waiting_models.clear();
    return true;
}

void VulkanDevice::wait()
{
    if (lost || !good(vkDeviceWaitIdle(device), "waiting for the card"))
        return;
    for (Submission &one : submissions)
        finish(&one);
}

void VulkanDevice::change(VkCommandBuffer commands, Image *image, VkImageAspectFlags aspect, VkImageLayout from,
                          VkImageLayout to, VkPipelineStageFlags2 after, VkAccessFlags2 written,
                          VkPipelineStageFlags2 before, VkAccessFlags2 used, int levels)
{
    VkImageMemoryBarrier2 one = {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
    one.srcStageMask = after;
    one.srcAccessMask = written;
    one.dstStageMask = before;
    one.dstAccessMask = used;
    one.oldLayout = from;
    one.newLayout = to;
    one.srcQueueFamilyIndex = one.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    one.image = image->image;
    one.subresourceRange = {aspect, 0, (uint32_t)levels, 0, 1};
    VkDependencyInfo all = {VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    all.imageMemoryBarrierCount = 1;
    all.pImageMemoryBarriers = &one;
    vkCmdPipelineBarrier2(commands, &all);
}

void VulkanDevice::change_picture(VkCommandBuffer commands, VkImageLayout to, VkPipelineStageFlags2 before,
                                  VkAccessFlags2 used)
{
    change(commands, &picture, VK_IMAGE_ASPECT_COLOR_BIT, picture_is, to, picture_after, picture_written, before,
           used);
    picture_is = to;
    picture_after = before;
    picture_written = used & VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
}

// --- the picture ----------------------------------------------------------------------------

// What passes draw on: the depth, and the samples if a pixel has several. The
// picture is what they come to, after each pass
bool VulkanDevice::make_attachments(Size size)
{
    drop_image(&samples);
    drop_image(&depth);
    return make_image(&depth, size, 1, depth_format, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
                      VK_IMAGE_ASPECT_DEPTH_BIT, false, has.samples)
        && (has.samples == 1
            || make_image(&samples, size, 1, PICTURE_FORMAT, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
                          VK_IMAGE_ASPECT_COLOR_BIT, false, has.samples));
}

bool VulkanDevice::make_picture(Size size, Quality quality)
{
    wait();
    if (lost)
        return false;
    drop_image(&picture);
    drop_image(&shapes);
    drop_buffer(&read_back);
    picture_size = size;
    picture_is = VK_IMAGE_LAYOUT_UNDEFINED;
    picture_after = picture_written = 0;
    depth_made = false;
    if ((uint32_t)size.width > properties.limits.maxImageDimension2D
        || (uint32_t)size.height > properties.limits.maxImageDimension2D
        || !make_image(&picture, size, 1, PICTURE_FORMAT,
                       VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT
                       | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT, false)
        || !take_quality(quality))
        return false;
    // Without the room for them, fewer samples
    while (!make_attachments(size)) {
        if (has.samples == 1 || !take_quality({has.samples / 2, has.anisotropy}))
            return false;
    }
    VkDescriptorImageInfo is = {VK_NULL_HANDLE, picture.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkWriteDescriptorSet write = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, picture_set, 0, 0, 1,
                                  VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, &is, nullptr, nullptr};
    vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
    return true;
}

// The shaders' numbers that whole draws have in common (scene.vert, water.frag)
struct Common {
    float to_screen[4];
    float fog_colour[4];
    WaterLook water;                    // if the draws have one
};

// Whether a draw needs another Common than the one before it
static bool differs(const Draw &draw, const Draw &before)
{
    return memcmp(draw.fog_colour, before.fog_colour, sizeof draw.fog_colour) != 0 || (draw.water && draw.water != before.water);
}

// A buffer of this submission's made larger if what comes is. What was in it is gone
bool VulkanDevice::grow(Buffer *buffer, VkDeviceSize size, VkBufferUsageFlags usage)
{
    if (size <= buffer->size)
        return true;
    drop_buffer(buffer);
    return good(make_buffer(buffer, size + size / 2, usage) ? VK_SUCCESS : VK_ERROR_OUT_OF_HOST_MEMORY,
                "making a buffer");
}

// Where the pass's models are and what light falls there, for their shader
bool VulkanDevice::give_models(Submission *submission, const Pass &pass)
{
    if (!pass.place_count)
        return true;
    const struct { Buffer *to; const void *from; VkDeviceSize bytes; } parts[] = {
        {&submission->scenes, pass.scenes, pass.scene_count * sizeof *pass.scenes},
        {&submission->places, pass.places, pass.place_count * sizeof *pass.places},
        {&submission->cells, pass.cells, pass.cell_count * sizeof *pass.cells},
    };
    for (uint32_t i = 0; i < 3; i++) {
        VkDeviceSize had = parts[i].to->size;
        if (!grow(parts[i].to, parts[i].bytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT))
            return false;
        memcpy(parts[i].to->mapped, parts[i].from, parts[i].bytes);
        if (parts[i].to->size == had)
            continue;                   // (a new one may have the old one's handle, so that doesn't tell)
        VkDescriptorBufferInfo is = {parts[i].to->buffer, 0, VK_WHOLE_SIZE};
        VkWriteDescriptorSet write = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, submission->models_set, i, 0,
                                      1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, nullptr, &is, nullptr};
        vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
    }
    return true;
}

uint32_t VulkanDevice::make_model(const ModelCorner *corners, uint32_t corner_count, const uint32_t *indices,
                                  uint32_t index_count)
{
    const VkDeviceSize BLOCK = 4 << 20, CORNER = sizeof(ModelCorner);       // (indices fit in between corners)
    VkDeviceSize bytes = corner_count * CORNER + (index_count * sizeof *indices + CORNER - 1) / CORNER * CORNER;
    uint32_t block = 0;
    while (block < model_blocks.size() && model_blocks[block].buffer.size - model_blocks[block].buffer.used < bytes)
        block++;
    if (block == model_blocks.size()) {
        ModelBlock made = {};
        if (!make_buffer(&made.buffer, std::max(BLOCK, bytes),
                         VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT))
            return 0;
        model_blocks.push_back(made);
    }
    Buffer &buffer = model_blocks[block].buffer;
    VkDeviceSize place = buffer.used + corner_count * CORNER;
    memcpy((char *)buffer.mapped + buffer.used, corners, corner_count * CORNER);
    memcpy((char *)buffer.mapped + place, indices, index_count * sizeof *indices);
    Model model = {block, (uint32_t)(place / sizeof *indices), index_count, (int32_t)(buffer.used / CORNER)};
    buffer.used += bytes;
    model_blocks[block].models++;
    if (free_models.empty()) {
        models.push_back(model);
        return (uint32_t)models.size();
    }
    uint32_t name = free_models.back();
    free_models.pop_back();
    models[name - 1] = model;
    return name;
}

void VulkanDevice::drop_model(uint32_t model)
{
    ModelBlock &block = model_blocks[models[model - 1].block];
    if (!--block.models)
        block.buffer.used = 0;
    free_models.push_back(model);
}

bool VulkanDevice::draw(const Pass &pass)
{
    Submission *submission = start_submission();
    if (!submission)
        return false;
    // How many times the fog's colour or the water changes: a Common for each
    uint32_t commons = 1;
    for (uint32_t i = 1; i < pass.draw_count; i++)
        commons += differs(pass.draws[i], pass.draws[i - 1]);
    const VkDeviceSize apart = std::max<VkDeviceSize>(1, properties.limits.minUniformBufferOffsetAlignment);
    const VkDeviceSize step = (sizeof(Common) + apart - 1) / apart * apart;
    VkDeviceSize vertices = pass.vertex_count * sizeof(Vertex);
    VkDeviceSize common_had = submission->common.size;
    if (!grow(&submission->vertices, std::max<VkDeviceSize>(vertices, 1 << 16), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT)
        || !grow(&submission->common, commons * step, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT)
        || !give_models(submission, pass))
        return false;
    if (submission->common.size != common_had) {
        VkDescriptorBufferInfo is = {submission->common.buffer, 0, sizeof(Common)};
        VkWriteDescriptorSet write = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, submission->common_set, 0, 0,
                                      1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, nullptr, &is, nullptr};
        vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
    }
    if (vertices)
        memcpy(submission->vertices.mapped, pass.vertices, vertices);

    VkCommandBuffer commands = submission->commands;
    if (submission->times)
        vkCmdResetQueryPool(commands, submission->times, 0, STAMPS);
    stamp_time(submission, Part::Giving);
    record_uploads(commands);
    submission->uploads.swap(waiting_buffers);
    bool has_shapes = false;
    if (pass.shape_view_count) {
        stamp_time(submission, Part::Underground);
        has_shapes = draw_shapes(submission, pass);
        stamp_time(submission, Part::Giving);
    }
    change_picture(commands, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                   VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                   VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    const VkPipelineStageFlags2 colours = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
    const VkImageLayout colour_layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    if (samples.image)
        change(commands, &samples, VK_IMAGE_ASPECT_COLOR_BIT, depth_made ? colour_layout : VK_IMAGE_LAYOUT_UNDEFINED,
               colour_layout, colours, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, colours,
               VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    const VkPipelineStageFlags2 tests = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT
        | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
    const VkImageLayout depth_layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    change(commands, &depth, depth_aspect, depth_made ? depth_layout : VK_IMAGE_LAYOUT_UNDEFINED, depth_layout, tests,
           VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, tests,
           VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT);

    VkRenderingAttachmentInfo colour = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView = samples.image ? samples.view : picture.view;
    colour.imageLayout = colour_layout;
    if (samples.image) {
        colour.resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT;
        colour.resolveImageView = picture.view;
        colour.resolveImageLayout = colour_layout;
    }
    colour.loadOp = pass.clear_colour || (samples.image && !depth_made) ? VK_ATTACHMENT_LOAD_OP_CLEAR
        : VK_ATTACHMENT_LOAD_OP_LOAD;
    colour.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    if (pass.clear_colour)
        for (int i = 0; i < 4; i++)
            colour.clearValue.color.float32[i] = std::min(std::max(pass.clear_colour[i], 0.0f), 1.0f);
    VkRenderingAttachmentInfo depths = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    depths.imageView = depth.view;
    depths.imageLayout = depth_layout;
    depths.loadOp = pass.clears_depth || !depth_made ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD;
    depths.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    depths.clearValue.depthStencil.depth = 1.0f;
    depth_made = true;
    VkRect2D whole = {{0, 0}, {(uint32_t)picture_size.width, (uint32_t)picture_size.height}};
    VkRenderingInfo about = {VK_STRUCTURE_TYPE_RENDERING_INFO};
    about.renderArea = whole;
    about.layerCount = 1;
    about.colorAttachmentCount = 1;
    about.pColorAttachments = &colour;
    about.pDepthAttachment = &depths;
    vkCmdBeginRendering(commands, &about);
    VkViewport view = {0, 0, (float)picture_size.width, (float)picture_size.height, 0, 1};
    vkCmdSetViewport(commands, 0, 1, &view);
    vkCmdSetScissor(commands, 0, 1, &whole);
    if (pass.place_count)
        vkCmdBindDescriptorSets(commands, VK_PIPELINE_BIND_POINT_GRAPHICS, models_layout, 3, 1,
                                &submission->models_set, 0, nullptr);
    VkBuffer corners = VK_NULL_HANDLE;

    VkPipeline pipeline = VK_NULL_HANDLE;
    VkDescriptorSet texture = VK_NULL_HANDLE, sampling = VK_NULL_HANDLE;
    uint32_t place = 0;
    for (uint32_t i = 0; i < pass.draw_count; i++) {
        const Draw &draw = pass.draws[i];
        const Look &look = draw.look;
        if (submission->times && (!i || draw.part != pass.draws[i - 1].part))
            stamp_time(submission, draw.part);
        VkPipeline wanted = draw.lays_shapes ? shapes_laid : draw.water ? waters[look.writes_depth]
            : (draw.model ? model_looks : looks)[(int)look.blend * 4 + look.tests_depth * 2 + look.writes_depth];
        if (wanted != pipeline)
            vkCmdBindPipeline(commands, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline = wanted);
        VkDescriptorSet its = draw.lays_shapes ? shapes_set : textures[(draw.texture ? draw.texture : white) - 1].set;
        if (its != texture)
            vkCmdBindDescriptorSets(commands, VK_PIPELINE_BIND_POINT_GRAPHICS, scene_layout, 0, 1, &(texture = its), 0,
                                    nullptr);
        VkDescriptorSet sampler = sampler_sets[look.repeats * 2 + look.smooth];
        if (sampler != sampling)
            vkCmdBindDescriptorSets(commands, VK_PIPELINE_BIND_POINT_GRAPHICS, scene_layout, 1, 1,
                                    &(sampling = sampler), 0, nullptr);
        if (!i || differs(draw, pass.draws[i - 1])) {
            // The picture's first row is the lowest: an edge on the middle of a row
            // is then given to the same one of the two beside it as by OpenGL,
            // whose windows count from below
            Common common = {{pass.scale[0], pass.scale[1], pass.offset[0], pass.offset[1]},
                             {draw.fog_colour[0], draw.fog_colour[1], draw.fog_colour[2], 1},
                             draw.water ? pass.waters[draw.water - 1] : WaterLook{}};
            memcpy((char *)submission->common.mapped + place, &common, sizeof common);
            vkCmdBindDescriptorSets(commands, VK_PIPELINE_BIND_POINT_GRAPHICS, scene_layout, 2, 1,
                                    &submission->common_set, 1, &place);
            place += (uint32_t)step;
        }
        VkBuffer its_corners = draw.model ? model_blocks[models[draw.model - 1].block].buffer.buffer
            : submission->vertices.buffer;
        if (its_corners != corners) {
            VkDeviceSize start = 0;
            vkCmdBindVertexBuffers(commands, 0, 1, &(corners = its_corners), &start);
            if (draw.model)
                vkCmdBindIndexBuffer(commands, corners, 0, VK_INDEX_TYPE_UINT32);
        }
        if (draw.lays_shapes && !has_shapes)
            continue;
        if (draw.model) {
            const Model &model = models[draw.model - 1];
            vkCmdDrawIndexed(commands, model.index_count, draw.count, model.first_index, model.first_corner, draw.first);
        } else {
            vkCmdDraw(commands, draw.count, 1, draw.first, 0);
        }
    }
    vkCmdEndRendering(commands);
    stamp_time(submission, Part::Rest);
    return end_submission(submission, VK_NULL_HANDLE, VK_NULL_HANDLE);
}

bool VulkanDevice::read(int left, int top, Size size, uint32_t *pixels)
{
    VkDeviceSize bytes = (VkDeviceSize)size.width * size.height * 4;
    if (left < 0 || top < 0 || size.width <= 0 || size.height <= 0 || left + size.width > picture_size.width
        || top + size.height > picture_size.height || picture_is == VK_IMAGE_LAYOUT_UNDEFINED) {
        memset(pixels, 0, bytes);
        return !lost;
    }
    Submission *submission = start_submission();
    if (!submission)
        return false;
    if (read_back.size < bytes) {
        wait();
        drop_buffer(&read_back);
        if (!good(make_buffer(&read_back, bytes, VK_BUFFER_USAGE_TRANSFER_DST_BIT) ? VK_SUCCESS
                  : VK_ERROR_OUT_OF_HOST_MEMORY, "making a buffer"))
            return false;
    }
    change_picture(submission->commands, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_COPY_BIT,
                   VK_ACCESS_2_TRANSFER_READ_BIT);
    VkBufferImageCopy part = {};
    part.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    part.imageOffset = {left, picture_size.height - top - size.height, 0};
    part.imageExtent = {(uint32_t)size.width, (uint32_t)size.height, 1};
    vkCmdCopyImageToBuffer(submission->commands, picture.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                           read_back.buffer, 1, &part);
    VkMemoryBarrier2 for_us = {VK_STRUCTURE_TYPE_MEMORY_BARRIER_2, nullptr, VK_PIPELINE_STAGE_2_COPY_BIT,
                               VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_HOST_BIT,
                               VK_ACCESS_2_HOST_READ_BIT};
    VkDependencyInfo all = {VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    all.memoryBarrierCount = 1;
    all.pMemoryBarriers = &for_us;
    vkCmdPipelineBarrier2(submission->commands, &all);
    if (!end_submission(submission, VK_NULL_HANDLE, VK_NULL_HANDLE)
        || !good(vkWaitForFences(device, 1, &submission->done, VK_TRUE, UINT64_MAX), "waiting for the card"))
        return false;
    // (the picture's first row is the lowest)
    const uint32_t *row = (const uint32_t *)read_back.mapped;
    for (int y = size.height - 1; y >= 0; y--, row += size.width)
        memcpy(pixels + (size_t)y * size.width, row, size.width * sizeof *pixels);
    return true;
}

}
