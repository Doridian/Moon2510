// The windows the interface opens (src/interface.cpp): counted objects of
// one root, Class_0073c8d0, whose references are at +4 (Class_0073d168,
// src/counted.h). A dialog's slot 34 gives its kind, by number. The slots
// are written by tools/vtable.py; only what our code reads is a field.
#ifndef E2150_WINDOW_H
#define E2150_WINDOW_H

#include <windows.h>
#include "counted.h"
#include "string.h"

class Class_0072b6fc;
class Class_0072c744;
class Class_00730aec;

// The root (0x38 bytes; constructor 0x65efc0). Its slot 0 is
// Class_0073d168's, the deleting destructor.
class Class_0073c8d0 : public Class_0073d168 {
public:
    virtual int FUN_0065f100(int a, int b);
    virtual int FUN_00546c50();
    virtual int FUN_00546c50_s3();      // whether it's open: a window's bit 15 at +0x48
                                        // (0x6279c0)
    virtual int FUN_0065f2c0();
    virtual int FUN_00667640();
    virtual int FUN_0049bd90();
    virtual int FUN_005463a0(int a);
    virtual int FUN_0049bd90_s8();
    virtual int FUN_0049bd90_s9();
    virtual int FUN_0049bd90_s10();
    virtual int FUN_0049bd90_s11();
    virtual int FUN_0049bd90_s12();
    virtual int FUN_0049bd90_s13();
    virtual int FUN_00667a00(int a, int b);
    virtual int FUN_00667ca0(int a, int b);
    virtual int FUN_00667c90(int a, int b, int c);
    virtual int FUN_00667c90_s17(int a, int b, int c);
    virtual int FUN_00667c90_s18(int a, int b, int c);
    virtual int FUN_00667c90_s19(int a, int b, int c);
    virtual int FUN_00667c90_s20(int a, int b, int c);
    virtual int FUN_00667c90_s21(int a, int b, int c);
    virtual int FUN_00667c90_s22(int a, int b, int c);
    virtual int FUN_00630160(int a, int b);
    virtual int FUN_00630160_s24(int a, int b);
    virtual int FUN_00630160_s25(int a, int b);
    virtual int FUN_005463a0_s26(int a);
    virtual int FUN_005463a0_s27(int a);
    virtual int FUN_005463a0_s28(int a);
    virtual int FUN_005e4480(int a, int b);
    virtual int FUN_006676d0(int a);
    virtual int FUN_00667850(int a);
    virtual int FUN_0049bd90_s32();

    BYTE unknown_8[0x38 - 8];

    // A reference given up, as Class_0073d150's is
    __forceinline void give_up()
    {
        if (--field_4 == 0 && this)
            FUN_006ffca0(1);
    }
};

// A window with children (0x68 bytes; constructors 0x626d60, 0x626db0,
// 0x626e10): the dialogs and the panels
class Class_0073b1bc : public Class_0073c8d0 {
public:
    virtual int FUN_0062aca0(int a);
    virtual int FUN_00404110();         // its kind: 10 to 24 a dialog's
    virtual int FUN_00629520(int a);
    virtual Class_0073c8d0 *FUN_0062a140(int id);   // a child of its (+0x58) by its id, or 0
    virtual int FUN_0062aff0(int a, int b, int c);

    int FUN_006278e0(int a);            // closed

    BYTE unknown_38[0x48 - 0x38];
    DWORD field_48;                     // bits; 15: it's open
    BYTE unknown_4c[0x68 - 0x4c];
};

// Another (constructor 0x66a300): the interface
// has one at +0x334
class Class_0073c9f8 : public Class_0073c8d0 {
public:
    virtual int FUN_00669b20();         // closed
    virtual int FUN_0066a100(int a, int b, int c);
    virtual int FUN_0066a1e0(int a);
    virtual int FUN_0066a210(int a);
};

// A button or a text (constructor 0x62b010)
class Class_0073badc : public Class_0073c8d0 {
public:
    virtual int FUN_0062b190();
    virtual int FUN_0062b810(int a);
    virtual int FUN_005463a0_s35(int a);
    virtual int FUN_0062b510();
    virtual int FUN_005463a0_s37(int a);
    virtual int FUN_0062b3e0(int a);
    virtual int FUN_0049bd90_s39();
    virtual int FUN_0062b220(int a);
    virtual int FUN_0062b7e0(int a);

