// What a game of several machines does with the commands and the records
// (Class_00730f90, src/game.h): those given sent to the others and those
// received carried out, the player's own among them. src/orders.cpp encodes
// a command, src/update.cpp a player's files.
#include <windows.h>
#include <string.h>
#include <stdlib.h>
#include "game.h"
#include "index.h"
#include "lists.h"
#include "resize.h"
#include "params.h"
#include "production.h"
#include "player.h"
#include "string.h"
#include "names.h"

#pragma inline_depth(255)

extern "C" int DAT_00a3ea10;            // bits; 2: it's one of several machines
extern "C" unsigned DAT_00740f20;       // the ticks a second
extern "C" int DAT_00a3e9d0;            // what the command 0xad sets

extern "C" int FUN_0040b030();          // whether the game is paused
extern "C" void __stdcall FUN_00652db0(int paused);
extern "C" void __stdcall FUN_00652df0(int pause);  // the same as a command does it
extern "C" int FUN_0065a900();          // the speed up, down and as it was at first, in the
extern "C" int FUN_0065a920();          // same way
extern "C" int FUN_0065a940();
extern "C" void __stdcall FUN_0069ed10(int a);      // the command 0xac's
extern "C" void __stdcall FUN_00699610(BYTE *message, int size);    // a message sent
extern "C" int __stdcall FUN_006595b0(const WCHAR *text);    // a text told
extern "C" void __stdcall FUN_005186e0(LSType_00715ff0 *text, int colour);    // in a colour,
extern "C" void __stdcall FUN_00518410(LSType_00715ff0 *text, int race);      // or a race's
extern "C" void __stdcall FUN_004d1ab0(int player);     // a player's things destroyed
extern "C" void __stdcall FUN_005d94d0(Type_006fe590 *name, int colour);    // the file of a player's colour
                                        // read, by its name
extern "C" Type_004589d0 *__stdcall FUN_00458a60(int type);     // what's known of a type
extern "C" Class_0073d150 *__stdcall FUN_0054c2a0(unsigned number);     // an object by its number

extern "C" void __stdcall FUN_00475e30(Class_007309d0 *ids);    // the ids of the files it needs
extern "C" int __stdcall FUN_00494040(Type_006fe590 *name);     // a player's two files' names
extern "C" int __stdcall FUN_00494330(Type_006fe590 *name);     // (src/update.cpp)
// A record's kind of vehicle, as 0x475870 finds an object's, and its id
extern "C" unsigned __stdcall FUN_00475710(const Class_00732cc0 *record, int *weapon, int *b);
extern "C" void __stdcall FUN_00475970(unsigned kind, int weapon, int b, GUID *id, int first);

// What the entries' slots are set to
static Class_0073d150 *const DAT_00730f8c = 0;

// A part's player's number (0x5371e0), inline
static inline int player_number(const Class_00733b90 *part)
{
    return part->field_1c;
}

// Whether an id is an entry's (as in src/production.cpp), or none
static __forceinline int is_entry(int id)
{
    return id == -1 || (id >> 16) < DAT_00767ac0.field_4.field_8 &&
        (id & 0xffff) < DAT_00767ac0.field_4.field_4[id >> 16].field_c;
}

// --- several commands -------------------------------------------------------


// Their elements let go of, the objects by their holders' deleting destructor
// or their destructor
struct DroppedByDeleting {};
static __forceinline void drop_objects(Class_0073d150 **elements, int count, DroppedByDeleting *)
{
    for (; count; count--, elements++)
        ((Type_00404820 *)elements)->FUN_00404820(0);
}

struct Dropped {};
static __forceinline void drop_objects(Class_0073d150 **elements, int count, Dropped *)
{
    for (; count; count--, elements++)
        FUN_00497010(elements);
}

// The command found from its objects' array, which is how the original's
// code reaches it
template <class How>
static __forceinline void drop_command(Class_0072bcd4 *objects, How *how)
{
    set_vftable(objects, &Class_0072bce4::vftable);
    if (objects->field_4) {
        drop_objects(objects->field_4, objects->field_8, how);
        FUN_0071e2bc(objects->field_4);
        objects->field_4 = 0;
    }
    set_vftable(objects, &Class_0072b394::vftable);
    Type_00497490 *entry = CONTAINING_RECORD(objects, Type_00497490, field_4);
    if (entry->field_0)
        entry->field_0->give_up();
}

