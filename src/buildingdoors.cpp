// The tiles about a building (Class_0072c744, src/building.h): where what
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

static __forceinline void put(Type_004127b0 *point, int x, int y, int layer)
{
    point->field_0 = x;
    point->field_2 = y;
    point->field_4 = layer;
}

// Whether nothing stands on a tile, on ground for a vehicle or a boat
static __forceinline int is_free(int x, int y, int layer, int boat)
{
    DWORD cell = DAT_008dc8a0[y][x];
    if (cell >> (layer * 3 + 12) & 7)
        return 0;
    if (boat)
        return 1 << ground(cell, layer) & DAT_0073a894;
    return 1 << ground(cell, layer) & (WORD)DAT_0073a890;
}

// The free tile so far from a tile in a direction, or the first one in the
// rings of up to 4 about that but not the tile itself; the one so far where
// there's none
void __stdcall FUN_00433cb0(int x, int y, int layer, int direction, int length, int boat,
                            const RECT *edges, const Type_004127b0 *position)
{
    Type_004127b0 *point = (Type_004127b0 *)position;
    int along;
    int up;
    float far_off = (float)length;
    nearest(DAT_00a69d00[direction] * far_off, &along);
    nearest(DAT_00a69900[direction] * far_off, &up);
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
    DWORD cell = DAT_008dc8a0[y][x];
    return ((WORD)DAT_0073a890 & 1 << ground(cell, layer))
        && (cell >> (layer * 3 + 12) & 7) != 4;
}

// The same in the tunnels: one or two tiles off in the direction, or a tile
// beside it, or the tile itself
void Class_0072c744::FUN_004341e0(int x, int y, int layer, int direction, const RECT *edges,
                                  const Type_004127b0 *position)
{
    Type_004127b0 *point = (Type_004127b0 *)position;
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

// The tiles of its footprint from its mesh's slot 0x2e on, the way slot 0x2f
// is from it, marked as what comes out of it goes over them
void Class_0072c744::FUN_00430770()
{
    Type_004127b0 from(0, 0, 0);
    Type_004127b0 to(0, 0, 0);
    int x = field_24.tile_x();
    int y = field_24.tile_y();
    int layer = field_24.layer();
    unsigned cells = field_14->field_1ac[field_2a >> 6];
    int up = cells >> 28 & 3;
    int left = cells >> 30;
    field_14->FUN_005f0100(0x2e, field_2a, &from);
    field_14->FUN_005f0100(0x2f, field_2a, &to);
    if (from.field_0 == 0x8000 || to.field_0 == 0x8000)
        return;
    from.field_0 += 0x80;
    from.field_2 += 0x80;
    to.field_0 += 0x80;
    to.field_2 += 0x80;
    int way = quarter((short)to.field_0 - (short)from.field_0,
                      (short)to.field_2 - (short)from.field_2);
    int along = ((short)from.field_0 >> 8) + left;
    int down = ((short)from.field_2 >> 8) + up;
    switch (way) {
    case 0:
        for (; down >= 0; down--) {
            if (!(cells & 1 << (15 - down * 4 - along)))
                return;
            FUN_00547ad0(0x40, along - left + x, down - up + y, layer, 1);
        }
        break;
    case 1:
        for (; along < 4; along++) {
            if (!(cells & 1 << (15 - down * 4 - along)))
                return;
            FUN_00547ad0(0x40, along - left + x, down - up + y, layer, 1);
        }
        break;
    case 2:
        for (; down < 4; down++) {
            if (!(cells & 1 << (15 - down * 4 - along)))
                return;
            FUN_00547ad0(0x40, along - left + x, down - up + y, layer, 1);
        }
        break;
    case 3:
        for (; along >= 0; along--) {
            if (!(cells & 1 << (15 - down * 4 - along)))
                return;
            FUN_00547ad0(0x40, along - left + x, down - up + y, layer, 1);
        }
        break;
    }
}

// The other end's buildings: of the kind 0x10, those switched on that go with
// it; of the kind 0x19, the one it goes with
void Class_0072c744::FUN_00430d10(Class_0072bcd4 *out)
{
    out->FUN_0056cee0(0, -1, 1);
    if (field_fc == 0x10) {
        Class_0072bcd4 **list = FUN_00477690()->FUN_004cb610();
        int i = -1;
        while (List<ByDestructor>::next_live(*list, i)) {
            Class_0072c744 *building = (Class_0072c744 *)(*list)->field_4[i];
            if (building != this && building->field_fc == 0x10 && building->field_114
                && building->field_294 == this)
                add(out, building);
        }
    } else if (field_fc == 0x19 && field_294) {
        add_inline(out, field_294);
    }
}
