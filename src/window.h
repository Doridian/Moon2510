// The game's windows: counted objects of one root, Class_0073c8d0, whose
// references are at +4 (Class_0073d168, src/counted.h). Two families derive
// from it: the controls (Class_0073badc: buttons, texts, bars, lists, tabs)
// and the windows that hold them (Class_0073b1bc: the panels, the dialogs and
// the tabs' pages, src/pages.h). A window's slot 34 gives its kind, by
// number. The slots are written by tools/vtable.py; only what our code reads
// is a field.
#ifndef E2150_WINDOW_H
#define E2150_WINDOW_H

#include <windows.h>
#include "counted.h"
#include "string.h"
#include "mesh.h"

class Class_0072b6fc;
class Class_0072c744;
class Class_00730aec;
class Class_007343b0;               // src/pages.h

class Class_0073b520;
class Class_0073c668;
class Class_0073bf80;

// The root (0x34 bytes; constructor 0x65efc0). Its slot 0 is
// Class_0073d168's, the deleting destructor.
class Class_0073c8d0 : public Class_0073d168 {
public:
    virtual int FUN_0065f100(int a, int b);
    virtual int FUN_00546c50();
    virtual int FUN_00546c50_s3();      // whether it's open: a window's bit 15 at +0x48
                                        // (0x6279c0)
    virtual int FUN_0065f2c0();
    virtual void FUN_00667640(int a);
    virtual Class_0073c8d0 *FUN_0049bd90();     // the window it is in, or 0: a page's
                                        // tabs (0x62f4c0)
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
    virtual int FUN_005e4480(Class_0073c8d0 *child, int a);
    virtual RECT *FUN_006676d0(RECT *rect);     // its rectangle, inside its frame
                                        // (0x6676d0): copied to the one it's given, and
                                        // that returned
    virtual RECT *FUN_00667850(RECT *rect);     // its own area, likewise
    virtual int FUN_0049bd90_s32();

    static const Vftable vftable;

    int FUN_00462c20();                 // Class_0073d168's
    Class_0073c8d0 *FUN_00408000();     // the outermost window it is in, or itself

    BYTE unknown_8[0x20 - 8];
    RECT field_20;                      // its rectangle (0x65f100)
    DWORD field_30;                     // bits; -1: not made yet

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
    virtual int FUN_00629520(int show);     // shown, as ShowWindow takes it: 5 shown
    virtual Class_0073c8d0 *FUN_0062a140(int id);   // a child of its (+0x58) by its id, or 0
    virtual int FUN_0062aff0(int a, int b, int c);

    static const Vftable vftable;

    Class_0073b1bc *FUN_00626d60();     // the constructor
    Class_0073b1bc *FUN_00626e10(unsigned style, const RECT *where, Class_0073bf80 *look);   // and made at once (0x626f20)
    void FUN_00626e70();                // the destructor
    int FUN_00626f20(unsigned style, const RECT *where, Class_0073bf80 *look);  // made
    int FUN_00627070(int resource, int a);  // the same from a dialog's resource, its children too
    int FUN_00629420(int (__stdcall *procedure)(Class_0073b1bc *dialog, unsigned message,
                                                int a, int b), int a, int modal, int b);
                                        // its procedure set, and called with message 1
    void FUN_00629d30(int left, int top, int a);    // moved
    int FUN_006278e0(int a);            // closed
    int FUN_0062a9f0(int x, int y, unsigned keys);  // its slot 16

    Type_006fe590 field_34;             // its text
    unsigned field_38;                  // its style, as a dialog's resource has it; 0 until
                                        // it's made
    int (__stdcall *field_3c)(Class_0073b1bc *dialog, unsigned message, int a, int b);
    BYTE unknown_40[0x48 - 0x40];
    DWORD field_48;                     // bits; 15: it's open
    BYTE unknown_4c[0x68 - 0x4c];
};

// A page of tabs (0x6c bytes; constructor 0x63a450): a window whose messages
// go to the outermost window its tabs are in (0x63a6f0)
class Class_0073c5d0 : public Class_0073b1bc {
public:
    Class_0073c5d0 *FUN_0063a450();     // the constructor
    int FUN_0063a510(int style, const RECT *rect, int a);       // made

