// The game's windows: counted objects of one root, Class_0073c8d0, whose
// references are at +4 (Class_0073d168, src/counted.h). Two families derive
// from it: the controls (Class_0073badc: buttons, texts, bars, lists, tabs;
// src/widgets.h) and the windows that hold them (Class_0073b1bc: the panels,
// src/pages.h, the dialogs, src/dialog.h, and the tabs' pages). A window's
// slot 34 gives its kind, by number. The slots are written by tools/vtable.py; only what
// our code reads is a field.
#ifndef E2150_WINDOW_H
#define E2150_WINDOW_H

#include <windows.h>
#include "sound.h"
#include "counted.h"
#include "string.h"

class Class_0072b6fc;
class Class_0072c744;
class Class_00730aec;
class Class_0073ae70;               // a texture, src/mesh.h
class Class_0073badc;
struct ImageColour;                 // src/widgets.h
struct ImageParts;
class Class_007343b0;               // src/pages.h

// The vtable stored as a constructor of the compiler's does it: kept in its
// place among the stores around it
__forceinline void keep_vftable(void *object, const Vftable *table)
{
    *(const Vftable *volatile *)object = table;
}

// How a window or a control looks (0x2c bytes; vtable 0x73c898), read by
// 0x65c130 from the file 0x667dc0 names, 0x65c660 making them: its size and
// its states, each by a number
class Class_0073c890 {
public:
    int FUN_00494e60();                 // the first, or -1 without any
    __forceinline int first()
    {
        return field_4 ? *field_4 : -1;
    }
    // The values kept for a kind, or 0
    const int *FUN_0065bfe0(int kind);
    Class_0073c890 *FUN_0065bfa0(unsigned flags);   // slot 0: the deleting destructor

    static const Vftable vftable;

    BYTE unknown_00[4];                 // its vtable
    int *field_4;                       // the first; then each kind's: the kind in the high
                                        // half and how many in the low, and the values
};

// A state (0xc4 bytes; vtable 0x73c894)
class Class_0073c894 : public Class_0073d168 {
public:
    Class_0073c894 *FUN_0065c030(unsigned flags);   // slot 0: the deleting destructor

    static const Vftable vftable;

    Class_0073c890 field_8;             // the first value: the font's index in DAT_00a3d304;
                                        // the second: the sound's in DAT_00a3d31c. Kind 2's: the
                                        // looks of its parts, by their index in DAT_00a3d2ec
    RECT field_10[9];                   // its pieces in their images: the middle, the top, the
                                        // bottom, the left, the right, ...
    int field_a0[9];                    // their images, or -1
};

__forceinline void Type_006cde90::let_go()
{
    if (field_0 && --field_0->field_4 == 0)
        field_0->FUN_006ffca0(1);
}

// The states by their number: an MFC CMap (vtable 0x73c89c)
class Class_0073c89c {
public:
    struct Entry {
        Entry *field_0;                 // the next
        unsigned field_4;               // its hash
        WORD field_8;                   // the state's number
        Class_0073c894 *field_c;
    };

    int FUN_004961e0(WORD state, Class_0073c894 **out);     // looked up, held in out: 0 if it's not
                                        // there
    Class_0073c89c *FUN_00669200(unsigned flags);   // slot 3: the deleting destructor
    Class_0073c89c *LS_0067dd40(int block);     // the constructor: its entries come this many at
                                        // a time
    Entry *FUN_006698a0();              // a new entry, of no bucket yet (MFC's NewAssoc)

    static const Vftable vftable;

    // One looked up, inline: the entry, or 0
    __forceinline Entry *entry(WORD state)
    {
        if (!field_4)
            return 0;
        for (Entry *entry = field_4[(state >> 4) % field_8]; entry; entry = entry->field_0)
            if (entry->field_8 == state)
                return entry;
        return 0;
    }

    __forceinline int find(WORD state, Type_006cde90 &out)
    {
        Entry *found = entry(state);
        if (!found)
            return 0;
        out.field_0 = found->field_c;
        if (out.field_0)
            ++out.field_0->field_4;
        return 1;
    }

    BYTE unknown_00[4];                 // its vtable
    Entry **field_4;                    // the hash table
    unsigned field_8;                   // its size: 17
    int field_c;                        // how many
    Entry *field_10;                    // the free entries
    struct Type_006ffe20 *field_14;     // the blocks they're in (src/collection.h)
    int field_18;                       // the entries a block has
};

class Class_0073c898 {
public:
    // Read from a file with looks: 0 if it's bad
    int FUN_0065c130(class Class_0073d078 *stream);

