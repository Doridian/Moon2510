// A network game for the harness (tools/netplay.py): the session's page without
// a hand on the mouse. The host chooses the map by its line in the list and starts
// once so many are ready; a guest's page needs nobody.
//
//   MOON_NET_START=N   the host starts when N players are ready, itself counted. 1: a
//                      skirmish's page instead, once it's there
//   MOON_NET_MAP=N     the map's line, from 0
//   MOON_NET_MAP_FILE=NAME  or the map whose file's name has that in it;
//   MOON_NET_MAP_LATE=1  that one is chosen only as the host starts, just before
//   MOON_NET_KIND=N    the kind of game, by its line, before the map; what the lines are
//                      is written, too
//   MOON_NET_BOXES=ID:LINE,...  lines chosen in the page's boxes, by their numbers
//                      (src/setuppage.h, src/gamesetup.h), after the map
//
//   MOON_NET_INVITE=FILE  the invite, for the other programs; only the user may read it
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
//   MOON_NET_FRAMES=N  so many frames a second, with those between the original's
//                      20 and input in each, as in the player's program
//   MOON_NET_LEAVE=TICKS  the game is left after so many ticks, as with a yes to the
//                      question whether to
//   MOON_NET_PAUSE=TICKS:SECONDS  the game is paused after so many ticks, as with its key, and
//                      goes on after so many seconds of the real clock
//   MOON_NET_SAVE=TICKS  the game is saved for all after so many ticks, as with its menu; the
//                      orders of chance end 100 ticks before, as those on their way aren't saved.
//                      Of the host only
//   MOON_NET_GO_ON=1   the host's session goes on with the last game that was saved here
//   MOON_NET_GIVE_UP=TICKS  after so many ticks each of the player's buildings is
//                      ordered to destroy itself, and its vehicles to attack each
//                      other, so that the game comes to its end
//   MOON_NET_CHEAT=1   its moves are given in this program only, not through the
//                      turns: the traces must differ then
//   MOON_NET_KINDS=FILE  instead of a game played: an order of each kind there can be, with
//                      parameters by chance, and designs. FILE gets what this player gives
//                      and what arrives from each; none is carried out, as most parameters
//                      make no sense. In a single player's game what's given goes to the
//                      same three functions that it arrives at (PlayerPart's, wrapped here)
#include <algorithm>                    // (before windows.h, whose max is a macro)
#include <chrono>
#include <set>
#include <string>
#include <vector>
#include "../platform/system.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../net/link.h"
#include "../platform/windows_objects.h"
#include "../net/session.h"
#include "../runtime/savedgame.h"
#include "../runtime/savedplay.h"
#include "../runtime/smooth.h"
#include "../../src/setuppage.h"
#include "../../src/network.h"
#include "../../src/turnflags.h"
#include "../../src/turnorders.h"
#include "../../src/command.h"
#include "../../src/commandnumbers.h"
#include "../../src/game.h"
#include "../../src/objectkind.h"
#include "../../src/research.h"
#include "../../src/state.h"
#include "../../src/vehicle.h"
#include "play/trace.h"
#include "play/world.h"

extern "C" DWORD g_turn_flags;
extern "C" PlayersArray g_session_players;
extern "C" unsigned g_world_tick;
extern "C" int is_paused();
extern "C" PlacedObject *object_by_number(int number);            // an object by its number
extern "C" int g_turn_number, g_next_turn, g_ticks_left_in_turn, g_ticks_to_next_message, g_next_order_number;
extern "C" int g_next_order_numbers[16];
extern "C" TurnOrdersArray g_orders_without_turn, g_turns;
extern "C" int end_game_with_text(const WCHAR *text);            // the game ended, after a text if there's
                                                                 // one
extern "C" Dialog *g_main_menu_dialog;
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

// What a building can make: one of the player's records of the kinds that its page
// shows (ProductionPage::refill, src/pages.cpp), or 0
static const ProductionRecord *some_record(const Building *building)
{
    int kind = building->building_kind;
    int first = kind == 5 ? 1 : kind == 7 ? 2 : 0, last = kind == 0x21 ? 1 : first;
    if (kind != 5 && kind != 6 && kind != 7 && kind != 0x21)
        return 0;
    const ProductionRecord *found = 0;
    int count = 0;
    for (int list = first; list <= last; list++) {
        const ProductionRecordArray &records = g_interface->part->player->research->records[list];
        for (int i = 0; i < records.count; i++)
            if (chance(++count) == 0)
                found = &records.elements[i];
    }
    return found;
}

