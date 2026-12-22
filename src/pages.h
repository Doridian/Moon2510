// The panels' pages (src/pages.cpp): what the tabs of the game's panel show
// (what's selected, and the lists of what can be built, the buildings, the
// units with lists and the vehicles), and the panel of what the labs and the
// factories do. The lists derive from Class_00733da8, which has their code.
#ifndef E2150_PAGES_H
#define E2150_PAGES_H

#include <windows.h>
#include "array.h"
#include "command.h"
#include "string.h"
#include "collection.h"
#include "mesh.h"
#include "widgets.h"
#include "interface.h"
#include "index.h"
#include "mission.h"
#include "script.h"
#include "building.h"
#include "region.h"

class Class_00733b90;
class Class_00730aec;
class Class_0072b6fc;
class Class_0072c744;

class Class_0073c668;
class Class_0073ae94;
struct Type_004e4970;

// The pages' arrays' vtables with what goes with them, and of the root their destructors end
// with (src/array.h): 0x72b6b0 is 0x72b6a0's base
class Class_00733d90 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_00733d90 *FUN_00525550(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_00524c80();                // the destructor

    Class_0073c668 * *field_4;        // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};
class Class_00733ec0 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_00733ec0 *FUN_005254a0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_00524c30();                // the destructor
    void FUN_005259a0(int size, int grow, int release);     // MFC's SetSize

    Class_0073ae94 * *field_4;        // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};
class Class_00733eb0 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_00733eb0 *FUN_005255d0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_00524cf0();                // the destructor

    const Type_004e4970 * *field_4;        // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};
struct Type_00780ee4;
class Class_007343a0 {
public:
    static const Vftable vftable;
};
class Class_00734390 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00524800(Class_0073d078 *stream);   // read from a stream
    virtual int FUN_005249e0(Class_0073d078 *stream);   // written to one
    virtual Class_00734390 *FUN_00525610(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_00524d20(int size, int grow, int release);     // MFC's SetSize

    Type_00780ee4 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// A page's array (0x14 bytes; the shape of MFC's CArray): the vtable tells
// the element type, but the linker kept one of those that are alike, so the
// table is a parameter of its own
template <class T, class Table>
class PageArray {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual PageArray *FUN_00495fa0(unsigned flags);        // the deleting destructor

    void FUN_006c5cd0(int size, int grow, int release);     // SetSize, for words
    void FUN_0063b4f0(int size, int grow, int release);     // for counted windows
    void FUN_005259a0(int size, int grow, int release);     // for meshes
    // The destructors, out of line
    void FUN_00438a50();                // of words
    void FUN_00409700();                // of strings
    void FUN_00524c30();                // of meshes
    void FUN_00524cf0();                // of how they're looked at
    void FUN_00524c00();                // of controls
    void FUN_00524c80();                // of tips

    __forceinline void construct()
    {
        set_vftable(this, &Table::vftable);
        field_4 = 0;
        field_8 = field_c = field_10 = 0;
    }
    // Plain elements' destructors: nothing, but the count is still taken
    static __forceinline void destruct(T *elements, int count)
    {
        for (; count--; elements++)
            ;
    }
    // Its destructor, for plain elements
    __forceinline void destroy()
    {
        set_vftable(this, &Table::vftable);
        if (field_4) {
            FUN_0071e2bc(field_4);
            field_4 = 0;
        }
        set_vftable(this, &Class_0072b394::vftable);
    }
    // MFC's ElementAt
    __forceinline T &at(int index) { return field_4[index]; }
    // An element, or 0 past the end
    __forceinline T get(int index) { return index < field_8 ? field_4[index] : 0; }
    // One put in its place, if there's one
    __forceinline void set(int index, T element)
    {
        if (index < field_8)
            field_4[index] = element;
    }
    // SetSize(0) for plain elements, keeping the room
    __forceinline void clear()
    {
        if (field_8 > 0) {
            destruct(field_4, field_8);
            field_8 = 0;
        }
    }
    __forceinline void set_at_grow(int index, T element)
    {
        if (index >= field_8)
            FUN_006c5cd0(index + 1, -1, 1);
        field_4[index] = element;
    }
    // MFC's Add, and its RemoveAt with a count of one, inline
    __forceinline int index_of(T element) const
    {
        for (int i = 0; i < field_8; i++)
            if (element == field_4[i])
                return i;
        return -1;
    }
    __forceinline void add(T element)
    {
        set_at_grow(field_8, element);
    }
    // MFC's Add for a counted window, which it holds
    __forceinline void add_window(T window)
    {
        int index = field_8;
        FUN_0063b4f0(index + 1, -1, 1);
        T &slot = field_4[index];
        assign_window(slot, window);
    }
    __forceinline void remove_at(int index)
    {
        int move = field_8 - (index + 1);
        destruct(&field_4[index], 1);
        if (move)
            memcpy(&field_4[index], &field_4[index + 1], move * sizeof *field_4);
        field_8--;
    }
    // MFC's SetSize, inline
    typedef T Element;
    __forceinline void set_size(int size) { array_set_size(this, size); }
    // MFC's Copy, of another's words
    __forceinline void copy(const Class_0072b6a0 *other)
    {
        FUN_006c5cd0(other->field_8, -1, 1);
        copy_elements(field_4, other->field_4, other->field_8);
    }
    static __forceinline void copy_elements(T *to, const T *from, int count)
    {
        for (; count; count--)
            *to++ = *from++;
    }
    // The same for strings
    __forceinline void empty()
    {
        if (field_8 > 0) {
            FUN_006ffd10(field_4, field_8);
            field_8 = 0;
        }
    }

    // Every control closed
    __forceinline void close_all()
    {
        for (int i = 0, count = field_8; i < count; i++)
            field_4[i]->FUN_0062b190();
        clear();
    }

    T *field_4;                         // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

typedef PageArray<LSType_00715ff0, LSClass_0074fc38> Strings;     // counted strings, UTF-16
typedef PageArray<int, Class_0072b6b0> Words;
typedef PageArray<Class_0073ae94 *, Class_00733ec0> Meshes;     // counted
typedef PageArray<Class_0073c668 *, Class_00733d90> Tips;       // counted

// How an item's mesh is looked at: an entry of the parameters'
struct Type_004e4970 {
    float field_0[5];
};

// How fast the pictures turn
extern "C" const float DAT_00733cb4;
extern "C" const float DAT_00733cb8;
extern "C" const float DAT_00733cbc;
extern "C" const float DAT_00733cc0;
extern "C" const float DAT_00733cc4;
extern "C" const float DAT_00733cc8;

// The meshes of an object (src/pages.cpp), and those a parameter entry gives
extern "C" const Type_004e4970 *__stdcall FUN_004e4970(Class_00730aec *object,
                                                       Class_0073ae94 **meshes, int page);
extern "C" const Type_004e4970 *__stdcall FUN_004e4bd0(int id, Class_0073ae94 **meshes, int page);
extern "C" const Type_004e4970 *__stdcall FUN_004e4e50(int id, Class_0073ae94 **meshes, int page);

// An object's name, as the pages show it
extern "C" void __stdcall FUN_004e1fd0(Class_0073d150 *object, LSType_00715ff0 *name);

// Options of the interface's look, and what the pages keep of them
extern "C" int DAT_0078144c;            // an arrow that can't be used is hidden, not greyed
extern "C" int DAT_00781450;            // the items have tips
extern "C" int DAT_00781454;
extern "C" int DAT_0078143c;
extern "C" int DAT_00746570;
extern "C" int DAT_00746574;            // the list of an object's orders is shown
extern "C" int DAT_0074657c;
extern "C" int DAT_00746588;            // the bars of hit points are shown
extern "C" int DAT_0074658c;            // and of shields
extern "C" int DAT_007465b4;            // the right button turns the page (0x4d3330 sets it)
extern "C" int DAT_007466b4;
extern "C" int DAT_007466b8;
extern "C" int DAT_00746568;            // the groups of parameters the pictures' looks are in:
extern "C" int DAT_0074656c;            // for the pages, and for elsewhere (0x4d3360)

// --- the panel's pages ------------------------------------------------------

// The first page, of what's selected (0x274 bytes; constructor 0x4d3360; kind 1)
class Class_00733ce4 : public Class_0073c5d0 {
public:
    virtual int FUN_004e2b60(unsigned message, unsigned id, unsigned position);     // a
                                        // message of its controls

    void FUN_004d5490(int a);           // shown again, what's selected having changed
    void FUN_004d5780(int a);           // and its commands
    void FUN_004e25c0();                // brought up to date (0x47e0b0)
    void FUN_004da730(Class_00730aec *object, BYTE what);   // an object changed
    void FUN_004e2ae0(int set);         // its buttons for the orders 0xf2 and 0xf3, pressed
    void FUN_004e2b20(int set);         // and 0xf5 and 0xf6
    void FUN_004e3240(int leaving, int entering);   // its tab left or chosen (0x48ba70)
    void FUN_004e3360(int command);     // a command's button
    void FUN_004e64d0();                // the next tab chosen (Class_00733da8's)
    void FUN_004e3d80();

    static const Vftable vftable;

    Class_00733ce4 *FUN_004d3360();     // the constructor
    void FUN_004d3580();                // the destructor
    int FUN_004d38e0(Class_0073b520 *tabs, int index);  // made
    void FUN_004d3b80();                // its controls made
    void FUN_004d9630(int count, int hp, int most, int damage);     // its texts for several
    void FUN_004d6fd0();                // emptied: its controls hidden, its tips closed
    Class_00733ce4 *FUN_004d3550(unsigned flags);   // slot 0, the deleting destructor
    void FUN_004d71d0();                // shows one object selected
    void FUN_004d7370();                // several
    void FUN_004d7990(Class_0073d150 *object);      // the texts and bars of an object
    void FUN_004d7ef0();                // the orders' list filled
    void FUN_004d80f0(Class_00730aec *object, Class_0072dd94 *order, LSType_00715ff0 *text);
                                        // an order's text
    void FUN_004d8c50(Class_00730aec *object);
    void FUN_004d8ea0(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j);
    void FUN_004d8d50(Class_00730aec *object, int *state, int *hp, int *shield, int *b, int *armour,
                      int *c, int *d, int *ammo, int *mines, int *resources);    // what they show
    void FUN_004d6350(int own);         // its controls as they are for several,
    void FUN_004d5f00(int own, Class_00730aec *object);     // for a unit,
    void FUN_004d6730(int own);         // a building
    void FUN_004d6b80(int own);         // and a transporter
    void FUN_004d7570();                // shows a building
    void FUN_004d7780();                // and a transporter
    void FUN_004da780();                // their texts
    void FUN_004e09a0();
    void FUN_004d9880();                // the picture in place of the texts, or not
    void FUN_004e30a0();                // its tips made again, or closed
    void FUN_004e3940();
    void FUN_004e3fa0();
    void FUN_004d95a0(int a, int most, int b, int most_b);  // its two bars
    void FUN_004d9ad0(Class_0073d150 *object);      // its picture
    void FUN_004d9c50();                // the commands' buttons, from the first
    void FUN_004d9e10(int first);       // and from one
    void FUN_004e2a90();                // shows nothing
    void FUN_004e3320(int on);          // the commands' tips, on or off
    void FUN_004e33b0();                // the commands' buttons closed
    void FUN_004e3520();                // the four tips of its orders' buttons made
    void FUN_004e3500(int on);          // the picture's tip, on or off
    void FUN_004e3910(int on);          // the bars' tips, on or off
    void FUN_004e3c90();                // the commands moved back
    void FUN_004e3e70(int on);          // the arrow back enabled, or not
    void FUN_004e3eb0(int on);          // and the one forward
    void FUN_004e3ef0();                // both, by where it is

    // The arrows, as they are enabled: with DAT_0078144c set, hidden instead
    __forceinline void enable_back(int on)
    {
        if (DAT_0078144c)
            field_124->FUN_0062b3e0(on ? 5 : 0);
        else
            field_124->FUN_0062b220(on);
    }
    __forceinline void enable_forward(int on)
    {
        if (DAT_0078144c)
            field_128->FUN_0062b3e0(on ? 5 : 0);
        else
            field_128->FUN_0062b220(on);
    }
    __forceinline void enable_arrows()
    {
        if (field_1f8 == 0)
            enable_back(0);
        else
            enable_back(1);
        if (field_1fc >= field_1f4 - 1)
            enable_forward(0);
        else
            enable_forward(1);
    }
    // Its tips, on or off
    __forceinline void turn_tips(int on)
    {
        for (int i = 0, count = field_14c.field_8; i < count; i++)
            if (field_14c.field_4[i])
                field_14c.field_4[i]->FUN_0063ac10(on);
    }
    __forceinline void turn_picture_tip(int on)
    {
        if (field_dc)
            field_dc->FUN_0063ac10(on);
    }
    __forceinline void turn_bars_tips(int on)
    {
        for (int i = 0; i < 4; i++)
            if (field_e0[i])
                field_e0[i]->FUN_0063ac10(on);
    }

    __forceinline void turn_all_tips(int on)
    {
        turn_tips(on);
        FUN_004e3500(on);
        FUN_004e3910(on);
    }

    Class_0073bd58 *field_94;           // the picture
    Class_0073b310 *field_98;           // the picture's text
    int field_9c;                       // DAT_00781450 as its controls were made
    LSType_00715ff0 field_a0;
    Class_0073badc *field_a4;           // its name's
    Class_0073badc *field_a8[6];        // its other texts
    int field_c0;                       // the picture's text's width
    Class_0073b5e8 *field_c4;           // the first bar
    Class_0073b5e8 *field_c8;
    Class_0073b5e8 *field_cc;           // the second
    int field_d0;                       // the options as its controls were made:
    int field_d4;                       // DAT_00746588 and DAT_0074658c,
    Class_0073c668 *field_d8;           // a tip, counted
    Class_0073c668 *field_dc;           // the picture's tip, counted
    Class_0073c668 *field_e0[4];        // four more
    Tips field_f0;
    int field_104;                      // DAT_0074657c,
    int field_108;                      // the commands' tips' width, half of it
    Class_0073b8b0 *field_10c;          // the list of what's selected
    Class_0073b8b0 *field_110;          // the list of its orders
    Class_0073b264 *field_114;          // the buttons of the orders 0xf2 and 0xf3,
    Class_0073b264 *field_118;          // and of 0xf5 and 0xf6
    Class_0073b264 *field_11c;          // two more
    Class_0073b264 *field_120;
    Class_0073b264 *field_124;          // the arrow back
    Class_0073b264 *field_128;          // and forward
    Class_0073badc *field_12c;
    Class_0073badc *field_130;
    PageArray<Class_0073b264 *, Class_00731084> field_134;  // the commands' buttons
    int field_148;                      // DAT_00746578,
    Tips field_14c;                     // their tips
    Words field_160;
    PageArray<LSType_00715ff0, LSClass_0074faa4> field_174;
    PageArray<int, Class_00733d80> field_188;
    int field_19c;                      // whether it's wider than it's tall
    RECT field_1a0;                     // the room for the commands: with the orders' list
    RECT field_1b0;                     // shown, and without
    int field_1c0;                      // the first's left and top, from the page's
    int field_1c4;
    BYTE field_1c8;                     // the arrows are moved by the two below
    BYTE unknown_1c9[3];
    int field_1cc;
    int field_1d0;
    int field_1d4;                      // DAT_0078144c
    BYTE field_1d8;                     // what it shows: 0 nothing
    BYTE field_1d9;                     // the object is one with a list (kind 0x20101)
    BYTE unknown_1da[2];
    int field_1dc;                      // the object is the player's own
    int field_1e0;                      // how many orders it shows
    int field_1e4;                      // the one it carries out
    DWORD field_1e8;                    // bit 3 of the object's +0x104: the orders repeat
    int field_1ec;                      // and DAT_00746574
    Class_00731024 *field_1f0;          // the commands it can be given (0x48de70)
    int field_1f4;                      // how many have a button
    int field_1f8;                      // the first shown
    int field_1fc;                      // the last shown
    int field_200;                      // how many it shows at once
    RECT field_204;                     // the room for the texts of several
    int field_214;                      // its left and top, from the page's
    int field_218;
    int field_21c;                      // what its texts and bars show, by 0x4d8d50
    int field_220;
    int field_224;
    int field_228;
    int field_22c;
    int field_230;
    int field_234;
    int field_238;
    int field_23c;
    int field_240;
    int field_244;
    int field_248;
    int field_24c[10];                  // the same of a building or a transporter: 0x4d7570
};

static __forceinline void destruct_meshes(Class_0073ae94 **meshes, int count)
{
    for (; count; count--, meshes++)
        if (*meshes)
            (*meshes)->FUN_005efa20();
}

// A string made and let go of by the compiler: an argument of a call (empty,
// for an item without that text), or a function's
struct Text : public LSType_00715ff0 {
    __forceinline Text() { init(); }
    __forceinline Text(const WCHAR *text) { make(text); }
    __forceinline ~Text()
    {
        release();
        field_0 = 0;
    }
};

// The base of the pages of items (0x25c bytes; constructor 0x4e4fe0). Its
// last 25 slots are pure (0x71f1df): what each page answers for its items,
// by index
class Class_00733da8 : public Class_0073c5d0 {
public:
    virtual int FUN_004e5c90(unsigned message, unsigned id, unsigned position);     // a
                                        // message of one of its controls: 0 pressed, 0x203
                                        // and 0x205 the mouse's (Windows')
    virtual void FUN_004e6260(int leaving, int entering);   // Class_00733ce4's 0x4e3240: its
                                        // tab left or chosen (0x48ba70)
    virtual void FUN_00547ac0(RECT *rect);      // the room for its items, taken from
    virtual int FUN_0071f1df();                 // the items have names
    virtual int FUN_0071f1df_s42();             // a second text (field_e8)
    virtual int FUN_0071f1df_s43();             // and a line of their tips for it
    virtual void FUN_0071f1df_s44(LSType_00715ff0 *text, LSType_00715ff0 *line);   // that line
    virtual int FUN_0071f1df_s45();             // a third text (field_fc)
    virtual int FUN_0071f1df_s46();
    virtual void FUN_0071f1df_s47(LSType_00715ff0 *text, LSType_00715ff0 *line);
    virtual int FUN_0071f1df_s48();
    virtual int FUN_0071f1df_s49();             // their buttons stay pressed
    virtual int FUN_0071f1df_s50();             // and turn on and off
    virtual int FUN_0071f1df_s51();             // the right button turns the page
    virtual int FUN_0071f1df_s52(int index, int twice);     // an item pressed
    virtual int FUN_0071f1df_s53(int index);    // with the right button: 1 if it's done
    virtual float FUN_0071f1df_s54(int a);           // how fast their meshes turn
    virtual const Type_004e4970 *FUN_0071f1df_s55(int index, Class_0073ae94 **meshes);  // an
                                        // item's meshes, nine, and how they're looked at
    virtual int FUN_0071f1df_s56(int index);    // its colour
    virtual int FUN_0071f1df_s57();
    virtual int FUN_0071f1df_s58();             // the first bar is shown now
    virtual int FUN_0071f1df_s59();             // the second
    virtual int FUN_0071f1df_s60();             // the items have a first bar
    virtual int FUN_0071f1df_s61();             // and a second
    virtual Class_0073c898 *FUN_0071f1df_s62();             // the first's look
    virtual Class_0073c898 *FUN_0071f1df_s63();             // the second's
    virtual int FUN_0071f1df_s64();
    virtual int FUN_0071f1df_s65();             // a text of their tips' own (field_d4)

    static const Vftable vftable;

    Class_00733da8 *FUN_004e4fe0();     // the constructor
    Class_00733da8 *FUN_004e5270(unsigned flags);   // slot 0, the deleting destructor
    void FUN_004e52a0();                // the destructor
    int FUN_004e5550(Class_0073b520 *tabs, int index, LSType_00715ff0 *name,
                     LSType_00715ff0 *name_short);     // made
    int FUN_004e5790(const RECT *rect); // its arrows made, and the room counted
    int FUN_004e6000(int x, int y, unsigned keys);  // slot 16: dragged with the right button
    void FUN_004e62e0();                // its tips made again, or closed
    void FUN_004e64d0();                // the next tab chosen
    void FUN_004e66a0(int on);          // the arrow back enabled, or not
    void FUN_004e66e0(int on);          // and the one forward
    void FUN_004e6720();                // both, by where it is
    void FUN_004e6810();                // both, DAT_0078144c having changed
    void FUN_004e6930(int page);        // moved back by an item, or by all it shows
    void FUN_004e6a60(int page);        // and forward
    void FUN_004e6bb0();                // its items shown from the first again
    void FUN_004e7800();                // its items filled again: shown from where it was
    void FUN_004e8560(int first);       // moved to an item
    void FUN_004e86a0();                // emptied, to be filled again
    void FUN_004e8a80();                // its controls made again
    int FUN_004ea200(LSType_00715ff0 *name, LSType_00715ff0 *second, LSType_00715ff0 *third,
                     LSType_00715ff0 *tip, int value, int value_2);   // an item added: its index
    void FUN_004ec680(int index, LSType_00715ff0 *text);  // its third text changed
    void FUN_004ec280(int index, LSType_00715ff0 *text);  // the line of its tip
    void FUN_004eccd0(int index, int whole, int left);  // an item being made: its bar
    void FUN_004ed0d0();                // none being made: the bar gone
    void FUN_004ed3c0();                // its tips closed
    void FUN_004eb8f0(int index, LSType_00715ff0 *text);    // an item's name
    void LS_004ecb90();                 // and given up, out of line
    void LS_004ed8e0();                 // forget_meshes(), out of line
    void FUN_004ed490();                // and made again
    void FUN_004edcb0(int index, int value);    // an item's first bar, or hidden below 0
    void FUN_004edd50(int index, int value);    // and its second

    // The arrows, as Class_00733ce4's
    __forceinline void enable_back(int on)
    {
        if (DAT_0078144c)
            field_a0->FUN_0062b3e0(on ? 5 : 0);
        else
            field_a0->FUN_0062b220(on);
    }
    __forceinline void enable_forward(int on)
    {
        if (DAT_0078144c)
            field_a4->FUN_0062b3e0(on ? 5 : 0);
        else
            field_a4->FUN_0062b220(on);
    }
    __forceinline void enable_arrows()
    {
        if (field_234 <= field_228) {
            enable_back(0);
            enable_forward(0);
        } else {
            if (field_238 > 0)
                enable_back(1);
            else
                enable_back(0);
            if (field_234 - field_238 <= field_228)
                enable_forward(0);
            else
                enable_forward(1);
        }
    }
    // Moved back by an item, or by all it shows
    __forceinline void back(int page)
    {
        if (field_238) {
            if (page) {
                if (field_238 > field_228)
                    field_238 -= field_228;
                else
                    field_238 = 0;
            } else
                field_238--;
            FUN_004e6bb0();
        }
        enable_arrows();
    }
    // The tips, on or off
    __forceinline void turn_tips(int on)
    {
        for (int i = 0, count = field_1e4.field_8; i < count; i++)
            if (field_1e4.field_4[i])
                field_1e4.field_4[i]->FUN_0063ac10(on);
    }
    // Whether an item is one of those it shows
    __forceinline int shown(int index)
    {
        return index >= field_238 && index < field_228 + field_238;
    }
    // The arrows shown or enabled again, DAT_0078144c having changed
    __forceinline void redraw_arrows()
    {
        field_a0->FUN_0062b220(1);
        field_a4->FUN_0062b220(1);
        if (!DAT_0078144c) {
            field_a0->FUN_0062b3e0(5);
            field_a4->FUN_0062b3e0(5);
        }
        if (field_234 <= field_228) {
            enable_back(0);
            FUN_004e66e0(0);
        } else {
            if (field_238 > 0)
                FUN_004e66a0(1);
            else
                FUN_004e66a0(0);
            if (field_234 - field_238 <= field_228)
                FUN_004e66e0(0);
            else
                FUN_004e66e0(1);
        }
    }
    // Shown from an item on, as far as there are items to show
    __forceinline void show_from(int first)
    {
        if (field_234 - first <= field_228) {
            field_238 = field_234 - field_228;
            if (field_238 < 0)
                field_238 = 0;
        } else
            field_238 = first;
        if (field_234 > field_228)
            FUN_004e6bb0();
        FUN_004e6720();
    }
    // The meshes let go of, and their array
    __forceinline void forget_meshes()
    {
        if (field_158.field_4) {
            destruct_meshes(field_158.field_4, field_158.field_8);
            FUN_0071e2bc(field_158.field_4);
            field_158.field_4 = 0;
        }
        field_158.field_8 = field_158.field_c = 0;
    }
    // An item's button pressed, or not
    __forceinline void press(int index, int pressed)
    {
        int count = field_110.field_8;
        if (pressed != (index < count ? field_110.field_4[index] : 0) && index < count) {
            field_110.field_4[index] = pressed;
            if (shown(index))
                field_194.field_4[index - field_238]->FUN_0062d470(pressed);
        }
    }

    // An item just added shown pressed
    __forceinline void press_item(int index)
    {
        if (index < field_110.field_8) {
            field_110.field_4[index] = 1;
            if (shown(index))
                field_194.field_4[index - field_238]->FUN_0062d470(1);
        }
    }

    int field_94;                       // whether it's wider than it's tall
    int field_98;                       // it's in the panel of the game's pages (0xa3d25c)
    int field_9c;                       // or in the labs' and factories' (0xa3d258)
    Class_0073b264 *field_a0;           // the arrow back
    Class_0073b264 *field_a4;           // and forward
    RECT field_a8;                      // the room for its items
    int field_b8;                       // its left and top, from the page's
    int field_bc;
    Strings field_c0;                   // the items' names
    Strings field_d4;                   // their tips' own texts
    Strings field_e8;                   // their second texts
    Strings field_fc;                   // their third
    Words field_110;                    // whether each is pressed
    Words field_124;                    // their first bars' values
    Words field_138;                    // their second's
    int field_14c;                      // -1 at first
    int field_150;                      // the bar of an item being made: its most
    int field_154;                      // and its value
    Meshes field_158;                   // their meshes, nine each
    PageArray<const Type_004e4970 *, Class_00733eb0> field_16c;     // how each is looked at
    Words field_180;                    // whether each one's meshes are here
    PageArray<Class_0073bd58 *, Class_00731084> field_194;  // the buttons shown
    PageArray<Class_0073b310 *, Class_00731084> field_1a8;  // their names
    PageArray<Class_0073b310 *, Class_00731084> field_1bc;  // their second texts
    PageArray<Class_0073b310 *, Class_00731084> field_1d0;  // their third
    Tips field_1e4;                     // their tips
    PageArray<Class_0073b5e8 *, Class_00731084> field_1f8;  // their first bars
    PageArray<Class_0073b5e8 *, Class_00731084> field_20c;  // their second
    Class_0073b5e8 *field_220;          // the bar of the item being made
    int field_224;                      // that item, or -1
    int field_228;                      // how many items it shows
    int field_22c;                      // an item's width
    int field_230;                      // and height
    int field_234;                      // how many items
    int field_238;                      // the first one shown
    int field_23c;                      // the one to show first once it's filled again
    int field_240;                      // the width of an item's texts
    int field_244;                      // DAT_0078144c, as it was drawn
    int field_248;                      // DAT_00781450, likewise
    int field_24c;                      // the right button is down
    int field_250;                      // and the mouse moved: it's dragged
    int field_254;                      // from where
    int field_258;
};

// The page of what can be built (0x284 bytes; constructor 0x4eddf0)
class Class_00733ed4 : public Class_00733da8 {
public:
    static const Vftable vftable;

    Class_00733ed4 *FUN_004eddf0();     // the constructor
    Class_00733ed4 *FUN_004ede50(unsigned flags);   // slot 0, the deleting destructor
    int FUN_004edee0(Class_0073b520 *tabs, int index);  // made
    void FUN_004ee0f0();                // filled again
    void FUN_004ee000();                // brought up to date (0x47e0b0)
    void FUN_004ee710();                // and the counts of what's being built

    // Its slots
    static void __stdcall FUN_004ee630(LSType_00715ff0 *text, LSType_00715ff0 *line);   // 44
    int FUN_004ee660(int index, int twice);     // 52: that building chosen, to be placed
    int FUN_004ee690(int index);        // 53: one being built given up
    float FUN_004ee6d0(int a);               // 54
    const Type_004e4970 *FUN_004ee6e0(int index, Class_0073ae94 **meshes);  // 55

    PageArray<int, Class_0072b6a0> field_25c;   // the buildings' ids
    PageArray<int, Class_0072b6a0> field_270;   // how many of each are being built
};

// The page of the buildings (0x28c bytes; constructor 0x4ee950)
class Class_00733fdc : public Class_00733da8 {
public:
    static const Vftable vftable;

    Class_00733fdc *FUN_004ee950();     // the constructor
    Class_00733fdc *FUN_004eea20(unsigned flags);   // slot 0, the deleting destructor
    int FUN_004eeab0(Class_0073b520 *tabs, int index);  // made
    int FUN_004eebd0(unsigned message, unsigned id, unsigned position);     // slot 38
    void FUN_004eefd0();                // filled again
    void FUN_004eec70();                // brought up to date (0x47e0b0)
    void FUN_004eee10();                // the ones selected shown pressed
    void FUN_004eee90();                // emptied for good (0x4834d0)

    // Its slots
    int FUN_004eef30();                 // 34: its kind
    int FUN_004eef40(int index, int twice);     // 52: that building selected
    int FUN_004eefa0(int index);        // 53
    float FUN_004ef890(int a);               // 54
    const Type_004e4970 *FUN_004ef8a0(int index, Class_0073ae94 **meshes);  // 55
    int FUN_004ef8d0(int index);        // 56
    int FUN_004ef910();                 // 58

    PageArray<int, Class_0072b6a0> field_25c;   // the buildings' hit points
    PageArray<int, Class_0072b6a0> field_270;   // and shields
    int field_284;                      // DAT_00746588, as it was drawn
    int field_288;                      // DAT_0074658c, likewise
};

// The page of the units with lists (0x234 bytes; constructor 0x4efc00)
class Class_007340e4 : public Class_00733da8 {
public:
    static const Vftable vftable;

    Class_007340e4 *FUN_004efc00();     // the constructor
    Class_007340e4 *FUN_004efc20(unsigned flags);   // slot 0, the deleting destructor
    int FUN_004efc50(Class_0073b520 *tabs, int index);  // made
    void FUN_004f00c0();                // filled again
    void FUN_004efd70();                // brought up to date (0x47e0b0)
    void FUN_004efe60();                // the ones selected shown pressed
    void FUN_004effd0();                // emptied for good (0x4834d0)

    // Its slots
    int FUN_004f0030();                 // 34: its kind
    int FUN_004f0040(int index, int twice);     // 52: that unit selected
    int FUN_004f00a0(int index);        // 53
    float FUN_004f0390(int a);               // 54
    const Type_004e4970 *FUN_004f03a0(int index, Class_0073ae94 **meshes);  // 55
    int FUN_004f04f0(int index);        // 56
};

// The page of the vehicles (0x4d4 bytes; constructor 0x4f0680): those of one
// of twelve sorts, chosen from a list
class Class_007341ec : public Class_00733da8 {
public:
    static const Vftable vftable;

    Class_007341ec *FUN_004f0680();     // the constructor
    Class_007341ec *FUN_004f07f0(unsigned flags);   // slot 0, the deleting destructor
    int FUN_004f08d0(Class_0073b520 *tabs, int index);  // made
    int FUN_004f0a00(unsigned message, unsigned id, unsigned position);     // slot 38
    void FUN_004f0b80(int leaving, int entering);   // slot 39
    int FUN_004f0c20(int x, int y, unsigned keys);  // slot 16
    void FUN_004f0c90();                // brought up to date (0x47e0b0)
    void FUN_004f0ea0();                // the sorts' lists filled again
    void FUN_004f13b0();                // the ones selected shown pressed
    void FUN_004f1460();                // the list of sorts made
    void FUN_004f1580(int choose);      // and filled: with choose, its first chosen if the
                                        // one it had is gone
    unsigned FUN_004f1730(Class_00730aec *vehicle);    // the sorts a
                                        // vehicle is of, a bit each
    void FUN_004f18e0(Class_0072b6fc *vehicle);     // a vehicle added
    void FUN_004f1ae0(Class_0072b6fc *vehicle);     // and removed
    void FUN_004f1d60();                // emptied for good (0x4834d0)
    void FUN_004f1ff0();                // filled again with the sort chosen

    // Its slots
    int FUN_004f1e00();                 // 34: its kind
    void FUN_004f1e10(RECT *rect);      // 40: the list of sorts takes its room
    int FUN_004f1f00(int index, int twice);     // 52: that vehicle selected
    int FUN_004f1fb0(int index);        // 53
    float FUN_004f2300(int a);               // 54
    const Type_004e4970 *FUN_004f2310(int index, Class_0073ae94 **meshes);  // 55
    int FUN_004f2350(int index);        // 56
    int FUN_004f23a0();                 // 59
    Class_0073c898 *FUN_004f23b0();     // 62
    Class_0073c898 *FUN_004f23c0();     // 63

    RECT field_25c;                     // the room for its items and the list
    int field_26c;                      // its left and top, from the tabs'
    int field_270;
    Class_0073b8b0 *field_274;          // the list of sorts
    int field_278;                      // to be filled again when its tab is chosen
    void show_vehicle(Class_0072b6fc *vehicle);
    void choose_first();                // the first of the sorts there are shown

    unsigned field_27c;                 // the sorts it can show, a bit each
    unsigned field_280;                 // those with a vehicle
    int field_284;                      // the sort chosen, or -1 (the game's +0x240)
    PageArray<int, Class_0072b6a0> field_288;       // the sorts in the list, by line
    PageArray<int, Class_0072b6a0> field_29c[14];   // the vehicles' hit points, by sort
    PageArray<int, Class_0072b6a0> field_3b4[14];   // and shields
    int field_4cc;                      // DAT_00746588, as it was drawn
    int field_4d0;                      // DAT_0074658c, likewise
};

// The page of what a lab can research or a factory make (kind 8), for the
// building the panel shows (DAT_00780ed4)
class Class_00734448 : public Class_00733da8 {
public:
    static const Vftable vftable;

    Class_00734448 *FUN_004f4ca0(unsigned flags);   // slot 0, the deleting destructor
    int FUN_004f4d60(Class_0073b520 *tabs, int index, int sort);    // made
    void FUN_004f5480();                // brought up to date
    void FUN_004f58d0();                // filled again
    int FUN_004f6220(int *id, int *index);      // the item the mouse is over: its id
    void FUN_004f6300(int id, int a, int b);

    // Its slots
    int FUN_004f5470();                 // 34: its kind
    int FUN_004f6120(int index, int twice);     // 52: one more made
    int FUN_004f6160(int index);        // 53: one fewer
    float FUN_004f61d0(int a);               // 54
    const Type_004e4970 *FUN_004f61e0(int index, Class_0073ae94 **meshes);  // 55

    void count_text(LSType_00715ff0 &text, int next, int all);    // inline (src/pages.cpp)

    // The constructor, inline
    static __forceinline void construct_words(PageArray<int, Class_0072b6a0> &words)
    {
        set_vftable(&words, &Class_0072b6b0::vftable);
        words.field_4 = 0;
        words.field_8 = words.field_c = words.field_10 = 0;
    }
    __forceinline Class_00734448 *construct()
    {
        FUN_004e4fe0();
        construct_words(field_260);
        construct_words(field_274);
        construct_words(field_288);
        set_vftable(this, &vftable);
        field_2a0 = -1;
        field_2ac = 0;
        return this;
    }

    int field_25c;                      // what it makes: 1 on land, 2 on water, 4 in the air,
                                        // 0x10 the military's, 0x20 the civilians'
    PageArray<int, Class_0072b6a0> field_260;   // the records' ids
    PageArray<int, Class_0072b6a0> field_274;   // how many of each are next in its queue
    PageArray<int, Class_0072b6a0> field_288;   // and in all of it
    int field_29c;                      // whether the queue is made over and over: both are shown
    int field_2a0;                      // the record being made, or -1
    int field_2a4;                      // how long that takes
    int field_2a8;                      // and how much of it is done
    int field_2ac;                      // whether the units limit holds it
};

// The page of what an object can build (0x27c bytes; kind 9), for the one
// the panel shows (DAT_00780ecc)
class Class_00734550 : public Class_00733da8 {
public:
    static const Vftable vftable;

    Class_00734550 *FUN_004f65a0(unsigned flags);   // slot 0, the deleting destructor
    int FUN_004f6600(Class_0073b520 *tabs, int index, int sort, int counted); // made
    void count_commands();
    void FUN_004f6c50();                // filled again
    void FUN_004f74e0(int index, Class_0073ae94 **meshes, const Type_004e4970 **look);
                                        // a command's meshes
    void FUN_004f72a0(int index, LSType_00715ff0 *name, LSType_00715ff0 *cost); // and its texts

    // Its slots
    int FUN_004f6c40();                 // 34: its kind
    int FUN_004f7170(int index, int twice);     // 52
    float FUN_004f7230(int a);               // 54
    const Type_004e4970 *FUN_004f7240(int index, Class_0073ae94 **meshes);  // 55

    // The constructor, inline
    __forceinline Class_00734550 *construct()
    {
        FUN_004e4fe0();
        field_260.field_4 = 0;
        field_260.field_8 = field_260.field_c = field_260.field_10 = 0;
        set_vftable(&field_260, &Class_0072b6a0::vftable);
        set_vftable(this, &vftable);
        field_25c = 0;
        field_274 = 0;
        field_278 = 0;
        return this;
    }

    int field_25c;                      // which of the four: production, economy, defence, other
    PageArray<int, Class_0072b6a0> field_260;   // the buildings' ids
    int field_274;                      // how many commands come after them
    unsigned field_278;                 // which of the eight, a bit each
};

// --- the panels -------------------------------------------------------------

// The panel whose child 0x210d is the tabs of the game's pages (0x94 bytes;
// constructor 0x4f2400; kind 6): DAT_00a3d25c
class Class_007342f8 : public Class_0073b1bc {
public:
    static const Vftable vftable;

    Class_007342f8 *FUN_004f2400(unsigned style, const RECT *where, Class_0073c898 *look);   // the constructor
    Class_007342f8 *FUN_004f23d0(unsigned flags);   // slot 0, the deleting destructor
    int FUN_004f2430();                 // slot 34: its kind
    int FUN_004f2440(int x, int y, unsigned keys);  // slot 16: the mouse moved, told to the
                                        // page shown

    Class_0073b520 *field_90;           // the tabs, once it has asked for them
};

// Where the panel was for an object that builds, for the next time
struct Type_00780ee4 {
    Class_0073d150 *field_0;            // the object, held
    int field_4;                        // the page shown
    PageArray<int, Class_0072b6a0> field_8;     // the first item each page showed

    Type_00780ee4 *FUN_004972e0(unsigned flags);    // the deleting destructor
    void LS_00498710();                 // and the destructor

    __forceinline void destroy()
    {
        field_8.FUN_00438a50();
        if (field_0)
            field_0->give_up();
    }
};

// The panel of what the labs and the factories do (0xb0 bytes; constructor
// 0x4f26f0; kind 7)
class Class_007343b0 : public Class_0073b1bc {
public:
    int FUN_004f3040();                 // 1 or 2: 0x652a70 is told 1 or 0
    void FUN_004f34c0(int id, int other, BYTE change);   // a production record changed
    void FUN_004f3510(int id);          // and added
    void FUN_004f3560(int item);        // a research item done: it does nothing
    void FUN_004f3570(int entry, int enabled);  // a building enabled or not: the same
    void FUN_004f4190();                // an object it shows is gone
    void FUN_004f2c40();                // brought up to date (0x47e0b0)

    static const Vftable vftable;

    Class_007343b0 *FUN_004f26f0();     // the constructor
    Class_007343b0 *FUN_004f27a0(unsigned flags);   // slot 0, the deleting destructor
    void FUN_004f2e90();                // emptied for good (0x4834d0)
    int FUN_004f3350();                 // shows what's selected, if it's the player's lab or
                                        // factory
    void FUN_004f3580();                // its pages filled again
    void FUN_004f35f0(Class_0073d150 *object);      // the page and the place kept for it
    void FUN_004f3a70(Class_0073d150 *object);      // made to show what a building makes
    void FUN_004f3900(Class_0073d150 *object);      // the page and the place it had for an
                                        // object, shown again
    void FUN_004f4040(Class_0073d150 *object);      // made to show what an object can build
    void FUN_004f4270();
    void FUN_004f4af0();                // the pages' tips closed
    void LS_004f4990();                 // the panel's, and given up
    Class_0073c5d0 *FUN_004f4bb0(int *id, int *index);  // the item the mouse is over, and its
                                        // page
    int FUN_004f2b90(int x, int y, unsigned keys);  // slot 16, as Class_007342f8's
    int FUN_004f2c30();                 // slot 34: its kind

    int field_90;                       // what it shows: 1 what an object can build, 2 what a
                                        // building makes; 0 nothing
    Class_0073b520 *field_94;           // its pages, once made
    Tips field_98;                      // their tips
    int field_ac;                       // DAT_0074657c, as it was drawn
};

#endif
