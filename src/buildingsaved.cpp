// A building (Building, src/building.h) read from a saved game and
// written to one: its fields in the order they stand, the four added since
// the first ones at the end.
#include <windows.h>
#include "building.h"
#include "arrays.h"
#include "part.h"
#include "params.h"
#include "serial.h"

// Its arrays, by the arrays' own functions
static __forceinline void read_array(Stream *stream, PositionArray &array)
{
    PositionArray *saved = &array;
    if (!saved->FUN_00438790(stream))
        stream->status = STATUS_MISUSE;
}
static __forceinline void write_array(Stream *stream, PositionArray &array)
{
    PositionArray *saved = &array;
    if (!saved->FUN_00438870(stream))
        stream->status = STATUS_MISUSE;
}
static __forceinline void read_array(Stream *stream, ObjectArray &array)
{
    ObjectArray *saved = &array;
    if (!saved->FUN_004159c0(stream))
        stream->status = STATUS_MISUSE;
}
static __forceinline void write_array(Stream *stream, ObjectArray &array)
{
    ObjectArray *saved = &array;
    if (!saved->FUN_00474150(stream))
        stream->status = STATUS_MISUSE;
}
static __forceinline void read_array(Stream *stream, NumberArray &array)
{
    NumberArray *saved = &array;
    if (!saved->FUN_00409470(stream))
        stream->status = STATUS_MISUSE;
}
static __forceinline void write_array(Stream *stream, NumberArray &array)
{
    NumberArray *saved = &array;
    if (!saved->FUN_00409530(stream))
        stream->status = STATUS_MISUSE;
}
static __forceinline void read_array(Stream *stream, Class_0072cd00 &array)
{
    Class_0072cd00 *saved = &array;
    if (!saved->FUN_004381d0(stream))
        stream->status = STATUS_MISUSE;
}
static __forceinline void write_array(Stream *stream, Class_0072cd00 &array)
{
    Class_0072cd00 *saved = &array;
    if (!saved->FUN_00438420(stream))
        stream->status = STATUS_MISUSE;
}
static __forceinline void read_array(Stream *stream, Class_0072ccf0 &array)
{
    Class_0072ccf0 *saved = &array;
    if (!saved->FUN_00438510(stream))
        stream->status = STATUS_MISUSE;
}
static __forceinline void write_array(Stream *stream, Class_0072ccf0 &array)
{
    Class_0072ccf0 *saved = &array;
    if (!saved->FUN_00438710(stream))
        stream->status = STATUS_MISUSE;
}

int Building::FUN_0041bba0(Stream *stream)
{
    if (!FUN_0040c7b0(stream))
        return 0;
    read_value(stream, number);
    read_value(stream, building_kind);
    read_value(stream, field_100);
    read_position(stream, field_104);
    FUN_004180b0();
    read_object(stream, supplier);
    read_value(stream, is_to_be_on);
    read_value(stream, is_on);
    read_value(stream, field_118);
    read_value(stream, field_11c);
    read_value(stream, building_flags);
    read_value(stream, field_122);
    int i;
    for (i = 0; i < 2; i++)
        read_object(stream, field_124[i]);
    read_value(stream, field_12c);
    read_value(stream, field_130);
    read_value(stream, field_132);
    read_object(stream, field_134);
    read_value(stream, field_138);
    read_array(stream, field_13c);
    read_value(stream, state);
    read_object(stream, carrier);
    read_array(stream, carried);
    read_value(stream, supply_given);
    read_value(stream, field_170);
    read_value(stream, is_source);
    if (!((ListSlot *)&supplied)->FUN_00439310(stream))
        stream->status = STATUS_MISUSE;
    if (!((ListSlot *)&field_17c)->FUN_00439310(stream))
        stream->status = STATUS_MISUSE;
    read_value(stream, field_180);
    read_value(stream, field_184);
    read_value(stream, field_188);
    read_value(stream, field_18c);
    read_value(stream, field_190);
    read_value(stream, field_198);
    read_value(stream, field_19c);
    read_value(stream, state_ticks);
    read_array(stream, production_queue);
    read_value(stream, field_1bc);
    read_value(stream, field_1c0);
    read_value(stream, field_1c4);
    read_value(stream, field_1c8);
    read_value(stream, field_1cc);
    read_object(stream, leaving_vehicle);
    read_position(stream, field_1d8);
    read_value(stream, field_1e0);
    read_value(stream, field_1e4);
    read_value(stream, field_1e8);
    read_value(stream, field_1ec);
    read_value(stream, field_1f0);
    read_value(stream, field_1f4);
    read_value(stream, field_1f8);
    read_value(stream, field_1fc);
    read_position(stream, mined_tile);
    read_value(stream, field_208);
    read_value(stream, field_20c);
    read_value(stream, field_210);
    read_value(stream, field_214);
    read_value(stream, money_to_go);
    read_value(stream, field_220);
    read_entry_id(stream, &field_224);
    read_object(stream, field_228);
    read_value(stream, field_22c);
    read_position(stream, field_230);
    read_object(stream, field_238);
    read_position(stream, field_23c);
    read_value(stream, field_244);
    read_value(stream, field_248);
    if (!((SavedRect *)&field_24c)->read(stream))
        stream->status = STATUS_MISUSE;
    read_value(stream, field_25c);
    read_value(stream, field_260);
    read_value(stream, field_264);
    for (i = 0; i < 2; i++) {
        BYTE there;
        read_value(stream, there);
        if (there) {
            Class_0072cd50 *array = (Class_0072cd50 *)allocate_cleared(sizeof *array);
            field_268[i] = array ? array->construct() : 0;
            field_268[i]->FUN_004159c0(stream);
        }
        stream->read_object((CountedObject **)&field_270[i]);
        read_value(stream, field_278[i]);
    }
    read_value(stream, field_280);
    read_object(stream, money_transport);
    read_value(stream, field_28c);
    read_value(stream, field_290);
    read_object(stream, field_294);
    read_value(stream, field_298);
    read_value(stream, field_29c);
    read_value(stream, field_2a0);
    BYTE there;
    read_value(stream, there);
    if (there) {
        Class_0072cd60 *array = (Class_0072cd60 *)allocate_cleared(sizeof *array);
        field_2a4 = array ? array->construct() : 0;
        field_2a4->FUN_004159c0(stream);
    }
    read_value(stream, field_2a8);
    read_array(stream, waiting_orders);
    read_array(stream, field_2c0);
    read_array(stream, field_2d4);
    read_value(stream, field_2e8);
    read_value(stream, field_2ec[0]);
    read_value(stream, field_2ec[1]);
    read_value(stream, field_2ec[2]);
    read_value(stream, field_2ef);
    read_value(stream, ai_number);
    read_value(stream, field_1d4);
    read_value(stream, money);
    read_value(stream, field_284);
    if (save_is_at_least(10, 2))
        read_value(stream, field_1a4);
    else
        field_1a4 = 0;
    return 1;
}