// --- each kind of order --------------------------------------------------------------

static FILE *kinds_file()
{
    static const char *const name = platform::os::environment("MOON_NET_KINDS");
    static FILE *file = name ? platform::os::open_stream(name, "w") : 0;
    return file;
}

static int number_of(CountedObject *object)
{
    return object && (object->class_bits() & 1) == 1 ? ((PlacedObject *)object)->get_object_number() : 0;
}

static void write_order(const char *what, PlayerPart *part, UnitCommand *command, const ObjectArray *objects)
{
    FILE *file = kinds_file();
    fprintf(file, "%s %d order %#x", what, part->player_number, command->type);
    const DWORD *places = (const DWORD *)command->parameters;
    if (command->type == 0x15f)
        fprintf(file, " %x %x %x %x", places[0], places[1], places[2], places[3]);
    else {
        for (BYTE parameter : command->parameters)
            fprintf(file, " %02x", parameter);
        fprintf(file, " %x %x %x", command->parameter, command->entry, command->second_entry);
    }
    fprintf(file, " at %x for", number_of(command->target_object));
    for (int i = 0; objects && i < objects->count; i++)
        fprintf(file, " %x", number_of(objects->elements[i]));
    fputs("\n", file);
    fflush(file);
}

static void write_design(const char *what, PlayerPart *part, const ProductionRecord *record)
{
    FILE *file = kinds_file();
    fprintf(file, "%s %d design %x %x %x %x %x %x %x", what, part->player_number, record->record_id, record->product,
            record->kind_flags, record->build_ticks, record->cost, record->shield, record->script_id.Data1);
    for (int i = 0; i < 4; i++)
        fprintf(file, " %x:%x", record->places[i].equipment, record->places[i].entry_in_equipment);
    for (int i = 0; i < record->record_name.buffer->length; i++)
        fprintf(file, " %04x", record->record_name.buffer->text[i]);
    fputs("\n", file);
    fflush(file);
}

#define WRAPPED(name) "__wrap_" name
#define REAL(name) "__real_" name
#define ORDER_ARRIVES "_ZN10PlayerPart13order_commandEP11UnitCommandP8ListSlot"
#define DESIGN_ARRIVES "_ZN10PlayerPart18order_record_addedEPK16ProductionRecord"
#define DESIGN_CHANGES "_ZN10PlayerPart20order_record_changedEPK16ProductionRecord"
void order_goes_on(PlayerPart *, UnitCommand *, ListSlot *) asm(REAL(ORDER_ARRIVES));
void design_goes_on(PlayerPart *, const ProductionRecord *) asm(REAL(DESIGN_ARRIVES));
void change_goes_on(PlayerPart *, const ProductionRecord *) asm(REAL(DESIGN_CHANGES));

bool check_arrived(PlayerPart *part, UnitCommand *command);     // port/harness/proper.cpp: whether it goes on
bool check_arrived(PlayerPart *part, const ProductionRecord *record, int is_changed);

void order_arrives(PlayerPart *part, UnitCommand *command, ListSlot *objects) asm(WRAPPED(ORDER_ARRIVES));
void order_arrives(PlayerPart *part, UnitCommand *command, ListSlot *objects)
{
    if (!kinds_file()) {
        if (check_arrived(part, command))
            order_goes_on(part, command, objects);
        return;
    }
    write_order("arrived", part, command, objects->array);
}
void design_arrives(PlayerPart *part, const ProductionRecord *record) asm(WRAPPED(DESIGN_ARRIVES));
void design_arrives(PlayerPart *part, const ProductionRecord *record)
{
    if (!kinds_file()) {
        if (check_arrived(part, record, 0))
            design_goes_on(part, record);
        return;
    }
    write_design("arrived", part, record);
}
void design_changes(PlayerPart *part, const ProductionRecord *record) asm(WRAPPED(DESIGN_CHANGES));
void design_changes(PlayerPart *part, const ProductionRecord *record)
{
    if (!kinds_file()) {
        if (check_arrived(part, record, 1))
            change_goes_on(part, record);
        return;
    }
    write_design("arrived", part, record);
}

