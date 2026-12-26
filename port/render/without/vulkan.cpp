// In vulkan/'s place in a program that's built without Vulkan's headers
// (tools/vulkan_headers.py): it draws nothing, and is good for tests only
#include "../device.h"

namespace render {

Device *open_vulkan(std::string *why)
{
    *why = "Moon2510 was built without Vulkan";
    return nullptr;
}

}
