// The menus (src/menu.h): their items chosen by the mouse, and their places.
#include <windows.h>
#include "globals.h"
#include "looks.h"
#include "menu.h"

// The null item the slots are cleared with
static MenuItem *const DAT_0073c9f4 = 0;

extern "C" float DAT_00a3d2dc;          // the height a dialog's units are scaled by
extern "C" float g_screen_scale;        // and the width
extern "C" int g_screen_width, g_screen_height;  // the screen's size

extern "C" void __stdcall FUN_006681b0(Window *window, int mouse);

__forceinline void assign_item(MenuItem *&slot, MenuItem *item)
{
    MenuItem *old = slot;
    slot = item;
    if (item)
        ++item->references;
    if (old)
        old->give_up();
}

// The same with the old one let go of by a call
__forceinline void assign_item_called(MenuItem *&slot, MenuItem *item)
{
    MenuItem *old = slot;
    slot = item;
    if (item)
        ++item->references;
    if (old)
        old->release_reference();
}

__forceinline void destroy_elements(MenuItem **elements, int count)
{
    for (; count; count--, elements++)
        if (*elements)
            (*elements)->give_up();
}

__forceinline void clear_item(MenuItem *&slot)
{
    MenuItem *none = DAT_0073c9f4;
    if (slot)
        slot->give_up();
    slot = none;
}