// Whether an order makes sense is looked at before it's carried out: not what's asked here
#define ORDER_LOOKED_AT "_Z18moon_order_is_goodPKhii"
bool order_is_really_good(const BYTE *order, int size, int player) asm(REAL(ORDER_LOOKED_AT));
bool order_is_good(const BYTE *order, int size, int player) asm(WRAPPED(ORDER_LOOKED_AT));
bool order_is_good(const BYTE *order, int size, int player)
{
    return kinds_file() || order_is_really_good(order, size, player);
}

// All numbers the interface's commands have, but those that GameInterface::carry_out_command
// does itself: the pause, the speed, how often there are messages, a player gone
static const int LAST_ORDER = 0x167;

static bool goes_to_a_part(int type) { return type < COMMAND_PAUSE || type > 0xae; }

static int some_entry()
{
    int group = chance(g_parameters.groups.count + 1);
    if (group == g_parameters.groups.count || !g_parameters.groups.elements[group].entry_count)
        return -1;
    return group << 16 | chance(g_parameters.groups.elements[group].entry_count);
}

// The selection as it was, or with one more, one less, another, or none
static void select_otherwise(Units &own)
{
    ObjectArray *selected = g_interface->selected[g_interface->level_index].array;
    int how = chance(5);
    if (how == 1 && selected && selected->count > 1)
        g_interface->unselect((CActive *)selected->elements[chance(selected->count)]);
    else if (how == 2)
        g_interface->select(own.any(), 0, g_interface->level_index);
    else if (how == 3)
        g_interface->select_only(own.any(), 0);
    else if (how == 4 && chance(4) == 0)
        g_interface->unselect(0);
}

static void give_each_kind(Units &own)
{
    static int type = COMMAND_STOP - 1, rounds;
    static const int ROUNDS = 3;
    if (rounds == ROUNDS)
        return;
    select_otherwise(own);
    if (chance(20) == 0) {
        const ProductionRecordArray &records = g_interface->part->player->research->records[chance(3)];
        const ProductionRecord *record = records.count ? &records.elements[chance(records.count)] : 0;
        if (record) {
            write_design("given", g_interface->part, record);
            if (chance(2))
                g_interface->send_record_added(record);
            else
                g_interface->send_record_changed(record);
        }
    }
    do
        type++;
    while (!goes_to_a_part(type));
    if (type > LAST_ORDER) {
        type = COMMAND_STOP - 1;
        if (++rounds == ROUNDS) {
            fputs("all given\n", kinds_file());
            fflush(kinds_file());
        }
        return;
    }
    UnitCommand *command = make_command(type);
    for (BYTE &parameter : command->parameters)
        parameter = (BYTE)chance(256);
    command->parameter = chance(0x10000) << 16 | chance(0x10000);
    command->entry = some_entry();
    command->second_entry = some_entry();
    if (chance(2))
        hold(command->target_object, (CountedObject *)own.any());
    write_order("given", g_interface->part, command, g_interface->selected[g_interface->level_index].array);
    g_interface->give_command(command, 0);
    release(command);
}

// --- whether an order does something -------------------------------------------------

const int ORDERED = 8, ORDER_TICKS = 20, EFFECT_TICKS = 100;

struct Looked {
    int type;
    unsigned tick;
    int unit;                           // its number, and how it was
    unsigned was;
    bool taken;                         // whether it had that command at some time since
};
static Looked g_looked[2 * EFFECT_TICKS / ORDER_TICKS + 4];
const int NO_ORDER = 1;                 // units looked at in the same way without one
static struct { int given, changed, taken; } g_effects[0x168];

