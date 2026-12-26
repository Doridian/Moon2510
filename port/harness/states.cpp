// MOON_STATES=FROM-TO/STEP: at those of the world's ticks, a line for each unit and
// each player's research into the file MOON_STATES_FILE, for tools/mends_check.py.
#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include "states.h"
#include "../../src/building.h"
#include "../../src/player.h"
#include "../../src/research.h"
#include "../../src/unit.h"

extern "C" unsigned g_world_tick;

static unsigned tick;

static void say(const char *line)
{
    static FILE *file = fopen(getenv("MOON_STATES_FILE") ? getenv("MOON_STATES_FILE") : "/dev/stderr", "w");
    if (file) {
        fputs(line, file);
        fflush(file);
    }
}

static void say_items(const char *what, int player, const NumberArray &items)
{
    char line[80];
    snprintf(line, sizeof line, "%u items %d %s", tick, player, what);
    say(line);
    for (int i = 0; i < items.count; i++) {
        snprintf(line, sizeof line, " %u", (unsigned)items.elements[i]);
        say(line);
    }
    say("\n");
}

static void say_unit(CActive *unit)
{
    CActive *leader = unit->leader;
    char line[240];
    snprintf(line, sizeof line, "%u unit %u entry %x player %d at %d %d %d moving %d range %d group %d hp %d\n", tick,
             unit->object_number, unit->entry_id, unit->player_part() ? unit->player_part()->player_number : -1,
             unit->position.x >> 8, unit->position.y >> 8, unit->position.z >> 13, unit->IsMoving(),
             unit->longest_weapon_range(), leader ? 1 : 0, unit->GetHP());
    say(line);
}

void moon_say_states()
{
    static unsigned from, to, step;
    static const bool is_asked = getenv("MOON_STATES") && sscanf(getenv("MOON_STATES"), "%u-%u/%u", &from, &to, &step) == 3 && step;
    // Counted from the game's first, as a level's own begin with its time of day
    static const unsigned first = g_world_tick;
    tick = g_world_tick - first;
    if (!is_asked || tick < from || tick > to || (tick - from) % step)
        return;
    for (int i = 0; i < 16; i++) {
        const PlayerResearch *research = g_players[i] ? g_players[i]->research : nullptr;
        if (!research)
            continue;
        say_items("researched", i, research->researched_items);
        say_items("open", i, research->open_items);
        say_items("held", i, research->held_back_items);
    }
    for (int i = 0; i < GRID_WIDTH * GRID_WIDTH; i++) {
        const CellArray *cell = g_cells[i];
        for (int n = 0; cell && n < cell->count; n++) {
            MapObject *object = static_cast<MapObject *>(cell->elements[n]);
            if (object && object->flags & 1 && (object->class_bits() & 0x101) == 0x101)
                say_unit(static_cast<CActive *>(object));
        }
    }
}