MenuItem *MenuItem::FUN_00669990(unsigned flags)
{
    keep_vftable(this, &MenuItem::vftable);
    field_5c.release();
    field_5c.buffer = 0;
    Window::destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

__forceinline void MenuItem::set_up(MenuWindow *menu, DWORD bits, int id, const WCHAR *key,
                                            DWORD more)
{
    field_64 = menu;
    field_60 = id;
    if (!key)
        field_5c.assign(g_empty_wide_text);
    else {
        char bytes[260];
        LS_00715ee0(bytes, key, sizeof bytes);
        WideText text;
        text.buffer = 0;
        look_up_text(&text, bytes);
        field_5c.ref(&text);
        text.release();
    }
    item_flags = (bits & MF_MENUBARBREAK) >> 3 | (bits & MF_DISABLED) >> 1 | more
        | (bits & MF_POPUP) << 12 | (bits & MF_SEPARATOR) << 6 | (bits & MF_CHECKED ? 0xc : 0);
}

int MenuItem::FUN_006699e0(MenuWindow *menu, DWORD bits, int id, const WCHAR *key)
{
    set_up(menu, bits, id, key);
    return 1;
}

int MenuItem::FUN_00669ac0()
{
    if (images.elements) {
        WindowLook **images = this->images.elements;
        for (int count = this->images.count; count; count--, images++)
            if (*images)
                (*images)->release_reference();
        deallocate(this->images.elements);
        this->images.elements = 0;
    }
    images.room = 0;
    images.count = 0;
    item_flags &= ~0x8000;
    return 0;
}

int MenuItem::FUN_00669b20()
{
    if (item_flags & 0x8000)
        FUN_00668980(this);
    give_up();
    return 1;
}

int MenuItem::FUN_00669b50()
{
    if (item_flags & 0x4000)
        return -1;
    return item_flags & 0x3fff;
}

void MenuItem::FUN_00669b70(int a)
{
    Window::FUN_00667640(0);
}

// Pressed: the menus closed when it's outside them, or the item there pressed
int MenuItem::FUN_00669b80(int x, int y, int keys)
{
    if (!root()->field_84) {
        assign_item_called(root()->field_84, this);
        FUN_006681b0(this, 1);
        return 1;
    }
    MenuItem *item = root()->FUN_0066b330(x, y);
    if (!item) {
        root()->FUN_0066b500();
        root()->field_84->FUN_0066a210(0);
        clear_item(root()->field_84);
        root()->field_7c((Dialog *)root(), 0x10, 0, 0);
        FUN_006681b0(0, 0);
        return 1;
    }
    MenuWindow *top = root();
    assign_item(top->field_84, item);
    if (top->field_84 != this)
        return root()->field_84->FUN_00667c90_s17(x, y, keys);
    return 1;
}

MenuWindow *MenuWindow::FUN_00669d30()
{
    MenuWindow *menu = this;
    MenuWindow *up;
    while ((up = menu->field_64) != 0)
        menu = up;
    return menu;
}

int MenuItem::FUN_00669d50(int x, int y, int keys)
{
    if (!root()->field_84)
        return -1;
    MenuItem *item = root()->FUN_0066b330(x, y);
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

int MenuItem::FUN_00669ea0(int x, int y, int keys)
{
    MenuItem *item = root()->FUN_0066b330(x, y);
    if (!item)
        return 0;
    if (item != this)
        return item->FUN_00667c90_s18(x, y, keys);
    if (item->item_flags & 0x10000)
        return 0;
    root()->FUN_0066b500();
    root()->field_84->FUN_0066a210(0);
    clear_item(root()->field_84);
    FUN_006681b0(0, 0);
    if (item_flags & 4)
        turn(~item_flags & 8);
    root()->field_7c((Dialog *)root(), 0x111, field_60, 0);
    return 1;
}

int MenuItem::FUN_00669fe0(int focus)
{
    if (focus) {
        assign_item(root()->field_84, root());
    } else {
        root()->FUN_0066b500();
        if (root()->field_84) {
            root()->field_84->FUN_0066a210(0);
            clear_item(root()->field_84);
        }
        root()->field_7c((Dialog *)root(), 0x10, 0, 0);
    }
    return 1;
}

void MenuItem::FUN_0066a1e0(MenuItem *item)
{
    field_64->FUN_0066a1e0(item);
    set_bits(2);
}

void MenuItem::FUN_0066a210(MenuItem *item)
{
    clear_bits(2);
    field_64->FUN_0066a210(item);
}

int MenuItem::FUN_0066a100(RECT *rect, unsigned where, Look *look)
{
    if (item_flags & 0x8000) {
        item_flags ^= 0x8000;
        FUN_00668980(this);
    }
    if (!look)
        look = g_looks[1];
    item_flags = item_flags & ~0x4038 | (item_flags & 0x10000 | 0x8060000) >> 13 & where;
    if (!FUN_00667a40(rect, look, item_flags & 0x3fff))
        return 0;
    if (!Window::FUN_0065f100(rect, look))
        return 0;
    int index = DAT_00a3d2b0.size();
    if (index >= DAT_00a3d2b0.size())
        DAT_00a3d2b0.set_size(index + 1);
    assign_window(DAT_00a3d2b0.elements[index], this);
    item_flags |= 0x8000;
    update();
    return 1;
}

// --- a menu ---------------------------------------------------------------------------

MenuWindow *MenuWindow::FUN_0066a240(unsigned flags)
{
    if (field_84)
        field_84->give_up();
    destroy_array(&items);
    keep_vftable(this, &MenuItem::vftable);
    field_5c.release();
    field_5c.buffer = 0;
    Window::destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

__forceinline void MenuWindow::construct_items()
{
    set_vftable(&items, &Class_0073cb20::vftable);
    items.elements = 0;
    items.grow_by = 0;
    items.room = 0;
    items.count = 0;
    *(MenuItem *volatile *)&field_84 = 0;
    set_vftable(this, &MenuWindow::vftable);
}

MenuWindow *MenuWindow::construct(HMENU menu)
{
    construct_item();
    set_up(0, 0, 0, 0);
    construct_items();
    FUN_0066a3d0(menu);
    return this;
}

__forceinline void MenuWindow::close_items()
{
    for (int i = items.count - 1; i >= 0; i--) {
        items.elements[i]->FUN_00669b20();
        items.remove_at(i);
    }
}

// Made of one of Windows' menus
__forceinline MenuWindow *MenuWindow::construct_menu(HMENU menu)
{
    construct_item();
    FUN_006699e0(0, 0, 0, 0);
    construct_items();
    FUN_0066a3d0(menu);
    return this;
}

int MenuWindow::FUN_0066a3d0(HMENU menu)
{
    int i;
    for (i = items.count - 1; i >= 0; i--) {
        items.elements[i]->FUN_00669b20();
        items.remove_at(i);
    }
    item_flags &= ~0x8000;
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
        WideText key;
        key.init();
        if (info.dwTypeData) {
            ByteText name;
            WideText wide;
            name.make(info.dwTypeData);
            name.to_wide(&wide);
            key.ref(&wide);
            wide.release();
            name.release();
        }
        size_t item;
        if (info.hSubMenu) {
            MenuWindow *made = (MenuWindow *)allocate_cleared(sizeof(MenuWindow));
            item = (size_t)(made ? made->construct_menu(info.hSubMenu) : 0);
        } else {
            item = info.wID;
        }
        insert_item(-1, bits | MF_BYPOSITION, item, key.chars());
        key.release();
    }
    return 1;
}

int MenuWindow::FUN_0066a5d0()
{
    close_items();
    if (item_flags & 0x8000)
        FUN_00668980(this);
    give_up();
    return 1;
}

// MFC's InsertAt, inline, the slots after the last let go of by one call or
// another
#define INSERT_ITEM(index, item, LET_GO)                                                    \
    {                                                                                       \
        Class_0073cb20 *items = &this->items;                                               \
        int at = index, count = 1;                                                          \
        int size = items->count;                                                            \
        if (at >= size) {                                                                   \
            items->set_size(at + count);                                                    \
        } else {                                                                            \
            items->set_size(size + count);                                                  \
            LET_GO(&items->elements[size], count);                                          \
            FUN_0071eb10(&items->elements[at + count], &items->elements[at],                \
                         (size - at) * sizeof *items->elements);                            \
            items->make_elements((WindowSlot *)&items->elements[at], count);                \
        }                                                                                   \
        for (; count; count--)                                                                     \
            assign_item(items->elements[at++], item);                                       \
    }

__forceinline void let_go_called(MenuItem **items, int count)
{
    for (HeldReference *gone = (HeldReference *)items; count; count--, gone++)
        gone->FUN_006cde90();
}

int MenuWindow::insert_item(unsigned index, unsigned bits, size_t item, const WCHAR *key)
{
    if (index >= (unsigned)items.count && index != -1)
        return 0;
    if (index == -1)
        index = items.count;
    if (bits & MF_POPUP) {
        MenuWindow *menu = (MenuWindow *)item;
        menu->set_up(this, bits, -1, key, 8);
        INSERT_ITEM(index, menu, let_go_called)
    } else {
        MenuItem *made = (MenuItem *)allocate_cleared(sizeof(MenuItem));
        if (made) {
            made->construct_item();
            made->set_up(this, bits, item, key);
            item = (size_t)made;
        } else {
            item = 0;
        }
        INSERT_ITEM(index, (MenuItem *)item, items->free_elements)
    }
    return 1;
}

int MenuWindow::FUN_0066ab10(RECT *rect, unsigned where, Look *look)
{
    RECT place = *rect;
    this->look = look;
    if (!look)
        this->look = g_looks[1];
    screen_place = *rect;
    int count = items.count;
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
            place.left = place.right - (int)(g_screen_scale * 130.0f);
        else
            place.right = place.left - (int)(g_screen_scale * -130.0f);
        for (int i = 0; i < count; i++) {
            MenuItem *item = items.elements[back ? count - 1 - i : i];
            if (item->item_flags & 0x20000)
                continue;
            if (!item->FUN_0066a100(&place, 0x30, this->look))
                return 0;
            if (i < count - 1) {
                int step = back ? (int)(g_screen_scale * -260.0f) : (int)(g_screen_scale * 260.0f);
                OffsetRect(&place, step, 0);
            }
        }
        if (back)
            rect->left = place.left;
        else
            rect->right = place.right;
        return 1;
    }
    if (field_64 && !MenuItem::FUN_0066a100(rect, where, look))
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
            MenuItem *item = items.elements[index + first];
            if (!item->FUN_0066a100(&place, bits, this->look))
                return 0;
        }
        first += fits;
    } while (first < count);
    return 1;
}

