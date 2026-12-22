// A building (Class_0072c744, src/building.h) read from a saved game and
// written to one: its fields in the order they stand, the four added since
// the first ones at the end.
#include <windows.h>
#include "building.h"
#include "arrays.h"
#include "part.h"
#include "params.h"
#include "serial.h"

// Its arrays, by the arrays' own functions
static __forceinline void read_array(Class_0073d078 *stream, Class_0072cd10 &array)
{
    Class_0072cd10 *saved = &array;
    if (!saved->FUN_00438790(stream))
        stream->field_8 = STATUS_MISUSE;
}
static __forceinline void write_array(Class_0073d078 *stream, Class_0072cd10 &array)
{
    Class_0072cd10 *saved = &array;
    if (!saved->FUN_00438870(stream))
        stream->field_8 = STATUS_MISUSE;
}
static __forceinline void read_array(Class_0073d078 *stream, Class_0072bcd4 &array)
{
    Class_0072bcd4 *saved = &array;
    if (!saved->FUN_004159c0(stream))
        stream->field_8 = STATUS_MISUSE;
}
static __forceinline void write_array(Class_0073d078 *stream, Class_0072bcd4 &array)
{
    Class_0072bcd4 *saved = &array;
    if (!saved->FUN_00474150(stream))
        stream->field_8 = STATUS_MISUSE;
}
static __forceinline void read_array(Class_0073d078 *stream, Class_0072b6a0 &array)
{
    Class_0072b6a0 *saved = &array;
    if (!saved->FUN_00409470(stream))
        stream->field_8 = STATUS_MISUSE;
}
static __forceinline void write_array(Class_0073d078 *stream, Class_0072b6a0 &array)
{
    Class_0072b6a0 *saved = &array;
    if (!saved->FUN_00409530(stream))
        stream->field_8 = STATUS_MISUSE;
}
static __forceinline void read_array(Class_0073d078 *stream, Class_0072cd00 &array)
{
    Class_0072cd00 *saved = &array;
    if (!saved->FUN_004381d0(stream))
        stream->field_8 = STATUS_MISUSE;
}
static __forceinline void write_array(Class_0073d078 *stream, Class_0072cd00 &array)
{
    Class_0072cd00 *saved = &array;
    if (!saved->FUN_00438420(stream))
        stream->field_8 = STATUS_MISUSE;
}
static __forceinline void read_array(Class_0073d078 *stream, Class_0072ccf0 &array)
{
    Class_0072ccf0 *saved = &array;
    if (!saved->FUN_00438510(stream))
        stream->field_8 = STATUS_MISUSE;
}
static __forceinline void write_array(Class_0073d078 *stream, Class_0072ccf0 &array)
{
    Class_0072ccf0 *saved = &array;
    if (!saved->FUN_00438710(stream))
        stream->field_8 = STATUS_MISUSE;
}

int Class_0072c744::FUN_0041bba0(Class_0073d078 *stream)
{
    if (!FUN_0040c7b0(stream))
        return 0;
    read_value(stream, field_f8);
    read_value(stream, field_fc);
    read_value(stream, field_100);
    read_position(stream, field_104);
    FUN_004180b0();
    read_object(stream, field_10c);
    read_value(stream, field_110);
    read_value(stream, field_114);
    read_value(stream, field_118);
    read_value(stream, field_11c);
    read_value(stream, field_120);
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
    read_value(stream, field_150);
    read_object(stream, field_154);
    read_array(stream, field_158);
    read_value(stream, field_16c);
    read_value(stream, field_170);
    read_value(stream, field_174);
    if (!((Type_00455890 *)&field_178)->FUN_00439310(stream))
        stream->field_8 = STATUS_MISUSE;
    if (!((Type_00455890 *)&field_17c)->FUN_00439310(stream))
        stream->field_8 = STATUS_MISUSE;
    read_value(stream, field_180);
    read_value(stream, field_184);
    read_value(stream, field_188);
    read_value(stream, field_18c);
    read_value(stream, field_190);
    read_value(stream, field_198);
    read_value(stream, field_19c);
    read_value(stream, field_1a0);
    read_array(stream, field_1a8);
    read_value(stream, field_1bc);
    read_value(stream, field_1c0);
    read_value(stream, field_1c4);
    read_value(stream, field_1c8);
    read_value(stream, field_1cc);
    read_object(stream, field_1d0);
    read_position(stream, field_1d8);
    read_value(stream, field_1e0);
    read_value(stream, field_1e4);
    read_value(stream, field_1e8);
    read_value(stream, field_1ec);
    read_value(stream, field_1f0);
    read_value(stream, field_1f4);
    read_value(stream, field_1f8);
    read_value(stream, field_1fc);
    read_position(stream, field_200);
    read_value(stream, field_208);
    read_value(stream, field_20c);
    read_value(stream, field_210);
    read_value(stream, field_214);
    read_value(stream, field_218);
    read_value(stream, field_220);
    FUN_00476ea0(stream, &field_224);
    read_object(stream, field_228);
    read_value(stream, field_22c);
    read_position(stream, field_230);
    read_object(stream, field_238);
    read_position(stream, field_23c);
    read_value(stream, field_244);
    read_value(stream, field_248);
    if (!((Type_006ffa90 *)&field_24c)->FUN_006ffa90(stream))
        stream->field_8 = STATUS_MISUSE;
    read_value(stream, field_25c);
    read_value(stream, field_260);
    read_value(stream, field_264);
    for (i = 0; i < 2; i++) {
        BYTE there;
        read_value(stream, there);
        if (there) {
            Class_0072cd50 *array = (Class_0072cd50 *)FUN_006f32e0(sizeof *array);
            field_268[i] = array ? array->FUN_004388f0() : 0;
            field_268[i]->FUN_004159c0(stream);
        }
        stream->FUN_006ef240((Class_0073d150 **)&field_270[i]);
        read_value(stream, field_278[i]);
    }
    read_value(stream, field_280);
    read_object(stream, field_288);
    read_value(stream, field_28c);
    read_value(stream, field_290);
    read_object(stream, field_294);
    read_value(stream, field_298);
    read_value(stream, field_29c);
    read_value(stream, field_2a0);
    BYTE there;
    read_value(stream, there);
    if (there) {
        Class_0072cd60 *array = (Class_0072cd60 *)FUN_006f32e0(sizeof *array);
        field_2a4 = array ? array->FUN_00438910() : 0;
        field_2a4->FUN_004159c0(stream);
    }
    read_value(stream, field_2a8);
    read_array(stream, field_2ac);
    read_array(stream, field_2c0);
    read_array(stream, field_2d4);
    read_value(stream, field_2e8);
    read_value(stream, field_2ec[0]);
    read_value(stream, field_2ec[1]);
    read_value(stream, field_2ec[2]);
    read_value(stream, field_2ef);
    read_value(stream, field_2f0);
    read_value(stream, field_1d4);
    read_value(stream, field_21c);
    read_value(stream, field_284);
    if (FUN_00464ae0(10, 2))
        read_value(stream, field_1a4);
    else
        field_1a4 = 0;
    return 1;
}