template <class How>
static __forceinline void drop_commands(Type_00497490 *elements, int count, How *how)
{
    for (; count; count--, elements++)
        drop_command(&elements->field_4, how);
}

extern "C" Class_00731148 DAT_0076c018;
extern "C" BYTE DAT_0076c02c;

extern "C" void FUN_00491d80()
{
    set_vftable(&DAT_0076c018, &Class_00731148::vftable);
    if (DAT_0076c018.field_4) {
        int count = DAT_0076c018.field_8;
        if (count)
            drop_commands(DAT_0076c018.field_4, count, (DroppedByDeleting *)0);
        FUN_0071e2bc(DAT_0076c018.field_4);
        DAT_0076c018.field_4 = 0;
    }
    set_vftable(&DAT_0076c018, &Class_0072b394::vftable);
}

// An object added to an array
static __forceinline void add_object(Class_0072bcd4 *array, Class_0073d150 *object)
{
    int index = array->field_8;
    array->FUN_0056cee0(index + 1, -1, 1);
    hold(array->field_4[index], object);
}

// An object held in place of another, asked for again once it's stored
template <class T>
static __forceinline void hold_from(T *&slot, T *const &object)
{
    T *old = slot;
    slot = object;
    if (object)
        ++object->field_8;
    release(old);
}

static __forceinline void hold_elements(Class_0073d150 **to, Class_0073d150 **from, int count)
{
    for (; count; count--) {
        Class_0073d150 *const &other = *from++;
        Class_0073d150 *&slot = *to++;
        Class_0073d150 *object = other;
        hold(slot, object);
    }
}

static __forceinline void copy_array(Class_0072bcd4 *to, const Class_0072bcd4 *from)
{
    to->FUN_0056cee0(from->field_8, -1, 1);
    hold_elements(to->field_4, from->field_4, from->field_8);
}

static __forceinline void add_command(Class_00731148 *array, const Type_00497490 &command)
{
    int index = array->field_8;
    array->FUN_00497550(index + 1, -1, 1);
    Type_00497490 *to = &array->field_4[index];
    hold_from(to->field_0, command.field_0);
    copy_array(&to->field_4, &command.field_4);
}

__forceinline int Type_00491cb0::FUN_00491cb0(Type_00491cb0_a given)
{
    Class_0072dd94 *const &command = given.field_0;
    if (field_0) {
        if (!command)
            return 0;
        if (field_0->field_10[0] == command->field_10[0]
            && field_0->field_10[1] == command->field_10[1]
            && field_0->field_10[2] == command->field_10[2]
            && field_0->field_10[3] == command->field_10[3]
            && field_0->field_10[4] == command->field_10[4]
            && field_0->field_10[5] == command->field_10[5]
            && field_0->field_18 == command->field_18 && field_0->field_1c == command->field_1c
            && field_0->field_20 == command->field_20)
            return 1;
    }
    return 0;
}

void Class_00730f90::FUN_00491810(Class_0072bca8 *commands)
{
    if (!(DAT_00a3ea10 & 4)) {
        for (int i = 0, count = commands->field_8; i < count; i++)
            field_8->FUN_004c9fb0(commands->field_4[i], &field_c[field_1c]);
        if (FUN_0040b030() && !(DAT_00a3ea10 & 4)) {
            field_338 = 0;
            FUN_00652db0(0);
        }
        return;
    }
    if (!commands->field_8 || !DAT_00767a68 || !DAT_00767a68->field_8)
        return;
    if (!(DAT_0076c02c & 1)) {
        DAT_0076c02c |= 1;
        set_vftable(&DAT_0076c018, &Class_00731148::vftable);
        DAT_0076c018.field_4 = 0;
        DAT_0076c018.field_10 = 0;
        DAT_0076c018.field_c = 0;
        DAT_0076c018.field_8 = 0;
        atexit(FUN_00491d80);
    }
    int size = DAT_0076c018.field_8;
    if (size > 0) {
        Type_00497490 *gone = DAT_0076c018.field_4;
        for (int count = size; count; count--, gone++)
            gone->FUN_00497490(0);
        DAT_0076c018.field_8 = 0;
    }
    int i, count;
    for (i = 0, count = commands->field_8; i < count; i++) {
        int j;
        for (j = 0; j < DAT_0076c018.field_8; j++)
            if (((Type_00491cb0 *)DAT_0076c018.FUN_00496c40(j))
                    ->FUN_00491cb0(*(Type_00491cb0_a *)commands->FUN_004961d0(i)))
                break;
        // Through a pointer: only then does VC6 compare again here
        int *made = &DAT_0076c018.field_8;
        if (j < *made)
            add_object(&DAT_0076c018.field_4[j].field_4, commands->field_4[i]->field_24);
        else {
            Type_00497490 command;
            start(command.field_0, commands->field_4[i]);
            add_object(&command.field_4, commands->field_4[i]->field_24);
            add_command(&DAT_0076c018, command);
            command.field_4.FUN_00438f80();
            let_go(command.field_0);
        }
    }
    count = commands->field_8;
    if (DAT_0076c018.field_8 < count) {
        for (int k = 0; k < DAT_0076c018.field_8; k++) {
            clear(DAT_0076c018.field_4[k].field_0->field_24, DAT_00730f8c);
            FUN_00491770(DAT_0076c018.field_4[k].field_0,
                         (Class_0072b384 *)&DAT_0076c018.field_4[k].field_4);
        }
    } else
        for (int k = 0; k < count; k++)
            FUN_00491770(commands->field_4[k], 0);
    size = DAT_0076c018.field_8;
    if (size > 0) {
        drop_commands(DAT_0076c018.field_4, size, (Dropped *)0);
        DAT_0076c018.field_8 = 0;
    }
}