int MenuWindow::FUN_0066aec0(int index, unsigned where, int height)
{
    RECT rect = { 0, 0, 1, 1 };
    int count = items.count;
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
__forceinline SIZE MenuItem::size(Look *look)
{
    SIZE size = measure_text(field_5c.chars(), 5, look->called_font_first(0), -1, 0);
    size.cx -= look->width;
    return size;
}

int MenuWindow::FUN_0066afa0(unsigned *where, int *width)
{
    RECT screen;
    screen.left = 0;
    screen.top = 0;
    screen.right = (int)DAT_009dcfc8;
    screen.bottom = (int)DAT_009dcfc4;
    *width = 0;
    int i;
    for (i = 0; i < items.count; i++) {
        MenuItem *item = items.elements[i];
        int wide = item->size(g_looks[1]).cx;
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
    int count = items.count;
    if (FUN_0066aec0(0, *where, room) < count) {
        if (other > room) {
            *where ^= 2;
            room = other;
        }
        int count = items.count;
        if (FUN_0066aec0(0, *where, room) < count)
            *where |= 4;
    }
    int columns = 1;
    i = FUN_0066aec0(0, *where, room);
    while (i < items.count) {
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
    __forceinline HeldItem(MenuItem *item) : field_0(item)
    {
        if (field_0)
            ++field_0->references;
    }
    __forceinline ~HeldItem()
    {
        if (field_0)
            field_0->give_up();
    }
    __forceinline MenuItem *operator->() const { return field_0; }
    __forceinline MenuWindow *menu() const { return (MenuWindow *)field_0; }

    MenuItem *field_0;
};

// The same let go of by a call
struct HeldItemCalled {
    __forceinline HeldItemCalled(MenuItem *item) : field_0(item)
    {
        if (field_0)
            ++field_0->references;
    }
    __forceinline ~HeldItemCalled()
    {
        if (field_0)
            field_0->release_reference();
    }
    __forceinline MenuItem *operator->() const { return field_0; }

    MenuItem *field_0;
};

// Held and let go of at once
__forceinline MenuItem *held_once(MenuItem *item)
{
    if (item) {
        ++item->references;
        item->give_up();
    }
    return item;
}

MenuItem *MenuWindow::FUN_0066b330(int x, int y)
{
    for (int i = 0; i < items.count; i++) {
        if (HeldItemCalled(items.elements[i])->is_open()
            && !HeldItemCalled(items.elements[i])->is_line()
            && HeldItemCalled(items.elements[i])->images.count
            && HeldItemCalled(items.elements[i])->is_shown()) {
            if (HeldItem(items.elements[i])->holds(x, y))
                return held_once(items.elements[i]);
            if (HeldItem(items.elements[i])->item_flags & 0x10000) {
                MenuItem *found;
                if ((found = HeldItem(items.elements[i]).menu()->FUN_0066b330(x, y)) != 0)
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
        deallocate(this);
    return this;
}

extern "C" int __stdcall FUN_0066b320(Dialog *window, unsigned message, int id, int param)
{
    return 1;
}

int MenuWindow::FUN_0066aa70(RECT *rect, int (__stdcall *procedure)(Dialog *window,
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
        item_flags |= 0x10000;
    else
        item_flags &= ~0x10000;
    if (!FUN_0066a100(rect, flags, 0))
        return 0;
    field_7c((Dialog *)this, 1, 0, a);
    return 1;
}

int MenuWindow::FUN_0066ae00(int index, int first, int last, unsigned *where, RECT *rect)
{
    *where &= ~0x30;
    if (items.elements[index]->item_flags & 0x20000)
        return 0;
    if (index == first)
        *where |= 0x10;
    if (index == last)
        *where |= 0x20;
    if (index > first && items.elements[index - 1]->item_flags & 0x20000)
        *where |= 0x10;
    if (index < last && items.elements[index + 1]->item_flags & 0x20000)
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

RECT MenuWindow::FUN_0066b1b0(unsigned char where, int width, int column)
{
    RECT rect;
    rect.top = 0;
    rect.bottom = 0;
    if (field_64 && (item_flags & 0x10008) != 0x10008) {
        rect = screen_place;
    } else {
        if (where & 2)
            rect.top = screen_place.bottom;
        else
            rect.bottom = screen_place.top;
        if (where & 1) {
            rect.right = screen_place.left;
            rect.left = rect.right - (column + 1) * width;
        } else {
            rect.left = screen_place.right;
            rect.right = (column + 1) * width + rect.left;
        }
    }
    return rect;
}

__forceinline void MenuWindow::show_items()
{
    for (int i = items.count - 1; i >= 0; i--)
        items.elements[i]->clear_bits(0x4000);
}

int MenuWindow::FUN_0066b230(int x, int y, int keys)
{
    if (!MenuItem::FUN_00669b80(x, y, keys))
        return 0;
    if (root()->field_84 == this)
        show_items();
    return 1;
}

int MenuWindow::FUN_0066b2a0(int x, int y, int keys)
{
    if (!MenuItem::FUN_00669d50(x, y, keys))
        return -1;
    if (root()->field_84 == this && item_flags & 0x10000)
        show_items();
    return -1;
}

void MenuWindow::FUN_0066b500()
{
    for (int i = 0; i < items.count; i++) {
        if (items.elements[i]->item_flags & 0x10000)
            ((MenuWindow *)items.elements[i])->FUN_0066b500();
        if (root() != this || root()->item_flags & 0x10000) {
            if (!(items.elements[i]->item_flags & 0x20000))
                items.elements[i]->set_bits(0x4000);
        }
    }
}

void MenuWindow::FUN_0066b580(MenuItem *item)
{
    if (!(item_flags & 2) && field_64) {
        field_64->FUN_0066a1e0(item);
        set_bits(2);
    } else if (root()->field_84) {
        MenuItem *chosen = root()->field_84;
        if (chosen != root())
            root()->field_84->FUN_0066a210(this);
    }
}

void MenuWindow::FUN_0066b630(MenuItem *item)
{
    if (this != item && field_64) {
        clear_bits(2);
        field_64->FUN_0066a210(item);
    }
}
