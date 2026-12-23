// The windows' looks (Class_0073c898, src/window.h), the fonts, sounds and
// textures they name, and what a window is drawn as: its images
// (Class_0073c8bc), each a list of rectangles (Class_0073c8ac).
#ifndef E2150_LOOKS_H
#define E2150_LOOKS_H

#include <string.h>
#include "sound.h"
#include "collection.h"
#include "building.h"
#include "widgets.h"

// The room for a rectangle's 0x34 bytes, given back to where 0x461250 has it
// from
extern "C" void __stdcall FUN_00461390(void *block);

// A sound as this has it: its slot 4 gives up a reference
class Sound {
public:
    virtual void slot_0();
    virtual void slot_1();
    virtual void slot_2();
    virtual void slot_3();
    virtual void slot_4();

    int field_4;                        // the references
};

// A rectangle of a texture on the screen (0x5c bytes; vtable 0x73c8ac, one
// slot). Its moments are ticks (DAT_00759f2c).
class Class_0073c8ac {
public:
    virtual Class_0073c8ac *FUN_0065dc90(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Class_0073c8ac *LS_0066eb40(const RECT *place);     // the constructor, with nothing in it,
    Class_0073c8ac *LS_0066ec20(const Class_0073c8ac *other);   // of another's place and texture,
    Class_0073c8ac *LS_0066ece0(const Class_0073c8ac *other, DWORD color);  // and in this colour
    // Its texture's part, the texture and which of its images; blinks: how
    // many moments it's shown, and as many not, from shown to hidden; from:
    // the moment it's first drawn
    int LS_0066eda0(const float *part, Class_0073ae70 *texture, WORD image, DWORD color,
                    WORD blinks, int filtered, int by_alpha, WORD shown, WORD hidden, DWORD from);

    void LS_0066ee90(int how);          // drawn; bits 1 and 2: 0x9dd114's test and the depth
    // Drawn in a window that scrolls, this much further down: 0 before its moment
    int LS_0066f130(int down, int how);

    __forceinline void init();
    __forceinline void let_go();
    __forceinline void whole();
    __forceinline void start();
    __forceinline void blink(DWORD now);
    __forceinline void step(DWORD now, int always_back);

    Class_0073ae70 *field_4;            // the texture, or 0
    RECT field_8;                       // where it is on the screen
    float field_18[4];                  // the texture's part: left, right, top, bottom
    float field_28;                     // what's cut off that at the top
    float field_2c;                     // and at the bottom
    DWORD field_30;                     // its colour
    BYTE unknown_34[0x38 - 0x34];
    WORD field_38;                      // bits; 0 to 12: which of the texture's images, 13: blended
                                        // by its alpha, 14: not drawn, 15: the nearest filter, not
                                        // the linear one
    WORD field_3a;                      // blinking: every how many moments it starts again; or 0
    WORD field_3c;                      // the moment of those it's shown from
    WORD field_3e;                      // and the one it's hidden from
    DWORD field_40;                     // the moment it's first drawn
    DWORD field_44;                     // its texture's images one after the other; bits 0 to 15:
                                        // how many moments each, 16 to 27: which, 28: at all,
                                        // 29 and 30: which way after the last
    DWORD field_48;                     // the moment they began
    BYTE field_4c;                      // the step to the next
    BYTE unknown_4d[0x50 - 0x4d];
    Sound *field_50;                    // played once it's drawn, or 0
    int field_54;                       // its top and its bottom, as they're drawn in a window
    int field_58;                       // that scrolls
};

__forceinline Class_0073c8ac *new_rectangle(const RECT *place)
{
    Class_0073c8ac *made = (Class_0073c8ac *)FUN_006f32e0(sizeof(Class_0073c8ac));
    return made ? made->LS_0066eb40(place) : 0;
}

// A window's image's rectangles
class Class_0073c8c0 : public OwnedArray<Class_0073c8ac> {
public:
    virtual Class_0073c8c0 *FUN_00669540(unsigned flags);  // the deleting destructor

