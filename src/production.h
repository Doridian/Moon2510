// A production record (Class_00732cc0): something a player can have built,
// by the parameter entries it's put together from; and the design it's
// made from while it's being put together (Type_004b9770).
#ifndef E2150_PRODUCTION_H
#define E2150_PRODUCTION_H

#include <windows.h>
#include "array.h"
#include "counted.h"
#include "string.h"
#include "stream.h"
#include "unit.h"

class Class_00732cc0;

// A string read from a stream, into a buffer of its own
extern "C" Class_0073d078 *__stdcall FUN_006ff0e0(Class_0073d078 *stream, Type_006fe590 *out);
extern "C" Class_0073d078 *__stdcall LS_00716a40(Class_0073d078 *stream, LSType_00715ff0 *out);

// (src/paramfile.cpp reads with them too)
// A field read and written as its bytes, a text with its length ahead (0
// for none, or an empty one)
template <class T>
static __forceinline void read(Class_0073d078 *stream, T &field)
{
    stream->FUN_006f4590(&field, sizeof field);
}
__forceinline void write(Class_0073d078 *stream, int value)
{
    stream->FUN_006f4990(&value, sizeof value);
}
__forceinline void write_text(Class_0073d078 *stream, const char *text)
{
    if (text) {
        int length = strlen(text);
        write(stream, length);
        if (length)
            stream->FUN_006f4990(text, length);
    } else
        write(stream, 0);
}

__forceinline void write_text(Class_0073d078 *stream, const WCHAR *text)
{
    if (text) {
        int length = wcslen(text);
        write(stream, length);
        if (length)
            stream->FUN_006f4990(text, length * sizeof *text);
    } else
        write(stream, 0);
}

// A string set to another, sharing its buffer: its operator =, inline
__forceinline void share(Type_006fe590 &to, const Type_006fe590 &from)
{
    to.release();
    to.field_0 = from.field_0;
    to.field_0->field_0++;
}

// Whether it's the same as a text
static __forceinline int same(const Type_006fe590 &a, const char *text)
{
    if (strlen(text) != a.field_0->field_8)
        return 0;
    return strcmp(a.field_0->field_c, text) == 0;
}

// A design (0x70 bytes, no vtable: named after its constructor)
struct Type_004b9770 {
    // One of its four places for equipment (0x14 bytes)
    struct Place {
        unsigned field_0;               // bits: 1 field_4 isn't 0, 4 there's something in it,
                                        // 2 which has a place of its own, 8 taken too
        unsigned field_4;               // what fits, by the entry's +0x6c for each place
        int field_8;                    // the equipment's entry, or -1
        unsigned field_c;               // what fits in the equipment's place, by its +0x40
        int field_10;                   // the entry in that, or -1
    };

    __forceinline void init_name()
    {
        field_68.field_0 = 0;
        field_68.init();
    }
    // Every place empty
    __forceinline void clear_places()
    {
        for (int i = 0; i < 4; i++) {
            field_18[i].field_0 = 0;
            field_18[i].field_8 = -1;
            field_18[i].field_4 = 0;
            field_18[i].field_10 = -1;
            field_18[i].field_c = 0;
        }
    }

    Type_004b9770 *FUN_004b9770();      // the constructor: empty
    Type_004b9770 *FUN_004b97c0(const Class_00732cc0 *record);  // from a record
    Type_004b9770 *FUN_00503460(const Type_004b9770 *other);    // operator =, out of line
    __forceinline void operator=(const Type_004b9770 &other)
    {
        field_0 = other.field_0;
        field_4 = other.field_4;
        field_8 = other.field_8;
        for (int i = 0; i < 4; i++)
            field_18[i] = other.field_18[i];
        share(field_68, other.field_68);
        field_6c = other.field_6c;
    }

    int field_0;                        // the entry it's built on, or -1
    int field_4;                        // the shield's (Class_00732cc0's +0x18)
    GUID field_8;
    Place field_18[4];
    LSType_00715ff0 field_68;             // its name
    int field_6c;                       // 0 from a record; the constructor leaves it
};

