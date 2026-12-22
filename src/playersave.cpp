// A player (Class_00730a1c) and its part in a level (Class_00733b90, both
// src/player.h) written to a saved game and read from one, field by field.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "widgets.h"
#include "unit.h"
#include "building.h"
#include "game.h"
#include "params.h"
#include "lists.h"
#include "arrays.h"
#include "serial.h"
#include "progress.h"

// The null voice a slot is set to: 0, in .rdata
static Type_00675a30 *const DAT_00733b8c = 0;

// Whether the saved game being read is of the version or a later one
extern "C" int __stdcall FUN_00464ae0(int major, int minor);

// A string of UTF-16 read, its length first
extern "C" Class_0073d078 *__stdcall LS_00716a40(Class_0073d078 *stream, LSType_00715ff0 *string);

// The window shown while a level or a game loads moved on by a step (its
// number: how far is a table's)
extern "C" void __stdcall FUN_0046a0d0(int step);

// Every element destroyed: the array's RemoveAll, inline
static __forceinline void remove_all(Class_00730a68 *array)
{
    if (array->field_8 > 0) {
        Type_0046b560 *gone = array->field_4;
        for (int count = array->field_8; count; count--, gone++)
            gone->FUN_0046b4e0(0);
        array->field_8 = 0;
    }
}

// A part of it that couldn't be read or written marks the stream
static __forceinline void check(Class_0073d078 *stream, int done)
{
    if (!done)
        stream->field_8 = STATUS_MISUSE;
}

template <class A>
static __forceinline Type_00455890 *slot_of(A *&list)
{
    return (Type_00455890 *)&list;
}

template <class T>
static __forceinline Class_0073d150 **object(T *&slot)
{
    return (Class_0073d150 **)&slot;
}

// Whether there's a list, then its array
template <class A>
static __forceinline void write_list(Class_0073d078 *stream, A *&list)
{
    write_value(stream, (BYTE)(list != 0));
    if (list)
        list->FUN_00474150(stream);
}

template <class A>
static __forceinline void read_list(Class_0073d078 *stream, A *&list)
{
    BYTE present;
    read_value(stream, present);
    if (present) {
        list = new_array(list);
        list->FUN_004159c0(stream);
    }
}

int Class_00733b90::FUN_004c7ce0(Class_0073d078 *stream)
{
    if (!((Class_0073d138 *)this)->Class_0073d138::FUN_006ffbb0(stream))
        return 0;
    stream->FUN_006ef0b0((Class_0073d150 *)field_8);
    stream->FUN_006ef0b0((Class_0073d150 *)field_c);
    write_value(stream, field_10);
    stream->FUN_006ef0b0((Class_0073d150 *)field_14);
    write_value(stream, field_18);
    write_value(stream, field_1c);
    write_value(stream, field_20);
    write_value(stream, field_22);
    write_value(stream, field_24);
    check(stream, slot_of(field_28)->FUN_004970b0(stream));
    check(stream, slot_of(field_2c)->FUN_004970b0(stream));
    check(stream, slot_of(field_30)->FUN_004970b0(stream));
    check(stream, slot_of(field_34)->FUN_004970b0(stream));
    check(stream, slot_of(field_38)->FUN_004970b0(stream));
    write_value(stream, field_3c);
    check(stream, slot_of(field_40)->FUN_004970b0(stream));
    // The sorted words: whether there's a first, and after each whether there's another
    write_value(stream, field_44);
    for (Type_004ce070 *numbers = field_44; numbers; numbers = numbers->field_1c) {
        FUN_00476f40(stream, numbers->field_0);
        check(stream, (&numbers->field_4)->FUN_00409530(stream));
        write_value(stream, numbers->field_1c);
    }
    write_value(stream, field_48);
    write_value(stream, field_4c);
    check(stream, (&field_50)->FUN_0054fa00(stream));
    write_value(stream, field_dc);
    check(stream, (&field_e0)->FUN_004d1c80(stream));
    check(stream, (&field_f4)->FUN_00404720(stream));
    write_value(stream, field_108);
    check(stream, (&field_10c)->FUN_004d2070(stream));
    stream->FUN_006ef0b0(field_120);
    write_value(stream, field_124);
    write_value(stream, field_128);
    stream->FUN_006ef0b0((Class_0073d150 *)field_12c);
    write_value(stream, field_130);
    FUN_00526460(stream, &field_134);
    write_value(stream, field_284);
    write_list(stream, field_280);
    return 1;
}

