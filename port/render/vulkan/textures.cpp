// Textures: made once, with their pixels copied before the next pass, and gone
// when the card has done all that was drawn with them.
#include "vulkan.h"
#include <algorithm>
#include <string.h>

namespace render {

static const VkFormat FORMAT = VK_FORMAT_R8G8B8A8_UNORM;

bool VulkanDevice::take_set(Texture *texture)
{
    VkDescriptorSetAllocateInfo take = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, nullptr, VK_NULL_HANDLE, 1,
                                        &picture_layout};
    for (int tries = 0; tries < 2; tries++) {
        // The last pool has the most room
        for (size_t i = texture_pools.size(); i-- > 0;) {
            take.descriptorPool = texture->pool = texture_pools[i];
            if (vkAllocateDescriptorSets(device, &take, &texture->set) == VK_SUCCESS)
                return true;
        }
        const uint32_t MANY = 1024;
        VkDescriptorPoolSize size = {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, MANY};
        VkDescriptorPoolCreateInfo make = {VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        make.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
        make.maxSets = MANY;
        make.poolSizeCount = 1;
        make.pPoolSizes = &size;
        VkDescriptorPool made;
        if (vkCreateDescriptorPool(device, &make, nullptr, &made) != VK_SUCCESS)
            return false;
        texture_pools.push_back(made);
    }
    return false;
}

uint32_t VulkanDevice::make_texture(Size size, int levels, const uint32_t *pixels)
{
    if (lost || size.width <= 0 || size.height <= 0 || levels <= 0)
        return 0;
    VkDeviceSize bytes = 0;
    for (int i = 0; i < levels; i++)
        bytes += (VkDeviceSize)std::max(size.width >> i, 1) * std::max(size.height >> i, 1) * 4;
    Texture texture = {};
    if (!make_image(&texture.image, size, levels, FORMAT, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
                    VK_IMAGE_ASPECT_COLOR_BIT, true))
        return 0;
    if (!take_set(&texture)) {
        drop_image(&texture.image);
        return 0;
    }
    if (!upload(&texture, size, levels, pixels, bytes)) {
        vkFreeDescriptorSets(device, texture.pool, 1, &texture.set);
        drop_image(&texture.image);
        return 0;
    }
    VkDescriptorImageInfo is = {VK_NULL_HANDLE, texture.image.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkWriteDescriptorSet write = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, texture.set, 0, 0, 1,
                                  VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, &is, nullptr, nullptr};
    vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
    if (free_names.empty()) {
        textures.push_back(texture);
        return (uint32_t)textures.size();
    }
    uint32_t name = free_names.back();
    free_names.pop_back();
    textures[name - 1] = texture;
    return name;
}

void VulkanDevice::let_go_texture(uint32_t texture)
{
    if (texture && texture <= textures.size())
        waiting_textures.push_back(texture);
}

void VulkanDevice::free_textures()
{
    // They go with a submission; one of nothing but copies does
    Submission *submission = start_submission();
    if (!submission)
        return;
    record_uploads(submission->commands);
    submission->uploads.swap(waiting_buffers);
    if (end_submission(submission, VK_NULL_HANDLE, VK_NULL_HANDLE))
        wait();
}

// Only once nothing draws with it any more
void VulkanDevice::drop_texture(uint32_t name)
{
    Texture *texture = &textures[name - 1];
    if (!texture->image.image)
        return;
    vkFreeDescriptorSets(device, texture->pool, 1, &texture->set);
    drop_image(&texture->image);
    *texture = {};
    free_names.push_back(name);
}

// Its pixels into a buffer that many share, to be copied before the next pass
bool VulkanDevice::upload(Texture *texture, Size size, int levels, const uint32_t *pixels, VkDeviceSize bytes)
{
    if (waiting_buffers.empty() || waiting_buffers.back().used + bytes > waiting_buffers.back().size) {
        Buffer made;
        if (!make_buffer(&made, std::max<VkDeviceSize>(bytes, 4 << 20), VK_BUFFER_USAGE_TRANSFER_SRC_BIT))
            return false;
        waiting_buffers.push_back(made);
    }
    Buffer &buffer = waiting_buffers.back();
    memcpy((char *)buffer.mapped + buffer.used, pixels, bytes);
    waiting.push_back({buffer.buffer, texture->image.image, size, levels, buffer.used});
    buffer.used += (bytes + 15) / 16 * 16;
    return true;
}

void VulkanDevice::record_uploads(VkCommandBuffer commands)
{
    if (waiting.empty())
        return;
    std::vector<VkImageMemoryBarrier2> changes(waiting.size());
    VkDependencyInfo all = {VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    all.imageMemoryBarrierCount = (uint32_t)changes.size();
    all.pImageMemoryBarriers = changes.data();
    for (size_t i = 0; i < waiting.size(); i++) {
        VkImageMemoryBarrier2 &one = changes[i];
        one = {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
        one.dstStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
        one.dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        one.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        one.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        one.srcQueueFamilyIndex = one.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        one.image = waiting[i].image;
        one.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, (uint32_t)waiting[i].levels, 0, 1};
    }
    vkCmdPipelineBarrier2(commands, &all);
    std::vector<VkBufferImageCopy> parts;
    for (const Upload &one : waiting) {
        parts.clear();
        VkDeviceSize place = one.place;
        for (int level = 0; level < one.levels; level++) {
            uint32_t width = (uint32_t)std::max(one.size.width >> level, 1);
            uint32_t height = (uint32_t)std::max(one.size.height >> level, 1);
            VkBufferImageCopy part = {};
            part.bufferOffset = place;
            part.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, (uint32_t)level, 0, 1};
            part.imageExtent = {width, height, 1};
            parts.push_back(part);
            place += (VkDeviceSize)width * height * 4;
        }
        vkCmdCopyBufferToImage(commands, one.from, one.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               (uint32_t)parts.size(), parts.data());
    }
    for (VkImageMemoryBarrier2 &one : changes) {
        one.srcStageMask = one.dstStageMask;
        one.srcAccessMask = one.dstAccessMask;
        one.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
        one.dstAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
        one.oldLayout = one.newLayout;
        one.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    }
    vkCmdPipelineBarrier2(commands, &all);
    waiting.clear();
}

}