int Class_0072c744::FUN_0041c560(Class_0073d078 *stream)
{
    if (!FUN_0040cba0(stream))
        return 0;
    write_value(stream, field_f8);
    write_value(stream, field_fc);
    write_value(stream, field_100);
    write_position(stream, field_104);
    stream->FUN_006ef0b0(field_10c);
    write_value(stream, field_110);
    write_value(stream, field_114);
    write_value(stream, field_118);
    write_value(stream, field_11c);
    write_value(stream, field_120);
    write_value(stream, field_122);
    int i;
    for (i = 0; i < 2; i++)
        stream->FUN_006ef0b0(field_124[i]);
    write_value(stream, field_12c);
    write_value(stream, field_130);
    write_value(stream, field_132);
    stream->FUN_006ef0b0(field_134);
    write_value(stream, field_138);
    write_array(stream, field_13c);
    write_value(stream, field_150);
    stream->FUN_006ef0b0(field_154);
    write_array(stream, field_158);
    write_value(stream, field_16c);
    write_value(stream, field_170);
    write_value(stream, field_174);
    if (!((Type_00455890 *)&field_178)->FUN_004970b0(stream))
        stream->field_8 = STATUS_MISUSE;
    if (!((Type_00455890 *)&field_17c)->FUN_004970b0(stream))
        stream->field_8 = STATUS_MISUSE;
    write_value(stream, field_180);
    write_value(stream, field_184);
    write_value(stream, field_188);
    write_value(stream, field_18c);
    write_value(stream, field_190);
    write_value(stream, field_198);
    write_value(stream, field_19c);
    write_value(stream, field_1a0);
    write_array(stream, field_1a8);
    write_value(stream, field_1bc);
    write_value(stream, field_1c0);
    write_value(stream, field_1c4);
    write_value(stream, field_1c8);
    write_value(stream, field_1cc);
    stream->FUN_006ef0b0(field_1d0);
    write_position(stream, field_1d8);
    write_value(stream, field_1e0);
    write_value(stream, field_1e4);
    write_value(stream, field_1e8);
    write_value(stream, field_1ec);
    write_value(stream, field_1f0);
    write_value(stream, field_1f4);
    write_value(stream, field_1f8);
    write_value(stream, field_1fc);
    write_position(stream, field_200);
    write_value(stream, field_208);
    write_value(stream, field_20c);
    write_value(stream, field_210);
    write_value(stream, field_214);
    write_value(stream, field_218);
    write_value(stream, field_220);
    FUN_00476f40(stream, field_224);
    stream->FUN_006ef0b0(field_228);
    write_value(stream, field_22c);
    write_position(stream, field_230);
    stream->FUN_006ef0b0(field_238);
    write_position(stream, field_23c);
    write_value(stream, field_244);
    write_value(stream, field_248);
    if (!((Type_006ffa90 *)&field_24c)->FUN_006ffaf0(stream))
        stream->field_8 = STATUS_MISUSE;
    write_value(stream, field_25c);
    write_value(stream, field_260);
    write_value(stream, field_264);
    for (i = 0; i < 2; i++) {
        write_value(stream, (BYTE)(field_268[i] != 0));
        if (field_268[i])
            field_268[i]->FUN_00474150(stream);
        stream->FUN_006ef0b0(field_270[i]);
        write_value(stream, field_278[i]);
    }
    write_value(stream, field_280);
    stream->FUN_006ef0b0((Class_0073d150 *)field_288);
    write_value(stream, field_28c);
    write_value(stream, field_290);
    stream->FUN_006ef0b0(field_294);
    write_value(stream, field_298);
    write_value(stream, field_29c);
    write_value(stream, field_2a0);
    write_value(stream, (BYTE)(field_2a4 != 0));
    if (field_2a4)
        field_2a4->FUN_00474150(stream);
    write_value(stream, field_2a8);
    write_array(stream, field_2ac);
    write_array(stream, field_2c0);
    write_array(stream, field_2d4);
    write_value(stream, field_2e8);
    write_value(stream, field_2ec[0]);
    write_value(stream, field_2ec[1]);
    write_value(stream, field_2ec[2]);
    write_value(stream, field_2ef);
    write_value(stream, field_2f0);
    write_value(stream, field_1d4);
    write_value(stream, field_21c);
    write_value(stream, field_284);
    write_value(stream, field_1a4);
    return 1;
}
