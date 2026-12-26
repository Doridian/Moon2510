// The base of what stands on the map (PlacedObject, src/unit.h): the
// units' base (src/unitbase.cpp), the artefacts and others derive from it.
#include <windows.h>
#include <math.h>
#include "unitbase.h"
#include "angles.h"
#include "player.h"
#include "mesh.h"
#include "stream.h"
#include "serial.h"
#include "effects.h"
#include "shot.h"
#include "lists.h"
#include "mapfind.h"
#include "objectmap.h"
#include "turnflags.h"
#include "objectkind.h"
#include "objectflags.h"
#include "unitvalues.h"

extern "C" DWORD g_turn_flags;          // the game's kind: bit 2 a multiplayer game
// An object put on its tiles and taken off them
extern "C" int __stdcall put_in_grid(MapObject *object, int x, int y);
extern "C" int __stdcall take_from_grid(MapObject *object, int x, int y);

extern "C" Level *g_current_level;          // the current level

// The pool the puffs' leavers come from (src/pool.cpp)
extern "C" void *__stdcall allocate_puff_source(unsigned size);

// The two counters PlacedObject::own_visit_once compares with, by its argument
extern "C" int *g_visit_counters[2];
extern "C" int g_frame_number;
extern "C" int g_sound_frame;

// Shows something at a tile (PlacedObject::show_on_tile's), for a player: its bits and a byte
// of its own
extern "C" int __stdcall mark_on_map(BYTE a, WORD player, BYTE b, int x, int y, int layer, int c);

extern "C" int set_visit_counters()
{
    g_visit_counters[0] = &g_frame_number;
    g_visit_counters[1] = &g_sound_frame;
    return 1;
}

PlacedObject *PlacedObject::construct()
{
    MapObject::construct();
    int i;
    for (i = 0; i < 3; i++)
        parts[i] = 0;
    set_vftable(this, &vftable);
    for (i = 0; i < 2; i++)
        last_visits[i] = 0;
    object_number = 0xffffffff;
    cover = 0;
    return this;
}

PlacedObject *PlacedObject::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go_all(parts, 3);
    MapObject::destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

void PlacedObject::destruct()
{
    set_vftable(this, &vftable);
    let_go_all(parts, 3);
    MapObject::destruct();
}

int PlacedObject::own_make_from_entry(unsigned entry)
{
    if (!MapObject::make_from_entry(entry))
        return 0;
    for (int i = 0; i < 3; i++)
        clear(parts[i], g_null_object_unitbase);
    is_one_tile = 1;
    hit_points = max_hit_points = (WORD)entry_values[VALUE_HIT_POINTS];
    last_damage_puffs_tick = 0;
    seen_by = 0xffff;
    return 1;
}

int PlacedObject::own_put_at_tile(WORD x, WORD y, WORD z, BYTE facing, int how)
{
    BYTE turned[3];
    turned[2] = turned[1] = 0;
    Position position((WORD)((x << 8) + 0x80), (WORD)((y << 8) + 0x80), (WORD)(z << 13));
    turned[0] = facing;
    int result = place_at(&position, turned, how);
    join_numbered_objects();
    return result;
}

// As it's destroyed: its parts taken off the map and let go of
void PlacedObject::own_release_held()
{
    for (int i = 0; i < 3; i++)
        if (parts[i]) {
            parts[i]->parent = 0;
            parts[i]->take_off_map();
            clear(parts[i], g_null_object_unitbase);
        }
    MapObject::own_release_held();
}

// Taken away: its parts, itself from the objects by their number, and its
// place in the map
void PlacedObject::own_leave_map(int how)
{
    references++;
    for (int i = 0; i < 3; i++)
        if (parts[i]) {
            parts[i]->parent = 0;
            parts[i]->take_off_map();
            clear(parts[i], g_null_object_unitbase);
        }
    if (!how && (g_turn_flags & TURNS_NETWORK) && is_numbered())
        g_objects_by_number.remove(object_number, (ByDeleting *)0, (ByDeleting *)0);
    if (flags & FLAG_ON_MAP)
        place_at(&position, &heading, 2);
    MapObject::leave_map(how);
    give_up();
}

int PlacedObject::own_read(Stream *stream)
{
    int result = MapObject::own_read(stream);
    if (!result)
        return result;
    read_value(stream, hit_points);
    read_value(stream, max_hit_points);
    int i;
    for (i = 0; i < 3; i++)
        read_object(stream, parts[i]);
    for (i = 0; i < 2; i++)
        read_value(stream, last_visits[i]);
    read_value(stream, is_one_tile);
    read_value(stream, seen_by);
    read_value(stream, last_damage_puffs_tick);
    read_value(stream, cover);
    return 1;
}

int PlacedObject::own_write(Stream *stream)
{
    int result = MapObject::own_write(stream);
    if (!result)
        return result;
    write_value(stream, hit_points);
    write_value(stream, max_hit_points);
    int i;
    for (i = 0; i < 3; i++)
        stream->write_object(parts[i]);
    for (i = 0; i < 2; i++)
        write_value(stream, last_visits[i]);
    write_value(stream, is_one_tile);
    write_value(stream, seen_by);
    write_value(stream, last_damage_puffs_tick);
    write_value(stream, cover);
    return 1;
}

// Its number, in a multiplayer game
void PlacedObject::put_from_save()
{
    join_numbered_objects();
}

// Slots of the base's that say none: 49 to 61, 41 and 324
WORD MapObject::give_none()
{
    return 0;
}

BYTE MapObject::rotor_angle_drawn()
{
    return 0;
}

PlacedObject *PlacedObject::own_vehicle()
{
    return flags & FLAG_LIVE ? this : 0;
}

PlacedObject *PlacedObject::own_visit_once(int which)
{
    if (!(flags & FLAG_LIVE))
        return 0;
    if (last_visits[which] == *g_visit_counters[which])
        return 0;
    last_visits[which] = *g_visit_counters[which];
    return this;
}

int PlacedObject::footprint_at(int facing)
{
    return mesh->turned_footprints[facing >> 6];
}

void PlacedObject::own_move_by(int x, int y, int turn)
{
    MapObject::move_by(x, y, turn);
}

// Counted in its cell, for its player; an object of none, in the last
// player's place, only if it says it counts there
void PlacedObject::count_in_cell()
{
    if (player_part())
        count_in(position.x >> 10, position.y >> 10, player_part()->player_number);
    else if (counts_without_player())
        count_in(position.x >> 10, position.y >> 10, 15);
}

