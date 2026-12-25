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
#ifdef PORT
#include "../port/runtime/received.h"
#include "../port/runtime/worldsum.h"
#endif

#pragma inline_depth(255)

extern "C" int g_turn_flags;            // bits; 2: it's one of several machines
extern "C" unsigned g_ticks_a_second;   // the ticks a second
extern "C" int g_ticks_between_messages;  // what the command 0xad sets

extern "C" int is_paused();             // whether the game is paused
extern "C" void __stdcall pause_game(int paused);
extern "C" void __stdcall FUN_00652df0(int pause);  // the same as a command does it
extern "C" int FUN_0065a900();          // the speed up, down and as it was at first, in the
extern "C" int FUN_0065a920();          // same way
extern "C" int FUN_0065a940();
extern "C" void __stdcall set_ticks_a_turn(int a);  // the command 0xac's
extern "C" void __stdcall FUN_00699610(BYTE *message, int size);    // a message sent
extern "C" int __stdcall show_message(const WCHAR *text);    // a text told
extern "C" void __stdcall colour_text_called(WideText *text, int colour);     // in a colour,
extern "C" void __stdcall name_by_race(WideText *text, int race);             // or a race's
extern "C" void __stdcall clear_player_from_level(int player);  // a player's things destroyed
extern "C" void __stdcall load_banner(ByteText *name, int colour);          // the file of a player's colour
                                        // read, by its name
extern "C" CommandType *__stdcall command_type_of(int type);    // what's known of a type
extern "C" CountedObject *__stdcall FUN_0054c2a0(unsigned number);      // an object by its number

extern "C" void __stdcall list_object_ids(IdArray *ids);        // the ids of the files it needs
extern "C" int __stdcall read_player_file_names(ByteText *name);  // a player's two files' names
extern "C" int __stdcall FUN_00494330(ByteText *name);          // (src/update.cpp)
// A record's kind of vehicle, as 0x475870 finds an object's, and its id
extern "C" unsigned __stdcall FUN_00475710(const ProductionRecord *record, int *weapon, int *b);
extern "C" void __stdcall FUN_00475970(unsigned kind, int weapon, int b, GUID *id, int first);

// What the entries' slots are set to
static CountedObject *const g_null_object_game = 0;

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
        ((ArrayElement *)elements)->deleting_destructor(0);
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
    set_vftable(objects, &HeldObjectArrayBase::vftable);
    if (objects->elements) {
        drop_objects(objects->elements, objects->count, how);
        deallocate(objects->elements);
        objects->elements = 0;
    }
    set_vftable(objects, &ArrayRoot::vftable);
    QueuedCommand *entry = CONTAINING_RECORD(objects, QueuedCommand, objects);
    if (entry->command)
        entry->command->give_up();
}

template <class How>
static __forceinline void drop_commands(QueuedCommand *elements, int count, How *how)
{
    for (; count; count--, elements++)
        drop_command(&elements->objects, how);
}

extern "C" QueuedCommandArray g_queued_commands;
extern "C" BYTE DAT_0076c02c;

extern "C" void FUN_00491d80()
{
    set_vftable(&g_queued_commands, &QueuedCommandArray::vftable);
    if (g_queued_commands.elements) {
        int count = g_queued_commands.count;
        if (count)
            drop_commands(g_queued_commands.elements, count, (DroppedByDeleting *)0);
        deallocate(g_queued_commands.elements);
        g_queued_commands.elements = 0;
    }
    set_vftable(&g_queued_commands, &ArrayRoot::vftable);
}

// An object added to an array
static __forceinline void add_object(ObjectArray *array, CountedObject *object)
{
    int index = array->count;
    array->set_size(index + 1, -1, 1);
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
    to->set_size(from->count, -1, 1);
    hold_elements(to->elements, from->elements, from->count);
}

static __forceinline void add_command(QueuedCommandArray *array, const QueuedCommand &command)
{
    int index = array->count;
    array->set_size(index + 1, -1, 1);
    QueuedCommand *to = &array->elements[index];
    hold_from(to->command, command.command);
    copy_array(&to->objects, &command.objects);
}