    void FUN_00668e80(int size, int grow, int release);     // MFC's SetSize

    static const Vftable vftable;
};

// The looks: their array (DAT_00a3d2ec its elements)
class Class_0073c830 : public OwnedArray<Class_0073c898> {
public:
    virtual Class_0073c830 *FUN_006692c0(unsigned flags);  // the deleting destructor

    void FUN_00668e80(int size, int grow, int release);     // MFC's SetSize, Class_0073c8c0's too

    static const Vftable vftable;
};

// The fonts'
class Class_0073c840 : public OwnedArray<Type_0065de70> {
public:
    virtual Class_0073c840 *FUN_00669330(unsigned flags);  // the deleting destructor

    void FUN_006696f0(int size, int grow, int release);     // MFC's SetSize

    static const Vftable vftable;
};

// The sounds'
class Class_0073c850 : public OwnedArray<Sound> {
public:
    virtual Class_0073c850 *FUN_006693b0(unsigned flags);  // the deleting destructor

    void FUN_00669010(int size, int grow, int release);     // MFC's SetSize

    static const Vftable vftable;
};

// The lines of a text, as they're laid out (src/text.cpp)
class Class_0073c974 {
public:
    struct Line {
        int field_0;                    // its width
        int field_4;                    // its first character's place in the text
        int field_8;                    // how many, with the one it's broken at
        int field_c;                    // its height
    };

    Class_0073c974 *FUN_006696b0(unsigned flags);
    void FUN_004741c0(int size, int grow, int release);     // MFC's SetSize, Class_00730a58's

    static const Vftable vftable;

    BYTE unknown_00[4];                 // its vtable
    Line *field_4;                      // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// What the game reads once and keeps for each file with fonts, by its name
// (0x65d500): an array of its fonts, and one of their textures. MFC's CMap
// by a text
template <class T, class V>
class NameMap {
public:
    typedef V Value;
    struct Entry {
        Entry *field_0;                 // the next in its bucket, or free
        unsigned field_4;               // the bucket's number
        Type_006fe590 field_8;          // the name
        V *field_c;
    };

    // MFC's GetStartPosition and GetNextAssoc: -1 stands for the first entry
    __forceinline Entry *first() const { return field_c == 0 ? 0 : (Entry *)-1; }
    __forceinline void next(Entry *&position, Type_006fe590 &name, V *&value) const
    {
        Entry *entry = position;
        if (entry == (Entry *)-1)
            for (unsigned i = 0; i < field_8; i++)
                if ((entry = field_4[i]) != 0)
                    break;
        Entry *after;
        if ((after = entry->field_0) == 0)
            for (unsigned i = entry->field_4 + 1; i < field_8; i++)
                if ((after = field_4[i]) != 0)
                    break;
        position = after;
        name.ref(&entry->field_8);
        value = entry->field_c;
    }

