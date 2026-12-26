// The libraries of Windows that are looked for as the game runs, with their
// functions found by name, and a few small ones beside them.
#include <windows.h>
#include "arrays.h"
#include "string.h"

// A function of a library, and where it's kept; a list ends with no name
struct LibraryFunction {
    const char *name;
    FARPROC *address;
};

extern "C" HMODULE g_automation_library;
extern "C" HMODULE g_shell_library;
extern "C" HMODULE g_winsock_library;
extern "C" LibraryFunction g_automation_functions[2];
extern "C" LibraryFunction g_shell_functions[2];
extern "C" LibraryFunction g_winsock_functions[47];
extern "C" int g_turn_thread;
extern "C" int g_turn_thread_id;

// A library loaded with all that's asked of it: 0 if anything's missing
#define LIBRARY(load, library, wanted)                                          \
    extern "C" int __stdcall load(const char *file)                             \
    {                                                                           \
        library = LoadLibraryExA(file, 0, 0);                                   \
        if (!library)                                                           \
            return 0;                                                           \
        for (LibraryFunction *function = wanted; function->name; function++) {    \
            *function->address = GetProcAddress(library, function->name);       \
            if (!*function->address)                                            \
                return 0;                                                       \
        }                                                                       \
        return 1;                                                               \
    }

#define FREED(free, library)                                                    \
    extern "C" void free()                                                      \
    {                                                                           \
        if (library)                                                            \
            FreeLibrary(library);                                               \
        library = 0;                                                            \
    }

LIBRARY(load_automation_library, g_automation_library, g_automation_functions)
FREED(free_shell_library, g_shell_library)
LIBRARY(load_shell_library, g_shell_library, g_shell_functions)
FREED(free_winsock_library, g_winsock_library)
LIBRARY(load_winsock_library, g_winsock_library, g_winsock_functions)

extern "C" void FUN_0068fac0()
{
    g_turn_thread = 0;
    g_turn_thread_id = 0;
}

// The videos' files, each beside two words more
struct VideoFile {
    ByteText name;
    int field_4;
    int field_8;
};

class VideoFileArray {
public:
    VideoFileArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    const Vftable *field_0;
    VideoFile *elements;                // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

static __forceinline void destruct_elements(VideoFile *elements, int count)
{
    while (count--)
        (elements++)->name.destroy();
}

VideoFileArray *VideoFileArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &VideoFileArray::vftable, (VideoFile *)0, flags);
}