__forceinline int HeldCommand::same_command(CommandArgument given)
{
    UnitCommand *const &command = given.command;
    if (this->command) {
        if (!command)
            return 0;
        if (this->command->parameters[0] == command->parameters[0]
            && this->command->parameters[1] == command->parameters[1]
            && this->command->parameters[2] == command->parameters[2]
            && this->command->parameters[3] == command->parameters[3]
            && this->command->parameters[4] == command->parameters[4]
            && this->command->parameters[5] == command->parameters[5]
            && this->command->parameter == command->parameter && this->command->field_1c == command->field_1c
            && this->command->field_20 == command->field_20)
            return 1;
    }
    return 0;
}

void GameInterface::give_commands(CommandArray *commands)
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
        set_vftable(&g_queued_commands, &QueuedCommandArray::vftable);
        g_queued_commands.elements = 0;
        g_queued_commands.grow_by = 0;
        g_queued_commands.room = 0;
        g_queued_commands.count = 0;
        atexit(FUN_00491d80);
    }
    int size = g_queued_commands.count;
    if (size > 0) {
        QueuedCommand *gone = g_queued_commands.elements;
        for (int count = size; count; count--, gone++)
            gone->deleting_destructor(0);
        g_queued_commands.count = 0;
    }
    int i, count;
    for (i = 0, count = commands->count; i < count; i++) {
        int j;
        for (j = 0; j < g_queued_commands.count; j++)
            if (((HeldCommand *)g_queued_commands.at_called(j))
                    ->same_command(*(CommandArgument *)commands->FUN_004961d0(i)))
                break;
        // Through a pointer: only then does VC6 compare again here
        int *made = &g_queued_commands.count;
        if (j < *made)
            add_object(&g_queued_commands.elements[j].objects, commands->elements[i]->target_object);
        else {
            QueuedCommand command;
            start(command.command, commands->elements[i]);
            add_object(&command.objects, commands->elements[i]->target_object);
            add_command(&g_queued_commands, command);
            command.objects.destruct();
            let_go(command.command);
        }
    }
    count = commands->count;
    if (g_queued_commands.count < count) {
        for (int k = 0; k < g_queued_commands.count; k++) {
            clear(g_queued_commands.elements[k].command->target_object, g_null_object_game);
            give_command(g_queued_commands.elements[k].command,
                         (OrderArray *)&g_queued_commands.elements[k].objects);
        }
    } else
        for (int k = 0; k < count; k++)
            give_command(commands->elements[k], 0);
    size = g_queued_commands.count;
    if (size > 0) {
        drop_commands(g_queued_commands.elements, size, (Dropped *)0);
        g_queued_commands.count = 0;
    }
}

// --- the production's records -----------------------------------------------

void GameInterface::send_record_added(const ProductionRecord *record)
{
    if (!(g_turn_flags & TURNS_NETWORK)) {
        part->FUN_004c99a0(record);
        if (is_paused() && !(g_turn_flags & TURNS_NETWORK)) {
            field_338 = 0;
            pause_game(0);
        }
    } else if (sends_commands) {
        BYTE *message = 0;
        int size = encode_record(&message, record);
        if (size) {
            *message = 1;
            if (size > 0)
                FUN_00699610(message, size);
        }
    }
}

void GameInterface::send_record_changed(const ProductionRecord *record)
{
    if (!(g_turn_flags & TURNS_NETWORK)) {
        part->FUN_004c9d00(record);
        if (is_paused() && !(g_turn_flags & TURNS_NETWORK)) {
            field_338 = 0;
            pause_game(0);
        }
    } else if (sends_commands) {
        BYTE *message = 0;
        int size = encode_record(&message, record);
        if (size) {
            *message = 2;
            if (size > 0)
                FUN_00699610(message, size);
        }
    }
}

