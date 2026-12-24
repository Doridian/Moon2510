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

#pragma inline_depth(255)

// What changes a corner's array's base, by the vtable its destructor stores
class Class_0072d8c0 { public: static const Vftable vftable; };

// By tile: its ground and what stands on it (src/vehicle.cpp); the kinds of
// terrain, the water and the ground's height
extern "C" BYTE DAT_008780a0[256][256];
extern "C" WORD g_water_height[256][256];

extern "C" int __stdcall FUN_0043fc90(int work, int x, int y, int layer,
                                      const Position *position, const RECT *edges, int own,
                                      int any);
extern "C" int __stdcall FUN_006ae180(RECT tiles, const RECT *edges, int *height, float *volume);
extern "C" void __stdcall FUN_0054a2d0(unsigned bits, unsigned __int64 *rows);
extern "C" void __stdcall edges_of_bits(unsigned __int64 bits, int x, int y, RECT *edges);

// The works by the points they take (src/builder.cpp's)
#define ON_SURFACE (work == 2 || work == 3 || work == 4 || work == 9)
#define ON_TILES (work == 5 || work == 6)
#define IN_TUNNELS (work == 7 || work == 8)
// Whether it's a work that digs, or changes a tile at a time
#define DIGS                                                                                  \
    (work != 1 && work != 2 && (!ON_TILES || field_204 || field_208))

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
    field_19c = 0;
    field_1a0 = 0;
    make_empty_array(&points, &PositionArray::vftable);
    set_zero(field_1d0);
    set_zero(field_1d6);
    make_empty_array(&field_1dc, &GroundPointArray::vftable);
    field_1f0 = 0;
    field_1f4 = 0;
    field_214.left = 0;
    field_214.top = 0;
    field_214.right = 0;
    field_214.bottom = 0;
    field_230[0] = 0;
    field_230[1] = 0;
    work = 0;
    set_vftable(this, &vftable);
    field_1b4 = -1;
    return this;
}

BuilderVehicle *BuilderVehicle::FUN_0043a1b0(unsigned flags)
{
    set_vftable(this, &vftable);
    PuffSource **effect = &field_230[2];
    for (int count = 2; count; count--)
        if (*--effect)
            (*effect)->give_up();
    if (field_1f4)
        field_1f4->give_up();
    if (field_1f0)
        field_1f0->give_up();
    destruct_array(&field_1dc, &Class_0072d8c0::vftable, field_1dc.elements);
    destruct_array(&points, &Class_0072cd20::vftable, points.elements);
    if (field_1a0)
        field_1a0->give_up();
    if (field_19c)
        field_19c->give_up();
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

GroundPointArray *GroundPointArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_0072d8c0::vftable, elements, flags);
}

// --- a tick of its work ---------------------------------------------------------

// A frame on, while its animation has any left
#define STEP                                                                                  \
    {                                                                                         \
        --animation_frames_left;                                                              \
        int frame = animation_frames[2] + field_1b0;                                          \
        if (frame < mesh->frames(2))                                                          \
            animation_frames[2] = (BYTE)frame;                                                \
        return 1;                                                                             \
    }

// The end of its work begun, and the work over
#define END                                                                                   \
    {                                                                                         \
        if (timed_flags & 0x20)                                                               \
            clear_flags(0x20);                                                                \
        if (DIGS)                                                                             \
            set_timed_flags(1);                                                               \
        FUN_0043c240();                                                                       \
        set_action_state(0x45);                                                               \
        return 1;                                                                             \
    }

#define DONE                                                                                  \
    {                                                                                         \
        set_done(1);                                                                          \
        set_action_state(0);                                                                  \
        return 1;                                                                             \
    }

// It begins to do it, by what its beginning said
#define BEGIN                                                                                 \
    switch (FUN_0043cbb0()) {                                                                 \
    case 2:                                                                                   \
        if (DIGS)                                                                             \
            set_flags(0x20);                                                                  \
        FUN_0043c0d0();                                                                       \
        set_action_state(0x44);                                                               \
        return 1;                                                                             \
    case 0:                                                                                   \
        END                                                                                   \
    default:                                                                                  \
        animation_frames_left = 0;                                                            \
        set_action_state(0x43);                                                               \
        return 1;                                                                             \
    }

