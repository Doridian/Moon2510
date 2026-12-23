// Tabs (Class_0073b520, src/widgets.cpp): made, and a page put among them.
#include <windows.h>
#include "widgets.h"
#include "controls.h"

int Class_0073b520::FUN_00639560(unsigned flags, const RECT *rect, Class_0073c8d0 *window, int id,
                                 Class_0073c898 *look)
{
    RECT place = *rect;
    if (!look)
        look = DAT_00a3d2ec[8];
    Class_0073c898 *label = DAT_00a3d2ec[look->held_values(0, 2)[0]];
    if ((int)flags >= 0) {
        to_pixels(place);
        int top = window->FUN_006676d0().top;
        OffsetRect(&place, window->FUN_006676d0().left, top);
    }
    // Below its labels
    int high = label->field_c;
    Type_006cde90 found;
    found.field_0 = 0;
    look->field_10.find(0, found);
    Class_0073c894 *state = found.field_0;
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
int Class_0073b520::FUN_00639730(int index, Class_0073c5d0 *page, const WCHAR *name,
                                 Class_0073c898 *look)
{
    RECT place = FUN_006676d0();
    if (!look)
        look = DAT_00a3d2ec[field_1c->called_values(0, 2)[0]];
    if (index < 0 || index > field_7c.field_8)
        return 0;
    const RECT &left = look->piece(0, 3);
    const RECT &right = look->piece(0, 4);
    int across = right.right + left.right - right.left - left.left;
    if (name && (wcslen(name) || look->field_8 - across <= 0))
        across += FUN_00665980(name, 0, look->called_font_first(0), -1, 0).cx;
    else
        across = look->field_8;
    const RECT &top = field_1c->freed_piece(0, 1);
    place.bottom = top.bottom - top.top + field_20.top;
    place.top = place.bottom - look->field_c;
    if (index < field_7c.field_8)
        place.left = field_7c.field_4[index]->field_20.left;
    else if (index)
        place.left = field_7c.field_4[field_7c.field_8 - 1]->field_20.right;
    place.right = place.left + across;
    Class_0073c548 *label = (Class_0073c548 *)FUN_006f32e0(sizeof *label);
    if (label) {
        label->FUN_0065efc0();
        label->field_58 = 0;
        label->field_5c.field_0 = 0;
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
    field_7c.insert_at(index, label, 1);
    field_68.insert_at(index, page, 1);
    page->field_90 = this;
    RECT client = FUN_006676d0();
    page->FUN_00667b20(client.left - page->field_20.left, client.top - page->field_20.top);
    label->give_up();
    for (int i = index + 1; i < field_7c.field_8; i++)
        field_7c.field_4[i]->FUN_00667b20(across, 0);
    if (field_90 >= index)
        field_90++;
    show(index);
    return 1;
}
