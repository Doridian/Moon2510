// The start of the Vulkan device: the instance, the card and what's made once.
#include "vulkan.h"
#include "../../platform/error.h"
#include "surface.h"
#include <atomic>
#include <stdlib.h>
#include <string.h>
#include "../shaders/shaders.h"

namespace render {

using platform::log_line;

// --- what the validation layers say -------------------------------------------------

static const char CHECKS[] = "VK_LAYER_KHRONOS_validation";

// Each is a line of the log that starts so: the tests fail by it (tools/port_replay.py)
static VkBool32 VKAPI_PTR told(VkDebugUtilsMessageSeverityFlagBitsEXT, VkDebugUtilsMessageTypeFlagsEXT,
                               const VkDebugUtilsMessengerCallbackDataEXT *what, void *)
{
    static std::atomic<int> count;
    if (count++ < 200)
        log_line("vulkan check: %s: %s", what->pMessageIdName ? what->pMessageIdName : "", what->pMessage);
    return VK_FALSE;
}

static bool has_layer(const char *name)
{
    uint32_t count = 0;
    vkEnumerateInstanceLayerProperties(&count, nullptr);
    std::vector<VkLayerProperties> layers(count);
    vkEnumerateInstanceLayerProperties(&count, layers.data());
    for (const auto &layer : layers)
        if (!strcmp(layer.layerName, name))
            return true;
    return false;
}

// They say of themselves that they look on
static bool is_validated(VkPhysicalDevice card)
{
    uint32_t count = 0;
    vkGetPhysicalDeviceToolProperties(card, &count, nullptr);
    std::vector<VkPhysicalDeviceToolProperties> tools(count, {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TOOL_PROPERTIES});
    vkGetPhysicalDeviceToolProperties(card, &count, tools.data());
    for (const auto &one : tools)
        if (one.purposes & VK_TOOL_PURPOSE_VALIDATION_BIT)
            return true;
    return false;
}

bool VulkanDevice::make_instance(std::string *why)
{
    uint32_t version = 0;
    if (!find_library_calls() || vkEnumerateInstanceVersion(&version) != VK_SUCCESS) {
        *why = "the Vulkan library is not installed";
        return false;
    }
    if (version < VK_API_VERSION_1_3) {
        *why = "the Vulkan library is older than 1.3";
        return false;
    }
    VkApplicationInfo about = {VK_STRUCTURE_TYPE_APPLICATION_INFO};
    about.pApplicationName = about.pEngineName = "Moon2510";
    about.apiVersion = VK_API_VERSION_1_3;
    const char *of_window = surface_extension();
    if (!of_window) {
        *why = "there is no window that Vulkan can draw on";
        return false;
    }
    std::vector<const char *> extensions = {VK_KHR_SURFACE_EXTENSION_NAME, of_window};
    // MOON_VULKAN_CHECK=1: with the validation layers, and what they know of
    // things done in the wrong order. Asked for and not there is a line of the log. 2: they're put
    // under the program from outside, as in Wine, whose Vulkan doesn't name those of its system
    const char *asked = getenv("MOON_VULKAN_CHECK");
    bool asked_for = asked && atoi(asked) > 0, own = !asked_for || atoi(asked) != 2;
    if (asked_for && own && !has_layer(CHECKS)) {
        log_line("Vulkan isn't checked: %s isn't installed", CHECKS);
        asked_for = false;
    }
    VkInstanceCreateInfo make = {VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    make.pApplicationInfo = &about;
    static const char *const layers[] = {CHECKS};
    static const VkValidationFeatureEnableEXT more[] = {VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT};
    VkValidationFeaturesEXT features = {VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT};
    features.enabledValidationFeatureCount = 1;
    features.pEnabledValidationFeatures = more;
    VkDebugUtilsMessengerCreateInfoEXT messages = {VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    messages.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT
        | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    messages.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT
        | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    messages.pfnUserCallback = told;
    if (asked_for) {
        extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
        make.enabledLayerCount = own ? 1 : 0;
        make.ppEnabledLayerNames = layers;
        features.pNext = &messages;     // (for what's done before there's a messenger, and after)
        make.pNext = &features;
    }
    make.enabledExtensionCount = (uint32_t)extensions.size();
    make.ppEnabledExtensionNames = extensions.data();
    VkResult made = vkCreateInstance(&make, nullptr, &instance);
    if (made != VK_SUCCESS) {
        *why = made == VK_ERROR_INCOMPATIBLE_DRIVER ? "there is no graphics driver with Vulkan"
                                                    : "Vulkan can't be started (error " + std::to_string(made) + ")";
        return false;
    }
    if (!find_instance_calls(instance)) {
        *why = "the Vulkan library lacks functions";
        return false;
    }
    auto messenger_maker = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
        instance, "vkCreateDebugUtilsMessengerEXT");
    if (asked_for && (!messenger_maker || messenger_maker(instance, &messages, nullptr, &messenger) != VK_SUCCESS)) {
        log_line("Vulkan isn't checked: its layers can't tell");
        asked_for = false;
    }
    checks = asked_for;
    return true;
}

bool VulkanDevice::make_surface(std::string *why)
{
    surface = surface_of_window(instance);
    if (surface == VK_NULL_HANDLE)
        *why = "Vulkan can't draw on this window";
    return surface != VK_NULL_HANDLE;
}

// --- the card ---------------------------------------------------------------------------

static bool has_extension(VkPhysicalDevice card, const char *name)
{
    uint32_t count = 0;
    vkEnumerateDeviceExtensionProperties(card, nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> all(count);
    vkEnumerateDeviceExtensionProperties(card, nullptr, &count, all.data());
    for (const auto &one : all)
        if (!strcmp(one.extensionName, name))
            return true;
    return false;
}

// The best kind of card there is that can do all that's needed, its first queue that can
bool VulkanDevice::choose_card(std::string *why)
{
    uint32_t count = 0;
    vkEnumeratePhysicalDevices(instance, &count, nullptr);
    std::vector<VkPhysicalDevice> cards(count);
    vkEnumeratePhysicalDevices(instance, &count, cards.data());
    int best = -1;
    *why = count ? "no graphics card can draw on this window with Vulkan 1.3"
                 : "there is no graphics card with a Vulkan driver";
    for (VkPhysicalDevice one : cards) {
        VkPhysicalDeviceProperties2 about = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
        vkGetPhysicalDeviceProperties2(one, &about);
        if (about.properties.apiVersion < VK_API_VERSION_1_3 || !has_extension(one, VK_KHR_SWAPCHAIN_EXTENSION_NAME))
            continue;
        VkPhysicalDeviceVulkan13Features newer = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        VkPhysicalDeviceFeatures2 features = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &newer, {}};
        vkGetPhysicalDeviceFeatures2(one, &features);
        if (!newer.dynamicRendering || !newer.synchronization2)
            continue;
        VkPhysicalDeviceType type = about.properties.deviceType;
        int rank = type == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 3
            : type == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2
            : type == VK_PHYSICAL_DEVICE_TYPE_CPU ? 0 : 1;
        uint32_t families = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(one, &families, nullptr);
        std::vector<VkQueueFamilyProperties> queues(families);
        vkGetPhysicalDeviceQueueFamilyProperties(one, &families, queues.data());
        for (uint32_t i = 0; i < families && rank > best; i++) {
            VkBool32 shows = VK_FALSE;
            vkGetPhysicalDeviceSurfaceSupportKHR(one, i, surface, &shows);
            if (!(queues[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) || !shows)
                continue;
            best = rank;
            card = one;
            family = i;
            properties = about.properties;
        }
    }
    if (best < 0)
        return false;
    if (checks && !is_validated(card)) {
        log_line("Vulkan isn't checked: its layers aren't in use");
        checks = false;
    }
    vkGetPhysicalDeviceMemoryProperties(card, &memories);
    // The original's window has 24 bits of depth; where there are none, a float has them too
    static const struct { VkFormat format; VkImageAspectFlags aspect; } depths[] = {
        {VK_FORMAT_X8_D24_UNORM_PACK32, VK_IMAGE_ASPECT_DEPTH_BIT},
        {VK_FORMAT_D24_UNORM_S8_UINT, VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT},
        {VK_FORMAT_D32_SFLOAT, VK_IMAGE_ASPECT_DEPTH_BIT},
    };
    for (const auto &one : depths) {
        VkFormatProperties can = {};
        vkGetPhysicalDeviceFormatProperties(card, one.format, &can);
        if (can.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) {
            depth_format = one.format;
            depth_aspect = one.aspect;
            break;
        }
    }
    return true;
}

bool VulkanDevice::make_device()
{
    static const float first = 1.0f;
    std::vector<const char *> extensions = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
    // A driver that lacks parts of Vulkan (MoltenVK) says so by this, and wants it asked for.
    // Nothing that such a one may lack is used here
    static const char part[] = "VK_KHR_portability_subset";
    if (has_extension(card, part))
        extensions.push_back(part);
    VkDeviceQueueCreateInfo queues = {VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    queues.queueFamilyIndex = family;
    queues.queueCount = 1;
    queues.pQueuePriorities = &first;
    VkPhysicalDeviceVulkan13Features features = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
    features.dynamicRendering = features.synchronization2 = VK_TRUE;
    VkPhysicalDeviceFeatures2 there = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    VkPhysicalDeviceFeatures plain = {};
    vkGetPhysicalDeviceFeatures2(card, &there);
    if (there.features.samplerAnisotropy) {
        plain.samplerAnisotropy = VK_TRUE;
        most_anisotropy = (int)properties.limits.maxSamplerAnisotropy;
    }
    VkDeviceCreateInfo make = {VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &features};
    make.pEnabledFeatures = &plain;
    make.queueCreateInfoCount = 1;
    make.pQueueCreateInfos = &queues;
    make.enabledExtensionCount = (uint32_t)extensions.size();
    make.ppEnabledExtensionNames = extensions.data();
    if (vkCreateDevice(card, &make, nullptr, &device) != VK_SUCCESS || !find_device_calls(device))
        return false;
    vkGetDeviceQueue(device, family, 0, &queue);
    // MOON_VULKAN_MEMORY: so many megabytes for textures and no more, for a
    // test of what the game does without room
    const char *most = getenv("MOON_VULKAN_MEMORY");
    pool.start(device, most ? (VkDeviceSize)atoi(most) << 20 : 0);
    return true;
}

// --- what's made once ---------------------------------------------------------------------

bool VulkanDevice::make_layouts()
{
    auto layout = [this](VkDescriptorType type, VkShaderStageFlags stages, VkDescriptorSetLayout *to) {
        VkDescriptorSetLayoutBinding one = {0, type, 1, stages, nullptr};
        VkDescriptorSetLayoutCreateInfo make = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        make.bindingCount = 1;
        make.pBindings = &one;
        return vkCreateDescriptorSetLayout(device, &make, nullptr, to) == VK_SUCCESS;
    };
    if (!layout(VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, VK_SHADER_STAGE_FRAGMENT_BIT, &picture_layout)
        || !layout(VK_DESCRIPTOR_TYPE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, &sampler_layout)
        || !layout(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,
                   VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, &common_layout))
        return false;
    VkDescriptorSetLayoutBinding of_models[3];
    for (uint32_t i = 0; i < 3; i++)
        of_models[i] = {i, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT, nullptr};
    VkDescriptorSetLayoutCreateInfo three = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    three.bindingCount = 3;
    three.pBindings = of_models;
    if (vkCreateDescriptorSetLayout(device, &three, nullptr, &models_set_layout) != VK_SUCCESS)
        return false;
    VkDescriptorSetLayout sets[] = {picture_layout, sampler_layout, common_layout, models_set_layout};
    VkPipelineLayoutCreateInfo make = {VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    make.setLayoutCount = 4;
    make.pSetLayouts = sets;
    if (vkCreatePipelineLayout(device, &make, nullptr, &models_layout) != VK_SUCCESS)
        return false;
    make.setLayoutCount = 3;
    if (vkCreatePipelineLayout(device, &make, nullptr, &scene_layout) != VK_SUCCESS)
        return false;
    make.setLayoutCount = 2;
    if (vkCreatePipelineLayout(device, &make, nullptr, &shown_layout) != VK_SUCCESS)
        return false;

    VkDescriptorPoolSize sizes[] = {{VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 2},
                                    {VK_DESCRIPTOR_TYPE_SAMPLER, SAMPLINGS + 1},
                                    {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, SUBMISSIONS},
                                    {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 3 * SUBMISSIONS}};
    VkDescriptorPoolCreateInfo about = {VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    about.maxSets = 2 + SAMPLINGS + 1 + 2 * SUBMISSIONS;
    about.poolSizeCount = 4;
    about.pPoolSizes = sizes;
    if (vkCreateDescriptorPool(device, &about, nullptr, &own_pool) != VK_SUCCESS)
        return false;
    VkDescriptorSetAllocateInfo take = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, nullptr, own_pool, 1,
                                        &picture_layout};
    if (vkAllocateDescriptorSets(device, &take, &picture_set) != VK_SUCCESS
        || vkAllocateDescriptorSets(device, &take, &shapes_set) != VK_SUCCESS)
        return false;
    take.pSetLayouts = &sampler_layout;
    for (VkDescriptorSet &one : sampler_sets)
        if (vkAllocateDescriptorSets(device, &take, &one) != VK_SUCCESS)
            return false;
    return make_samplers();
}

bool VulkanDevice::make_samplers()
{
    for (int i = 0; i <= SAMPLINGS; i++) {
        bool smooth = i == SAMPLINGS || i & 1, repeats = i < SAMPLINGS && i & 2;
        VkSamplerCreateInfo one = {VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        one.magFilter = one.minFilter = smooth ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
        one.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
        one.addressModeU = one.addressModeV = one.addressModeW
            = repeats ? VK_SAMPLER_ADDRESS_MODE_REPEAT : VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        one.maxLod = VK_LOD_CLAMP_NONE;
        one.anisotropyEnable = smooth && i < SAMPLINGS && has.anisotropy > 1;
        one.maxAnisotropy = (float)has.anisotropy;
        vkDestroySampler(device, samplers[i], nullptr);
        samplers[i] = VK_NULL_HANDLE;
        if (vkCreateSampler(device, &one, nullptr, &samplers[i]) != VK_SUCCESS)
            return false;
        VkDescriptorImageInfo is = {samplers[i], VK_NULL_HANDLE, VK_IMAGE_LAYOUT_UNDEFINED};
        VkWriteDescriptorSet write = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, sampler_sets[i], 0, 0, 1,
                                      VK_DESCRIPTOR_TYPE_SAMPLER, &is, nullptr, nullptr};
        vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
    }
    return true;
}

bool VulkanDevice::make_submissions()
{
    for (Submission &one : submissions) {
        VkCommandPoolCreateInfo make = {VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        make.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
        make.queueFamilyIndex = family;
        VkFenceCreateInfo fence = {VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        VkSemaphoreCreateInfo semaphore = {VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        if (vkCreateCommandPool(device, &make, nullptr, &one.pool) != VK_SUCCESS
            || vkCreateFence(device, &fence, nullptr, &one.done) != VK_SUCCESS
            || vkCreateSemaphore(device, &semaphore, nullptr, &one.acquired) != VK_SUCCESS)
            return false;
        VkCommandBufferAllocateInfo take = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, nullptr, one.pool,
                                            VK_COMMAND_BUFFER_LEVEL_PRIMARY, 1};
        VkDescriptorSetAllocateInfo set = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, nullptr, own_pool, 1,
                                           &common_layout};
        if (vkAllocateCommandBuffers(device, &take, &one.commands) != VK_SUCCESS
            || vkAllocateDescriptorSets(device, &set, &one.common_set) != VK_SUCCESS)
            return false;
        set.pSetLayouts = &models_set_layout;
        if (vkAllocateDescriptorSets(device, &set, &one.models_set) != VK_SUCCESS)
            return false;
        VkQueryPoolCreateInfo stamps = {VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
        stamps.queryType = VK_QUERY_TYPE_TIMESTAMP;
        stamps.queryCount = STAMPS;
        if (times_asked && vkCreateQueryPool(device, &stamps, nullptr, &one.times) != VK_SUCCESS)
            return false;
    }
    return true;
}

VkShaderModule VulkanDevice::make_shader(const uint32_t *code, size_t size)
{
    VkShaderModuleCreateInfo make = {VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, nullptr, 0, size, code};
    VkShaderModule made = VK_NULL_HANDLE;
    vkCreateShaderModule(device, &make, nullptr, &made);
    return made;
}

// The scene's and its models' with a look, the window's without
VkPipeline VulkanDevice::make_pipeline(VkShaderModule vertex, VkShaderModule fragment, VkPipelineLayout layout,
                                       const Look *look, VkFormat format, int samples_a_pixel, bool of_models)
{
    VkPipelineShaderStageCreateInfo stages[2] = {{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO},
                                                 {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}};
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vertex;
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = fragment;
    stages[0].pName = stages[1].pName = "main";

    static const VkVertexInputBindingDescription binding = {0, sizeof(Vertex), VK_VERTEX_INPUT_RATE_VERTEX};
    static const VkVertexInputAttributeDescription parts[] = {
        {0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, place)},
        {1, 0, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(Vertex, colour)},
        {2, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(Vertex, in_texture)},
        {3, 0, VK_FORMAT_R32_SFLOAT, offsetof(Vertex, not_fog)},
    };
    static const VkVertexInputBindingDescription model_binding = {0, sizeof(ModelCorner), VK_VERTEX_INPUT_RATE_VERTEX};
    static const VkVertexInputAttributeDescription model_parts[] = {
        {0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(ModelCorner, place)},
        {1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(ModelCorner, normal)},
        {2, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(ModelCorner, in_texture)},
    };
    VkPipelineVertexInputStateCreateInfo input = {VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    if (look || of_models) {
        input.vertexBindingDescriptionCount = 1;
        input.pVertexBindingDescriptions = of_models ? &model_binding : &binding;
        input.vertexAttributeDescriptionCount = !of_models ? 4 : look ? 3 : 1;
        input.pVertexAttributeDescriptions = of_models ? model_parts : parts;
    }
    VkPipelineInputAssemblyStateCreateInfo assembly = {VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPipelineViewportStateCreateInfo view = {VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    view.viewportCount = view.scissorCount = 1;
    VkPipelineRasterizationStateCreateInfo raster = {VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    raster.polygonMode = VK_POLYGON_MODE_FILL;
    // Of its own triangles the game leaves out what faces away itself. A model's go the other
    // way round than it looks, as the picture's first row is the lowest
    raster.cullMode = of_models ? VK_CULL_MODE_BACK_BIT : VK_CULL_MODE_NONE;
    raster.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    raster.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo samples = {VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    samples.rasterizationSamples = (VkSampleCountFlagBits)samples_a_pixel;
    VkPipelineDepthStencilStateCreateInfo depths = {VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    if (look) {
        depths.depthTestEnable = VK_TRUE;       // (without the test nothing would be written)
        depths.depthWriteEnable = look->writes_depth;
        depths.depthCompareOp = look->tests_depth ? VK_COMPARE_OP_LESS_OR_EQUAL : VK_COMPARE_OP_ALWAYS;
    }
    VkPipelineColorBlendAttachmentState blend = {};
    blend.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT;
    if (of_models && !look)
        blend.colorWriteMask |= VK_COLOR_COMPONENT_A_BIT;       // (a shape's number)
    if (look && look->blend != Blend::None) {
        bool add = look->blend == Blend::Add;
        blend.blendEnable = VK_TRUE;
        blend.srcColorBlendFactor = add ? VK_BLEND_FACTOR_ONE : VK_BLEND_FACTOR_SRC_ALPHA;
        blend.dstColorBlendFactor = add ? VK_BLEND_FACTOR_ONE : VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        blend.srcAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
        blend.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    }
    VkPipelineColorBlendStateCreateInfo blends = {VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    blends.attachmentCount = 1;
    blends.pAttachments = &blend;
    static const VkDynamicState changing[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dynamic = {VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
    dynamic.dynamicStateCount = 2;
    dynamic.pDynamicStates = changing;
    VkPipelineRenderingCreateInfo to = {VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
    to.colorAttachmentCount = 1;
    to.pColorAttachmentFormats = &format;
    if (look)
        to.depthAttachmentFormat = depth_format;

    VkGraphicsPipelineCreateInfo make = {VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, &to};
    make.stageCount = 2;
    make.pStages = stages;
    make.pVertexInputState = &input;
    make.pInputAssemblyState = &assembly;
    make.pViewportState = &view;
    make.pRasterizationState = &raster;
    make.pMultisampleState = &samples;
    make.pDepthStencilState = &depths;
    make.pColorBlendState = &blends;
    make.pDynamicState = &dynamic;
    make.layout = layout;
    VkPipeline made = VK_NULL_HANDLE;
    vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &make, nullptr, &made);
    return made;
}

bool VulkanDevice::make_scene_pipelines()
{
    VkShaderModule vertex = make_shader(scene_vert, sizeof scene_vert);
    VkShaderModule of_model = make_shader(model_vert, sizeof model_vert);
    VkShaderModule fragment = make_shader(scene_frag, sizeof scene_frag);
    VkShaderModule laid = make_shader(shape_frag, sizeof shape_frag);
    VkShaderModule of_water = make_shader(water_frag, sizeof water_frag);
    const Look laid_look = {Blend::Alpha, false, false, false, false};
    vkDestroyPipeline(device, shapes_laid, nullptr);
    shapes_laid = vertex && laid
        ? make_pipeline(vertex, laid, scene_layout, &laid_look, PICTURE_FORMAT, has.samples) : VK_NULL_HANDLE;
    bool all = vertex && of_model && fragment && of_water && shapes_laid != VK_NULL_HANDLE;
    for (int i = 0; i < 2 && all; i++) {
        const Look look = {Blend::Alpha, i != 0, true, true, true};
        vkDestroyPipeline(device, waters[i], nullptr);
        waters[i] = make_pipeline(vertex, of_water, scene_layout, &look, PICTURE_FORMAT, has.samples);
        all = waters[i] != VK_NULL_HANDLE;
    }
    for (int i = 0; i < LOOKS && all; i++) {
        Look look = {(Blend)(i / 4), (i & 1) != 0, (i & 2) != 0, false, false};
        vkDestroyPipeline(device, looks[i], nullptr);
        looks[i] = make_pipeline(vertex, fragment, scene_layout, &look, PICTURE_FORMAT, has.samples);
        vkDestroyPipeline(device, model_looks[i], nullptr);
        model_looks[i] = make_pipeline(of_model, fragment, models_layout, &look, PICTURE_FORMAT, has.samples, true);
        all = looks[i] != VK_NULL_HANDLE && model_looks[i] != VK_NULL_HANDLE;
    }
    vkDestroyShaderModule(device, vertex, nullptr);
    vkDestroyShaderModule(device, of_model, nullptr);
    vkDestroyShaderModule(device, laid, nullptr);
    vkDestroyShaderModule(device, of_water, nullptr);
    vkDestroyShaderModule(device, fragment, nullptr);
    return all;
}

// Nothing may be left to draw with those there are
bool VulkanDevice::take_quality(Quality wanted)
{
    VkSampleCountFlags can = properties.limits.framebufferColorSampleCounts
        & properties.limits.framebufferDepthSampleCounts;
    while (wanted.samples > 1 && !(can & (VkSampleCountFlags)wanted.samples))
        wanted.samples /= 2;
    wanted.anisotropy = std::max(1, std::min(wanted.anisotropy, most_anisotropy));
    Quality had = has;
    has = wanted;
    return (had.anisotropy == has.anisotropy || make_samplers())
        && (had.samples == has.samples || make_scene_pipelines());
}

bool VulkanDevice::make_shown_pipeline(VkFormat format)
{
    VkShaderModule vertex = make_shader(shown_vert, sizeof shown_vert);
    VkShaderModule fragment = make_shader(shown_frag, sizeof shown_frag);
    vkDestroyPipeline(device, shown, nullptr);
    shown = vertex && fragment ? make_pipeline(vertex, fragment, shown_layout, nullptr, format, 1) : VK_NULL_HANDLE;
    vkDestroyShaderModule(device, vertex, nullptr);
    vkDestroyShaderModule(device, fragment, nullptr);
    return shown != VK_NULL_HANDLE;
}

bool VulkanDevice::open(std::string *why)
{
    if (!make_instance(why) || !make_surface(why) || !choose_card(why))
        return false;
    static const uint32_t one_white = 0xffffffff;
    if (!make_device() || !make_layouts() || !make_submissions() || !make_scene_pipelines() || !make_shapes_pipeline()
        || !(white = make_texture({1, 1}, 1, &one_white))) {
        *why = "the Vulkan driver of " + std::string(properties.deviceName) + " can't make what's needed";
        return false;
    }
    return true;
}

std::string VulkanDevice::name()
{
    uint32_t version = properties.apiVersion;
    return std::string(properties.deviceName) + ", Vulkan " + std::to_string(VK_API_VERSION_MAJOR(version)) + "."
        + std::to_string(VK_API_VERSION_MINOR(version)) + "." + std::to_string(VK_API_VERSION_PATCH(version));
}

VulkanDevice::~VulkanDevice()
{
    if (device) {
        vkDeviceWaitIdle(device);
        drop_swapchain();
        for (Submission &one : submissions) {
            finish(&one);
            drop_buffer(&one.vertices);
            drop_buffer(&one.common);
            drop_buffer(&one.scenes);
            drop_buffer(&one.places);
            drop_buffer(&one.cells);
            vkDestroyCommandPool(device, one.pool, nullptr);
            vkDestroyFence(device, one.done, nullptr);
            vkDestroyQueryPool(device, one.times, nullptr);
            vkDestroySemaphore(device, one.acquired, nullptr);
        }
        for (Buffer &buffer : waiting_buffers)
            drop_buffer(&buffer);
        for (uint32_t i = 1; i <= textures.size(); i++)
            drop_texture(i);
        for (ModelBlock &block : model_blocks)
            drop_buffer(&block.buffer);
        drop_buffer(&read_back);
        drop_image(&picture);
        drop_image(&depth);
        drop_image(&samples);
        drop_image(&shapes);
        for (VkDescriptorPool one : texture_pools)
            vkDestroyDescriptorPool(device, one, nullptr);
        vkDestroyDescriptorPool(device, own_pool, nullptr);
        for (VkPipeline one : looks)
            vkDestroyPipeline(device, one, nullptr);
        for (VkPipeline one : model_looks)
            vkDestroyPipeline(device, one, nullptr);
        vkDestroyPipeline(device, shown, nullptr);
        vkDestroyPipeline(device, shape, nullptr);
        vkDestroyPipeline(device, shapes_laid, nullptr);
        for (VkPipeline one : waters)
            vkDestroyPipeline(device, one, nullptr);
        for (VkSampler one : samplers)
            vkDestroySampler(device, one, nullptr);
        vkDestroyPipelineLayout(device, scene_layout, nullptr);
        vkDestroyPipelineLayout(device, shown_layout, nullptr);
        vkDestroyPipelineLayout(device, models_layout, nullptr);
        vkDestroyDescriptorSetLayout(device, models_set_layout, nullptr);
        vkDestroyDescriptorSetLayout(device, picture_layout, nullptr);
        vkDestroyDescriptorSetLayout(device, sampler_layout, nullptr);
        vkDestroyDescriptorSetLayout(device, common_layout, nullptr);
        pool.stop();
        vkDestroyDevice(device, nullptr);
    }
    if (instance && vkDestroyInstance) {
        if (surface)
            vkDestroySurfaceKHR(instance, surface, nullptr);
        auto messenger_end = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
            instance, "vkDestroyDebugUtilsMessengerEXT");
        if (messenger && messenger_end)
            messenger_end(instance, messenger, nullptr);
        vkDestroyInstance(instance, nullptr);
    }
}

Device *open_vulkan(std::string *why)
{
    VulkanDevice *device = new VulkanDevice;
    if (device->open(why))
        return device;
    delete device;
    return nullptr;
}

}