// Sorted words made empty, for a parameter group's entry read next
static __forceinline Type_004ce070 *new_numbers()
{
    Type_004ce070 *numbers = (Type_004ce070 *)FUN_006f32e0(sizeof(Type_004ce070));
    if (numbers) {
        numbers->field_4.FUN_004381b0();
        numbers->field_0 = 0xffffffff;
        return numbers;
    }
    return 0;
}

static __forceinline void read_numbers(Class_0073d078 *stream, Type_004ce070 *numbers)
{
    FUN_00476ea0(stream, (int *)&numbers->field_0);
    check(stream, (&numbers->field_4)->FUN_00409470(stream));
    // whether there's another: the next, once it's read
    Type_004ce070 *next;
    read_value(stream, next);
    numbers->field_1c = next;
}

static __forceinline void set_voice(Type_00675a30 *&slot, Type_00675a30 *voice)
{
    if (slot)
        slot->FUN_00675910();
    slot = voice;
}

// MFC's RemoveAll: every element let go of, and their room given back
static __forceinline void remove_all(Class_0072bcd4 *list)
{
    if (list->field_4) {
        destruct_elements(list->field_4, list->field_8);
        FUN_0071e2bc(list->field_4);
        list->field_4 = 0;
    }
    list->field_8 = list->field_c = 0;
}

int Class_00733b90::FUN_004c77c0(Class_0073d078 *stream)
{
    if (!((Class_0073d138 *)this)->Class_0073d138::FUN_006ffb90(stream))
        return 0;
    stream->FUN_006ef240(object(field_8));
    stream->FUN_006ef240(object(field_c));
    read_value(stream, field_10);
    stream->FUN_006ef240(object(field_14));
    read_value(stream, field_18);
    read_value(stream, field_1c);
    read_value(stream, field_20);
    read_value(stream, field_22);
    read_value(stream, field_24);
    check(stream, slot_of(field_28)->FUN_00439310(stream));
    check(stream, slot_of(field_2c)->FUN_00439310(stream));
    check(stream, slot_of(field_30)->FUN_00439310(stream));
    check(stream, slot_of(field_34)->FUN_00439310(stream));
    check(stream, ((Type_004d29f0 *)&field_38)->FUN_004d29f0(stream));
    read_value(stream, field_3c);
    check(stream, ((Type_004d2a60 *)&field_40)->FUN_004d2a60(stream));
    Type_004ce070 *first;
    read_value(stream, first);
    field_44 = first;
    if (field_44) {
        Type_004ce070 *numbers = new_numbers();
        field_44 = numbers;
        read_numbers(stream, numbers);
        Type_004ce070 *last = field_44;
        while (last->field_1c) {
            numbers = new_numbers();
            read_numbers(stream, numbers);
            last->field_1c = numbers;
            last = numbers;
        }
    }
    read_value(stream, field_48);
    read_value(stream, field_4c);
    check(stream, (&field_50)->FUN_0054f930(stream));
    if (field_8->field_54) {
        int entry = -1;
        switch (field_8->field_2c) {
        case 1:
            entry = DAT_00767ac0.FUN_004ba710(0xb);
            break;
        case 2:
            entry = DAT_00767ac0.FUN_004ba710(0xa);
            break;
        case 3:
            entry = DAT_00767ac0.FUN_004ba710(0xc);
            break;
        }
        if (entry != -1)
            set_voice(field_d8, FUN_00675a30(entry));
        else
            set_voice(field_d8, DAT_00733b8c);
    } else
        set_voice(field_d8, DAT_00733b8c);
    read_value(stream, field_dc);
    check(stream, (&field_e0)->FUN_004d1bb0(stream));
    check(stream, (&field_f4)->FUN_004045d0(stream));
    read_value(stream, field_108);
    check(stream, (&field_10c)->FUN_004d1d20(stream));
    clear(field_120, 0);
    stream->FUN_006ef240(object(field_120));
    read_value(stream, field_124);
    read_value(stream, field_128);
    if (field_12c)
        field_12c->give_up();
    field_12c = 0;
    stream->FUN_006ef240(object(field_12c));
    read_value(stream, field_130);
    FUN_005267a0(stream, &field_134);
    if (FUN_00464ae0(0, 6))
        read_value(stream, field_284);
    else
        field_284 = 0;
    if (FUN_00464ae0(0, 9))
        read_list(stream, field_280);
    else if (field_280) {
        remove_all(field_280);
        if (field_280)
            delete_array(field_280);
        field_280 = 0;
    }
    return 1;
}

static __forceinline void read_bytes(Class_0073d078 *stream, void *data, unsigned size)
{
    stream->FUN_006f4590(data, size);
}