int GameInterface::encode_record(BYTE **out, const ProductionRecord *record)
{
    int size = sizeof(RecordMessage) + 256;
    if (waiting_size < size) {
        if (waiting_bytes)
            deallocate(waiting_bytes);
        waiting_size = size;
        waiting_bytes = (BYTE *)allocate_cleared(size);
    }
    RecordMessage *message = (RecordMessage *)waiting_bytes;
    *out = (BYTE *)message;
    if (!message || !g_interface)
        return 0;
    message->kind = 0;
    message->size = record->record_name.buffer->length * sizeof(WCHAR) + sizeof(RecordMessage) - 1;
    message->player = player_number(part);
    message->field_c = record->record_id;
    message->field_10 = record->product;
    message->field_14 = record->kind_flags;
    message->field_18 = record->build_ticks;
    message->field_1c = record->cost;
    message->field_20 = record->shield;
    message->field_24 = record->script_id;
    for (int i = 0; i < 4; i++) {
        message->places[i].equipment = record->places[i].equipment;
        message->places[i].entry_in_equipment = record->places[i].entry_in_equipment;
    }
    message->name_length = record->record_name.buffer->length;
    if (message->name_length)
        wcsncpy(message->name, record->record_name.buffer->text, message->name_length);
    return message->size;
}

// The first id that isn't an entry's ends it. The name's length is the
// sender's: a longer one than 255 is written past the end of the text.
void GameInterface::read_record_message(const BYTE *bytes, int size, ProductionRecord *record)
{
    const RecordMessage *message = (const RecordMessage *)bytes;
    record->record_id = message->field_c;
    record->product = message->field_10;
    record->kind_flags = message->field_14;
    record->build_ticks = message->field_18;
    record->cost = message->field_1c;
    record->shield = message->field_20;
    record->script_id = message->field_24;
    if (!is_entry(record->product))
        return;
    for (int i = 0; i < 4; i++) {
        record->places[i].equipment = message->places[i].equipment;
        record->places[i].entry_in_equipment = message->places[i].entry_in_equipment;
        if (!is_entry(record->places[i].equipment))
            return;
        if (!is_entry(record->places[i].entry_in_equipment))
            return;
    }
    if (message->name_length) {
        WCHAR name[256];
        wcsncpy(name, message->name, message->name_length);
        name[message->name_length] = 0;
        record->record_name.assign(name);
    }
}

// --- the messages -----------------------------------------------------------

void GameInterface::message_received(const BYTE *bytes, int size, int player)
{
#ifdef PORT
    if (!moon_order_is_good(bytes, size, player))
        return;
    moon_note_order(bytes, size, player);
#endif
    if (size > waiting_size) {
        if (waiting_bytes)
            deallocate(waiting_bytes);
        waiting_size = size;
        waiting_bytes = (BYTE *)allocate_cleared(size);
    }
    memcpy(waiting_bytes, bytes, size);
    BYTE *message = waiting_bytes;
    switch (*message) {
    case 0:
        command_received(message, size, player);
        break;
    case 1:
        if (g_players[player]) {
            PlayerPart *part = g_players[player]->part_in(0);
            if (part) {
                ProductionRecord record;
                record.construct();
                read_record_message(message, size, &record);
                part->FUN_004c99a0(&record);
                record.destruct_called();
            }
        }
        break;
    case 2:
        if (g_players[player]) {
            PlayerPart *part = g_players[player]->part_in(0);
            if (part) {
                ProductionRecord record;
                record.construct();
                read_record_message(message, size, &record);
                part->FUN_004c9d00(&record);
                record.destruct_called();
            }
        }
        break;
    case 3:
        player_files_received(message, size, player);
        break;
    }
}

// Whether an object is a unit
static __forceinline int is_unit(CountedObject *object)
{
    return IS_A(object, OBJECT_ACTIVE);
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
        ((ArrayElement *)element)->deleting_destructor(0);
    }
};

static __forceinline OrderArray *make_called()
{
    OrderArray *array = (OrderArray *)allocate_cleared(sizeof(OrderArray));
    return array ? array->construct_called() : 0;
}

