#include "surface.h"
#include "../../platform/window.h"

// (their headers aren't needed for what's passed on as it is)
typedef struct _XDisplay Display;
typedef unsigned long Window;
typedef unsigned long VisualID;
#include <vulkan/vulkan_wayland.h>
#include <vulkan/vulkan_xlib.h>

namespace render {

using platform::NativeWindow;

const char *surface_extension()
{
    switch (platform::native_window().system) {
    case NativeWindow::X11:
        return VK_KHR_XLIB_SURFACE_EXTENSION_NAME;
    case NativeWindow::Wayland:
        return VK_KHR_WAYLAND_SURFACE_EXTENSION_NAME;
    case NativeWindow::Nothing:
    case NativeWindow::Unseen:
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
    }
    return made;
}

}