// --- the production's records -----------------------------------------------

void Class_00730f90::FUN_00491e60(const Class_00732cc0 *record)
{
    if (!(DAT_00a3ea10 & 4)) {
        field_8->FUN_004c99a0(record);
        if (FUN_0040b030() && !(DAT_00a3ea10 & 4)) {
            field_338 = 0;
            FUN_00652db0(0);
        }
    } else if (field_86c) {
        BYTE *message = 0;
        int size = FUN_00492230(&message, record);
        if (size) {
            *message = 1;
            if (size > 0)
                FUN_00699610(message, size);
        }
    }
}

void Class_00730f90::FUN_00491ef0(const Class_00732cc0 *record)
{
    if (!(DAT_00a3ea10 & 4)) {
        field_8->FUN_004c9d00(record);
        if (FUN_0040b030() && !(DAT_00a3ea10 & 4)) {
            field_338 = 0;
            FUN_00652db0(0);
        }
    } else if (field_86c) {
        BYTE *message = 0;
        int size = FUN_00492230(&message, record);
        if (size) {
            *message = 2;
            if (size > 0)
                FUN_00699610(message, size);
        }
    }
}

int Class_00730f90::FUN_00492230(BYTE **out, const Class_00732cc0 *record)
{
    int size = sizeof(Type_00492230) + 256;
    if (field_3dc < size) {
        if (field_3d8)
            FUN_0071e2bc(field_3d8);
        field_3dc = size;
        field_3d8 = (BYTE *)FUN_006f32e0(size);
    }
    Type_00492230 *message = (Type_00492230 *)field_3d8;
    *out = (BYTE *)message;
    if (!message || !DAT_00767a68)
        return 0;
    message->field_0 = 0;
    message->field_4 = record->field_4c.field_0->field_8 * sizeof(WCHAR) + sizeof(Type_00492230) - 1;
    message->field_8 = player_number(field_8);
    message->field_c = record->field_4;
    message->field_10 = record->field_8;
    message->field_14 = record->field_c;
    message->field_18 = record->field_10;
    message->field_1c = record->field_14;
    message->field_20 = record->field_18;
    message->field_24 = record->field_1c;
    for (int i = 0; i < 4; i++) {
        message->field_34[i].field_0 = record->field_2c[i].field_0;
        message->field_34[i].field_4 = record->field_2c[i].field_4;
    }
    message->field_54 = record->field_4c.field_0->field_8;
    if (message->field_54)
        wcsncpy(message->field_58, record->field_4c.field_0->field_c, message->field_54);
    return message->field_4;
}

