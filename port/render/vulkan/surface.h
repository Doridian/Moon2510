// The platform's window as Vulkan draws on it: X's, Wayland's or Windows'
#ifndef MOON_RENDER_SURFACE_H
#define MOON_RENDER_SURFACE_H

#include "calls.h"

namespace render {

const char *surface_extension();        // the instance's that it takes; 0: there's no window for it
VkSurfaceKHR surface_of_window(VkInstance instance);    // or VK_NULL_HANDLE

}

#endif
