// The libraries' names and the program itself for a Mac
#include "../system.h"
#include <mach-o/getsect.h>
#include <mach-o/ldsyms.h>
#include <stdlib.h>

namespace platform::os {

const char VULKAN_LIBRARY[] = "@executable_path/libMoltenVK.dylib";     // Vulkan over Apple's Metal, beside the program
const char NET_LIBRARY[] = "libmoon2510-net.dylib";

MemoryRange program_in_memory()
{
    // Its code, and its data with the classes' tables: they lie one behind the other. What
    // the linker keeps for itself comes after them
    MemoryRange found = {(uintptr_t)&_mh_execute_header, 0};
    for (const char *name : {"__TEXT", "__DATA_CONST", "__DATA"}) {
        unsigned long size = 0;
        uintptr_t start = (uintptr_t)getsegmentdata(&_mh_execute_header, name, &size);
        if (start && start + size > found.end)
            found.end = start + size;
    }
    return found;
}

// A Mac's atexit doesn't tell the number: whoever ends the program in the middle does so for a mistake
static void (*called_at_exit)(int status);

void call_at_exit(void (*call)(int status))
{
    called_at_exit = call;
    atexit([] { called_at_exit(EXIT_FAILURE); });
}

}