void GameInterface::command_received(const BYTE *bytes, int size, int player)
{
    const CommandMessage *message = (const CommandMessage *)bytes;
    if (player < 0 || player >= 16 || !g_players[player])
        return;
    PlayerPart *part = g_players[player]->part_in(0);
    if (!part)
        return;
    UnitCommand *made = (UnitCommand *)allocate_command(sizeof(UnitCommand));
    UnitCommand *command = made ? made->FUN_00455a60() : 0;
    command->type = message->command_type;
    command->parameters[0] = message->parameters[0];
    command->parameters[1] = message->parameters[1];
    command->parameters[2] = message->parameters[2];
    command->parameters[3] = message->parameters[3];
    command->parameters[4] = message->parameters[4];
    command->parameters[5] = message->parameters[5];
    command->parameter = message->field_14;
    command->field_1c = message->field_18;
    command->field_20 = message->field_1c;
    if (command->type == 0x15f)
        *(TransportOrder *)command->parameters = *(const TransportOrder *)message->parameters;
    if (message->target_number) {
        hold(command->target_object, FUN_0054c2a0(message->target_number));
        if (!command->target_object) {
            release(command);
            return;
        }
    } else
        clear(command->target_object, g_null_object_game);
    if (command->type != 0x15f
        && (!is_entry(command->field_1c) || !is_entry(command->field_20))) {
        release(command);
        return;
    }
    if (message->objects_change != 1) {
        int *numbers = (int *)message->numbers;
        split_numbers(0, numbers, message->number_count);
        if (message->objects_change == 0)
            last_objects_by_player[player].set_numbers(numbers, message->number_count);
        else if (message->objects_change == 2)
            last_objects_by_player[player].add_numbers(numbers, message->number_count);
        else if (message->objects_change == 3)
            last_objects_by_player[player].remove_numbers(numbers, message->number_count);
        else if (message->objects_change == 4) {
            last_own_numbers.set_numbers(numbers, message->number_count);
            remove_all_of(message_objects, (ByDeletingToo *)0);
            const NumberBlock *given = &last_own_numbers;
            int i;
            for (i = 0; i < given->count(); i++) {
                CountedObject *object = FUN_0054c2a0(given->numbers[i]);
                if (object && is_unit(object)) {
                    if (!message_objects.array)
                        message_objects.array = (ObjectArray *)make_called();
                    add(message_objects.array, object);
                }
            }
            ListSlot none;
            none.array = 0;
            i = -1;
            while (List<ByDeleting>::next_live(message_objects.array, i)) {
                UnitCommand *room = (UnitCommand *)allocate_command(sizeof(UnitCommand));
                UnitCommand *copy = room ? room->FUN_00455be0(command) : 0;
                hold(copy->target_object, message_objects.array->elements[i]);
                part->FUN_004c9fb0(copy, &none);
                FUN_00497010((CountedObject **)&copy);
            }
            if (none.array)
                delete_object_array(&none.array);
            remove_all_of(message_objects, (Inline *)0);
            release(command);
            return;
        }
    }
    NumberBlock *numbers = &last_objects_by_player[player];
    remove_all_of(message_objects, (ByDeletingToo *)0);
    for (int i = 0; i < numbers->count(); i++) {
        CountedObject *object = FUN_0054c2a0(numbers->numbers[i]);
        if (object && is_unit(object)) {
            if (!message_objects.array)
                message_objects.array = (ObjectArray *)new_array((OrderArray *)0);
            add(message_objects.array, object);
        }
    }
    carry_out_command(part, command, &message_objects, player);
    remove_all_of(message_objects, (Inline *)0);
    if (part == this->part) {
        CommandType *type = command_type_of(command->type);
        if (type && type->target_kind == 1)
            field_284 = 1;
    }
    release(command);
}