// The first id that isn't an entry's ends it. The name's length is the
// sender's: a longer one than 255 is written past the end of the text.
void Class_00730f90::FUN_00493800(const BYTE *bytes, int size, Class_00732cc0 *record)
{
    const Type_00492230 *message = (const Type_00492230 *)bytes;
    record->field_4 = message->field_c;
    record->field_8 = message->field_10;
    record->field_c = message->field_14;
    record->field_10 = message->field_18;
    record->field_14 = message->field_1c;
    record->field_18 = message->field_20;
    record->field_1c = message->field_24;
    if (!is_entry(record->field_8))
        return;
    for (int i = 0; i < 4; i++) {
        record->field_2c[i].field_0 = message->field_34[i].field_0;
        record->field_2c[i].field_4 = message->field_34[i].field_4;
        if (!is_entry(record->field_2c[i].field_0))
            return;
        if (!is_entry(record->field_2c[i].field_4))
            return;
    }
    if (message->field_54) {
        WCHAR name[256];
        wcsncpy(name, message->field_58, message->field_54);
        name[message->field_54] = 0;
        record->field_4c.assign(name);
    }
}

// --- the messages -----------------------------------------------------------

void Class_00730f90::FUN_004925a0(const BYTE *bytes, int size, int player)
{
    if (size > field_3dc) {
        if (field_3d8)
            FUN_0071e2bc(field_3d8);
        field_3dc = size;
        field_3d8 = (BYTE *)FUN_006f32e0(size);
    }
    memcpy(field_3d8, bytes, size);
    BYTE *message = field_3d8;
    switch (*message) {
    case 0:
        FUN_00492700(message, size, player);
        break;
    case 1:
        if (DAT_00767a6c[player]) {
            Class_00733b90 *part = DAT_00767a6c[player]->FUN_0046ded0(0);
            if (part) {
                Class_00732cc0 record;
                record.FUN_004b9140();
                FUN_00493800(message, size, &record);
                part->FUN_004c99a0(&record);
                record.FUN_004b9460();
            }
        }
        break;
    case 2:
        if (DAT_00767a6c[player]) {
            Class_00733b90 *part = DAT_00767a6c[player]->FUN_0046ded0(0);
            if (part) {
                Class_00732cc0 record;
                record.FUN_004b9140();
                FUN_00493800(message, size, &record);
                part->FUN_004c9d00(&record);
                record.FUN_004b9460();
            }
        }
        break;
    case 3:
        FUN_00493d70(message, size, player);
        break;
    }
}

// Whether an object is a unit
static __forceinline int is_unit(Class_0073d150 *object)
{
    return (object->FUN_00404110() & 0x101) == 0x101;
}

// A list emptied, its array kept
template <class Release>
static __forceinline void remove_all_of(Type_00455890 &slot, Release *)
{
    Class_0072bcd4 *array = slot.field_0;
    if (array && array->field_8 > 0) {
        Class_0073d150 **gone = array->field_4;
        for (int count = array->field_8; count; count--, gone++)
            Release::let_go(gone);
        array->field_8 = 0;
    }
}

struct ByDeletingToo {
    static __forceinline void let_go(Class_0073d150 **element)
    {
        ((Type_00404820 *)element)->FUN_00404820(0);
    }
};

static __forceinline Class_0072b384 *make_called()
{
    Class_0072b384 *array = (Class_0072b384 *)FUN_006f32e0(sizeof(Class_0072b384));
    return array ? array->FUN_00486b20() : 0;
}

