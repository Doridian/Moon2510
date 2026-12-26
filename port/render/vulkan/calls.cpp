#include "calls.h"
#include "../../platform/system.h"
#include <stdlib.h>

namespace render {

#define DEFINED(name) PFN_##name name;
VULKAN_LIBRARY_CALLS(DEFINED)
VULKAN_INSTANCE_CALLS(DEFINED)
VULKAN_DEVICE_CALLS(DEFINED)
#undef DEFINED
PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr;

bool find_library_calls()
{
    // (MOON_VULKAN_LIBRARY: another file, for a test of what happens without it)
    static void *library;
    const char *name = getenv("MOON_VULKAN_LIBRARY");
    if (!library)
        library = platform::os::open_library(name ? name : platform::os::VULKAN_LIBRARY);
    if (!library)
        return false;
    vkGetInstanceProcAddr = (PFN_vkGetInstanceProcAddr)platform::os::find_function(library, "vkGetInstanceProcAddr");
    if (!vkGetInstanceProcAddr)
        return false;
    bool all = true;
#define FOUND(name) all &= (name = (PFN_##name)vkGetInstanceProcAddr(VK_NULL_HANDLE, #name)) != nullptr;
    VULKAN_LIBRARY_CALLS(FOUND)
#undef FOUND
    return all;
}

bool find_instance_calls(VkInstance instance)
{
    bool all = true;
#define FOUND(name) all &= (name = (PFN_##name)vkGetInstanceProcAddr(instance, #name)) != nullptr;
    VULKAN_INSTANCE_CALLS(FOUND)
#undef FOUND
    return all;
}

bool find_device_calls(VkDevice device)
{
    bool all = true;
#define FOUND(name) all &= (name = (PFN_##name)vkGetDeviceProcAddr(device, #name)) != nullptr;
    VULKAN_DEVICE_CALLS(FOUND)
#undef FOUND
    return all;
}

}