// What an order can change of the unit it's for, in one number
static unsigned state_of(CActive *unit)
{
    int parts[12] = {unit->next_tile_x(), unit->next_tile_y(), unit->lights_on,
                     unit->command ? unit->command->type : 0};
    if (is_kind_of(unit, OBJECT_BUILDING)) {
        Building *building = static_cast<Building *>(unit);
        parts[4] = building->production_queue.count;
        parts[5] = building->production_mode;
        parts[6] = building->state;
        parts[7] = building->exit_target.x;
        parts[8] = building->exit_target.y;
    } else {
        parts[4] = number_of(unit->leader);
    }
    unsigned state = 0x811c9dc5;
    for (int part : parts)
        state = (state ^ part) * 0x01000193;
    return state;
}

// (one that's gone by then has had an effect of some kind, but not this one's)
static void look_at_effects()
{
    for (Looked &one : g_looked) {
        CountedObject *has = one.type ? object_by_number(one.unit) : 0;
        if (has && is_unit((GridObject *)has)) {
            const UnitCommand *command = is_kind_of((GridObject *)has, OBJECT_VEHICLE)
                ? (const UnitCommand *)static_cast<Vehicle *>(has)->command_in_hand.get() : 0;
            one.taken |= command && command->type == one.type;
        }
        if (!one.type || g_world_tick - one.tick < (unsigned)EFFECT_TICKS)
            continue;
        CountedObject *object = object_by_number(one.unit);
        if (object && is_unit((GridObject *)object)) {
            g_effects[one.type].given++;
            g_effects[one.type].taken += one.taken;
            g_effects[one.type].changed += state_of(static_cast<CActive *>(object)) != one.was;
        }
        one.type = 0;
    }
}

static void look_later(int type, CActive *unit)
{
    for (Looked &one : g_looked)
        if (!one.type) {
            one = {type, g_world_tick, number_of(unit), state_of(unit), false};
            return;
        }
}

// The player's vehicles that weren't there from the start: factories made them, as nothing
// else gives a player units in these games
static int g_made;
static void look_for_made(const Units &vehicles)
{
    static std::set<int> known;
    bool first = known.empty();
    for (int i = 0; i < vehicles.count; i++) {
        int number = number_of(vehicles.units[i]);
        if (!known.insert(number).second || first)
            continue;
        char said[100];
        sprintf(said, "tick %u: unit %d has come out of a factory, the %d.\n", g_world_tick, number, ++g_made);
        say(said);
    }
}

static void say_effects()
{
    char said[100];
    for (int type = 0; type < 0x168; type++)
        if (g_effects[type].given) {
            sprintf(said, "effect of %#x: %d looked at, %d changed, %d taken up\n", type, g_effects[type].given,
                    g_effects[type].changed, g_effects[type].taken);
            say(said);
        }
}