    // A piece of a state's, and what it says of a kind
    __forceinline const RECT &piece(WORD state, int index)
    {
        Type_006cde90 found;
        found.field_0 = 0;
        field_10.FUN_004961e0(state, &found.field_0);
        const RECT &piece = found.field_0->field_10[index];
        found.FUN_006cde90();
        return piece;
    }
    // The same with the look-up inline
    __forceinline const RECT &held_piece(WORD state, int index)
    {
        Type_006cde90 found;
        found.field_0 = 0;
        field_10.find(state, found);
        const RECT &piece = found.field_0->field_10[index];
        found.FUN_006cde90();
        return piece;
    }
    __forceinline const RECT &found_piece_freed(WORD state, int index)  // let go by a call
    {
        Type_006cde90 found;
        found.field_0 = 0;
        field_10.find(state, found);
        const RECT &piece = found.field_0->field_10[index];
        if (found.field_0)
            found.field_0->FUN_00462c20();
        return piece;
    }
    // What a state says of a kind
    __forceinline const int *values(WORD state, int kind)
    {
        Type_006cde90 found;
        found.field_0 = 0;
        field_10.find(state, found);
        const int *values = found.field_0 ? found.field_0->field_8.FUN_0065bfe0(kind) : 0;
        found.let_go();
        return values;
    }
    __forceinline const int *called_values(WORD state, int kind)
    {
        Type_006cde90 found;
        found.field_0 = 0;
        field_10.FUN_004961e0(state, &found.field_0);
        const int *values = found.field_0 ? found.field_0->field_8.FUN_0065bfe0(kind) : 0;
        found.FUN_006cde90();
        return values;
    }
    // Both with the state looked up by a call and let go by another
    __forceinline const RECT &freed_piece(WORD state, int index)
    {
        Type_006cde90 found;
        found.field_0 = 0;
        field_10.FUN_004961e0(state, &found.field_0);
        const RECT &piece = found.field_0->field_10[index];
        if (found.field_0)
            found.field_0->FUN_00462c20();
        return piece;
    }
    __forceinline const int *freed_values(WORD state, int kind)
    {
        Type_006cde90 found;
        found.field_0 = 0;
        field_10.FUN_004961e0(state, &found.field_0);
        const int *values = found.field_0 ? found.field_0->field_8.FUN_0065bfe0(kind) : 0;
        if (found.field_0)
            found.field_0->FUN_00462c20();
        return values;
    }
    // The state looked up inline and let go by a call
    __forceinline const int *found_values_freed(WORD state, int kind)
    {
        Type_006cde90 found;
        found.field_0 = 0;
        field_10.find(state, found);
        const int *values = found.field_0 ? found.field_0->field_8.FUN_0065bfe0(kind) : 0;
        if (found.field_0)
            found.field_0->FUN_00462c20();
        return values;
    }
    struct Type_0065de70 *font(Type_006cde90 &found);
    struct Type_0065de70 *font_called(Type_006cde90 &found);
    struct Type_0065de70 *called_font(WORD state);
    struct Type_0065de70 *called_font_first(WORD state);
    struct Type_0065de70 *called_font_freed(WORD state);
    struct Type_0065de70 *FUN_006378e0(WORD state);    // the font of a state, or 0
    struct Type_0065de70 *found_font(WORD state);      // the same inline, with the look-up; its
    struct Type_0065de70 *found_font_called(WORD state);    // the look-up by a call
    struct Type_0065de70 *found_font_first(WORD state);     // first value by a call; the state
    struct Type_0065de70 *found_font_freed(WORD state);     // let go by one; and inline
    struct Type_0065de70 *found_font_let_go(WORD state);
    __forceinline const int *held_values(WORD state, int kind)
    {
        Type_006cde90 found;
        found.field_0 = 0;
        field_10.find(state, found);
        const int *values = found.field_0 ? found.field_0->field_8.FUN_0065bfe0(kind) : 0;
        found.FUN_006cde90();
        return values;
    }

    __forceinline void play(WORD state);
    __forceinline void play_called(WORD state);
    __forceinline void play_let_go(WORD state);
    const int *FUN_00629170(WORD state, int kind);      // values(), out of line
    const struct LSType_0063bbe0 *FUN_006634e0(WORD state, int index);   // piece(), out of line
    Sound *FUN_0062dc70(WORD state);     // the sound of a state, or 0

    virtual Class_0073c898 *FUN_0065c070(unsigned flags);   // the deleting destructor

    static const Vftable vftable;

    // One of a state's pieces, its texture (0 without) and its image's number in
    // that, or -1 (src/looks.cpp)
    class Class_0073ae70 *FUN_00663550(WORD state, int index);
    int FUN_006635f0(WORD state, int index);

    DWORD field_4;                      // bits; 1 and 2: its width and height are the pieces' whole
                                        // ones, scaled as the screen is (4 and 8 once they are)
    int field_8;                        // its width, or 0 for any: without the bit its sides',
                                        // below 0
    int field_c;                        // and its height, the same with its top and bottom
    Class_0073c89c field_10;            // its states
};

// The looks, by their number (0x65c660): 4 the dialogs' units, 6 a list's,
// 8 the tabs', 10 and 13 a scroll bar's, upright and across, 15 a slider's,
// 17 a progress bar's, 19 a tip's, 21 a window's in another
extern "C" Class_0073c898 **DAT_00a3d2ec;

// The sounds, by their number
extern "C" Sound **DAT_00a3d31c;
extern "C" int __stdcall FUN_006756a0(Sound *sound);    // played

// The images a window is drawn as (0x70 bytes; constructor 0x65ee00)
class Class_0073c8bc;

class Class_0073c8d0;

// An element of theirs as it's made: 0
struct WindowSlot {
    WindowSlot() : field_0(0) {}

    Class_0073c8d0 *field_0;
};

// The windows' arrays (0x14 bytes): MFC's CArray with counted pointers for
// elements, the same code for all but the vtable, whose first three slots
// they share
template <class T>
class WindowArray {
public:
    virtual unsigned FUN_00404110();
    virtual void FUN_00404120();
    virtual void FUN_00404120_s2();

    typedef T Element;

    // An element, 0 past the end or before the start
    __forceinline T *get(int index)
    {
        return index < field_8 ? field_4[index] : 0;
    }
    __forceinline int count() const { return field_8; }
    __forceinline T *at(int index) const { return field_4[index]; }

    // MFC's RemoveAt with a count of one, inline; the first with the
    // elements' destructor called
    __forceinline void remove_at_called(int index)
    {
        int move = field_8 - (index + 1);
        Type_006cde90 *gone = (Type_006cde90 *)&field_4[index];
        for (int count = 1; count; count--, gone++)
            gone->FUN_006cde90();
        if (move)
            memcpy(&field_4[index], &field_4[index + 1], move * sizeof *field_4);
        field_8--;
    }
    __forceinline void remove_at(int index)
    {
        int move = field_8 - (index + 1);
        T **gone = &field_4[index];
        for (int count = 1; count; count--, gone++)
            if (*gone)
                (*gone)->give_up();
        if (move)
            memcpy(&field_4[index], &field_4[index + 1], move * sizeof *field_4);
        field_8--;
    }

    // The same with the element's deleting destructor
    __forceinline void remove_at_deleting(int index)
    {
        int move = field_8 - (index + 1);
        destroy_elements((Type_006cde90 *)&field_4[index], 1);
        if (move)
            memcpy(&field_4[index], &field_4[index + 1], move * sizeof *field_4);
        field_8--;
    }

    __forceinline void remove_at_freed(int index)       // the same with them let go by a call
    {
        int move = field_8 - (index + 1);
        free_elements(&field_4[index], 1);
        if (move)
            memcpy(&field_4[index], &field_4[index + 1], move * sizeof *field_4);
        field_8--;
    }

    static __forceinline void free_elements(T **elements, int count)
    {
        for (; count; count--, elements++)
            if (*elements)
                (*elements)->FUN_00462c20();
    }
    static __forceinline void destroy_elements(Type_006cde90 *elements, int count)
    {
        for (; count; count--, elements++)
            elements->FUN_006cdeb0(0);
    }
    static __forceinline void make_elements(WindowSlot *elements, int count)
    {
        memset((void *)elements, 0, count * sizeof *elements);
        for (; count; count--, elements++)
            ::new ((void *)elements) WindowSlot;
    }

