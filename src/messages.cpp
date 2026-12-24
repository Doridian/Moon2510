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
Type_0065b360 *Type_0065b360::construct(Class_0073bcb0 *line)
{
    field_0 = line;
    if (field_0)
        ++field_0->references;
    return this;
}

__forceinline void Class_0073c738::destroy(Class_0073bcb0 **lines, int count)
{
    for (; count; count--, lines++)
        ((HeldReference *)lines)->deleting_destructor(0);
}

// MFC's SetSize, inline
__forceinline void Class_0073c738::size(int size)
{
    if (size == 0) {
        if (elements) {
            destroy(elements, count);
            deallocate(elements);
            elements = 0;
        }
        count = room = 0;
    } else if (!elements) {
        elements = (Class_0073bcb0 **)allocate_cleared(size * sizeof *elements);
        make_elements((WindowSlot *)elements, size);
        count = room = size;
    } else if (size <= room) {
        if (size > count)
            make_elements((WindowSlot *)&elements[count], size - count);
        else if (count > size)
            destroy(&elements[size], count - size);
        count = size;
    } else {
        int grow = grow_by;
        if (grow == 0) {
            grow = count / 8;
            grow = grow < 4 ? 4 : grow > 1024 ? 1024 : grow;
        }
        int room = size < this->room + grow ? this->room + grow : size;
        Class_0073bcb0 **data = (Class_0073bcb0 **)allocate_cleared(room * sizeof *data);
        memcpy(data, elements, count * sizeof *data);
        make_elements((WindowSlot *)&data[count], size - count);
        deallocate(elements);
        elements = data;
        count = size;
        this->room = room;
    }
}

// MFC's InsertAt: in line in Lost Souls
__forceinline void Class_0073c738::insert(int index, const Type_0065b360 &line, int count)
{
    if (index >= this->count) {
        FUN_0063b4f0(index + count, -1, 1);
    } else {
        int old = this->count;
        FUN_0063b4f0(this->count + count, -1, 1);
        free_elements(&elements[old], count);
        FUN_0071eb10(&elements[index + count], &elements[index], (old - index) * sizeof *elements);
        make_elements((WindowSlot *)&elements[index], count);
    }
    for (; count; count--)
        assign_window(elements[index++], line.field_0);
}

// The first game's own: Lost Souls has none
void Class_0073c738::FUN_0065b5a0(int index, Type_0065b360 line, int count)
{
    insert(index, line, count);
}

Class_0073c738 *Class_0073c738::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    if (elements) {
        let_go_elements(elements, count);
        deallocate(elements);
        elements = 0;
    }
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

extern "C" int __stdcall show_message_line(const WideText *text);

// --- a text shown ----------------------------------------------------------------------

extern "C" int __stdcall show_message(const WCHAR *text)
{
    LSClass_0074faa4 lines;
    set_vftable(&lines, &LSClass_0074faa4::vftable);
    lines.elements = 0;
    lines.grow_by = 0;
    lines.room = 0;
    lines.count = 0;
    if (!DAT_00a3d224)
        return 0;
    RECT rect = DAT_00a3d224->inner_place();
    FUN_006598d0(text, rect.right - rect.left - 10, 1, g_looks[50]->found_font(0), &lines);
    for (int i = 0; i < lines.count; i++)
        show_message_line(&lines.elements[i]);
    lines.destruct();
    return 1;
}

// A line shown, the last
extern "C" int __stdcall show_message_line(const WideText *text)
{
    WideText unused;
    unused.init();
    RECT rect = { 0, 0, 0, 0 };
    if (!DAT_00a3d224) {
        unused.release();
        return 0;
    }
    while (DAT_00a3d1f0.count >= DAT_0075207c)
        FUN_00653ba0();
    int above;
    FUN_00652310(&above);
    rect = DAT_00a3d224->inner_place();
    int height = g_looks[50]->found_font(0)->line();
    if (above) {
        rect.bottom += (DAT_0075207c + 1) * height;
        rect.top = rect.bottom - height;
    } else {
        rect.bottom = rect.top - 2 * height;
        rect.top = rect.bottom - height;
    }
    Class_0073bcb0 *line = (Class_0073bcb0 *)allocate_cleared(sizeof(Class_0073bcb0));
    line = line ? line->construct() : 0;
    line->make_text(text->buffer->text, 0x9080000c, &rect, DAT_00a3d224, 0xffff,
                    g_looks[50]);
    line->control_flags |= 0x800000;
    DAT_00a3d1f0.insert(DAT_0075207c - 1, line, 1);
    unused.release();
    return 1;
}
