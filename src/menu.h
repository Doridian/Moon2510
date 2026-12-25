// The menus (0x669990 to 0x66b670): made from one of the program's resources,
// the bar's and those opened from it.
#ifndef E2150_MENU_H
#define E2150_MENU_H

#include "string.h"
#include "window.h"

class MenuWindow;

// A menu's item (0x68 bytes; vtable 0x73c9f8; made in MenuWindow::make_items)
class MenuItem : public Window {
public:
    virtual int close_menu();           // closed, and let go of
    // Shown: its place, where it is in it and its look, or 0 for the usual one
    virtual int open_menu(RECT *rect, unsigned where, Look *look);
    virtual void item_chosen(MenuItem *item);           // chosen, and the menus up to it: by which
    virtual void close_from_item(MenuItem *item);       // and no more

    MenuItem *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor
    // Set up: its menu, the item's type and state in the resource, its id, and its
    // text's key, or 0 without one
    int make_item(MenuWindow *menu, DWORD bits, int id, const WCHAR *key);
    int own_close_window();             // slot 2
    int own_state();                    // slot 10
    void own_draw_window(int a);        // slot 5
    int own_left_pressed(int x, int y, int keys);  // slot 17
    int own_mouse_moved(int x, int y, int keys);  // slot 16
    int own_left_released(int x, int y, int keys);  // slot 18
    int own_set_focus(int focus);       // slot 26: without it, the menus are closed

    // An item as its constructor makes it: of no menu, without a text
    __forceinline void construct_item()
    {
        construct();
        item_text.buffer = 0;
        item_text.init();
        set_vftable(this, &MenuItem::vftable);
    }
    __forceinline void set_up(MenuWindow *menu, DWORD bits, int id, const WCHAR *key,
                              DWORD more = 0);
    __forceinline SIZE size(Look *look);
    __forceinline MenuWindow *root();           // the outermost menu it's in

    __forceinline DWORD is_open() const { return item_flags & 0x8000; }
    __forceinline bool is_line() const { return (item_flags & 0x20000) != 0; }
    __forceinline bool is_shown() const { return !(item_flags & 0x4000); }

    // Bits of its set or cleared, and drawn again if that's a change
    __forceinline void set_bits(DWORD bits)
    {
        DWORD now = item_flags;
        DWORD then = now | bits;
        if (then != now) {
            item_flags = then;
            update();
        }
    }
    __forceinline void clear_bits(DWORD bits)
    {
        DWORD now = item_flags;
        DWORD then = now & ~bits;
        if (then != now) {
            item_flags = then;
            update();
        }
    }
    __forceinline void turn(int on)     // turned on or off
    {
        DWORD now = item_flags;
        DWORD then = on ? now | 8 : now & ~8;
        if (then != now) {
            item_flags = then;
            update();
        }
    }

    static const Vftable vftable;

    DWORD item_flags;                   // bits; 1: chosen, 2: it's one of those that turn on and
                                        // off, 3: on, or it's across, 14: hidden, 15: open, 16: a
                                        // menu that stays, 17: a line between two
    WideText item_text;                   // its text
    int id;                             // its id
    MenuWindow *menu;                   // the menu it's in, or 0
};

// A menu's items (vtable 0x73cb20)
class MenuItemArray : public WindowArray<MenuItem> {
public:
    MenuItemArray *FUN_0066b670(unsigned flags);    // slot 3: the deleting destructor

    static const Vftable vftable;
};

// A menu (0x88 bytes; constructor 0x66a300)
class MenuWindow : public MenuItem {
public:
    MenuWindow *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor
    MenuWindow *construct(HMENU menu);              // the constructor
    // Its items made again, of one of Windows' menus and those in it
    int make_items(HMENU menu);
    // An item put in at an index, or at the end by -1: its bits as AppendMenu has
    // them, with 0x10 the menu it is, which this one takes over, else its id
    int insert_item(unsigned index, unsigned bits, size_t item, const WCHAR *key);
    int own_close_menu();               // slot 33: its items closed too
    // Slot 34: the bar's items side by side, a menu's in columns
    int own_open_menu(RECT *rect, unsigned where, Look *look);
    // How many items from this one on a column of this height has
    int items_in_column(int index, unsigned where, int height);
    // Where its items go, by changing where's bits, and how wide a column is: the
    // height there is, or -1 when they don't fit
    int choose_place(unsigned *where, int *width);
    // Shown: its place, set to what it takes, and who's told of what's chosen
    int show_menu(RECT *rect, int (__stdcall *procedure)(Dialog *window,
                                                         unsigned message, int id, int param),
                  unsigned flags, int a);
    // An item's place, below the one before it or above the one after: its height
    int item_place(int index, int first, int last, unsigned *where, RECT *rect);
    RECT column_place(unsigned char where, int width, int column);  // a column's
    MenuWindow *outermost_menu();       // the outermost menu it's in, or it
    int own_left_pressed(int x, int y, int keys);  // slot 17
    int own_mouse_moved(int x, int y, int keys);  // slot 16
    MenuItem *item_at(int x, int y); // the item at a point, or 0
    void hide_items();                  // its items hidden, and theirs
    void own_item_chosen(MenuItem *item);       // slot 35
    void own_close_from_item(MenuItem *item);   // slot 36

    __forceinline void show_items();
    __forceinline void close_items();
    __forceinline void construct_items();
    __forceinline MenuWindow *construct_menu(HMENU menu);

    static const Vftable vftable;

    MenuItemArray items;                // its items
    int (__stdcall *menu_procedure)(Dialog *window, unsigned message, int id, int param);
    int field_80;
    MenuItem *chosen_item;              // the item chosen, or 0
};

__forceinline MenuWindow *MenuItem::root()
{
    return menu ? menu->outermost_menu() : (MenuWindow *)this;
}

#endif