    // MFC's Add, inline; the second with the one that was there let go by a
    // call
    __forceinline void add(T *element)
    {
        int index = field_8;
        FUN_0063b4f0(index + 1, -1, 1);
        assign_window(field_4[index], element);
    }
    __forceinline void add_called(T *element)
    {
        int index = field_8;
        FUN_0063b4f0(index + 1, -1, 1);
        assign_window_called(field_4[index], element);
    }

    // MFC's InsertAt, inline
    __forceinline void insert_at(int index, T *element, int count)
    {
        if (index >= field_8) {
            FUN_0063b4f0(index + count, -1, 1);
        } else {
            int size = field_8;
            FUN_0063b4f0(size + count, -1, 1);
            destroy_elements((Type_006cde90 *)&field_4[size], count);
            FUN_0071eb10(&field_4[index + count], &field_4[index], (size - index) * sizeof *field_4);
            make_elements((WindowSlot *)&field_4[index], count);
        }
        for (; count; count--)
            assign_window(field_4[index++], element);
    }

    // The same with a count of one and the elements let go of inline
    static __forceinline void let_go_elements(T **elements, int count)
    {
        for (; count; count--, elements++)
            if (*elements)
                (*elements)->give_up();
    }
    __forceinline void set_size(int size, int step = -1) { FUN_0063b4f0(size, step, 1); }
    __forceinline void insert_at_inline(int index, T *element, int count = 1)
    {
        if (index >= field_8) {
            set_size(index + count);
        } else {
            int size = field_8;
            set_size(field_8 + count);
            let_go_elements(&field_4[size], count);
            FUN_0071eb10(&field_4[index + count], &field_4[index], (size - index) * sizeof *field_4);
            make_elements((WindowSlot *)&field_4[index], count);
        }
        for (; count; count--)
            assign_window(field_4[index++], element);
    }

    void FUN_0063b4f0(int size, int step, int free);    // MFC's SetSize; step: -1 for the one it has

    T **field_4;                        // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// A window's images (vtable 0x73c954)
class Class_0073c954 : public WindowArray<Class_0073c8bc> {
public:
    virtual Class_0073c954 *FUN_006695b0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;
};

// A window's children
class Class_0073b254 : public WindowArray<Class_0073c8d0> {
public:
    virtual Class_0073b254 *FUN_0063b000(unsigned flags);  // the deleting destructor

    static const Vftable vftable;
};

// A place that tells its width and its height
struct LSType_0063bbe0 : public RECT {
    int LS_0063bbe0() const;
    int LS_0063bbf0() const;
};

// A place, which its constructor clears
struct Type_005d6b60 : public RECT {
    void FUN_005d6b60();                // cleared
};

// The root (0x34 bytes; constructor 0x65efc0). Its slot 0 is
// Class_0073d168's, the deleting destructor. A window is told of the mouse
// and the keys by slots; x and y are on the screen, in pixels.
class Class_0073c8d0 : public Class_0073d168 {
public:
    virtual int FUN_0065f100(const RECT *rect, Class_0073c898 *look);   // placed: 0 if the look
                                        // doesn't fit
    virtual int FUN_00546c50();         // closed
    virtual int FUN_00546c50_s3();      // whether it's open: a window's bit 15 at +0x48
                                        // (0x6279c0)
    virtual void FUN_0065f2c0();        // its images made again, after a change
    virtual void FUN_00667640(int a);   // drawn, and its children
    virtual Class_0073c8d0 *FUN_0049bd90();     // the window it's in, or 0
    virtual Class_0073c8d0 *FUN_005463a0(int index);    // a child of its, or 0 after the last
    virtual int FUN_0049bd90_s8();
    virtual int FUN_0049bd90_s9();
    virtual int FUN_0049bd90_s10();     // its state, a number of its look's, or -1 when it's hidden
    virtual const WCHAR *FUN_0049bd90_s11();     // its text, or 0
    virtual unsigned FUN_0049bd90_s12();    // how its text is drawn: bits
    virtual unsigned FUN_0049bd90_s13();    // the caret and what's selected
    virtual int FUN_00667a00(int x, int y);     // whether a point is on it
    virtual Class_0073c8d0 *FUN_00667ca0(int x, int y);     // it or its child at a point, or 0
    virtual int LS_00671830(Class_0073c8bc *made, const Class_0073c8bc *of);     // its
                                        // frame's images made, or another's taken
    virtual int LS_006745b0(Class_0073c8bc *made, const Class_0073c8bc *of);     // its
                                        // text's
    virtual int LS_00404440();
    virtual int LS_004082b0();          // whether its text scrolls (field_34)
    virtual int FUN_00667c90(int x, int y, int keys);       // the mouse moved
    virtual int LS_00479fa0(int x, int y, int turned, int keys);    // its wheel turned
    virtual int FUN_00667c90_s17(int x, int y, int keys);   // its left button pressed
    virtual int FUN_00667c90_s18(int x, int y, int keys);   // and released
    virtual int FUN_00667c90_s19(int x, int y, int keys);   // the right one pressed
    virtual int FUN_00667c90_s20(int x, int y, int keys);   // and released
    virtual int LS_0067b000_s26(int x, int y, int keys);    // the middle one pressed
    virtual int LS_0067b000_s27(int x, int y, int keys);    // and released
    virtual int FUN_00667c90_s21(int x, int y, int keys);   // a press anywhere, while it has the
                                        // focus (its message is 0x210)
    virtual int FUN_00667c90_s22(int x, int y, int keys);   // a double click
    virtual int LS_0067b000_s30(int x, int y, int keys);    // the right one pressed anywhere (0x211)
    virtual int LS_0067b000_s31(int x, int y, int keys);    // and its double click
    virtual int LS_0067b000_s32(int x, int y, int keys);    // the middle one's (0x212)
    virtual int LS_0067b000_s33(int x, int y, int keys);    // and its double click
    virtual int FUN_00630160(int key, int b);       // a key pressed
    virtual int FUN_00630160_s24(int key, int b);   // and released
    virtual int FUN_00630160_s25(int x, int y);     // moved by this much
    virtual int FUN_005463a0_s26(int focus);        // the focus given to it or taken
    virtual int FUN_005463a0_s27(DWORD ticks);      // every frame
    virtual Class_0073c8d0 *FUN_005463a0_s28(int *captured);    // the child with the focus, and
                                        // whether it keeps the mouse
    virtual void FUN_005e4480(Class_0073c8d0 *child, int capture);  // it set
    virtual RECT FUN_006676d0();        // its place without its borders
    virtual void FUN_00667850(RECT *rect);      // the same
    virtual int FUN_0049bd90_s32();

