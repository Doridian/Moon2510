// In vulkan/'s place in a program that's built without Vulkan's headers
// (tools/vulkan_headers.py): OpenGL draws then
#include "../device.h"

namespace render {

Device *open_vulkan(std::string *why, bool)
{
    *why = "this program was built without it";
    return nullptr;
}

}
