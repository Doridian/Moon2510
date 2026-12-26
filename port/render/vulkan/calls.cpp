#include "calls.h"
#include <dlfcn.h>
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
#ifdef __APPLE__                        // MoltenVK, beside the program: Vulkan over Apple's Metal
    static const char usual[] = "@executable_path/libMoltenVK.dylib";
#else
    static const char usual[] = "libvulkan.so.1";
#endif
    if (!library)
        library = dlopen(name ? name : usual, RTLD_NOW | RTLD_LOCAL);
    if (!library)
        return false;
    vkGetInstanceProcAddr = (PFN_vkGetInstanceProcAddr)dlsym(library, "vkGetInstanceProcAddr");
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
