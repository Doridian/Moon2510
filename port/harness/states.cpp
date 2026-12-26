// MOON_STATES=FROM-TO/STEP: at those of the world's ticks, a line for each unit and
// each player's research into the file MOON_STATES_FILE, for tools/mends_check.py.
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include "../platform/system.h"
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
    static const char *const name = platform::os::environment("MOON_STATES_FILE");
    static FILE *const file = name ? platform::os::open_stream(name, "w") : nullptr;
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

// In the order they're first met, which is the same in each run
static size_t number_of(const CActive *unit)
{
    static std::vector<const CActive *> met;
    for (size_t i = 0; i < met.size(); i++)
        if (met[i] == unit)
            return i;
    met.push_back(unit);
    return met.size() - 1;
}

static void say_unit(CActive *unit)
{
    int place_x = 0, place_y = 0;
    if (unit->leader)
        for (int i = 0; i < unit->leader->units.count; i++)
            if (unit->leader->units.elements[i].listed_unit == unit) {
                place_x = unit->leader->units.elements[i].place_offset.x;
                place_y = unit->leader->units.elements[i].place_offset.y;
            }
    char line[240];
    snprintf(line, sizeof line, "%u unit %zu entry %x player %d at %d %d %d moving %d range %d group %d place %d %d hp %d\n", tick,
             number_of(unit), unit->entry_id, unit->player_part() ? unit->player_part()->player_number : -1,
             unit->position.x >> 8, unit->position.y >> 8, unit->position.z >> 13, unit->IsMoving(),
             unit->longest_weapon_range(), unit->leader ? 1 : 0, place_x, place_y, unit->GetHP());
    say(line);
}

void moon_say_states()
{
    static unsigned from, to, step;
    static const char *const asked = getenv("MOON_STATES");
    static const bool is_asked = asked && sscanf(asked, "%u-%u/%u", &from, &to, &step) == 3 && step;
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