    void FUN_0062b8c0(Type_006fe590 *text);     // its text set

    BYTE unknown_38[0x44 - 0x38];
};

// Windows, an array (0x14 bytes; vtable 0x73b5d8): a tab's pages
class Class_0073b5d8 {
public:
    virtual unsigned FUN_00404110();
    virtual void FUN_00404120();
    virtual void FUN_00404120_s2();
    virtual Class_0073b5d8 *FUN_0063b1c0(unsigned flags);  // the deleting destructor

    // An element, 0 past the end or before the start
    __forceinline Class_0073b1bc *get(int index)
    {
        return index < field_8 ? field_4[index] : 0;
    }

    Class_0073b1bc **field_4;           // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// Tabs, of whose pages one is shown (0x74 bytes; constructor 0x639410)
class Class_0073b520 : public Class_0073badc {
public:
    int FUN_00639e80(int index);        // a page shown: the one before it

    // The page shown, or 0
    __forceinline Class_0073b1bc *current()
    {
        return field_6c >= 0 ? field_44.field_4[field_6c] : 0;
    }

    Class_0073b5d8 field_44;            // the pages
    BYTE unknown_58[0x6c - 0x58];
    int field_6c;                       // the one shown, or -1
    BYTE unknown_70[4];
};

// --- the panel's pages ------------------------------------------------------

// The first page, of what's selected (0x244 bytes; constructor 0x4d3360; kind 1)
class Class_00733ce4 : public Class_0073b1bc {
public:
    virtual int FUN_004e2b60(int a, int b, int c);

    void FUN_004d5490(int a);           // shown again, what's selected having changed
    void FUN_004da730(Class_00730aec *object, BYTE what);   // an object changed
    void FUN_004e2ae0(int set);         // its buttons for the orders 0xf2 and 0xf3, pressed
    void FUN_004e2b20(int set);         // and 0xf5 and 0xf6
    void FUN_004e3240(int leaving, int entering);   // its tab left or chosen (0x48ba70)
    void FUN_004e3360(int command);     // a command's button
    void FUN_004e64d0();                // the next tab chosen (Class_00733da8's)
    void FUN_004e3d80();

    BYTE unknown_68[0x1ac - 0x68];
    BYTE field_1ac;                     // what it shows: 0 nothing
    BYTE unknown_1ad[3];
    int field_1b0;
    BYTE unknown_1b4[0x244 - 0x1b4];
};

// The base of the pages of items (0x4e4fe0). It has 28 slots of its own,
// most of them pure: only the first two are declared, so nothing of ours can
// derive from it yet
class Class_00733da8 : public Class_0073b1bc {
public:
    virtual int FUN_004e5c90(int a, int b, int c);
    virtual int FUN_004e6260(int leaving, int entering);    // Class_00733ce4's 0x4e3240: its
                                        // tab left or chosen (0x48ba70)

    void FUN_004e64d0();                // the next tab chosen
    void FUN_004e6a60(int a);

    BYTE unknown_68[0x234 - 0x68];
};

// The page of what can be built (0x25c bytes; constructor 0x4eddf0)
class Class_00733ed4 : public Class_00733da8 {
public:
    void FUN_004ee0f0();                // filled again
    void FUN_004ee000();                // brought up to date (0x47e0b0)
};

// The page of the buildings (0x264 bytes; constructor 0x4ee950)
class Class_00733fdc : public Class_00733da8 {
public:
    void FUN_004eefd0();                // filled again
    void FUN_004eec70();
};

// The page of the units with lists (0x234 bytes; constructor 0x4efc00)
class Class_007340e4 : public Class_00733da8 {
public:
    void FUN_004f00c0();                // filled again
    void FUN_004efd70();
};

// The page of the vehicles (0x45c bytes; constructor 0x4f0680)
class Class_007341ec : public Class_00733da8 {
public:
    void FUN_004f0ea0();                // filled again
    void FUN_004f0c90();
    void FUN_004f18e0(Class_0072b6fc *vehicle);     // a vehicle added
    void FUN_004f1ae0(Class_0072b6fc *vehicle);     // and removed
};

// --- the panels -------------------------------------------------------------

// The panel of what the labs and the factories do (0x88 bytes; constructor
// 0x4f26f0; kind 7)
class Class_007343b0 : public Class_0073b1bc {
public:
    int FUN_004f3040();                 // 1 or 2: 0x652a70 is told 1 or 0
    void FUN_004f34c0(int id, int other, BYTE change);   // a production record changed
    void FUN_004f3510(int id);          // and added
    void FUN_004f3560(int item);        // a research item done: it does nothing
    void FUN_004f3570(int entry, int enabled);  // a building enabled or not: the same
    void FUN_004f4190();                // an object it shows is gone
    void FUN_004f2c40();

