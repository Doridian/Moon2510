// A player (Player) and its part in a level (PlayerPart, both
// src/player.h) written to a saved game and read from one, field by field.
#include <windows.h>
#include <string.h>
#include "address.h"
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
#include "race.h"

// The null voice a slot is set to: 0, in .rdata
static MessageSoundArray *const DAT_00733b8c = 0;

// Whether the saved game being read is of the version or a later one
extern "C" int __stdcall save_is_at_least(int major, int minor);

// A string of UTF-16 read, its length first
extern "C" Stream *__stdcall read_wide_string(Stream *stream, WideText *string);

// The window shown while a level or a game loads moved on by a step (its
// number: how far is a table's)
extern "C" void __stdcall FUN_0046a0d0(int step);

// Every element destroyed: the array's RemoveAll, inline
static __forceinline void remove_all(Class_00730a68 *array)
{
    if (array->count > 0) {
        OrderedVehicle *gone = array->elements;
        for (int count = array->count; count; count--, gone++)
            gone->deleting_destructor(0);
        array->count = 0;
    }
}

// A part of it that couldn't be read or written marks the stream
static __forceinline void check(Stream *stream, int done)
{
    if (!done)
        stream->status = STATUS_MISUSE;
}

template <class A>
static __forceinline ListSlot *slot_of(A *&list)
{
    return (ListSlot *)&list;
}

template <class T>
static __forceinline CountedObject **object(T *&slot)
{
    return (CountedObject **)&slot;
}

// Whether there's a list, then its array
template <class A>
static __forceinline void write_list(Stream *stream, A *&list)
{
    write_value(stream, (BYTE)(list != 0));
    if (list)
        list->FUN_00474150(stream);
}

template <class A>
static __forceinline void read_list(Stream *stream, A *&list)
{
    BYTE present;
    read_value(stream, present);
    if (present) {
        list = new_array(list);
        list->FUN_004159c0(stream);
    }
}

int PlayerPart::FUN_004c7ce0(Stream *stream)
{
    if (!((SavedObject *)this)->SavedObject::FUN_006ffbb0(stream))
        return 0;
    stream->write_object((CountedObject *)player);
    stream->write_object((CountedObject *)level);
    write_value(stream, level_index);
    stream->write_object((CountedObject *)game_interface);
    write_value(stream, field_18);
    write_value(stream, player_number);
    write_value(stream, friends);
    write_value(stream, field_22);
    write_value(stream, is_base);
    check(stream, slot_of(field_28)->FUN_004970b0(stream));
    check(stream, slot_of(buildings)->FUN_004970b0(stream));
    check(stream, slot_of(field_30)->FUN_004970b0(stream));
    check(stream, slot_of(field_34)->FUN_004970b0(stream));
    check(stream, slot_of(unit_lists)->FUN_004970b0(stream));
    write_value(stream, field_3c);
    check(stream, slot_of(vehicles)->FUN_004970b0(stream));
    // The sorted words: whether there's a first, and after each whether there's another
    write_value(stream, SAVED_LINK(field_44));
    for (Type_004ce070 *numbers = field_44; numbers; numbers = numbers->field_1c) {
        write_entry_id(stream, numbers->field_0);
        check(stream, (&numbers->field_4)->FUN_00409530(stream));
        write_value(stream, SAVED_LINK(numbers->field_1c));
    }
    write_value(stream, money);
    write_value(stream, field_4c);
    check(stream, (&field_50)->FUN_0054fa00(stream));
    write_value(stream, field_dc);
    check(stream, (&field_e0)->FUN_004d1c80(stream));
    check(stream, (&field_f4)->FUN_00404720(stream));
    write_value(stream, field_108);
    check(stream, (&pending_orders)->FUN_004d2070(stream));
    stream->write_object(field_120);
    write_value(stream, field_124);
    write_value(stream, field_128);
    stream->write_object((CountedObject *)ai);
    write_value(stream, field_130);
    FUN_00526460(stream, &statistics);
    write_list(stream, field_280);
    write_value(stream, field_284);
    check(stream, (&disabled_commands)->FUN_00409530(stream));
    for (int i = 0; i < 0x25; i++)
        write_value(stream, field_2a0[i]);
    write_value(stream, field_2c5);
    write_value(stream, field_2c8);
    return 1;
}

// Sorted words made empty, for a parameter group's entry read next
static __forceinline Type_004ce070 *new_numbers()
{
    Type_004ce070 *numbers = (Type_004ce070 *)allocate_cleared(sizeof(Type_004ce070));
    if (numbers) {
        numbers->field_4.FUN_004381b0();
        numbers->field_0 = 0xffffffff;
        return numbers;
    }
    return 0;
}

static __forceinline void read_numbers(Stream *stream, Type_004ce070 *numbers)
{
    read_entry_id(stream, (int *)&numbers->field_0);
    check(stream, (&numbers->field_4)->FUN_00409470(stream));
    // whether there's another: the next, once it's read
    int next;
    read_value(stream, next);
    numbers->field_1c = (Type_004ce070 *)(size_t)next;
}

