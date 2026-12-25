// The menus (src/menu.h): their items chosen by the mouse, and their places.
#include <windows.h>
#include "globals.h"
#include "looks.h"
#include "menu.h"

// The null item the slots are cleared with
static MenuItem *const g_null_menu_item = 0;

extern "C" float g_dialog_unit_scale;   // the height a dialog's units are scaled by
extern "C" float g_screen_scale;        // and the width
extern "C" int g_screen_width, g_screen_height;  // the screen's size

extern "C" void __stdcall give_keys_to(Window *window, int mouse);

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
    MenuItem *none = g_null_menu_item;
    if (slot)
        slot->give_up();
    slot = none;
}

MenuItem *MenuItem::own_deleting_destructor(unsigned flags)
{
    keep_vftable(this, &MenuItem::vftable);
    item_text.release();
    item_text.buffer = 0;
    Window::destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

__forceinline void MenuItem::set_up(MenuWindow *menu, DWORD bits, int id, const WCHAR *key,
                                            DWORD more)
{
    this->menu = menu;
    this->id = id;
    if (!key)
        item_text.assign(g_empty_wide_text);
    else {
        char bytes[260];
        wide_to_bytes(bytes, key, sizeof bytes);
        WideText text;
        text.buffer = 0;
        look_up_text(&text, bytes);
        item_text.ref(&text);
        text.release();
    }
    item_flags = (bits & MF_MENUBARBREAK) >> 3 | (bits & MF_DISABLED) >> 1 | more
        | (bits & MF_POPUP) << 12 | (bits & MF_SEPARATOR) << 6 | (bits & MF_CHECKED ? 0xc : 0);
}

int MenuItem::make_item(MenuWindow *menu, DWORD bits, int id, const WCHAR *key)
{
    set_up(menu, bits, id, key);
    return 1;
}

int MenuItem::own_close_window()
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

int MenuItem::close_menu()
{
    if (item_flags & 0x8000)
        remove_shown_window(this);
    give_up();
    return 1;
}

int MenuItem::own_state()
{
    if (item_flags & 0x4000)
        return -1;
    return item_flags & 0x3fff;
}

void MenuItem::own_draw_window(int how)
{
    Window::draw_window(0);
}

// Pressed: the menus closed when it's outside them, or the item there pressed
int MenuItem::own_left_pressed(int x, int y, int keys)
{
    if (!root()->chosen_item) {
        assign_item_called(root()->chosen_item, this);
        give_keys_to(this, 1);
        return 1;
    }
    MenuItem *item = root()->item_at(x, y);
    if (!item) {
        root()->hide_items();
        root()->chosen_item->close_from_item(0);
        clear_item(root()->chosen_item);
        root()->menu_procedure((Dialog *)root(), 0x10, 0, 0);
        give_keys_to(0, 0);
        return 1;
    }
    MenuWindow *top = root();
    assign_item(top->chosen_item, item);
    if (top->chosen_item != this)
        return root()->chosen_item->left_pressed(x, y, keys);
    return 1;
}

MenuWindow *MenuWindow::outermost_menu()
{
    MenuWindow *menu = this;
    MenuWindow *up;
    while ((up = menu->menu) != 0)
        menu = up;
    return menu;
}

int MenuItem::own_mouse_moved(int x, int y, int keys)
{
    if (!root()->chosen_item)
        return -1;
    MenuItem *item = root()->item_at(x, y);
    if (item) {
        if (item != this)
            return item->mouse_moved(x, y, keys);
        item_chosen(this);
        set_bits(2);
        assign_item(root()->chosen_item, this);
    } else {
        root()->chosen_item->close_from_item(0);
        clear_bits(2);
        assign_item(root()->chosen_item, root());
    }
    return -1;
}

int MenuItem::own_left_released(int x, int y, int keys)
{
    MenuItem *item = root()->item_at(x, y);
    if (!item)
        return 0;
    if (item != this)
        return item->left_released(x, y, keys);
    if (item->item_flags & 0x10000)
        return 0;
    root()->hide_items();
    root()->chosen_item->close_from_item(0);
    clear_item(root()->chosen_item);
    give_keys_to(0, 0);
    if (item_flags & 4)
        turn(~item_flags & 8);
    root()->menu_procedure((Dialog *)root(), 0x111, id, 0);
    return 1;
}

int MenuItem::own_set_focus(int focus)
{
    if (focus) {
        assign_item(root()->chosen_item, root());
    } else {
        root()->hide_items();
        if (root()->chosen_item) {
            root()->chosen_item->close_from_item(0);
            clear_item(root()->chosen_item);
        }
        root()->menu_procedure((Dialog *)root(), 0x10, 0, 0);
    }
    return 1;
}

void MenuItem::item_chosen(MenuItem *item)
{
    menu->item_chosen(item);
    set_bits(2);
}

void MenuItem::close_from_item(MenuItem *item)
{
    clear_bits(2);
    menu->close_from_item(item);
}

int MenuItem::open_menu(RECT *rect, unsigned where, Look *look)
{
    if (item_flags & 0x8000) {
        item_flags ^= 0x8000;
        remove_shown_window(this);
    }
    if (!look)
        look = g_looks[1];
    item_flags = item_flags & ~0x4038 | (item_flags & 0x10000 | 0x8060000) >> 13 & where;
    if (!cut_to_look_size(rect, look, item_flags & 0x3fff))
        return 0;
    if (!Window::open_window(rect, look))
        return 0;
    int index = g_shown_windows.size();
    if (index >= g_shown_windows.size())
        g_shown_windows.set_size(index + 1);
    assign_window(g_shown_windows.elements[index], this);
    item_flags |= 0x8000;
    update();
    return 1;
}

// --- a menu ---------------------------------------------------------------------------

MenuWindow *MenuWindow::own_deleting_destructor(unsigned flags)
{
    if (chosen_item)
        chosen_item->give_up();
    destroy_array(&items);
    keep_vftable(this, &MenuItem::vftable);
    item_text.release();
    item_text.buffer = 0;
    Window::destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

__forceinline void MenuWindow::construct_items()
{
    set_vftable(&items, &MenuItemArray::vftable);
    items.elements = 0;
    items.grow_by = 0;
    items.room = 0;
    items.count = 0;
    *(MenuItem *volatile *)&chosen_item = 0;
    set_vftable(this, &MenuWindow::vftable);
}

MenuWindow *MenuWindow::construct(HMENU menu)
{
    construct_item();
    set_up(0, 0, 0, 0);
    construct_items();
    make_items(menu);
    return this;
}

__forceinline void MenuWindow::close_items()
{
    for (int i = items.count - 1; i >= 0; i--) {
        items.elements[i]->close_menu();
        items.remove_at(i);
    }
}

// Made of one of Windows' menus
__forceinline MenuWindow *MenuWindow::construct_menu(HMENU menu)
{
    construct_item();
    make_item(0, 0, 0, 0);
    construct_items();
    make_items(menu);
    return this;
}

int MenuWindow::make_items(HMENU menu)
{
    int i;
    for (i = items.count - 1; i >= 0; i--) {
        items.elements[i]->close_menu();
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

int MenuWindow::own_close_menu()
{
    close_items();
    if (item_flags & 0x8000)
        remove_shown_window(this);
    give_up();
    return 1;
}

// MFC's InsertAt, inline, the slots after the last let go of by one call or
// another
#define INSERT_ITEM(index, item, LET_GO)                                                    \
    {                                                                                       \
        MenuItemArray *items = &this->items;                                                \
        int at = index, count = 1;                                                          \
        int size = items->count;                                                            \
        if (at >= size) {                                                                   \
            items->set_size(at + count);                                                    \
        } else {                                                                            \
            items->set_size(size + count);                                                  \
            LET_GO(&items->elements[size], count);                                          \
            move_bytes(&items->elements[at + count], &items->elements[at],                  \
                       (size - at) * sizeof *items->elements);                              \
            items->make_elements((WindowSlot *)&items->elements[at], count);                \
        }                                                                                   \
        for (; count; count--)                                                                     \
            assign_item(items->elements[at++], item);                                       \
    }

__forceinline void let_go_called(MenuItem **items, int count)
{
    for (HeldReference *gone = (HeldReference *)items; count; count--, gone++)
        gone->let_go_called();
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

int MenuWindow::own_open_menu(RECT *rect, unsigned where, Look *look)
{
    RECT place = *rect;
    this->look = look;
    if (!look)
        this->look = g_looks[1];
    screen_place = *rect;
    int count = items.count;
    if (!menu && !(where & 8)) {
        if (where & 2) {
            rect->top = place.bottom - (int)(g_dialog_unit_scale * 16.0f);
            place.top = rect->top;
        } else {
            rect->bottom = place.top - (int)(g_dialog_unit_scale * -16.0f);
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
            if (!item->open_menu(&place, 0x30, this->look))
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
    if (menu && !MenuItem::open_menu(rect, where, look))
        return 0;
    unsigned bits = (menu ? 0x4000 : 0) | where | 8;
    int width;
    int height = choose_place(&bits, &width);
    int first = 0;
    int column = 0;
    do {
        place = column_place(bits, width, column++);
        int fits = items_in_column(first, bits, height);
        for (int i = 0; i < fits; i++) {
            int index = bits & 2 ? fits - 1 - i : i;
            if (!item_place(index + first, first, fits + first - 1, &bits, &place))
                continue;
            MenuItem *item = items.elements[index + first];
            if (!item->open_menu(&place, bits, this->look))
                return 0;
        }
        first += fits;
    } while (first < count);
    return 1;
}

int MenuWindow::items_in_column(int index, unsigned where, int height)
{
    RECT rect = { 0, 0, 1, 1 };
    int count = items.count;
    int tall = 0;
    int next = index;
    for (; next < count && tall < height; next++)
        tall += item_place(next, index, count - 1, &where, &rect);
    if (tall <= height && next == count)
        return next - index;
    if (!next)
        return 0;
    // The last again, as the last of its column
    tall -= item_place(next - 1, index, count - 1, &where, &rect);
    tall += item_place(next - 1, index, next - 1, &where, &rect);
    if (tall <= height)
        return next - index;
    return next - index - 1;
}

// Its text's size in a look, without the look's own width
__forceinline SIZE MenuItem::size(Look *look)
{
    SIZE size = measure_text(item_text.chars(), 5, look->called_font_first(0), -1, 0);
    size.cx -= look->width;
    return size;
}

int MenuWindow::choose_place(unsigned *where, int *width)
{
    RECT screen;
    screen.left = 0;
    screen.top = 0;
    screen.right = (int)g_screen_width_float;
    screen.bottom = (int)g_screen_height_float;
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
    int room = column_place(2, 0, 0).top;
    int other = screen.bottom - column_place(0, 0, 0).bottom;
    int swap;
    if (!(*where & 2)) {
        swap = room;
        room = other;
        other = swap;
    }
    int count = items.count;
    if (items_in_column(0, *where, room) < count) {
        if (other > room) {
            *where ^= 2;
            room = other;
        }
        int count = items.count;
        if (items_in_column(0, *where, room) < count)
            *where |= 4;
    }
    int columns = 1;
    i = items_in_column(0, *where, room);
    while (i < items.count) {
        columns++;
        i += items_in_column(i, *where, room);
    }
    i = room;
    // To the left or to the right
    room = column_place(1, *width, 0).right;
    other = screen.right - column_place(0, *width, 0).left;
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
    __forceinline HeldItem(MenuItem *item) : item(item)
    {
        if (this->item)
            ++this->item->references;
    }
    __forceinline ~HeldItem()
    {
        if (item)
            item->give_up();
    }
    __forceinline MenuItem *operator->() const { return item; }
    __forceinline MenuWindow *menu() const { return (MenuWindow *)item; }

    MenuItem *item;
};

// The same let go of by a call
struct HeldItemCalled {
    __forceinline HeldItemCalled(MenuItem *item) : item(item)
    {
        if (this->item)
            ++this->item->references;
    }
    __forceinline ~HeldItemCalled()
    {
        if (item)
            item->release_reference();
    }
    __forceinline MenuItem *operator->() const { return item; }

    MenuItem *item;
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

MenuItem *MenuWindow::item_at(int x, int y)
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
                if ((found = HeldItem(items.elements[i]).menu()->item_at(x, y)) != 0)
                    return found;
            }
        }
    }
    return 0;
}

MenuItemArray *MenuItemArray::FUN_0066b670(unsigned flags)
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

int MenuWindow::show_menu(RECT *rect, int (__stdcall *procedure)(Dialog *window,
                                                                 unsigned message, int id,
                                                                 int param),
                          unsigned flags, int a)
{
    if (menu)
        return 0;
    if (procedure)
        menu_procedure = procedure;
    else
        menu_procedure = FUN_0066b320;
    clear_item(chosen_item);
    field_80 = 0;
    if (flags & 8)
        item_flags |= 0x10000;
    else
        item_flags &= ~0x10000;
    if (!open_menu(rect, flags, 0))
        return 0;
    menu_procedure((Dialog *)this, 1, 0, a);
    return 1;
}

int MenuWindow::item_place(int index, int first, int last, unsigned *where, RECT *rect)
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
    int tall = (int)(g_dialog_unit_scale * 16.0f);
    if (*where & 2) {
        rect->bottom = rect->top;
        rect->top -= tall;
    } else {
        rect->top = rect->bottom;
        rect->bottom += tall;
    }
    return rect->bottom - rect->top;
}

RECT MenuWindow::column_place(unsigned char where, int width, int column)
{
    RECT rect;
    rect.top = 0;
    rect.bottom = 0;
    if (menu && (item_flags & 0x10008) != 0x10008) {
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

int MenuWindow::own_left_pressed(int x, int y, int keys)
{
    if (!MenuItem::own_left_pressed(x, y, keys))
        return 0;
    if (root()->chosen_item == this)
        show_items();
    return 1;
}

int MenuWindow::own_mouse_moved(int x, int y, int keys)
{
    if (!MenuItem::own_mouse_moved(x, y, keys))
        return -1;
    if (root()->chosen_item == this && item_flags & 0x10000)
        show_items();
    return -1;
}

void MenuWindow::hide_items()
{
    for (int i = 0; i < items.count; i++) {
        if (items.elements[i]->item_flags & 0x10000)
            ((MenuWindow *)items.elements[i])->hide_items();
        if (root() != this || root()->item_flags & 0x10000) {
            if (!(items.elements[i]->item_flags & 0x20000))
                items.elements[i]->set_bits(0x4000);
        }
    }
}

void MenuWindow::own_item_chosen(MenuItem *item)
{
    if (!(item_flags & 2) && menu) {
        menu->item_chosen(item);
        set_bits(2);
    } else if (root()->chosen_item) {
        MenuItem *chosen = root()->chosen_item;
        if (chosen != root())
            root()->chosen_item->close_from_item(this);
    }
}

void MenuWindow::own_close_from_item(MenuItem *item)
{
    if (this != item && menu) {
        clear_bits(2);
        menu->close_from_item(item);
    }
}
