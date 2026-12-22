// The menus (0x669990 to 0x66b670): made from one of the program's resources,
// the bar's and those opened from it.
#ifndef E2150_MENU_H
#define E2150_MENU_H

#include "string.h"
#include "window.h"

class Class_0073ca8c;

// A menu's item (0x68 bytes; vtable 0x73c9f8; made in 0x66a3d0)
class Class_0073c9f8 : public Class_0073c8d0 {
public:
    virtual int FUN_00669b20();         // closed, and let go of
    // Shown: its place, where it is in it and its look, or 0 for the usual one
    virtual int FUN_0066a100(RECT *rect, unsigned where, Class_0073c898 *look);
    virtual void FUN_0066a1e0(Class_0073c9f8 *item);    // chosen, and the menus up to it: by which
    virtual void FUN_0066a210(Class_0073c9f8 *item);    // and no more

    Class_0073c9f8 *FUN_00669990(unsigned flags);   // slot 0: the deleting destructor
    // Set up: its menu, the item's type and state in the resource, its id, and its
    // text's key, or 0 without one
    int FUN_006699e0(Class_0073ca8c *menu, DWORD bits, int id, const WCHAR *key);
    int FUN_00669ac0();                 // slot 2
    int FUN_00669b50();                 // slot 10
    void FUN_00669b70(int a);           // slot 5
    int FUN_00669b80(int x, int y, int keys);   // slot 17
    int FUN_00669d50(int x, int y, int keys);   // slot 16
    int FUN_00669ea0(int x, int y, int keys);   // slot 18
    int FUN_00669fe0(int focus);        // slot 26: without it, the menus are closed

    // An item as its constructor makes it: of no menu, without a text
    __forceinline void construct_item()
    {
        FUN_0065efc0();
        field_5c.field_0 = 0;
        field_5c.init();
        set_vftable(this, &Class_0073c9f8::vftable);
    }
    __forceinline void set_up(Class_0073ca8c *menu, DWORD bits, int id, const WCHAR *key,
                              DWORD more = 0);
    __forceinline SIZE size(Class_0073c898 *look);
    __forceinline Class_0073ca8c *root();       // the outermost menu it's in

    __forceinline DWORD is_open() const { return field_58 & 0x8000; }
    __forceinline bool is_line() const { return (field_58 & 0x20000) != 0; }
    __forceinline bool is_shown() const { return !(field_58 & 0x4000); }

    // Bits of its set or cleared, and drawn again if that's a change
    __forceinline void set_bits(DWORD bits)
    {
        DWORD now = field_58;
        DWORD then = now | bits;
        if (then != now) {
            field_58 = then;
            FUN_0065f2c0();
        }
    }
    __forceinline void clear_bits(DWORD bits)
    {
        DWORD now = field_58;
        DWORD then = now & ~bits;
        if (then != now) {
            field_58 = then;
            FUN_0065f2c0();
        }
    }
    __forceinline void turn(int on)     // turned on or off
    {
        DWORD now = field_58;
        DWORD then = on ? now | 8 : now & ~8;
        if (then != now) {
            field_58 = then;
            FUN_0065f2c0();
        }
    }

    static const Vftable vftable;

    DWORD field_58;                     // bits; 1: chosen, 2: it's one of those that turn on and
                                        // off, 3: on, or it's across, 14: hidden, 15: open, 16: a
                                        // menu that stays, 17: a line between two
    LSType_00715ff0 field_5c;             // its text
    int field_60;                       // its id
    Class_0073ca8c *field_64;           // the menu it's in, or 0
};

// A menu's items (vtable 0x73cb20)
class Class_0073cb20 : public WindowArray<Class_0073c9f8> {
public:
    Class_0073cb20 *FUN_0066b670(unsigned flags);   // slot 3: the deleting destructor

    static const Vftable vftable;
};

// A menu (0x88 bytes; constructor 0x66a300)
class Class_0073ca8c : public Class_0073c9f8 {
public:
    Class_0073ca8c *FUN_0066a240(unsigned flags);   // slot 0: the deleting destructor
    Class_0073ca8c *FUN_0066a300(HMENU menu);       // the constructor
    // Its items made again, of one of Windows' menus and those in it
    int FUN_0066a3d0(HMENU menu);
    // An item put in at an index, or at the end by -1: its bits as AppendMenu has
    // them, with 0x10 the menu it is, which this one takes over, else its id
    int FUN_0066a6a0(unsigned index, unsigned bits, unsigned item, const WCHAR *key);
    int FUN_0066a5d0();                 // slot 33: its items closed too
    // Slot 34: the bar's items side by side, a menu's in columns
    int FUN_0066ab10(RECT *rect, unsigned where, Class_0073c898 *look);
    // How many items from this one on a column of this height has
    int FUN_0066aec0(int index, unsigned where, int height);
    // Where its items go, by changing where's bits, and how wide a column is: the
    // height there is, or -1 when they don't fit
    int FUN_0066afa0(unsigned *where, int *width);
    // Shown: its place, set to what it takes, and who's told of what's chosen
    int FUN_0066aa70(RECT *rect, int (__stdcall *procedure)(Class_0073b1bc *window,
                                                            unsigned message, int id, int param),
                     unsigned flags, int a);
    // An item's place, below the one before it or above the one after: its height
    int FUN_0066ae00(int index, int first, int last, unsigned *where, RECT *rect);
    RECT FUN_0066b1b0(unsigned char where, int width, int column);  // a column's
    Class_0073ca8c *FUN_00669d30();     // the outermost menu it's in, or it
    int FUN_0066b230(int x, int y, int keys);   // slot 17
    int FUN_0066b2a0(int x, int y, int keys);   // slot 16
    Class_0073c9f8 *FUN_0066b330(int x, int y); // the item at a point, or 0
    void FUN_0066b500();                // its items hidden, and theirs
    void FUN_0066b580(Class_0073c9f8 *item);    // slot 35
    void FUN_0066b630(Class_0073c9f8 *item);    // slot 36

    __forceinline void show_items();
    __forceinline void close_items();
    __forceinline void construct_items();
    __forceinline Class_0073ca8c *construct_menu(HMENU menu);

    static const Vftable vftable;

    Class_0073cb20 field_68;            // its items
    int (__stdcall *field_7c)(Class_0073b1bc *window, unsigned message, int id, int param);
    int field_80;
    Class_0073c9f8 *field_84;           // the item chosen, or 0
};

__forceinline Class_0073ca8c *Class_0073c9f8::root()
{
    return field_64 ? field_64->FUN_00669d30() : (Class_0073ca8c *)this;
}

#endif