// Its place in the map: what's on its tiles, and its count in its cell
static __forceinline void off_map(PlacedObject *object)
{
    take_from_grid(object, -1, -1);
    if (object->player_part())
        count_out(object->position.x >> 10, object->position.y >> 10,
                  object->player_part()->player_number);
    else if (object->counts_without_player())
        count_out(object->position.x >> 10, object->position.y >> 10, 15);
}

static __forceinline void on_map(PlacedObject *object)
{
    put_in_grid(object, -1, -1);
    if (object->player_part())
        count_in(object->position.x >> 10, object->position.y >> 10,
                 object->player_part()->player_number);
    else if (object->counts_without_player())
        count_in(object->position.x >> 10, object->position.y >> 10, 15);
}

// On which side of a cell a tile is, by its place in it, in tiles
static __forceinline BYTE side(int across, int down)
{
    if (across < 0)
        return down < 0 ? 0x80 : down > 3 ? 4 : 0x10;
    if (across > 3)
        return down < 0 ? 0x20 : down > 3 ? 1 : 8;
    return down < 0 ? 0x40 : down > 3 ? 2 : 0x80;
}

// Which of the cells around the one a tile is in a cell is
static __forceinline BYTE side_of(int cell_x, int cell_y, int x, int y)
{
    int down = cell_y * 4 - (y & 3);
    int across = cell_x * 4 - (x & 3);
    return side(across, down);
}

// Put at a place, turned: what's bit 0 of the last argument, on the map
// there; bit 1, first taken off where it was. A footprint gets a part in each
// of the other cells it reaches into; those it has and no longer needs go.
// A bug of the game's: the parts' cells are compared by their number in the
// level less the tile's place in its cell, so away from the level's first
// cells each counts as the one across and down, whichever it is.
int PlacedObject::own_place_at(const Position *position, const BYTE *directions, int how)
{
    PlacedObject *held = 0;
    int off = (flags & FLAG_ON_MAP) && (how & 2);
    int on = how & 1;
    if (off)
        start(held, this);
    if (is_one_tile) {
        if (off) {
            if (on && !((this->position.x ^ position->x) & ~0x3ff)
                && !((position->y ^ this->position.y) & ~0x3ff)) {
                on = 0;
                off = 0;
            } else
                off_map(this);
        }
        if (!MapObject::place_at(position, directions, how)) {
            let_go(held);
            return 0;
        }
        if (on)
            on_map(this);
    } else {
        int across = 0;
        int down = 0;
        if (off) {
            if (!on)
                for (int i = 0; i < 3; i++)
                    if (parts[i])
                        remove_part_at(i);
            off_map(this);
        }
        if (!MapObject::place_at(position, directions, how)) {
            let_go(held);
            return 0;
        }
        if (on) {
            on_map(this);
            int x = high_byte(this->position.x);
            int y = high_byte(this->position.y);
            BYTE sides = sides_reached(mesh->turned_footprints[directions[0] >> 6], x, y);
            int i;
            for (i = 0; i < 3; i++)
                if (parts[i]) {
                    across = parts[i]->position.x >> 10;
                    down = parts[i]->position.y >> 10;
                    if (across == x >> 2 && down == y >> 2) {
                        remove_part_at(i);
                        continue;
                    }
                    BYTE at = side_of(across, down, x, y);
                    if (sides & at)
                        sides &= ~at;
                    else
                        remove_part_at(i);
                }
            BYTE bit = 1;
            for (i = 0; i < 8; i++, bit <<= 1)
                if (sides & bit) {
                    switch (sides & bit) {
                    case 0x80:
                        across = -1;
                        down = -1;
                        break;
                    case 0x40:
                        across = 0;
                        down = -1;
                        break;
                    case 0x20:
                        across = 1;
                        down = -1;
                        break;
                    case 0x10:
                        across = -1;
                        down = 0;
                        break;
                    case 8:
                        across = 1;
                        down = 0;
                        break;
                    case 4:
                        across = -1;
                        down = 1;
                        break;
                    case 2:
                        across = 0;
                        down = 1;
                        break;
                    case 1:
                        across = 1;
                        down = 1;
                        break;
                    }
                    add_part((x & ~3) + across * 4, (y & ~3) + down * 4,
                             this->position.z >> 13);
                }
        }
    }
    if (off) {
        if (!on)
            flags &= ~FLAG_ON_MAP;
        else
            flags |= FLAG_ON_MAP;
    } else if (on)
        flags |= FLAG_ON_MAP;
    let_go(held);
    return 1;
}

void PlacedObject::settle_unless_flying()
{
    if ((entry_values[VALUE_STANDS] & 3) && !(flags & FLAG_FALLING)) {
        if (IS_A(this, OBJECT_VEHICLE)) {
            int kind = entry_values[VALUE_MOVES] >> GOES_SHIFT & 7;
            if (kind == 3 || kind == 4 || kind == 5)
                return;
        }
        settle_on_ground(&position, &heading, 1, 0);
    }
}

// Shown at a tile, if the player whose view it is sees it and the tile's in
// the level shown
void PlacedObject::show_on_tile(BYTE kind, int x, int y, int layer, int shown)
{
    WORD bits;
    BYTE held;
    PlayerPart *part = player_part();
    if (part) {
        bits = part->player->player_bit;
        held = (BYTE)get_player_number();
    } else {
        bits = 0;
        held = 0x10;
    }
    if (is_seen_by(g_sight_shown_bit)
        && !(g_unseen_cells[layer][y >> 2][x >> 2] & g_shown_player->player_bit)
        && ((g_map_sight_players & bits) || !bits)) {
        POINT point;
        point.x = x;
        point.y = y;
        const RECT *edges = &g_map_level->edges;
        if (PtInRect(edges, point))
            mark_on_map(kind, bits, held, x, y, layer, shown);
    }
}

int PlacedObject::remove_part(UnitPart *part, int index)
{
    // The index found is dropped, as in CActive::own_remove_child
    int i;
    if (index == -1)
        for (i = 0; i < 3 && parts[i] != part; i++)
            ;
    if (index < 3 && parts[index] == part) {
        parts[index]->parent = 0;
        parts[index]->take_off_map();
        clear(parts[index], g_null_object_unitbase);
    }
    return 1;
}

