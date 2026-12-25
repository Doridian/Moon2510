// The finished picture on the window, by a swapchain that's made again whenever
// the window has another size.
#include "vulkan.h"
#include <algorithm>

namespace render {

void VulkanDevice::drop_swapchain()
{
    for (VkImageView view : swapchain_views)
        vkDestroyImageView(device, view, nullptr);
    for (VkSemaphore one : swapchain_drawn)
        vkDestroySemaphore(device, one, nullptr);
    vkDestroySwapchainKHR(device, swapchain, nullptr);
    swapchain_views.clear();
    swapchain_drawn.clear();
    swapchain_images.clear();
    swapchain = VK_NULL_HANDLE;
    swapchain_size = {0, 0};
}

// False without the card lost: the window has no size just now
bool VulkanDevice::make_swapchain(Size window)
{
    wait();
    if (lost)
        return false;
    VkSurfaceCapabilitiesKHR can;
    VkResult asked = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(card, surface, &can);
    if (asked != VK_SUCCESS)
        return good(asked, "asking for the window's size");
    VkExtent2D size = can.currentExtent;
    if (size.width == 0xffffffff)       // it's what we say, under Wayland
        size = {std::min(std::max((uint32_t)std::max(window.width, 0), can.minImageExtent.width), can.maxImageExtent.width),
                std::min(std::max((uint32_t)std::max(window.height, 0), can.minImageExtent.height),
                         can.maxImageExtent.height)};
    drop_swapchain();
    if (!size.width || !size.height)
        return false;
    uint32_t count = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(card, surface, &count, nullptr);
    std::vector<VkSurfaceFormatKHR> formats(count);
    vkGetPhysicalDeviceSurfaceFormatsKHR(card, surface, &count, formats.data());
    // The picture's numbers are the screen's as they are: nothing is to convert them
    VkSurfaceFormatKHR format = {VK_FORMAT_UNDEFINED, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR};
    for (const auto &one : formats)
        if ((one.format == VK_FORMAT_B8G8R8A8_UNORM || one.format == VK_FORMAT_R8G8B8A8_UNORM)
            && one.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            format = one;
            break;
        }
    if (format.format == VK_FORMAT_UNDEFINED && !formats.empty())
        format = formats[0];
    VkSwapchainCreateInfoKHR make = {VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
    make.surface = surface;
    make.minImageCount = std::max(can.minImageCount, 3u);
    if (can.maxImageCount)
        make.minImageCount = std::min(make.minImageCount, can.maxImageCount);
    make.imageFormat = format.format;
    make.imageColorSpace = format.colorSpace;
    make.imageExtent = size;
    make.imageArrayLayers = 1;
    make.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    make.preTransform = can.currentTransform;
    make.compositeAlpha = can.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR
        ? VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR : VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR;
    make.presentMode = VK_PRESENT_MODE_FIFO_KHR;        // with the screen, as OpenGL's swap interval of 1
    make.clipped = VK_TRUE;
    if (!good(vkCreateSwapchainKHR(device, &make, nullptr, &swapchain), "making pictures for the window"))
        return false;
    swapchain_size = size;
    vkGetSwapchainImagesKHR(device, swapchain, &count, nullptr);
    swapchain_images.resize(count);
    vkGetSwapchainImagesKHR(device, swapchain, &count, swapchain_images.data());
    for (VkImage image : swapchain_images) {
        VkImageViewCreateInfo view = {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        view.image = image;
        view.viewType = VK_IMAGE_VIEW_TYPE_2D;
        view.format = format.format;
        view.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        VkSemaphoreCreateInfo semaphore = {VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        VkImageView made = VK_NULL_HANDLE;
        VkSemaphore drawn = VK_NULL_HANDLE;
        VkResult result = vkCreateImageView(device, &view, nullptr, &made);
        swapchain_views.push_back(made);
        if (result == VK_SUCCESS)
            result = vkCreateSemaphore(device, &semaphore, nullptr, &drawn);
        swapchain_drawn.push_back(drawn);
        if (!good(result, "making pictures for the window"))
            return false;
    }
    if (format.format != swapchain_format && !make_shown_pipeline(format.format))
        return good(VK_ERROR_UNKNOWN, "making the window's pipeline");
    swapchain_format = format.format;
    return true;
}

// As large as fits, in its own shape, in the middle (as platform/scaled.cpp does for OpenGL)
static VkViewport fitted(Size picture, VkExtent2D window)
{
    long long width = window.width, height = window.height;
    if (width * picture.height > height * picture.width)
        width = height * picture.width / picture.height;
    else
        height = width * picture.height / picture.width;
    return {(float)((window.width - width) / 2), (float)((window.height - height) / 2), (float)width, (float)height,
            0, 1};
}

bool VulkanDevice::show(Size window)
{
    if (picture_is == VK_IMAGE_LAYOUT_UNDEFINED || window.width <= 0 || window.height <= 0)
        return !lost;
    bool fits = swapchain && (int)swapchain_size.width == window.width && (int)swapchain_size.height == window.height;
    if (!fits && !make_swapchain(window))
        return !lost;
    Submission *submission = start_submission();
    if (!submission)
        return false;
    uint32_t image = 0;
    // A window that nobody sees may never have room for another picture: a second at most
    VkResult got = vkAcquireNextImageKHR(device, swapchain, 1000000000, submission->acquired, VK_NULL_HANDLE, &image);
    if (got == VK_ERROR_OUT_OF_DATE_KHR) {
        // Nothing waits for the semaphore, so it's as it was; another try with a new one
        if (!make_swapchain(window))
            return !lost;
        got = vkAcquireNextImageKHR(device, swapchain, 1000000000, submission->acquired, VK_NULL_HANDLE, &image);
        if (got == VK_ERROR_OUT_OF_DATE_KHR)
            return true;                // it's still changing: the next frame, then
    }
    if (got == VK_TIMEOUT || got == VK_NOT_READY)
        return true;
    if (got != VK_SUBOPTIMAL_KHR && !good(got, "getting a picture for the window"))
        return false;

    VkCommandBuffer commands = submission->commands;
    change_picture(commands, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                   VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    Image on = {};
    on.image = swapchain_images[image];
    const VkPipelineStageFlags2 output = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
    change(commands, &on, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
           VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, output, 0, output, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    VkRenderingAttachmentInfo colour = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView = swapchain_views[image];
    colour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colour.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    colour.clearValue.color.float32[3] = 1;
    VkRect2D whole = {{0, 0}, swapchain_size};
    VkRenderingInfo about = {VK_STRUCTURE_TYPE_RENDERING_INFO};
    about.renderArea = whole;
    about.layerCount = 1;
    about.colorAttachmentCount = 1;
    about.pColorAttachments = &colour;
    vkCmdBeginRendering(commands, &about);
    VkViewport view = fitted(picture_size, swapchain_size);
    vkCmdSetViewport(commands, 0, 1, &view);
    vkCmdSetScissor(commands, 0, 1, &whole);
    vkCmdBindPipeline(commands, VK_PIPELINE_BIND_POINT_GRAPHICS, shown);
    VkDescriptorSet sets[] = {picture_set, sampler_sets[SAMPLINGS]};
    vkCmdBindDescriptorSets(commands, VK_PIPELINE_BIND_POINT_GRAPHICS, shown_layout, 0, 2, sets, 0, nullptr);
    vkCmdDraw(commands, 3, 1, 0, 0);
    vkCmdEndRendering(commands);
    change(commands, &on, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
           VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, output, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, 0, 0);
    if (!end_submission(submission, submission->acquired, swapchain_drawn[image]))
        return false;
    VkPresentInfoKHR present = {VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
    present.waitSemaphoreCount = 1;
    present.pWaitSemaphores = &swapchain_drawn[image];
    present.swapchainCount = 1;
    present.pSwapchains = &swapchain;
    present.pImageIndices = &image;
    VkResult shown_as = vkQueuePresentKHR(queue, &present);
    if (shown_as == VK_ERROR_OUT_OF_DATE_KHR || shown_as == VK_SUBOPTIMAL_KHR) {
        swapchain_size = {0, 0};        // made again for the next
        return true;
    }
    return good(shown_as, "showing the picture");
}

}