// Some words, one after another
template <class T>
static __forceinline void write_all(Class_0073d078 *stream, const T *values, int count)
{
    for (int i = 0; i < count; i++)
        write_value(stream, values[i]);
}

template <class T>
static __forceinline void read_all(Class_0073d078 *stream, T *values, int count)
{
    for (int i = 0; i < count; i++)
        read_value(stream, values[i]);
}

// A text, its length first
static __forceinline void write_length_text(Class_0073d078 *stream, const WCHAR *text)
{
    if (text) {
        int length = lstrlenW(text);
        write_value(stream, length);
        if (length)
            write_bytes(stream, text, length * sizeof(WCHAR));
    } else
        write_value(stream, 0);
}

int Class_00730a1c::FUN_0046c6e0(Class_0073d078 *stream)
{
    int i;
    if (!((Class_0073d138 *)this)->Class_0073d138::FUN_006ffbb0(stream))
        return 0;
    write_length_text(stream, field_18.field_0->field_c);
    write_bytes(stream, &field_1c, sizeof field_1c);
    write_value(stream, field_2c);
    write_value(stream, field_30);
    write_value(stream, field_34);
    write_value(stream, field_38);
    write_value(stream, field_3c);
    write_value(stream, field_3e);
    write_value(stream, field_40);
    write_value(stream, field_42);
    write_value(stream, field_44);
    write_value(stream, field_46);
    write_value(stream, field_48);
    write_value(stream, field_4c);
    write_value(stream, field_50);
    write_value(stream, field_54);
    for (i = 0; i < 4; i++)
        stream->FUN_006ef0b0((Class_0073d150 *)field_8[i]);
    check(stream, field_58->FUN_005287c0(stream));
    stream->FUN_006ef0b0((Class_0073d150 *)field_5c);
    write_value(stream, field_60);
    write_value(stream, field_64);
    write_value(stream, field_68);
    write_value(stream, field_6c);
    write_value(stream, field_70);
    write_value(stream, field_72);
    check(stream, (&field_74)->FUN_00409530(stream));
    FUN_0046cda0(stream);
    write_value(stream, field_88);
    write_value(stream, field_8c);
    write_value(stream, field_90);
    write_value(stream, field_94);
    stream->FUN_006ef0b0(field_98);
    check(stream, slot_of(field_9c)->FUN_004970b0(stream));
    check(stream, slot_of(field_a0)->FUN_004970b0(stream));
    write_value(stream, field_a4);
    write_all(stream, field_a8, 4);
    write_value(stream, field_b8);
    write_list(stream, field_bc);
    write_value(stream, field_c0);
    check(stream, (&field_c4)->FUN_00473ae0(stream));
    check(stream, (&field_d8)->FUN_00473d40(stream));
    check(stream, (&field_ec)->FUN_00473d40(stream));
    write_value(stream, field_114);
    write_all(stream, field_118, 4);
    write_value(stream, field_128);
    check(stream, (&field_12c)->FUN_00473f60(stream));
    write_value(stream, field_140);
    write_list(stream, field_144);
    write_value(stream, field_148);
    write_all(stream, field_14c, 4);
    write_value(stream, field_15c);
    write_value(stream, field_160);
    write_value(stream, field_164);
    write_value(stream, field_168);
    write_value(stream, field_16c);
    stream->FUN_006ef0b0((Class_0073d150 *)field_170);
    write_list(stream, field_174);
    for (i = 0; i < 3; i++)
        check(stream, field_178[i].FUN_006ff930(stream));
    write_all(stream, field_18c, 3);
    write_value(stream, field_198);
    write_all(stream, field_19c, 20);
    for (i = 0; i < 20; i++)
        stream->FUN_006ef0b0(field_1ec[i]);
    write_value(stream, field_28c);
    write_value(stream, field_290);
    write_value(stream, field_294);
    write_value(stream, field_298);
    check(stream, ((Class_0072b6a0 *)&field_29c)->FUN_00409530(stream));
    write_all(stream, field_2b0, 16);
    check(stream, (&field_100)->FUN_00473d40(stream));
    return 1;
}

// The buildings waiting (the player's +0xb8), which its own function reads:
// whether there are any, then their array
int Type_00474c60::FUN_00474c60(Class_0073d078 *stream)
{
    BYTE present;
    read_value(stream, present);
    if (present) {
        field_0 = new_array(field_0);
        field_0->FUN_004159c0(stream);
    }
    return 1;
}