void Class_00730f90::FUN_00492700(const BYTE *bytes, int size, int player)
{
    const Type_00491f80 *message = (const Type_00491f80 *)bytes;
    if (player < 0 || player >= 16 || !DAT_00767a6c[player])
        return;
    Class_00733b90 *part = DAT_00767a6c[player]->FUN_0046ded0(0);
    if (!part)
        return;
    Class_0072dd94 *made = (Class_0072dd94 *)FUN_004614b0(sizeof(Class_0072dd94));
    Class_0072dd94 *command = made ? made->FUN_00455a60() : 0;
    command->field_c = message->field_c;
    command->field_10[0] = message->field_e[0];
    command->field_10[1] = message->field_e[1];
    command->field_10[2] = message->field_e[2];
    command->field_10[3] = message->field_e[3];
    command->field_10[4] = message->field_e[4];
    command->field_10[5] = message->field_e[5];
    command->field_18 = message->field_14;
    command->field_1c = message->field_18;
    command->field_20 = message->field_1c;
    if (command->field_c == 0x15f)
        *(Type_0048e120 *)command->field_10 = *(const Type_0048e120 *)message->field_e;
    if (message->field_20) {
        hold(command->field_24, FUN_0054c2a0(message->field_20));
        if (!command->field_24) {
            release(command);
            return;
        }
    } else
        clear(command->field_24, DAT_00730f8c);
    if (command->field_c != 0x15f
        && (!is_entry(command->field_1c) || !is_entry(command->field_20))) {
        release(command);
        return;
    }
    if (message->field_24 != 1) {
        int *numbers = (int *)message->field_28;
        FUN_00494930(0, numbers, message->field_26);
        if (message->field_24 == 0)
            field_3e8[player].FUN_004914b0(numbers, message->field_26);
        else if (message->field_24 == 2)
            field_3e8[player].FUN_00491530(numbers, message->field_26);
        else if (message->field_24 == 3)
            field_3e8[player].FUN_004915c0(numbers, message->field_26);
        else if (message->field_24 == 4) {
            field_3cc.FUN_004914b0(numbers, message->field_26);
            remove_all_of(field_4a8, (ByDeletingToo *)0);
            const Type_00491420 *given = &field_3cc;
            int i;
            for (i = 0; i < given->count(); i++) {
                Class_0073d150 *object = FUN_0054c2a0(given->field_8[i]);
                if (object && is_unit(object)) {
                    if (!field_4a8.field_0)
                        field_4a8.field_0 = (Class_0072bcd4 *)make_called();
                    add(field_4a8.field_0, object);
                }
            }
            Type_00455890 none;
            none.field_0 = 0;
            i = -1;
            while (List<ByDeleting>::next_live(field_4a8.field_0, i)) {
                Class_0072dd94 *room = (Class_0072dd94 *)FUN_004614b0(sizeof(Class_0072dd94));
                Class_0072dd94 *copy = room ? room->FUN_00455be0(command) : 0;
                hold(copy->field_24, field_4a8.field_0->field_4[i]);
                part->FUN_004c9fb0(copy, &none);
                FUN_00497010((Class_0073d150 **)&copy);
            }
            if (none.field_0)
                FUN_0056d130(&none.field_0);
            remove_all_of(field_4a8, (Inline *)0);
            release(command);
            return;
        }
    }
    Type_00491420 *numbers = &field_3e8[player];
    remove_all_of(field_4a8, (ByDeletingToo *)0);
    for (int i = 0; i < numbers->count(); i++) {
        Class_0073d150 *object = FUN_0054c2a0(numbers->field_8[i]);
        if (object && is_unit(object)) {
            if (!field_4a8.field_0)
                field_4a8.field_0 = (Class_0072bcd4 *)new_array((Class_0072b384 *)0);
            add(field_4a8.field_0, object);
        }
    }
    FUN_00492e70(part, command, &field_4a8, player);
    remove_all_of(field_4a8, (Inline *)0);
    if (part == field_8) {
        Type_004589d0 *type = FUN_00458a60(command->field_c);
        if (type && type->field_6 == 1)
            field_284 = 1;
    }
    release(command);
}

// What the players are told when one pauses, changes the speed or leaves:
// the format, the text made of it, and the player's name
STATIC_TEXT(DAT_0076c010, FUN_004937d0)
STATIC_TEXT(DAT_0076c00c, FUN_004937a0)
STATIC_TEXT(DAT_0076c008, FUN_00493770)
STATIC_TEXT(DAT_0076c004, FUN_00493740)
STATIC_TEXT(DAT_0076c000, FUN_00493710)
STATIC_TEXT(DAT_0076bffc, FUN_004936e0)
STATIC_TEXT(DAT_0076bff8, FUN_004936b0)
STATIC_TEXT(DAT_0076bff4, FUN_00493680)
STATIC_TEXT(DAT_0076bfec, FUN_00493650)
STATIC_TEXT(DAT_0076bfe8, FUN_00493620)
STATIC_TEXT(DAT_0076bfe4, FUN_004935f0)
STATIC_TEXT(DAT_0076bfe0, FUN_004935c0)
STATIC_TEXT(DAT_0076bfdc, FUN_00493590)
STATIC_TEXT(DAT_0076bfd8, FUN_00493560)
STATIC_TEXT(DAT_0076bfd4, FUN_00493530)
extern "C" BYTE DAT_0076c014;
extern "C" BYTE DAT_0076bff0;

#define TELL(format, text, name, player, colour)                                \
    player->FUN_0046de40(&name);                                                \
    FUN_00518410(&name, player->field_2c);                                      \
    FUN_005186e0(&name, colour);                                                \
    LS_00408f00(&text, format.field_0->field_c, name.field_0->field_c);        \
    FUN_006595b0(text.field_0->field_c);

