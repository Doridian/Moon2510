// The tiles about a building (Building, src/building.h): where what
// comes out of it can stand, those its door's way goes over, and the other
// buildings that go with it.
#include <windows.h>
#include "angles.h"
#include "building.h"
#include "lists.h"
#include "mesh.h"
#include "player.h"
#include "terrain.h"
#include "vehicle.h"
#include "buildingkind.h"
#include "buildingpoints.h"

static __forceinline void put(Position *point, int x, int y, int layer)
{
    point->x = x;
    point->y = y;
    point->z = layer;
}

// Whether nothing stands on a tile, on ground for a vehicle or a boat
static __forceinline int is_free(int x, int y, int layer, int boat)
{
    DWORD cell = g_tiles[y][x];
    if (cell >> (layer * 3 + 12) & 7)
        return 0;
    if (boat)
        return 1 << ground(cell, layer) & g_water_kinds;
    return 1 << ground(cell, layer) & (WORD)g_ground_kinds_to_stand;
}

// The free tile so far from a tile in a direction, or the first one in the
// rings of up to 4 about that but not the tile itself; the one so far where
// there's none
void __stdcall find_free_tile_ahead(int x, int y, int layer, int direction, int length, int boat,
                                    const RECT *edges, const Position *position)
{
    Position *point = (Position *)position;
    int along;
    int up;
    float far_off = (float)length;
    nearest(g_sines[direction] * far_off, &along);
    nearest(g_cosines[direction] * far_off, &up);
    int to_x = along + x;
    int to_y = y - up;
    if (is_free(to_x, to_y, layer, boat)) {
        put(point, to_x, to_y, layer);
        return;
    }
    int tries = 10;
    for (int ring = 1; tries-- >= 0; ring++) {
        int left = to_x - ring;
        if (left < edges->left)
            left = edges->left;
        int right = to_x + ring;
        if (right >= edges->right)
            right = edges->right - 1;
        int top = to_y - ring;
        if (top < edges->top)
            top = edges->top;
        int bottom = to_y + ring;
        if (bottom >= edges->bottom)
            bottom = edges->bottom - 1;
        int i;
        for (i = left; i <= right; i++)
            if ((i != x || top != y) && is_free(i, top, layer, boat)) {
                put(point, i, top, layer);
                return;
            }
        for (i = left; i <= right; i++)
            if ((i != x || bottom != y) && is_free(i, bottom, layer, boat)) {
                put(point, i, bottom, layer);
                return;
            }
        for (i = top + 1; i < bottom; i++)
            if ((left != x || i != y) && is_free(left, i, layer, boat)) {
                put(point, left, i, layer);
                return;
            }
        for (i = top + 1; i < bottom; i++)
            if ((right != x || i != y) && is_free(right, i, layer, boat)) {
                put(point, right, i, layer);
                return;
            }
        if (ring + 1 > 4) {
            put(point, to_x, to_y, layer);
            return;
        }
    }
}

// Whether a tile is within the edges, on ground for a vehicle, and has no
// building on it
static __forceinline int can_stand(int x, int y, int layer, const RECT *edges)
{
    if (x < edges->left || x >= edges->right || y < edges->top || y >= edges->bottom)
        return 0;
    DWORD cell = g_tiles[y][x];
    return ((WORD)g_ground_kinds_to_stand & 1 << ground(cell, layer))
        && (cell >> (layer * 3 + 12) & 7) != 4;
}

