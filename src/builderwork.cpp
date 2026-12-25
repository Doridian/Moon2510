// The vehicles that build (BuilderVehicle, src/builder.h): made and let go
// of, the step of their work, what it starts with and where it's done from
#include <windows.h>
#include <string.h>
#include "builder.h"
#include "angles.h"
#include "arrays.h"
#include "building.h"
#include "player.h"
#include "script.h"
#include "buildingkind.h"
#include "unitvalues.h"
#include "unitactions.h"
#include "builderwork.h"

#pragma inline_depth(255)

// What changes a corner's array's base, by the vtable its destructor stores
class GroundPointArrayBase { public: static const Vftable vftable; };

// By tile: the terrain's kinds, bits 0 to 2, the water's and the ground's
// height
extern "C" BYTE g_terrain_kinds[256][256];
extern "C" WORD g_water_height[256][256];

extern "C" int __stdcall can_do_work_at(int work, int x, int y, int layer,
                                        const Position *position, const RECT *edges, int own,
                                        int any);
extern "C" int __stdcall can_be_levelled(RECT tiles, const RECT *edges, int *height, float *volume);
extern "C" void __stdcall turned_footprint_rows(unsigned bits, unsigned __int64 *rows);
extern "C" void __stdcall edges_of_bits(unsigned __int64 bits, int x, int y, RECT *edges);

// The works by the points they take (src/builder.cpp's)
#define ON_SURFACE (work == BUILDS_WALL || work == BUILDS_DITCH || work == BUILDS_FLAT_GROUND || work == BUILDS_GROUND_4)
#define ON_TILES (work == BUILDS_WIDE_BRIDGE || work == BUILDS_NARROW_BRIDGE)
#define IN_TUNNELS (work == BUILDS_WIDE_TUNNEL || work == BUILDS_NARROW_TUNNEL)
// Whether it's a work that digs, or changes a tile at a time
#define DIGS                                                                                      \
    (work != BUILDS_BUILDING && work != BUILDS_WALL && (!ON_TILES || levels_bridge_start || levels_bridge_end))

static __forceinline int kind(DWORD cell)
{
    return cell & 15;
}

// --- made, let go of ----------------------------------------------------------

template <class A>
static __forceinline void make_empty_array(A *array, const Vftable *table)
{
    array->elements = 0;
    array->grow_by = 0;
    array->room = 0;
    array->count = 0;
    set_vftable(array, table);
}

static __forceinline void set_zero(Position &position)
{
    position.x = 0;
    position.y = 0;
    position.z = 0;
}

BuilderVehicle *BuilderVehicle::construct()
{
    Vehicle::construct();
    building_made = 0;
    building_or_site = 0;
    make_empty_array(&points, &PositionArray::vftable);
    set_zero(last_point);
    set_zero(point_before_last);
    make_empty_array(&corners_to_change, &GroundPointArray::vftable);
    last_wall = 0;
    new_wall = 0;
    changed_area.left = 0;
    changed_area.top = 0;
    changed_area.right = 0;
    changed_area.bottom = 0;
    work_effects[0] = 0;
    work_effects[1] = 0;
    work = BUILDS_NOTHING;
    set_vftable(this, &vftable);
    work_ticks = -1;
    return this;
}

BuilderVehicle *BuilderVehicle::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    PuffSource **effect = &work_effects[2];
    for (int count = 2; count; count--)
        if (*--effect)
            (*effect)->give_up();
    if (new_wall)
        new_wall->give_up();
    if (last_wall)
        last_wall->give_up();
    destruct_array(&corners_to_change, &GroundPointArrayBase::vftable, corners_to_change.elements);
    destruct_array(&points, &PositionArrayBase::vftable, points.elements);
    if (building_or_site)
        building_or_site->give_up();
    if (building_made)
        building_made->give_up();
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

GroundPointArray *GroundPointArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &GroundPointArrayBase::vftable, elements, flags);
}

// --- a tick of its work ---------------------------------------------------------

// A frame on, while its animation has any left
#define STEP                                                                                      \
    {                                                                                             \
        --animation_frames_left;                                                                  \
        int frame = animation_frames[2] + animation_step;                                         \
        if (frame < mesh->frames(2))                                                              \
            animation_frames[2] = (BYTE)frame;                                                    \
        return 1;                                                                                 \
    }

// The end of its work begun, and the work over
#define END                                                                                       \
    {                                                                                             \
        if (sounds_made & SOUND_WORKS)                                                            \
            end_sounds(SOUND_WORKS);                                                              \
        if (DIGS)                                                                                 \
            make_sounds_once(1);                                                                  \
        end_work();                                                                               \
        set_action_state(BUILDER_ENDS);                                                           \
        return 1;                                                                                 \
    }