void Class_00730f90::FUN_00492e70(Class_00733b90 *part, Class_0072dd94 *command,
                                  Type_00455890 *objects, int player)
{
    switch (command->field_c) {
    case 0xa8:
        FUN_00652df0(command->field_10[0]);
        FUN_0048f4d0(0);
        if (command->field_10[0]) {
            START_STATIC(DAT_0076c010, DAT_0076c014, 1, FUN_004937d0)
            START_STATIC(DAT_0076c00c, DAT_0076c014, 2, FUN_004937a0)
            START_STATIC(DAT_0076c008, DAT_0076c014, 4, FUN_00493770)
            if (!DAT_0076c010.field_0->field_8)
                look_up_text(&DAT_0076c010, "translateNetMessagePauseOn");
            TELL(DAT_0076c010, DAT_0076c00c, DAT_0076c008, part->field_8, part->field_8->field_38)
        }
        break;
    case 0xa9: {
        int most = DAT_00740f20 >= 50;
        FUN_0065a900();
        START_STATIC(DAT_0076c004, DAT_0076c014, 8, FUN_00493740)
        START_STATIC(DAT_0076c000, DAT_0076c014, 0x10, FUN_00493710)
        START_STATIC(DAT_0076bffc, DAT_0076c014, 0x20, FUN_004936e0)
        if (!DAT_0076c004.field_0->field_8)
            look_up_text(&DAT_0076c004, "translateNetMessageSpeedUp");
        if (!most) {
            TELL(DAT_0076c004, DAT_0076c000, DAT_0076bffc, part->field_8, part->field_8->field_38)
        }
        break;
    }
    case 0xaa: {
        int least = DAT_00740f20 <= 5;
        FUN_0065a920();
        START_STATIC(DAT_0076bff8, DAT_0076c014, 0x40, FUN_004936b0)
        START_STATIC(DAT_0076bff4, DAT_0076c014, 0x80, FUN_00493680)
        START_STATIC(DAT_0076bfec, DAT_0076bff0, 1, FUN_00493650)
        if (!DAT_0076bff8.field_0->field_8)
            look_up_text(&DAT_0076bff8, "translateNetMessageSpeedDown");
        if (!least) {
            TELL(DAT_0076bff8, DAT_0076bff4, DAT_0076bfec, part->field_8, part->field_8->field_38)
        }
        break;
    }
    case 0xab: {
        int same = DAT_00740f20 == 20;
        FUN_0065a940();
        START_STATIC(DAT_0076bfe8, DAT_0076bff0, 2, FUN_00493620)
        START_STATIC(DAT_0076bfe4, DAT_0076bff0, 4, FUN_004935f0)
        START_STATIC(DAT_0076bfe0, DAT_0076bff0, 8, FUN_004935c0)
        if (!DAT_0076bfe8.field_0->field_8)
            look_up_text(&DAT_0076bfe8, "translateNetMessageSpeedDefault");
        if (!same) {
            TELL(DAT_0076bfe8, DAT_0076bfe4, DAT_0076bfe0, part->field_8, part->field_8->field_38)
        }
        break;
    }
    case 0xac:
        FUN_0069ed10(command->field_18);
        break;
    case 0xad:
        DAT_00a3e9d0 = command->field_18;
        break;
    case 0xae:
        if (command->field_10[0] < 16) {
            if (DAT_00767a6c[command->field_10[0]]) {
                START_STATIC(DAT_0076bfdc, DAT_0076bff0, 0x10, FUN_00493590)
                START_STATIC(DAT_0076bfd8, DAT_0076bff0, 0x20, FUN_00493560)
                START_STATIC(DAT_0076bfd4, DAT_0076bff0, 0x40, FUN_00493530)
                if (!DAT_0076bfd8.field_0->field_8)
                    look_up_text(&DAT_0076bfd8, "translateNetworkPlayerXHasLeft");
                TELL(DAT_0076bfd8, DAT_0076bfd4, DAT_0076bfdc,
                     DAT_00767a6c[command->field_10[0]],
                     DAT_00767a6c[command->field_10[0]]->field_38)
            }
            field_4ac[command->field_10[0]].field_0 = 0;
            if (!field_86c) {
                for (int i = 0; i < 16; i++)
                    if (field_4ac[i].field_0 && !field_4ac[i].field_4)
                        goto missing;
                field_86c = 1;
            }
        missing:
            FUN_004d1ab0(command->field_10[0]);
        }
        break;
    default:
        part->FUN_004c9fb0(command, objects);
        break;
    }
}

