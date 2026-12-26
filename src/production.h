// A production record (ProductionRecord): something a player can have built,
// by the parameter entries it's put together from; and the design it's
// made from while it's being put together (VehicleDesign).
#ifndef E2150_PRODUCTION_H
#define E2150_PRODUCTION_H

#include <windows.h>
#include "array.h"
#include "counted.h"
#include "string.h"
#include "stream.h"
#include "unit.h"

class ProductionRecord;

// A string read from a stream, into a buffer of its own
extern "C" Stream *__stdcall read_string(Stream *stream, ByteText *out);
extern "C" Stream *__stdcall read_wide_string(Stream *stream, WideText *out);

// (src/paramfile.cpp reads with them too)
// A field read and written as its bytes, a text with its length ahead (0
// for none, or an empty one)
template <class T>
static __forceinline void read(Stream *stream, T &field)
{
    stream->read(&field, sizeof field);
}
__forceinline void write(Stream *stream, int value)
{
    stream->write(&value, sizeof value);
}
__forceinline void write_text(Stream *stream, const char *text)
{
    if (text) {
        int length = strlen(text);
        write(stream, length);
        if (length)
            stream->write(text, length);
    } else
        write(stream, 0);
}

__forceinline void write_text(Stream *stream, const WCHAR *text)
{
    if (text) {
        int length = wcslen(text);
        write(stream, length);
        if (length)
            stream->write(text, length * sizeof *text);
    } else
        write(stream, 0);
}

// A string set to another, sharing its buffer: its operator =, inline
__forceinline void share(ByteText &to, const ByteText &from)
{
    to.release();
    to.buffer = from.buffer;
    to.buffer->references++;
}

// Whether it's the same as a text
static __forceinline int same(const ByteText &a, const char *text)
{
    if (strlen(text) != a.buffer->length)
        return 0;
    return strcmp(a.buffer->text, text) == 0;
}

// A design: a record while it's being put together (0x70 bytes)
struct VehicleDesign {
    // One of its four places for equipment (0x14 bytes)
    struct Place {
        unsigned place_flags;           // bits: 1 fitting isn't 0, 4 there's something in it,
                                        // 2 which has a place of its own, 8 taken too
        unsigned fitting;               // what fits, by the chassis' values
        int equipment;                  // the equipment's entry, or -1
        unsigned fitting_in_equipment;  // what fits in the equipment's own place
        int entry_in_equipment;         // the entry in that, or -1
    };

    __forceinline void init_name()
    {
        design_name.buffer = 0;
        design_name.init();
    }
    // Every place empty
    __forceinline void clear_places()
    {
        for (int i = 0; i < 4; i++) {
            places[i].place_flags = 0;
            places[i].equipment = -1;
            places[i].fitting = 0;
            places[i].entry_in_equipment = -1;
            places[i].fitting_in_equipment = 0;
        }
    }

    VehicleDesign *construct();         // the constructor: empty
    VehicleDesign *construct_from_record(const ProductionRecord *record);  // from a record
    VehicleDesign *assign(const VehicleDesign *other);          // operator =, out of line
    __forceinline void operator=(const VehicleDesign &other)
    {
        chassis = other.chassis;
        shield = other.shield;
        script_id = other.script_id;
        for (int i = 0; i < 4; i++)
            places[i] = other.places[i];
        share(design_name, other.design_name);
        field_6c = other.field_6c;
    }

    int chassis;                        // the entry it's built on, or -1
    int shield;                         // as ProductionRecord's
    GUID script_id;
    Place places[4];
    WideText design_name;
    int field_6c;                       // not known: 0 from a record; the constructor leaves it
};

// A record (0x50 bytes). One on the stack is made with
// construct and given back with destruct_called, called, or destruct().
class __declspec(novtable) ProductionRecord {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read from a stream
    virtual int write(Stream *stream);                  // written to one
    virtual ProductionRecord *deleting_destructor(unsigned flags);

    static const Vftable vftable;

    __forceinline void operator=(const ProductionRecord &other)
    {
        record_id = other.record_id;
        product = other.product;
        kind_flags = other.kind_flags;
        build_ticks = other.build_ticks;
        cost = other.cost;
        shield = other.shield;
        script_id = other.script_id;
        for (int i = 0; i < 4; i++)
            places[i] = other.places[i];
        share(record_name, other.record_name);
    }

    // The copy constructor, inline
    __forceinline void copy_construct(const ProductionRecord &other)
    {
        record_id = other.record_id;
        product = other.product;
        kind_flags = other.kind_flags;
        build_ticks = other.build_ticks;
        cost = other.cost;
        shield = other.shield;
        script_id = other.script_id;
        memcpy(places, other.places, sizeof places);
        record_name.buffer = other.record_name.buffer;
        record_name.buffer->references++;
        set_vftable(this, &vftable);
    }

    ProductionRecord *construct();      // the constructor: nothing in it
    ProductionRecord *construct_from_design(const VehicleDesign *design);  // from a design
    ProductionRecord *construct_from_unit(CActive *unit);   // from a unit there is
    void destruct_called();
    int makes_the_same(const ProductionRecord *other);  // whether they make the same
    int makes_design(const VehicleDesign *design);  // whether it makes the design's
    ProductionRecord *assign_called(const ProductionRecord *other);  // operator =, out of line

    // The destructor, inline. The game's stores the vtable before it reads
    // anything, as the compiler's own does.
    __forceinline void destruct()
    {
        *(const Vftable *volatile *)this = &vftable;
        record_name.release();
        record_name.buffer = 0;
        set_vftable(this, &ArrayRoot::vftable);
    }

    // What the constructors start with, inline
    __forceinline void init_name()
    {
        set_vftable(this, &ArrayRoot::vftable);
        record_name.buffer = 0;
        record_name.init();
    }

    int record_id;                      // its id, or -1
    int product;                        // what it makes: a parameter entry's id
    unsigned kind_flags;                // bits: 1 a vehicle, 2 a ship (a water base makes
                                        // it), 4 a flier, 0x10 armed, 0x20 unarmed (a base
                                        // makes it, the others a factory)
    int build_ticks;                    // the sums of its entries'
    int cost;                           // (PlayerResearch::add_up_costs)
    int shield;                         // its shield: which of its entry's group of them, or -1
    GUID script_id;                     // the script its units are given; GUID_NULL at first
    struct Place {
        int equipment;                  // the equipment in the place: its entry, or -1
        int entry_in_equipment;         // and what's in the equipment's own place
    } places[4];
    WideText record_name;               // its name
};

// A name put together of a record's entries' (name_of_record) or a design's
// (name_of_design), through the language table (not decompiled)
extern "C" WideText *__stdcall name_of_record(WideText *out, const ProductionRecord *record);
extern "C" WideText *__stdcall name_of_design(WideText *out, const VehicleDesign *design);

// Whether a record makes a design, its script and its name with it
static __forceinline int makes(ProductionRecord *record, const VehicleDesign &design)
{
    return record->makes_design(&design) && record->script_id == design.script_id
        && record->record_name.is(design.design_name.chars());
}

#endif