// read_list, where the array's constructor is called
static __forceinline void read_labs(Class_0073d078 *stream, Class_0072bcd4 *&list)
{
    BYTE present;
    read_value(stream, present);
    if (present) {
        Class_0072bcd4 *made = (Class_0072bcd4 *)FUN_006f32e0(sizeof(Class_0072bcd4));
        list = made ? made->FUN_0046c640() : 0;
        list->FUN_004159c0(stream);
    }
}

int Class_00730a1c::FUN_0046bfa0(Class_0073d078 *stream)
{
    int i;
    if (!((Class_0073d138 *)this)->Class_0073d138::FUN_006ffb90(stream))
        return 0;
    LS_00716a40(stream, &field_18);
    read_bytes(stream, &field_1c, sizeof field_1c);
    read_value(stream, field_2c);
    read_value(stream, field_30);
    read_value(stream, field_34);
    read_value(stream, field_38);
    read_value(stream, field_3c);
    read_value(stream, field_3e);
    read_value(stream, field_40);
    read_value(stream, field_42);
    read_value(stream, field_44);
    read_value(stream, field_46);
    read_value(stream, field_48);
    read_value(stream, field_4c);
    read_value(stream, field_50);
    read_value(stream, field_54);
    for (i = 0; i < 4; i++)
        stream->FUN_006ef240(object(field_8[i]));
    check(stream, field_58->FUN_005285e0(stream));
    if (field_5c)
        field_5c->FUN_0046c620();
    field_5c = 0;
    stream->FUN_006ef240(object(field_5c));
    read_value(stream, field_60);
    read_value(stream, field_64);
    read_value(stream, field_68);
    read_value(stream, field_6c);
    read_value(stream, field_70);
    read_value(stream, field_72);
    check(stream, (&field_74)->FUN_00409470(stream));
    FUN_0046c660(stream);
    read_value(stream, field_88);
    read_value(stream, field_8c);
    read_value(stream, field_90);
    read_value(stream, field_94);
    clear(field_98, 0);
    stream->FUN_006ef240(object(field_98));
    check(stream, slot_of(field_9c)->FUN_00439310(stream));
    check(stream, slot_of(field_a0)->FUN_00439310(stream));
    read_value(stream, field_a4);
    read_all(stream, field_a8, 4);
    read_value(stream, field_b8);
    check(stream, ((Type_00474c60 *)&field_bc)->FUN_00474c60(stream));
    read_value(stream, field_c0);
    check(stream, (&field_c4)->FUN_004739d0(stream));
    check(stream, (&field_d8)->FUN_00473bc0(stream));
    check(stream, (&field_ec)->FUN_00473bc0(stream));
    read_value(stream, field_114);
    read_all(stream, field_118, 4);
    read_value(stream, field_128);
    check(stream, (&field_12c)->FUN_00473dc0(stream));
    read_value(stream, field_140);
    read_labs(stream, field_144);
    read_value(stream, field_148);
    read_all(stream, field_14c, 4);
    read_value(stream, field_15c);
    read_value(stream, field_160);
    read_value(stream, field_164);
    read_value(stream, field_168);
    read_value(stream, field_16c);
    clear(field_170, 0);
    stream->FUN_006ef240(object(field_170));
    read_list(stream, field_174);
    for (i = 0; i < 3; i++)
        check(stream, field_178[i].FUN_006ff8e0(stream));
    read_all(stream, field_18c, 3);
    read_value(stream, field_198);
    read_all(stream, field_19c, 20);
    for (i = 0; i < 20; i++) {
        clear(field_1ec[i], 0);
        stream->FUN_006ef240(object(field_1ec[i]));
    }
    read_value(stream, field_28c);
    read_value(stream, field_290);
    read_value(stream, field_294);
    read_value(stream, field_298);
    check(stream, ((Class_0072b6a0 *)&field_29c)->FUN_00409470(stream));
    read_all(stream, field_2b0, 16);
    // None in the older saves
    if (FUN_00464ae0(10, 1))
        check(stream, (&field_100)->FUN_00473bc0(stream));
    else
        remove_all(&field_100);
    FUN_0046a0d0(5);
    return 1;
}

// --- the bar while a level or a saved game loads -----------------------------

extern "C" int __stdcall FUN_005d7010(int a);   // the screen drawn

extern "C" void __stdcall FUN_0046a0d0(int step)
{
    Class_0073b1bc *window = DAT_00767a28;
    if (!window)
        return;
    float before = DAT_007679f0;
    DAT_007679f0 += DAT_007679f4[step];
    int percent = (int)DAT_007679f0;
    if (percent == (int)before)
        return;
    if (percent > 100)
        percent = 100;
    ((Class_0073b5e8 *)window->FUN_0062a140(0x56c))->FUN_00630d40(percent);
    FUN_005d7010(0);
}
