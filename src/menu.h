// The menus (0x669990 to 0x66b670): made from one of the program's resources,
// the bar's and those opened from it.
#ifndef E2150_MENU_H
#define E2150_MENU_H

#include "string.h"
#include "window.h"

class Class_0073ca8c;

// A menu's item (0x44 bytes; vtable 0x73c9f8; made in 0x66a3d0)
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
    int FUN_006699e0(Class_0073ca8c *menu, DWORD bits, int id, const char *key);
    int FUN_00669ac0();                 // slot 2
    int FUN_00669b50();                 // slot 10
    void FUN_00669b70(int a);           // slot 5
    int FUN_00669b80(int x, int y, int keys);   // slot 17
    int FUN_00669d50(int x, int y, int keys);   // slot 16
    int FUN_00669ea0(int x, int y, int keys);   // slot 18

    __forceinline Class_0073ca8c *root();       // the outermost menu it's in

    // Bits of its set or cleared, and drawn again if that's a change
    __forceinline void set_bits(DWORD bits)
    {
        DWORD now = field_34;
        DWORD then = now | bits;
        if (then != now) {
            field_34 = then;
            FUN_0065f2c0();
        }
    }
    __forceinline void clear_bits(DWORD bits)
    {
        DWORD now = field_34;
        DWORD then = now & ~bits;
        if (then != now) {
            field_34 = then;
            FUN_0065f2c0();
        }
    }
    __forceinline void turn(int on)     // turned on or off
    {
        DWORD now = field_34;
        DWORD then = on ? now | 8 : now & ~8;
        if (then != now) {
            field_34 = then;
            FUN_0065f2c0();
        }
    }

    static const Vftable vftable;

    DWORD field_34;                     // bits; 1: chosen, 2: it's one of those that turn on and
                                        // off, 3: on, or it's across, 14: hidden, 15: open, 16: a
                                        // menu that stays, 17: a line between two
    Type_006fe590 field_38;             // its text
    int field_3c;                       // its id
    Class_0073ca8c *field_40;           // the menu it's in, or 0
};

// A menu's items (vtable 0x73cb20)
class Class_0073cb20 : public WindowArray<Class_0073c9f8> {
public:
    Class_0073cb20 *FUN_0066b670(unsigned flags);   // slot 3: the deleting destructor

    static const Vftable vftable;
};

// A menu (0x64 bytes; constructor 0x66a300)
class Class_0073ca8c : public Class_0073c9f8 {
public:
    Class_0073ca8c *FUN_0066a240(unsigned flags);   // slot 0: the deleting destructor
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

    static const Vftable vftable;

    Class_0073cb20 field_44;            // its items
    int (__stdcall *field_58)(Class_0073b1bc *window, unsigned message, int id, int param);
    int field_5c;
    Class_0073c9f8 *field_60;           // the item chosen, or 0
};

__forceinline Class_0073ca8c *Class_0073c9f8::root()
{
    return field_40 ? field_40->FUN_00669d30() : (Class_0073ca8c *)this;
}

#endif
