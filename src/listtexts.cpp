// A list's texts in bytes, its size to hold them all, and a combo box's list
// made (ListControl and ComboList, src/widgets.cpp).
#include <windows.h>
#include "widgets.h"
#include "mission.h"
#include "controls.h"
#include "pages.h"

int ListControl::get_byte_line(int line, ByteText *text)
{
    Text held;
    int length;
    if (line < 0 || line >= texts.count) {
        length = -1;
    } else {
        {
            Text taken(texts.elements[line]);
            held.ref(&taken);
        }
        length = held.buffer->length;
    }
    {
        ByteText bytes;
        held.to_bytes(&bytes);
        text->ref(&bytes);
        bytes.release();
    }
    return length;
}

int ListControl::add_byte_lines(FileNameArray *lines)
{
    for (int i = 0; i < lines->count; i++) {
        ByteText bytes;
        bytes.make(lines->elements[i].chars());
        WideText wide;
        bytes.to_wide(&wide);
        int added;
        {
            WideText::Buffer *held = wide.buffer;
            held->references++;
            added = add_last(held->text);
            if (--held->references == 0)
                deallocate(held);
        }
        wide.destroy();
        bytes.destroy();
        if (added == -1)
            return 0;
    }
    return 1;
}

// Its place without the frame, then with the frame's pieces around
void ListControl::fit_to_lines(int wide)
{
    RECT client = inner_place();
    client.right = client.left + wide;
    client.bottom = client.top;
    for (int i = 0; i < texts.count; i++) {
        ListLine *line = shown_lines.elements[i];
        unsigned flags = control_flags;
        const WCHAR *text = line->line_text.chars();
        GameFont *font = line->look->state_font(line->state());
        SIZE size = measure_text(text, flags, font,
                                 flags & 0x10 ? width(line->inner_place()) : -1, 0);
        client.bottom += size.cy;
    }
    make_shown_lines(&client, 0);
    client.left -= width(look->held_piece(0, 3));
    client.right += width(look->held_piece(0, 4));
    client.bottom += height(look->held_piece(0, 2));
    client.top -= height(look->held_piece(0, 1));
    place_bare(&client);
}

ComboList *ComboList::construct()
{
    ListControl::construct();
    set_vftable(this, &vftable);
    return this;
}
