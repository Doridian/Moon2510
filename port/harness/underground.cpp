// Whom the drawing shows through the ground, beside what the game says each player sees, for
// tools/underground_check.py. MOON_UNDERGROUND=FILE has a line for every vehicle in the
// tunnels, wherever it is, in the first frame after each tick: the tick, its player's number, whose it is
// to the player here, whether the player sees it, whether it's shown, and its tile.
//
// Who sees it is read from what the ticks keep in each unit, not asked as the drawing asks it.
#include <algorithm>
#include <stdio.h>
#include "../platform/system.h"         // (before windows.h, whose max is a macro)
#include <windows.h>
#include "../render/underground.h"
#include "../../src/game.h"
#include "../../src/lists.h"
#include "../../src/objectkind.h"
#include "../../src/player.h"
#include "../../src/terrain.h"
#include "../../src/unit.h"

extern "C" unsigned g_world_tick;

static FILE *g_file;

static const char *whose(const Player *player, const Player *here)
{
    return player == here ? "own" : here->allies & player->player_bit ? "ally" : "other";
}

static void tell(const MapObject *const *shown, int count)
{
    static unsigned last;
    if (last == g_world_tick)
        return;
    last = g_world_tick;
    const Player *here = g_interface->get_part()->player;
    int found = 0;
    for (int cell = 0; cell < GRID_WIDTH * GRID_WIDTH; cell++)
        for (int i = 0; g_cells[cell] && i < g_cells[cell]->count; i++) {
            MapObject *there = (MapObject *)g_cells[cell]->elements[i];
            if (!there || (there->class_bits() & OBJECT_VEHICLE) != OBJECT_VEHICLE)
                continue;
            CActive *unit = (CActive *)there->vehicle();
            const int x = unit->position.x >> 8, y = unit->position.y >> 8;
            if (unit->position.z >> 13 == 0 || (y >> 2) * GRID_WIDTH + (x >> 2) != cell || !unit->player_part())
                continue;
            const bool is_shown = std::find(shown, shown + count, unit) != shown + count;
            found += is_shown;
            fprintf(g_file, "%u %d %s %d %d %d %d\n", g_world_tick, unit->get_player_number(),
                    whose(unit->player_part()->player, here),
                    ((unit->seen_by | unit->seen_by_before) & here->player_bit) != 0, is_shown, x, y);
        }
    fprintf(g_file, "%u shown %d of them %d\n", g_world_tick, count, found);
    fflush(g_file);
}

void underground_install()
{
    const char *path = platform::os::environment("MOON_UNDERGROUND");
    if (path && (g_file = platform::os::open_stream(path, "w")))
        render::underground_drawn = tell;
}