// A record (0x50 bytes; vtable 0x732cc0). One on the stack is made with
// FUN_004b9140 and given back with FUN_004b9460, called, or destruct().
class __declspec(novtable) Class_00732cc0 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004b9490(Class_0073d078 *stream);   // read from a stream
    virtual int FUN_004b9550(Class_0073d078 *stream);   // written to one
    virtual Class_00732cc0 *FUN_004b91c0(unsigned flags);   // the deleting destructor

    static const Vftable vftable;

    __forceinline void operator=(const Class_00732cc0 &other)
    {
        field_4 = other.field_4;
        field_8 = other.field_8;
        field_c = other.field_c;
        field_10 = other.field_10;
        field_14 = other.field_14;
        field_18 = other.field_18;
        field_1c = other.field_1c;
        for (int i = 0; i < 4; i++)
            field_2c[i] = other.field_2c[i];
        share(field_4c, other.field_4c);
    }

    // The copy constructor, inline
    __forceinline void copy_construct(const Class_00732cc0 &other)
    {
        field_4 = other.field_4;
        field_8 = other.field_8;
        field_c = other.field_c;
        field_10 = other.field_10;
        field_14 = other.field_14;
        field_18 = other.field_18;
        field_1c = other.field_1c;
        memcpy(field_2c, other.field_2c, sizeof field_2c);
        field_4c.field_0 = other.field_4c.field_0;
        field_4c.field_0->field_0++;
        set_vftable(this, &vftable);
    }

    Class_00732cc0 *FUN_004b9140();     // the constructor: nothing in it
    Class_00732cc0 *FUN_004b9210(const Type_004b9770 *design);  // from a design
    Class_00732cc0 *FUN_004b92c0(Class_0072b6fc *unit);     // from a unit there is
    void FUN_004b9460();                // the destructor
    int FUN_004b9680(const Class_00732cc0 *other);  // whether they make the same
    int FUN_004b9700(const Type_004b9770 *design);  // whether it makes the design's
    Class_00732cc0 *FUN_004d1fd0(const Class_00732cc0 *other);  // operator =, out of line

    // The destructor, inline. The game's stores the vtable before it reads
    // anything, as the compiler's own does.
    __forceinline void destruct()
    {
        *(const Vftable *volatile *)this = &vftable;
        field_4c.release();
        field_4c.field_0 = 0;
        set_vftable(this, &Class_0072b394::vftable);
    }

    // What the constructors start with, inline
    __forceinline void init_name()
    {
        set_vftable(this, &Class_0072b394::vftable);
        field_4c.field_0 = 0;
        field_4c.init();
    }

    int field_4;                        // its id, or -1
    int field_8;                        // what it makes: a parameter entry's id
                                        // (0x577000 reads the entry through it)
    unsigned field_c;                   // bits: 0x20 made in a building of kind
                                        // 5, 2 in one of kind 7, neither in one
                                        // of kind 6 or 0x21 (0x57b690)
    int field_10;                       // the sums of its entries' +0x14 and +0x10
    int field_14;                       // (0x52b1d0): its shield's cost in +0x14 too
    int field_18;                       // its shield: which of the entry's shields'
                                        // group (the unit's +0xb0), or -1
    GUID field_1c;                      // the script it's given: 0x5759f0's choose one of two,
                                        // by whether the computer plays (GUID_NULL at first;
                                        // 0x4b9680 compares it too)
    struct {
        int field_0;                    // the equipment in the place: its entry, or -1
        int field_4;                    // and what's in the equipment's own place
    } field_2c[4];
    LSType_00715ff0 field_4c;           // its name
};

// A name put together of a record's entries' (0x52b650) or a design's
// (0x52baf0), through the language table (not decompiled)
extern "C" LSType_00715ff0 *__stdcall FUN_0052b650(LSType_00715ff0 *out, const Class_00732cc0 *record);
extern "C" LSType_00715ff0 *__stdcall FUN_0052baf0(LSType_00715ff0 *out, const Type_004b9770 *design);

// Whether a record makes a design, its script and its name with it
static __forceinline int makes(Class_00732cc0 *record, const Type_004b9770 &design)
{
    return record->FUN_004b9700(&design) && record->field_1c == design.field_8
        && record->field_4c.is(design.field_68.chars());
}

#endif
