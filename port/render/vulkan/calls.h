// Vulkan's functions, looked up as the program runs: it starts without the
// library. Only what the device calls.
#ifndef MOON_RENDER_VULKAN_CALLS_H
#define MOON_RENDER_VULKAN_CALLS_H

#define VK_NO_PROTOTYPES
#include <vulkan/vulkan_core.h>

#define VULKAN_LIBRARY_CALLS(CALL) \
    CALL(vkCreateInstance) CALL(vkEnumerateInstanceExtensionProperties) \
    CALL(vkEnumerateInstanceLayerProperties) CALL(vkEnumerateInstanceVersion)

#define VULKAN_INSTANCE_CALLS(CALL) \
    CALL(vkDestroyInstance) CALL(vkEnumeratePhysicalDevices) CALL(vkGetPhysicalDeviceProperties2) \
    CALL(vkGetPhysicalDeviceFeatures2) CALL(vkGetPhysicalDeviceMemoryProperties) \
    CALL(vkGetPhysicalDeviceQueueFamilyProperties) CALL(vkGetPhysicalDeviceFormatProperties) \
    CALL(vkGetPhysicalDeviceToolProperties) \
    CALL(vkEnumerateDeviceExtensionProperties) CALL(vkCreateDevice) CALL(vkGetDeviceProcAddr) \
    CALL(vkDestroySurfaceKHR) CALL(vkGetPhysicalDeviceSurfaceSupportKHR) \
    CALL(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) CALL(vkGetPhysicalDeviceSurfaceFormatsKHR)

#define VULKAN_DEVICE_CALLS(CALL) \
    CALL(vkDestroyDevice) CALL(vkGetDeviceQueue) CALL(vkDeviceWaitIdle) CALL(vkQueueSubmit2) \
    CALL(vkCreateCommandPool) CALL(vkDestroyCommandPool) CALL(vkAllocateCommandBuffers) \
    CALL(vkResetCommandPool) CALL(vkBeginCommandBuffer) CALL(vkEndCommandBuffer) \
    CALL(vkCreateFence) CALL(vkDestroyFence) CALL(vkWaitForFences) CALL(vkResetFences) \
    CALL(vkCreateSemaphore) CALL(vkDestroySemaphore) \
    CALL(vkAllocateMemory) CALL(vkFreeMemory) CALL(vkMapMemory) \
    CALL(vkCreateBuffer) CALL(vkDestroyBuffer) CALL(vkGetBufferMemoryRequirements) CALL(vkBindBufferMemory) \
    CALL(vkCreateImage) CALL(vkDestroyImage) CALL(vkGetImageMemoryRequirements) CALL(vkBindImageMemory) \
    CALL(vkCreateImageView) CALL(vkDestroyImageView) CALL(vkCreateSampler) CALL(vkDestroySampler) \
    CALL(vkCreateShaderModule) CALL(vkDestroyShaderModule) \
    CALL(vkCreateDescriptorSetLayout) CALL(vkDestroyDescriptorSetLayout) \
    CALL(vkCreateDescriptorPool) CALL(vkDestroyDescriptorPool) CALL(vkAllocateDescriptorSets) \
    CALL(vkFreeDescriptorSets) CALL(vkUpdateDescriptorSets) \
    CALL(vkCreatePipelineLayout) CALL(vkDestroyPipelineLayout) CALL(vkCreateGraphicsPipelines) \
    CALL(vkDestroyPipeline) \
    CALL(vkCreateQueryPool) CALL(vkDestroyQueryPool) CALL(vkGetQueryPoolResults) CALL(vkCmdResetQueryPool) \
    CALL(vkCmdWriteTimestamp2) \
    CALL(vkCmdPipelineBarrier2) CALL(vkCmdCopyBufferToImage) CALL(vkCmdCopyImageToBuffer) \
    CALL(vkCmdBeginRendering) CALL(vkCmdEndRendering) CALL(vkCmdSetViewport) CALL(vkCmdSetScissor) \
    CALL(vkCmdBindPipeline) CALL(vkCmdBindDescriptorSets) CALL(vkCmdBindVertexBuffers) CALL(vkCmdDraw) \
    CALL(vkCmdDrawIndexed) CALL(vkCmdBindIndexBuffer) CALL(vkCmdClearAttachments) \
    CALL(vkCreateSwapchainKHR) CALL(vkDestroySwapchainKHR) CALL(vkGetSwapchainImagesKHR) \
    CALL(vkAcquireNextImageKHR) CALL(vkQueuePresentKHR)

namespace render {

#define DECLARED(name) extern PFN_##name name;
VULKAN_LIBRARY_CALLS(DECLARED)
VULKAN_INSTANCE_CALLS(DECLARED)
VULKAN_DEVICE_CALLS(DECLARED)
#undef DECLARED
extern PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr;

bool find_library_calls();              // false: there's no Vulkan
bool find_instance_calls(VkInstance instance);
bool find_device_calls(VkDevice device);

}

#endif
