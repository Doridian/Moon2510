// Memory: the game's allocator over the C runtime's.
#include <stdlib.h>
#include <string.h>

// Allocates size bytes, cleared. It doesn't check what malloc returns.
extern "C" void *FUN_006f32e0(unsigned int size)
{
    void *memory = malloc(size);
    memset(memory, 0, size);
    return memory;
}