int PlacedObject::remove_part_at(int index)
{
    if (index != -1) {
        parts[index]->parent = 0;
        parts[index]->take_off_map();
        clear(parts[index], g_null_object_unitbase);
        return 1;
    }
    for (int i = 0; i < 3; i++)
        if (parts[i]) {
            parts[i]->parent = 0;
            parts[i]->take_off_map();
            clear(parts[i], g_null_object_unitbase);
        }
    return 1;
}

// The bits of a footprint (GeometryMesh::turn_footprint's): its sixteen cells, four a row, from
// bit 15; the tile it stands on, in it: the row at bits 28 and 29, the
// column at bits 30 and 31
int PlacedObject::footprint_bits_at(int x, int y, unsigned layer)
{
    if ((unsigned)(position.z >> 13) != layer)
        return 0;
    DWORD footprint = mesh->turned_footprints[heading >> 6];
    int column = (footprint >> 30) - (high_byte(position.x)) + x;
    int row = ((footprint >> 28) & 3) - (high_byte(position.y)) + y;
    if ((column & ~3) || (row & ~3))
        return 0;
    return (footprint & (1 << (15 - row * 4 - column)) & 0xffff) != 0;
}

int PlacedObject::stands_on(int x, int y)
{
    DWORD footprint = mesh->turned_footprints[heading >> 6];
    int column = (footprint >> 30) + x;
    int row = ((footprint >> 28) & 3) + y;
    if ((column & ~3) || (row & ~3))
        return 0;
    return (footprint & (1 << (15 - row * 4 - column)) & 0xffff) != 0;
}

// Hit: the damage less its armour (value 16, in hundredths), unless the kinds
// have bit 0. Below half its hit points it smokes, at most once in 100 ticks
int PlacedObject::take_hit(const Position *position, int part, int amount, int kinds)
{
    int damage;
    if (!(kinds & 1))
        damage = (int)(100 - entry_values[0x40 / 4]) * amount / 100;
    else
        damage = amount;
    hit_points -= damage;
    if ((short)hit_points <= 0) {
        hit_points = 0;
        tell_and_destroy(0, kinds);
        return 1;
    }
    if (hit_points < max_hit_points / 2 && entry_values[VALUE_DAMAGE_EFFECT] != -1
        && g_world_tick > (unsigned)(last_damage_puffs_tick + 100)) {
        last_damage_puffs_tick = g_world_tick;
        make_damage_puffs(position, part);
    }
    return 0;
}

WORD PlacedObject::own_max_hp()
{
    return max_hit_points;
}

int PlacedObject::is_seen_by(WORD bits)
{
    return seen_by & bits;
}

// Its height on top: its mesh's first cell's above it
int PlacedObject::height_of_top()
{
    return (WORD)mesh->footprint_heights[0] * 2 + position.z;
}

int PlacedObject::move_to_tile(int x, int y, int layer, int facing)
{
    put_at_tile(x, y, layer, facing, 3);
    return 1;
}

// The ground's height at a point, and the water's; how deep a vehicle may
// go in it. put_on_ground_or_water gives the higher of the two
extern "C" int __stdcall put_on_ground(Position *position);
extern "C" int __stdcall put_on_water(Position *position);
extern "C" int g_floating_depth;

extern "C" int __stdcall put_on_ground_or_water(Position *position)
{
    int ground = put_on_ground(position);
    int water = put_on_water(position);
    if (water - g_floating_depth < ground)
        position->z = (position->z & 0xe000) | ground;
    else
        position->z = (position->z & 0xe000) | (water - g_floating_depth);
    return position->z;
}

// What stands on a tile's layer, set
static __forceinline void stand(int what, int x, int y, int layer)
{
    DWORD *tile = &g_tiles[y][x];
    int shift = layer * 3 + 12;
    *tile = *tile & ~(7 << shift) | what << shift;
}

void PlacedObject::set_footprint_tiles(int what, int x, int y, int layer, int facing)
{
    if (layer == -1 || y == -1 || x == -1) {
        x = high_byte(position.x);
        y = high_byte(position.y);
        layer = position.z >> 13;
    }
    if (is_one_tile) {
        stand(what, x, y, layer);
        return;
    }
    if (facing == -1)
        facing = heading;
    int bit = 0x8000;
    DWORD footprint = mesh->turned_footprints[facing >> 6];
    int row_at = (footprint >> 28) & 3;
    int column_at = footprint >> 30;
    footprint &= 0xffff;
    for (int row = 0; row < 4; row++)
        for (int column = 0; column < 4; column++) {
            if (bit & footprint)
                stand(what, column - column_at + x, row - row_at + y, layer);
            bit >>= 1;
        }
}

// By the kind of ground (its bits 0 to 3): vehicles by what they drive on,
// others by the bit 0x800
HeightFunction PlacedObject::height_function(int kind)
{
    HeightFunction height = put_on_ground;
    if (IS_A(this, OBJECT_VEHICLE)) {
        if ((kind == 8 && (entry_values[VALUE_SPEED_ON_WATER]
            || entry_values[VALUE_MOVES] & MOVES_PUT_ANYWHERE))
            || ((kind == 9 || kind == 10)
                && (entry_values[VALUE_SPEED_ON_WATER_2]
                    || entry_values[VALUE_MOVES] & MOVES_PUT_ANYWHERE)))
            height = put_on_water;
        if (kind == 6 && (entry_values[VALUE_SPEED_ON_WATER]
            || entry_values[VALUE_MOVES] & MOVES_PUT_ANYWHERE))
            return put_on_ground_or_water;
    } else if (IS_A(this, OBJECT_MINE)
        && (kind == 8 || kind == 9 || kind == 10))
        return put_on_water;
    return height;
}

extern "C" WORD g_water_kinds;          // the kinds of ground with water, by bit
extern "C" int g_shadow_flying_height;  // how high above the ground the flying ones are