    Class_0073b520 *field_68;           // the tabs: its slot 6 (0x62f4c0)

    // The tabs, as its code asks for them: through slot 6
    __forceinline Class_0073b520 *tabs() { return (Class_0073b520 *)FUN_0049bd90(); }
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

// The controls' base (0x44 bytes; constructor 0x62b010)
class Class_0073badc : public Class_0073c8d0 {
public:
    virtual int FUN_0062b190();
    virtual int FUN_0062b810(int a);
    virtual int FUN_005463a0_s35(int a);
    virtual const char *FUN_0062b510();         // its text
    virtual int FUN_005463a0_s37(int a);        // its text set
    virtual unsigned FUN_0062b3e0(int a);       // shown, or hidden (0)
    virtual int FUN_0049bd90_s39();
    virtual unsigned FUN_0062b220(int a);       // enabled, or not (0): whether it wasn't
    virtual int FUN_0062b7e0(int a);

    void FUN_0062b8c0(const Type_006fe590 *text);     // its text set
    void FUN_0062b8a0(const char *text);
    void FUN_0062b830(Type_006fe590 *out);      // its text, copied

    __forceinline int visible() { return ~field_40 & 0x4000; }

    BYTE unknown_34[0x38 - 0x34];
    Class_0073c668 *field_38;           // its tip, counted
    BYTE unknown_3c[4];
    DWORD field_40;                     // bits; 0: disabled, 3: pressed (0x62d470),
                                        // 14: hidden; a list's 20 and 21: it has no selection to give
};

// A text (0x48 bytes; constructor 0x62bab0)
class Class_0073b310 : public Class_0073badc {
public:
    Class_0073b310 *FUN_0062bab0();     // the constructor

    Type_006fe590 field_44;             // the text
};

// A button with a picture (0x60 bytes; constructor 0x62c570)
class Class_0073b264 : public Class_0073badc {
public:
    Class_0073b264 *FUN_0062c570();     // the constructor
    void FUN_0062d470(int pressed);     // shown pressed, or not

    Type_006fe590 field_44;
    Class_0073b264 *field_48;           // a button in it, counted
    Class_0073c8d0 *field_4c[4];        // its parts, counted
    int field_5c;
};

// A button with a mesh in it (0xc8 bytes; constructor 0x62e270)
class Class_0073bd58 : public Class_0073b264 {
public:
    Class_0073bd58 *FUN_0062e270();     // the constructor
    // The meshes it draws, nine, each counted; then what they look like and
    // where from
    void FUN_0062ec80(Class_0073ae94 **meshes, int colour, float a, float b, float c, float d,
                      float e);
    void FUN_0062ed00(float a, float b, float c);   // how it turns

    Class_0073c8d0 *field_60;
    Class_0073ae94 *field_64[9];        // the meshes
    float field_88[5];
    float field_9c[3];
    int field_a8;
    BYTE unknown_ac[0xc8 - 0xac];
};

// A bar (0x5c bytes; constructor 0x630960)
class Class_0073b5e8 : public Class_0073badc {
public:
    Class_0073b5e8 *FUN_00630960();     // the constructor
    void FUN_00630c60(int least, int most);
    void FUN_00630d40(int value);

    Class_0073c8d0 *field_44;           // the part that is filled, counted
    int field_48;                       // the least
    int field_4c;                       // the most: 100 at first
    int field_50;                       // the value
    int field_54;                       // 1 at first
    int field_58;                       // the width of the whole
};

// A list of texts (0x6c bytes; vtable 0x73c134, constructor 0x630e60)
class Class_0073c134 : public Class_0073badc {
public:
    virtual int FUN_00631eb0(int a, int b, int c);
    virtual int FUN_00630160_s43(int a, int b);
    virtual int FUN_00630160_s44(int a, int b);
};

// A list to choose from (0xb0 bytes; constructor 0x6321b0)
class Class_0073b8b0 : public Class_0073c134 {
public:
    virtual int FUN_00635550(int a);
    virtual int FUN_00634dc0(int index);        // the one chosen