// (a cell is four tiles wide)
static void put_some_place(UnitCommand *command)
{
    int x0, y0, x1, y1;
    if (!grid_bounds(x0, y0, x1, y1))
        return;
    command->parameters[0] = (BYTE)((x0 + chance(x1 - x0)) * 4 + chance(4));
    command->parameters[1] = (BYTE)((y0 + chance(y1 - y0)) * 4 + chance(4));
}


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
            else if (is_kind_of(unit, OBJECT_BUILDING) && (kinds_file() || some_record(static_cast<Building *>(unit))))
                buildings.add(unit);        // (walls and what's on a building are buildings too)
        }
    }
    if (kinds_file()) {
        for (int i = 0; i < buildings.count; i++)
            vehicles.add(buildings.units[i]);
        if (vehicles.count)
            give_each_kind(vehicles);
        return;
    }
    look_for_made(vehicles);
    static int orders;
    if (orders++ % 100 == 0) {
        char said[400];
        int length = sprintf(said, "tick %u: %d vehicles, %d buildings that make something, %d of others; kind:record(ordered,state)", g_world_tick,
                             vehicles.count, buildings.count, others.count);
        for (int i = 0; i < buildings.count && length < 340; i++) {
            const Building *building = static_cast<Building *>(buildings.units[i]);
            const ProductionRecord *record = some_record(building);
            length += sprintf(said + length, " %#x:%d(%d,%d)", building->building_kind, record ? record->record_id : -1,
                              building->production_queue.count, building->state);
        }
        strcpy(said + length, "\n");
        say(said);
    }
    if (orders % 25 == 0)
        say_effects();
    if (buildings.count && chance(4) == 0) {
        Building *building = static_cast<Building *>(buildings.any());
        g_interface->select_only(building, 0);
        int what = chance(10), type = what < 7 ? COMMAND_PRODUCE : what < 9 ? COMMAND_SET_ASSEMBLY_POINT
                                                                 : COMMAND_SET_REPEAT_PRODUCTION_MODE;
        look_later(type, building);
        if (type == COMMAND_PRODUCE) {
            g_interface->give_produce_command(some_record(building)->record_id, 1);
            return;
        }
        UnitCommand *command = make_command(type);
        if (type == COMMAND_SET_ASSEMBLY_POINT)
            put_some_place(command);
        else
            command->parameters[0] = 0xff;
        g_interface->give_command(command, 0);
        release(command);
        return;
    }
    if (!vehicles.count)
        return;
    CActive *first = vehicles.any();
    look_later(NO_ORDER, vehicles.any());
    g_interface->select_only(first, 0);
    for (int more = chance(ORDERED); more > 0; more--)
        g_interface->select(vehicles.any(), 0, g_interface->level_index);
    int type = COMMAND_MOVE;
    bool cheats = number("MOON_NET_CHEAT", 0) != 0;
    if (!cheats) {
        const int WAYS[] = {COMMAND_MOVE, COMMAND_MOVE, COMMAND_MOVE, COMMAND_ATTACK, COMMAND_ATTACK, COMMAND_ATTACK,
                            COMMAND_ATTACK_ON_POINT, COMMAND_PATROL, COMMAND_ESCORT, COMMAND_HOLD_POSITION, COMMAND_STOP,
                            COMMAND_SET_LIGHTS, COMMAND_CREATE_PLATOON, COMMAND_BEGIN_RECORD, COMMAND_END_RECORD,
                            COMMAND_EXECUTE_RECORD};
        type = WAYS[chance(sizeof WAYS / sizeof *WAYS)];
        if (type == COMMAND_ATTACK && !others.count)
            type = COMMAND_MOVE;
    }
    UnitCommand *command = make_command(type);
    if (type == COMMAND_MOVE || type == COMMAND_ATTACK_ON_POINT || type == COMMAND_PATROL)
        put_some_place(command);
    else if (type == COMMAND_ATTACK)
        hold(command->target_object, (CountedObject *)others.any());
    else if (type == COMMAND_ESCORT)
        hold(command->target_object, (CountedObject *)vehicles.any());
    else if (type == COMMAND_SET_LIGHTS)
        command->parameters[0] = (BYTE)chance(3);
    if (cheats) {
        char said[100];
        sprintf(said, "tick %u: an order given here only, for %d,%d\n", g_world_tick,
                command->parameters[0], command->parameters[1]);
        say(said);
        first->give_command(command);
    } else {
        g_interface->give_command(command, 0);
        look_later(type, first);
    }
    release(command);
}

static void play_by_chance()
{
    static const int seed = number("MOON_NET_ORDERS", 0);
    static unsigned next;
    static const unsigned until = (unsigned)number("MOON_NET_SAVE", 0);
    static unsigned first;
    if (!seed || g_view_layout >= 4 || !(g_turn_flags & TURNS_RUNNING) || !g_interface
        || !g_interface->part || g_world_tick < next)
        return;
    if (!first)
        first = g_world_tick;
    if (until && g_world_tick + 100 > first + until)
        return;
    if (!next)
        g_chance = seed;
    else
        give_some_order();
    next = g_world_tick + (kinds_file() ? 2 : ORDER_TICKS);
}

