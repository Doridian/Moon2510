// The controls' texts from strings of bytes and into them, for what Lost Souls
// doesn't keep in UTF-16: each as its sibling in src/windows.cpp,
// src/controls.cpp or src/widgets.cpp, with the conversion.
#include <windows.h>
#include <string.h>
#include "controls.h"

// A text in the code page's bytes, size of them at most
extern "C" void __stdcall LS_00715ee0(char *out, const WCHAR *text, int size);

// Done with a string of bytes in UTF-16, which is let go of after it
#define IN_UTF16(bytes, what)                                                   \
    {                                                                           \
        LSType_00715ff0 made, wide;                                             \
        bytes.LS_00717dd0(&made);                                               \
        wide.copy(&made);                                                       \
        what;                                                                   \
        wide.field_0->less();                                                   \
        if (wide.field_0->unused())                                             \
            FUN_0071e2bc(wide.field_0);                                         \
        made.destroy();                                                         \
        bytes.destroy();                                                        \
    }

// --- a window's controls -----------------------------------------------------------------

int Class_0073b1bc::LS_00637370(int id, char *out, int size)
{
    WCHAR text[MAX_PATH];
    int length = 0;
    Class_0073badc *control = (Class_0073badc *)FUN_0062a140(id);
    text[0] = 0;
    if (control) {
        wcsncpy(text, control->FUN_0062b510(), MAX_PATH);
        length = lstrlenW(text);
    }
    LS_00715ee0(out, text, size);
    return length;
}

int Class_0073b1bc::LS_006373e0(int id, Type_006fe590 *out)
{
    char bytes[MAX_PATH];
    WCHAR text[MAX_PATH];
    int length;
    Class_0073badc *control = (Class_0073badc *)FUN_0062a140(id);
    text[0] = 0;
    if (control) {
        wcsncpy(text, control->FUN_0062b510(), MAX_PATH);
        length = lstrlenW(text);
    } else
        length = 0;
    LS_00715ee0(bytes, text, MAX_PATH);
    out->assign(bytes);
    return length;
}

void Class_0073b1bc::LS_00637590(int id, const char *text)
{
    Type_006fe590 bytes;
    bytes.make(text);
    IN_UTF16(bytes, Class_0073badc *control = (Class_0073badc *)FUN_0062a140(id);
             if (control) control->FUN_005463a0_s37(wide.field_0->field_c))
}

void Class_0073b1bc::LS_00637670(int id, const Type_006fe590 *text)
{
    Type_006fe590 bytes;
    bytes.copy(text);
    IN_UTF16(bytes, Class_0073badc *control = (Class_0073badc *)FUN_0062a140(id);
             if (control) control->FUN_005463a0_s37(wide.field_0->field_c))
}

// --- a control ---------------------------------------------------------------------------

void Class_0073badc::LS_00637830()
{
    destroy_control(this);
}

int Class_0073badc::LS_006379a0()
{
    field_64 &= ~0x8000;
    return 1;
}

// The key a text has: the letter after its '&', small, or -1
extern "C" int __stdcall LS_00637af0(const WCHAR *text)
{
    for (int i = 0; i < lstrlenW(text) - 1; i++)
        if (text[i] == '&')
            return towlower(text[i + 1]);
    return -1;
}

void Class_0073badc::LS_00638340(Type_006fe590 *out)
{
    char bytes[MAX_PATH];
    LS_00715ee0(bytes, FUN_0062b510(), MAX_PATH);
    out->assign(bytes);
}

void Class_0073badc::LS_006383f0(Type_006fe590 text)
{
    Type_006fe590 bytes;
    bytes.copy(&text);
    IN_UTF16(bytes, FUN_005463a0_s37(wide.field_0->field_c))
    text.field_0->less();
    if (text.field_0->unused())
        FUN_0071e2bc(text.field_0);
}

Class_0073ba34 *Class_0073ba34::LS_006384e0()
{
    construct_control(this);
    keep_vftable(this, &Class_0073badc::vftable);
    field_68.field_0 = 0;
    field_68.init();
    set_vftable(this, &vftable);
    return this;
}

// A slider's and a scroll bar's
Class_0073bf7c *Class_0073bf7c::LS_0063ca50()
{
    construct_control(this);
    field_68 = 0;
    keep_vftable(this, &vftable);
    return this;
}

// --- made --------------------------------------------------------------------------------

int Class_0073b310::LS_00638770(const char *text, unsigned flags, const RECT *rect,
                                Class_0073c8d0 *window, int id, Class_0073c898 *look)
{
    int made_it;
    Type_006fe590 bytes;
    bytes.make(text);
    IN_UTF16(bytes, made_it = FUN_0062baf0(wide.field_0->field_c, flags, rect, window, id, look))
    return made_it;
}

int Class_0073b474::LS_00638c90(const Type_006fe590 *file, unsigned flags, int a, const RECT *rect,
                                Class_0073c8d0 *window, int id)
{
    int made_it;
    Type_006fe590 bytes;
    bytes.copy(file);
    IN_UTF16(bytes, made_it = FUN_0062bec0(wide.field_0->field_c, flags, a, rect, window, id))
    return made_it;
}

int Class_0073b264::LS_00639730(const char *text, unsigned flags, const RECT *rect,
                                Class_0073c8d0 *window, int id, Class_0073c898 *look)
{
    int made_it;
    Type_006fe590 bytes;
    bytes.make(text);
    IN_UTF16(bytes, made_it = FUN_0062c660(wide.field_0->field_c, flags, 0, rect, window, id, look))
    return made_it;
}

int Class_0073b264::LS_00639810(const WCHAR *text, unsigned flags, const RECT *rect,
                                Class_0073c8d0 *window, int id, Class_0073c898 *look)
{
    return FUN_0062c660(text, flags, 0, rect, window, id, look);
}