    Class_0073c8d0 *FUN_0065efc0();     // the constructor
    void FUN_0065f090();                // the destructor
    Class_0073c8d0 *FUN_0065f000(unsigned flags);   // slot 0: the deleting destructor
    void FUN_006679c0(RECT *rect);      // slot 31's, from 0, 0

    static const Vftable vftable;

    int FUN_006661e0(int x, int y);     // the character of its text at a point, or -1
    void FUN_0062eb90(int how);         // its images' rectangles drawn (0x65dcc0's how)
    // One rectangle, or as many as it takes, added to an image's: a part of a
    // texture's image by its number (src/windowstack.cpp)
    int FUN_00666320(class Class_0073c8c0 *out, const RECT *rect, const RECT *piece,
                     class Class_0073ae70 *texture, int number, BYTE flags);
    void FUN_00663690(Class_0073c8c0 *out, const RECT *rect, WORD state, int index);
    void FUN_006668e0(Class_0073c8c0 *out, const RECT *rect, const RECT *piece,
                      Class_0073ae70 *texture, int number, int first, int last, BYTE flags);
    void FUN_00666a10(Class_0073c8c0 *out, const RECT *rect, const RECT *piece,
                      Class_0073ae70 *texture, int number, int first, int last, BYTE flags);
    int FUN_00667b20(int x, int y);     // it and its children moved by this much
    Class_0073c8d0 *FUN_00408000();     // the outermost window it's in
    int LS_00674530(const RECT *place); // put there, without a look or images
    void LS_0063bc80(int how);          // its image drawn (0x66ee90's how)
    void LS_0063be50(int how);          // its children, not by bit 1 of it
    void LS_0063bf40();                 // the lines that show found (field_40, field_44), the first
                                        // and the last cut to its place
    class Class_0073c8ac *LS_0063be90(int line, int index);     // the character after this one, or 0
    int LS_0063bef0(Class_0073c8ac *character);     // scrolled up to it if it's below: whether it
                                        // still is
    int FUN_006643a0(Class_0073c8bc *made, const Class_0073c8bc *of);   // the caret and what's
                                        // selected (src/windowimages.cpp)
    // One line of its text put into an image (src/textlayout.cpp)
    int LS_00675800(Class_0073c8bc *image, const WCHAR *text, unsigned flags, int left, int *top,
                    const RECT *place, struct Type_0065de70 **own, struct Type_0065de70 *first,
                    DWORD first_color, int *numbers, DWORD *color, WORD *blinks, DWORD *shown,
                    int *unused, class LSClass_0075a3dc *tabs, class LSClass_0075a3c8 *paragraph,
                    int *moment, DWORD *delay, Sound **sound);
    void LS_0067a900();                 // its text scrolled so that its last line ends at its top,
    void LS_0067a980();                 // its first starts at its bottom
    void LS_0067db50(DWORD now, int from);  // or on, as long as it does
    // Its images made of a texture's (Class_0073b474)
    int FUN_00666b40(Class_0073ae70 *texture, const ImageColour *colour, const ImageParts *parts,
                     int a, int b);

    __forceinline RECT rect() const { return field_20; }
    __forceinline int holds(int x, int y) const
    {
        POINT point = { x, y };
        return PtInRect(&field_20, point);
    }

    // The same, one step of it inline
    __forceinline class Class_0073b1bc *outermost()
    {
        return (class Class_0073b1bc *)(FUN_0049bd90() ? FUN_0049bd90()->FUN_00408000() : this);
    }

    // Placed as a look's size has it, and drawn (the call of the root's own
    // function, for a class known to have it)
    __forceinline int place(RECT &rect, Class_0073c898 *look, unsigned char where);

    // A reference given up, as Class_0073d150's is
    __forceinline void give_up()
    {
        if (--field_4 == 0 && this)
            FUN_006ffca0(1);
    }

    Class_0073c954 field_8;             // its images, at most 4 kept
    Class_0073c898 *field_1c;           // its look, or 0
    RECT field_20;                      // where it is on the screen
    DWORD field_30;                     // bits; 0: placed, 6: with a look, 7: hidden; -1: not made
    int field_34;                     // 1: its text scrolls, and only the lines that show are
    int field_38;                     // drawn (0x63bc80)
    int field_3c;
    int field_40;                     // the first line drawn, and the one after the last; -1 at
    int field_44;                     // first
    int field_48;                     // how far its text has scrolled (0x67a900, 0x67a980)
    int field_4c;                       // from where it starts to (0x67db50): 0 and 1 the window's
                                        // top, 2 and 3 its bottom; even ones out of its sight
    DWORD field_50;                     // the moment it did
    void (__stdcall *field_54)(int ticks, int *scrolled);   // what moves it
};

// A slot set to another window, which it holds
template <class T>
static __forceinline void assign_window(T *&slot, Class_0073c8d0 *window)
{
    T *old = slot;
    slot = (T *)window;
    if (window)
        ++window->field_4;
    if (old && --old->field_4 == 0)
        old->FUN_006ffca0(1);
}

template <class T>
static __forceinline void assign_window_called(T *&slot, T *window)
{
    T *old = slot;
    slot = window;
    if (window)
        ++window->field_4;
    if (old)
        old->FUN_00462c20();
}

// A window's reference given up by a call, and another taken over
template <class T>
static __forceinline void take_called(T *&slot, T *window)
{
    if (slot)
        slot->FUN_00462c20();
    slot = window;
}

// The window in a slot
template <class T>
static __forceinline T *window_in(T *const &slot)
{
    return slot;
}

// A window held by a local while it's called
struct HeldWindow {
    __forceinline HeldWindow() : field_0(0) {}
    __forceinline HeldWindow(Class_0073c8d0 *window) : field_0(window)
    {
        if (window)
            ++window->field_4;
    }
    __forceinline void set(Class_0073c8d0 *window)
    {
        assign_window(field_0, window);
    }
    __forceinline int is(const Class_0073c8d0 *window) const { return field_0 == window; }
    __forceinline ~HeldWindow()
    {
        if (field_0 && --field_0->field_4 == 0)
            field_0->FUN_006ffca0(1);
    }