// The same in the tunnels: one or two tiles off in the direction, or a tile
// beside it, or the tile itself
void Building::find_exit(int x, int y, int layer, int direction, const RECT *edges,
                         const Position *position)
{
    Position *point = (Position *)position;
    int step_x;
    int step_y;
    switch (direction >> 6) {
    case 0:
    default:
        step_x = 0;
        step_y = -1;
        break;
    case 2:
        step_x = 0;
        step_y = 1;
        break;
    case 1:
        step_x = 1;
        step_y = 0;
        break;
    case 3:
        step_x = -1;
        step_y = 0;
        break;
    }
    int to_x = x;
    int to_y = y;
    int steps = 0;
    for (;;) {
        to_x += step_x;
        to_y += step_y;
        if (!can_stand(to_x, to_y, layer, edges))
            break;
        if (++steps > 1)
            break;
    }
    if (steps > 0) {
        put(point, to_x, to_y, layer);
        return;
    }
    if (can_stand(x, y + 1, layer, edges)) {
        put(point, x, y + 1, layer);
        return;
    }
    if (can_stand(x, y - 1, layer, edges)) {
        put(point, x, y - 1, layer);
        return;
    }
    if (can_stand(x - 1, y, layer, edges)) {
        put(point, x - 1, y, layer);
        return;
    }
    if (can_stand(x + 1, y, layer, edges)) {
        put(point, x + 1, y, layer);
        return;
    }
    put(point, x, y, layer);
}

// Which quarter a way goes in: 0 up the map, 1 along it
static __forceinline int quarter(int x, int y)
{
    int angle = angle_of(x, y);
    if (angle > 0xe0 || angle <= 0x20)
        return 0;
    if (angle <= 0x60)
        return 1;
    if (angle <= 0xa0)
        return 2;
    return 3;
}

// The tiles of its footprint from inside its door on, the way the point before it
// is from it, marked as what comes out of it goes over them
void Building::mark_exit_tiles()
{
    Position from(0, 0, 0);
    Position to(0, 0, 0);
    int x = position.tile_x();
    int y = position.tile_y();
    int layer = position.layer();
    unsigned cells = mesh->turned_footprints[heading >> 6];
    int up = cells >> 28 & 3;
    int left = cells >> 30;
    mesh->point_of_slot(POINT_INSIDE_DOOR, heading, &from);
    mesh->point_of_slot(POINT_BEFORE_DOOR, heading, &to);
    if (from.x == 0x8000 || to.x == 0x8000)
        return;
    from.x += 0x80;
    from.y += 0x80;
    to.x += 0x80;
    to.y += 0x80;
    int way = quarter((short)to.x - (short)from.x,
                      (short)to.y - (short)from.y);
    int along = ((short)from.x >> 8) + left;
    int down = ((short)from.y >> 8) + up;
    switch (way) {
    case 0:
        for (; down >= 0; down--) {
            if (!(cells & 1 << (15 - down * 4 - along)))
                return;
            show_on_tile(0x40, along - left + x, down - up + y, layer, 1);
        }
        break;
    case 1:
        for (; along < 4; along++) {
            if (!(cells & 1 << (15 - down * 4 - along)))
                return;
            show_on_tile(0x40, along - left + x, down - up + y, layer, 1);
        }
        break;
    case 2:
        for (; down < 4; down++) {
            if (!(cells & 1 << (15 - down * 4 - along)))
                return;
            show_on_tile(0x40, along - left + x, down - up + y, layer, 1);
        }
        break;
    case 3:
        for (; along >= 0; along--) {
            if (!(cells & 1 << (15 - down * 4 - along)))
                return;
            show_on_tile(0x40, along - left + x, down - up + y, layer, 1);
        }
        break;
    }
}

// The other ends: a teleport's, those switched on that go with it; a tunnel's, the
// one it goes with
void Building::find_linked_exits(ObjectArray *out)
{
    out->set_size(0, -1, 1);
    if (building_kind == BUILDING_TELEPORT) {
        ObjectArray **list = player_part()->buildings_slot();
        int i = -1;
        while (List<ByDestructor>::next_live(*list, i)) {
            Building *building = (Building *)(*list)->elements[i];
            if (building != this && building->building_kind == BUILDING_TELEPORT && building->is_on
                && building->linked_building == this)
                add(out, building);
        }
    } else if (building_kind == BUILDING_TUNNEL_ENTRANCE && linked_building) {
        add_inline(out, linked_building);
    }
}
