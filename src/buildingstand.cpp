// Whether a building (Building, src/building.h) can stand somewhere:
// each tile of its footprint free, its doors' tiles open to vehicles, the
// ground level enough, and no building beside it much higher or lower.
#include <windows.h>
#include "building.h"
#include "level.h"
#include "player.h"
#include "vehicle.h"
#include "mesh.h"
#include "buildingkind.h"
#include "objectkind.h"

extern "C" BYTE g_tunnel_tile_looks[256][256];  // by tile the tunnels' look; 'A' where none

extern "C" void __stdcall turned_footprint_rows(unsigned bits, unsigned __int64 *rows);
extern "C" void __stdcall FUN_0054a280(unsigned bits, unsigned __int64 *joined);
extern "C" void __stdcall edges_of_bits(unsigned __int64 bits, int x, int y, RECT *edges);
extern "C" int __stdcall can_be_levelled(RECT tiles, const RECT *edges, int *height, float *volume);
extern "C" int __stdcall is_flat_enough(const int *corners);
// Whether a building is near a tile, in a rectangle
extern "C" int __stdcall FUN_0042a240(int x, int y, int layer, const RECT *edges);

// A cell of a footprint with a cell more on each side, by its bit
static __forceinline int has_cell(unsigned __int64 rows, int down, int along)
{
    return (((unsigned __int64)1 << (45 - down * 8 - along)) & rows) != 0;
}

static __forceinline int is_inside(const RECT &edges, int x, int y)
{
    return x >= edges.left && x < edges.right && y >= edges.top && y < edges.bottom;
}

// Whether a vehicle can be on a tile: no building there, and its ground one
// they can drive on
static __forceinline int is_open(const Position &point)
{
    unsigned tile = g_tiles[point.y >> 8][point.x >> 8];
    if (((BYTE)(tile >> ((BYTE)point.z * 3 + 12)) & 7) == 4)
        return 0;
    BYTE ground;
    if (point.z == 0)
        ground = (BYTE)tile & 15;
    else
        ground = tile >> ((BYTE)point.z + 18) & 1 ? 0 : 15;
    return ((g_ground_kinds_to_stand & 0xffff) & 1 << ground) != 0;
}

// Whether none is on the tile already, or it's of no matter: any, or it's
// the one tile that may be taken
static __forceinline int is_free(int x, int y, int any, int one, const Position *taken)
{
    unsigned tile = g_tiles[y][x];
    if (!(tile & 0x7000) && (tile & 15) != 5)
        return 1;
    return any || (one && x == taken->x && y == taken->y && taken->z == 0);
}

// Whether a building stands on a tile beside, over 0x30 higher or lower
static __forceinline int is_uneven(int x, int y, int height, Held<Building> &found)
{
    if ((g_tiles[y][x] & 0x7000) != 0x4000)
        return 0;
    first_object_on(x, y, 0, (CountedObject **)&found.object);
    if (!found.object || !IS_A(found.object, OBJECT_BUILDING))
        return 0;
    int at = found.object->building_kind == BUILDING_WALL ? found.object->levelled_height
                                             : found.object->position.z;
    return abs(at - height) > 0x30;
}

// Whether each tile it would stand on is free: dry and even enough ground, none
// on it, not near another building. on_it: it's one that stands on what the
// ground has there, and some says whether there's any
static __forceinline int ground_is_free(Building *building, const Position *position,
                                        unsigned __int64 rows, int left, int up,
                                        const RECT &edges, int any, int one,
                                        const Position *taken, int on_it, int &some)
{
    int down;
    int along;
    for (down = 0; down < 6; down++)
        for (along = 0; along < 6; along++) {
            if (!has_cell(rows, down, along))
                continue;
            int x = position->x - left - 1 + along;
            int y = position->y - up - 1 + down;
            if (!is_inside(edges, x, y))
                return 0;
            int ground = g_tiles[y][x] & 15;
            if (ground != 0 && ground != 2 && ground != 4 && ground != 7)
                return 0;
            if (!on_it && g_resources[y][x])
                return 0;
            if (!is_free(x, y, any, one, taken))
                return 0;
            if (FUN_0042a240(x, y, 0, &edges))
                return 0;
            if (building->values()->kind == BUILDING_TUNNEL_ENTRANCE
                && FUN_0042a240(x, y, 1, &edges))
                return 0;
            if (on_it && g_resources[y][x])
                some = 1;
        }
    return 1;
}