#define DONE                                                                                      \
    {                                                                                             \
        set_gives_way(1);                                                                         \
        set_action_state(VEHICLE_IDLE);                                                           \
        return 1;                                                                                 \
    }

// It begins to do it, by what its beginning said
#define BEGIN                                                                                     \
    switch (begin_work()) {                                                                       \
    case 2:                                                                                       \
        if (DIGS)                                                                                 \
            MapObject::begin_sounds(SOUND_WORKS);                                                 \
        show_working();                                                                           \
        set_action_state(BUILDER_WORKS);                                                          \
        return 1;                                                                                 \
    case 0:                                                                                       \
        END                                                                                       \
    default:                                                                                      \
        animation_frames_left = 0;                                                                \
        set_action_state(BUILDER_WAITS);                                                          \
        return 1;                                                                                 \
    }

int BuilderVehicle::own_carry_out_action()
{
    if (Vehicle::own_carry_out_action())
        return 1;
    switch (action_state) {
    case BUILDER_LOOKS: {
        if (!start_action())
            DONE
        BYTE facing = 0;
        Position *at = 0;
        if (work == BUILDS_BUILDING) {
            if (building_or_site)
                facing = ((PlacedObject *)building_or_site)
                             ->direction_from_at(building_x, building_y, building_layer, building_direction,
                                                 tile_x(),
                                                 tile_y(), layer());
        } else if (ON_SURFACE) {
            if (points.count > 0)
                at = points.elements;
        } else if (ON_TILES) {
            if (levels_bridge_start || levels_bridge_end) {
                start_turn_to(work_heading);
                set_action_state(BUILDER_TURNS);
                return 1;
            }
            if (points.count > 0 && point_index < points.count)
                at = &points.elements[point_index];
        } else {
            if (points.count > 0 && point_index < points.count)
                at = &points.elements[point_index];
        }
        if (at)
            facing = angle_of(at->x - tile_x(), at->y - tile_y());
        BYTE off;
        switch (work) {
        case BUILDS_BUILDING:
        case BUILDS_WALL:
        case BUILDS_WIDE_BRIDGE:
        case BUILDS_NARROW_BRIDGE:
            off = values()->building_heading;
            break;
        case BUILDS_DITCH:
            off = values()->ditch_heading;
            break;
        case BUILDS_FLAT_GROUND:
        case BUILDS_WIDE_TUNNEL:
        case BUILDS_NARROW_TUNNEL:
        case BUILDS_GROUND_4:
            off = values()->working_heading;
            break;
        default:
            off = 0;
        }
        start_turn_to((facing - off) & 0xe0);
        set_action_state(BUILDER_TURNS);
        return 1;
    }
    case BUILDER_TURNS:
    case BUILDER_TURNS_AND_STOPS:
        if (tick_move())
            return 1;
        if (action_state != BUILDER_TURNS)
            DONE
        if (DIGS)
            make_sounds_once(1);
        show_work_beginning();
        set_action_state(BUILDER_BEGINS);
        return 1;
    case BUILDER_BEGINS:
        if (animation_frames_left > 0)
            STEP
        BEGIN
    case BUILDER_WAITS:
        if (animation_frames_left > 0) {
            --animation_frames_left;
            return 1;
        }
        if (player_part()->money <= 0) {
            say_short_of_money();
            animation_frames_left = 0x14;
            set_action_state(BUILDER_WAITS);
            return 1;
        }
        BEGIN
    case BUILDER_WORKS: {
        int more = go_on_with_work();
        if (animation_frames_left > 0)
            STEP
        if (more) {
            show_working();
            set_action_state(BUILDER_WORKS);
            return 1;
        }
        END
    }
    case BUILDER_ENDS:
    case BUILDER_ENDS_TO_GO_ON:
        if (animation_frames_left > 0)
            STEP
        if (sounds_made & SOUND_WORKS)
            end_sounds(SOUND_WORKS);
        if (action_state == BUILDER_ENDS)
            DONE
        set_action_state(BUILDER_LOOKS);
        return 1;
    case BUILDER_STOPS:
        if (sounds_made & SOUND_WORKS)
            end_sounds(SOUND_WORKS);
        DONE
    }
    return 0;
}

// --- its work begun -----------------------------------------------------------

static __forceinline int ground(int layer, int x, int y)
{
    return layer == 0 ? g_ground_height[y][x] : 0x800;
}

static __forceinline int standing(int layer, int x, int y)
{
    return g_tiles[y][x] >> (layer * 3 + 12) & 7;
}

// The kind of ground of a cell, rock in the tunnels where they aren't dug
static __forceinline int ground_kind(DWORD cell, int layer)
{
    return layer == 0 ? cell & 15 : cell >> (layer + 18) & 1 ? 0 : 15;
}

