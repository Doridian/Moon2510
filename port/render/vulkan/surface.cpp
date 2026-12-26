#include "surface.h"
#include "../../platform/window.h"

// (their headers aren't needed for what's passed on as it is)
typedef struct _XDisplay Display;
typedef unsigned long Window;
typedef unsigned long VisualID;
#include <vulkan/vulkan_wayland.h>
#include <vulkan/vulkan_xlib.h>

// (vulkan_metal.h wants Apple's own types for this)
#ifndef VK_EXT_metal_surface
#define VK_EXT_METAL_SURFACE_EXTENSION_NAME "VK_EXT_metal_surface"
struct VkMetalSurfaceCreateInfoEXT {
    VkStructureType sType;
    const void *pNext;
    VkFlags flags;
    const void *pLayer;
};
typedef VkResult (VKAPI_PTR *PFN_vkCreateMetalSurfaceEXT)(VkInstance, const VkMetalSurfaceCreateInfoEXT *,
                                                          const VkAllocationCallbacks *, VkSurfaceKHR *);
#endif

namespace render {

using platform::NativeWindow;

const char *surface_extension()
{
    switch (platform::native_window().system) {
    case NativeWindow::X11:
        return VK_KHR_XLIB_SURFACE_EXTENSION_NAME;
    case NativeWindow::Wayland:
        return VK_KHR_WAYLAND_SURFACE_EXTENSION_NAME;
    case NativeWindow::Metal:
        return VK_EXT_METAL_SURFACE_EXTENSION_NAME;
    case NativeWindow::Nothing:
        break;
    }
    return nullptr;
}

VkSurfaceKHR surface_of_window(VkInstance instance)
{
    NativeWindow window = platform::native_window();
    VkSurfaceKHR made = VK_NULL_HANDLE;
    if (window.system == NativeWindow::X11) {
        auto make = (PFN_vkCreateXlibSurfaceKHR)vkGetInstanceProcAddr(instance, "vkCreateXlibSurfaceKHR");
        VkXlibSurfaceCreateInfoKHR of = {VK_STRUCTURE_TYPE_XLIB_SURFACE_CREATE_INFO_KHR};
        of.dpy = (Display *)window.display;
        of.window = (Window)window.window;
        if (!make || make(instance, &of, nullptr, &made) != VK_SUCCESS)
            return VK_NULL_HANDLE;
    } else if (window.system == NativeWindow::Wayland) {
        auto make = (PFN_vkCreateWaylandSurfaceKHR)vkGetInstanceProcAddr(instance, "vkCreateWaylandSurfaceKHR");
        VkWaylandSurfaceCreateInfoKHR of = {VK_STRUCTURE_TYPE_WAYLAND_SURFACE_CREATE_INFO_KHR};
        of.display = (wl_display *)window.display;
        of.surface = (wl_surface *)window.window;
        if (!make || make(instance, &of, nullptr, &made) != VK_SUCCESS)
            return VK_NULL_HANDLE;
    } else if (window.system == NativeWindow::Metal) {
        auto make = (PFN_vkCreateMetalSurfaceEXT)vkGetInstanceProcAddr(instance, "vkCreateMetalSurfaceEXT");
        VkMetalSurfaceCreateInfoEXT of = {VK_STRUCTURE_TYPE_METAL_SURFACE_CREATE_INFO_EXT, nullptr, 0,
                                          (const void *)window.window};
        if (!make || make(instance, &of, nullptr, &made) != VK_SUCCESS)
            return VK_NULL_HANDLE;
    }
    return made;
}

}
