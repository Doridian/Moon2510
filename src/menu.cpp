// The menus (src/menu.h): their items chosen by the mouse, and their places.
#include <windows.h>
#include "globals.h"
#include "looks.h"
#include "menu.h"

// The null item the slots are cleared with
extern "C" Class_0073c9f8 *const DAT_0073c9f4;

extern "C" float DAT_00a3d2dc;          // the height a dialog's units are scaled by

extern "C" void __stdcall FUN_006681b0(Class_0073c8d0 *window, int mouse);

__forceinline void assign_item(Class_0073c9f8 *&slot, Class_0073c9f8 *item)
{
    Class_0073c9f8 *old = slot;
    slot = item;
    if (item)
        ++item->field_4;
    if (old)
        old->give_up();
}

// The same with the old one let go of by a call
__forceinline void assign_item_called(Class_0073c9f8 *&slot, Class_0073c9f8 *item)
{
    Class_0073c9f8 *old = slot;
    slot = item;
    if (item)
        ++item->field_4;
    if (old)
        old->FUN_00462c20();
}

__forceinline void destroy_elements(Class_0073c9f8 **elements, int count)
{
    for (; count--; elements++)
        if (*elements)
            (*elements)->give_up();
}

__forceinline void clear_item(Class_0073c9f8 *&slot)
{
    Class_0073c9f8 *none = DAT_0073c9f4;
    if (slot)
        slot->give_up();
    slot = none;
}

