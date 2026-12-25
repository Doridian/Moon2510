// The orders of any game put through the check of what other machines send
// (port/runtime/ordercheck.cpp), which mustn't refuse one that the game gives:
//
//   MOON_CHECK_ORDERS=1  each command and record that a player's interface gives, and each
//                      command that a unit gets from a computer player, a script or the
//                      harness, is made the message that a network game would send, by
//                      the game's own code, and checked. Told in the harness's log: the
//                      first of each sort, and all that are refused
//
// tools/port_replay.py plays recorded games with it. The linker's --wrap sends
// the calls and the vtables' slots here.
#include <initializer_list>
#include <mutex>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "../../hook/trace.h"
#include "../runtime/received.h"
#include "../../src/building.h"
#include "../../src/command.h"
#include "../../src/commandnumbers.h"
#include "../../src/game.h"
#include "../../src/params.h"
#include "../../src/race.h"
#include "../../src/player.h"
#include "../../src/research.h"
#include "../../src/transport.h"
#include "../../src/turnflags.h"
#include "../../src/unit.h"

extern "C" int g_turn_flags;
extern "C" unsigned g_world_tick;
extern "C" CommandType *__stdcall command_type_of(int type);

// Once: the types that the check has never heard of
static void tell_unknown_types()
{
    static bool is_told;
    if (is_told)
        return;
    is_told = true;
    for (int type = 0; type < 0x200; type++) {
        char line[60];
        CommandMessage message = {};
        message.command_type = type;
        message.field_18 = message.field_1c = -1;
        const char *wrong = moon_wrong_in_order((const BYTE *)&message, sizeof message, g_interface->part->player_number);
        snprintf(line, sizeof line, "order unknown: %#x\n", type);
        if (wrong && !strcmp(wrong, "no such type"))
            say(line);
    }
}

static bool is_checked()
{
    static const bool asked = getenv("MOON_CHECK_ORDERS");
    return asked && !(g_turn_flags & TURNS_NETWORK) && g_interface && g_interface->part;
}

static void check(const char *whose, const BYTE *message, int size, int player, int type)
{
    static bool is_known[4][0x10000];
    char line[200];
    tell_unknown_types();
    int sort = *whose == 'i' ? 0 : *whose == 'u' ? 1 : *whose == 'm' ? 2 : 3;
    const char *wrong = moon_wrong_in_order(message, size, player);
    if (!wrong && is_known[sort][type & 0xffff])
        return;
    is_known[sort][type & 0xffff] = true;
    const CommandMessage *command = (const CommandMessage *)message;
    if (*message == 0)
        snprintf(line, sizeof line, "order %s: %s, type %#x, tick %u, player %d: %d %d %d %d %d %d, %#x %#x %#x%s%s\n",
                 wrong ? "REFUSED" : "good", whose, type, g_world_tick, player, command->parameters[0], command->parameters[1],
                 command->parameters[2], command->parameters[3], command->parameters[4], command->parameters[5],
                 command->parameter, command->field_18, command->field_1c, wrong ? ": " : "",
                 wrong ? wrong : "");
    else
        snprintf(line, sizeof line, "order %s: %s, record, tick %u, player %d%s%s\n", wrong ? "REFUSED" : "good", whose,
                 g_world_tick, player, wrong ? ": " : "", wrong ? wrong : "");
    say(line);
}

static std::mutex g_encoding;           // the interface's thread and the world's

static bool goes_on();
static void check_command(const char *whose, UnitCommand *command, int player)
{
    static OrderArray none;
    if (!is_checked() || !command)
        return;
    std::lock_guard<std::mutex> lock(g_encoding);
    BYTE *message = 0;
    int size = g_interface->encode_command(&message, command, &none);
    if (size > 0)
        check(whose, message, size, player, command->type);
}

static void check_record(const ProductionRecord *record, int player, BYTE kind)
{
    if (!is_checked())
        return;
    std::lock_guard<std::mutex> lock(g_encoding);
    BYTE *message = 0;
    int size = g_interface->encode_record(&message, record);
    if (size > 0) {
        *message = kind;
        check("record", message, size, player, kind);
    }
}

// Once: each kind of order that few games have, with what this player has. Those of the interface's
// own functions are given by these, but not carried out. The rest are what the callers put
// together: the construction dialog (src/designparts.cpp), the mouse (src/selection.cpp)
static thread_local bool g_only_checked;

static void check_like(int type, int place, int entry, int upper, int number, const BYTE *parameters)
{
    UnitCommand *command = make_command(type);
    command->entry = entry;
    command->second_entry = upper;
    command->parameter = number;
    memcpy(command->parameters, parameters, sizeof command->parameters);
    if (place)
        command->parameters[1] = place;
    check_command("made", command, g_interface->part->player_number);
    command->give_up();
}

