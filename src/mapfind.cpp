// The objects on a tile, found by its bits and by its cell's array: each of
// these takes the tile and its layer and gives the first object there that
// it wants (src/unit.h). The walk drops the objects no longer live from the
// cell's array as it meets them.
#include <windows.h>
#include "unitbase.h"
#include "building.h"
#include "lists.h"
#include "mapfind.h"
#include "objectkind.h"

// By tile, y first: the layers' bits for the shots and mines on it
extern "C" WORD DAT_007e80a0[256][256];

// What stands on a tile's layer (0x547380's three bits; 4 a building),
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
    CountedObject *none = DAT_007372a4;
    let_go(*out);
    *out = none;
}

// The first object there of those slot 302 is of, but for those with slot 45
// and without slot 46.
// With nothing standing on the tile, the first of those with slot 45 and
// without 46
extern "C" void __stdcall FUN_005488c0(int x, int y, int layer, CountedObject **out)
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
            if (!object->FUN_00546c50_s302()
                || (object->FUN_0049bd90_s45() && !object->FUN_0049bd90_s46()))
                continue;
            if (object->field_54) {
                position.assign(&object->position);
                if (!(position.tile_x() == x && position.tile_y() == y
                      && position.layer() == layer))
                    continue;
                hold(*out, (CountedObject *)object);
                let_go(object);
                return;
            }
            if (object->FUN_005487b0(x, y, layer)) {
                hold(*out, (CountedObject *)object);
                let_go(object);
                return;
            }
        }
    }
    if (!any && DAT_007e80a0[y][x] > 0) {
        CellArray *&cell = g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
        int i = -1;
        while (List<ByDestructor>::next_live_at(cell, i)) {
            old = object;
            start(object, ((MapObject *)cell->elements[i])->vehicle());
            let_go(old);
            if (object->FUN_0049bd90_s45() && !object->FUN_0049bd90_s46()) {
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

// The first of them, slots 45 and 46 as in 0x5488c0
extern "C" void __stdcall FUN_00548d30(int x, int y, int layer, CountedObject **out)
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
            if (!object->FUN_00546c50_s302()
                || (object->FUN_0049bd90_s45() && !object->FUN_0049bd90_s46()))
                continue;
            if (object->field_54) {
                if (!is_at(object, x, y, layer))
                    continue;
                hold(*out, (CountedObject *)object);
                let_go(object);
                return;
            }
            if (object->FUN_005487b0(x, y, layer)) {
                hold(*out, (CountedObject *)object);
                let_go(object);
                return;
            }
        }
    }
    give_none(out);
    let_go(object);
}

// The first object with slot 324 there
extern "C" void __stdcall FUN_00549010(int x, int y, int layer, CountedObject **out)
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
            if (!object->FUN_0049bd90_s324())
                continue;
            if (object->field_54) {
                if (!is_at(object, x, y, layer))
                    continue;
                hold(*out, (CountedObject *)object);
                let_go(object);
                return;
            }
            if (object->FUN_005487b0(x, y, layer)) {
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
extern "C" PlacedObject *__stdcall FUN_005492d0(int x, int y, int layer)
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
            if ((object->class_bits() & OBJECT_BUILDING) != OBJECT_BUILDING)
                continue;
            int kind = ((Building *)object)->building_kind;
            if (kind != 0x10 && kind != 0x19)
                continue;
            if (object->field_54) {
                if (!is_at(object, x, y, layer))
                    continue;
                let_go(object);
                return object;
            }
            if (object->FUN_005487b0(x, y, layer)) {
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
            if ((object->class_bits() & OBJECT_SCENERY) == OBJECT_SCENERY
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
extern "C" void __stdcall FUN_00549750(int x, int y, int layer, CountedObject **out)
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
            if ((object->class_bits() & OBJECT_VEHICLE) == OBJECT_VEHICLE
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

// The vehicle there that stands on it: of those with 0x18, 0x20 or 0x28 in
// their values' +0x98, only the ones with bit 18 or 19 of +4
extern "C" void __stdcall FUN_005499b0(int x, int y, int layer, CountedObject **out)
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
            if ((object->class_bits() & OBJECT_VEHICLE) == OBJECT_VEHICLE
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

// The vehicle that has one of the ways' bits of a tile (0x7e80a0's), on the
// surface: it's on the tile, and that place of its route is taken up. The slot
// is left as it was if there's none
extern "C" void __stdcall object_at_height(int x, int y, int index, CountedObject **out)
{
    Vehicle *object = 0, *old;
    if (DAT_007e80a0[y][x] & 1 << index) {
        CellArray *&cell = g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
        int i = -1;
        while (List<ByDestructor>::next_live_at(cell, i)) {
            old = object;
            start(object, ((MapObject *)cell->elements[i])->vehicle());
            let_go(old);
            if ((object->class_bits() & OBJECT_VEHICLE) == OBJECT_VEHICLE && is_at(object, x, y)
                && object->FUN_004b5210(index)) {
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
