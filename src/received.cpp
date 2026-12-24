// What a game of several machines does with the commands and the records
// (GameInterface, src/game.h): those given sent to the others and those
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
#include "commandnumbers.h"
#include "turnflags.h"
#include "objectkind.h"

#pragma inline_depth(255)

extern "C" int g_turn_flags;            // bits; 2: it's one of several machines
extern "C" unsigned g_ticks_a_second;   // the ticks a second
extern "C" int DAT_00a3e9d0;            // what the command 0xad sets

extern "C" int is_paused();             // whether the game is paused
extern "C" void __stdcall pause_game(int paused);
extern "C" void __stdcall FUN_00652df0(int pause);  // the same as a command does it
extern "C" int FUN_0065a900();          // the speed up, down and as it was at first, in the
extern "C" int FUN_0065a920();          // same way
extern "C" int FUN_0065a940();
extern "C" void __stdcall FUN_0069ed10(int a);      // the command 0xac's
extern "C" void __stdcall FUN_00699610(BYTE *message, int size);    // a message sent
extern "C" int __stdcall show_message(const WCHAR *text);    // a text told
extern "C" void __stdcall FUN_005186e0(WideText *text, int colour);           // in a colour,
extern "C" void __stdcall FUN_00518410(WideText *text, int race);             // or a race's
extern "C" void __stdcall FUN_004d1ab0(int player);     // a player's things destroyed
extern "C" void __stdcall load_banner(ByteText *name, int colour);          // the file of a player's colour
                                        // read, by its name
extern "C" CommandType *__stdcall FUN_00458a60(int type);       // what's known of a type
extern "C" CountedObject *__stdcall FUN_0054c2a0(unsigned number);      // an object by its number

extern "C" void __stdcall list_object_ids(IdArray *ids);        // the ids of the files it needs
extern "C" int __stdcall FUN_00494040(ByteText *name);          // a player's two files' names
extern "C" int __stdcall FUN_00494330(ByteText *name);          // (src/update.cpp)
// A record's kind of vehicle, as 0x475870 finds an object's, and its id
extern "C" unsigned __stdcall FUN_00475710(const ProductionRecord *record, int *weapon, int *b);
extern "C" void __stdcall FUN_00475970(unsigned kind, int weapon, int b, GUID *id, int first);

// What the entries' slots are set to
static CountedObject *const DAT_00730f8c = 0;

// A part's player's number (0x5371e0), inline
static inline int player_number(const PlayerPart *part)
{
    return part->player_number;
}

// Whether an id is an entry's (as in src/production.cpp), or none
static __forceinline int is_entry(int id)
{
    return id == -1 || (id >> 16) < g_parameters.groups.count &&
        (id & 0xffff) < g_parameters.groups.elements[id >> 16].entry_count;
}

// --- several commands -------------------------------------------------------


// Their elements let go of, the objects by their holders' deleting destructor
// or their destructor
struct DroppedByDeleting {};
static __forceinline void drop_objects(CountedObject **elements, int count, DroppedByDeleting *)
{
    for (; count; count--, elements++)
        ((Type_00404820 *)elements)->FUN_00404820(0);
}

struct Dropped {};
static __forceinline void drop_objects(CountedObject **elements, int count, Dropped *)
{
    for (; count; count--, elements++)
        FUN_00497010(elements);
}

// The command found from its objects' array, which is how the original's
// code reaches it
template <class How>
static __forceinline void drop_command(ObjectArray *objects, How *how)
{
    set_vftable(objects, &Class_0072bce4::vftable);
    if (objects->elements) {
        drop_objects(objects->elements, objects->count, how);
        deallocate(objects->elements);
        objects->elements = 0;
    }
    set_vftable(objects, &ArrayRoot::vftable);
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
    if (DAT_0076c018.elements) {
        int count = DAT_0076c018.count;
        if (count)
            drop_commands(DAT_0076c018.elements, count, (DroppedByDeleting *)0);
        deallocate(DAT_0076c018.elements);
        DAT_0076c018.elements = 0;
    }
    set_vftable(&DAT_0076c018, &ArrayRoot::vftable);
}

