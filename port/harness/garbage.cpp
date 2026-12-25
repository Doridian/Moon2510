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
extern "C" int __stdcall FUN_00699610(BYTE *message, int size);     // an order given here
bool moon_order_is_good(const BYTE *order, int size, int player);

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
    message->field_14 = chance(2) ? chance(60) : silly();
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
        message->field_c = record.record_id;
        message->field_10 = record.product;
        message->field_14 = record.kind_flags;
        message->field_20 = record.shield;
        for (int i = 0; i < 4; i++) {
            message->places[i].equipment = record.places[i].equipment;
            message->places[i].entry_in_equipment = record.places[i].entry_in_equipment;
        }
    } else {
        message->field_10 = some_entry();
        for (RecordMessage::Place &place : message->places)
            place.equipment = place.entry_in_equipment = -1;
    }
    for (int left = chance(4); left; left--) {
        int *places = &message->places[0].equipment;
        switch (chance(6)) {
        case 0: message->field_c = silly(); break;
        case 1: message->field_10 = some_entry(); break;
        case 2: message->field_14 = silly(); break;
        case 3: message->field_20 = silly(); break;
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
                command->parameters[5], command->field_14, command->field_18, command->field_1c,
                command->target_number, command->objects_change, command->number_count);
        say(said);
        BYTE *exact = (BYTE *)malloc(size);
        memcpy(exact, bytes, size);
        FUN_00699610(exact, size);
        free(exact);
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
    if (!last)
        g_chance = atoi(seed);
    last = g_world_tick;
    for (int left = 4; left; left--)
        give_garbage();
}
