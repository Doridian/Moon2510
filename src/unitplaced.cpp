// A vehicle back on the tiles it had after it's read from a save, the ground
// lowered under what crosses it, and the title of a group of units.
#include <windows.h>
#include "vehicle.h"
#include "command.h"
#include "editor.h"
#include "effects.h"
#include "interface.h"
#include "level.h"
#include "levels.h"
#include "lists.h"
#include "mapfind.h"
#include "params.h"
#include "player.h"
#include "script.h"
#include "string.h"
#include "unit.h"
#include "objectflags.h"
#include "vehiclebits.h"

extern "C" const char g_translate_prefix[];  // what the entries' names have before them as keys
extern "C" const WCHAR g_group_number_format[];  // a number's form after a title

// The heights at its tiles taken, those of its route's first two steps
__forceinline void Vehicle::take_route(int x, int y)
{
    int step_at = 0;
    for (int left = 0; left < 0x10; left += 8) {
        if (!(route & 0xff << left))
            break;
        occupy_heights(1, x, y, ((int)(route >> left) & 15) - 1,
                       ((int)(route >> (left + 4)) & 15) - 1, 1);
        step(x, y, (int)((unsigned __int64)way >> step_at) & 7);
        step_at += 3;
    }
}

// How many steps its route has, when it's cut to the first two
__forceinline int Vehicle::cut_route()
{
    route &= 0xffff;
    int count = 0;
    for (int left = 0; left < 0x38; left += 8) {
        if (!(route & 0xff << left))
            break;
        count++;
    }
    return count;
}

void Vehicle::own_put_from_save()
{
    ScriptedUnit::own_put_from_save();
    if (is_one_level_file())
        player_part()->add_vehicle(this, 0, 0);
    if (flags & FLAG_ON_MAP && !(flags & FLAG_FALLING)) {
        int x = tile_x();
        int y = tile_y();
        int place = layer();
        show_on_tile(flies() ? 0x20 : 0x10, x, y, place, 1);
        if (!(flags & FLAG_THROUGH_BUILDING) || (BYTE)occupant(x, y, place) != OCCUPANT_BUILDING) {
            int count;
            if (flies() && !(flags & FLAG_THROUGH_BUILDING) && !(flags & FLAGS_DOWN)) {
                if (route < 0x10)
                    // the order of these four is the game's
                    occupy_heights(1, top_half(x, y),
                                   ((int)route & 15) - 1, x, y, 1);
                else
                    take_route(x, y);
                count = cut_route();
            } else {
                set_footprint_tiles(IsMoving() ? 1 : ((flags & FLAGS_STAYS) != 0) + 2, x, y, place, 1);
                if (flags & FLAG_NEXT_TILE_TAKEN && (!flies() || flags & FLAG_THROUGH_BUILDING)) {
                    int next_x = x;
                    int next_y = y;
                    step(next_x, next_y, (int)way & 7);
                    if (!(flags & FLAG_THROUGH_BUILDING)
                        || (BYTE)occupant(next_x, next_y, place) != OCCUPANT_BUILDING)
                        set_footprint_tiles(1, next_x, next_y, place, 0);
                }
                if (flags & FLAG_NEXT_TILE_TAKEN && flies() && !(flags & FLAG_THROUGH_BUILDING))
                    take_route(x, y);
                count = cut_route();
            }
            room_search_number = 0;
            if (count == 2) {
                way = way & 0x3f | (__int64)0xc000000 << 32;
            } else {
                way = way & 7 | (__int64)0x4000000 << 32;
                kept_way = kept_way & 7 | (__int64)0x4000000 << 32;
            }
            return;
        }
    }
    room_search_number = 0;
}

// --- the ground -------------------------------------------------------------

// At a corner of a tile no higher than a little below what crosses it
static __forceinline void lower(int x, int y, int height)
{
    if (height < g_ground_height[y][x] + 10) {
        g_ground_height[y][x] = (WORD)height - 20;
        tell_map(2, x, y, 0);
    }
}

// The two of a side (0 to 3) of a tile, or its four for -1
extern "C" void __stdcall FUN_004c1890(int x, int y, int height, int side)
{
    switch (side) {
    case 0:
        lower(x, y + 1, height);
        lower(x + 1, y + 1, height);
        break;
    case 1:
        lower(x, y, height);
        lower(x + 1, y, height);
        break;
    case 2:
        lower(x + 1, y, height);
        lower(x + 1, y + 1, height);
        break;
    case 3:
        lower(x, y, height);
        lower(x, y + 1, height);
        break;
    case -1:
        lower(x, y, height);
        lower(x + 1, y, height);
        lower(x, y + 1, height);
        lower(x + 1, y + 1, height);
        break;
    }
}

// --- a group's title --------------------------------------------------------

static __forceinline void empty_text(WideText &to)
{
    WideText empty;
    empty.init();
    share(to, empty);
    empty.release();
}

void UnitList::get_title(WideText *out)
{
    int id = entry_id;
    if ((id & 0xffff) < g_parameters.groups.elements[id >> 16].entry_count) {
        ByteText key;
        key.make(g_translate_prefix);
        key.append(g_parameters.entry_by_id(id)->name);
        if (!look_up_text(out, key.buffer->text))
            empty_text(*out);
        key.release();
    } else {
        empty_text(*out);
    }
    if (list_number > 0) {
        WideText number;
        number.init();
        format_wide(&number, g_group_number_format, list_number + 1);
        out->append(number.buffer->text);
        number.release();
    }
}

// --- the ways between a bridge's tiles --------------------------------------

