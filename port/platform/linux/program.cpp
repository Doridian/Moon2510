// The libraries' names and the program itself for Linux
#include "../system.h"
#include <link.h>
#include <stdlib.h>

namespace platform::os {

const char VULKAN_LIBRARY[] = "libvulkan.so.1";
const char NET_LIBRARY[] = "libmoon2510-net.so";

MemoryRange program_in_memory()
{
    MemoryRange found = {0, 0};
    dl_iterate_phdr([](dl_phdr_info *file, size_t, void *given) {
        MemoryRange *all = (MemoryRange *)given;
        for (int i = 0; i < file->dlpi_phnum; i++) {        // (the first file is the program itself)
            const auto &part = file->dlpi_phdr[i];
            if (part.p_type != PT_LOAD)
                continue;
            uintptr_t start = file->dlpi_addr + part.p_vaddr;
            if (!all->start)
                all->start = start;
            all->end = start + part.p_filesz;
        }
        return 1;
    }, &found);
    return found;
}

void call_at_exit(void (*call)(int status))
{
    on_exit([](int status, void *given) { ((void (*)(int))given)(status); }, (void *)call);
}

}