// How high it is at a tile: on a bridge, as high as the bridge; by the kind
// it is (VALUE_STANDS), higher by the height it flies at, or lower by
// how deep it goes in water
int PlacedObject::height_on_tile(int x, int y, int layer)
{
    CountedObject *bridge = 0;
    int kind = entry_values[VALUE_STANDS];
    int height;
    if (layer)
        height = 0x800;
    else {
        int ground = g_tiles[y][x] & 0xf;
        if (ground == 5) {
            bridge_part_at(x, y, 0, &bridge);
            height = ((PlacedObject *)bridge)->position.z;
        } else {
            HeightFunction function = height_function(ground);
            Position position(x * 256 + 0x80, y * 256 + 0x80, 0);
            height = function(&position);
            if (kind == 1 && function == put_on_water)
                height -= g_floating_depth;
        }
    }
    if (kind == 2)
        height += g_shadow_flying_height;
    let_go(bridge);
    return height;
}

// The function that gives a point's height, by the kind of ground
static __forceinline HeightFunction height_on(int ground)
{
    if ((g_water_kinds & 1 << ground) || ground == 14)
        return put_on_water;
    return ground == 6 ? put_on_ground_or_water : put_on_ground;
}

// How high a tile is on the surface: the bridge there, the water on what's
// under it, or the ground
extern "C" int __stdcall ground_height_at(int x, int y)
{
    CountedObject *bridge = 0;
    int height;
    int ground = g_tiles[y][x] & 0xf;
    if (ground == 5) {
        bridge_part_at(x, y, 0, &bridge);
        height = ((PlacedObject *)bridge)->position.z;
    } else {
        HeightFunction function = height_on(ground);
        Position position(x * 256 + 0x80, y * 256 + 0x80, 0);
        height = function(&position);
    }
    let_go(bridge);
    return height;
}

void PlacedObject::set_position(const Position *position)
{
    this->position.x = position->x;
    this->position.y = position->y;
    this->position.z = position->z;
}

// The ways its tiles shut opened again: those between them and their
// neighbours', and those across a corner where neither tile beside it is
// blocked and its mesh has nothing there
#define SHUT(way_x, way_y, shift) g_tiles[way_y][way_x] &= ~(1 << (shift));

static __forceinline bool is_blocked(DWORD tile, int layer)
{
    return (tile >> (layer * 3 + 12) & 7) == 4 || (layer == 0 && (tile & 15) == 5);
}

void PlacedObject::leave_ways()
{
    if (IS_A(this, OBJECT_VEHICLE))
        return;
    int x = high_byte(position.x);
    int y = high_byte(position.y);
    int layer = position.z >> 13;
    int facing = heading >> 6;
    int bit = 0x8000;
    DWORD footprint = mesh->turned_footprints[facing];
    unsigned __int64 corners = mesh->turned_cell_flags[facing].cells;
    unsigned __int64 corner = (unsigned __int64)0x80000000 << 32;
    int at = 63;
    x -= footprint >> 30;
    y -= (footprint >> 28) & 3;
    footprint &= 0xffff;
    for (int row = 0; row < 4; row++)
        for (int column = 0; column < 4; column++) {
            if (bit & footprint) {
                int tile_x = x + column;
                int tile_y = y + row;
                SHUT(tile_x, tile_y, (layer * 2 + 2) * 2)
                SHUT(tile_x + 1, tile_y, (layer * 2 + 2) * 2 + 1)
                SHUT(tile_x, tile_y + 1, (layer * 2 + 2) * 2)
                SHUT(tile_x, tile_y, (layer * 2 + 2) * 2 + 1)
                SHUT(tile_x, tile_y, (layer * 2 + 3) * 2)
                SHUT(tile_x, tile_y, (layer * 2 + 3) * 2 + 1)
                SHUT(tile_x - 1, tile_y + 1, (layer * 2 + 3) * 2 + 1)
                SHUT(tile_x + 1, tile_y + 1, (layer * 2 + 3) * 2)
                if (!is_blocked(g_tiles[tile_y - 1][tile_x], layer)
                    && !is_blocked(g_tiles[tile_y][tile_x - 1], layer)
                    && !((corner & corners) >> at))
                    SHUT(tile_x - 1, tile_y, (layer * 2 + 3) * 2 + 1)
                corner >>= 1;
                at--;
                if (!is_blocked(g_tiles[tile_y][tile_x + 1], layer)
                    && !is_blocked(g_tiles[tile_y - 1][tile_x], layer)
                    && !((corner & corners) >> at))
                    SHUT(tile_x + 1, tile_y, (layer * 2 + 3) * 2)
                corner >>= 1;
                at--;
                if (!is_blocked(g_tiles[tile_y + 1][tile_x], layer)
                    && !is_blocked(g_tiles[tile_y][tile_x + 1], layer)
                    && !((corner & corners) >> at))
                    SHUT(tile_x, tile_y + 1, (layer * 2 + 3) * 2 + 1)
                corner >>= 1;
                at--;
                if (!is_blocked(g_tiles[tile_y][tile_x - 1], layer)
                    && !is_blocked(g_tiles[tile_y + 1][tile_x], layer)
                    && !((corner & corners) >> at))
                    SHUT(tile_x, tile_y + 1, (layer * 2 + 3) * 2)
                corner >>= 1;
                at--;
            } else {
                corner >>= 4;
                at -= 4;
            }
            bit >>= 1;
        }
}

extern "C" WORD g_ground_height[256][256];  // the ground's height, by tile
extern "C" float g_cosines[256];        // the sine and the cosine of an angle
extern "C" float g_sines[256];
extern "C" int g_hover_sway;            // how far one hovering sways

template <class T>
static __forceinline const T &greater_of(const T &a, const T &b)
{
    return a < b ? b : a;
}

// A slope's angle, in 256ths of a turn
static __forceinline BYTE tilt_of(int rise, int length)
{
    return (BYTE)(int)(atan2(rise, length) * 40.74486710170301);
}

