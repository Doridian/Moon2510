// The messages over the game's views (src/messages.h): a text cut into lines
// and each shown below the others, the oldest gone when there are too many.
#include <windows.h>
#include "messages.h"
#include "array.h"
#include "window.h"

extern "C" void FUN_00653ba0();         // the oldest gone, and the others moved up
// Where the newest goes, and whether they're below it
extern "C" RECT __stdcall FUN_00652310(int *above);

// --- their array ---------------------------------------------------------------------

// The constructor of a line handed over, called where it's pushed
Type_0065b360 *Type_0065b360::FUN_0065b360(Class_0073bcb0 *line)
{
    field_0 = line;
    if (field_0)
        ++field_0->field_4;
    return this;
}

__forceinline void Class_0073c738::destroy(Class_0073bcb0 **lines, int count)
{
    for (; count; count--, lines++)
        ((Type_006cde90 *)lines)->FUN_006cdeb0(0);
}

// MFC's SetSize, inline
__forceinline void Class_0073c738::size(int size)
{
    if (size == 0) {
        if (field_4) {
            destroy(field_4, field_8);
            FUN_0071e2bc(field_4);
            field_4 = 0;
        }
        field_8 = field_c = 0;
    } else if (!field_4) {
        field_4 = (Class_0073bcb0 **)FUN_006f32e0(size * sizeof *field_4);
        make_elements((WindowSlot *)field_4, size);
        field_8 = field_c = size;
    } else if (size <= field_c) {
        if (size > field_8)
            make_elements((WindowSlot *)&field_4[field_8], size - field_8);
        else if (field_8 > size)
            destroy(&field_4[size], field_8 - size);
        field_8 = size;
    } else {
        int grow = field_10;
        if (grow == 0) {
            grow = field_8 / 8;
            grow = grow < 4 ? 4 : grow > 1024 ? 1024 : grow;
        }
        int room = size < field_c + grow ? field_c + grow : size;
        Class_0073bcb0 **data = (Class_0073bcb0 **)FUN_006f32e0(room * sizeof *data);
        memcpy(data, field_4, field_8 * sizeof *data);
        make_elements((WindowSlot *)&data[field_8], size - field_8);
        FUN_0071e2bc(field_4);
        field_4 = data;
        field_8 = size;
        field_c = room;
    }
}

void Class_0073c738::FUN_0065b5a0(int index, Type_0065b360 line, int count)
{
    if (index >= field_8) {
        size(index + count);
    } else {
        int old = field_8;
        FUN_0063b4f0(field_8 + count, -1, 1);
        free_elements(&field_4[old], count);
        FUN_0071eb10(&field_4[index + count], &field_4[index], (old - index) * sizeof *field_4);
        make_elements((WindowSlot *)&field_4[index], count);
    }
    for (; count; count--)
        assign_window(field_4[index++], line.field_0);
}

Class_0073c738 *Class_0073c738::FUN_0065b870(unsigned flags)
{
    set_vftable(this, &vftable);
    if (field_4) {
        let_go_elements(field_4, field_8);
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

extern "C" int __stdcall FUN_006596e0(const LSType_00715ff0 *text);

// --- a text shown ----------------------------------------------------------------------

extern "C" int __stdcall FUN_006595b0(const WCHAR *text)
{
    LSClass_0074faa4 lines;
    set_vftable(&lines, &LSClass_0074faa4::vftable);
    lines.field_4 = 0;
    lines.field_10 = 0;
    lines.field_c = 0;
    lines.field_8 = 0;
    if (!DAT_00a3d224)
        return 0;
    RECT rect = DAT_00a3d224->FUN_006676d0();
    FUN_006598d0(text, rect.right - rect.left - 10, 1, DAT_00a3d2ec[50]->found_font(0), &lines);
    for (int i = 0; i < lines.field_8; i++)
        FUN_006596e0(&lines.field_4[i]);
    lines.destruct();
    return 1;
}

// A line shown, the last
extern "C" int __stdcall FUN_006596e0(const LSType_00715ff0 *text)
{
    LSType_00715ff0 unused;
    unused.init();
    RECT rect = { 0, 0, 0, 0 };
    if (!DAT_00a3d224) {
        unused.release();
        return 0;
    }
    while (DAT_00a3d1f0.field_8 >= DAT_0075207c)
        FUN_00653ba0();
    int above;
    FUN_00652310(&above);
    rect = DAT_00a3d224->FUN_006676d0();
    int height = DAT_00a3d2ec[50]->found_font(0)->line();
    if (above) {
        rect.bottom += (DAT_0075207c + 1) * height;
        rect.top = rect.bottom - height;
    } else {
        rect.bottom = rect.top - 2 * height;
        rect.top = rect.bottom - height;
    }
    Class_0073bcb0 *line = (Class_0073bcb0 *)FUN_006f32e0(sizeof(Class_0073bcb0));
    line = line ? line->FUN_0062bdb0() : 0;
    line->FUN_0062baf0(text->field_0->field_c, 0x9080000c, &rect, DAT_00a3d224, 0xffff,
                       DAT_00a3d2ec[50]);
    line->field_64 |= 0x800000;
    DAT_00a3d1f0.FUN_0065b5a0(DAT_0075207c - 1, line, 1);
    unused.release();
    return 1;
}