    Class_0073c8d0 *field_0;
};

// What a window has for the texts written with an input method (0x24 bytes;
// constructor 0x66bea0): its place on the screen, its candidates
class LSClass_0075a268 {
public:
    virtual LSClass_0075a268 *LS_0066c040(unsigned flags);  // the deleting destructor
    __forceinline void give_up()
    {
        if (--field_4 == 0 && this)
            LS_0066c040(1);
    }

    Class_0073c8d0 *LS_0066c140(Class_0073c8d0 *control);   // the control to write in: the
                                        // one before, or 0
    int LS_0066c210();                  // given up: the control it was for
    int LS_0066c280(class Class_0073b8b0 *list, int entry);     // a candidate chosen, if this is
                                        // their list
    int LS_0066cd50();                  // put beside the caret
    int LS_0066ce30(int key, BYTE keys);    // a key pressed, told again if the method has no use
                                        // for it: 0 if no method is open

    int field_4;                        // the references to it
    class Class_0073b8b0 *field_8;      // the candidates' list
    Class_0073c8d0 *field_c;
    class Class_0073b1bc *field_10;     // the window
    Class_0073c8d0 *field_14;           // the control written in, or 0
    Class_0073c8d0 *field_18;           // and the one before
    int field_1c;
    BYTE field_20;
    BYTE unknown_21[3];
};
extern "C" int LSDAT_00a60054;          // an input method is open
extern "C" LSClass_0075a268 *LSDAT_00a60058;    // the one that has the control with the focus
__forceinline LSClass_0075a268 *open_method() { return LSDAT_00a60054 ? LSDAT_00a60058 : 0; }
extern "C" WCHAR *__stdcall LS_006711e0(int length);  // room for so many characters, the one buffer
extern "C" LSClass_0075a268 *__stdcall LS_0066c0f0(class Class_0073b1bc *window);   // made for one
extern "C" Class_0073c8d0 *__stdcall LS_0066c120(Class_0073c8d0 *control);  // the control with
                                        // the focus told: the one before

// A dialog's units (0x62b080) to pixels: the screen's height and width
// against those they're laid out for
extern "C" float DAT_00a3d2dc;
extern "C" float DAT_00a3d2e0;
extern "C" float DAT_009dcfc4;          // the screen's height and width themselves
extern "C" float DAT_009dcfc8;
// A reference held over a call, let go at the end of its block: taken from a
// slot in memory (copy) or from a value a call returned (set)
struct HeldSlot {
    __forceinline HeldSlot() : field_0(0) {}
    __forceinline HeldSlot(Class_0073c8d0 *window) : field_0(window)
    {
        if (field_0)
            field_0->more();
    }
    __forceinline void copy(Class_0073c8d0 *const &window)
    {
        Class_0073c8d0 *old = field_0;
        field_0 = window;
        if (field_0)
            field_0->more();
        if (old)
            old->less();
    }
    __forceinline void set(Class_0073c8d0 *window)
    {
        Class_0073c8d0 *old = field_0;
        field_0 = window;
        if (field_0)
            field_0->more();
        if (old)
            old->less();
    }
    __forceinline ~HeldSlot()
    {
        if (field_0)
            field_0->less();
    }

    Class_0073c8d0 *field_0;
};

__forceinline void to_pixels(RECT &rect)
{
    rect.left = (int)(rect.left * DAT_00a3d2e0);
    rect.top = (int)(rect.top * DAT_00a3d2dc);
    rect.right = (int)(rect.right * DAT_00a3d2e0);
    rect.bottom = (int)(rect.bottom * DAT_00a3d2dc);
}

// A place cut to a look's size: where in it, by the bits (1 the top, 2 the
// bottom, 4 the left, 8 the right, else the middle); 1 if it's the same
extern "C" int __stdcall FUN_00667a40(RECT *rect, Class_0073c898 *look, unsigned where);

__forceinline int Class_0073c8d0::place(RECT &rect, Class_0073c898 *look, unsigned char where)
{
    FUN_00667a40(&rect, look, where);
    if (!Class_0073c8d0::FUN_0065f100(&rect, look))
        return 0;
    FUN_0065f2c0();
    return 1;
}

// A window with children (0x90 bytes; constructors 0x626d60, 0x626db0,
// 0x626e10): the dialogs and the panels
class Class_0073b1bc : public Class_0073c8d0 {
public:
    virtual int FUN_0062aca0(int id);   // a control pressed by its key, the letter after its
                                        // text's '&' (0x63a400 a tab)
    virtual int FUN_00404110();         // its kind: 10 to 24 a dialog's
    virtual int FUN_00629520(int show); // shown or hidden
    virtual Class_0073c8d0 *FUN_0062a140(int id);   // a child of its (+0x58) by its id, or 0
    virtual int FUN_0062aff0(int message, int id, int param);   // a control's message: Windows'
                                        // (WM_LBUTTONDOWN, WM_HSCROLL, ...), the control's id and
                                        // the message's parameter
    // A step of its slide, with one that slides beside it to its end; at_once:
    // not by its look's steps; from where it is then: as FUN_00629a10's
    virtual void LS_006354d0(Class_0073c8d0 *beside, int at_once, int across, int down);

    Class_0073b1bc *FUN_0062f410(unsigned flags);   // slot 0: the deleting destructor
    __forceinline int show_window(int show)
    {
        if (field_30 == -1)
            return 0;
        DWORD bits;
        if (!show) {
            bits = field_6c;
            if (bits & 0x4000)
                goto same;
            bits |= 0x4000;
        } else {
            bits = field_6c;
            if (!(bits & 0x4000))
                goto same;
            bits &= ~0x4000;
        }
        field_6c = bits;
        FUN_0065f2c0();
        return field_6c & 0x4000;
    same:
        return ~field_6c >> 14 & 1;
    }
    int FUN_006278e0(int a);            // closed

    // Where it is once it has slid in (0x629fb0 inline)
    __forceinline RECT shown_place() const
    {
        RECT place = rect();
        if (field_6c & 0x40000) {
            if (field_6c & 0x80000)
                OffsetRect(&place, 0, field_64 - place.top);
            else
                OffsetRect(&place, field_64 - place.left, 0);
        }
        return place;
    }
    int FUN_00629220(Class_0073c8d0 *child);    // a child added to +0x78, taking its reference over
    int FUN_00629300(Class_0073c8d0 *child);    // and removed
    int FUN_00626f20(unsigned style, const RECT *rect, Class_0073c898 *look);   // made
    int FUN_00627070(const char *resource, Class_0073c898 *look);   // from a dialog's resource, its
                                        // controls too
    // A control of a class made in it: Windows' number for the class (0x80 a
    // button, 0x81 a text to edit, 0x82 a text, 0x83 a list, 0x84 a scroll bar,
    // 0x85 a combo box), or the game's: 0 a slider, 1 a progress bar, 2 tabs, 3
    // an image, 4 a movie, 5 a button with a mesh. 0 if it's none of these
    int FUN_00628b20(int kind, const RECT *rect, DWORD style, DWORD extended, int id, int image,
                     const WCHAR *text);
    int FUN_0062a030(Class_0073b1bc *other);    // the children of another put in it