// Put as high as the ground is under it, and turned as the ground slopes: its
// position's height, and its pitch and roll (facing's second and third) unless
// only the height's asked for. What hovers sways; what flies keeps its own roll.
// Without a, places above water, on bridges and under ground are left alone.
// Gives the height
int PlacedObject::settle_on_ground(Position *position, BYTE *facing, int everywhere,
    int only_height)
{
    int x = high_byte(position->x);
    int y = high_byte(position->y);
    int layer = position->z >> 13;
    int highest = 0;                    // the corner
    int corners[2][2] = { { 0, 1 }, { 2, 3 } };
    Position point(0, 0, 0);
    CountedObject *bridge = 0;
    int most = -1;
    int under = ground(g_tiles[y][x], layer);
    int height = 0;
    int kind = entry_values[VALUE_STANDS];
    if (!layer && under != 5) {
        HeightFunction function = height_function(under);
        height = function(position);
        float across = g_sines[facing[0]];
        float down = g_cosines[facing[0]];
        const WORD *extent = mesh->top_extent;
        int way[4];
        way[0] = (int)(extent[2] * across - extent[0] * down);
        way[1] = (int)(extent[1] * across + extent[2] * down);
        way[2] = (int)(extent[3] * across + extent[1] * down);
        way[3] = (int)(extent[3] * down - extent[0] * across);
        point.z = position->z;
        int heights[5];                 // the last isn't set, but read
#ifdef PORT
        heights[4] = 0;
#endif
        for (int i = 0; i < 2; i++) {
            int to_x = way[corners[i][0]];
            int to_y = way[corners[i][1]];
            point.x = position->x + to_x;
            point.y = position->y - to_y;
            heights[i] = function(&point);
            if (heights[i] > most) {
                highest = i;
                most = heights[i];
            }
            point.x = position->x - to_x;
            point.y = position->y + to_y;
            heights[i + 2] = function(&point);
            if (heights[i + 2] > most) {
                most = heights[i + 2];
                highest = i + 2;
            }
        }
        height = greater_of(greater_of(height, (heights[0] + heights[2]) / 2),
                            (heights[3] + heights[1]) / 2);
        if (!only_height) {
            int second = highest & 1 ? (heights[2] <= heights[4] ? 4 : 2)
                : (heights[1] <= heights[3] ? 3 : 1);
            if (highest > second) {
                int other = highest;
                highest = second;
                second = other;
            }
            int pitch;
            int roll;
            if (highest == 0) {
                if (second == 1) {
                    pitch = (heights[0] + heights[1]) / 2 - height;
                    roll = (heights[0] - heights[1]) / 2;
                } else {
                    pitch = (heights[0] - heights[3]) / 2;
                    roll = (heights[0] + heights[3]) / 2 - height;
                }
            } else if (highest == 1) {
                pitch = (heights[1] - heights[2]) / 2;
                roll = height - (heights[2] + heights[1]) / 2;
            } else {
                pitch = height - (heights[2] + heights[3]) / 2;
                roll = (heights[3] - heights[2]) / 2;
            }
            facing[1] = tilt_of(pitch, mesh->top_extent[2]);
            if (kind == 1)
                facing[2] = tilt_of(roll, mesh->top_extent[0]);
            else if (kind == 3 && !((x * y ^ g_world_tick) & 8)) {
                BYTE angle = tilt_of(roll, mesh->top_extent[0]);
                signed char now = this->roll;
                if (now - angle > g_hover_sway)
                    facing[2] = angle + g_hover_sway;
                else if (angle - now > g_hover_sway)
                    facing[2] = angle - g_hover_sway;
                else
                    facing[2] = now;
                angle += g_hover_sway;
                g_random_state = g_random_state * 0x343fd + 0x269ec3;
                int by = (g_random_state >> 16 & 0x7fff) * g_hover_sway * 3 / 0x7fff;
                if (by < (signed char)angle - (signed char)facing[2])
                    facing[2]++;
                else if (by < g_hover_sway * 2)
                    facing[2]--;
            }
        }
        if (kind == 1) {
            if (function == put_on_water)
                height -= g_floating_depth;
        } else if (kind == 2)
            height += g_shadow_flying_height;
        position->z = (position->z & 0xe000) | height;
    } else if (everywhere) {
        if (layer) {
            height = 0x800;
            position->z = (position->z & 0xe000) | height;
            if (kind == 2)
                height += g_shadow_flying_height;
            if (!only_height) {
                facing[2] = 0;
                facing[1] = 0;
            }
        } else if (under == 5) {
            bridge_part_at(x, y, 0, &bridge);
            height = bridge ? ((PlacedObject *)bridge)->position.z : g_ground_height[y][x];
            position->z = (position->z & 0xe000) | height;
            if (kind == 2)
                height += g_shadow_flying_height;
            if (!only_height) {
                facing[2] = 0;
                facing[1] = 0;
            }
        }
    }
    if (!only_height && kind == 2) {
        const Vehicle *vehicle = (const Vehicle *)this;
        if (vehicle->step_x == 0 && vehicle->step_y == 0)
            facing[2] = 0;
        else
            facing[2] = vehicle->step_roll;
    }
    let_go(bridge);
    return height;
}

int PlacedObject::add_part(int x, int y, int layer)
{
    for (int i = 0; i < 3; i++)
        if (!parts[i]) {
            UnitPart *part = (UnitPart *)allocate_cleared(sizeof(UnitPart));
            if (part)
                part = part->construct();
            if (!part)
                return 0;
            if (parts[i])
                parts[i]->give_up();
            parts[i] = part;
            if (!parts[i]->make_for(this))
                return 0;
            parts[i]->put_at_tile(x, y, layer, 0, 1);
            return 1;
        }
    return 0;
}

BYTE PlacedObject::sides_reached(DWORD footprint, int x, int y)
{
    BYTE sides = 0;
    x = (x & 3) - (footprint >> 30);
    y = (y & 3) - ((footprint >> 28) & 3);
    int bit = 0x8000;
    footprint &= 0xffff;
    for (int row = 0; row < 4; row++)
        for (int i = 0; i < 4; i++) {
            if ((footprint & bit) && (((x + i) & ~3) || ((y + row) & ~3)))
                sides |= side(x + i, y + row);
            bit >>= 1;
        }
    return sides;
}

// Its place, and more
static __forceinline void place_with(const Position &place, const Position &more,
                                     Position *out)
{
    out->copy(place);
    out->add(more);
}

void PlacedObject::own_get_position(int slot, Position *out)
{
    Position at(0, 0, 0);
    mesh->position_of_slot(slot + 24, heading, &at);
    place_with(position, at, out);
}

void PlacedObject::own_get_target_point(Position *out)
{
    out->x = position.x;
    out->y = position.y;
    out->z = position.z + mesh->footprint_heights[0];
}

int PlacedObject::own_nearest_target_point(const Position *from, Position *out)
{
    Position at(0, 0, 0);
    mesh->position_of_slot(24, heading, &at);
    place_with(position, at, out);
    return 0;
}

void PlacedObject::exit_point(int slot, Position *out)
{
    Position at(0, 0, 0);
    mesh->position_of_slot(slot + 28, heading, &at);
    place_with(position, at, out);
}