Class_0073c9f8 *Class_0073c9f8::FUN_00669990(unsigned flags)
{
    keep_vftable(this, &Class_0073c9f8::vftable);
    field_38.release();
    field_38.field_0 = 0;
    Class_0073c8d0::FUN_0065f090();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0073c9f8::FUN_006699e0(Class_0073ca8c *menu, DWORD bits, int id, const char *key)
{
    field_40 = menu;
    field_3c = id;
    if (!key)
        field_38.assign(DAT_00759e7c);
    else
        DAT_00757544(&field_38, key);
    field_34 = ((bits & 2) | (bits & 0x20) >> 2) >> 1 | ((bits & 0x800) | (bits & 0x10) << 6) << 6
        | (bits & 8 ? 0xc : 0);
    return 1;
}

int Class_0073c9f8::FUN_00669ac0()
{
    if (field_8.field_4) {
        Class_0073c8bc **images = field_8.field_4;
        for (int count = field_8.field_8; count--; images++)
            if (*images)
                (*images)->FUN_00462c20();
        FUN_0071e2bc(field_8.field_4);
        field_8.field_4 = 0;
    }
    field_8.field_c = 0;
    field_8.field_8 = 0;
    field_34 &= ~0x8000;
    return 0;
}

int Class_0073c9f8::FUN_00669b20()
{
    if (field_34 & 0x8000)
        FUN_00668980(this);
    give_up();
    return 1;
}

int Class_0073c9f8::FUN_00669b50()
{
    if (field_34 & 0x4000)
        return -1;
    return field_34 & 0x3fff;
}

void Class_0073c9f8::FUN_00669b70(int a)
{
    Class_0073c8d0::FUN_00667640(0);
}

// Pressed: the menus closed when it's outside them, or the item there pressed
int Class_0073c9f8::FUN_00669b80(int x, int y, int keys)
{
    if (!root()->field_60) {
        assign_item_called(root()->field_60, this);
        FUN_006681b0(this, 1);
        return 1;
    }
    Class_0073c9f8 *item = root()->FUN_0066b330(x, y);
    if (!item) {
        root()->FUN_0066b500();
        root()->field_60->FUN_0066a210(0);
        clear_item(root()->field_60);
        root()->field_58((Class_0073b1bc *)root(), 0x10, 0, 0);
        FUN_006681b0(0, 0);
        return 1;
    }
    Class_0073ca8c *top = root();
    assign_item(top->field_60, item);
    if (top->field_60 != this)
        return root()->field_60->FUN_00667c90_s17(x, y, keys);
    return 1;
}

Class_0073ca8c *Class_0073ca8c::FUN_00669d30()
{
    Class_0073ca8c *menu = this;
    Class_0073ca8c *up;
    while ((up = menu->field_40) != 0)
        menu = up;
    return menu;
}

int Class_0073c9f8::FUN_00669d50(int x, int y, int keys)
{
    if (!root()->field_60)
        return 1;
    Class_0073c9f8 *item = root()->FUN_0066b330(x, y);
    if (item) {
        if (item != this)
            return item->FUN_00667c90(x, y, keys);
        FUN_0066a1e0(this);
        set_bits(2);
        assign_item(root()->field_60, this);
    } else {
        root()->field_60->FUN_0066a210(0);
        clear_bits(2);
        assign_item(root()->field_60, root());
    }
    return 1;
}

int Class_0073c9f8::FUN_00669ea0(int x, int y, int keys)
{
    Class_0073c9f8 *item = root()->FUN_0066b330(x, y);
    if (!item)
        return 0;
    if (item != this)
        return item->FUN_00667c90_s18(x, y, keys);
    if (item->field_34 & 0x10000)
        return 0;
    root()->FUN_0066b500();
    root()->field_60->FUN_0066a210(0);
    clear_item(root()->field_60);
    FUN_006681b0(0, 0);
    if (field_34 & 4)
        turn(~field_34 & 8);
    root()->field_58((Class_0073b1bc *)root(), 0x111, field_3c, 0);
    return 1;
}

void Class_0073c9f8::FUN_0066a1e0(Class_0073c9f8 *item)
{
    field_40->FUN_0066a1e0(item);
    set_bits(2);
}

void Class_0073c9f8::FUN_0066a210(Class_0073c9f8 *item)
{
    clear_bits(2);
    field_40->FUN_0066a210(item);
}

int Class_0073c9f8::FUN_0066a100(RECT *rect, unsigned where, Class_0073c898 *look)
{
    if (field_34 & 0x8000) {
        field_34 ^= 0x8000;
        FUN_00668980(this);
    }
    if (!look)
        look = DAT_00a3d2ec[1];
    field_34 = field_34 & ~0x4038 | (field_34 & 0x10000 | 0x8060000) >> 13 & where;
    if (!FUN_00667a40(rect, look, field_34 & 0x3fff))
        return 0;
    if (!Class_0073c8d0::FUN_0065f100(rect, look))
        return 0;
    int index = DAT_00a3d2b0.count();
    if (index >= DAT_00a3d2b0.count())
        DAT_00a3d2b0.set_size(index + 1);
    assign_window(DAT_00a3d2b0.field_4[index], this);
    field_34 |= 0x8000;
    FUN_0065f2c0();
    return 1;
}

// --- a menu ---------------------------------------------------------------------------

Class_0073ca8c *Class_0073ca8c::FUN_0066a240(unsigned flags)
{
    if (field_60)
        field_60->give_up();
    destroy_array(&field_44);
    keep_vftable(this, &Class_0073c9f8::vftable);
    field_38.release();
    field_38.field_0 = 0;
    Class_0073c8d0::FUN_0065f090();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073cb20 *Class_0073cb20::FUN_0066b670(unsigned flags)
{
    destroy_array(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

extern "C" int __stdcall FUN_0066b320(Class_0073b1bc *window, unsigned message, int id, int param)
{
    return 1;
}

int Class_0073ca8c::FUN_0066aa70(RECT *rect, int (__stdcall *procedure)(Class_0073b1bc *window,
                                                                        unsigned message, int id,
                                                                        int param),
                                 unsigned flags, int a)
{
    if (field_40)
        return 0;
    if (procedure)
        field_58 = procedure;
    else
        field_58 = FUN_0066b320;
    clear_item(field_60);
    field_5c = 0;
    if (flags & 8)
        field_34 |= 0x10000;
    else
        field_34 &= ~0x10000;
    if (!FUN_0066a100(rect, flags, 0))
        return 0;
    field_58((Class_0073b1bc *)this, 1, 0, a);
    return 1;
}

int Class_0073ca8c::FUN_0066ae00(int index, int first, int last, unsigned *where, RECT *rect)
{
    *where &= ~0x30;
    if (field_44.field_4[index]->field_34 & 0x20000)
        return 0;
    if (index == first)
        *where |= 0x10;
    if (index == last)
        *where |= 0x20;
    if (index > first && field_44.field_4[index - 1]->field_34 & 0x20000)
        *where |= 0x10;
    if (index < last && field_44.field_4[index + 1]->field_34 & 0x20000)
        *where |= 0x20;
    int tall = (int)(DAT_00a3d2dc * 16.0f);
    if (*where & 2) {
        rect->bottom = rect->top;
        rect->top -= tall;
    } else {
        rect->top = rect->bottom;
        rect->bottom += tall;
    }
    return rect->bottom - rect->top;
}

RECT Class_0073ca8c::FUN_0066b1b0(unsigned char where, int width, int column)
{
    RECT rect;
    rect.top = 0;
    rect.bottom = 0;
    if (field_40 && (field_34 & 0x10008) != 0x10008) {
        rect = field_20;
    } else {
        if (where & 2)
            rect.top = field_20.bottom;
        else
            rect.bottom = field_20.top;
        if (where & 1) {
            rect.right = field_20.left;
            rect.left = rect.right - (column + 1) * width;
        } else {
            rect.left = field_20.right;
            rect.right = (column + 1) * width + rect.left;
        }
    }
    return rect;
}

__forceinline void Class_0073ca8c::show_items()
{
    for (int i = field_44.field_8 - 1; i >= 0; i--)
        field_44.field_4[i]->clear_bits(0x4000);
}

int Class_0073ca8c::FUN_0066b230(int x, int y, int keys)
{
    if (!Class_0073c9f8::FUN_00669b80(x, y, keys))
        return 0;
    if (root()->field_60 == this)
        show_items();
    return 1;
}

int Class_0073ca8c::FUN_0066b2a0(int x, int y, int keys)
{
    if (!Class_0073c9f8::FUN_00669d50(x, y, keys))
        return 0;
    if (root()->field_60 == this && field_34 & 0x10000)
        show_items();
    return 1;
}

void Class_0073ca8c::FUN_0066b500()
{
    for (int i = 0; i < field_44.field_8; i++) {
        if (field_44.field_4[i]->field_34 & 0x10000)
            ((Class_0073ca8c *)field_44.field_4[i])->FUN_0066b500();
        if (root() != this || root()->field_34 & 0x10000) {
            if (!(field_44.field_4[i]->field_34 & 0x20000))
                field_44.field_4[i]->set_bits(0x4000);
        }
    }
}

void Class_0073ca8c::FUN_0066b580(Class_0073c9f8 *item)
{
    if (!(field_34 & 2) && field_40) {
        field_40->FUN_0066a1e0(item);
        set_bits(2);
    } else if (root()->field_60) {
        Class_0073c9f8 *chosen = root()->field_60;
        if (chosen != root())
            root()->field_60->FUN_0066a210(this);
    }
}

void Class_0073ca8c::FUN_0066b630(Class_0073c9f8 *item)
{
    if (this != item && field_40) {
        clear_bits(2);
        field_40->FUN_0066a210(item);
    }
}
