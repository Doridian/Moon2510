// The messages over the game's views (src/messages.h): a text cut into lines
// and each shown below the others, the oldest gone when there are too many.
#include <windows.h>
#include "messages.h"
#include "array.h"
#include "window.h"

extern "C" void drop_oldest_message();  // the oldest gone, and the others moved up
// Where the newest goes, and whether they're below it
extern "C" RECT __stdcall message_window_place(int *above);

// --- their array ---------------------------------------------------------------------

// The constructor of a line handed over, called where it's pushed
MessageTextArgument *MessageTextArgument::construct(MessageText *line)
{
    text = line;
    if (text)
        ++text->references;
    return this;
}

__forceinline void MessageTextArray::destroy(MessageText **lines, int count)
{
    for (; count; count--, lines++)
        ((HeldReference *)lines)->deleting_destructor(0);
}

// MFC's SetSize, inline
__forceinline void MessageTextArray::size(int size)
{
    if (size == 0) {
        if (elements) {
            destroy(elements, count);
            deallocate(elements);
            elements = 0;
        }
        count = room = 0;
    } else if (!elements) {
        elements = (MessageText **)allocate_cleared(size * sizeof *elements);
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
        MessageText **data = (MessageText **)allocate_cleared(room * sizeof *data);
        memcpy(data, elements, count * sizeof *data);
        make_elements((WindowSlot *)&data[count], size - count);
        deallocate(elements);
        elements = data;
        count = size;
        this->room = room;
    }
}

// MFC's InsertAt: in line in Lost Souls
__forceinline void MessageTextArray::insert(int index, const MessageTextArgument &line, int count)
{
    if (index >= this->count) {
        set_size_called(index + count, -1, 1);
    } else {
        int old = this->count;
        set_size_called(this->count + count, -1, 1);
        free_elements(&elements[old], count);
        move_bytes(&elements[index + count], &elements[index], (old - index) * sizeof *elements);
        make_elements((WindowSlot *)&elements[index], count);
    }
    for (; count; count--)
        assign_window(elements[index++], line.text);
}

// The first game's own: Lost Souls has none
void MessageTextArray::insert_at(int index, MessageTextArgument line, int count)
{
    insert(index, line, count);
}

MessageTextArray *MessageTextArray::deleting_destructor(unsigned flags)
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
    WideTextList lines;
    set_vftable(&lines, &WideTextList::vftable);
    lines.elements = 0;
    lines.grow_by = 0;
    lines.room = 0;
    lines.count = 0;
    if (!g_text_panel)
        return 0;
    RECT rect = g_text_panel->inner_place();
    cut_into_lines(text, rect.right - rect.left - 10, 1, g_looks[50]->found_font(0), &lines);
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
    if (!g_text_panel) {
        unused.release();
        return 0;
    }
    while (g_message_texts.count >= g_most_messages)
        drop_oldest_message();
    int above;
    message_window_place(&above);
    rect = g_text_panel->inner_place();
    int height = g_looks[50]->found_font(0)->line();
    if (above) {
        rect.bottom += (g_most_messages + 1) * height;
        rect.top = rect.bottom - height;
    } else {
        rect.bottom = rect.top - 2 * height;
        rect.top = rect.bottom - height;
    }
    MessageText *line = (MessageText *)allocate_cleared(sizeof(MessageText));
    line = line ? line->construct() : 0;
    line->make_text(text->buffer->text, 0x9080000c, &rect, g_text_panel, 0xffff,
                    g_looks[50]);
    line->control_flags |= 0x800000;
    g_message_texts.insert(g_most_messages - 1, line, 1);
    unused.release();
    return 1;
}
