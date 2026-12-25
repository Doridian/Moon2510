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
//   MOON_NET_DRAWN=MS  a level's picture is drawn once in so many milliseconds only:
//                      without a graphics card it's what takes the time
//   MOON_NET_LEAVE=TICKS  the game is left after so many ticks, as with a yes to the
//                      question whether to
//   MOON_NET_CHEAT=1   its moves are given in this program only, not through the
//                      turns: the traces must differ then
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../src/setuppage.h"
#include "../../src/network.h"
#include "../../src/turnflags.h"
#include "../../src/command.h"
#include "../../src/commandnumbers.h"
#include "../../src/game.h"
#include "../../src/objectkind.h"
#include "../../src/research.h"
#include "../../src/state.h"
#include "../../hook/trace.h"
#include "../../hook/world.h"

extern "C" DWORD g_turn_flags;
extern "C" PlayersArray g_session_players;
extern "C" unsigned g_world_tick;
extern "C" int __stdcall FUN_00657b80(const WCHAR *text);  // the game ended, after a text if there's one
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

static bool is_kind_of(CountedObject *object, unsigned kind)
{
    return (object->class_bits() & kind) == kind;
}

// Units, by where they are in the grid
struct Units {
    enum { MOST = 4096 };
    CActive *units[MOST];
    int count;

    void add(CActive *unit)
    {
        if (count < MOST)
            units[count++] = unit;
    }
    CActive *any() { return units[chance(count)]; }
};

// What a building can make: one of the player's records of the kind it makes
// (as PartAi chooses the building for a record), or -1
static const int RECORDS = 2000;

static int some_record(const Building *building)
{
    PlayerResearch *research = g_interface->part->player->research;
    int found = -1, count = 0;
    for (int id = 0; id < RECORDS; id++) {
        ProductionRecord *record = research->record_by_id(id);
        if (!record)
            continue;
        int kind = record->kind_flags & 0x20 ? 5 : record->kind_flags & 2 ? 7 : 6;
        if ((building->building_kind == kind || (kind != 7 && building->building_kind == 0x21))
            && chance(++count) == 0)
            found = id;
    }
    return found;
}

const int ORDERED = 8, ORDER_TICKS = 20;

static void give_some_order()
{
    static WORD cells[GRID_WIDTH * GRID_WIDTH];
    static Units vehicles, buildings, others;
    vehicles.count = buildings.count = others.count = 0;
    for (int c = grid_cells(cells); c-- > 0;) {
        const CellArray *cell = grid_cell(cells[c]);
        for (int i = 0; cell && i < cell->count; i++) {
            GridObject *object = (GridObject *)cell->elements[i];
            if (!object || !(object->flags & 1) || !is_unit(object))
                continue;
            CActive *unit = static_cast<CActive *>(static_cast<CountedObject *>(object));
            if (unit->player_part() != g_interface->part)
                others.add(unit);
            else if (is_kind_of(unit, OBJECT_VEHICLE))
                vehicles.add(unit);
            else if (is_kind_of(unit, OBJECT_BUILDING))
                buildings.add(unit);
        }
    }
    int x0, y0, x1, y1;
    if (!grid_bounds(x0, y0, x1, y1))
        return;
    static int orders;
    if (orders++ % 100 == 0) {
        char said[200];
        int length = sprintf(said, "tick %u: %d vehicles, %d buildings, %d of others; of kind:record", g_world_tick,
                             vehicles.count, buildings.count, others.count);
        for (int i = 0; i < buildings.count && length < 150; i++) {
            const Building *building = static_cast<Building *>(buildings.units[i]);
            length += sprintf(said + length, " %#x:%d", building->building_kind, some_record(building));
        }
        strcpy(said + length, "\n");
        say(said);
    }
    if (buildings.count && chance(4) == 0) {
        Building *building = static_cast<Building *>(buildings.any());
        int record = some_record(building);
        if (record < 0)
            return;
        g_interface->select_only(building, 0);
        g_interface->FUN_0048d450(record, 1);
        return;
    }
    if (!vehicles.count)
        return;
    CActive *first = vehicles.any();
    g_interface->select_only(first, 0);
    for (int more = chance(ORDERED); more > 0; more--)
        g_interface->select(vehicles.any(), 0, g_interface->level_index);
    int what = chance(10);
    bool cheats = number("MOON_NET_CHEAT", 0) != 0;
    UnitCommand *command = make_command(cheats || what < 5 || !others.count ? COMMAND_MOVE
                                        : what < 9 ? COMMAND_ATTACK : COMMAND_STOP);
    if (command->type == COMMAND_MOVE) {
        // (a cell is four tiles wide)
        command->parameters[0] = (BYTE)((x0 + chance(x1 - x0)) * 4 + chance(4));
        command->parameters[1] = (BYTE)((y0 + chance(y1 - y0)) * 4 + chance(4));
    } else if (command->type == COMMAND_ATTACK) {
        hold(command->target_object, (CountedObject *)others.any());
    }
    if (cheats) {
        char said[100];
        sprintf(said, "tick %u: an order given here only, for %d,%d\n", g_world_tick,
                command->parameters[0], command->parameters[1]);
        say(said);
        first->give_command(command);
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

static void leave_in_time()
{
    static const int ticks = number("MOON_NET_LEAVE", 0);
    static unsigned first;
    static bool left;
    if (!ticks || left || g_view_layout >= 4 || !(g_turn_flags & TURNS_RUNNING))
        return;
    if (!first)
        first = g_world_tick;
    if (g_world_tick - first < (unsigned)ticks)
        return;
    left = true;
    say("the game is left\n");
    FUN_00657b80(0);
}

bool net_game_draws()
{
    static const DWORD between = number("MOON_NET_DRAWN", 0);
    static DWORD drawn;
    if (!between || g_view_layout >= 4 || !(g_turn_flags & TURNS_RUNNING))
        return true;
    DWORD now = GetTickCount();
    if (now - drawn < between)
        return false;
    drawn = now;
    return true;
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
        char said[100];
        sprintf(said, "box %#x: line %d of %d, it had %d\n", id, line, box->list->texts.count,
                box->list->selection());
        say(said);
        box->select_line(line);
        page->message(5, id, line);
        at = *end == ',' ? end + 1 : "";
    }
}

// Each frame, on the main thread
void net_game_frame()
{
    play_by_chance();
    leave_in_time();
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