int PlacedObject::own_nearest_exit_point(const Position *from, Position *out)
{
    Position at(0, 0, 0);
    mesh->position_of_slot(28, heading, &at);
    place_with(position, at, out);
    return 0;
}

void PlacedObject::make_damage_puffs(const Position *position, int slot)
{
    Position at(0, 0, 0);
    PuffSource *puffs = (PuffSource *)allocate_puff_source(sizeof(PuffSource));
    puffs = puffs ? puffs->construct() : 0;
    puffs->make_from_entry(entry_values[VALUE_DAMAGE_EFFECT]);
    puffs->set_seen_by(players_seeing());
    if (slot == -1)
        nearest_exit_point(position, &at);
    else
        exit_point(slot, &at);
    puffs->place_at(&at, &heading, 1);
    if (IS_A(this, OBJECT_VEHICLE) || is_wall()) {
        puffs->go_with_followed();
        puffs->follow(this);
    }
    release(puffs);
}

int PlacedObject::own_take_shot(Shot *shot, const Position *position, int part,
                                int amount, int kinds, int *held, int now)
{
    *held = 0;
    if (now && shot->effect_kind() == 1)
        cover = 0;
    if (shot->effect_kind() != 12)
        return PlacedObject::take_hit(position, part, amount, kinds);
    return 0;
}

int PlacedObject::take_plain_hit(int amount)
{
    return PlacedObject::take_hit(&position, 0, amount, 4);
}

// A mask's bits' values in a table joined, from bit 15 down
static __forceinline void join(const unsigned __int64 *table, unsigned bits,
                               unsigned __int64 *joined)
{
    unsigned bit = 0x8000;
    *joined = 0;
    for (int i = 0; i < 16; i++, bit >>= 1)
        if (bits & bit)
            *joined |= table[i];
}

// Four rows of four bits put at the middle of eight of eight
static __forceinline void spread(unsigned bits, unsigned __int64 *rows)
{
    *rows = 0;
    for (int at = 9; at < 41; at += 8) {
        *rows |= (unsigned __int64)(bits & 0xf) << at;
        bits >>= 4;
    }
}

extern "C" const unsigned __int64 g_footprint_part_rows[16];
extern "C" void __stdcall spread_footprint(unsigned bits, unsigned __int64 *joined)
{
    join(g_footprint_part_rows, bits, joined);
}

extern "C" void __stdcall turned_footprint_rows(unsigned bits, unsigned __int64 *rows)
{
    spread(bits, rows);
}

// The edges of the bits set in eight rows of eight, from the top left at a
// point: the last column and row of each outside
extern "C" void __stdcall edges_of_bits(unsigned __int64 bits, int x, int y, RECT *edges)
{
    int left = 6;
    int right = -1;
    int top = 6;
    int bottom = -1;
    for (int row = 0; row < 6; row++)
        for (int column = 0; column < 6; column++)
            if (((unsigned __int64)1 << (45 - row * 8 - column)) & bits) {
                if (column < left)
                    left = column;
                if (column > right)
                    right = column;
                if (row < top)
                    top = row;
                if (row > bottom)
                    bottom = row;
            }
    edges->left = left + x;
    edges->right = right + x + 1;
    edges->top = top + y;
    edges->bottom = bottom + y + 1;
}

int PlacedObject::distance_to_footprint(int to_x, int to_y, int to_layer)
{
    return is_beside_at(high_byte(position.x), high_byte(position.y), position.z >> 13,
                        heading, to_x, to_y, to_layer);
}

// A tile's bits in eight rows of eight, by a footprint's bit: itself and the
// four beside it
extern "C" const unsigned __int64 g_tiles_beside[16];

// Whether a point is beside its footprint, on one of the four sides
int PlacedObject::is_beside_at(int x, int y, int layer, BYTE facing, int to_x, int to_y,
    int to_layer)
{
    if (is_one_tile) {
        if ((size_of(to_x - x) == 1 && size_of(to_y - y) == 0 || size_of(to_x - x) == 0
            && size_of(to_y - y) == 1)
            && to_layer == layer)
            return 1;
        return 0;
    }
    if (to_layer != layer)
        return 0;
    DWORD footprint = mesh->turned_footprints[facing >> 6];
    int left = footprint >> 30;
    int top = (footprint >> 28) & 3;
    footprint &= 0xffff;
    int column = to_x - x + left + 1;
    int row = to_y - y + top + 1;
    if (column < 0 || column > 5 || row < 0 || row > 5)
        return 0;
    unsigned __int64 around;
    unsigned __int64 under;
    join(g_tiles_beside, footprint, &around);
    spread(footprint, &under);
    if (((unsigned __int64)1 << (45 - row * 8 - column)) & ~under & around)
        return 1;
    return 0;
}

int PlacedObject::find_tile_beside(const Position *from, int kind, Position *found)
{
    return find_tile_beside_at(high_byte(position.x), high_byte(position.y), position.z >> 13,
                               heading, from, kind, -1, -1, -1, -1, found);
}

int PlacedObject::find_tile_beside_but(const Position *from, int kind, int not_x, int not_y, int nor_x,
    int nor_y,
                                       Position *found)
{
    return find_tile_beside_at(high_byte(position.x), high_byte(position.y), position.z >> 13,
                               heading, from, kind, not_x, not_y, nor_x, nor_y, found);
}

// Whether something of a kind can stand on a tile's ground: 0 on land, 2 on
// water, 1 on either
static __forceinline bool can_stand(int column, int row, int layer, int kind)
{
    if (kind == 0)
        return ((WORD)g_ground_kinds_to_stand & 1 << ground(g_tiles[row][column], layer)) != 0;
    if (kind == 2)
        return (g_water_kinds & 1 << ground(g_tiles[row][column], layer)) != 0;
    if (kind == 1)
        return ((WORD)g_ground_kinds_to_stand & 1 << ground(g_tiles[row][column], layer))
            || (g_water_kinds & 1 << ground(g_tiles[row][column], layer));
    return false;
}

// About how far a point is from a tile's middle
static __forceinline int far_from(const Position *from, int column, int row)
{
    int down = size_of(from->y - row * 256 - 0x80);
    int across = size_of(from->x - column * 256 - 0x80);
    return across < down ? across / 2 + down : down / 2 + across;
}