static __forceinline void set_voice(MessageSoundArray *&slot, MessageSoundArray *voice)
{
    if (slot)
        slot->release_reference();
    slot = voice;
}

// MFC's RemoveAll: every element let go of, and their room given back
static __forceinline void remove_all(ObjectArray *list)
{
    if (list->elements) {
        destruct_elements(list->elements, list->count);
        deallocate(list->elements);
        list->elements = 0;
    }
    list->count = list->room = 0;
}

int PlayerPart::FUN_004c77c0(Stream *stream)
{
    if (!((SavedObject *)this)->SavedObject::FUN_006ffb90(stream))
        return 0;
    stream->read_object(object(player));
    stream->read_object(object(level));
    read_value(stream, level_index);
    stream->read_object(object(game_interface));
    read_value(stream, field_18);
    read_value(stream, player_number);
    read_value(stream, friends);
    read_value(stream, field_22);
    read_value(stream, is_base);
    check(stream, slot_of(field_28)->FUN_00439310(stream));
    check(stream, slot_of(buildings)->FUN_00439310(stream));
    check(stream, slot_of(field_30)->FUN_00439310(stream));
    check(stream, slot_of(field_34)->FUN_00439310(stream));
    check(stream, ((Type_004d29f0 *)&unit_lists)->FUN_004d29f0(stream));
    read_value(stream, field_3c);
    check(stream, ((Type_004d2a60 *)&vehicles)->FUN_004d2a60(stream));
    int first;
    read_value(stream, first);
    field_44 = (Type_004ce070 *)(size_t)first;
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
    read_value(stream, money);
    read_value(stream, field_4c);
    check(stream, (&field_50)->FUN_0054f930(stream));
    if (player->field_54) {
        int entry = -1;
        switch (player->race) {
        case RACE_UCS:
            entry = g_parameters.FUN_004ba710(0xb);
            break;
        case RACE_ED:
            entry = g_parameters.FUN_004ba710(0xa);
            break;
        case RACE_LC:
            entry = g_parameters.FUN_004ba710(0xc);
            break;
        }
        if (entry != -1)
            set_voice(voice, FUN_00675a30(entry));
        else
            set_voice(voice, DAT_00733b8c);
    } else
        set_voice(voice, DAT_00733b8c);
    read_value(stream, field_dc);
    check(stream, (&field_e0)->FUN_004d1bb0(stream));
    check(stream, (&field_f4)->FUN_004045d0(stream));
    read_value(stream, field_108);
    check(stream, (&pending_orders)->FUN_004d1d20(stream));
    clear(field_120, 0);
    stream->read_object(object(field_120));
    read_value(stream, field_124);
    read_value(stream, field_128);
    if (ai)
        ai->give_up();
    ai = 0;
    stream->read_object(object(ai));
    read_value(stream, field_130);
    FUN_005267a0(stream, &statistics);
    read_list(stream, field_280);
    read_value(stream, field_284);
    check(stream, (&disabled_commands)->FUN_00409470(stream));
    for (int i = 0; i < 0x25; i++)
        read_value(stream, field_2a0[i]);
    read_value(stream, field_2c5);
    read_value(stream, field_2c8);
    return 1;
}

static __forceinline void read_bytes(Stream *stream, void *data, unsigned size)
{
    stream->read(data, size);
}

// Some words, one after another
template <class T>
static __forceinline void write_all(Stream *stream, const T *values, int count)
{
    for (int i = 0; i < count; i++)
        write_value(stream, values[i]);
}

template <class T>
static __forceinline void read_all(Stream *stream, T *values, int count)
{
    for (int i = 0; i < count; i++)
        read_value(stream, values[i]);
}

int Player::FUN_0046c6e0(Stream *stream)
{
    int i;
    if (!((SavedObject *)this)->SavedObject::FUN_006ffbb0(stream))
        return 0;
    write_length_text(stream, field_18.buffer->text);
    write_bytes(stream, &field_1c, sizeof field_1c);
    write_value(stream, race);
    write_value(stream, player_bit);
    write_value(stream, field_34);
    write_value(stream, colour);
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
        stream->write_object((CountedObject *)parts[i]);
    check(stream, research->FUN_005287c0(stream));
    stream->write_object((CountedObject *)field_5c);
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
    stream->write_object(field_98);
    check(stream, slot_of(field_9c)->FUN_004970b0(stream));
    check(stream, slot_of(field_a0)->FUN_004970b0(stream));
    write_value(stream, field_a4);
    write_all(stream, field_a8, 4);
    write_value(stream, field_b8);
    write_list(stream, field_bc);
    write_value(stream, field_c0);
    check(stream, (&money_on_its_way)->FUN_00473ae0(stream));
    check(stream, (&ordered_vehicles)->FUN_00473d40(stream));
    check(stream, (&field_ec)->FUN_00473d40(stream));
    write_value(stream, field_114);
    write_all(stream, field_118, 4);
    write_value(stream, field_128);
    check(stream, (&research_queue)->FUN_00473f60(stream));
    write_value(stream, research_index);
    write_list(stream, labs);
    write_value(stream, lab_count);
    write_all(stream, field_14c, 4);
    write_value(stream, field_15c);
    write_value(stream, field_160);
    write_value(stream, field_164);
    write_value(stream, field_168);
    write_value(stream, field_16c);
    stream->write_object((CountedObject *)transport);
    write_list(stream, field_174);
    for (i = 0; i < 3; i++)
        check(stream, field_178[i].write(stream));
    write_all(stream, field_18c, 3);
    write_value(stream, field_198);
    write_all(stream, field_19c, 20);
    for (i = 0; i < 20; i++)
        stream->write_object(script_units[i]);
    write_all(stream, field_23c, 20);
    write_value(stream, field_28c);
    write_value(stream, field_290);
    write_value(stream, field_294);
    write_value(stream, field_298);
    check(stream, ((NumberArray *)&field_29c)->FUN_00409530(stream));
    write_all(stream, field_2b0, 16);
    check(stream, (&field_100)->FUN_00473d40(stream));
    return 1;
}