int Building::FUN_0041c560(Stream *stream)
{
    if (!FUN_0040cba0(stream))
        return 0;
    write_value(stream, number);
    write_value(stream, building_kind);
    write_value(stream, field_100);
    write_position(stream, field_104);
    stream->write_object(supplier);
    write_value(stream, is_to_be_on);
    write_value(stream, is_on);
    write_value(stream, field_118);
    write_value(stream, field_11c);
    write_value(stream, building_flags);
    write_value(stream, field_122);
    int i;
    for (i = 0; i < 2; i++)
        stream->write_object(field_124[i]);
    write_value(stream, field_12c);
    write_value(stream, field_130);
    write_value(stream, field_132);
    stream->write_object(field_134);
    write_value(stream, field_138);
    write_array(stream, field_13c);
    write_value(stream, state);
    stream->write_object(carrier);
    write_array(stream, carried);
    write_value(stream, supply_given);
    write_value(stream, field_170);
    write_value(stream, is_source);
    if (!((ListSlot *)&supplied)->FUN_004970b0(stream))
        stream->status = STATUS_MISUSE;
    if (!((ListSlot *)&field_17c)->FUN_004970b0(stream))
        stream->status = STATUS_MISUSE;
    write_value(stream, field_180);
    write_value(stream, field_184);
    write_value(stream, field_188);
    write_value(stream, field_18c);
    write_value(stream, field_190);
    write_value(stream, field_198);
    write_value(stream, field_19c);
    write_value(stream, state_ticks);
    write_array(stream, production_queue);
    write_value(stream, field_1bc);
    write_value(stream, field_1c0);
    write_value(stream, field_1c4);
    write_value(stream, field_1c8);
    write_value(stream, field_1cc);
    stream->write_object(leaving_vehicle);
    write_position(stream, field_1d8);
    write_value(stream, field_1e0);
    write_value(stream, field_1e4);
    write_value(stream, field_1e8);
    write_value(stream, field_1ec);
    write_value(stream, field_1f0);
    write_value(stream, field_1f4);
    write_value(stream, field_1f8);
    write_value(stream, field_1fc);
    write_position(stream, mined_tile);
    write_value(stream, field_208);
    write_value(stream, field_20c);
    write_value(stream, field_210);
    write_value(stream, field_214);
    write_value(stream, money_to_go);
    write_value(stream, field_220);
    write_entry_id(stream, field_224);
    stream->write_object(field_228);
    write_value(stream, field_22c);
    write_position(stream, field_230);
    stream->write_object(field_238);
    write_position(stream, field_23c);
    write_value(stream, field_244);
    write_value(stream, field_248);
    if (!((SavedRect *)&field_24c)->write(stream))
        stream->status = STATUS_MISUSE;
    write_value(stream, field_25c);
    write_value(stream, field_260);
    write_value(stream, field_264);
    for (i = 0; i < 2; i++) {
        write_value(stream, (BYTE)(field_268[i] != 0));
        if (field_268[i])
            field_268[i]->FUN_00474150(stream);
        stream->write_object(field_270[i]);
        write_value(stream, field_278[i]);
    }
    write_value(stream, field_280);
    stream->write_object((CountedObject *)money_transport);
    write_value(stream, field_28c);
    write_value(stream, field_290);
    stream->write_object(field_294);
    write_value(stream, field_298);
    write_value(stream, field_29c);
    write_value(stream, field_2a0);
    write_value(stream, (BYTE)(field_2a4 != 0));
    if (field_2a4)
        field_2a4->FUN_00474150(stream);
    write_value(stream, field_2a8);
    write_array(stream, waiting_orders);
    write_array(stream, field_2c0);
    write_array(stream, field_2d4);
    write_value(stream, field_2e8);
    write_value(stream, field_2ec[0]);
    write_value(stream, field_2ec[1]);
    write_value(stream, field_2ec[2]);
    write_value(stream, field_2ef);
    write_value(stream, ai_number);
    write_value(stream, field_1d4);
    write_value(stream, money);
    write_value(stream, field_284);
    write_value(stream, field_1a4);
    return 1;
}
