// The objects on a tile, found by its bits and by its cell's array: each of
// these takes the tile and its layer and gives the first object there that
// it wants (src/unit.h). The walk drops the objects no longer live from the
// cell's array as it meets them.
#include <windows.h>
#include "unitbase.h"
#include "building.h"
#include "lists.h"
#include "mapfind.h"
#include "buildingkind.h"
#include "objectkind.h"

// What stands on a tile's layer (PlacedObject::set_footprint_tiles's three bits; 4 a building),
static __forceinline int standing(DWORD tile, int layer)
{
    return tile >> (layer * 3 + 12) & 7;
}

// The kind of ground, on the surface
static __forceinline int surface_ground(DWORD tile, int layer)
{
    return layer == 0 ? tile & 15 : 0;
}

static __forceinline bool is_at(const MapObject *object, int x, int y, int layer)
{
    Position position(object->position.x, object->position.y,
                      object->position.z);
    return position.tile_x() == x && position.tile_y() == y && position.layer() == layer;
}

static __forceinline bool is_at(const MapObject *object, int x, int y)
{
    Position position(object->position.x, object->position.y,
                      object->position.z);
    return position.tile_x() == x && position.tile_y() == y && !(position.z & 0xe000);
}

// A slot let go of and set to none
static __forceinline void give_none(CountedObject **out)
{
    CountedObject *none = g_null_object_unitbase;
    let_go(*out);
    *out = none;
}

// The first object there of those that can be hit (can_be_hit), but for walls
// (is_wall) without is_flier_down.
// With nothing standing on the tile, the first of the walls without
// is_flier_down
extern "C" void __stdcall find_object_at(int x, int y, int layer, CountedObject **out)
{
    PlacedObject *object = 0, *old;
    Position position(0, 0, 0);
    DWORD tile = g_tiles[y][x];
    int any = standing(tile, layer) || surface_ground(tile, layer) == 5;
    if (any) {
        CellArray *&cell = g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
        int i = -1;
        while (List<ByDeleting>::next_live_at(cell, i)) {
            old = object;
            start(object, ((MapObject *)cell->elements[i])->vehicle());
            let_go(old);
            if (!object->can_be_hit()
                || (object->is_wall() && !object->is_flier_down()))
                continue;
            if (object->is_one_tile) {
                position.assign(&object->position);
                if (!(position.tile_x() == x && position.tile_y() == y
                      && position.layer() == layer))
                    continue;
                hold(*out, (CountedObject *)object);
                let_go(object);
                return;
            }
            if (object->footprint_bits_at(x, y, layer)) {
                hold(*out, (CountedObject *)object);
                let_go(object);
                return;
            }
        }
    }
    if (!any && g_heights_taken[y][x] > 0) {
        CellArray *&cell = g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
        int i = -1;
        while (List<ByDestructor>::next_live_at(cell, i)) {
            old = object;
            start(object, ((MapObject *)cell->elements[i])->vehicle());
            let_go(old);
            if (object->is_wall() && !object->is_flier_down()) {
                position.copy(object->position);
                if (position.tile_x() == x && position.tile_y() == y
                    && position.layer() == layer) {
                    hold(*out, (CountedObject *)object);
                    let_go(object);
                    return;
                }
            }
        }
    }
    give_none(out);
    let_go(object);
}

// The first of them, is_wall and is_flier_down as in find_object_at
extern "C" void __stdcall hittable_object_at(int x, int y, int layer, CountedObject **out)
{
    PlacedObject *object = 0, *old;
    DWORD tile = g_tiles[y][x];
    if (standing(tile, layer) || surface_ground(tile, layer) == 5) {
        CellArray *&cell = g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
        int i = -1;
        while (List<ByDeleting>::next_live_at(cell, i)) {
            old = object;
            start(object, ((MapObject *)cell->elements[i])->vehicle());
            let_go(old);
            if (!object->can_be_hit()
                || (object->is_wall() && !object->is_flier_down()))
                continue;
            if (object->is_one_tile) {
                if (!is_at(object, x, y, layer))
                    continue;
                hold(*out, (CountedObject *)object);
                let_go(object);
                return;
            }
            if (object->footprint_bits_at(x, y, layer)) {
                hold(*out, (CountedObject *)object);
                let_go(object);
                return;
            }
        }
    }
    give_none(out);
    let_go(object);
}

// The first object with slot 355 there
extern "C" void __stdcall first_object_on(int x, int y, int layer, CountedObject **out)
{
    PlacedObject *object = 0, *old;
    DWORD tile = g_tiles[y][x];
    if (standing(tile, layer) || surface_ground(tile, layer) == 5) {
        CellArray *&cell = g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
        int i = -1;
        while (List<ByDestructor>::next_live_at(cell, i)) {
            old = object;
            start(object, ((MapObject *)cell->elements[i])->vehicle());
            let_go(old);
            if (!object->FUN_00557310_s355())
                continue;
            if (object->is_one_tile) {
                if (!is_at(object, x, y, layer))
                    continue;
                hold(*out, (CountedObject *)object);
                let_go(object);
                return;
            }
            if (object->footprint_bits_at(x, y, layer)) {
                hold(*out, (CountedObject *)object);
                let_go(object);
                return;
            }
        }
    }
    give_none(out);
    let_go(object);
}

