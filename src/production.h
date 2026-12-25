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

// A design (0x70 bytes, no vtable: named after its constructor)
struct VehicleDesign {
    // One of its four places for equipment (0x14 bytes)
    struct Place {
        unsigned place_flags;           // bits: 1 fitting isn't 0, 4 there's something in it,
                                        // 2 which has a place of its own, 8 taken too
        unsigned fitting;               // what fits, by the entry's +0x6c for each place
        int equipment;                  // the equipment's entry, or -1
        unsigned fitting_in_equipment;  // what fits in the equipment's place, by its +0x40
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
    VehicleDesign *FUN_00503460(const VehicleDesign *other);    // operator =, out of line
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
    int shield;                         // the shield's (ProductionRecord's +0x18)
    GUID script_id;
    Place places[4];
    WideText design_name;                 // its name
    int field_6c;                       // 0 from a record; the constructor leaves it
};

// A record (0x50 bytes; vtable 0x732cc0). One on the stack is made with
// construct and given back with destruct_called, called, or destruct().
class __declspec(novtable) ProductionRecord {
public:
    virtual unsigned class_bits();
    virtual int FUN_004b9490(Stream *stream);           // read from a stream
    virtual int FUN_004b9550(Stream *stream);           // written to one
    virtual ProductionRecord *deleting_destructor(unsigned flags);  // the deleting destructor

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
    void destruct_called();             // the destructor
    int makes_the_same(const ProductionRecord *other);  // whether they make the same
    int FUN_004b9700(const VehicleDesign *design);  // whether it makes the design's
    ProductionRecord *FUN_004d1fd0(const ProductionRecord *other);  // operator =, out of line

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
                                        // (ResearchAi::FUN_00577000 reads the entry through it)
    unsigned kind_flags;                // bits: 0x20 made in a building of kind
                                        // 5, 2 in one of kind 7, neither in one
                                        // of kind 6 or 0x21 (PartAi::FUN_0057b690)
    int build_ticks;                    // the sums of its entries' +0x14 and +0x10
    int cost;                           // (PlayerResearch::add_up_costs): its shield's cost in +0x14 too
    int shield;                         // its shield: which of the entry's shields'
                                        // group (the unit's +0xb0), or -1
    GUID script_id;                     // the script it's given: ResearchAi::record_for_role's choose one of
                                        // two, by whether the computer plays (GUID_NULL at first;
                                        // makes_the_same compares it too)
    struct Place {
        int equipment;                  // the equipment in the place: its entry, or -1
        int entry_in_equipment;         // and what's in the equipment's own place
    } places[4];
    WideText record_name;               // its name
};

// A name put together of a record's entries' (name_of_record) or a design's
// (FUN_0052baf0), through the language table (not decompiled)
extern "C" WideText *__stdcall name_of_record(WideText *out, const ProductionRecord *record);
extern "C" WideText *__stdcall FUN_0052baf0(WideText *out, const VehicleDesign *design);

// Whether a record makes a design, its script and its name with it
static __forceinline int makes(ProductionRecord *record, const VehicleDesign &design)
{
    return record->FUN_004b9700(&design) && record->script_id == design.script_id
        && record->record_name.is(design.design_name.chars());
}

#endif
