// The menus (src/menu.h): their items chosen by the mouse, and their places.
#include <windows.h>
#include "globals.h"
#include "looks.h"
#include "menu.h"

// The null item the slots are cleared with
static Class_0073c9f8 *const DAT_0073c9f4 = 0;

extern "C" float DAT_00a3d2dc;          // the height a dialog's units are scaled by
extern "C" float DAT_00a3d2e0;          // and the width
extern "C" int DAT_00a3d238, DAT_00a3d23c;      // the screen's size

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
    for (; count; count--, elements++)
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
    field_5c.release();
    field_5c.field_0 = 0;
    Class_0073c8d0::FUN_0065f090();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

__forceinline void Class_0073c9f8::set_up(Class_0073ca8c *menu, DWORD bits, int id, const WCHAR *key,
                                            DWORD more)
{
    field_64 = menu;
    field_60 = id;
    if (!key)
        field_5c.assign(LSDAT_0077ae2c);
    else {
        char bytes[260];
        LS_00715ee0(bytes, key, sizeof bytes);
        LSType_00715ff0 text;
        text.field_0 = 0;
        look_up_text(&text, bytes);
        field_5c.ref(&text);
        text.release();
    }
    field_58 = (bits & MF_MENUBARBREAK) >> 3 | (bits & MF_DISABLED) >> 1 | more
        | (bits & MF_POPUP) << 12 | (bits & MF_SEPARATOR) << 6 | (bits & MF_CHECKED ? 0xc : 0);
}

int Class_0073c9f8::FUN_006699e0(Class_0073ca8c *menu, DWORD bits, int id, const WCHAR *key)
{
    set_up(menu, bits, id, key);
    return 1;
}

int Class_0073c9f8::FUN_00669ac0()
{
    if (field_8.field_4) {
        Class_0073c8bc **images = field_8.field_4;
        for (int count = field_8.field_8; count; count--, images++)
            if (*images)
                (*images)->FUN_00462c20();
        FUN_0071e2bc(field_8.field_4);
        field_8.field_4 = 0;
    }
    field_8.field_c = 0;
    field_8.field_8 = 0;
    field_58 &= ~0x8000;
    return 0;
}

int Class_0073c9f8::FUN_00669b20()
{
    if (field_58 & 0x8000)
        FUN_00668980(this);
    give_up();
    return 1;
}

int Class_0073c9f8::FUN_00669b50()
{
    if (field_58 & 0x4000)
        return -1;
    return field_58 & 0x3fff;
}

void Class_0073c9f8::FUN_00669b70(int a)
{
    Class_0073c8d0::FUN_00667640(0);
}

// Pressed: the menus closed when it's outside them, or the item there pressed
int Class_0073c9f8::FUN_00669b80(int x, int y, int keys)
{
    if (!root()->field_84) {
        assign_item_called(root()->field_84, this);
        FUN_006681b0(this, 1);
        return 1;
    }
    Class_0073c9f8 *item = root()->FUN_0066b330(x, y);
    if (!item) {
        root()->FUN_0066b500();
        root()->field_84->FUN_0066a210(0);
        clear_item(root()->field_84);
        root()->field_7c((Class_0073b1bc *)root(), 0x10, 0, 0);
        FUN_006681b0(0, 0);
        return 1;
    }
    Class_0073ca8c *top = root();
    assign_item(top->field_84, item);
    if (top->field_84 != this)
        return root()->field_84->FUN_00667c90_s17(x, y, keys);
    return 1;
}

Class_0073ca8c *Class_0073ca8c::FUN_00669d30()
{
    Class_0073ca8c *menu = this;
    Class_0073ca8c *up;
    while ((up = menu->field_64) != 0)
        menu = up;
    return menu;
}

int Class_0073c9f8::FUN_00669d50(int x, int y, int keys)
{
    if (!root()->field_84)
        return -1;
    Class_0073c9f8 *item = root()->FUN_0066b330(x, y);
    if (item) {
        if (item != this)
            return item->FUN_00667c90(x, y, keys);
        FUN_0066a1e0(this);
        set_bits(2);
        assign_item(root()->field_84, this);
    } else {
        root()->field_84->FUN_0066a210(0);
        clear_bits(2);
        assign_item(root()->field_84, root());
    }
    return -1;
}