    // MFC's Lookup: what's under a name, or 0
    __forceinline V *lookup(const char *name) const
    {
        Entry *found = entry(name, FUN_006ffde0(name) % field_8);
        return found ? found->field_c : 0;
    }
    // MFC's GetAssocAt, the bucket known
    __forceinline Entry *entry(const char *name, unsigned bucket) const
    {
        if (!field_4)
            return 0;
        for (Entry *entry = field_4[bucket]; entry; entry = entry->field_0)
            if (FUN_006ffdb0(&entry->field_8, &name))
                return entry;
        return 0;
    }
    // MFC's NewAssoc
    __forceinline Entry *make_entry()
    {
        if (!field_10) {
            // the entries start 8 bytes into a block
            Entry *entry = (Entry *)(FUN_006ffe20(&field_14, field_18, sizeof(Entry)) + 1);
            entry += field_18 - 1;
            for (int i = field_18 - 1; i >= 0; i--, entry--) {
                entry->field_0 = field_10;
                field_10 = entry;
            }
        }
        Entry *entry = field_10;
        field_10 = entry->field_0;
        field_c++;
        FUN_006ffcf0(&entry->field_8, 1);
        entry->field_c = 0;
        return entry;
    }
    // MFC's operator []: what's under a name, made with nothing if it isn't
    // there
    __forceinline V *&at(const char *name)
    {
        unsigned bucket = FUN_006ffde0(name) % field_8;
        Entry *found = entry(name, bucket);
        if (!found) {
            if (!field_4) {
                unsigned count = field_8;
                field_4 = (Entry **)FUN_006f32e0(count * sizeof(Entry *));
                memset(field_4, 0, count * sizeof(Entry *));
                field_8 = count;
            }
            found = ((T *)this)->new_entry();
            found->field_4 = bucket;
            found->field_8.assign(name);
            found->field_0 = field_4[bucket];
            field_4[bucket] = found;
        }
        return found->field_c;
    }

    // MFC's RemoveAll
    __forceinline void remove_all()
    {
        if (field_4) {
            for (unsigned i = 0; i < field_8; i++)
                for (Entry *entry = field_4[i]; entry; entry = entry->field_0)
                    FUN_006ffd10(&entry->field_8, 1);
        }
        if (field_4)
            FUN_0071e2bc(field_4);
        field_4 = 0;
        field_c = 0;
        field_10 = 0;
        field_14->FUN_006ffe50();
        field_14 = 0;
    }

    BYTE unknown_0[4];                  // its vtable
    Entry **field_4;                    // the buckets, or 0
    unsigned field_8;                   // how many: 17
    int field_c;                        // how many entries
    Entry *field_10;                    // the free ones
    Type_006ffe20 *field_14;            // the blocks they come from
    int field_18;                       // how many a block has: 10
};

class Class_0073c860 : public NameMap<Class_0073c860, Class_0073c840> {
public:
    Class_0073c860 *FUN_00669420(unsigned flags);   // slot 3: the deleting destructor
    Entry *FUN_00669920();              // a new entry, of no bucket yet (MFC's NewAssoc)
    __forceinline Entry *new_entry() { return FUN_00669920(); }

    static const Vftable vftable;
};

class Class_0073c870 : public NameMap<Class_0073c870, Class_0073ae40> {
public:
    Class_0073c870 *FUN_006694b0(unsigned flags);   // slot 3: the deleting destructor
    __forceinline Entry *new_entry() { return make_entry(); }

    static const Vftable vftable;
};

// The numbers of a line's characters in their array
class __declspec(novtable) LineCharacters {
public:
    __forceinline LineCharacters()
    {
        set_vftable(this, &Class_0072b6b0::vftable);
        field_4 = 0;
        field_10 = 0;
        field_c = 0;
        field_8 = 0;
    }

    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual LineCharacters *FUN_00438a10(unsigned flags);   // the deleting destructor

    void FUN_00496090(int size, int grow, int release);     // Class_00731084's

