// Orders that nobody would give, in a network game (tools/netplay.py --garbage):
//
//   MOON_NET_GARBAGE=SEED  each world tick a few orders go to all through the turns
//                      as this program's player's: real ones' shapes with numbers
//                      that make sense or don't, and bytes by chance. What's
//                      wrong has to be refused by all programs alike
//                      (port/runtime/ordercheck.cpp), and the rest carried out by all
//                      alike, without a fault. Left out are pauses and "a player has
//                      left", which would end the test
#include <windows.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../runtime/received.h"
#include "../../src/turnflags.h"
#include "../../src/command.h"
#include "../../src/commandnumbers.h"
#include "../../src/game.h"
#include "../../src/params.h"
#include "../../src/research.h"
#include "../../src/state.h"
#include "../../hook/trace.h"
#include "../../hook/world.h"

extern "C" DWORD g_turn_flags;
extern "C" unsigned g_world_tick;
extern "C" int __stdcall queue_order(BYTE *message, int size);      // an order given here

static unsigned g_chance;
static int chance(int count)
{
    g_chance = g_chance * 1103515245 + 12345;
    return (int)((g_chance >> 8 & 0x7fffff) % (unsigned)count);
}

static int silly()
{
    static const int numbers[] = {-1, 0, 1, 2, 3, 4, 7, 15, 16, 17, 255, 256, 0x7fff, 0x8000, 0xffff, 0x10000, 0x7fffffff,
                                  (int)0x80000000, -2, -0x10000, 0xf0000, 0x7fff0000};
    return chance(4) ? numbers[chance(sizeof numbers / sizeof *numbers)] : chance(0x7fffff) * 517;
}

static int some_entry()
{
    if (!chance(8))
        return silly();
    int group = chance(g_parameters.groups.count);
    int count = g_parameters.groups.elements[group].entry_count;
    return group << 16 | (count ? chance(count) : 0);
}

static int some_object()
{
    static WORD cells[GRID_WIDTH * GRID_WIDTH];
    int count = grid_cells(cells);
    for (int tries = 0; tries < 200 && count; tries++) {
        const CellArray *cell = grid_cell(cells[chance(count)]);
        if (!cell || !cell->count)
            continue;
        GridObject *object = (GridObject *)cell->elements[chance(cell->count)];
        if (object && object->flags & 1 && is_unit(object))
            return static_cast<CActive *>(static_cast<CountedObject *>(object))->object_number;
    }
    return silly();
}

static int make_command_bytes(BYTE *bytes)
{
    const int most = 40;
    CommandMessage *message = (CommandMessage *)bytes;
    int count = chance(3) ? chance(6) : chance(most);
    message->command_type = (WORD)(chance(12) ? chance(3) ? 1 + chance(0x170) : 0x151 + chance(0x15) : silly());
    if (message->command_type == COMMAND_PAUSE || message->command_type == 0xae)
        message->command_type = COMMAND_MOVE;
    int size = message->size = offsetof(CommandMessage, numbers) + count * 4;
    for (BYTE &value : message->parameters)
        value = (BYTE)(chance(3) ? chance(4) : chance(256));
    if (!chance(3))                     // tiles on the map
        message->parameters[2] = (BYTE)chance(2);
    message->parameter = chance(2) ? chance(60) : silly();
    message->field_18 = chance(4) ? some_entry() : -1;
    message->field_1c = chance(4) ? some_entry() : -1;
    message->target_number = chance(2) ? some_object() : 0;
    message->objects_change = (BYTE)(chance(10) ? chance(5) : chance(256));
    message->number_count = (WORD)(chance(20) ? count : silly());
    // (their low words before their high ones)
    for (int i = 0; i < count; i++) {
        int number = chance(8) ? some_object() : silly();
        ((WORD *)message->numbers)[i] = (WORD)number;
        ((WORD *)message->numbers)[count + i] = (WORD)(number >> 16);
    }
    return size;
}

static int make_record_bytes(BYTE *bytes)
{
    RecordMessage *message = (RecordMessage *)bytes;
    message->kind = (BYTE)(1 + chance(2));
    PlayerResearch *research = g_interface->part->player->research;
    const ProductionRecordArray &list = research->records[chance(3)];
    if (list.count && chance(4)) {
        const ProductionRecord &record = list.elements[chance(list.count)];
        message->record_id = record.record_id;
        message->product = record.product;
        message->kind_flags = record.kind_flags;
        message->shield = record.shield;
        for (int i = 0; i < 4; i++) {
            message->places[i].equipment = record.places[i].equipment;
            message->places[i].entry_in_equipment = record.places[i].entry_in_equipment;
        }
    } else {
        message->product = some_entry();
        for (RecordMessage::Place &place : message->places)
            place.equipment = place.entry_in_equipment = -1;
    }
    for (int left = chance(4); left; left--) {
        int *places = &message->places[0].equipment;
        switch (chance(6)) {
        case 0: message->record_id = silly(); break;
        case 1: message->product = some_entry(); break;
        case 2: message->kind_flags = silly(); break;
        case 3: message->shield = silly(); break;
        default: places[chance(8)] = some_entry();
        }
    }
    message->name_length = chance(10) ? chance(30) : silly();
    int length = min(max(message->name_length, 0), 600);
    for (int i = 0; i < length; i++)
        message->name[i] = (WCHAR)(chance(10) ? 'a' + chance(26) : chance(0x10000));
    return message->size = (int)offsetof(RecordMessage, name) + length * 2;
}

static int make_files_bytes(BYTE *bytes)
{
    PlayerFilesMessage *message = (PlayerFilesMessage *)bytes;
    message->kind = 3;
    message->id_count = chance(4) ? chance(8) : silly();
    return (int)offsetof(PlayerFilesMessage, ids) + min(max(message->id_count, 0), 100) * 16;
}