// The buildings waiting (the player's +0xb8), which its own function reads:
// whether there are any, then their array
int Type_00474c60::FUN_00474c60(Stream *stream)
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
static __forceinline void read_labs(Stream *stream, ObjectArray *&list)
{
    BYTE present;
    read_value(stream, present);
    if (present) {
        ObjectArray *made = (ObjectArray *)allocate_cleared(sizeof(ObjectArray));
        list = made ? made->construct() : 0;
        list->FUN_004159c0(stream);
    }
}

int Player::FUN_0046bfa0(Stream *stream)
{
    int i;
    if (!((SavedObject *)this)->SavedObject::FUN_006ffb90(stream))
        return 0;
    read_wide_string(stream, &field_18);
    read_bytes(stream, &field_1c, sizeof field_1c);
    read_value(stream, race);
    read_value(stream, player_bit);
    read_value(stream, field_34);
    read_value(stream, colour);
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
        stream->read_object(object(parts[i]));
    check(stream, research->FUN_005285e0(stream));
    if (field_5c)
        field_5c->release_reference();
    field_5c = 0;
    stream->read_object(object(field_5c));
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
    stream->read_object(object(field_98));
    check(stream, slot_of(field_9c)->FUN_00439310(stream));
    check(stream, slot_of(field_a0)->FUN_00439310(stream));
    read_value(stream, field_a4);
    read_all(stream, field_a8, 4);
    read_value(stream, field_b8);
    check(stream, ((Type_00474c60 *)&field_bc)->FUN_00474c60(stream));
    read_value(stream, field_c0);
    check(stream, (&money_on_its_way)->FUN_004739d0(stream));
    check(stream, (&ordered_vehicles)->FUN_00473bc0(stream));
    check(stream, (&field_ec)->FUN_00473bc0(stream));
    read_value(stream, field_114);
    read_all(stream, field_118, 4);
    read_value(stream, field_128);
    check(stream, (&research_queue)->FUN_00473dc0(stream));
    read_value(stream, research_index);
    read_labs(stream, labs);
    read_value(stream, lab_count);
    read_all(stream, field_14c, 4);
    read_value(stream, field_15c);
    read_value(stream, field_160);
    read_value(stream, field_164);
    read_value(stream, field_168);
    read_value(stream, field_16c);
    clear(transport, 0);
    stream->read_object(object(transport));
    read_list(stream, field_174);
    for (i = 0; i < 3; i++)
        check(stream, field_178[i].read(stream));
    read_all(stream, field_18c, 3);
    read_value(stream, field_198);
    read_all(stream, field_19c, 20);
    for (i = 0; i < 20; i++) {
        clear(script_units[i], 0);
        stream->read_object(object(script_units[i]));
    }
    read_all(stream, field_23c, 20);
    read_value(stream, field_28c);
    read_value(stream, field_290);
    read_value(stream, field_294);
    read_value(stream, field_298);
    check(stream, ((NumberArray *)&field_29c)->FUN_00409470(stream));
    read_all(stream, field_2b0, 16);
    // None in the older saves
    if (save_is_at_least(10, 1))
        check(stream, (&field_100)->FUN_00473bc0(stream));
    else
        remove_all(&field_100);
    FUN_0046a0d0(5);
    return 1;
}

// --- the bar while a level or a saved game loads -----------------------------

extern "C" void __stdcall draw_screen(int a);    // the screen drawn

extern "C" void __stdcall FUN_0046a0d0(int step)
{
    Dialog *window = DAT_00767a28;
    if (!window)
        return;
    float before = DAT_007679f0;
    DAT_007679f0 += DAT_007679f4[step];
    int percent = (int)DAT_007679f0;
    if (percent == (int)before)
        return;
    if (percent > 100)
        percent = 100;
    ((ProgressBar *)window->control(0x56c))->set_value(percent);
    draw_screen(0);
}
