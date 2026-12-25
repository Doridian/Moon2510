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
#include <mutex>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "../../hook/trace.h"
#include "../runtime/received.h"
#include "../../src/building.h"
#include "../../src/game.h"
#include "../../src/player.h"
#include "../../src/transport.h"
#include "../../src/turnflags.h"
#include "../../src/unit.h"

extern "C" int g_turn_flags;
extern "C" unsigned g_world_tick;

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
    int sort = *whose == 'i' ? 0 : *whose == 'u' ? 1 : 2;
    const char *wrong = moon_wrong_in_order(message, size, player);
    if (!wrong && is_known[sort][type & 0xffff])
        return;
    is_known[sort][type & 0xffff] = true;
    const CommandMessage *command = (const CommandMessage *)message;
    if (*message == 0)
        snprintf(line, sizeof line, "order %s: %s, type %#x, tick %u, player %d: %d %d %d %d %d %d, %#x %#x %#x%s%s\n",
                 wrong ? "REFUSED" : "good", whose, type, g_world_tick, player, command->parameters[0], command->parameters[1],
                 command->parameters[2], command->parameters[3], command->parameters[4], command->parameters[5],
                 command->field_14, command->field_18, command->field_1c, wrong ? ": " : "",
                 wrong ? wrong : "");
    else
        snprintf(line, sizeof line, "order %s: %s, record, tick %u, player %d%s%s\n", wrong ? "REFUSED" : "good", whose,
                 g_world_tick, player, wrong ? ": " : "", wrong ? wrong : "");
    say(line);
}

static std::mutex g_encoding;           // the interface's thread and the world's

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


// Each a member function, so that it's called as the one it stands for
struct WrappedPart : PlayerPart {
    void added(const ProductionRecord *record) asm("__wrap__ZN10PlayerPart12FUN_004c99a0EPK16ProductionRecord");
    void real_added(const ProductionRecord *record) asm("__real__ZN10PlayerPart12FUN_004c99a0EPK16ProductionRecord");
    void changed(const ProductionRecord *record) asm("__wrap__ZN10PlayerPart12FUN_004c9d00EPK16ProductionRecord");
    void real_changed(const ProductionRecord *record) asm("__real__ZN10PlayerPart12FUN_004c9d00EPK16ProductionRecord");
    void given(UnitCommand *command, ListSlot *objects) asm("__wrap__ZN10PlayerPart12FUN_004c9fb0EP11UnitCommandP8ListSlot");
    void real_given(UnitCommand *command, ListSlot *objects) asm("__real__ZN10PlayerPart12FUN_004c9fb0EP11UnitCommandP8ListSlot");
};
void WrappedPart::added(const ProductionRecord *record)
{
    check_record(record, player_number, 1);
    real_added(record);
}
void WrappedPart::changed(const ProductionRecord *record)
{
    check_record(record, player_number, 2);
    real_changed(record);
}
void WrappedPart::given(UnitCommand *command, ListSlot *objects)
{
    check_command("interface", command, player_number);
    real_given(command, objects);
}

struct WrappedScriptedUnit : ScriptedUnit {
    int given(UnitCommand *command) asm("__wrap__ZN12ScriptedUnit16own_give_commandEP11UnitCommand");
    int real_given(UnitCommand *command) asm("__real__ZN12ScriptedUnit16own_give_commandEP11UnitCommand");
};
int WrappedScriptedUnit::given(UnitCommand *command)
{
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
    if (owner_part)
        check_command("unit", command, owner_part->player_number);
    return real_given(command);
}