    // The constructors: the second makes it at once
    Class_0073b1bc *FUN_00626d60();
    Class_0073b1bc *FUN_00626db0(const char *name, Class_0073c898 *look);   // by its resource
    Class_0073b1bc *FUN_00626e10(unsigned style, const RECT *rect, Class_0073c898 *look);
    void FUN_00626e70();                // the destructor
    int FUN_00629420(int (__stdcall *procedure)(Class_0073b1bc *dialog, unsigned message,
                                                int a, int b), int a, int modal, int b);
                                        // its procedure set, and called with message 1
    void FUN_00629d30(int left, int top, int upright);  // moved; how it slides in: upright, across
                                        // or, with -1, from the nearest edge
    // From where to where it slides: whether upright, and the ends. The same
    // place twice: it doesn't slide
    void FUN_00629e30(int upright, int to, int from);
    RECT FUN_00629fb0();                // shown_place(), out of line
    // Where it slides from, off the screen: over the nearest edge, or the one
    // of this number (0 the top, 1 the bottom, 2 the left, 3 the right; -1
    // any); and whether that's upright
    int FUN_00629e80(const RECT *place, int *upright);
    int FUN_00627990();                 // its children closed
    void construct_window();
    void hide();
    void end();
    // How far to move for a step of its slide, which its look has in hundredths
    // (kind 3), from this far off where it slides from
    void FUN_00629a10(int *x, int *y, int step, int across, int down);
    void FUN_00629c80(int *x, int *y, int across, int down);    // and without steps: a tenth of what's left, and one more
    RECT FUN_00628840(const RECT *rect, Class_0073c898 *look, unsigned style);  // where it is on
                                        // the screen, from a dialog's units
    // Its controls' texts by their ids
    int LS_006374c0(int id, LSType_00715ff0 *out);
    void FUN_0062af90(int id, const WCHAR *text);            // set
    void FUN_0062afc0(int id, const LSType_00715ff0 *text);
    // The same in bytes, for what isn't in UTF-16
    int FUN_0062ae70(int id, char *out, int size);
    int FUN_0062aec0(int id, Type_006fe590 *out);
    void LS_00637590(int id, const char *text);
    void LS_00637670(int id, const Type_006fe590 *text);

    // The first of the group a control is in (field_64's bit 31), and its index
    Class_0073badc *FUN_0062adb0(Class_0073badc *control, int *index);

    // Its slots
    int FUN_00626f10();                             // slot 2: closed
    int FUN_006279c0();                             // slot 3: whether it's open
    Class_0073c8d0 *FUN_006291e0(int index);        // slot 7
    int FUN_0062a130();                             // slot 9
    int FUN_0062a110();                             // slot 10
    Class_0073c8d0 *FUN_0062ad50(int x, int y);     // slot 15
    int FUN_0062a9f0(int x, int y, unsigned keys);  // slot 16
    int FUN_0062a3b0(int x, int y, int keys);       // slot 17
    int FUN_0062a4c0(int x, int y, int keys);       // slot 18
    int FUN_0062a5d0(int x, int y, int keys);       // slot 19
    int FUN_0062a6e0(int x, int y, int keys);       // slot 20
    int FUN_0062a7f0(int x, int y, int keys);       // slot 21
    int FUN_0062a8f0(int x, int y, int keys);       // slot 22
    int LS_006365f0(int x, int y, int keys);        // Lost Souls' slot 26: the middle button
    int LS_00636700(int x, int y, int keys);        // its slot 27
    int LS_00636a10(int x, int y, int keys);        // its slot 30
    int LS_00636b10(int x, int y, int keys);        // its slot 31
    int LS_00636c10(int x, int y, int keys);        // its slot 32
    int LS_00636d10(int x, int y, int keys);        // its slot 33
    int LS_00636ee0(int x, int y, int turned, int keys);    // its slot 21: the wheel
    int FUN_0062aad0(int key, int b);               // slot 23
    int FUN_0062abe0(int key, int b);               // slot 24
    int FUN_0062a350(int focus);                    // slot 26
    int FUN_0062ad30(DWORD ticks);                  // slot 27: WM_TIMER told
    Class_0073c8d0 *FUN_0062a1d0(int *captured);    // slot 28
    void FUN_0062a1f0(Class_0073c8d0 *child, int capture);  // slot 29

    static const Vftable vftable;

    LSType_00715ff0 field_58;             // its title
    unsigned field_5c;                  // its style, as a dialog's resource has it; 0 until
                                        // it's made
    int (__stdcall *field_60)(Class_0073b1bc *dialog, unsigned message, int a, int b);
    int field_64;                       // its left once it has slid in, or its top
    int field_68;                       // 0x629e80's: from which side
    DWORD field_6c;                     // bits; 14: it's hidden, 15: it's open, 18: it slides in,
                                        // 19: upright, 22: field_74 keeps the mouse
    union {
        int *field_4c;                  // where a message's answer goes (0x6279d0), or 0
        int field_4c_result;            // what it's closed with, while it slides out
    };
    Class_0073c8d0 *field_74;           // the child with the focus, or 0
    Class_0073b254 field_78;            // the children
    class LSClass_0075a268 *field_8c;   // the input method's part of it, made with it: it's told
                                        // when it closes
};

class Class_0073c668;

// A control: a button, a text, and what derives from it (0x68 bytes;
// constructor 0x62b010). What happens to it goes to its window's slot 37 as
// Windows' message.
// A string of bytes handed over by value
struct LSNarrow : public Type_006fe590 {
    __forceinline LSNarrow(const char *text) { make(text); }
    __forceinline LSNarrow(const LSNarrow &other) { copy(&other); }
    __forceinline ~LSNarrow() { destroy(); }
};

class Class_0073badc : public Class_0073c8d0 {
public:
    virtual void FUN_0062b190();        // closed
    virtual Class_0073badc *FUN_0062b810(int id);   // it, if this is its id, or 0
    virtual int FUN_005463a0_s35(int id);   // pressed, if it or a child has this key: 0 if not
    virtual const WCHAR *FUN_0062b510(); // its text
    virtual int FUN_005463a0_s37(const WCHAR *text); // set
    virtual unsigned FUN_0062b3e0(int show);    // shown or hidden: whether it was shown
    virtual int FUN_0049bd90_s39();
    virtual unsigned FUN_0062b220(int enable);  // whether it was disabled
    virtual int FUN_0062b7e0(int a);    // the focus taken