// The building of kind 0x10 or 0x19 there, or 0
extern "C" PlacedObject *__stdcall teleport_or_tunnel_at(int x, int y, int layer)
{
    PlacedObject *object = 0, *old;
    DWORD tile = g_tiles[y][x];
    if (standing(tile, layer) == 4) {
        CellArray *&cell = g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
        int i = -1;
        while (List<ByDeleting>::next_live_at(cell, i)) {
            old = object;
            start(object, ((MapObject *)cell->elements[i])->vehicle());
            let_go(old);
            if (!IS_A(object, OBJECT_BUILDING))
                continue;
            int kind = ((Building *)object)->building_kind;
            if (kind != BUILDING_TELEPORT && kind != BUILDING_TUNNEL_ENTRANCE)
                continue;
            if (object->is_one_tile) {
                if (!is_at(object, x, y, layer))
                    continue;
                let_go(object);
                return object;
            }
            if (object->footprint_bits_at(x, y, layer)) {
                let_go(object);
                return object;
            }
        }
    }
    let_go(object);
    return 0;
}

// The bridge's object there; what the slot had stays if there's none
extern "C" void __stdcall bridge_part_at(int x, int y, int layer, CountedObject **out)
{
    PlacedObject *object = 0, *old;
    if (surface_ground(g_tiles[y][x], layer) == 5) {
        CellArray *&cell = g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
        int i = -1;
        while (List<ByDestructor>::next_live_at(cell, i)) {
            old = object;
            start(object, ((MapObject *)cell->elements[i])->vehicle());
            let_go(old);
            if (IS_A(object, OBJECT_SCENERY)
                && (object->entry_values[0x54 / 4] & 0x100) && is_at(object, x, y)) {
                hold(*out, (CountedObject *)object);
                let_go(object);
                return;
            }
        }
    }
    let_go(object);
}

// The vehicle there
extern "C" void __stdcall vehicle_on_tile(int x, int y, int layer, CountedObject **out)
{
    PlacedObject *object = 0, *old;
    DWORD tile = g_tiles[y][x];
    if (standing(tile, layer)) {
        CellArray *&cell = g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
        int i = -1;
        while (List<ByDestructor>::next_live_at(cell, i)) {
            old = object;
            start(object, ((MapObject *)cell->elements[i])->vehicle());
            let_go(old);
            if (IS_A(object, OBJECT_VEHICLE)
                && is_at(object, x, y, layer)) {
                hold(*out, (CountedObject *)object);
                let_go(object);
                return;
            }
        }
    } else
        give_none(out);
    let_go(object);
}

// The vehicle there that stands on it: of those of the kinds of chassis 3 to 5
// (bits 3 to 5 of value 38), only the ones with bit 18 or 19 of their flags
extern "C" void __stdcall standing_vehicle_on(int x, int y, int layer, CountedObject **out)
{
    PlacedObject *object = 0, *old;
    DWORD tile = g_tiles[y][x];
    if (standing(tile, layer)) {
        CellArray *&cell = g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
        int i = -1;
        while (List<ByDestructor>::next_live_at(cell, i)) {
            old = object;
            start(object, ((MapObject *)cell->elements[i])->vehicle());
            let_go(old);
            if (IS_A(object, OBJECT_VEHICLE)
                && is_at(object, x, y, layer)) {
                int kind = object->entry_values[0x98 / 4] >> 3 & 7;
                if ((kind != 3 && kind != 4 && kind != 5) || (object->flags & 0xc0000)) {
                    hold(*out, (CountedObject *)object);
                    let_go(object);
                    return;
                }
            }
        }
    } else
        give_none(out);
    let_go(object);
}

// The vehicle that has one of the ways' bits of a tile (g_heights_taken's), on the
// surface: it's on the tile, and that place of its route is taken up. The slot
// is left as it was if there's none
extern "C" void __stdcall object_at_height(int x, int y, int index, CountedObject **out)
{
    Vehicle *object = 0, *old;
    if (g_heights_taken[y][x] & 1 << index) {
        CellArray *&cell = g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
        int i = -1;
        while (List<ByDestructor>::next_live_at(cell, i)) {
            old = object;
            start(object, ((MapObject *)cell->elements[i])->vehicle());
            let_go(old);
            if (IS_A(object, OBJECT_VEHICLE) && is_at(object, x, y)
                && object->takes_height(index)) {
                hold(*out, (CountedObject *)object);
                let_go(object);
                return;
            }
        }
    } else {
        let_go(*out);
        *out = 0;
        return;
    }
    let_go(object);
}
