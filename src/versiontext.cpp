// The program's version as text, and the keys under a registry key.
#include <windows.h>
#include <string.h>
#include "index.h"
#include "settings.h"

extern "C" const char DAT_00750fe8[];       // two numbers and a dot between
extern "C" const char LSDAT_00776354[];     // a dot and a number
extern "C" const char DAT_00757624[];       // a dot, a number, a dot and a number
extern "C" char DAT_00740cc0[];             // the version resource's root

// The executable's product version, without what's 0 at its end; whether it has one
extern "C" int __stdcall LS_00718e40(ByteText *out)
{
    ByteText none;
    none.init();
    out->release();
    out->buffer = none.buffer;
    out->buffer->references++;
    none.release();
    char path[MAX_PATH];
    GetModuleFileNameA(0, path, MAX_PATH);
    DWORD handle;
    int size = GetFileVersionInfoSizeA(path, &handle);
    if (size <= 0)
        return 0;
    void *data = allocate_cleared(size);
    GetFileVersionInfoA(path, handle, size, data);
    VS_FIXEDFILEINFO *info;
    UINT length;
    if (!VerQueryValueA(data, DAT_00740cc0, (void **)&info, &length))
        return 0;                           // (data never freed)
    format_bytes(out, DAT_00750fe8, HIWORD(info->dwProductVersionMS), LOWORD(info->dwProductVersionMS));
    if (info->dwProductVersionLS) {
        ByteText rest;
        rest.init();
        if (LOWORD(info->dwProductVersionLS))
            format_bytes(&rest, DAT_00757624, HIWORD(info->dwProductVersionLS),
                         LOWORD(info->dwProductVersionLS));
        else
            format_bytes(&rest, LSDAT_00776354, HIWORD(info->dwProductVersionLS));
        out->append(rest.buffer->text);
        rest.release();
    }
    deallocate(data);
    return 1;
}

static __forceinline void add_name(Class_0072b690 *names, const char *name)
{
    int index = names->count;
    names->FUN_004095a0(index + 1, -1, 1);
    names->elements[index].assign(name);
}

int Type_005f4bf0::FUN_007005c0(Class_0072b690 *names)
{
    ByteText name;
    name.init();
    DWORD count, longest, length;
    names->FUN_004095a0(0, -1, 1);
    if (field_0 && !RegQueryInfoKeyA(field_0, 0, 0, 0, &count, &longest, 0, 0, 0, 0, 0, 0)) {
        while ((int)--count >= 0) {
            length = longest + 1;
            if (!RegEnumKeyExA(field_0, count, name.get_buffer(longest, 0), &length, 0, 0, 0, 0)) {
                name.release_buffer(length);
                add_name(names, name.buffer->text);
            }
        }
    }
    if (field_4 && !RegQueryInfoKeyA(field_4, 0, 0, 0, &count, &longest, 0, 0, 0, 0, 0, 0)) {
        while ((int)--count >= 0) {
            length = longest + 1;
            if (!RegEnumKeyExA(field_4, count, name.get_buffer(longest, 0), &length, 0, 0, 0, 0)) {
                name.release_buffer(length);
                int i;
                for (i = names->count - 1; i >= 0; i--)
                    if (!_stricmp(names->elements[i].buffer->text, name.buffer->text))
                        break;
                if (i < 0)
                    add_name(names, name.buffer->text);
            }
        }
    }
    name.release();
    return 1;
}