#define FOUND(column, row)                                                     \
    {                                                                          \
        any = 1;                                                               \
        nearest = away;                                                         \
        found->x = (WORD)(column);                                             \
        found->y = (WORD)(row);                                                \
        found->z = (WORD)layer;                                                \
    }

// A tile taken if it's the nearest: a free one, or the point's own; or, while
// there's none of those, one something small or passing stands on
#define TRY_TILE(column, row)                                                  \
    if (!(not_x != -1 && (column) == not_x && (row) == not_y)                                       \
        && !(nor_x != -1 && (column) == nor_x && (row) == nor_y)) {                                 \
        if (can_stand(column, row, layer, kind)) {                                    \
            int what = g_tiles[row][column] >> (layer * 3 + 12) & 7;                                \
            if (!what || ((column) == from->tile_x() && (row) == from->tile_y())) {    \
                any = 1;                                                       \
                int away = far_from(from, column, row);                         \
                if (first || away < nearest) {                                  \
                    first = 0;                                                 \
                    FOUND(column, row)                                         \
                }                                                              \
            } else if (first && (what == 2 || what == 1)) {                    \
                any = 1;                                                       \
                int away = far_from(from, column, row);                         \
                if (away < nearest)                                             \
                    FOUND(column, row)                                         \
            }                                                                  \
        }                                                                      \
    }

// The tile beside its footprint nearest to a point, on the four sides, that
// something of a kind can stand on; not_x and not_y, nor_x and nor_y: two that won't do, or -1
int PlacedObject::find_tile_beside_at(int x, int y, int layer, BYTE facing, const Position *from,
                                      int kind, int not_x, int not_y, int nor_x, int nor_y,
                                   Position *found)
{
    int nearest = 0x7fffffff;
    int any = 0;
    int first = 1;
    if (is_one_tile) {
        for (int row = y - 1; row <= y + 1; row++)
            for (int column = x - 1; column <= x + 1; column++)
                if (column == x ? row != y : row == y)
                    TRY_TILE(column, row)
        if (any)
            return 1;
        return 0;
    }
    DWORD footprint = mesh->turned_footprints[facing >> 6];
    int left = footprint >> 30;
    int top = (footprint >> 28) & 3;
    footprint &= 0xffff;
    unsigned __int64 around;
    unsigned __int64 under;
    join(g_tiles_beside, footprint, &around);
    spread(footprint, &under);
    around &= ~under;
    for (int down = 0; down < 6; down++)
        for (int across = 0; across < 6; across++)
            if (((unsigned __int64)1 << (45 - down * 8 - across)) & around) {
                int column = across + x - left - 1;
                int row = down + y - top - 1;
                TRY_TILE(column, row)
            }
    return any != 0;
}

#define FOUND_FLATTER(column, row)                                             \
    {                                                                          \
        rough = slope;                                                         \
        FOUND(column, row)                                                     \
    }

// How steep the ground is at a tile's corners, those of the footprint as high
// as it is to stand: nothing below 32, and the most of all by the shore
#define SLOPE_AT                                                               \
    int slope = high - low;                                                    \
    if (layer == 0 && (g_tiles[row][column] & 15) == 6)                                             \
        slope = 0x7fffffff;                                                    \
    else if (slope < 0x20)                                                     \
        slope = 0;

// The same for one to be built at a height: the flattest first
int PlacedObject::find_flat_tile_beside(int x, int y, int layer, BYTE facing, const Position *from,
                                        int kind, int height, int not_x, int not_y, int nor_x, int nor_y,
                                        Position *found)
{
    int rough = 0x7fffffff;
    int nearest = 0x7fffffff;
    RECT edges = { 0, 0, 0, 0 };
    int any = 0;
    int first = 1;
    DWORD footprint = mesh->turned_footprints[facing >> 6];
    int left = footprint >> 30;
    int top = (footprint >> 28) & 3;
    footprint &= 0xffff;
    unsigned __int64 around;
    unsigned __int64 under;
    join(g_tiles_beside, footprint, &around);
    spread(footprint, &under);
    around &= ~under;
    edges_of_bits(under, x - left - 1, y - top - 1, &edges);
    for (int down = 0; down < 6; down++)
        for (int across = 0; across < 6; across++) {
            if (!(((unsigned __int64)1 << (45 - down * 8 - across)) & around))
                continue;
            int column = across - left + x - 1;
            int row = down - top + y - 1;
            if ((not_x != -1 && column == not_x && row == not_y)
                || (nor_x != -1 && column == nor_x && row == nor_y))
                continue;
            if (!can_stand(column, row, layer, kind))
                continue;
            int low = 0x7fffffff;
            int high = 0x80000000;
            for (int j = row; j <= row + 1; j++)
                for (int i = column; i <= column + 1; i++) {
                    int here;
                    if (i >= edges.left && i <= edges.right && j >= edges.top && j <= edges.bottom)
                        here = height;
                    else
                        here = layer == 0 ? g_ground_height[j][i] : 0x800;
                    if (here < low)
                        low = here;
                    if (here > high)
                        high = here;
                }
            int what = g_tiles[row][column] >> (layer * 3 + 12) & 7;
            if (!what || (column == from->tile_x() && row == from->tile_y())) {
                any = 1;
                SLOPE_AT
                int away = far_from(from, column, row);
                if (first || slope < rough || (slope == rough && away < nearest)) {
                    first = 0;
                    FOUND_FLATTER(column, row)
                }
            } else if (first && (what == 2 || what == 1)) {
                any = 1;
                SLOPE_AT
                int away = far_from(from, column, row);
                if (slope < rough || (slope == rough && away < nearest))
                    FOUND_FLATTER(column, row)
            }
        }
    return any != 0;
}

BYTE PlacedObject::direction_from(int to_x, int to_y, int to_layer)
{
    return direction_from_at(high_byte(position.x), high_byte(position.y), position.z >> 13,
                             heading, to_x, to_y, to_layer);
}

