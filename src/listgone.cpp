// A list let go of, and the arrays it has: their deleting destructors
#include <windows.h>
#include "widgets.h"
#include "array.h"
#include "collection.h"

__forceinline void destruct(LSClass_00759cf0 *array)
{
    set_vftable(array, &LSClass_00759cf0::vftable);
    if (array->elements) {
        destruct_strings(array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

LSClass_00759cf0 *LSClass_00759cf0::deleting_destructor(unsigned flags)
{
    destruct(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

LSClass_00759ce0 *LSClass_00759ce0::LS_0064a9a0(unsigned flags)
{
    array_destruct(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

Class_0073b96c *Class_0073b96c::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    if (elements) {
        Class_0073c320 **line = elements;
        for (int count = this->count; count; count--, line++) {
            Class_0073c320 *gone = *line;
            if (gone)
                gone->give_up();
        }
        deallocate(elements);
        elements = 0;
    }
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

ListControl *ListControl::FUN_00632250(unsigned flags)
{
    set_vftable(&shown_lines, &Class_0073b96c::vftable);
    if (shown_lines.elements) {
        HeldReference *line = (HeldReference *)shown_lines.elements;
        for (int count = shown_lines.count; count; count--, line++)
            line->FUN_006cde90();
        deallocate(shown_lines.elements);
        shown_lines.elements = 0;
    }
    set_vftable(&shown_lines, &ArrayRoot::vftable);
    array_destruct(&field_b4);
    array_destruct(&field_a0);
    array_destruct(&field_8c);
    ::destruct(&texts);
    // The scrolled control's, inline
    set_vftable(this, &ScrollControl::vftable);
    if (focus)
        focus->release_reference();
    if (field_70)
        field_70->release_reference();
    if (bar_upright)
        bar_upright->release_reference();
    if (bar_across)
        bar_across->release_reference();
    Control::destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}
