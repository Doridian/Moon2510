// A list let go of, and the arrays it has: their deleting destructors
#include <windows.h>
#include "widgets.h"
#include "array.h"
#include "collection.h"

__forceinline void destruct(ListTextArray *array)
{
    set_vftable(array, &ListTextArray::vftable);
    if (array->elements) {
        destruct_strings(array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

ListTextArray *ListTextArray::deleting_destructor(unsigned flags)
{
    destruct(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

TextSizeArray *TextSizeArray::own_deleting_destructor(unsigned flags)
{
    array_destruct(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

ListLineArray *ListLineArray::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    if (elements) {
        ListLine **line = elements;
        for (int count = this->count; count; count--, line++) {
            ListLine *gone = *line;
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

ListControl *ListControl::own_deleting_destructor(unsigned flags)
{
    set_vftable(&shown_lines, &ListLineArray::vftable);
    if (shown_lines.elements) {
        HeldReference *line = (HeldReference *)shown_lines.elements;
        for (int count = shown_lines.count; count; count--, line++)
            line->let_go_called();
        deallocate(shown_lines.elements);
        shown_lines.elements = 0;
    }
    set_vftable(&shown_lines, &ArrayRoot::vftable);
    array_destruct(&line_data);
    array_destruct(&selected_marks);
    array_destruct(&text_sizes);
    ::destruct(&texts);
    // The scrolled control's, inline
    set_vftable(this, &ScrollControl::vftable);
    if (focus)
        focus->release_reference();
    if (corner)
        corner->release_reference();
    if (bar_upright)
        bar_upright->release_reference();
    if (bar_across)
        bar_across->release_reference();
    Control::destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}