// Whether it can begin: its building can be put there, its point worked at;
// for the work 4, the corners of the tile to make level, and by how much
int BuilderVehicle::start_action()
{
    switch (work) {
    case BUILDS_BUILDING:
        if (building_made) {
            Position place(building_x, building_y, building_layer);
            if (((Building *)building_made)->can_stand_at(&place, building_direction >> 6, 0))
                return 1;
        }
        if (building_made)
            player_part()->event_for_ai(building_x, building_y, building_layer, building_direction,
                                        building_made->entry_id, 0);
        clear(building_made, 0);
        clear(building_or_site, 0);
        return 0;
    case BUILDS_WALL:
        if (points.count > 0) {
            Level *level = player_part()->get_level();
            if (can_do_work_at((short)work, points.elements->x,
                               points.elements->y, layer(), &position,
                               (const RECT *)&level->edges, 1, 1))
                return 1;
        }
        return 0;
    case BUILDS_DITCH:
    case BUILDS_WIDE_TUNNEL:
    case BUILDS_NARROW_TUNNEL:
    case BUILDS_GROUND_4:
        return 1;
    case BUILDS_FLAT_GROUND: {
        if (points.count <= 0 || !values()->flatten_ticks)
            return 0;
        int sum = 0;
        int count = 0;
        corners_left = 0;
        int level = layer();
        const RECT edges = *(const RECT *)&player_part()->get_level()->edges;
        int x = points.elements->x;
        int y = points.elements->y;
        int left = max(x - 1, edges.left);
        int right = min(x + 2, edges.right - 1);
        int top = max(y - 1, edges.top);
        int bottom = min(y + 2, edges.bottom - 1);
        int row;
        int column;
        for (row = top; row <= bottom; row++)
            for (column = left; column <= right; column++) {
                count++;
                sum += ground(level, column, row);
            }
        if (!count)
            return 0;
        int mean = sum / count;
        left = max(x, edges.left);
        right = min(x + 1, edges.right - 1);
        top = max(y, edges.top);
        bottom = min(y + 1, edges.bottom - 1);
        sum = 0;
        count = 0;
        int most = 0;
        for (row = top; row <= bottom; row++)
            for (column = left; column <= right; column++) {
                int height = ground(level, column, row);
                if (standing(level, column, row) == 4 || standing(level, column - 1, row) == 4
                    || standing(level, column, row - 1) == 4
                    || standing(level, column - 1, row - 1) == 4)
                    continue;
                int off = height - mean;
                if (abs(off) > 0x10 && abs(off) < 0x200 && (g_terrain_kinds[row][column] & 7) != 1
                    && !(g_water_kinds & 1 << ground_kind(g_tiles[row][column], level))) {
                    int water = g_water_height[row][column] & 0x1fff;
                    if (water < ground(level, column, row) && water < mean) {
                        if (most < abs(off))
                            most = abs(off);
                        corners_left |= 1 << ((row - y) * 2 + column - x);
                        sum += height;
                        count++;
                    }
                }
            }
        if (count <= 0)
            return 0;
        level_height = sum / count;
        sum = 0;
        for (row = top; row <= bottom; row++)
            for (column = left; column <= right; column++)
                if (corners_left & 1 << ((row - y) * 2 + column - x))
                    sum += abs(ground(level, column, row) - level_height);
        work_ticks = (unsigned)(values()->flatten_ticks * sum) >> 8;
        if (!work_ticks)
            work_ticks = 1;
        height_step = most / work_ticks;
        if (!height_step)
            height_step = 1;
        return 1;
    }
    case 5:
    case 6: {
        if (levels_bridge_start || levels_bridge_end)
            return 1;
        if (points.count <= 0 || point_index >= points.count)
            return 0;
        int x = points.elements[point_index].x;
        int y = points.elements[point_index].y;
        if (!(g_tiles[y][x] & 0x7000) && kind(g_tiles[y][x]) != 5)
            return 1;
        return x == tile_x() && y == tile_y();
    }
    }
    return 0;
}

// --- its points -----------------------------------------------------------------

// Where to stand for a point of the works 5 and 6: at one of the four before
// it that's beside it and done, if it's free
int BuilderVehicle::find_place_for_point(int index, Position *out)
{
    if (index >= points.count)
        return 0;
    if (index == 0)
        return place_beside_tile(points.elements->x, points.elements->y, 0, out) != 0;
    Position *point = &points.elements[index];
    int x = point->x;
    int y = point->y;
    for (int i = index - 1; i >= 0 && i - index + 4 > 0; i--) {
        const Position *before = &points.elements[i];
        if (abs(x - before->x) == 0 && abs(y - before->y) == 1
            || abs(x - before->x) == 1 && abs(y - before->y) == 0) {
            DWORD cell = g_tiles[before->y][before->x];
            if (kind(cell) == 5
                && (!(cell & 0x7000)
                    || before->x == tile_x() && before->y == tile_y())) {
                out->x = points.elements[i].x;
                out->y = points.elements[i].y;
                return 1;
            }
        }
    }
    if (index == 1 && work == BUILDS_WIDE_BRIDGE)
        return place_beside_tile(points.elements[1].x, points.elements[1].y, 0, out) != 0;
    return 0;
}

