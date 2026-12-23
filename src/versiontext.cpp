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
extern "C" int __stdcall LS_00718e40(Type_006fe590 *out)
{
    Type_006fe590 none;
    none.init();
    out->release();
    out->field_0 = none.field_0;
    out->field_0->field_0++;
    none.release();
    char path[MAX_PATH];
    GetModuleFileNameA(0, path, MAX_PATH);
    DWORD handle;
    int size = GetFileVersionInfoSizeA(path, &handle);
    if (size <= 0)
        return 0;
    void *data = FUN_006f32e0(size);
    GetFileVersionInfoA(path, handle, size, data);
    VS_FIXEDFILEINFO *info;
    UINT length;
    if (!VerQueryValueA(data, DAT_00740cc0, (void **)&info, &length))
        return 0;                           // (data never freed)
    FUN_00408c50(out, DAT_00750fe8, HIWORD(info->dwProductVersionMS), LOWORD(info->dwProductVersionMS));
    if (info->dwProductVersionLS) {
        Type_006fe590 rest;
        rest.init();
        if (LOWORD(info->dwProductVersionLS))
            FUN_00408c50(&rest, DAT_00757624, HIWORD(info->dwProductVersionLS),
                         LOWORD(info->dwProductVersionLS));
        else
            FUN_00408c50(&rest, LSDAT_00776354, HIWORD(info->dwProductVersionLS));
        out->append(rest.field_0->field_c);
        rest.release();
    }
    FUN_0071e2bc(data);
    return 1;
}

static __forceinline void add_name(Class_0072b690 *names, const char *name)
{
    int index = names->field_8;
    names->FUN_004095a0(index + 1, -1, 1);
    names->field_4[index].assign(name);
}

int Type_005f4bf0::FUN_007005c0(Class_0072b690 *names)
{
    Type_006fe590 name;
    name.init();
    DWORD count, longest, length;
    names->FUN_004095a0(0, -1, 1);
    if (field_0 && !RegQueryInfoKeyA(field_0, 0, 0, 0, &count, &longest, 0, 0, 0, 0, 0, 0)) {
        while ((int)--count >= 0) {
            length = longest + 1;
            if (!RegEnumKeyExA(field_0, count, name.FUN_006fe460(longest, 0), &length, 0, 0, 0, 0)) {
                name.FUN_006fe4a0(length);
                add_name(names, name.field_0->field_c);
            }
        }
    }
    if (field_4 && !RegQueryInfoKeyA(field_4, 0, 0, 0, &count, &longest, 0, 0, 0, 0, 0, 0)) {
        while ((int)--count >= 0) {
            length = longest + 1;
            if (!RegEnumKeyExA(field_4, count, name.FUN_006fe460(longest, 0), &length, 0, 0, 0, 0)) {
                name.FUN_006fe4a0(length);
                int i;
                for (i = names->field_8 - 1; i >= 0; i--)
                    if (!_stricmp(names->field_4[i].field_0->field_c, name.field_0->field_c))
                        break;
                if (i < 0)
                    add_name(names, name.field_0->field_c);
            }
        }
    }
    name.release();
    return 1;
}