    Class_0073c8d0 *FUN_0062b010();     // the constructor
    // Made, by the bits field_64 keeps, a place in the window, its look, the
    // window, its id, and where the look is in the place (0x667a40's bits;
    // 0x10: the place is in pixels, not in the dialog's units)
    int FUN_0062b080(unsigned flags, const RECT *rect, Class_0073c898 *look, Class_0073c8d0 *window,
                     int id, unsigned where);
    void FUN_0062b350(unsigned bits, int set);  // field_64's bits set or cleared
    void FUN_0062b8c0(const LSType_00715ff0 *text);   // its text set
    void LS_006383f0(LSNarrow text);    // the same, of bytes
    void FUN_0062b8a0(const WCHAR *text);
    void FUN_0062b830(LSType_00715ff0 *out);      // its text, copied
    void LS_00638340(Type_006fe590 *out);       // copied in bytes, and set from them: it takes
    void LS_006383f0(Type_006fe590 text);       // the string
    int FUN_0062b320();                 // its id
    void FUN_0062b4b0(Class_0073c668 *tip);     // its tip set, or none
    Class_0073badc *FUN_0062b030(unsigned flags);   // slot 0: the deleting destructor
    void LS_00637830();                 // the destructor
    int LS_006379a0();                  // slot 2: closed
    int FUN_0062b210();                 // slot 3: whether it's open
    int FUN_0062b330();                 // slot 10
    Class_0073c8d0 *FUN_0062bd70(int x, int y);     // slot 15 of most controls
    int FUN_0062b520(int x, int y, int keys);   // slot 17: WM_LBUTTONDOWN told
    int FUN_0062b580(int x, int y, int keys);   // slot 18: WM_LBUTTONUP
    int FUN_0062b5e0(int x, int y, int keys);   // slot 19: WM_RBUTTONDOWN
    int FUN_0062b640(int x, int y, int keys);   // slot 20: WM_RBUTTONUP
    int FUN_0062b6a0(int x, int y, int keys);   // slot 21: 0x210
    int FUN_0062b700(int x, int y, int keys);   // slot 22: WM_LBUTTONDBLCLK
    int LS_00637f00(int x, int y, int keys);    // Lost Souls' slot 26: WM_MBUTTONDOWN
    int LS_00637f60(int x, int y, int keys);    // its slot 27: WM_MBUTTONUP
    int LS_00638080(int x, int y, int keys);    // its slot 30: 0x211
    int LS_006380e0(int x, int y, int keys);    // its slot 31: WM_RBUTTONDBLCLK
    int LS_00638140(int x, int y, int keys);    // its slot 32: 0x212
    int LS_006381a0(int x, int y, int keys);    // its slot 33: WM_MBUTTONDBLCLK
    int FUN_0062b760(int key, int b);           // slot 23: WM_KEYDOWN
    int FUN_0062b7a0(int key, int b);           // slot 24: WM_KEYUP

    // A message to the outermost window
    __forceinline int send(int message, int param);
    // Its bits changed, and its tip told whether it's hidden
    __forceinline void set_bits(DWORD bits);

    // Some of them set or cleared: 0x62b350 inline
    __forceinline void change_bits(DWORD bits, int on)
    {
        DWORD now = field_64;
        set_bits(on ? now | bits : now & ~bits);
    }
    __forceinline void change_bits_called(DWORD bits, int on)
    {
        DWORD now = field_64;
        set_bits_called(on ? now | bits : now & ~bits);
    }

    // The same with 0x63ac10 called
    __forceinline void set_bits_called(DWORD bits)
    {
        if (field_64 != bits) {
            field_64 = bits;
            FUN_0065f2c0();
            if (field_5c && field_64 & 0x4000)
                tell_tip(~field_64 >> 14 & 1);
        }
    }
    __forceinline void tell_tip(int shown);

    __forceinline int visible() { return ~field_64 & 0x4000; }

    static const Vftable vftable;

    Class_0073c8d0 *field_58;           // the window it's in
    Class_0073c668 *field_5c;           // its tip, or 0
    int field_60;                       // its id, or -1
    DWORD field_64;                     // bits; 0: disabled, 1: focused, 14: hidden, 15: open;
                                        // the others by the class
};

// A control's tip: a text shown by the mouse once it stays on the control
// (0x80 bytes; constructor 0x63a730)
class Class_0073c668 : public Class_0073c8d0 {
public:
    virtual int FUN_0063aa60();         // closed

    Class_0073c668 *FUN_0063a730();     // the constructor
    // Made: the text, where it shows, which edge of its text is straight
    // (field_58's bits 29 and 30), its look and its place, or 0 for there
    int FUN_0063a850(const WCHAR *text, const RECT *over, unsigned flags, Class_0073c898 *look,
                     const RECT *place, Class_0073c8d0 *control);
    // Made for a control, which holds it
    int FUN_0063a7c0(const WCHAR *text, Class_0073badc *control, int align, Class_0073c898 *look,
                     const RECT *place);
    int FUN_0063aa80();                 // slot 2: closed
    int FUN_0063aa90();                 // slot 10: its state: 0, or -1 while it's hidden
    int FUN_0063aaa0(DWORD ticks);      // slot 27: shown while the mouse is over its place,
                                        // since a frame before; hidden once it leaves
    int FUN_0063ac00();                 // slot 3: whether it's open
    int FUN_0063ac10(int on);           // turned on, or off and hidden
    unsigned FUN_0063ac70();            // slot 12: how its text is drawn: 0, 4 or 8, and 0x40 by
                                        // field_58's bit 24

    __forceinline void turn(int on)
    {
        if (!on) {
            if (!(field_58 & 0x4000)) {
                field_58 |= 0x14000;
                FUN_0065f2c0();
            } else
                field_58 |= 0x10000;
            field_7c = -1;
        } else
            field_58 &= ~0x10000;
    }

    static const Vftable vftable;

