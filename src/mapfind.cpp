// The objects on a tile, found by its bits and by its cell's array: each of
// these takes the tile and its layer and gives the first object there that
// it wants (src/unit.h). The walk drops the objects no longer live from the
// cell's array as it meets them.
#include <windows.h>
#include "unitbase.h"
#include "building.h"
#include "lists.h"
#include "mapfind.h"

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

static __forceinline bool is_at(const Class_00730aec *object, int x, int y, int layer)
{
    Type_004127b0 position(object->field_24.field_0, object->field_24.field_2,
                           object->field_24.field_4);
    return position.tile_x() == x && position.tile_y() == y && position.layer() == layer;
}

static __forceinline bool is_at(const Class_00730aec *object, int x, int y)
{
    Type_004127b0 position(object->field_24.field_0, object->field_24.field_2,
                           object->field_24.field_4);
    return position.tile_x() == x && position.tile_y() == y && !(position.field_4 & 0xe000);
}

// A slot let go of and set to none
static __forceinline void give_none(Class_0073d150 **out)
{
    Class_0073d150 *none = DAT_007372a4;
    let_go(*out);
    *out = none;
}

// The first object there of those slot 302 is of, but for those with slot 45
// and without slot 46.
// With nothing standing on the tile, the first of those with slot 45 and
// without 46
extern "C" void __stdcall FUN_005488c0(int x, int y, int layer, Class_0073d150 **out)
{
    Class_007372b8 *object = 0, *old;
    Type_004127b0 position(0, 0, 0);
    DWORD tile = DAT_008dc8a0[y][x];
    int any = standing(tile, layer) || surface_ground(tile, layer) == 5;
    if (any) {
        Class_00733c70 *&cell = DAT_009cc8b8[(y >> 2) * GRID_WIDTH + (x >> 2)];
        int i = -1;
        while (List<ByDeleting>::next_live_at(cell, i)) {
            old = object;
            start(object, ((Class_00730aec *)cell->field_4[i])->FUN_004775a0());
            let_go(old);
            if (!object->FUN_00546c50_s302()
                || (object->FUN_0049bd90_s45() && !object->FUN_0049bd90_s46()))
                continue;
            if (object->field_54) {
                position.FUN_00413220(&object->field_24);
                if (!(position.tile_x() == x && position.tile_y() == y
                      && position.layer() == layer))
                    continue;
                hold(*out, (Class_0073d150 *)object);
                let_go(object);
                return;
            }
            if (object->FUN_005487b0(x, y, layer)) {
                hold(*out, (Class_0073d150 *)object);
                let_go(object);
                return;
            }
        }
    }
    if (!any && DAT_007e80a0[y][x] > 0) {
        Class_00733c70 *&cell = DAT_009cc8b8[(y >> 2) * GRID_WIDTH + (x >> 2)];
        int i = -1;
        while (List<ByDestructor>::next_live_at(cell, i)) {
            old = object;
            start(object, ((Class_00730aec *)cell->field_4[i])->FUN_004775a0());
            let_go(old);
            if (object->FUN_0049bd90_s45() && !object->FUN_0049bd90_s46()) {
                position.copy(object->field_24);
                if (position.tile_x() == x && position.tile_y() == y
                    && position.layer() == layer) {
                    hold(*out, (Class_0073d150 *)object);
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
extern "C" void __stdcall FUN_00548d30(int x, int y, int layer, Class_0073d150 **out)
{
    Class_007372b8 *object = 0, *old;
    DWORD tile = DAT_008dc8a0[y][x];
    if (standing(tile, layer) || surface_ground(tile, layer) == 5) {
        Class_00733c70 *&cell = DAT_009cc8b8[(y >> 2) * GRID_WIDTH + (x >> 2)];
        int i = -1;
        while (List<ByDeleting>::next_live_at(cell, i)) {
            old = object;
            start(object, ((Class_00730aec *)cell->field_4[i])->FUN_004775a0());
            let_go(old);
            if (!object->FUN_00546c50_s302()
                || (object->FUN_0049bd90_s45() && !object->FUN_0049bd90_s46()))
                continue;
            if (object->field_54) {
                if (!is_at(object, x, y, layer))
                    continue;
                hold(*out, (Class_0073d150 *)object);
                let_go(object);
                return;
            }
            if (object->FUN_005487b0(x, y, layer)) {
                hold(*out, (Class_0073d150 *)object);
                let_go(object);
                return;
            }
        }
    }
    give_none(out);
    let_go(object);
}

// The first object with slot 324 there
extern "C" void __stdcall FUN_00549010(int x, int y, int layer, Class_0073d150 **out)
{
    Class_007372b8 *object = 0, *old;
    DWORD tile = DAT_008dc8a0[y][x];
    if (standing(tile, layer) || surface_ground(tile, layer) == 5) {
        Class_00733c70 *&cell = DAT_009cc8b8[(y >> 2) * GRID_WIDTH + (x >> 2)];
        int i = -1;
        while (List<ByDestructor>::next_live_at(cell, i)) {
            old = object;
            start(object, ((Class_00730aec *)cell->field_4[i])->FUN_004775a0());
            let_go(old);
            if (!object->FUN_0049bd90_s324())
                continue;
            if (object->field_54) {
                if (!is_at(object, x, y, layer))
                    continue;
                hold(*out, (Class_0073d150 *)object);
                let_go(object);
                return;
            }
            if (object->FUN_005487b0(x, y, layer)) {
                hold(*out, (Class_0073d150 *)object);
                let_go(object);
                return;
            }
        }
    }
    give_none(out);
    let_go(object);
}

// The building of kind 0x10 or 0x19 there, or 0
extern "C" Class_007372b8 *__stdcall FUN_005492d0(int x, int y, int layer)
{
    Class_007372b8 *object = 0, *old;
    DWORD tile = DAT_008dc8a0[y][x];
    if (standing(tile, layer) == 4) {
        Class_00733c70 *&cell = DAT_009cc8b8[(y >> 2) * GRID_WIDTH + (x >> 2)];
        int i = -1;
        while (List<ByDeleting>::next_live_at(cell, i)) {
            old = object;
            start(object, ((Class_00730aec *)cell->field_4[i])->FUN_004775a0());
            let_go(old);
            if ((object->FUN_00404110() & 0x10101) != 0x10101)
                continue;
            int kind = ((Class_0072c744 *)object)->field_fc;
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
extern "C" void __stdcall FUN_00549510(int x, int y, int layer, Class_0073d150 **out)
{
    Class_007372b8 *object = 0, *old;
    if (surface_ground(DAT_008dc8a0[y][x], layer) == 5) {
        Class_00733c70 *&cell = DAT_009cc8b8[(y >> 2) * GRID_WIDTH + (x >> 2)];
        int i = -1;
        while (List<ByDestructor>::next_live_at(cell, i)) {
            old = object;
            start(object, ((Class_00730aec *)cell->field_4[i])->FUN_004775a0());
            let_go(old);
            if ((object->FUN_00404110() & 0x201) == 0x201 && (object->field_10[0x54 / 4] & 0x100)
                && is_at(object, x, y)) {
                hold(*out, (Class_0073d150 *)object);
                let_go(object);
                return;
            }
        }
    }
    let_go(object);
}

// The vehicle there
extern "C" void __stdcall FUN_00549750(int x, int y, int layer, Class_0073d150 **out)
{
    Class_007372b8 *object = 0, *old;
    DWORD tile = DAT_008dc8a0[y][x];
    if (standing(tile, layer)) {
        Class_00733c70 *&cell = DAT_009cc8b8[(y >> 2) * GRID_WIDTH + (x >> 2)];
        int i = -1;
        while (List<ByDestructor>::next_live_at(cell, i)) {
            old = object;
            start(object, ((Class_00730aec *)cell->field_4[i])->FUN_004775a0());
            let_go(old);
            if ((object->FUN_00404110() & 0xc00101) == 0xc00101 && is_at(object, x, y, layer)) {
                hold(*out, (Class_0073d150 *)object);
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
extern "C" void __stdcall FUN_005499b0(int x, int y, int layer, Class_0073d150 **out)
{
    Class_007372b8 *object = 0, *old;
    DWORD tile = DAT_008dc8a0[y][x];
    if (standing(tile, layer)) {
        Class_00733c70 *&cell = DAT_009cc8b8[(y >> 2) * GRID_WIDTH + (x >> 2)];
        int i = -1;
        while (List<ByDestructor>::next_live_at(cell, i)) {
            old = object;
            start(object, ((Class_00730aec *)cell->field_4[i])->FUN_004775a0());
            let_go(old);
            if ((object->FUN_00404110() & 0xc00101) == 0xc00101 && is_at(object, x, y, layer)) {
                int kind = object->field_10[0x98 / 4] >> 3 & 7;
                if ((kind != 3 && kind != 4 && kind != 5) || (object->field_4 & 0xc0000)) {
                    hold(*out, (Class_0073d150 *)object);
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
extern "C" void __stdcall FUN_00549c30(int x, int y, int index, Class_0073d150 **out)
{
    Class_00732688 *object = 0, *old;
    if (DAT_007e80a0[y][x] & 1 << index) {
        Class_00733c70 *&cell = DAT_009cc8b8[(y >> 2) * GRID_WIDTH + (x >> 2)];
        int i = -1;
        while (List<ByDestructor>::next_live_at(cell, i)) {
            old = object;
            start(object, ((Class_00730aec *)cell->field_4[i])->FUN_004775a0());
            let_go(old);
            if ((object->FUN_00404110() & 0xc00101) == 0xc00101 && is_at(object, x, y)
                && object->FUN_004b5210(index)) {
                hold(*out, (Class_0073d150 *)object);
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