// The same of the tunnels under a tunnel's entrance: dug if it's put down there,
// else such as can be dug
static __forceinline int tunnels_are_free(const Position *position, unsigned __int64 rows,
                                          int left, int up, const RECT &edges, int one,
                                          const Position *taken)
{
    int down;
    int along;
    for (down = 0; down < 6; down++)
        for (along = 0; along < 6; along++) {
            if (!has_cell(rows, down, along))
                continue;
            int x = position->x - left - 1 + along;
            int y = position->y - up - 1 + down;
            if (!is_inside(edges, x, y))
                return 0;
            if (position->z == 1 && !(g_tiles[y][x] & 0x80000))
                return 0;
            if (!(g_tiles[y][x] & 0x80000) && g_tunnel_tile_looks[y][x] == 'A')
                return 0;
            if (g_tiles[y][x] & 0x38000
                && !(one && x == taken->x && y == taken->y && taken->z == 1))
                return 0;
        }
    return 1;
}

// Where a point of its mesh is, a door's, as it stands at x and y; 0 if it has none
static __forceinline int door_at(Building *building, int slot, int direction, WORD x, WORD y,
                                 int z, Position &door)
{
    Position offset(0, 0, 0);
    building->mesh->point_of_slot(slot, direction << 6, &offset);
    if ((short)offset.x == -0x8000)
        return 0;
    door.x = offset.x + x;
    door.y = offset.y + y;
    door.z = z;
    return 1;
}

// Where vehicles come out of it, by its kind: at one place, or at two; a
// tunnel's entrance on the surface and below. 0 if there's rock below
static __forceinline int find_doors(Building *building, int kind, const Position *position,
                                    int direction, Position &first, Position &second,
                                    int &has_first, int &has_second)
{
    WORD x = position->x * 256 + 128;
    WORD y = position->y * 256 + 128;
    if (kind == BUILDING_FACTORY || kind == BUILDING_FACTORY_LC || kind == BUILDING_BASE
        || kind == BUILDING_TELEPORT || kind == BUILDING_RECYCLE_CENTER) {
        has_first = door_at(building, 0x2f, direction, x, y, 0, first);
    } else if (kind == BUILDING_TUNNEL_ENTRANCE) {
        has_first = door_at(building, 0x2f, direction, x, y, position->z, first);
        if (has_first) {
            if (first.z == 0) {
                if (g_tiles[first.y >> 8][first.x >> 8] & 0x80000) {
                    second.x = first.x;
                    second.y = first.y;
                    second.z = 1;
                    has_second = 1;
                } else if (g_tunnel_tile_looks[first.y >> 8][first.x >> 8] == 'A')
                    return 0;
            } else {
                second.x = first.x;
                second.y = first.y;
                second.z = 0;
                has_second = 1;
            }
        }
    } else if (kind == BUILDING_TRANSPORT_CENTER) {
        has_first = door_at(building, 0x30, direction, x, y, 0, first);
    } else {
        has_first = door_at(building, 0x14, direction, x, y, 0, first);
        has_second = door_at(building, 0x15, direction, x, y, 0, second);
    }
    return 1;
}

// Whether the tiles about it have no building much higher or lower
static __forceinline int is_level_about(const Position *position, unsigned __int64 around,
                                        int left, int up, const RECT &edges, int height,
                                        Held<Building> &found)
{
    int down;
    int along;
    for (down = 0; down < 6; down++)
        for (along = 0; along < 6; along++) {
            if (!has_cell(around, down, along))
                continue;
            int x = position->x - left - 1 + along;
            int y = position->y - up - 1 + down;
            if (!is_inside(edges, x, y))
                return 0;
            if (is_uneven(x, y, height, found))
                return 0;
        }
    return 1;
}