int BuilderVehicle::FUN_0043afb0()
{
    if (FUN_004a7ef0())
        return 1;
    switch (action_state) {
    case 0x3f: {
        if (!start_action())
            DONE
        BYTE facing = 0;
        Position *at = 0;
        if (work == 1) {
            if (field_1a0)
                facing = ((PlacedObject *)field_1a0)
                             ->FUN_0054b2e0(field_1a4, field_1a5, field_1a6, field_1a7, tile_x(),
                                            tile_y(), layer());
        } else if (ON_SURFACE) {
            if (points.count > 0)
                at = points.elements;
        } else if (ON_TILES) {
            if (field_204 || field_208) {
                FUN_004a9070(field_1ab);
                set_action_state(0x40);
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
        case 1:
        case 2:
        case 5:
        case 6:
            off = values()->field_e8;
            break;
        case 3:
            off = values()->field_f0;
            break;
        case 4:
        case 7:
        case 8:
        case 9:
            off = values()->field_ec;
            break;
        default:
            off = 0;
        }
        FUN_004a9070((facing - off) & 0xe0);
        set_action_state(0x40);
        return 1;
    }
    case 0x40:
    case 0x41:
        if (FUN_004a90d0())
            return 1;
        if (action_state != 0x40)
            DONE
        if (DIGS)
            set_timed_flags(1);
        FUN_0043bf80();
        set_action_state(0x42);
        return 1;
    case 0x42:
        if (animation_frames_left > 0)
            STEP
        BEGIN
    case 0x43:
        if (animation_frames_left > 0) {
            --animation_frames_left;
            return 1;
        }
        if (player_part()->money <= 0) {
            FUN_00410800();
            animation_frames_left = 0x14;
            set_action_state(0x43);
            return 1;
        }
        BEGIN
    case 0x44: {
        int more = FUN_0043e0b0();
        if (animation_frames_left > 0)
            STEP
        if (more) {
            FUN_0043c0d0();
            set_action_state(0x44);
            return 1;
        }
        END
    }
    case 0x45:
    case 0x46:
        if (animation_frames_left > 0)
            STEP
        if (timed_flags & 0x20)
            clear_flags(0x20);
        if (action_state == 0x45)
            DONE
        set_action_state(0x3f);
        return 1;
    case 0x47:
        if (timed_flags & 0x20)
            clear_flags(0x20);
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
    case 1:
        if (field_19c) {
            Position place(field_1a4, field_1a5, field_1a6);
            if (((Building *)field_19c)->FUN_00428600(&place, field_1a7 >> 6, 0))
                return 1;
        }
        if (field_19c)
            player_part()->FUN_004cc8e0(field_1a4, field_1a5, field_1a6, field_1a7,
                                        field_19c->entry_id, 0);
        clear(field_19c, 0);
        clear(field_1a0, 0);
        return 0;
    case 2:
        if (points.count > 0) {
            Level *level = player_part()->get_level();
            if (FUN_0043fc90((short)work, points.elements->x,
                             points.elements->y, layer(), &position,
                             (const RECT *)&level->edges, 1, 1))
                return 1;
        }
        return 0;
    case 3:
    case 7:
    case 8:
    case 9:
        return 1;
    case 4: {
        if (points.count <= 0 || !values()->field_dc)
            return 0;
        int sum = 0;
        int count = 0;
        field_1f8 = 0;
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
                if (abs(off) > 0x10 && abs(off) < 0x200 && (DAT_008780a0[row][column] & 7) != 1
                    && !(DAT_0073a894 & 1 << ground_kind(g_tiles[row][column], level))) {
                    int water = g_water_height[row][column] & 0x1fff;
                    if (water < ground(level, column, row) && water < mean) {
                        if (most < abs(off))
                            most = abs(off);
                        field_1f8 |= 1 << ((row - y) * 2 + column - x);
                        sum += height;
                        count++;
                    }
                }
            }
        if (count <= 0)
            return 0;
        field_1fc = sum / count;
        sum = 0;
        for (row = top; row <= bottom; row++)
            for (column = left; column <= right; column++)
                if (field_1f8 & 1 << ((row - y) * 2 + column - x))
                    sum += abs(ground(level, column, row) - field_1fc);
        field_1b4 = (unsigned)(values()->field_dc * sum) >> 8;
        if (!field_1b4)
            field_1b4 = 1;
        field_200 = most / field_1b4;
        if (!field_200)
            field_200 = 1;
        return 1;
    }
    case 5:
    case 6: {
        if (field_204 || field_208)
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
int BuilderVehicle::FUN_0043fda0(int index, Position *out)
{
    if (index >= points.count)
        return 0;
    if (index == 0)
        return FUN_00445480(points.elements->x, points.elements->y, 0, out) != 0;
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
    if (index == 1 && work == 5)
        return FUN_00445480(points.elements[1].x, points.elements[1].y, 0, out) != 0;
    return 0;
}

int BuilderVehicle::FUN_0043ff80()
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

int BuilderVehicle::FUN_00449f50()
{
    if (work == 1 && field_1a0)
        return field_1a0->flags >> 2 & 1;
    return 1;
}

// The points left, copied
int BuilderVehicle::FUN_00449f80(PositionArray *list)
{
    if (list->count > 0)
        list->count = 0;
    int at = current();
    if (at == -1)
        return 0;
    if (at >= points.count)
        return 0;
    if (at == 0) {
        list->FUN_00416040(points.count, -1, 1);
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

// The tile it's to go to for its work, kept at +0x1a8: its x
int BuilderVehicle::FUN_0044aa20()
{
    Position found(0, 0, 0);
    if (work == 1 && field_1a0) {
        RECT edges;
        edges.left = 0;
        edges.top = 0;
        edges.right = 0;
        edges.bottom = 0;
        DWORD footprint = ((PlacedObject *)field_1a0)->FUN_00546c20(field_1a7);
        unsigned __int64 rows;
        FUN_0054a2d0(footprint & 0xffff, &rows);
        edges_of_bits(rows, field_1a4 - (footprint >> 30) - 1,
                      field_1a5 - (footprint >> 28 & 3) - 1, &edges);
        int height = field_1a6 == 0 ? g_ground_height[field_1a5][field_1a4] : 0x800;
        float volume;
        FUN_006ae180(edges, &player_part()->get_level()->edges, &height, &volume);
        int a;
        int b;
        int c;
        int d;
        if (((Building *)field_1a0)->building_kind != BUILDING_COPULA)
            ((Building *)field_1a0)
                ->FUN_00429e00(field_1a4, field_1a5, field_1a7, &a, &b, &c, &d);
        else if (field_19c)
            ((Building *)field_19c)
                ->FUN_00429e00(field_1a4, field_1a5, field_1a7, &a, &b, &c, &d);
        else
            a = b = c = d = -1;
        if (((PlacedObject *)field_1a0)
                ->FUN_0054ad70(field_1a4, field_1a5, field_1a6, field_1a7, &position,
                               entry_values[0x98 / 4] >> 3 & 7, height, a, b, c, d, &found)) {
            field_1a8 = found.x;
            field_1a9 = found.y;
            field_1aa = found.z;
        } else {
            field_1a8 = field_1a4;
            field_1a9 = field_1a5;
            field_1aa = field_1a6;
        }
        return field_1a8;
    }
    if (ON_SURFACE) {
        if (points.count > 0) {
            if (find_work_place(work, &found, 1)) {
                field_1a8 = found.x;
                field_1a9 = found.y;
                field_1aa = found.z;
            } else {
                field_1a8 = points.elements->x;
                field_1a9 = points.elements->y;
                field_1aa = 0;
            }
            return field_1a8;
        }
    } else if (ON_TILES) {
        if (field_204 || field_208)
            return field_1a8;
        if (points.count > 0 && point_index < points.count) {
            if (FUN_0043fda0(point_index, &found)) {
                field_1a8 = found.x;
                field_1a9 = found.y;
            } else {
                field_1a8 = points.elements[point_index].x;
                field_1a9 = points.elements[point_index].y;
            }
            field_1aa = 0;
            return field_1a8;
        }
    } else if (IN_TUNNELS) {
        if (points.count > 0 && point_index < points.count) {
            int index = point_index;
            if (nearest_tunnel_beside(index, &found)) {
                field_1a8 = found.x;
                field_1a9 = found.y;
                field_1aa = found.z;
            } else {
                field_1a8 = points.elements[index].x;
                field_1a9 = points.elements[index].y;
                field_1aa = 1;
            }
            return field_1a8;
        }
    }
    field_1a8 = tile_x();
    field_1a9 = tile_y();
    field_1aa = layer();
    return field_1a8;
}

// A point as the ways between two take it (src/builder.cpp's)
Position *Position::FUN_0044b790(WORD x, WORD y, WORD z)
{
    this->x = x;
    this->y = y;
    this->z = z;
    return this;
}