static void check_each_kind()
{
    GameInterface *game = g_interface;
    PlayerPart *part = game->part;
    PlayerResearch *research = part->player->research;
    const SortedNumberArray &buildings = research->building_entries;
    const int offered = game->offer_ticks_left, sent = game->field_288;
    g_only_checked = true;
    for (int item = 0; item < g_parameters.items.count; item++) {
        game->give_research_command(item);
        game->give_research_out_command(item);
        game->give_research_hold_command(item);
    }
    for (int list = 0; list < 3; list++)
        for (int i = 0; i < research->records[list].count; i++) {
            const ProductionRecord *record = &research->records[list].elements[i];
            game->give_produce_command(record->record_id, 1);
            game->give_produce_command(record->record_id, 0);
            game->move_design(record->record_id, i);
            game->remove_design(record->record_id);
            game->send_record_added(record);
            game->send_record_changed(record);
        }
    for (int player = 0; player < 16; player++)
        if (g_players[player] && player != part->player_number) {
            game->offer_alliance(player);
            game->make_neutral(player);
            game->make_enemy(player);
            game->answer_alliance_offer(player, 0);
            game->answer_alliance_offer(player, 1);
            game->give_units_to(player);
            game->give_money_to(player, 1000);
        }
    if (part->player->race == RACE_LC)
        for (int i = 0; i < buildings.count; i++) {
            const BYTE place[6] = {20, 20, 0, 1, 24, 0}, area[6] = {20, 20, 0, 24, 24, 0};
            game->take_back_order(buildings.elements[i]);
            check_like(COMMAND_BUILD_FROM_ORBIT, 0, buildings.elements[i], -1, 0, place);
            check_like(0x161, 0, buildings.elements[i], -1, 0, area);
        }
    for (int type = 0x163; type <= 0x165; type++)
        for (BYTE on = 0; on < 2; on++) {
            const BYTE first[6] = {on};
            check_like(type, 0, -1, -1, 0, first);
        }
    for (int type : {(int)COMMAND_PAUSE, 0xa9, 0xaa, 0xab, 0xac, 0xad})
        check_like(type, 0, -1, -1, 50, (const BYTE *)"\1\0\0\0\0");
    game->give_record_command();
    game->give_record_end_command();
    game->give_quick_record_command();
    game->give_quick_record_end_command();
    game->give_repeat_command();
    game->give_carry_out_command();
    // A building's shield and what's on it: every weapon and all other equipment the player has
    // (list 5 has the shots)
    for (int shield = -1; shield < 10; shield++)
        check_like(0x158, 0, -1, -1, shield, (const BYTE *)"\0\0\0\0\0");
    for (int list = 3; list <= 4; list++) {
        const SortedNumberArray &entries = research->best_entries[list];
        for (int i = 0; i < entries.count; i++) {
            check_like(0x157, i % 4, entries.elements[i], -1, 0, (const BYTE *)"\1\0\0\0\0");
            check_like(0x157, i % 4, entries.elements[i], -1, 0, (const BYTE *)"\2\0\0\0\0");
            check_like(0x157, i % 4, entries.elements[i], entries.elements[0], 0, (const BYTE *)"\3\0\0\0\0");
        }
    }
    check_like(0x157, 3, -1, -1, 0, (const BYTE *)"\0\0\0\0\0");
    check_like(0x157, 3, -1, -1, 0, (const BYTE *)"\2\0\0\0\0");
    // Whatever the mouse gives: its type, a place, and a building for a builder
    for (int type = COMMAND_STOP; type < COMMAND_CREATE_PLATOON; type++) {
        const CommandType *known = command_type_of(type);
        for (int layer = 0; known && layer < 2; layer++) {
            BYTE place[6] = {20, 30, (BYTE)layer, 24, 31, (BYTE)layer};
            if (known->target_kind != 5)
                check_like(type, 0, -1, -1, 0, place);
            for (int i = 0; known->target_kind == 5 && i < buildings.count * 4; i++) {
                place[3] = i % 4;
                check_like(type, 0, buildings.elements[i / 4], -1, 0, place);
            }
        }
    }
    game->offer_ticks_left = offered;
    game->field_288 = sent;
    g_only_checked = false;
}

static bool goes_on()
{
    static bool begun;
    if (!begun && is_checked()) {
        begun = true;
        check_each_kind();
    }
    return !g_only_checked;
}

// What arrives at a player's part from the interface (netgame.cpp has the wraps): whether it goes on
bool check_arrived(PlayerPart *part, UnitCommand *command)
{
    check_command(g_only_checked ? "made" : "interface", command, part->player_number);
    return goes_on();
}
bool check_arrived(PlayerPart *part, const ProductionRecord *record, int is_changed)
{
    check_record(record, part->player_number, is_changed ? 2 : 1);
    return goes_on();
}

// Each a member function, so that it's called as the one it stands for
struct WrappedScriptedUnit : ScriptedUnit {
    int given(UnitCommand *command) asm("__wrap__ZN12ScriptedUnit16own_give_commandEP11UnitCommand");
    int real_given(UnitCommand *command) asm("__real__ZN12ScriptedUnit16own_give_commandEP11UnitCommand");
};
int WrappedScriptedUnit::given(UnitCommand *command)
{
    goes_on();
    if (owner_part)
        check_command("unit", command, owner_part->player_number);
    return real_given(command);
}

struct WrappedBuilding : Building {
    int given(UnitCommand *command) asm("__wrap__ZN8Building16own_give_commandEP11UnitCommand");
    int real_given(UnitCommand *command) asm("__real__ZN8Building16own_give_commandEP11UnitCommand");
};
int WrappedBuilding::given(UnitCommand *command)
{
    goes_on();
    if (owner_part)
        check_command("unit", command, owner_part->player_number);
    return real_given(command);
}

struct WrappedUnitList : UnitList {
    int given(UnitCommand *command) asm("__wrap__ZN8UnitList16own_give_commandEP11UnitCommand");
    int real_given(UnitCommand *command) asm("__real__ZN8UnitList16own_give_commandEP11UnitCommand");
};
int WrappedUnitList::given(UnitCommand *command)
{
    goes_on();
    if (owner_part)
        check_command("unit", command, owner_part->player_number);
    return real_given(command);
}

struct WrappedTransport : Transport {
    int given(UnitCommand *command) asm("__wrap__ZN9Transport16own_give_commandEP11UnitCommand");
    int real_given(UnitCommand *command) asm("__real__ZN9Transport16own_give_commandEP11UnitCommand");
};
int WrappedTransport::given(UnitCommand *command)
{
    goes_on();
    if (owner_part)
        check_command("unit", command, owner_part->player_number);
    return real_given(command);
}
