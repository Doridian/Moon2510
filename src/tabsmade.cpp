// Tabs (TabControl, src/widgets.cpp): made, and a page put among them.
#include <windows.h>
#include "widgets.h"
#include "controls.h"

int TabControl::FUN_00639560(unsigned flags, const RECT *rect, Window *window, int id,
                             Look *look)
{
    RECT place = *rect;
    if (!look)
        look = g_looks[8];
    Look *label = g_looks[look->held_values(0, 2)[0]];
    if ((int)flags >= 0) {
        to_pixels(place);
        int top = window->inner_place().top;
        OffsetRect(&place, window->inner_place().left, top);
    }
    // Below its labels
    int high = label->height;
    HeldReference found;
    found.held = 0;
    look->states.find(0, found);
    Class_0073c894 *state = found.held;
    found.let_go();
    place.top += state->field_10[1].top - state->field_10[1].bottom + high;
    unsigned bits = 0;
    if (!(flags & 0x10000000))
        bits = 0x4000;
    if (flags & 0x8000000)
        bits |= 1;
    if (flags & 0x20000)
        bits |= 0x80000000;
    return FUN_0062b080(bits, &place, look, window, id, 0x10);
}

// Its label as wide as its text, or as the look has it, after those before it;
// the page moved to where the pages are, and shown
int TabControl::insert_page(int index, Class_0073c5d0 *page, const WCHAR *name,
                            Look *look)
{
    RECT place = inner_place();
    if (!look)
        look = g_looks[this->look->called_values(0, 2)[0]];
    if (index < 0 || index > labels.count)
        return 0;
    const RECT &left = look->piece(0, 3);
    const RECT &right = look->piece(0, 4);
    int across = right.right + left.right - right.left - left.left;
    if (name && (wcslen(name) || look->width - across <= 0))
        across += measure_text(name, 0, look->called_font_first(0), -1, 0).cx;
    else
        across = look->width;
    const RECT &top = this->look->freed_piece(0, 1);
    place.bottom = top.bottom - top.top + screen_place.top;
    place.top = place.bottom - look->height;
    if (index < labels.count)
        place.left = labels.elements[index]->screen_place.left;
    else if (index)
        place.left = labels.elements[labels.count - 1]->screen_place.right;
    place.right = place.left + across;
    Class_0073c548 *label = (Class_0073c548 *)allocate_cleared(sizeof *label);
    if (label) {
        label->construct();
        label->field_58 = 0;
        label->field_5c.buffer = 0;
        label->field_5c.init();
        set_vftable(label, &Class_0073c548::vftable);
    }
    if (!name)
        name = page->field_58.chars();
    label->field_58 = this;
    label->field_5c.assign(name);
    label->field_60 = FUN_0062b2c0(name);
    if (!label->FUN_0065f100(&place, look))
        return 0;
    labels.insert_at(index, label, 1);
    pages.insert_at(index, page, 1);
    page->field_90 = this;
    RECT client = inner_place();
    page->move_by(client.left - page->screen_place.left, client.top - page->screen_place.top);
    label->give_up();
    for (int i = index + 1; i < labels.count; i++)
        labels.elements[i]->move_by(across, 0);
    if (page_index >= index)
        page_index++;
    show(index);
    return 1;
}