    DWORD field_58;                     // bits; 14: hidden, 15: open, 16: off, 29 and 30: how its
                                        // text is set
    LSType_00715ff0 field_5c;             // the text
    RECT field_60;                      // where the mouse has it shown
    Class_0073c8d0 *field_70;           // the control, or 0
    int field_74;                       // where the mouse was
    int field_78;
    DWORD field_7c;                     // when it's shown, in ticks, or -1
};

// The tip of a building the mouse stays on (0x8c bytes; vtable 0x7310a8, made
// by the game's slot 10): the interface has one at +0x334
class Class_007310a8 : public Class_0073c668 {
public:
    virtual int FUN_00494ab0(const WCHAR *text, int wide);   // made, by the mouse; wide:
                                        // the money the building lacks is shown too

    Class_007310a8 *FUN_00494a40(unsigned flags);   // slot 0: the deleting destructor
    int FUN_00494ed0(DWORD ticks);      // slot 27: the money brought up to date

    static const Vftable vftable;

    LSType_00715ff0 field_80;             // the building's name
    int field_84;                       // whether the money is shown,
    int field_88;                       // and how much it was
};

__forceinline void Class_0073badc::tell_tip(int shown)
{
    field_5c->FUN_0063ac10(shown);
}

__forceinline int Class_0073badc::send(int message, int param)
{
    int id = field_60;
    return outermost()->FUN_0062aff0(message, id, param);
}

__forceinline void Class_0073badc::set_bits(DWORD bits)
{
    if (field_64 != bits) {
        field_64 = bits;
        FUN_0065f2c0();
        if (field_5c && field_64 & 0x4000)
            field_5c->turn(~field_64 >> 14 & 1);
    }
}

// The key a text has: the letter after its '&', small, or -1
extern "C" int __stdcall FUN_0062b2c0(const WCHAR *text);

// A tab's pages
class Class_0073b5d8 : public WindowArray<Class_0073b1bc> {
public:
    virtual Class_0073b5d8 *FUN_0063b1c0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;
};

class Class_0073c548;

// And its labels
class Class_0073b5c8 : public WindowArray<Class_0073c548> {
public:
    virtual Class_0073b5c8 *FUN_0063b240(unsigned flags);  // the deleting destructor

    static const Vftable vftable;
};

// Tabs, of whose pages one is shown (0x98 bytes; constructor 0x639410)
class Class_0073b520 : public Class_0073badc {
public:
    Class_0073b520 *FUN_00639410();     // the constructor
    Class_0073b520 *FUN_00639460(unsigned flags);   // slot 0: the deleting destructor
    int show(int index);
    int FUN_00639e80(int index);        // a page shown: the one before it
    int FUN_00639560(unsigned flags, const RECT *rect, Class_0073c8d0 *window, int id,
                     Class_0073c898 *look);     // made
    int FUN_00639730(int index, class Class_0073c5d0 *page, const WCHAR *name,
                     Class_0073c898 *look);     // a page added
    int FUN_00639cd0(int index);        // a page removed
    Class_0073b1bc *FUN_004f8f20(int index);    // page(), out of line
    Class_0073c8d0 *FUN_00639ee0(int index);    // slot 7: the labels and the pages by turns
    Class_0073c8d0 *FUN_00639f60(int x, int y);         // slot 15
    int FUN_00639fe0(int x, int y, int keys);           // slot 16, the page's, as the next ones
    int FUN_0063a010(int x, int y, int keys);           // slot 17: a label pressed shows its page
    int FUN_0063a190(int x, int y, int keys);           // slot 18
    int FUN_0063a1c0(int x, int y, int keys);           // slot 19
    int FUN_0063a1f0(int x, int y, int keys);           // slot 20
    int FUN_0063a220(int x, int y, int keys);           // slot 21
    int FUN_0063a250(int x, int y, int keys);           // slot 22
    int LS_00649810(int x, int y, int turned, int keys);    // Lost Souls' slot 21, the wheel's,
    int LS_00649a70(int x, int y, int keys);    // and those of the other two buttons
    int LS_00649aa0(int x, int y, int keys);
    int LS_00649b30(int x, int y, int keys);
    int LS_00649b60(int x, int y, int keys);
    int LS_00649b90(int x, int y, int keys);
    int LS_00649bd0(int x, int y, int keys);
    int FUN_0063a280(int key, int b);                   // slot 23
    int FUN_0063a2b0(int key, int b);                   // slot 24
    void FUN_0063a350(Class_0073c8d0 *child, int capture);  // slot 29
    Class_0073c8d0 *FUN_0063a380(int id);               // slot 34: it or a page's control
    int FUN_0063a2e0(int id);                           // slot 35: a control pressed by its id

    // The page shown, or 0
    __forceinline Class_0073b1bc *current()
    {
        return field_90 >= 0 ? field_68.field_4[field_90] : 0;
    }

    // A page by its index, or 0 past the last
    __forceinline Class_0073b1bc *page(int index)
    {
        return index < field_68.field_8 ? field_68.field_4[index] : 0;
    }
    // Whether a page is the one shown
    __forceinline int shows(Class_0073b1bc *page) { return current() && current() == page; }

    static const Vftable vftable;

    Class_0073b5d8 field_68;            // the pages
    Class_0073b5c8 field_7c;            // their labels
    int field_90;                       // the one shown, or -1
    Class_0073c8d0 *field_94;           // counted
};

// The dialogs, by their kind (10 to 23), are in src/dialog.h

// The panels, or 0: what the game has as text (its child 0x2112 the
// console's); the money (0x2110 and 0x2111); the labs and factories; and the
// one whose child 0x210d is the tabs of the game's pages at +0x2f0 to +0x300
extern "C" Class_0073b1bc *DAT_00a3d224;
extern "C" Class_0073b1bc *DAT_00a3d254;
extern "C" Class_007343b0 *DAT_00a3d258;
extern "C" Class_0073b1bc *DAT_00a3d25c;

// In the game object: whether a dialog is shown, and whether it's of a kind
#define OPEN() (field_33c && field_33c->FUN_00546c50_s3())
#define DIALOG(number) (field_33c->FUN_00404110() == number)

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
static Class_0073d150 *const DAT_00730f8c = 0;

template <class T>
static __forceinline void clear_window(T *&slot)
{
    T *none = 0;
    set_window(slot, none);
}

// A window put below all the others shown (src/windowbase.cpp)
extern "C" void __stdcall LS_0067c2f0(Class_0073c8d0 *window);

#endif