    int *field_4;                       // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// Those of each line, for a text that scrolls
class __declspec(novtable) LSClass_0075a2d4 {
public:
    __forceinline LSClass_0075a2d4()
    {
        set_vftable(this, &vftable);
        field_4 = 0;
        field_10 = 0;
        field_c = 0;
        field_8 = 0;
    }

    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual LSClass_0075a2d4 *LS_0067e690(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef LineCharacters Element;

    void LS_0067df40(int size, int grow, int release);      // MFC's SetSize

    LineCharacters *field_4;            // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// What a window is drawn as in one state (0x98 bytes; vtable 0x73c8bc, one
// slot)
class Class_0073c8bc : public Class_0073d168 {
public:
    Class_0073c8bc *FUN_0065ee00();     // the constructor
    Class_0073c8bc *FUN_0065ee70(unsigned flags);   // slot 0: the deleting destructor
    void LS_00670d20();                 // the destructor

    __forceinline void give_up()
    {
        if (--field_4 == 0 && this)
            FUN_006ffca0(1);
    }

    static const Vftable vftable;

    DWORD field_8;                      // the state, in its low half
    Class_0073c8c0 field_c;             // the look's pieces
    DWORD field_20;                     // the text's flags, as src/text.cpp takes them
    LSType_00715ff0 field_24;           // the text
    int field_28;                       // its top
    Class_00731084 field_2c;            // its lines: for each how many characters are drawn before
                                        // its end and how many there are, 10 bits each, and bit 31
                                        // for none
    int field_40;                       // what the window's slot 13 gave
    Class_0073c8c0 field_44;            // what's selected of it
    Class_0073c8ac *field_58;           // the caret, or 0
    LSClass_0075a2d4 field_5c;          // its lines' characters
    Class_0073c8c0 field_70;            // its characters
    Class_0073ae40 field_84;            // the textures its marks name
};

// An image put in a window's array, the one there let go of
static __forceinline void assign_window(Class_0073c8bc *&slot, Class_0073c8bc *image)
{
    Class_0073c8bc *old = slot;
    slot = image;
    if (image)
        ++image->field_4;
    if (old && --old->field_4 == 0)
        old->FUN_006ffca0(1);
}

// The windows shown, the last the topmost, and the one with the keys: held,
// or 0
class Class_0073c880 : public WindowArray<Class_0073c8d0> {
public:
    virtual Class_0073c880 *FUN_00669630(unsigned flags);  // the deleting destructor

    static const Vftable vftable;
};

extern "C" Class_0073c880 DAT_00a3d2b0;
extern "C" Class_0073c8d0 *DAT_00a3d2c4;
extern "C" int DAT_00a3d2a8;            // whether that one has the mouse too
extern "C" void __stdcall FUN_00668980(Class_0073c8d0 *window);     // one taken from them

// All of these at once, by the names of their elements in src/window.h
extern "C" Class_0073c830 DAT_00a3d2e8;     // the looks
extern "C" Class_0073c840 DAT_00a3d300;     // the fonts
extern "C" Class_0073c850 DAT_00a3d318;     // the sounds
extern "C" Class_0073ae40 DAT_00a3d330;     // the looks' textures
extern "C" Class_0073ae40 DAT_00a3d2c8;     // the fonts'
extern "C" Class_0073c860 DAT_00a3d288;     // the fonts kept by their file
extern "C" Class_0073c870 DAT_00a3d268;     // and their textures

// An array's destructor, inline
template <class A>
__forceinline void destroy_array(A *array)
{
    set_vftable(array, &A::vftable);
    if (array->field_4) {
        destroy_elements(array->field_4, array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
}

// A state's piece, its texture and the image of it, or 0 and -1
__forceinline const RECT *state_piece(Class_0073c898 *look, WORD state, int index)
{
    Type_006cde90 found;
    found.field_0 = 0;
    look->field_10.find(state, found);
    const RECT *piece = &found.field_0->field_10[index];
    found.let_go();
    return piece;
}

__forceinline Class_0073ae70 *state_texture(Class_0073c898 *look, WORD state, int index)
{
    Type_006cde90 found;
    found.field_0 = 0;
    look->field_10.find(state, found);
    int image = found.field_0->field_a0[index];
    if (image < 0) {
        found.let_go();
        return 0;
    }
    Class_0073ae70 *texture = DAT_00a3d330.field_4[image & 0xff];
    found.let_go();
    return texture;
}

__forceinline int state_image(Class_0073c898 *look, WORD state, int index)
{
    Type_006cde90 found;
    found.field_0 = 0;
    look->field_10.find(state, found);
    int image = found.field_0->field_a0[index];
    if (image < 0) {
        found.let_go();
        return -1;
    }
    int number = image >> 8;
    found.let_go();
    return number;
}

#endif
