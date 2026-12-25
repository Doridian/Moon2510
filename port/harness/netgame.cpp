// A network game for the harness (tools/netplay.py): the session's page without
// a hand on the mouse. The host chooses the map by its line in the list and starts
// once so many are ready; a guest's page needs nobody.
//
//   MOON_NET_START=N   the host starts when N players are ready, itself counted
//   MOON_NET_MAP=N     the map's line, from 0
//   MOON_NET_BOXES=ID:LINE,...  lines chosen in the page's boxes, by their numbers
//                      (src/setuppage.h, src/gamesetup.h), after the map
//
// And in the game, a player of chance:
//
//   MOON_NET_ORDERS=SEED  every second or so an order to some of the player's own
//                      units, given as a click gives it (GameInterface::give_command),
//                      so it goes to all through the turns. The orders are chance's
//                      and the frames', so no two runs are the same: what's to be the
//                      same are the programs of one run
//   MOON_NET_CHEAT=1   its moves are given in this program only, not through the
//                      turns: the traces must differ then
#include <windows.h>
#include <stdlib.h>
#include "../../src/setuppage.h"
#include "../../src/network.h"
#include "../../src/turnflags.h"
#include "../../src/command.h"
#include "../../src/commandnumbers.h"
#include "../../src/game.h"
#include "../../src/state.h"
#include "../../hook/trace.h"
#include "../../hook/world.h"

extern "C" DWORD g_turn_flags;
extern "C" PlayersArray g_session_players;
extern "C" unsigned g_world_tick;
extern "C" int g_view_layout;           // 4 and up: no level is shown

static int number(const char *name, int none)
{
    const char *text = getenv(name);
    return text ? atoi(text) : none;
}

// --- a player of chance --------------------------------------------------------------

static unsigned g_chance;

static int chance(int count)
{
    g_chance = g_chance * 1103515245 + 12345;
    return (int)((g_chance >> 16) % (unsigned)count);
}

const int ALL_UNITS = 4096, ORDERED = 8, ORDER_TICKS = 20;

static void give_some_order()
{
    static WORD cells[GRID_WIDTH * GRID_WIDTH];
    static CActive *own[ALL_UNITS], *others[ALL_UNITS];
    int own_count = 0, others_count = 0;
    for (int c = grid_cells(cells); c-- > 0;) {
        const CellArray *cell = grid_cell(cells[c]);
        for (int i = 0; cell && i < cell->count; i++) {
            GridObject *object = (GridObject *)cell->elements[i];
            if (!object || !(object->flags & 1) || !is_unit(object))
                continue;
            CActive *unit = static_cast<CActive *>(static_cast<CountedObject *>(object));
            if (unit->player_part() == g_interface->part && own_count < ALL_UNITS)
                own[own_count++] = unit;
            else if (unit->player_part() != g_interface->part && others_count < ALL_UNITS)
                others[others_count++] = unit;
        }
    }
    int x0, y0, x1, y1;
    if (!own_count || !grid_bounds(x0, y0, x1, y1))
        return;
    CActive *first = own[chance(own_count)];
    g_interface->select_only(first, 0);
    for (int more = chance(ORDERED); more > 0; more--)
        g_interface->select(own[chance(own_count)], 0, g_interface->level_index);
    int what = chance(10);
    UnitCommand *command = make_command(what < 6 || !others_count ? COMMAND_MOVE
                                        : what < 9 ? COMMAND_ATTACK : COMMAND_STOP);
    if (command->type == COMMAND_MOVE) {
        // (a cell is four tiles wide)
        command->parameters[0] = (BYTE)((x0 + chance(x1 - x0)) * 4 + chance(4));
        command->parameters[1] = (BYTE)((y0 + chance(y1 - y0)) * 4 + chance(4));
    } else if (command->type == COMMAND_ATTACK) {
        hold(command->target_object, (CountedObject *)others[chance(others_count)]);
    }
    if (number("MOON_NET_CHEAT", 0) && command->type == COMMAND_MOVE) {
        first->give_command(command);
        say("an order given here only\n");
    } else {
        g_interface->give_command(command, 0);
    }
    release(command);
}

static void play_by_chance()
{
    static const int seed = number("MOON_NET_ORDERS", 0);
    static unsigned next;
    if (!seed || g_view_layout >= 4 || !(g_turn_flags & TURNS_RUNNING) || !g_interface
        || !g_interface->part || g_world_tick < next)
        return;
    if (!next)
        g_chance = seed;
    else
        give_some_order();
    next = g_world_tick + ORDER_TICKS;
}

// --- the page ----------------------------------------------------------------------------

static void choose_boxes(Dialog *page)
{
    for (const char *at = getenv("MOON_NET_BOXES"); at && *at;) {
        char *end;
        int id = (int)strtol(at, &end, 0);
        int line = *end == ':' ? (int)strtol(end + 1, &end, 0) : -1;
        ComboBox *box = (ComboBox *)page->control(id);
        if (!box || line < 0) {
            say("MOON_NET_BOXES has a box that isn't there\n");
            return;
        }
        box->select_line(line);
        page->message(5, id, line);
        at = *end == ',' ? end + 1 : "";
    }
}

// Each frame, on the main thread
void net_game_frame()
{
    play_by_chance();
    static const int wanted = number("MOON_NET_START", 0);
    static const int map = number("MOON_NET_MAP", -1);
    static bool chosen, started;
    Dialog *page = g_game_setup.session_page;
    if (!wanted || started || !page || (g_turn_flags & 0xf) != TURNS_NETWORK || !g_turns_mutex)
        return;
    if (!chosen) {
        chosen = true;
        if (map >= 0) {
            ((ListControl *)page->control(MAPS_ID))->select_line(map);
            page->message(0x11, MAPS_ID, map);
        }
        choose_boxes(page);
        return;
    }
    int ready = 0;
    WaitForSingleObject(g_turns_mutex, INFINITE);
    for (int i = 0; i < g_session_players.count; i++)
        ready += g_session_players.elements[i].player_flags == 7;
    ReleaseSemaphore(g_turns_mutex, 1, 0);
    if (ready < wanted)
        return;
    started = true;
    say("the network game starts\n");
    page->message(0, 0x108, 0);
}