// What the players are told when one pauses, changes the speed or leaves:
// the format, the text made of it, and the player's name
STATIC_TEXT(g_net_message_pause_on_text, destruct_net_message_pause_on_text)
STATIC_TEXT(g_pausing_player_text, destruct_pausing_player_text)
STATIC_TEXT(g_pausing_player_name, destruct_pausing_player_name)
STATIC_TEXT(g_net_message_speed_up_text, destruct_net_message_speed_up_text)
STATIC_TEXT(g_speeding_player_text, destruct_speeding_player_text)
STATIC_TEXT(g_speeding_player_name, destruct_speeding_player_name)
STATIC_TEXT(g_net_message_speed_down_text, destruct_net_message_speed_down_text)
STATIC_TEXT(g_slowing_player_text, destruct_slowing_player_text)
STATIC_TEXT(g_slowing_player_name, destruct_slowing_player_name)
STATIC_TEXT(g_net_message_speed_default_text, destruct_net_message_speed_default_text)
STATIC_TEXT(g_usual_speed_player_text, destruct_usual_speed_player_text)
STATIC_TEXT(g_usual_speed_player_name, destruct_usual_speed_player_name)
STATIC_TEXT(g_leaving_player_name, destruct_leaving_player_name)
STATIC_TEXT(g_network_player_x_has_left_text, destruct_network_player_x_has_left_text)
STATIC_TEXT(g_leaving_player_text, destruct_leaving_player_text)
extern "C" BYTE g_carry_out_command_statics;
extern "C" BYTE g_carry_out_command_statics_2;

#define TELL(format, text_, name, player, colour)                               \
    player->copy_name(&name);                                                   \
    name_by_race(&name, player->race);                                          \
    colour_text_called(&name, colour);                                          \
    format_wide(&text_, format.buffer->text, name.buffer->text);               \
    show_message(text_.buffer->text);