    Class_0073b8b0 *FUN_006321b0();     // the constructor
    int FUN_006323a0(int style, const RECT *rect, Class_0073b1bc *window, int id, int a);
    void FUN_006350c0();                // emptied
    int FUN_006326d0(int index, const char *text, int colour); // a line added
    int FUN_006331e0(int index);        // and taken out
    int FUN_00633b60(int index);        // brought into view
    void FUN_00635320(int entry);       // scrolled to an entry
    int FUN_00409090();                 // selection(), out of line

    // The entry selected, or -1
    __forceinline int selection()
    {
        return !(field_40 & 0x300000) && field_90 >= 0 ? field_90 : -1;
    }

    // An entry put in at the end, inline
    __forceinline void append(const char *text, int colour)
    {
        FUN_006326d0(field_5c, text, colour);
    }

    BYTE unknown_44[0x5c - 0x44];
    int field_5c;                       // how many lines
    BYTE unknown_60[0x90 - 0x60];
    int field_90;                       // the one chosen, or -1
    BYTE unknown_94[0xa8 - 0x94];
    int field_a8;                       // the first shown
    BYTE unknown_ac[0xb0 - 0xac];
};

// A tip: the text shown beside something the mouse is over (0x5c bytes;
// constructor 0x63a730)
class Class_0073c668 : public Class_0073c8d0 {
public:
    virtual int FUN_0063aa60();

    Class_0073c668 *FUN_0063a730();     // the constructor
    int FUN_0063a7c0(const char *text, Class_0073badc *control, int a, int b, int c);   // made
    int FUN_0063ac10(int on);           // shown when the mouse is over it, or not

    DWORD field_34;                     // bits
    Type_006fe590 field_38;             // the text
    int field_3c[4];
    BYTE unknown_4c[0x5c - 0x4c];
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
    Class_0073b520 *FUN_00639410();     // the constructor
    int FUN_00639560(int style, const RECT *rect, Class_0073b1bc *window, int id, int a);
    int FUN_00639730(int index, Class_0073c5d0 *page, const char *name);    // a page added
    int FUN_00639e80(int index);        // a page shown: the one before it

    // The page shown, or 0
    __forceinline Class_0073b1bc *current()
    {
        return field_6c >= 0 ? field_44.field_4[field_6c] : 0;
    }

    // A page by its index, or 0 past the last
    __forceinline Class_0073b1bc *page(int index)
    {
        return index < field_44.field_8 ? field_44.field_4[index] : 0;
    }
    // Whether a page is the one shown
    __forceinline int shows(Class_0073b1bc *page) { return current() && current() == page; }

    Class_0073b5d8 field_44;            // the pages
    BYTE unknown_58[0x60 - 0x58];
    int field_60;                       // how many tabs
    BYTE unknown_64[0x6c - 0x64];
    int field_6c;                       // the one shown, or -1
    BYTE unknown_70[4];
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

// How a control or a window looks: what its frame leaves inside, among
// others
class Class_0073bf80 {
public:
    BYTE unknown_0[8];
    int field_8;                        // the width and the height it wants
    int field_c;
};

// The looks, by what they're for (DAT_00a3d2ec's)
struct Type_00a3d2ec {
    Class_0073bf80 *field_0;            // a window's
    BYTE unknown_4[0x44 - 4];
    Class_0073bf80 *field_44;
    BYTE unknown_48[0xb4 - 0x48];
    Class_0073bf80 *field_b4;           // the statistics' button's
    BYTE unknown_b8[0xc8 - 0xb8];
    Class_0073bf80 *field_c8;
    BYTE unknown_cc[0xe4 - 0xcc];
    Class_0073bf80 *field_e4;           // the statistics' text's
    Class_0073bf80 *field_e8;           // a message's, outside a game
    BYTE unknown_ec[0x110 - 0xec];
    Class_0073bf80 *field_110;          // the statistics', and a page's bar of shields'
    Class_0073bf80 *field_114;          // a page's bar of hit points'
};
extern "C" Type_00a3d2ec *DAT_00a3d2ec;

#include "pages.h"

#endif