// An object added to an array
static __forceinline void add_object(ObjectArray *array, CountedObject *object)
{
    int index = array->count;
    array->FUN_0056cee0(index + 1, -1, 1);
    hold(array->elements[index], object);
}

// An object held in place of another, asked for again once it's stored
template <class T>
static __forceinline void hold_from(T *&slot, T *const &object)
{
    T *old = slot;
    slot = object;
    if (object)
        ++object->references;
    release(old);
}

static __forceinline void hold_elements(CountedObject **to, CountedObject **from, int count)
{
    for (; count; count--) {
        CountedObject *const &other = *from++;
        CountedObject *&slot = *to++;
        CountedObject *object = other;
        hold(slot, object);
    }
}

static __forceinline void copy_array(ObjectArray *to, const ObjectArray *from)
{
    to->FUN_0056cee0(from->count, -1, 1);
    hold_elements(to->elements, from->elements, from->count);
}

static __forceinline void add_command(Class_00731148 *array, const Type_00497490 &command)
{
    int index = array->count;
    array->FUN_00497550(index + 1, -1, 1);
    Type_00497490 *to = &array->elements[index];
    hold_from(to->field_0, command.field_0);
    copy_array(&to->field_4, &command.field_4);
}

__forceinline int Type_00491cb0::same_command(Type_00491cb0_a given)
{
    UnitCommand *const &command = given.field_0;
    if (field_0) {
        if (!command)
            return 0;
        if (field_0->parameters[0] == command->parameters[0]
            && field_0->parameters[1] == command->parameters[1]
            && field_0->parameters[2] == command->parameters[2]
            && field_0->parameters[3] == command->parameters[3]
            && field_0->parameters[4] == command->parameters[4]
            && field_0->parameters[5] == command->parameters[5]
            && field_0->field_18 == command->field_18 && field_0->field_1c == command->field_1c
            && field_0->field_20 == command->field_20)
            return 1;
    }
    return 0;
}

void GameInterface::FUN_00491810(CommandArray *commands)
{
    if (!(g_turn_flags & TURNS_NETWORK)) {
        for (int i = 0, count = commands->count; i < count; i++)
            part->FUN_004c9fb0(commands->elements[i], &selected[level_index]);
        if (is_paused() && !(g_turn_flags & TURNS_NETWORK)) {
            field_338 = 0;
            pause_game(0);
        }
        return;
    }
    if (!commands->count || !g_interface || !g_interface->part)
        return;
    if (!(DAT_0076c02c & 1)) {
        DAT_0076c02c |= 1;
        set_vftable(&DAT_0076c018, &Class_00731148::vftable);
        DAT_0076c018.elements = 0;
        DAT_0076c018.grow_by = 0;
        DAT_0076c018.room = 0;
        DAT_0076c018.count = 0;
        atexit(FUN_00491d80);
    }
    int size = DAT_0076c018.count;
    if (size > 0) {
        Type_00497490 *gone = DAT_0076c018.elements;
        for (int count = size; count; count--, gone++)
            gone->deleting_destructor(0);
        DAT_0076c018.count = 0;
    }
    int i, count;
    for (i = 0, count = commands->count; i < count; i++) {
        int j;
        for (j = 0; j < DAT_0076c018.count; j++)
            if (((Type_00491cb0 *)DAT_0076c018.FUN_00496c40(j))
                    ->same_command(*(Type_00491cb0_a *)commands->FUN_004961d0(i)))
                break;
        // Through a pointer: only then does VC6 compare again here
        int *made = &DAT_0076c018.count;
        if (j < *made)
            add_object(&DAT_0076c018.elements[j].field_4, commands->elements[i]->target_object);
        else {
            Type_00497490 command;
            start(command.field_0, commands->elements[i]);
            add_object(&command.field_4, commands->elements[i]->target_object);
            add_command(&DAT_0076c018, command);
            command.field_4.destruct();
            let_go(command.field_0);
        }
    }
    count = commands->count;
    if (DAT_0076c018.count < count) {
        for (int k = 0; k < DAT_0076c018.count; k++) {
            clear(DAT_0076c018.elements[k].field_0->target_object, DAT_00730f8c);
            give_command(DAT_0076c018.elements[k].field_0,
                         (OrderArray *)&DAT_0076c018.elements[k].field_4);
        }
    } else
        for (int k = 0; k < count; k++)
            give_command(commands->elements[k], 0);
    size = DAT_0076c018.count;
    if (size > 0) {
        drop_commands(DAT_0076c018.elements, size, (Dropped *)0);
        DAT_0076c018.count = 0;
    }
}