void GameInterface::carry_out_command(PlayerPart *part, UnitCommand *command,
                                      ListSlot *objects, int player)
{
    switch (command->type) {
    case COMMAND_PAUSE:
        FUN_00652df0(command->parameters[0]);
        resume_or_refresh(0);
        if (command->parameters[0]) {
            START_STATIC(g_net_message_pause_on_text, g_carry_out_command_statics, 1,
                         destruct_net_message_pause_on_text)
            START_STATIC(g_pausing_player_text, g_carry_out_command_statics, 2, destruct_pausing_player_text)
            START_STATIC(g_pausing_player_name, g_carry_out_command_statics, 4, destruct_pausing_player_name)
            if (!g_net_message_pause_on_text.buffer->length)
                look_up_text(&g_net_message_pause_on_text, "translateNetMessagePauseOn");
            TELL(g_net_message_pause_on_text, g_pausing_player_text, g_pausing_player_name, part->player,
                 part->player->colour)
        }
        break;
    case COMMAND_INCREASE_SPEED: {
        int most = g_ticks_a_second >= 50;
        FUN_0065a900();
        START_STATIC(g_net_message_speed_up_text, g_carry_out_command_statics, 8,
                     destruct_net_message_speed_up_text)
        START_STATIC(g_speeding_player_text, g_carry_out_command_statics, 0x10, destruct_speeding_player_text)
        START_STATIC(g_speeding_player_name, g_carry_out_command_statics, 0x20, destruct_speeding_player_name)
        if (!g_net_message_speed_up_text.buffer->length)
            look_up_text(&g_net_message_speed_up_text, "translateNetMessageSpeedUp");
        if (!most) {
            TELL(g_net_message_speed_up_text, g_speeding_player_text, g_speeding_player_name, part->player,
                 part->player->colour)
        }
        break;
    }
    case COMMAND_DECREASE_SPEED: {
        int least = g_ticks_a_second <= 5;
        FUN_0065a920();
        START_STATIC(g_net_message_speed_down_text, g_carry_out_command_statics, 0x40,
                     destruct_net_message_speed_down_text)
        START_STATIC(g_slowing_player_text, g_carry_out_command_statics, 0x80, destruct_slowing_player_text)
        START_STATIC(g_slowing_player_name, g_carry_out_command_statics_2, 1, destruct_slowing_player_name)
        if (!g_net_message_speed_down_text.buffer->length)
            look_up_text(&g_net_message_speed_down_text, "translateNetMessageSpeedDown");
        if (!least) {
            TELL(g_net_message_speed_down_text, g_slowing_player_text, g_slowing_player_name, part->player,
                 part->player->colour)
        }
        break;
    }
    case COMMAND_DEFAULT_SPEED: {
        int same = g_ticks_a_second == 20;
        FUN_0065a940();
        START_STATIC(g_net_message_speed_default_text, g_carry_out_command_statics_2, 2,
                     destruct_net_message_speed_default_text)
        START_STATIC(g_usual_speed_player_text, g_carry_out_command_statics_2, 4,
                     destruct_usual_speed_player_text)
        START_STATIC(g_usual_speed_player_name, g_carry_out_command_statics_2, 8,
                     destruct_usual_speed_player_name)
        if (!g_net_message_speed_default_text.buffer->length)
            look_up_text(&g_net_message_speed_default_text, "translateNetMessageSpeedDefault");
        if (!same) {
            TELL(g_net_message_speed_default_text, g_usual_speed_player_text, g_usual_speed_player_name,
                 part->player, part->player->colour)
        }
        break;
    }
    case 0xac:
        set_ticks_a_turn(command->parameter);
        break;
    case 0xad:
        g_ticks_between_messages = command->parameter;
        break;
    case 0xae:
        if (command->parameters[0] < 16) {
            if (g_players[command->parameters[0]]) {
                START_STATIC(g_leaving_player_name, g_carry_out_command_statics_2, 0x10,
                             destruct_leaving_player_name)
                START_STATIC(g_network_player_x_has_left_text, g_carry_out_command_statics_2, 0x20,
                             destruct_network_player_x_has_left_text)
                START_STATIC(g_leaving_player_text, g_carry_out_command_statics_2, 0x40,
                             destruct_leaving_player_text)
                if (!g_network_player_x_has_left_text.buffer->length)
                    look_up_text(&g_network_player_x_has_left_text, "translateNetworkPlayerXHasLeft");
                TELL(g_network_player_x_has_left_text, g_leaving_player_text, g_leaving_player_name,
                     g_players[command->parameters[0]],
                     g_players[command->parameters[0]]->colour)
            }
            files_by_player[command->parameters[0]].is_awaited = 0;
            if (!sends_commands) {
                for (int i = 0; i < 16; i++)
                    if (files_by_player[i].is_awaited && !files_by_player[i].has_come)
                        goto missing;
                sends_commands = 1;
            }
        missing:
            clear_player_from_level(command->parameters[0]);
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
    ids->set_size(index + 1, -1, 1);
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
void GameInterface::player_files_received(const BYTE *bytes, int size, int player)
{
    const PlayerFilesMessage *message = (const PlayerFilesMessage *)bytes;
    files_by_player[player].has_come = 1;
    GUID *first = &files_by_player[player].first_id;
    *first = message->first_id;
    GUID *second = &files_by_player[player].second_id;
    *second = message->second_id;
    IdArray *files = &files_by_player[player].file_ids;
    if (files->count > 0)
        files->count = 0;
    for (int i = 0; i < message->id_count; i++) {
        add_id(files, message->ids[i]);
    }
    if (!is_none(first) && has_file(first)) {
        give_first(player, first);
        if (is_none(second))
            give_second(player, first);
    }
    if (!is_none(second) && has_file(second))
        give_second(player, second);
    for (int j = 0; j < 16; j++)
        if (files_by_player[j].is_awaited && !files_by_player[j].has_come)
            return;
    sends_commands = 1;
}

// Nothing: the first game read the size and put it nowhere
void GameInterface::FUN_00494000(IdArray *ids, WideTextArrayInUse *names)
{
}

void GameInterface::FUN_00494020(IdArray *ids, ByteTextArrayInUse *names, NumberArray *kinds)
{
    if (g_turn_flags & TURNS_NETWORK)
        *(volatile int *)&ids = ids->count;
}

// The ids of all the files a player sends: what list_object_ids finds, and its two
extern "C" void __stdcall find_sent_file_ids(IdArray *ids)
{
    ByteText name;
    name.init();
    if (ids->count > 0)
        ids->count = 0;
    list_object_ids(ids);
    if (read_player_file_names(&name)) {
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