// What the turns wait for, written while no tick comes; and frames that take long
static void watch_the_turns()
{
    static unsigned tick;
    static DWORD came, frame, told;
    DWORD now = GetTickCount();
    char said[600];
    static unsigned part;
    if (part != (g_turn_flags & 0xf)) {
        part = g_turn_flags & 0xf;
        sprintf(said, "tick %u: this machine's part in the session is %#x\n", g_world_tick, part);
        say(said);
    }
    if (!(g_turn_flags & TURNS_RUNNING) || g_view_layout >= 4)
        return;
    if (frame && now - frame > 2000) {
        sprintf(said, "at %u.%03u, tick %u: a frame took %u ms\n", now / 1000, now % 1000, g_world_tick, now - frame);
        say(said);
    }
    frame = now;
    if (tick != g_world_tick || !came) {
        tick = g_world_tick;
        came = told = now;
        return;
    }
    if (now - told < 5000)
        return;
    told = now;
    WaitForSingleObject(g_turns_mutex, INFINITE);
    int length = sprintf(said, "at %u.%03u, tick %u: none for %u ms; flags %#x, turn %d (%d ticks left, message in %d),"
                         " %d messages wait; order %d, next of each",
                         now / 1000, now % 1000, g_world_tick, now - came, g_turn_flags, g_turn_number, g_ticks_left_in_turn,
                         g_ticks_to_next_message, link_waiting(), g_next_order_number);
    for (int i = 0; i < 4; i++)
        length += sprintf(said + length, " %d", g_next_order_numbers[i]);
    length += sprintf(said + length, "; %d orders without a turn; %d turns, at %d:", g_orders_without_turn.count,
                      g_turns.count, g_next_turn);
    for (int i = 0; i < g_turns.count && i < 6; i++)
        length += sprintf(said + length, " %d(%x)", g_turns.elements[i].turn, g_turns.elements[i].reached);
    ReleaseSemaphore(g_turns_mutex, 1, 0);
    strcpy(said + length, "\n");
    say(said);
}

// Its buildings, one order each, as a second one would stop it again
static void give_up_in_time()
{
    static const int ticks = number("MOON_NET_GIVE_UP", 0);
    static unsigned first;
    static std::set<int> given;
    static WORD cells[GRID_WIDTH * GRID_WIDTH];
    if (!ticks || g_view_layout >= 4 || !(g_turn_flags & TURNS_RUNNING) || !g_interface || !g_interface->part)
        return;
    if (!first)
        first = g_world_tick;
    if (g_world_tick - first < (unsigned)ticks)
        return;
    static bool told;
    static Units vehicles;
    vehicles.count = 0;
    for (int c = grid_cells(cells); c-- > 0;) {
        const CellArray *cell = grid_cell(cells[c]);
        for (int i = 0; cell && i < cell->count; i++) {
            GridObject *object = (GridObject *)cell->elements[i];
            if (!object || !(object->flags & 1) || !is_unit(object))
                continue;
            if (!is_kind_of(object, OBJECT_BUILDING)) {
                CActive *unit = static_cast<CActive *>(static_cast<CountedObject *>(object));
                if (unit->player_part() == g_interface->part && is_kind_of(object, OBJECT_VEHICLE))
                    vehicles.add(unit);
                continue;
            }
            CActive *building = static_cast<CActive *>(static_cast<CountedObject *>(object));
            if (building->player_part() != g_interface->part || !given.insert(number_of(building)).second)
                continue;
            g_interface->select_only(building, 0);
            UnitCommand *command = make_command(COMMAND_BUILDING_AUTODESTRUCTION);
            g_interface->give_command(command, 0);
            release(command);
            return;                     // (one a frame)
        }
    }
    if (!told) {
        char said[120];
        sprintf(said, "tick %u: %d buildings were told to destroy themselves; %d vehicles are left\n",
                g_world_tick, (int)given.size(), vehicles.count);
        say(said);
        told = true;
    }
    // There's no such order for vehicles: they attack one of them, then the next, until
    // the last is left for the others to find
    static unsigned next;
    if (vehicles.count < 2 || g_world_tick < next)
        return;
    next = g_world_tick + 200;
    g_interface->select_only(vehicles.units[1], 0);
    for (int i = 2; i < vehicles.count; i++)
        g_interface->select(vehicles.units[i], 0, g_interface->level_index);
    UnitCommand *command = make_command(COMMAND_ATTACK);
    hold(command->target_object, (CountedObject *)vehicles.units[0]);
    g_interface->give_command(command, 0);
    release(command);
}

// Victory and Defeat, the script natives, leave these marks in the player's part
// (src/natives_player.cpp)
static void say_how_it_ends()
{
    static bool could_end;
    if (g_view_layout >= 4 || !(g_turn_flags & TURNS_RUNNING) || !g_interface || !g_interface->part)
        return;
    bool can_end = (g_interface->part->get_ai()->features_2 & 0x80000000) != 0;
    if (could_end && !can_end) {
        char said[100];
        sprintf(said, "tick %u: the game ends for this player: %s\n", g_world_tick,
                g_interface->part->get_level()->mission->result ? "victory" : "defeat");
        say(said);
    }
    could_end = can_end;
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
    end_game_with_text(0);
}