// A tile's word of the ways through it (g_tiles): what stands on it, 5
// for a bridge, the ways up and left, and those across
enum { TO_UP = 0x10, TO_LEFT = 0x20, TO_UP_LEFT = 0x40, TO_UP_RIGHT = 0x80 };

static __forceinline int has_part(int x, int y)
{
    return (g_tiles[y][x] & 15) == 5;
}

static __forceinline int same_height(CountedObject *part, Scenery *own)
{
    return part && ((Scenery *)part)->position.z == own->position.z;
}

// One way made or taken by whether there's a part as high beside
#define JOIN(at_x, at_y, way_x, way_y, way)                                                 \
    if (has_part(at_x, at_y) && (bridge_part_at(at_x, at_y, 0, &a), same_height(a, this)))  \
        g_tiles[way_y][way_x] |= way;                                                       \
    else                                                                                    \
        g_tiles[way_y][way_x] &= ~way;
// And one across, by the three around it: the one across, one across (x), one up or down
#define JOIN_ACROSS(to_x, to_y, first, second, b_x, b_y, c_x, c_y, way_x, way_y, way)       \
    if (has_part(to_x, to_y) && first && second) {                                          \
        bridge_part_at(to_x, to_y, 0, &a);                                                  \
        bridge_part_at(b_x, b_y, 0, &b);                                                    \
        bridge_part_at(c_x, c_y, 0, &c);                                                    \
        if (same_height(a, this) && same_height(b, this) && same_height(c, this))           \
            g_tiles[way_y][way_x] |= way;                                                   \
        else                                                                                \
            g_tiles[way_y][way_x] &= ~way;                                                  \
    } else                                                                                  \
        g_tiles[way_y][way_x] &= ~way;

// Whether nothing of the kinds a bridge is stands on a tile
static __forceinline int is_open(int x, int y)
{
    return (g_tiles[y][x] & OCCUPANT_MASK) != OCCUPANT_BUILDING << OCCUPANT_SHIFT
        && (g_tiles[y][x] & 15) != 5;
}

void Scenery::join_bridge_ways()
{
    CountedObject *a = 0;
    CountedObject *b = 0;
    CountedObject *c = 0;
    int x = position.tile_x();
    int y = position.tile_y();
    JOIN(x, y - 1, x, y, TO_UP)
    JOIN(x + 1, y, x + 1, y, TO_LEFT)
    JOIN(x, y + 1, x, y + 1, TO_UP)
    JOIN(x - 1, y, x, y, TO_LEFT)
    JOIN_ACROSS(x - 1, y - 1, has_part(x - 1, y), has_part(x, y - 1),
                x - 1, y, x, y - 1, x, y, TO_UP_LEFT)
    JOIN_ACROSS(x + 1, y - 1, has_part(x, y - 1), has_part(x + 1, y),
                x, y - 1, x + 1, y, x, y, TO_UP_RIGHT)
    JOIN_ACROSS(x - 1, y + 1, has_part(x - 1, y), has_part(x, y + 1),
                x - 1, y, x, y + 1, x - 1, y + 1, TO_UP_RIGHT)
    JOIN_ACROSS(x + 1, y + 1, has_part(x + 1, y), has_part(x, y + 1),
                x + 1, y, x, y + 1, x + 1, y + 1, TO_UP_LEFT)
    if (is_open(x, y - 1) && is_open(x - 1, y))
        g_tiles[y][x - 1] &= ~TO_UP_RIGHT;
    if (is_open(x + 1, y) && is_open(x, y - 1))
        g_tiles[y][x + 1] &= ~TO_UP_LEFT;
    if (is_open(x, y + 1) && is_open(x + 1, y))
        g_tiles[y + 1][x] &= ~TO_UP_RIGHT;
    if (is_open(x - 1, y) && is_open(x, y + 1))
        g_tiles[y + 1][x] &= ~TO_UP_LEFT;
    if (way != 0xff) {
        switch ((signed char)way) {
        case 0:
            g_tiles[y][x] |= TO_UP;
            break;
        case 1:
            g_tiles[y + 1][x] |= TO_UP;
            break;
        case 2:
            g_tiles[y][x] |= TO_LEFT;
            break;
        case 3:
            g_tiles[y][x + 1] |= TO_LEFT;
            break;
        }
    }
    let_go(c);
    let_go(b);
    let_go(a);
}

// --- a group's commands -----------------------------------------------------

extern "C" const WCHAR g_empty_wide_text[];  // no text

static __forceinline int has(RunningScript *script, int slot)
{
    return script->script.loaded->handlers.elements[slot].function != 0;
}

void UnitList::own_add_script_commands(SelectionCommandArray *commands)
{
    if (!script)
        return;
    for (int i = 5; i <= 0x8a; i++) {
        const WCHAR *name = has(script, i)
            ? script->script.loaded->present_state_text(i, script->variables()) : g_empty_wide_text;
        if (!name || !*name)
            continue;
        const WCHAR *second = has(script, i)
            ? script->script.loaded->handler_second_name(i) : g_empty_wide_text;
        const WCHAR *description = has(script, i) ? script->script.loaded->handler_description(i)
                                                    : g_empty_wide_text;
        int d = has(script, i) ? script->script.loaded->get_handler_flags(i) & 1 : 0;
        int c = has(script, i) ? script->script.loaded->get_handler_flags(i) & 2 : 0;
        int key = has(script, i) ? script->script.loaded->handler_key(i) : 0;
        MenuCommand made;
        commands->add(*made.set(i, 0, key, name, second, description, c, d));
    }
}