// --- a player's files -------------------------------------------------------

// Whether the index has an id's file
static __forceinline int has_file(const GUID *id)
{
    Type_006fe590 name;
    __int64 found = DAT_00759f58.FUN_006f77c0(
        DAT_00759f58.FUN_006f7a70(&name, id)->field_0->field_c);
    name.release();
    return found != 0;
}

static __forceinline int is_none(const GUID *id)
{
    return memcmp(id, &DAT_0073ded8, sizeof *id) == 0;
}

static __forceinline void add_id(Class_007309d0 *ids, const GUID &id)
{
    int index = ids->field_8;
    ids->FUN_004741c0(index + 1, -1, 1);
    ids->field_4[index] = id;
}

// A player given its files (as in src/update.cpp)
static __forceinline void give_first(int player, const GUID *id)
{
    Class_00730a1c *whose = DAT_00767a6c[player];
    if (whose && !is_none(id)) {
        Type_006fe590 name;
        FUN_005d94d0(DAT_00759f58.FUN_006f7a70(&name, id), whose->field_38);
        name.release();
    }
}

static __forceinline void give_second(int player, const GUID *id)
{
    Class_00730a1c *whose = DAT_00767a6c[player];
    if (whose && !is_none(id))
        whose->FUN_0046de70((const Type_0046de70 *)id);
}

// Its files' ids kept, and the two it's given that this machine has too;
// without a second it's given the first in its place. Once every player's
// have come the commands go out.
void Class_00730f90::FUN_00493d70(const BYTE *bytes, int size, int player)
{
    const Type_004939c0 *message = (const Type_004939c0 *)bytes;
    field_4ac[player].field_4 = 1;
    GUID *first = &field_4ac[player].field_1c;
    *first = message->field_c;
    GUID *second = &field_4ac[player].field_2c;
    *second = message->field_1c;
    Class_007309d0 *files = &field_4ac[player].field_8;
    if (files->field_8 > 0)
        files->field_8 = 0;
    for (int i = 0; i < message->field_2c; i++) {
        add_id(files, message->field_30[i]);
    }
    if (!is_none(first) && has_file(first)) {
        give_first(player, first);
        if (is_none(second))
            give_second(player, first);
    }
    if (!is_none(second) && has_file(second))
        give_second(player, second);
    for (int j = 0; j < 16; j++)
        if (field_4ac[j].field_0 && !field_4ac[j].field_4)
            return;
    field_86c = 1;
}

// The size read and put nowhere, in the parameter's own place
void Class_00730f90::FUN_00494000(Class_007309d0 *ids, LSClass_0074facc *names)
{
    if (DAT_00a3ea10 & 4)
        *(volatile int *)&ids = ids->field_8;
}

void Class_00730f90::FUN_00494020(Class_007309d0 *ids, Class_007309e0 *names, Class_0072b6a0 *kinds)
{
    if (DAT_00a3ea10 & 4)
        *(volatile int *)&ids = ids->field_8;
}

// The ids of all the files a player sends: what 0x475e30 finds, and its two
extern "C" void __stdcall FUN_00494620(Class_007309d0 *ids)
{
    Type_006fe590 name;
    name.init();
    if (ids->field_8 > 0)
        ids->field_8 = 0;
    FUN_00475e30(ids);
    if (FUN_00494040(&name)) {
        GUID id = file_id(name.field_0->field_c, false);
        if (!is_none(&id))
            add_id(ids, id);
    }
    if (FUN_00494330(&name)) {
        GUID id = file_id(name.field_0->field_c, true);
        if (!is_none(&id))
            add_id(ids, id);
    }
    name.release();
}

// An id's place among some, or -1
extern "C" int __stdcall FUN_00494860(const Class_007309d0 *ids, const GUID *id)
{
    int count = ids->field_8;
    for (int i = 0; i < count; i++)
        if (memcmp(id, &ids->field_4[i], sizeof *id) == 0)
            return i;
    return -1;
}

// A record given the id its kind of vehicle has
extern "C" void __stdcall FUN_004948a0(Class_00732cc0 *record)
{
    GUID *id = &record->field_1c;
    *id = DAT_0073ded8;
    int weapon = 0;
    int b = 0;
    unsigned kind = FUN_00475710(record, &weapon, &b);
    FUN_00475970(kind, weapon, b, id, 1);
}
