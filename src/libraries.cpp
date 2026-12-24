// The libraries of Windows that are looked for as the game runs, with their
// functions found by name, and a few small ones beside them.
#include <windows.h>
#include "arrays.h"
#include "string.h"

// A function of a library, and where it's kept; a list ends with no name
struct Type_00752a00 {
    const char *field_0;
    FARPROC *field_4;
};

extern "C" HMODULE DAT_00a3e474;
extern "C" HMODULE DAT_00a3e47c;
extern "C" HMODULE DAT_00a3e484;
extern "C" Type_00752a00 DAT_00752a00[2];
extern "C" Type_00752a00 DAT_00752a28[2];
extern "C" Type_00752a00 DAT_00752a48[47];
extern "C" int DAT_00a3e9b8;
extern "C" int DAT_00a3e9bc;

// A library loaded with all that's asked of it: 0 if anything's missing
#define LIBRARY(load, library, wanted)                                          \
    extern "C" int __stdcall load(const char *file)                             \
    {                                                                           \
        library = LoadLibraryExA(file, 0, 0);                                   \
        if (!library)                                                           \
            return 0;                                                           \
        for (Type_00752a00 *function = wanted; function->field_0; function++) { \
            *function->field_4 = GetProcAddress(library, function->field_0);    \
            if (!*function->field_4)                                            \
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

LIBRARY(FUN_0067bea0, DAT_00a3e474, DAT_00752a00)
FREED(FUN_0067bf10, DAT_00a3e47c)
LIBRARY(FUN_0067bf30, DAT_00a3e47c, DAT_00752a28)
FREED(FUN_0067bfa0, DAT_00a3e484)
LIBRARY(FUN_0067bfc0, DAT_00a3e484, DAT_00752a48)

extern "C" void FUN_0067c030()
{
    DAT_00a3e9b8 = 0;
    DAT_00a3e9bc = 0;
}

// The videos' files, each beside two words more
struct Type_0067be20 {
    ByteText field_0;
    int field_4;
    int field_8;
};

class Class_0073cc94 {
public:
    Class_0073cc94 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    const Vftable *field_0;
    Type_0067be20 *elements;            // the elements
    int count;                          // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

static __forceinline void destruct_elements(Type_0067be20 *elements, int count)
{
    while (count--)
        (elements++)->field_0.destroy();
}

Class_0073cc94 *Class_0073cc94::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_0073cc94::vftable, (Type_0067be20 *)0, flags);
}