int Class_0073c9f8::FUN_00669ea0(int x, int y, int keys)
{
    Class_0073c9f8 *item = root()->FUN_0066b330(x, y);
    if (!item)
        return 0;
    if (item != this)
        return item->FUN_00667c90_s18(x, y, keys);
    if (item->field_58 & 0x10000)
        return 0;
    root()->FUN_0066b500();
    root()->field_84->FUN_0066a210(0);
    clear_item(root()->field_84);
    FUN_006681b0(0, 0);
    if (field_58 & 4)
        turn(~field_58 & 8);
    root()->field_7c((Class_0073b1bc *)root(), 0x111, field_60, 0);
    return 1;
}

int Class_0073c9f8::FUN_00669fe0(int focus)
{
    if (focus) {
        assign_item(root()->field_84, root());
    } else {
        root()->FUN_0066b500();
        if (root()->field_84) {
            root()->field_84->FUN_0066a210(0);
            clear_item(root()->field_84);
        }
        root()->field_7c((Class_0073b1bc *)root(), 0x10, 0, 0);
    }
    return 1;
}

void Class_0073c9f8::FUN_0066a1e0(Class_0073c9f8 *item)
{
    field_64->FUN_0066a1e0(item);
    set_bits(2);
}

void Class_0073c9f8::FUN_0066a210(Class_0073c9f8 *item)
{
    clear_bits(2);
    field_64->FUN_0066a210(item);
}

int Class_0073c9f8::FUN_0066a100(RECT *rect, unsigned where, Class_0073c898 *look)
{
    if (field_58 & 0x8000) {
        field_58 ^= 0x8000;
        FUN_00668980(this);
    }
    if (!look)
        look = DAT_00a3d2ec[1];
    field_58 = field_58 & ~0x4038 | (field_58 & 0x10000 | 0x8060000) >> 13 & where;
    if (!FUN_00667a40(rect, look, field_58 & 0x3fff))
        return 0;
    if (!Class_0073c8d0::FUN_0065f100(rect, look))
        return 0;
    int index = DAT_00a3d2b0.count();
    if (index >= DAT_00a3d2b0.count())
        DAT_00a3d2b0.set_size(index + 1);
    assign_window(DAT_00a3d2b0.field_4[index], this);
    field_58 |= 0x8000;
    FUN_0065f2c0();
    return 1;
}

// --- a menu ---------------------------------------------------------------------------