// The way to a point beside its footprint, on one of the four sides, from
// the tile of it that's beside; and from its own tile to any other
BYTE PlacedObject::direction_from_at(int x, int y, int layer, BYTE facing, int to_x, int to_y,
    int to_layer)
{
    if (is_one_tile) {
        if (size_of(x - to_x) == 0)
            return (y < to_y) - 1 & 0x80;
        if (size_of(y - to_y) == 0)
            return ((x >= to_x) - 1 & 0x80) + 0x40;
        return angle_of(x - to_x, y - to_y);
    }
    DWORD footprint = mesh->turned_footprints[facing >> 6];
    int left = footprint >> 30;
    int top = (footprint >> 28) & 3;
    footprint &= 0xffff;
    int bit = 0x8000;
    for (int row = 0; row < 4; row++)
        for (int column = 0; column < 4; column++) {
            if (footprint & bit) {
                int across = x - left + column;
                int down = y - top + row;
                if (size_of(across - to_x) == 0 && size_of(down - to_y) == 1)
                    return (down < to_y) - 1 & 0x80;
                if (size_of(down - to_y) == 0 && size_of(across - to_x) == 1)
                    return ((across >= to_x) - 1 & 0x80) + 0x40;
            }
            bit >>= 1;
        }
    return angle_of(x - to_x, y - to_y);
}

WORD PlacedObject::own_get_hp()
{
    return hit_points;
}

WORD PlacedObject::own_players_seeing()
{
    return seen_by;
}

// No shot is drawn off by it
BYTE PlacedObject::own_answer_shot(CountedObject *object)
{
    return 0;
}

// The code is a player's too (Player::has_units_limit): the linker kept one
int PlacedObject::get_object_number()
{
    return object_number;
}

void PlacedObject::set_hp(WORD hp)
{
    hit_points = hp;
}

void PlacedObject::set_seen_by(WORD bits)
{
    seen_by = bits;
}

// Two tiles a byte, the even one in the high four bits: 0, or how many 64s
// a value is over 0x180, rounded up
static __forceinline void set_half(int x, int y, BYTE value)
{
    BYTE *half = &g_tile_nibbles[y][x / 2];
    *half = (*half & (0xf << (x % 2 ? 4 : 0))) | (value << (x % 2 ? 0 : 4));
}

void PlacedObject::set_tile_height_over(int on, int x, int y, int value)
{
    if (on) {
        if (value > 0x180) {
            int over = value - 0x180;
            int level = over / 64;
            if (level * 64 < over)
                level++;
            set_half(x, y, (BYTE)level);
        }
    } else
        set_half(x, y, 0);
}


// By tile, y first: the ground's height, and by layer the height of what's on
// it
extern "C" WORD g_ground_height[256][256];
extern "C" WORD g_heights_reached[2][256][256];

// What stands on a tile set, and so high above it
void PlacedObject::set_tile_occupant(int what, int x, int y, int layer, int height)
{
    int shift = layer * 3 + 12;
    g_tiles[y][x] = (g_tiles[y][x] & ~(7 << shift)) | what << shift;
    if (what) {
        int ground = layer == 0 ? g_ground_height[y][x] : 0x800;
        g_heights_reached[layer][y][x] = ground + height;
    } else
        g_heights_reached[layer][y][x] = layer == 0 ? g_ground_height[y][x] : 0x800;
    if (layer == 0 && height > 0x180) {
        if (what) {
            int over = height - 0x180;
            int level = over / 64;
            if (level * 64 < over)
                level++;
            set_half(x, y, (BYTE)level);
        } else
            set_half(x, y, 0);
    }
}

// An area a tile wider on each side, within the level's edges; the last
// column and row in it
static __forceinline void widen(const RECT *area, RECT *wide)
{
    RECT edges = g_current_level->edges;
    wide->left = area->left > edges.left ? area->left - 1 : edges.left;
    wide->right = area->right < edges.right - 1 ? area->right + 1 : edges.right - 1;
    wide->top = area->top > edges.top ? area->top - 1 : edges.top;
    wide->bottom = area->bottom < edges.bottom - 1 ? area->bottom + 1 : edges.bottom - 1;
}

// leave_ways of what stands in an area on a layer, if it has ways: 1 if there
// was any
extern "C" int __stdcall leave_ways_in_area(const RECT *area, int layer)
{
    PlacedObject *object = 0;
    RECT wide;
    widen(area, &wide);
    int bottom = wide.bottom >> 2;
    int top = wide.top >> 2;
    int left = wide.left >> 2;
    int right = wide.right >> 2;
    int found = 0;
    for (int y = top; y <= bottom; y++) {
        int at = y * GRID_WIDTH + left;
        for (int x = left; x <= right; x++, at++) {
            CellArray *&cell = g_cells[at];
            int i = -1;
            while (List<ByDestructor>::next_live(cell, i)) {
                PlacedObject *old = object;
                start(object, ((MapObject *)cell->elements[i])->vehicle());
                let_go(old);
                if (!object->FUN_00557310_s355())
                    continue;
                Position position(object->position.x, object->position.y,
                                  object->position.z);
                if (object->is_one_tile) {
                    int tile_x = position.tile_x();
                    int tile_y = position.tile_y();
                    if (tile_x >= wide.left && tile_x <= wide.right && tile_y >= wide.top
                        && tile_y <= wide.bottom && position.layer() == layer) {
                        object->leave_ways();
                        found = 1;
                    }
                } else if (position.layer() == layer) {
                    object->leave_ways();
                    found = 1;
                }
            }
        }
    }
    let_go(object);
    return found;
}

// Slot 320 called of all that stands there
extern "C" int __stdcall settle_all_in(const RECT *area, int layer)
{
    PlacedObject *object = 0;
    RECT wide;
    widen(area, &wide);
    int bottom = wide.bottom >> 2;
    int top = wide.top >> 2;
    int left = wide.left >> 2;
    int right = wide.right >> 2;
    int found = 0;
    for (int y = top; y <= bottom; y++) {
        int at = y * GRID_WIDTH + left;
        for (int x = left; x <= right; x++, at++) {
            CellArray *&cell = g_cells[at];
            int i = -1;
            while (List<ByDestructor>::next_live(cell, i)) {
                PlacedObject *old = object;
                start(object, ((MapObject *)cell->elements[i])->vehicle());
                let_go(old);
                Position position(object->position.x, object->position.y,
                                  object->position.z);
                if (object->is_one_tile) {
                    int tile_x = position.tile_x();
                    int tile_y = position.tile_y();
                    if (!(tile_x >= wide.left && tile_x <= wide.right && tile_y >= wide.top
                          && tile_y <= wide.bottom))
                        continue;
                }
                if (position.layer() == layer) {
                    object->settle_unless_flying();
                    found = 1;
                }
            }
        }
    }
    let_go(object);
    return found;
}