    int field_68;
    Class_0073b520 *field_6c;           // its pages, once made
    BYTE unknown_70[0x88 - 0x70];
};

// --- the dialogs, by their kind ---------------------------------------------

// 10 (0x3f8 bytes; constructor 0x4f79b0)
class Class_00734658 : public Class_0073b1bc {
public:
    void FUN_004f95f0(Class_0072c744 *building, int added);
    void FUN_004f9be0(Class_0073d150 *object);  // one of the part's +0x30's or +0x284's added
    void FUN_004f9c20(Class_0073d150 *object);  // and removed
    void FUN_004f9c60(Class_0072c744 *building);    // a building added
    void FUN_004f9c80(Class_00730aec *object, int what);    // a building changed
    void FUN_004f9d80(int id);          // a production record added
    void FUN_004f9da0(int id, int other, BYTE change);   // and changed
    void FUN_004fa240(int item);        // a research item done
    void FUN_004f8f40();
    void FUN_004f9040();
    int FUN_004f83b0();                 // whether its +0x68 is 0
    int FUN_004f83c0();                 // whether it's 1

    int field_68;
    BYTE unknown_6c[0x3f8 - 0x6c];
};

// 12 (constructor 0x50b520)
class Class_00734818 : public Class_0073b1bc {
public:
    void FUN_0050c830();                // the player's labs changed
    void FUN_0050c860();
    void FUN_0050c6b0();
};

// 14 (constructor 0x511500)
class Class_00734a04 : public Class_0073b1bc {
public:
    void FUN_005168a0();                // the player's labs changed: a jump to 0x5168b0
    void FUN_00516810(int item);        // a research item done
    void FUN_00513bb0();
    void FUN_00513cb0();
};

// 16 (constructor 0x517220)
class Class_00734b54 : public Class_0073b1bc {
public:
    void FUN_00517740();
};

// 17 (constructor 0x518da0): an offer of an alliance
class Class_00734bec : public Class_0073b1bc {
public:
    int FUN_0062f4c0();                 // its +0x68: the player who made it
};

// 18 (constructor 0x519270)
class Class_00734c84 : public Class_0073b1bc {
public:
    void FUN_00519660();
    int FUN_0062f4c0();                 // its +0x68
};

// The panels, or 0: what the game has as text (its child 0x2112 the
// console's); the money (0x2110 and 0x2111); the labs and factories; and the
// one whose child 0x210d is the tabs of the game's pages at +0x2f0 to +0x300
extern "C" Class_0073b1bc *DAT_00a3d224;
extern "C" Class_0073b1bc *DAT_00a3d254;
extern "C" Class_007343b0 *DAT_00a3d258;
extern "C" Class_0073b1bc *DAT_00a3d25c;

// A panel's child, or 0 without the panel
static __forceinline Class_0073c8d0 *child(Class_0073b1bc *panel, int id)
{
    return panel ? panel->FUN_0062a140(id) : 0;
}

// A reference to a window let go of and another stored, as the game has it
// inline
template <class T>
static __forceinline void set_window(T *&slot, T *window)
{
    if (slot)
        slot->give_up();
    slot = window;
}

// The null object the interface's slots are set to: 0, in .rdata
extern "C" Class_0073d150 *const DAT_00730f8c;

template <class T>
static __forceinline void clear_window(T *&slot)
{
    T *none = *(T *const *)&DAT_00730f8c;
    set_window(slot, none);
}

#endif