Class_0073ca8c *Class_0073ca8c::FUN_0066a240(unsigned flags)
{
    if (field_84)
        field_84->give_up();
    destroy_array(&field_68);
    keep_vftable(this, &Class_0073c9f8::vftable);
    field_5c.release();
    field_5c.field_0 = 0;
    Class_0073c8d0::FUN_0065f090();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

__forceinline void Class_0073ca8c::construct_items()
{
    set_vftable(&field_68, &Class_0073cb20::vftable);
    field_68.field_4 = 0;
    field_68.field_10 = 0;
    field_68.field_c = 0;
    field_68.field_8 = 0;
    *(Class_0073c9f8 *volatile *)&field_84 = 0;
    set_vftable(this, &Class_0073ca8c::vftable);
}

Class_0073ca8c *Class_0073ca8c::FUN_0066a300(HMENU menu)
{
    construct_item();
    set_up(0, 0, 0, 0);
    construct_items();
    FUN_0066a3d0(menu);
    return this;
}

__forceinline void Class_0073ca8c::close_items()
{
    for (int i = field_68.field_8 - 1; i >= 0; i--) {
        field_68.field_4[i]->FUN_00669b20();
        field_68.remove_at(i);
    }
}

// Made of one of Windows' menus
__forceinline Class_0073ca8c *Class_0073ca8c::construct_menu(HMENU menu)
{
    construct_item();
    FUN_006699e0(0, 0, 0, 0);
    construct_items();
    FUN_0066a3d0(menu);
    return this;
}

int Class_0073ca8c::FUN_0066a3d0(HMENU menu)
{
    int i;
    for (i = field_68.field_8 - 1; i >= 0; i--) {
        field_68.field_4[i]->FUN_00669b20();
        field_68.remove_at(i);
    }
    field_58 &= ~0x8000;
    int count = GetMenuItemCount(menu);
    for (i = 0; i < count; i++) {
        MENUITEMINFO info;
        char text[260];
        memset(&info, 0, sizeof info);
        memset(text, 0, sizeof text);
        info.cbSize = sizeof info;
        info.fMask = MIIM_STATE | MIIM_ID | MIIM_SUBMENU | MIIM_TYPE;
        info.dwTypeData = text;
        info.cch = sizeof text;
        GetMenuItemInfo(menu, i, TRUE, &info);
        unsigned bits = info.fType & MFT_SEPARATOR;
        if (info.hSubMenu)
            bits |= MF_POPUP;
        if (info.fState & MFS_CHECKED)
            bits |= MF_CHECKED;
        if (info.fState & MFS_GRAYED)
            bits |= MF_GRAYED;
        if (info.fState & MFS_GRAYED)
            bits |= MF_DISABLED;
        if (info.fType & MFT_MENUBARBREAK)
            bits |= MF_MENUBARBREAK;
        LSType_00715ff0 key;
        key.init();
        if (info.dwTypeData) {
            Type_006fe590 name;
            LSType_00715ff0 wide;
            name.make(info.dwTypeData);
            name.LS_00717dd0(&wide);
            key.ref(&wide);
            wide.release();
            name.release();
        }
        unsigned item;
        if (info.hSubMenu) {
            Class_0073ca8c *made = (Class_0073ca8c *)FUN_006f32e0(sizeof(Class_0073ca8c));
            item = (unsigned)(made ? made->construct_menu(info.hSubMenu) : 0);
        } else {
            item = info.wID;
        }
        FUN_0066a6a0(-1, bits | MF_BYPOSITION, item, key.chars());
        key.release();
    }
    return 1;
}

int Class_0073ca8c::FUN_0066a5d0()
{
    close_items();
    if (field_58 & 0x8000)
        FUN_00668980(this);
    give_up();
    return 1;
}

// MFC's InsertAt, inline, the slots after the last let go of by one call or
// another
#define INSERT_ITEM(index, item, LET_GO)                                                    \
    {                                                                                       \
        Class_0073cb20 *items = &field_68;                                                  \
        int at = index, count = 1;                                                          \
        int size = items->field_8;                                                          \
        if (at >= size) {                                                                   \
            items->set_size(at + count);                                                    \
        } else {                                                                            \
            items->set_size(size + count);                                                  \
            LET_GO(&items->field_4[size], count);                                           \
            FUN_0071eb10(&items->field_4[at + count], &items->field_4[at],                  \
                         (size - at) * sizeof *items->field_4);                             \
            items->make_elements((WindowSlot *)&items->field_4[at], count);                 \
        }                                                                                   \
        for (; count; count--)                                                                     \
            assign_item(items->field_4[at++], item);                                        \
    }

__forceinline void let_go_called(Class_0073c9f8 **items, int count)
{
    for (Type_006cde90 *gone = (Type_006cde90 *)items; count; count--, gone++)
        gone->FUN_006cde90();
}

int Class_0073ca8c::FUN_0066a6a0(unsigned index, unsigned bits, unsigned item, const WCHAR *key)
{
    if (index >= (unsigned)field_68.field_8 && index != -1)
        return 0;
    if (index == -1)
        index = field_68.field_8;
    if (bits & MF_POPUP) {
        Class_0073ca8c *menu = (Class_0073ca8c *)item;
        menu->set_up(this, bits, -1, key, 8);
        INSERT_ITEM(index, menu, let_go_called)
    } else {
        Class_0073c9f8 *made = (Class_0073c9f8 *)FUN_006f32e0(sizeof(Class_0073c9f8));
        if (made) {
            made->construct_item();
            made->set_up(this, bits, item, key);
            item = (unsigned)made;
        } else {
            item = 0;
        }
        INSERT_ITEM(index, (Class_0073c9f8 *)item, items->free_elements)
    }
    return 1;
}

int Class_0073ca8c::FUN_0066ab10(RECT *rect, unsigned where, Class_0073c898 *look)
{
    RECT place = *rect;
    field_1c = look;
    if (!look)
        field_1c = DAT_00a3d2ec[1];
    field_20 = *rect;
    int count = field_68.field_8;
    if (!field_64 && !(where & 8)) {
        if (where & 2) {
            rect->top = place.bottom - (int)(DAT_00a3d2dc * 16.0f);
            place.top = rect->top;
        } else {
            rect->bottom = place.top - (int)(DAT_00a3d2dc * -16.0f);
            place.bottom = rect->bottom;
        }
        int back = where & 1;           // from the right
        if (back)
            place.left = place.right - (int)(DAT_00a3d2e0 * 130.0f);
        else
            place.right = place.left - (int)(DAT_00a3d2e0 * -130.0f);
        for (int i = 0; i < count; i++) {
            Class_0073c9f8 *item = field_68.field_4[back ? count - 1 - i : i];
            if (item->field_58 & 0x20000)
                continue;
            if (!item->FUN_0066a100(&place, 0x30, field_1c))
                return 0;
            if (i < count - 1) {
                int step = back ? (int)(DAT_00a3d2e0 * -260.0f) : (int)(DAT_00a3d2e0 * 260.0f);
                OffsetRect(&place, step, 0);
            }
        }
        if (back)
            rect->left = place.left;
        else
            rect->right = place.right;
        return 1;
    }
    if (field_64 && !Class_0073c9f8::FUN_0066a100(rect, where, look))
        return 0;
    unsigned bits = (field_64 ? 0x4000 : 0) | where | 8;
    int width;
    int height = FUN_0066afa0(&bits, &width);
    int first = 0;
    int column = 0;
    do {
        place = FUN_0066b1b0(bits, width, column++);
        int fits = FUN_0066aec0(first, bits, height);
        for (int i = 0; i < fits; i++) {
            int index = bits & 2 ? fits - 1 - i : i;
            if (!FUN_0066ae00(index + first, first, fits + first - 1, &bits, &place))
                continue;
            Class_0073c9f8 *item = field_68.field_4[index + first];
            if (!item->FUN_0066a100(&place, bits, field_1c))
                return 0;
        }
        first += fits;
    } while (first < count);
    return 1;
}

int Class_0073ca8c::FUN_0066aec0(int index, unsigned where, int height)
{
    RECT rect = { 0, 0, 1, 1 };
    int count = field_68.field_8;
    int tall = 0;
    int next = index;
    for (; next < count && tall < height; next++)
        tall += FUN_0066ae00(next, index, count - 1, &where, &rect);
    if (tall <= height && next == count)
        return next - index;
    if (!next)
        return 0;
    // The last again, as the last of its column
    tall -= FUN_0066ae00(next - 1, index, count - 1, &where, &rect);
    tall += FUN_0066ae00(next - 1, index, next - 1, &where, &rect);
    if (tall <= height)
        return next - index;
    return next - index - 1;
}

// Its text's size in a look, without the look's own width
__forceinline SIZE Class_0073c9f8::size(Class_0073c898 *look)
{
    SIZE size = FUN_00665980(field_5c.chars(), 5, look->called_font_first(0), -1, 0);
    size.cx -= look->field_8;
    return size;
}

int Class_0073ca8c::FUN_0066afa0(unsigned *where, int *width)
{
    RECT screen;
    screen.left = 0;
    screen.top = 0;
    screen.right = (int)DAT_009dcfc8;
    screen.bottom = (int)DAT_009dcfc4;
    *width = 0;
    int i;
    for (i = 0; i < field_68.field_8; i++) {
        Class_0073c9f8 *item = field_68.field_4[i];
        int wide = item->size(DAT_00a3d2ec[1]).cx;
        if (wide > *width)
            *width = wide;
    }
    *where &= ~4;
    // Below or above, wherever it fits, or where there's more
    int room = FUN_0066b1b0(2, 0, 0).top;
    int other = screen.bottom - FUN_0066b1b0(0, 0, 0).bottom;
    int swap;
    if (!(*where & 2)) {
        swap = room;
        room = other;
        other = swap;
    }
    int count = field_68.field_8;
    if (FUN_0066aec0(0, *where, room) < count) {
        if (other > room) {
            *where ^= 2;
            room = other;
        }
        int count = field_68.field_8;
        if (FUN_0066aec0(0, *where, room) < count)
            *where |= 4;
    }
    int columns = 1;
    i = FUN_0066aec0(0, *where, room);
    while (i < field_68.field_8) {
        columns++;
        i += FUN_0066aec0(i, *where, room);
    }
    i = room;
    // To the left or to the right
    room = FUN_0066b1b0(1, *width, 0).right;
    other = screen.right - FUN_0066b1b0(0, *width, 0).left;
    if (!(*where & 1)) {
        swap = room;
        room = other;
        other = swap;
    }
    if (room < *width * columns) {
        if (other < *width * columns)
            return -1;
        *where ^= 1;
    }
    return i;
}

// An item of the array held while it's looked at (an MFC GetAt that returns
// a counted pointer)
struct HeldItem {
    __forceinline HeldItem(Class_0073c9f8 *item) : field_0(item)
    {
        if (field_0)
            ++field_0->field_4;
    }
    __forceinline ~HeldItem()
    {
        if (field_0)
            field_0->give_up();
    }
    __forceinline Class_0073c9f8 *operator->() const { return field_0; }
    __forceinline Class_0073ca8c *menu() const { return (Class_0073ca8c *)field_0; }

    Class_0073c9f8 *field_0;
};

// The same let go of by a call
struct HeldItemCalled {
    __forceinline HeldItemCalled(Class_0073c9f8 *item) : field_0(item)
    {
        if (field_0)
            ++field_0->field_4;
    }
    __forceinline ~HeldItemCalled()
    {
        if (field_0)
            field_0->FUN_00462c20();
    }
    __forceinline Class_0073c9f8 *operator->() const { return field_0; }

    Class_0073c9f8 *field_0;
};

// Held and let go of at once
__forceinline Class_0073c9f8 *held_once(Class_0073c9f8 *item)
{
    if (item) {
        ++item->field_4;
        item->give_up();
    }
    return item;
}

Class_0073c9f8 *Class_0073ca8c::FUN_0066b330(int x, int y)
{
    for (int i = 0; i < field_68.field_8; i++) {
        if (HeldItemCalled(field_68.field_4[i])->is_open()
            && !HeldItemCalled(field_68.field_4[i])->is_line()
            && HeldItemCalled(field_68.field_4[i])->field_8.field_8
            && HeldItemCalled(field_68.field_4[i])->is_shown()) {
            if (HeldItem(field_68.field_4[i])->holds(x, y))
                return held_once(field_68.field_4[i]);
            if (HeldItem(field_68.field_4[i])->field_58 & 0x10000) {
                Class_0073c9f8 *found;
                if ((found = HeldItem(field_68.field_4[i]).menu()->FUN_0066b330(x, y)) != 0)
                    return found;
            }
        }
    }
    return 0;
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
    if (field_64)
        return 0;
    if (procedure)
        field_7c = procedure;
    else
        field_7c = FUN_0066b320;
    clear_item(field_84);
    field_80 = 0;
    if (flags & 8)
        field_58 |= 0x10000;
    else
        field_58 &= ~0x10000;
    if (!FUN_0066a100(rect, flags, 0))
        return 0;
    field_7c((Class_0073b1bc *)this, 1, 0, a);
    return 1;
}

int Class_0073ca8c::FUN_0066ae00(int index, int first, int last, unsigned *where, RECT *rect)
{
    *where &= ~0x30;
    if (field_68.field_4[index]->field_58 & 0x20000)
        return 0;
    if (index == first)
        *where |= 0x10;
    if (index == last)
        *where |= 0x20;
    if (index > first && field_68.field_4[index - 1]->field_58 & 0x20000)
        *where |= 0x10;
    if (index < last && field_68.field_4[index + 1]->field_58 & 0x20000)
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
    if (field_64 && (field_58 & 0x10008) != 0x10008) {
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
    for (int i = field_68.field_8 - 1; i >= 0; i--)
        field_68.field_4[i]->clear_bits(0x4000);
}

int Class_0073ca8c::FUN_0066b230(int x, int y, int keys)
{
    if (!Class_0073c9f8::FUN_00669b80(x, y, keys))
        return 0;
    if (root()->field_84 == this)
        show_items();
    return 1;
}

int Class_0073ca8c::FUN_0066b2a0(int x, int y, int keys)
{
    if (!Class_0073c9f8::FUN_00669d50(x, y, keys))
        return -1;
    if (root()->field_84 == this && field_58 & 0x10000)
        show_items();
    return -1;
}

void Class_0073ca8c::FUN_0066b500()
{
    for (int i = 0; i < field_68.field_8; i++) {
        if (field_68.field_4[i]->field_58 & 0x10000)
            ((Class_0073ca8c *)field_68.field_4[i])->FUN_0066b500();
        if (root() != this || root()->field_58 & 0x10000) {
            if (!(field_68.field_4[i]->field_58 & 0x20000))
                field_68.field_4[i]->set_bits(0x4000);
        }
    }
}

void Class_0073ca8c::FUN_0066b580(Class_0073c9f8 *item)
{
    if (!(field_58 & 2) && field_64) {
        field_64->FUN_0066a1e0(item);
        set_bits(2);
    } else if (root()->field_84) {
        Class_0073c9f8 *chosen = root()->field_84;
        if (chosen != root())
            root()->field_84->FUN_0066a210(this);
    }
}

void Class_0073ca8c::FUN_0066b630(Class_0073c9f8 *item)
{
    if (this != item && field_64) {
        clear_bits(2);
        field_64->FUN_0066a210(item);
    }
}