static void pause_in_time()
{
    using clock = std::chrono::steady_clock;
    static const int ticks = number("MOON_NET_PAUSE", 0);
    static unsigned first;
    static bool was_paused, over;
    static clock::time_point since;
    if (g_view_layout >= 4 || !(g_turn_flags & TURNS_RUNNING) || !(g_turn_flags & TURNS_NETWORK))
        return;
    const bool paused = is_paused();
    if (paused != was_paused) {
        say(((paused ? "paused at tick " : "on again at tick ") + std::to_string(g_world_tick) + "\n").c_str());
        was_paused = paused;
    }
    if (!ticks || over)
        return;
    if (!first)
        first = g_world_tick;
    if (since == clock::time_point()) {
        if (g_world_tick - first < (unsigned)ticks)
            return;
        since = clock::now();
        g_interface->switch_pause();
        return;
    }
    static const int seconds = atoi(strchr(getenv("MOON_NET_PAUSE"), ':') + 1);
    if (paused && clock::now() - since >= std::chrono::seconds(seconds)) {
        over = true;
        g_interface->switch_pause();
    }
}

static void save_in_time()
{
    static const unsigned ticks = (unsigned)number("MOON_NET_SAVE", 0);
    static unsigned first;
    static bool over;
    if (!ticks || over || g_view_layout >= 4 || !moon_saves_for_all())
        return;
    if (!first)
        first = g_world_tick;
    if (g_world_tick - first < ticks)
        return;
    over = true;
    static const WCHAR TITLE[] = {'t', 'e', 's', 't', 0};
    moon_ask_for_save(SAVED_BY_HAND, TITLE);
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

static void write_invite(const char *invite)
{
    namespace os = platform::os;
    int file = os::open_file(os::environment("MOON_NET_INVITE"), os::Open::Log);
    const std::string line = std::string(invite) + "\n";
    if (file < 0 || os::write_file(file, line.data(), (int64_t)line.size()) < 0)
        say("the invite can't be written\n");
    if (file >= 0)
        os::close_file(file);
    // (the player is known by now, and the session has no page yet)
    if (number("MOON_NET_GO_ON", 0)) {
        const std::vector<SavedGame> &saves = moon_saved_games(true);
        moon_go_on_with(saves.empty() ? 0 : &saves[0]);
        say(saves.empty() ? "no saved network game\n" : ("goes on with " + saves[0].title + "\n").c_str());
    }
}

static const bool g_frames_asked = getenv("MOON_NET_FRAMES") && (moon_frames = number("MOON_NET_FRAMES", 20), true);
static const bool g_invite_written = getenv("MOON_NET_INVITE") && (moon_invite_to = write_invite);

// The choices that this kind of game has, for MOON_NET_BOXES
static void say_choices(Dialog *page)
{
    for (int i = 0; i < CHOICES; i++) {
        ComboBox *box = (ComboBox *)page->control(CHOICES_ID + i);
        if (!box)
            continue;
        WideText title;
        title.init();
        page->get_wide_text(CHOICE_TITLES_ID + i, &title);
        char id[16];
        sprintf(id, "%#x", CHOICES_ID + i);
        std::string said = std::string("choice ") + id + ", " + platform::utf8_of(title.chars());
        title.release();
        for (int line = 0; line < box->list->texts.count; line++)
            said += " " + std::to_string(line) + "=" + platform::utf8_of(box->list->texts.elements[line].chars()) + ";";
        say((said + "\n").c_str());
    }
}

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

static void choose_map(Dialog *page, int line, const char *wanted)
{
    if (wanted)
        for (int i = 0; i < g_game_setup.map_ids.count; i++) {
            ByteText name;
            name.init();
            g_index.name_of_id(&name, &g_game_setup.map_ids.elements[i]);
            if (strstr(name.buffer->text, wanted))
                line = i;
            name.release();
        }
    if (line < 0)
        return;
    ((ListControl *)page->control(MAPS_ID))->select_line(line);
    page->message(0x11, MAPS_ID, line);
}

// The kind, the map and the boxes that $MOON_NET_KIND and the others name
static void choose_all(Dialog *page, int map, const char *map_file)
{
    static const int kind = number("MOON_NET_KIND", -1);
    ComboBox *kinds = (ComboBox *)page->control(KINDS_ID);
    for (int i = 0; kind >= 0 && i < kinds->list->texts.count; i++) {
        std::string line = platform::utf8_of(kinds->list->texts.elements[i].chars());
        say(("kind of game " + std::to_string(i) + ": " + line + "\n").c_str());
    }
    if (kind >= 0) {
        kinds->select_line(kind);
        page->message(5, KINDS_ID, kind);
        say_choices(page);
    }
    choose_map(page, map, map_file);
    choose_boxes(page);
}

// A skirmish's page as $MOON_NET_MAP and the others have it, before it's started (start.cpp)
void choose_skirmish(Dialog *page)
{
    for (int line = 0; line < g_game_setup.map_ids.count; line++) {
        ByteText name;
        name.init();
        g_index.name_of_id(&name, &g_game_setup.map_ids.elements[line]);
        say(("map " + std::to_string(line) + ": " + name.buffer->text + "\n").c_str());
        name.release();
    }
    choose_all(page, number("MOON_NET_MAP", -1), getenv("MOON_NET_MAP_FILE"));
}

// Each frame, on the main thread
void net_game_frame()
{
    watch_the_turns();
    look_at_effects();
    play_by_chance();
    leave_in_time();
    pause_in_time();
    save_in_time();
    give_up_in_time();
    say_how_it_ends();
    static const int wanted = number("MOON_NET_START", 0);
    static const int map = number("MOON_NET_MAP", -1);
    static const char *const map_file = getenv("MOON_NET_MAP_FILE");
    static const bool late = getenv("MOON_NET_MAP_LATE") != 0;
    static bool chosen, started;
    Dialog *page = g_game_setup.session_page;
    enum { START_ALONE = 0x109 };
    const bool is_skirmish = wanted == 1;
    if (is_skirmish)
        page = g_view_layout >= 4 && g_main_menu_dialog && g_main_menu_dialog->control(START_ALONE)
            && g_main_menu_dialog->control(KINDS_ID) ? g_main_menu_dialog : 0;
    if (!wanted || started || !page || (!is_skirmish && ((g_turn_flags & 0xf) != TURNS_NETWORK || !g_turns_mutex)))
        return;
    if (!chosen) {
        chosen = true;
        if (!moon_goes_on_with())
            choose_all(page, map, late ? 0 : map_file);
        return;
    }
    if (is_skirmish) {
        started = true;
        say("the skirmish starts\n");
        page->message(0, START_ALONE, 0);
        return;
    }
    // The start puts out whoever has no place, which happens when the map has fewer
    // places than there are players (match_places in src/setupnetwork.cpp)
    int ready = 0, without_place = 0;
    WaitForSingleObject(g_turns_mutex, INFINITE);
    for (int i = 0; i < g_session_players.count; i++) {
        const SessionPlayer &player = g_session_players.elements[i];
        if (player.player_flags != 7)
            continue;
        ready++;
        without_place += std::find(g_game_setup.place_numbers, g_game_setup.place_numbers + GameSetup::PLACES,
                                   player.number) == g_game_setup.place_numbers + GameSetup::PLACES;
    }
    ReleaseSemaphore(g_turns_mutex, 1, 0);
    static int told;
    if (ready >= wanted && without_place != told) {
        told = without_place;
        say((std::to_string(told) + " of the players have no place on this map\n").c_str());
    }
    // With another map the guests have to look first: the button does nothing until two are ready
    static bool waits;
    static DWORD since;
    if (waits ? ready < 2 || GetTickCount() - since < 2000 : ready < wanted || without_place)
        return;
    started = waits || !late;
    if (!started) {
        waits = true;
        since = GetTickCount();
        choose_map(page, -1, map_file);
    }
    say("the network game starts\n");
    page->message(0, 0x108, 0);
}