int BuilderVehicle::has_point_left()
{
    while (point_index < points.count) {
        const Position *point = &points.elements[point_index];
        DWORD cell = g_tiles[point->y][point->x];
        if (kind(cell) != 5
            && (!(cell & 0x7000) || point->x == tile_x() && point->y == tile_y()))
            return 1;
        point_index++;
    }
    array_remove_all(&points);
    return 0;
}

int BuilderVehicle::is_building_on_map()
{
    if (work == BUILDS_BUILDING && building_or_site)
        return building_or_site->flags >> 2 & 1;
    return 1;
}

// The points left, copied
int BuilderVehicle::copy_points_left(PositionArray *list)
{
    if (list->count > 0)
        list->count = 0;
    int at = current();
    if (at == -1)
        return 0;
    if (at >= points.count)
        return 0;
    if (at == 0) {
        list->set_size_called(points.count, -1, 1);
        Position *to = list->elements;
        const Position *from = points.elements;
        for (int count = points.count; count; count--)
            *to++ = *from++;
    } else {
        for (int i = at; i < points.count; i++) {
            const Position *point = &points.elements[i];
            int index = list->count;
            list->set_size(index + 1);
            list->elements[index] = *point;
        }
    }
    return 1;
}

// The tile it's to go to for its work, kept in work_x: its x
int BuilderVehicle::own_work_tile_x()
{
    Position found(0, 0, 0);
    if (work == BUILDS_BUILDING && building_or_site) {
        RECT edges;
        edges.left = 0;
        edges.top = 0;
        edges.right = 0;
        edges.bottom = 0;
        DWORD footprint = ((PlacedObject *)building_or_site)->footprint_at(building_direction);
        unsigned __int64 rows;
        turned_footprint_rows(footprint & 0xffff, &rows);
        edges_of_bits(rows, building_x - (footprint >> 30) - 1,
                      building_y - (footprint >> 28 & 3) - 1, &edges);
        int height = building_layer == 0 ? g_ground_height[building_y][building_x] : 0x800;
        float volume;
        can_be_levelled(edges, &player_part()->get_level()->edges, &height, &volume);
        int a;
        int b;
        int c;
        int d;
        if (((Building *)building_or_site)->building_kind != BUILDING_COPULA)
            ((Building *)building_or_site)
                ->door_points(building_x, building_y, building_direction, &a, &b, &c, &d);
        else if (building_made)
            ((Building *)building_made)
                ->door_points(building_x, building_y, building_direction, &a, &b, &c, &d);
        else
            a = b = c = d = -1;
        if (((PlacedObject *)building_or_site)
                ->find_flat_tile_beside(building_x, building_y, building_layer, building_direction, &position,
                                        entry_values[VALUE_MOVES] >> GOES_SHIFT & 7, height, a, b, c, d,
                                   &found)) {
            work_x = found.x;
            work_y = found.y;
            work_layer = found.z;
        } else {
            work_x = building_x;
            work_y = building_y;
            work_layer = building_layer;
        }
        return work_x;
    }
    if (ON_SURFACE) {
        if (points.count > 0) {
            if (find_work_place(work, &found, 1)) {
                work_x = found.x;
                work_y = found.y;
                work_layer = found.z;
            } else {
                work_x = points.elements->x;
                work_y = points.elements->y;
                work_layer = 0;
            }
            return work_x;
        }
    } else if (ON_TILES) {
        if (levels_bridge_start || levels_bridge_end)
            return work_x;
        if (points.count > 0 && point_index < points.count) {
            if (find_place_for_point(point_index, &found)) {
                work_x = found.x;
                work_y = found.y;
            } else {
                work_x = points.elements[point_index].x;
                work_y = points.elements[point_index].y;
            }
            work_layer = 0;
            return work_x;
        }
    } else if (IN_TUNNELS) {
        if (points.count > 0 && point_index < points.count) {
            int index = point_index;
            if (nearest_tunnel_beside(index, &found)) {
                work_x = found.x;
                work_y = found.y;
                work_layer = found.z;
            } else {
                work_x = points.elements[index].x;
                work_y = points.elements[index].y;
                work_layer = 1;
            }
            return work_x;
        }
    }
    work_x = tile_x();
    work_y = tile_y();
    work_layer = layer();
    return work_x;
}

// A point as the ways between two take it (src/builder.cpp's)
Position *Position::set(WORD x, WORD y, WORD z)
{
    this->x = x;
    this->y = y;
    this->z = z;
    return this;
}
