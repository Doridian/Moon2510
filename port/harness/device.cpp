// What's on a building's weapon taken off alone, as the construction dialog does it, which
// no recorded game has (docs/NETPLAY.md, "What's checked"):
//
//   MOON_TAKE_OFF=TICK  from that tick on every building with a place for weapons gets
//                       one with something on it, and once it has it only that is taken
//                       off, by an order like the dialog's. Told in the harness's log.
//   MOON_TAKE_OFF_AT_ONCE=1  none of the buildings has a mount that turns round for that
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "../../hook/trace.h"
#include "../runtime/received.h"
#include "../../src/building.h"
#include "../../src/command.h"
#include "../../src/effects.h"
#include "../../src/game.h"
#include "../../src/params.h"
#include "../../src/player.h"
#include "../../src/unit.h"

extern "C" int __stdcall masks_match(unsigned a, unsigned b);

enum { PLACES = 4, PLACE_MASK = 0x6c / 4, FITS = 0x3c / 4, TAKES = 0x40 / 4 };  // values of entries
enum { CHANGES = 0xb8 / 4, ITS_CHANGES = 0xc0 / 4 };     // (Building::FUN_0042ff30)
enum { WEAPON_KIND = 0x102, UPPER = 2, BOTH = 3, NOTHING = -1, MANY = 40 };

struct Tried {
    Building *building;
    int player, place, weapon, step;
};

static void order(const Tried &one, BYTE parts, int entry, int upper)
{
    CommandMessage message = {};        // through the check of what other machines send, too
    message.command_type = 0x157;
    message.parameters[0] = parts;
    message.parameters[1] = (BYTE)one.place;
    message.field_18 = entry;
    message.field_1c = upper;
    const char *wrong = moon_wrong_in_order((const BYTE *)&message, sizeof message, one.player);
    if (wrong) {
        say("device: REFUSED: ");
        say(wrong);
        say("\n");
        return;
    }
    UnitCommand *command = make_command(0x157);
    command->parameters[0] = parts;
    command->parameters[1] = (BYTE)one.place;
    command->entry = entry;
    command->second_entry = upper;
    command->target_object = one.building;
    ++one.building->references;
    one.building->player_part()->carry_out_player_command(command);
    command->give_up();
}

// The first entry with the bits of a kind that fits a mask
static int entry_for(unsigned mask, bool takes_more)
{
    for (int group = 0; group < g_parameters.groups.count; group++) {
        const ParameterGroup &entries = g_parameters.groups.elements[group];
        for (int i = 0; i < entries.entry_count && entries.entry_type < 7; i++) {
            const ParameterValue *values = entries.entries[i].values;
            if (entries.entries[i].value_count > TAKES && (values->word & WEAPON_KIND) == WEAPON_KIND
                && masks_match(mask, values[FITS].word) && (values[TAKES].word != 0) == takes_more)
                return group << 16 | i;
        }
    }
    return NOTHING;
}

static int put_on_all(Tried *tried)
{
    int count = 0;
    for (int n = 0; n < 16 * 4; n++) {
        int player = n / 4;
        PlayerPart *part = g_players[player] ? g_players[player]->parts[n % 4] : 0;
        ObjectArray *buildings = part ? *part->buildings_slot() : 0;
        for (int i = 0; buildings && i < buildings->count && count < MANY; i++) {
            Building *building = (Building *)buildings->elements[i];
            if (!building || !building->player_part())
                continue;
            for (int place = 0; place < PLACES && count < MANY; place++) {
                int weapon = building->entry_values[PLACE_MASK + place]
                    ? entry_for(building->entry_values[PLACE_MASK + place], true) : NOTHING;
                int upper = weapon == NOTHING ? NOTHING : entry_for(g_parameters.values(weapon)[TAKES].word, false);
                if (upper == NOTHING)
                    continue;
                building->player_part()->money = 1000000;
                if (getenv("MOON_TAKE_OFF_AT_ONCE"))
                    ((DWORD *)building->entry_values)[CHANGES] = ((DWORD *)building->entry_values)[ITS_CHANGES] = NOTHING;
                tried[count] = {building, player, place, weapon, 0};
                ++building->references;
                order(tried[count++], BOTH, weapon, upper);
            }
        }
    }
    return count;
}

// Before a tick of the world, on its thread
void device_tick(unsigned tick)
{
    static const char *const from = getenv("MOON_TAKE_OFF");
    static Tried tried[MANY];
    static int count = NOTHING;
    if (!from || tick < (unsigned)atoi(from))
        return;
    char line[120];
    if (count == NOTHING) {
        count = put_on_all(tried);
        snprintf(line, sizeof line, "device: %d places for weapons\n", count);
        say(line);
    }
    for (int i = 0; i < count; i++) {
        Tried &one = tried[i];
        MapObject *weapon = one.building->child(one.place);
        if (one.step == 2 || weapon && (weapon->class_bits() & 0x1002) == 0x1002) {
            if (one.step < 2 && !(tick % 500)) {
                WeaponChange *change = (WeaponChange *)weapon;
                snprintf(line, sizeof line, "device: building %d, place %d: state %d, %d ticks left\n", i, one.place,
                         change->change_state, change->ticks_in_first_state);
                say(line);
            }
            continue;                   // done, or it's changing
        }
        MapObject *upper = weapon ? weapon->child(0) : 0;
        if (one.step == 0) {
            bool is_there = weapon && weapon->entry_id == one.weapon && upper;
            one.step = is_there ? 1 : 2;
            if (is_there)
                order(one, UPPER, NOTHING, NOTHING);
            weapon = one.building->child(one.place);
            snprintf(line, sizeof line, "device: building %d, place %d: %s\n", i, one.place, !is_there ? "it hasn't come"
                     : weapon && (weapon->class_bits() & 0x1002) == 0x1002 ? "taken off in a while" : "taken off at once");
        } else {
            one.step = 2;
            snprintf(line, sizeof line, "device: building %d, place %d: the weapon is %s, what was on it is %s\n", i, one.place,
                     weapon && weapon->entry_id == one.weapon ? "there" : "GONE", upper ? "STILL THERE" : "gone");
        }
        say(line);
    }
}