// Whether vehicles can drive on its door's tile, with the ground levelled round it
static __forceinline int is_level_at_door(const Position &door, const RECT &tiles, int height)
{
    int x = door.x >> 8;
    int y = door.y >> 8;
    int corners[4];
    for (int i = 0; i < 4; i++) {
        int at_x = i == 1 || i == 2 ? x + 1 : x;
        int at_y = i >= 2 ? y + 1 : y;
        corners[i] = at_x >= tiles.left && at_x <= tiles.right && at_y >= tiles.top
                             && at_y <= tiles.bottom
                         ? height
                         : g_ground_height[at_y][at_x];
    }
    return is_flat_enough(corners);
}

// 0 if it can't; else what supply_reaches says of its supply
BYTE Building::FUN_00428630(const Position *position, int direction, int any, int one,
                            Position *taken)
{
    RECT edges = { 0, 0, 0, 0 };
    Held<Building> found(0, 0);
    if (!player_part()->is_near_starting_place(position->x, position->y, position->z))
        return 0;
    if (position->z == 1 && values()->kind != BUILDING_TUNNEL_ENTRANCE)
        return 0;
    if (values()->kind == BUILDING_WATER_BASE)
        return FUN_004292d0(position, direction, any, one, taken);
    unsigned cells = mesh->turned_footprints[direction];
    edges = player_part()->get_level()->edges;
    int left = cells >> 30;
    int up = cells >> 28 & 3;
    cells &= 0xffff;
    unsigned __int64 around;
    unsigned __int64 rows;
    FUN_0054a280(cells, &around);
    turned_footprint_rows(cells, &rows);
    around &= ~rows;
    // Those that stand on what the ground has there
    int on_it = values()->kind == BUILDING_MINE || values()->kind == BUILDING_MINE_LC
        || values()->kind == BUILDING_MINE_TRANSPORT_LC;
    int some = 0;
    if (!ground_is_free(this, position, rows, left, up, edges, any, one, taken, on_it, some))
        return 0;
    if (values()->kind == BUILDING_TUNNEL_ENTRANCE
        && !tunnels_are_free(position, rows, left, up, edges, one, taken))
        return 0;
    Position first(0, 0, 0);
    Position second(0, 0, 0);
    int has_first = 0;
    int kind = values()->kind;
    if (kind == BUILDING_FACTORY || kind == BUILDING_FACTORY_LC || kind == BUILDING_BASE
        || kind == BUILDING_TELEPORT || kind == BUILDING_TUNNEL_ENTRANCE
        || kind == BUILDING_RECYCLE_CENTER || kind == BUILDING_TRANSPORT_CENTER
        || ((kind == BUILDING_MINE || kind == BUILDING_MINE_LC
        || kind == BUILDING_MINE_TRANSPORT_LC || kind == BUILDING_REFINERY
        || kind == BUILDING_RESOURCE_TRANSPORT_BASE) && values()->field_f4 & 0x31)) {
        int has_second = 0;
        if (!find_doors(this, kind, position, direction, first, second, has_first, has_second))
            return 0;
        if (has_first && !is_open(first))
            return 0;
        if (has_second && !is_open(second))
            return 0;
    }
    RECT tiles = { 0, 0, 0, 0 };
    unsigned __int64 own;
    turned_footprint_rows(cells, &own);
    edges_of_bits(own, position->x - left - 1, position->y - up - 1, &tiles);
    int height;
    float volume;
    if (!can_be_levelled(tiles, &player_part()->get_level()->edges, &height, &volume))
        return 0;
    if (!is_level_about(position, around, left, up, edges, height, found))
        return 0;
    if (on_it && !some)
        return 0;
    if (has_first && !is_level_at_door(first, tiles, height))
        return 0;
    if (values()->kind == BUILDING_TUNNEL_ENTRANCE)
        return supply_reaches(position, values()->power_needed * 2);
    return supply_reaches(position, values()->power_needed);
}