static void give(const BYTE *bytes, int size)
{
    BYTE *exact = (BYTE *)malloc(size);     // a block of its own, for the sanitizer
    memcpy(exact, bytes, size);
    queue_order(exact, size);
    free(exact);
}

// The orders that have ended a program, each before it was refused: given first, and all
// must be refused. Entries are looked for, as the parameters say which there are
static void give_known_bad()
{
    static const unsigned EVERY = 0x10000;
    int with_shield = -1, without = -1, building = -1, no_carrier = -1;
    for (int group = 0; group < g_parameters.groups.count; group++)
        for (int i = 0; i < g_parameters.groups.elements[group].entry_count; i++) {
            int id = group * EVERY + i;
            const ParameterEntry *entry = g_parameters.entry_by_id(id);
            int type = g_parameters.groups.elements[group].entry_type;
            if (type == 4)
                building = id;
            if (type == 4 && entry->value_count > 50 && (int)entry->values[50].word == -1)
                no_carrier = id;
            if (type == 1 && entry->value_count > 25 && (int)entry->values[25].word == -1)
                without = id;
            else if (type == 1 && entry->value_count > 25 && entry->values[25].word >= EVERY)
                with_shield = id;
        }
    struct Bad { const char *what; int product, shield, part, in_part; };
    const Bad records[] = {
        {"a shield's number past its group's (PlayerResearch::add_up_costs)", with_shield, 0x7000, -1, -1},
        {"a shield where the product takes none (the same)", without, 1, -1, -1},
        {"a shield that leads to another group (the same)", with_shield, -2, -1, -1},
        {"a building as a product (the same)", building, 0, -1, -1},
        {"a product as its own equipment (the same)", with_shield, -1, with_shield, -1},
        {"a negative entry (is_entry, src/received.cpp)", with_shield, -1, -5 * (int)EVERY, -1},
    };
    int player = g_interface->part->player->number_in_game;
    auto tell = [&](const char *what, const BYTE *bytes, int size) {
        char said[200];
        const char *wrong = moon_wrong_in_order(bytes, size, player);
        snprintf(said, sizeof said, "known bad order, %s: %s\n", wrong ? wrong : "LET THROUGH", what);
        say(said);
        give(bytes, size);
    };
    for (const Bad &bad : records) {
        if (bad.product == -1)
            continue;
        RecordMessage message = {};
        message.kind = 1;
        message.size = (int)offsetof(RecordMessage, name);
        message.product = bad.product;
        message.shield = bad.shield;
        for (int i = 0; i < 4; i++) {
            message.places[i].equipment = i ? -1 : bad.part;
            message.places[i].entry_in_equipment = i ? -1 : bad.in_part;
        }
        tell(bad.what, (const BYTE *)&message, message.size);
    }
    CommandMessage command = {};
    command.size = (int)offsetof(CommandMessage, numbers);
    command.command_type = COMMAND_MOVE;
    command.objects_change = 1;
    command.field_18 = -5 * (int)EVERY;
    command.field_1c = -1;
    tell("a negative entry in a command (GameInterface::command_received)", (const BYTE *)&command, command.size);
    command.command_type = COMMAND_BUILD_FROM_ORBIT;
    command.field_18 = no_carrier;
    if (no_carrier != -1)
        tell("a building that no carrier brings (OrderedVehicle::construct)", (const BYTE *)&command, command.size);
    command.field_18 = -1;
    command.command_type = COMMAND_PRODUCE;
    command.parameters[0] = 1;
    command.parameter = 0x7ffffff0;
    tell("a record there isn't (a factory stops for good)", (const BYTE *)&command, command.size);
}

static void give_garbage()
{
    BYTE *bytes = (BYTE *)calloc(1, 4096);
    int kind = chance(20);
    int size = kind < 14 ? make_command_bytes(bytes) : kind < 18 ? make_record_bytes(bytes)
        : kind == 18 ? make_files_bytes(bytes) : 1 + chance(200);
    if (kind == 19)
        for (int i = 0; i < size; i++)
            bytes[i] = (BYTE)chance(256);
    else if (!chance(10))
        size = 1 + chance(size);
    else if (!chance(10))
        bytes[chance(size)] = (BYTE)chance(256);
    WORD type;
    memcpy(&type, bytes + offsetof(CommandMessage, command_type), 2);
    if (bytes[0] || type != COMMAND_PAUSE && type != 0xae) {
        // What was the last one, if it ends badly
        bool good = moon_order_is_good(bytes, size, g_interface->part->player->number_in_game);
        char said[160];
        const CommandMessage *command = (const CommandMessage *)bytes;
        sprintf(said, "%u: garbage %d, type %#x, %d bytes, %s: %d %d %d %d %d %d, %#x %#x %#x to %d, %d of %d\n",
                g_world_tick, bytes[0], type, size, good ? "good" : "refused", command->parameters[0],
                command->parameters[1], command->parameters[2], command->parameters[3], command->parameters[4],
                command->parameters[5], command->parameter, command->field_18, command->field_1c,
                command->target_number, command->objects_change, command->number_count);
        say(said);
        give(bytes, size);
    }
    free(bytes);
}

// Each frame, on the main thread
void garbage_frame()
{
    static const char *seed = getenv("MOON_NET_GARBAGE");
    static unsigned last;
    if (!seed || !(g_turn_flags & TURNS_RUNNING) || !g_interface || !g_interface->part || g_world_tick == last)
        return;
    if (!last) {
        g_chance = atoi(seed);
        give_known_bad();
    }
    last = g_world_tick;
    for (int left = 4; left; left--)
        give_garbage();
}