// --- the production's records -----------------------------------------------

void GameInterface::FUN_00491e60(const ProductionRecord *record)
{
    if (!(g_turn_flags & TURNS_NETWORK)) {
        part->FUN_004c99a0(record);
        if (is_paused() && !(g_turn_flags & TURNS_NETWORK)) {
            field_338 = 0;
            pause_game(0);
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

void GameInterface::FUN_00491ef0(const ProductionRecord *record)
{
    if (!(g_turn_flags & TURNS_NETWORK)) {
        part->FUN_004c9d00(record);
        if (is_paused() && !(g_turn_flags & TURNS_NETWORK)) {
            field_338 = 0;
            pause_game(0);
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

int GameInterface::FUN_00492230(BYTE **out, const ProductionRecord *record)
{
    int size = sizeof(Type_00492230) + 256;
    if (field_3dc < size) {
        if (field_3d8)
            deallocate(field_3d8);
        field_3dc = size;
        field_3d8 = (BYTE *)allocate_cleared(size);
    }
    Type_00492230 *message = (Type_00492230 *)field_3d8;
    *out = (BYTE *)message;
    if (!message || !g_interface)
        return 0;
    message->field_0 = 0;
    message->field_4 = record->record_name.buffer->length * sizeof(WCHAR) + sizeof(Type_00492230) - 1;
    message->field_8 = player_number(part);
    message->field_c = record->record_id;
    message->field_10 = record->product;
    message->field_14 = record->field_c;
    message->field_18 = record->field_10;
    message->field_1c = record->field_14;
    message->field_20 = record->shield;
    message->field_24 = record->script_id;
    for (int i = 0; i < 4; i++) {
        message->field_34[i].field_0 = record->places[i].equipment;
        message->field_34[i].field_4 = record->places[i].record_id;
    }
    message->field_54 = record->record_name.buffer->length;
    if (message->field_54)
        wcsncpy(message->field_58, record->record_name.buffer->text, message->field_54);
    return message->field_4;
}

// The first id that isn't an entry's ends it. The name's length is the
// sender's: a longer one than 255 is written past the end of the text.
void GameInterface::FUN_00493800(const BYTE *bytes, int size, ProductionRecord *record)
{
    const Type_00492230 *message = (const Type_00492230 *)bytes;
    record->record_id = message->field_c;
    record->product = message->field_10;
    record->field_c = message->field_14;
    record->field_10 = message->field_18;
    record->field_14 = message->field_1c;
    record->shield = message->field_20;
    record->script_id = message->field_24;
    if (!is_entry(record->product))
        return;
    for (int i = 0; i < 4; i++) {
        record->places[i].equipment = message->field_34[i].field_0;
        record->places[i].record_id = message->field_34[i].field_4;
        if (!is_entry(record->places[i].equipment))
            return;
        if (!is_entry(record->places[i].record_id))
            return;
    }
    if (message->field_54) {
        WCHAR name[256];
        wcsncpy(name, message->field_58, message->field_54);
        name[message->field_54] = 0;
        record->record_name.assign(name);
    }
}

// --- the messages -----------------------------------------------------------

void GameInterface::FUN_004925a0(const BYTE *bytes, int size, int player)
{
    if (size > field_3dc) {
        if (field_3d8)
            deallocate(field_3d8);
        field_3dc = size;
        field_3d8 = (BYTE *)allocate_cleared(size);
    }
    memcpy(field_3d8, bytes, size);
    BYTE *message = field_3d8;
    switch (*message) {
    case 0:
        FUN_00492700(message, size, player);
        break;
    case 1:
        if (g_players[player]) {
            PlayerPart *part = g_players[player]->part_in(0);
            if (part) {
                ProductionRecord record;
                record.construct();
                FUN_00493800(message, size, &record);
                part->FUN_004c99a0(&record);
                record.FUN_004b9460();
            }
        }
        break;
    case 2:
        if (g_players[player]) {
            PlayerPart *part = g_players[player]->part_in(0);
            if (part) {
                ProductionRecord record;
                record.construct();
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
static __forceinline int is_unit(CountedObject *object)
{
    return (object->class_bits() & OBJECT_ACTIVE) == OBJECT_ACTIVE;
}

// A list emptied, its array kept
template <class Release>
static __forceinline void remove_all_of(ListSlot &slot, Release *)
{
    ObjectArray *array = slot.array;
    if (array && array->count > 0) {
        CountedObject **gone = array->elements;
        for (int count = array->count; count; count--, gone++)
            Release::let_go(gone);
        array->count = 0;
    }
}

struct ByDeletingToo {
    static __forceinline void let_go(CountedObject **element)
    {
        ((Type_00404820 *)element)->FUN_00404820(0);
    }
};

static __forceinline OrderArray *make_called()
{
    OrderArray *array = (OrderArray *)allocate_cleared(sizeof(OrderArray));
    return array ? array->FUN_00486b20() : 0;
}

void GameInterface::FUN_00492700(const BYTE *bytes, int size, int player)
{
    const Type_00491f80 *message = (const Type_00491f80 *)bytes;
    if (player < 0 || player >= 16 || !g_players[player])
        return;
    PlayerPart *part = g_players[player]->part_in(0);
    if (!part)
        return;
    UnitCommand *made = (UnitCommand *)FUN_004614b0(sizeof(UnitCommand));
    UnitCommand *command = made ? made->FUN_00455a60() : 0;
    command->type = message->field_c;
    command->parameters[0] = message->field_e[0];
    command->parameters[1] = message->field_e[1];
    command->parameters[2] = message->field_e[2];
    command->parameters[3] = message->field_e[3];
    command->parameters[4] = message->field_e[4];
    command->parameters[5] = message->field_e[5];
    command->field_18 = message->field_14;
    command->field_1c = message->field_18;
    command->field_20 = message->field_1c;
    if (command->type == 0x15f)
        *(Type_0048e120 *)command->parameters = *(const Type_0048e120 *)message->field_e;
    if (message->field_20) {
        hold(command->target_object, FUN_0054c2a0(message->field_20));
        if (!command->target_object) {
            release(command);
            return;
        }
    } else
        clear(command->target_object, DAT_00730f8c);
    if (command->type != 0x15f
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
            const NumberBlock *given = &field_3cc;
            int i;
            for (i = 0; i < given->count(); i++) {
                CountedObject *object = FUN_0054c2a0(given->numbers[i]);
                if (object && is_unit(object)) {
                    if (!field_4a8.array)
                        field_4a8.array = (ObjectArray *)make_called();
                    add(field_4a8.array, object);
                }
            }
            ListSlot none;
            none.array = 0;
            i = -1;
            while (List<ByDeleting>::next_live(field_4a8.array, i)) {
                UnitCommand *room = (UnitCommand *)FUN_004614b0(sizeof(UnitCommand));
                UnitCommand *copy = room ? room->FUN_00455be0(command) : 0;
                hold(copy->target_object, field_4a8.array->elements[i]);
                part->FUN_004c9fb0(copy, &none);
                FUN_00497010((CountedObject **)&copy);
            }
            if (none.array)
                FUN_0056d130(&none.array);
            remove_all_of(field_4a8, (Inline *)0);
            release(command);
            return;
        }
    }
    NumberBlock *numbers = &field_3e8[player];
    remove_all_of(field_4a8, (ByDeletingToo *)0);
    for (int i = 0; i < numbers->count(); i++) {
        CountedObject *object = FUN_0054c2a0(numbers->numbers[i]);
        if (object && is_unit(object)) {
            if (!field_4a8.array)
                field_4a8.array = (ObjectArray *)new_array((OrderArray *)0);
            add(field_4a8.array, object);
        }
    }
    FUN_00492e70(part, command, &field_4a8, player);
    remove_all_of(field_4a8, (Inline *)0);
    if (part == this->part) {
        CommandType *type = FUN_00458a60(command->type);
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

#define TELL(format, text_, name, player, colour)                               \
    player->FUN_0046de40(&name);                                                \
    FUN_00518410(&name, player->race);                                          \
    FUN_005186e0(&name, colour);                                                \
    format_wide(&text_, format.buffer->text, name.buffer->text);               \
    show_message(text_.buffer->text);

void GameInterface::FUN_00492e70(PlayerPart *part, UnitCommand *command,
                                 ListSlot *objects, int player)
{
    switch (command->type) {
    case COMMAND_PAUSE:
        FUN_00652df0(command->parameters[0]);
        FUN_0048f4d0(0);
        if (command->parameters[0]) {
            START_STATIC(DAT_0076c010, DAT_0076c014, 1, FUN_004937d0)
            START_STATIC(DAT_0076c00c, DAT_0076c014, 2, FUN_004937a0)
            START_STATIC(DAT_0076c008, DAT_0076c014, 4, FUN_00493770)
            if (!DAT_0076c010.buffer->length)
                look_up_text(&DAT_0076c010, "translateNetMessagePauseOn");
            TELL(DAT_0076c010, DAT_0076c00c, DAT_0076c008, part->player, part->player->colour)
        }
        break;
    case COMMAND_INCREASE_SPEED: {
        int most = g_ticks_a_second >= 50;
        FUN_0065a900();
        START_STATIC(DAT_0076c004, DAT_0076c014, 8, FUN_00493740)
        START_STATIC(DAT_0076c000, DAT_0076c014, 0x10, FUN_00493710)
        START_STATIC(DAT_0076bffc, DAT_0076c014, 0x20, FUN_004936e0)
        if (!DAT_0076c004.buffer->length)
            look_up_text(&DAT_0076c004, "translateNetMessageSpeedUp");
        if (!most) {
            TELL(DAT_0076c004, DAT_0076c000, DAT_0076bffc, part->player, part->player->colour)
        }
        break;
    }
    case COMMAND_DECREASE_SPEED: {
        int least = g_ticks_a_second <= 5;
        FUN_0065a920();
        START_STATIC(DAT_0076bff8, DAT_0076c014, 0x40, FUN_004936b0)
        START_STATIC(DAT_0076bff4, DAT_0076c014, 0x80, FUN_00493680)
        START_STATIC(DAT_0076bfec, DAT_0076bff0, 1, FUN_00493650)
        if (!DAT_0076bff8.buffer->length)
            look_up_text(&DAT_0076bff8, "translateNetMessageSpeedDown");
        if (!least) {
            TELL(DAT_0076bff8, DAT_0076bff4, DAT_0076bfec, part->player, part->player->colour)
        }
        break;
    }
    case COMMAND_DEFAULT_SPEED: {
        int same = g_ticks_a_second == 20;
        FUN_0065a940();
        START_STATIC(DAT_0076bfe8, DAT_0076bff0, 2, FUN_00493620)
        START_STATIC(DAT_0076bfe4, DAT_0076bff0, 4, FUN_004935f0)
        START_STATIC(DAT_0076bfe0, DAT_0076bff0, 8, FUN_004935c0)
        if (!DAT_0076bfe8.buffer->length)
            look_up_text(&DAT_0076bfe8, "translateNetMessageSpeedDefault");
        if (!same) {
            TELL(DAT_0076bfe8, DAT_0076bfe4, DAT_0076bfe0, part->player, part->player->colour)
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
        if (command->parameters[0] < 16) {
            if (g_players[command->parameters[0]]) {
                START_STATIC(DAT_0076bfdc, DAT_0076bff0, 0x10, FUN_00493590)
                START_STATIC(DAT_0076bfd8, DAT_0076bff0, 0x20, FUN_00493560)
                START_STATIC(DAT_0076bfd4, DAT_0076bff0, 0x40, FUN_00493530)
                if (!DAT_0076bfd8.buffer->length)
                    look_up_text(&DAT_0076bfd8, "translateNetworkPlayerXHasLeft");
                TELL(DAT_0076bfd8, DAT_0076bfd4, DAT_0076bfdc,
                     g_players[command->parameters[0]],
                     g_players[command->parameters[0]]->colour)
            }
            field_4ac[command->parameters[0]].field_0 = 0;
            if (!field_86c) {
                for (int i = 0; i < 16; i++)
                    if (field_4ac[i].field_0 && !field_4ac[i].field_4)
                        goto missing;
                field_86c = 1;
            }
        missing:
            FUN_004d1ab0(command->parameters[0]);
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
    ByteText name;
    __int64 found = g_index.stamp_of(
        g_index.name_of_id(&name, id)->buffer->text);
    name.release();
    return found != 0;
}

static __forceinline int is_none(const GUID *id)
{
    return memcmp(id, &g_no_guid, sizeof *id) == 0;
}

static __forceinline void add_id(IdArray *ids, const GUID &id)
{
    int index = ids->count;
    ids->FUN_004741c0(index + 1, -1, 1);
    ids->elements[index] = id;
}

// A player given its files (as in src/update.cpp)
static __forceinline void give_first(int player, const GUID *id)
{
    Player *whose = g_players[player];
    if (whose && !is_none(id)) {
        ByteText name;
        load_banner(g_index.name_of_id(&name, id), whose->colour);
        name.release();
    }
}

static __forceinline void give_second(int player, const GUID *id)
{
    Player *whose = g_players[player];
    if (whose && !is_none(id))
        whose->FUN_0046de70((const Type_0046de70 *)id);
}

// Its files' ids kept, and the two it's given that this machine has too;
// without a second it's given the first in its place. Once every player's
// have come the commands go out.
void GameInterface::FUN_00493d70(const BYTE *bytes, int size, int player)
{
    const Type_004939c0 *message = (const Type_004939c0 *)bytes;
    field_4ac[player].field_4 = 1;
    GUID *first = &field_4ac[player].field_1c;
    *first = message->field_c;
    GUID *second = &field_4ac[player].field_2c;
    *second = message->field_1c;
    IdArray *files = &field_4ac[player].field_8;
    if (files->count > 0)
        files->count = 0;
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

// Nothing: the first game read the size and put it nowhere
void GameInterface::FUN_00494000(IdArray *ids, LSClass_0074facc *names)
{
}

void GameInterface::FUN_00494020(IdArray *ids, Class_007309e0 *names, NumberArray *kinds)
{
    if (g_turn_flags & TURNS_NETWORK)
        *(volatile int *)&ids = ids->count;
}

// The ids of all the files a player sends: what 0x475e30 finds, and its two
extern "C" void __stdcall FUN_00494620(IdArray *ids)
{
    ByteText name;
    name.init();
    if (ids->count > 0)
        ids->count = 0;
    list_object_ids(ids);
    if (FUN_00494040(&name)) {
        GUID id = file_id(name.buffer->text, false);
        if (!is_none(&id))
            add_id(ids, id);
    }
    if (FUN_00494330(&name)) {
        GUID id = file_id(name.buffer->text, true);
        if (!is_none(&id))
            add_id(ids, id);
    }
    name.release();
}

// An id's place among some, or -1
extern "C" int __stdcall FUN_00494860(const IdArray *ids, const GUID *id)
{
    int count = ids->count;
    for (int i = 0; i < count; i++)
        if (memcmp(id, &ids->elements[i], sizeof *id) == 0)
            return i;
    return -1;
}

// A record given the id its kind of vehicle has
extern "C" void __stdcall FUN_004948a0(ProductionRecord *record)
{
    GUID *id = &record->script_id;
    *id = g_no_guid;
    int weapon = 0;
    int b = 0;
    unsigned kind = FUN_00475710(record, &weapon, &b);
    FUN_00475970(kind, weapon, b, id, 1);
}