// The same for a harbour, whose door's side has to be at the water
BYTE Building::FUN_004292d0(const Position *position, int direction, int any, int one,
                            Position *taken)
{
    RECT edges = { 0, 0, 0, 0 };
    Held<Building> found(0, 0);
    int down;
    int along;
    int i;
    unsigned cells = mesh->turned_footprints[direction];
    int left = cells >> 30;
    int up = cells >> 28 & 3;
    int column;
    int row;
    unsigned side;
    door_tile(direction, &column, &row, &side);
    int door_x = position->x - left + column;
    int door_y = position->y - up + row;
    int wet = 0;
    switch (side) {
    case 0:
        for (i = 0; i < 4; i++)
            if (1 << (15 - row * 4 - i) & cells
                && g_water_kinds & 1 << (g_tiles[door_y - 1][position->x - left + i] & 15)) {
                wet = 1;
                break;
            }
        break;
    case 1:
        for (i = 0; i < 4; i++)
            if (cells & 1 << (15 - i * 4 - column)
                && g_water_kinds & 1 << (g_tiles[position->y - up + i][door_x + 1] & 15)) {
                wet = 1;
                break;
            }
        break;
    case 2:
        for (i = 0; i < 4; i++)
            if (1 << (15 - row * 4 - i) & cells
                && g_water_kinds & 1 << (g_tiles[door_y + 1][position->x - left + i] & 15)) {
                wet = 1;
                break;
            }
        break;
    case 3:
        for (i = 0; i < 4; i++)
            if (cells & 1 << (15 - i * 4 - column)
                && g_water_kinds & 1 << (g_tiles[position->y - up + i][door_x - 1] & 15)) {
                wet = 1;
                break;
            }
        break;
    }
    if (!wet)
        return 0;
    cells &= 0xffff;
    edges = player_part()->get_level()->edges;
    unsigned __int64 around;
    unsigned __int64 rows;
    FUN_0054a280(cells, &around);
    turned_footprint_rows(cells, &rows);
    around &= ~rows;
    int margin = player_part()->get_level()->border;
    if (door_x - edges.left - margin < 4 || edges.right - margin - door_x < 4
        || door_y - edges.top - margin < 4 || edges.bottom - margin - door_y < 4)
        return 0;
    for (down = 0; down < 6; down++)
        for (along = 0; along < 6; along++) {
            if (!has_cell(rows, down, along))
                continue;
            int x = position->x - left - 1 + along;
            int y = position->y - up - 1 + down;
            if (!is_inside(edges, x, y))
                return 0;
            int ground = g_tiles[y][x] & 15;
            if (ground != 0 && ground != 2 && ground != 4 && ground != 6 && ground != 7)
                return 0;
            if (g_resources[y][x])
                return 0;
            if (!is_free(x, y, any, one, taken))
                return 0;
            if (FUN_0042a240(x, y, 0, &edges))
                return 0;
            if (values()->kind == BUILDING_TUNNEL_ENTRANCE && FUN_0042a240(x, y, 1, &edges))
                return 0;
        }
    Position point((WORD)(position->x * 256 + 128),
                   (WORD)(position->y * 256 + 128), 0);
    Position offset(0, 0, 0);
    mesh->point_of_slot(0x2f, direction << 6, &offset);
    if ((short)offset.x != -0x8000) {
        point.x += offset.x;
        point.y += offset.y;
        if ((g_tiles[point.y >> 8][point.x >> 8] & 0x7000) == 0x4000)
            return 0;
    }
    RECT tiles = { 0, 0, 0, 0 };
    unsigned __int64 own;
    turned_footprint_rows(cells, &own);
    edges_of_bits(own, position->x - left - 1, position->y - up - 1, &tiles);
    int height;
    float volume;
    if (!can_be_levelled(tiles, &player_part()->get_level()->edges, &height, &volume))
        return 0;
    for (down = 0; down < 6; down++)
        for (along = 0; along < 6; along++) {
            if (!has_cell(around, down, along))
                continue;
            int x = position->x - left - 1 + along;
            int y = position->y - up - 1 + down;
            if (!is_inside(edges, x, y))
                return 0;
            if (is_uneven(x, y, height, found))
                return 0;
        }
    return supply_reaches(position, values()->power_needed);
}
