// The vehicles that lay their ammunition on the ground (Class_00735bc4,
// src/vehicle.h): told to (action 13), or by a script over an area or along
// a list of tiles. A flying one lands first (state 8) and takes off after it
// (9); the mesh's third animation runs down to the ground (10), an object is
// left there (11), and it runs back up (12).
#include <windows.h>
#include "vehicle.h"
#include "effects.h"
#include "globals.h"
#include "lists.h"
#include "mesh.h"
#include "mission.h"
#include "objects.h"
#include "player.h"
#include "serial.h"
#include "unitbase.h"

// The null object this file's functions store in a slot they clear: 0
static Class_0073d150 *const DAT_00735bc0 = 0;

// By tile: from bit 3, whether something is laid there, in each layer
extern "C" BYTE DAT_008080a0[256][256];

// The rows of a circle (0x40cf20 makes them): the first and the last tile of
// each, 32 the middle
extern "C" int DAT_0075a058[32][65][2];

// Sines and cosines, by 256ths of a turn
extern "C" const float DAT_00a69900[256];
extern "C" const float DAT_00a69d00[256];

// What's laid at a tile, not held: one of the players' with the bits given
// (src/ doesn't have it); the slot given takes it, held
extern "C" int __stdcall FUN_004989d0(int x, int y, int layer, WORD players,
                                      Class_0073d150 **found);
// The tiles of a line between two points, added to a list or in its place
#ifdef PORT                             // as src/points.cpp has it: one with a copying of its own
extern "C" void __stdcall FUN_00411ea0(Type_0042cb30 from, Type_0042cb30 to, int a,
                                       Class_0072cd10 *points);
#else
extern "C" void __stdcall FUN_00411ea0(Type_004127b0 from, Type_004127b0 to, int a,
                                       Class_0072cd10 *points);
#endif

// Random's step: 0 to 0x7fff
static __forceinline int next_random()
{
    DAT_00757134 = DAT_00757134 * 0x343fd + 0x269ec3;
    return (DAT_00757134 >> 16) & 0x7fff;
}

// A player's friends and those of its other word, by bit
static __forceinline WORD friends_of(Class_00733b90 *part)
{
    return part->field_22 | part->field_20;
}

// The positions made one by one, cleared
static __forceinline void construct_elements(Type_004127b0 *elements, int count)
{
    memset(elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        ::new ((void *)elements) Type_004127b0(0, 0, 0);
}

// A frame of the mesh's third animation, unless it hasn't that many
static __forceinline void show_frame(Class_00735bc4 *unit, int frame)
{
    if (frame < unit->field_14->frames(2))
        unit->field_34[2] = (BYTE)frame;
}

// --- made, let go of, saved ---------------------------------------------------

Class_00735bc4 *Class_00735bc4::FUN_00531f70()
{
    FUN_004a59b0();
    field_1ac.copy(Type_004127b0(0, 0, 0));
    field_1b2.copy(Type_004127b0(0, 0, 0));
    field_1b8.copy(Type_004127b0(0, 0, 0));
    field_1c0.field_4 = 0;
    field_1c0.field_8 = field_1c0.field_c = field_1c0.field_10 = 0;
    set_vftable(&field_1c0, &Class_0072cd10::vftable);
    set_vftable(this, &vftable);
    field_c2 |= 0x40;
    field_1a0 = 0;
    field_19c = 0;
    return this;
}

Class_00735bc4 *Class_00735bc4::FUN_00532000(unsigned flags)
{
    set_vftable(this, &vftable);
    set_vftable(&field_1c0, &Class_0072cd20::vftable);
    if (field_1c0.field_4) {
        FUN_0071e2bc(field_1c0.field_4);
        field_1c0.field_4 = 0;
    }
    set_vftable(&field_1c0, &Class_0072b394::vftable);
    FUN_004a5b60();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_00735bc4::FUN_00532060(int entry)
{
    if (!FUN_004a5ca0(entry))
        return 0;
    field_198 = field_10[0xd0 / 4];
    show_frame(this, field_10[0xd4 / 4]);
    return 1;
}

#define STREAM_PART(part, slot) \
    if (!(&part)->slot(stream)) \
        stream->field_8 = STATUS_MISUSE

int Class_00735bc4::FUN_005320b0(Class_0073d078 *stream)
{
    if (!FUN_004a6ff0(stream))
        return 0;
    read_value(stream, field_198);
    read_value(stream, field_19c);
    read_value(stream, field_1a0);
    read_value(stream, field_1a4);
    read_value(stream, field_1a8);
    STREAM_PART(field_1ac, FUN_006ff8e0);
    STREAM_PART(field_1b2, FUN_006ff8e0);
    STREAM_PART(field_1b8, FUN_006ff8e0);
    read_value(stream, field_1be);
    STREAM_PART(field_1c0, FUN_00438790);
    return 1;
}

int Class_00735bc4::FUN_005321a0(Class_0073d078 *stream)
{
    if (!FUN_004a7400(stream))
        return 0;
    write_value(stream, field_198);
    write_value(stream, field_19c);
    write_value(stream, field_1a0);
    write_value(stream, field_1a4);
    write_value(stream, field_1a8);
    STREAM_PART(field_1ac, FUN_006ff930);
    STREAM_PART(field_1b2, FUN_006ff930);
    STREAM_PART(field_1b8, FUN_006ff930);
    write_value(stream, field_1be);
    STREAM_PART(field_1c0, FUN_00438870);
    return 1;
}

// --- its action ---------------------------------------------------------------

void Class_00735bc4::FUN_005322b0(Class_00733b90 *part, int b)
{
    if (!FUN_00477690()->is_friend(part)) {
        switch (field_f8) {
        case 8:
        case 9:
            FUN_00535bf0(9);
            break;
        case 10:
        case 11:
            raise();
            FUN_00535bf0(12);
            break;
        }
        array_remove_all(&field_1c0);
        field_19c = 0;
    }
    FUN_004a7e20(part, b);
}

int Class_00735bc4::FUN_005323b0()
{
    if (FUN_004a7ef0())
        return 1;
    switch (field_f8) {
    case 8:
    case 9:
        if (!FUN_004a90d0()) {
            if (field_f8 == 8) {
                field_1a4 = field_10[0xd8 / 4] - field_34[2];
                FUN_00477830(0x20);
                FUN_00535bb0(10);
            } else {
                FUN_00536610(1);
                if (field_1c & 0x20)
                    FUN_00477880(0x20);
                FUN_00535bb0(0);
            }
        }
        return 1;
    case 10:
        if (field_1a4 > 0) {
            --field_1a4;
            show_frame(this, field_34[2] + 1);
        } else {
            show_frame(this, field_10[0xdc / 4]);
            FUN_00535bb0(11);
        }
        return 1;
    case 11:
        if (field_198 > 0) {
            FUN_00534100();
            --field_198;
            Class_00731624 *object = (Class_00731624 *)FUN_00461700(sizeof(Class_00731624));
            object = object ? object->FUN_00497ec0() : 0;
            object->FUN_004768f0(field_10[0xcc / 4]);
            object->FUN_0054b6f0(friends_of(FUN_00477690()));
            object->FUN_0049bd80(tile_x(), tile_y(), layer(), 0, 1);
            object->FUN_00498110(FUN_00477690());
            if (field_198 == 0) {
                FUN_00535980(2, -1);
                if (!flies())
                    FUN_00477690()->FUN_004ce360(this, 0);
            }
            raise();
            FUN_00535bb0(12);
            if (object)
                object->give_up();
        } else {
            FUN_00535bb0(12);
        }
        return 1;
    case 12:
        if (field_1a4 > 0) {
            --field_1a4;
            show_frame(this, field_1a8 + field_34[2]);
        } else {
            show_frame(this, field_10[0xd4 / 4]);
            FUN_00477880(0x20);
            FUN_00536610(1);
            FUN_00535bb0(0);
        }
        return 1;
    }
    return 0;
}

void Class_00735bc4::FUN_005326d0()
{
    if (field_100.field_0 != 13) {
        if (field_f8 >= 8 && field_f8 <= 12) {
            switch (field_f8) {
            case 8:
            case 9:
                FUN_00535bf0(9);
                break;
            case 10:
            case 11:
                raise();
                FUN_00535bf0(12);
                break;
            }
        } else {
            FUN_004a8980();
        }
    } else if (field_f8 == 0 || (field_f8 > 7 && field_f8 <= 12)) {
        FUN_005327a0();
    } else {
        FUN_004a8980();
    }
}

void Class_00735bc4::FUN_005327a0()
{
    Type_00535210 action;
    start(action.field_10.field_0, field_100.field_10.field_0);
    field_100.field_0 = 0;
    clear(field_100.field_10.field_0, DAT_00735bc0);
    if (field_198 > 0 && !(DAT_008080a0[tile_y()][tile_x()] & 8 << layer())) {
        if (flies()) {
            FUN_00536610(0);
            FUN_004b2800(-1, -1, 1, 0xff, 0xff, -1);
            FUN_00535bf0(8);
        } else {
            field_1a4 = field_10[0xd8 / 4] - field_34[2];
            FUN_00477830(0x20);
            FUN_00536610(0);
            FUN_00535bf0(10);
        }
    }
    release(action.field_10.field_0);
}

void Class_00735bc4::FUN_005328f0()
{
    FUN_004a8f40();
    switch (field_f8) {
    case 8:
    case 9:
        FUN_00535bf0(9);
        break;
    case 10:
    case 11:
        raise();
        FUN_00535bf0(12);
        break;
    }
    array_remove_all(&field_1c0);
    field_19c = 0;
}

int Class_00735bc4::FUN_005329b0()
{
    if (!Class_00732688::LS_004b3d40())
        return 0;
    if (field_1a0-- <= 0) {
        FUN_005329e0();
        field_1a0 = 11;
    }
    return 1;
}

// What's laid by its player's enemies at a point in front of it, or a little
// to a side, hit
static __forceinline int rounded(float value)
{
    int result;
    int *place = &result;
#ifdef PORT
    *place = (int)lrintf(value);
#else
    __asm {
        fld value
        mov eax, place
        fistp dword ptr [eax]
    }
#endif
    return result;
}

static __forceinline void hit_at(Class_00735bc4 *unit, int turn, float distance, int layer)
{
    int across = rounded(DAT_00a69d00[(BYTE)(unit->field_2a + turn)] * distance);
    int up = rounded(DAT_00a69900[(BYTE)(unit->field_2a + turn)] * distance);
    int y = (unit->field_24.field_2 - up) >> 8;
    int x = (unit->field_24.field_0 + across) >> 8;
    Class_00730aec *object = 0;
    if (FUN_004989d0(x, y, layer, ~unit->FUN_00477690()->field_20, (Class_0073d150 **)&object))
        ((Class_007372b8 *)object)->FUN_0054a1c0(&object->field_24, 0, 0x7fff, 2);
    if (object)
        object->give_up();
}

void Class_00735bc4::FUN_005329e0()
{
    int z = layer();
    hit_at(this, 0x20, 362.0f, z);
    hit_at(this, 0, 256.0f, z);
    hit_at(this, -0x20, 362.0f, z);
}

void Class_00735bc4::FUN_00532ca0()
{
    WORD players = FUN_00477690()->field_20;
    int range = field_10[0xc4 / 4];
    int z = layer();
    int x0 = field_24.field_0 >> 10;
    int y0 = field_24.field_2 >> 10;
    RECT edges = FUN_00477690()->FUN_004c82b0()->field_8;
    int left = x0 - range < edges.left >> 2 ? edges.left >> 2 : x0 - range;
    int right = x0 + range < edges.right >> 2 ? x0 + range : (edges.right - 1) >> 2;
    int top = y0 - range < edges.top >> 2 ? edges.top >> 2 : y0 - range;
    int bottom = y0 + range < edges.bottom >> 2 ? y0 + range : (edges.bottom - 1) >> 2;
    for (int y = top; y <= bottom; y++) {
        int first = DAT_0075a058[range][y0 - y + 32][0] + x0 - 32;
        if (first < left)
            first = left;
        int last = DAT_0075a058[range][y0 - y + 32][1] + x0 - 32;
        if (last > right)
            last = right;
        for (int x = first; x <= last; x++) {
            Class_00733c70 **cell = &DAT_009cc8b8[y * GRID_WIDTH + x];
            int i = -1;
            while (List<Inline>::next_live(*cell, i)) {
                Class_00730aec *found =
                    static_cast<Class_00730aec *>((*cell)->field_4[i])->FUN_004775a0();
                if ((found->FUN_00404110() & 0x801) == 0x801
                    && ((Class_00731624 *)found)->FUN_00498130()->field_8->field_30 & (WORD)~players
                    && found->field_24.layer() == z)
                    ((Class_00731624 *)found)->FUN_00547ac0_s309(players);
            }
        }
    }
}

// --- an area, or a list of tiles ----------------------------------------------

int Class_00735bc4::FUN_00532f50(WORD x, WORD y, WORD z, WORD to_x, WORD to_y, WORD to_z,
                                 int way)
{
    field_1ac.field_0 = x;
    field_1ac.field_2 = y;
    field_1ac.field_4 = z;
    field_1b2.field_0 = to_x;
    field_1b2.field_2 = to_y;
    field_1b2.field_4 = to_z;
    if (x > to_x) {
        field_1b2.field_0 = x;
        field_1ac.field_0 = to_x;
    }
    if (y > to_y) {
        field_1b2.field_2 = y;
        field_1ac.field_2 = to_y;
    }
    // It starts at the corner nearest to it, along the longer side
    int own_x = tile_x();
    int own_y = tile_y();
    if (size_of(own_x - field_1ac.field_0) < size_of(own_x - field_1b2.field_0)) {
        if (size_of(own_y - field_1ac.field_2) <= size_of(own_y - field_1b2.field_2)) {
            field_1b8.field_0 = field_1ac.field_0;
            field_1b8.field_2 = field_1ac.field_2;
            if (size_of(field_1ac.field_0 - field_1b2.field_0)
                >= size_of(field_1ac.field_2 - field_1b2.field_2))
                field_1be = 0;
            else
                field_1be = 4;
        } else {
            field_1b8.field_0 = field_1ac.field_0;
            field_1b8.field_2 = field_1b2.field_2;
            if (size_of(field_1ac.field_0 - field_1b2.field_0)
                >= size_of(field_1ac.field_2 - field_1b2.field_2))
                field_1be = 1;
            else
                field_1be = 6;
        }
    } else {
        if (size_of(own_y - field_1ac.field_2) <= size_of(own_y - field_1b2.field_2)) {
            field_1b8.field_0 = field_1b2.field_0;
            field_1b8.field_2 = field_1ac.field_2;
            if (size_of(field_1ac.field_0 - field_1b2.field_0)
                >= size_of(field_1ac.field_2 - field_1b2.field_2))
                field_1be = 2;
            else
                field_1be = 5;
        } else {
            field_1b8.field_0 = field_1b2.field_0;
            field_1b8.field_2 = field_1b2.field_2;
            if (size_of(field_1ac.field_0 - field_1b2.field_0)
                >= size_of(field_1ac.field_2 - field_1b2.field_2))
                field_1be = 3;
            else
                field_1be = 7;
        }
    }
    field_1b8.field_4 = z;
    if (FUN_00533bf0(field_1b8.field_0, field_1b8.field_2, z))
        return 1;
    switch (way) {
    case 1:
        if (FUN_00533200())
            return 1;
        break;
    case 2:
        if (FUN_00533480())
            return 1;
        break;
    case 3:
        if (FUN_00533880())
            return 1;
        break;
    case 4:
        if (FUN_00533b50())
            return 1;
        break;
    }
    return 0;
}

int Class_00735bc4::FUN_00533200()
{
    int done = 0;
    while (1) {
        if (done)
            break;
        switch (field_1be) {
        case 0:
            if (field_1b8.field_0 < field_1b2.field_0) {
                ++field_1b8.field_0;
            } else if (field_1b8.field_2 < field_1b2.field_2) {
                ++field_1b8.field_2;
                field_1be = 2;
            } else {
                done = 1;
                continue;
            }
            break;
        case 1:
            if (field_1b8.field_0 < field_1b2.field_0) {
                ++field_1b8.field_0;
            } else if (field_1b8.field_2 > field_1ac.field_2) {
                --field_1b8.field_2;
                field_1be = 3;
            } else {
                done = 1;
                continue;
            }
            break;
        case 2:
            if (field_1b8.field_0 > field_1ac.field_0) {
                --field_1b8.field_0;
            } else if (field_1b8.field_2 < field_1b2.field_2) {
                ++field_1b8.field_2;
                field_1be = 0;
            } else {
                done = 1;
                continue;
            }
            break;
        case 3:
            if (field_1b8.field_0 > field_1ac.field_0) {
                --field_1b8.field_0;
            } else if (field_1b8.field_2 > field_1ac.field_2) {
                --field_1b8.field_2;
                field_1be = 1;
            } else {
                done = 1;
                continue;
            }
            break;
        case 4:
            if (field_1b8.field_2 < field_1b2.field_2) {
                ++field_1b8.field_2;
            } else if (field_1b8.field_0 < field_1b2.field_0) {
                ++field_1b8.field_0;
                field_1be = 6;
            } else {
                done = 1;
                continue;
            }
            break;
        case 5:
            if (field_1b8.field_2 < field_1b2.field_2) {
                ++field_1b8.field_2;
            } else if (field_1b8.field_0 > field_1ac.field_0) {
                --field_1b8.field_0;
                field_1be = 7;
            } else {
                done = 1;
                continue;
            }
            break;
        case 6:
            if (field_1b8.field_2 > field_1ac.field_2) {
                --field_1b8.field_2;
            } else if (field_1b8.field_0 < field_1b2.field_0) {
                ++field_1b8.field_0;
                field_1be = 4;
            } else {
                done = 1;
                continue;
            }
            break;
        case 7:
            if (field_1b8.field_2 <= field_1ac.field_2) {
                if (field_1b8.field_0 <= field_1ac.field_0) {
                    done = 1;
                    continue;
                }
                --field_1b8.field_0;
                field_1be = 5;
            } else {
                --field_1b8.field_2;
            }
            break;
        default:
            done = 1;
            continue;
        }
        if (FUN_00533bf0(field_1b8.field_0, field_1b8.field_2, field_1b8.field_4))
            return 1;
    }
    return 0;
}

int Class_00735bc4::FUN_00533480()
{
    int done = 0;
    while (1) {
        if (done)
            break;
        switch (field_1be) {
        case 0:
            if (field_1b8.field_0 + 2 <= field_1b2.field_0) {
                field_1b8.field_0 += 2;
            } else if (field_1b8.field_2 < field_1b2.field_2) {
                ++field_1b8.field_2;
                field_1b8.field_0 = field_1b8.field_0 == field_1b2.field_0 ? (BYTE)(field_1b2.field_0 - 1) : field_1b2.field_0;
                field_1be = 2;
            } else {
                done = 1;
                continue;
            }
            break;
        case 1:
            if (field_1b8.field_0 + 2 <= field_1b2.field_0) {
                field_1b8.field_0 += 2;
            } else if (field_1b8.field_2 > field_1ac.field_2) {
                --field_1b8.field_2;
                field_1b8.field_0 = field_1b8.field_0 == field_1b2.field_0 ? (BYTE)(field_1b2.field_0 - 1) : field_1b2.field_0;
                field_1be = 3;
            } else {
                done = 1;
                continue;
            }
            break;
        case 2:
            if (field_1b8.field_0 - 2 >= field_1ac.field_0) {
                field_1b8.field_0 -= 2;
            } else if (field_1b8.field_2 < field_1b2.field_2) {
                ++field_1b8.field_2;
                field_1b8.field_0 = field_1b8.field_0 == field_1ac.field_0 ? (BYTE)(field_1ac.field_0 + 1) : field_1ac.field_0;
                field_1be = 0;
            } else {
                done = 1;
                continue;
            }
            break;
        case 3:
            if (field_1b8.field_0 - 2 >= field_1ac.field_0) {
                field_1b8.field_0 -= 2;
            } else if (field_1b8.field_2 > field_1ac.field_2) {
                --field_1b8.field_2;
                field_1b8.field_0 = field_1b8.field_0 == field_1ac.field_0 ? (BYTE)(field_1ac.field_0 + 1) : field_1ac.field_0;
                field_1be = 1;
            } else {
                done = 1;
                continue;
            }
            break;
        case 4:
            if (field_1b8.field_2 + 2 <= field_1b2.field_2) {
                field_1b8.field_2 += 2;
            } else if (field_1b8.field_0 < field_1b2.field_0) {
                ++field_1b8.field_0;
                field_1b8.field_2 = field_1b8.field_2 == field_1b2.field_2 ? (BYTE)(field_1b2.field_2 - 1) : field_1b2.field_2;
                field_1be = 6;
            } else {
                done = 1;
                continue;
            }
            break;
        case 5:
            if (field_1b8.field_2 + 2 <= field_1b2.field_2) {
                field_1b8.field_2 += 2;
            } else if (field_1b8.field_0 > field_1ac.field_0) {
                --field_1b8.field_0;
                field_1b8.field_2 = field_1b8.field_2 == field_1b2.field_2 ? (BYTE)(field_1b2.field_2 - 1) : field_1b2.field_2;
                field_1be = 7;
            } else {
                done = 1;
                continue;
            }
            break;
        case 6:
            if (field_1b8.field_2 - 2 >= field_1ac.field_2) {
                field_1b8.field_2 -= 2;
            } else if (field_1b8.field_0 < field_1b2.field_0) {
                ++field_1b8.field_0;
                field_1b8.field_2 = field_1b8.field_2 == field_1ac.field_2 ? (BYTE)(field_1ac.field_2 + 1) : field_1ac.field_2;
                field_1be = 4;
            } else {
                done = 1;
                continue;
            }
            break;
        case 7:
            if (field_1b8.field_2 - 2 < field_1ac.field_2) {
                if (field_1b8.field_0 <= field_1ac.field_0) {
                    done = 1;
                    continue;
                }
                --field_1b8.field_0;
                field_1b8.field_2 = field_1b8.field_2 == field_1ac.field_2 ? (BYTE)(field_1ac.field_2 + 1) : field_1ac.field_2;
                field_1be = 5;
            } else {
                field_1b8.field_2 -= 2;
            }
            break;
        default:
            done = 1;
            continue;
        }
        if (FUN_00533bf0(field_1b8.field_0, field_1b8.field_2, field_1b8.field_4))
            return 1;
    }
    return 0;
}

int Class_00735bc4::FUN_00533880()
{
    int done = 0;
    int passed = 0;
    while (1) {
        if (done)
            break;
        switch (field_1be) {
        case 0:
            if (field_1b8.field_0 < field_1b2.field_0) {
                ++field_1b8.field_0;
            } else if (field_1b8.field_2 < field_1b2.field_2) {
                ++field_1b8.field_2;
                field_1be = 2;
            } else {
                done = 1;
                continue;
            }
            break;
        case 1:
            if (field_1b8.field_0 < field_1b2.field_0) {
                ++field_1b8.field_0;
            } else if (field_1b8.field_2 > field_1ac.field_2) {
                --field_1b8.field_2;
                field_1be = 3;
            } else {
                done = 1;
                continue;
            }
            break;
        case 2:
            if (field_1b8.field_0 > field_1ac.field_0) {
                --field_1b8.field_0;
            } else if (field_1b8.field_2 < field_1b2.field_2) {
                ++field_1b8.field_2;
                field_1be = 0;
            } else {
                done = 1;
                continue;
            }
            break;
        case 3:
            if (field_1b8.field_0 > field_1ac.field_0) {
                --field_1b8.field_0;
            } else if (field_1b8.field_2 > field_1ac.field_2) {
                --field_1b8.field_2;
                field_1be = 1;
            } else {
                done = 1;
                continue;
            }
            break;
        case 4:
            if (field_1b8.field_2 < field_1b2.field_2) {
                ++field_1b8.field_2;
            } else if (field_1b8.field_0 < field_1b2.field_0) {
                ++field_1b8.field_0;
                field_1be = 6;
            } else {
                done = 1;
                continue;
            }
            break;
        case 5:
            if (field_1b8.field_2 < field_1b2.field_2) {
                ++field_1b8.field_2;
            } else if (field_1b8.field_0 > field_1ac.field_0) {
                --field_1b8.field_0;
                field_1be = 7;
            } else {
                done = 1;
                continue;
            }
            break;
        case 6:
            if (field_1b8.field_2 > field_1ac.field_2) {
                --field_1b8.field_2;
            } else if (field_1b8.field_0 < field_1b2.field_0) {
                ++field_1b8.field_0;
                field_1be = 4;
            } else {
                done = 1;
                continue;
            }
            break;
        case 7:
            if (field_1b8.field_2 <= field_1ac.field_2) {
                if (field_1b8.field_0 <= field_1ac.field_0) {
                    done = 1;
                    continue;
                }
                --field_1b8.field_0;
                field_1be = 5;
            } else {
                --field_1b8.field_2;
            }
            break;
        default:
            done = 1;
            continue;
        }
        if (FUN_00533bf0(field_1b8.field_0, field_1b8.field_2, field_1b8.field_4)
            && (next_random() % 3 == 0 || ++passed > 3))
            return 1;
    }
    return 0;
}

int Class_00735bc4::FUN_00533b50()
{
    while (1) {
        field_1c0.remove_at(0);
        if (field_1c0.size() == 0)
            break;
        if (FUN_00533bf0(field_1c0.field_4[0].field_0, field_1c0.field_4[0].field_2,
                         field_1c0.field_4[0].field_4))
            return 1;
    }
    array_remove_all(&field_1c0);
    return 0;
}

int Class_00735bc4::FUN_00533bf0(int x, int y, int z)
{
    if ((!(field_10[38] >> 3 & 7) && (WORD)DAT_0073a890 & 1 << ground(DAT_008dc8a0[y][x], z))
        || ((field_10[38] >> 3 & 7) == 2 && DAT_0073a894 & 1 << ground(DAT_008dc8a0[y][x], z))
        || (((field_10[38] >> 3 & 7) == 1 || flies())
            && ((WORD)DAT_0073a890 & 1 << ground(DAT_008dc8a0[y][x], z)
                || DAT_0073a894 & 1 << ground(DAT_008dc8a0[y][x], z)))) {
        if (!occupant(x, y, z))
            return 1;
        if (x == tile_x() && y == tile_y() && z == layer())
            return 1;
    }
    return 0;
}

// --- what the scripts ask -----------------------------------------------------

WORD Class_00735bc4::FUN_00533da0()
{
    return FUN_00410320() + field_198;
}

WORD Class_00735bc4::FUN_00533dc0()
{
    DWORD *values = field_10;
    return FUN_00410350() + values[0xd0 / 4];
}

void Class_00735bc4::FUN_00533de0(int id, int count)
{
    field_198 += count;
}

int Class_00735bc4::FUN_00533e00(Class_0072cd10 *points)
{
    if (points->field_8 > 0)
        points->field_8 = 0;
    if (field_19c != 4 || field_1c0.field_8 <= 0)
        return 0;
    array_set_size(points, field_1c0.field_8);
    Type_004127b0 *to = points->field_4;
    Type_004127b0 *from = field_1c0.field_4;
    for (int count = field_1c0.field_8; count; count--, to++, from++)
        to->copy(*from);
    return 1;
}

int Class_00735bc4::FUN_00534050(Type_004127b0 *point)
{
    if (field_19c == 4 && field_1c0.field_8 > 0) {
        point->copy(field_1c0.field_4[0]);
        return 1;
    }
    return 0;
}

int Class_00735bc4::FUN_005340a0(Type_004127b0 *point, int *direction)
{
    if (field_19c == 1 || field_19c == 2 || field_19c == 3) {
        point->copy(field_1b8);
        *direction = field_1be;
        return 1;
    }
    return 0;
}

// An effect at a point of its mesh, as it faces
static __forceinline void show_at(Class_00735bc4 *unit, int slot, Type_004127b0 &position,
                                  Type_004127b0 &point, BYTE *facing)
{
    if (unit->field_14->FUN_005f0030(slot, unit->field_2a, &point)) {
        position.field_0 = unit->field_24.field_0 + point.field_0;
        position.field_2 = unit->field_24.field_2 + point.field_2;
        position.field_4 = unit->field_24.field_4 + point.field_4;
        facing[0] = unit->field_2a + 0x80;
        Class_007367d0 *effect = (Class_007367d0 *)FUN_00460670(sizeof(Class_007367d0));
        effect = effect ? effect->FUN_00544f50() : 0;
        effect->FUN_004768f0(unit->field_10[0xe8 / 4]);
        effect->FUN_0054b6f0(unit->FUN_00477df0());
        effect->FUN_00477700(&position, facing, 1);
        if (effect)
            effect->give_up();
    }
}

void Class_00735bc4::FUN_00534100()
{
    if (field_10[0xe8 / 4] == -1)
        return;
    Type_004127b0 position(0, 0, 0);
    Type_004127b0 point(0, 0, 0);
    BYTE facing[3];
    facing[0] = facing[1] = facing[2] = 0;
    show_at(this, 36, position, point, facing);
    show_at(this, 37, position, point, facing);
}

void Class_00735bc4::FUN_005342f0()
{
    FUN_00535e10(13);
}

int Class_00735bc4::FUN_00534320()
{
    if (field_f8 == 8 || field_f8 == 10 || field_f8 == 11 || field_f8 == 12)
        return 1;
    return 0;
}

int Class_00735bc4::FUN_00534370()
{
    return field_198 > 0;
}

int Class_00735bc4::FUN_005343a0()
{
    return field_198;
}

int Class_00735bc4::FUN_005343e0(int x, int y, int z)
{
    if (!FUN_00414dc0(x, y, z))
        return 0;
    return FUN_00533bf0(x, y, z);
}

int Class_00735bc4::FUN_00534460(int x, int y, int z, int to_x, int to_y, int to_z)
{
    if (!FUN_00414dc0(x, y, z) || !FUN_00414dc0(to_x, to_y, to_z))
        return 0;
    if (!field_19c && FUN_00532f50(x, y, z, to_x, to_y, to_z, 1)) {
        field_19c = 1;
        return 1;
    }
    return 0;
}

int Class_00735bc4::FUN_00534520(int x, int y, int z, int to_x, int to_y, int to_z)
{
    if (!FUN_00414dc0(x, y, z) || !FUN_00414dc0(to_x, to_y, to_z))
        return 0;
    if (!field_19c && FUN_00532f50(x, y, z, to_x, to_y, to_z, 2)) {
        field_19c = 2;
        return 1;
    }
    return 0;
}

int Class_00735bc4::FUN_005345e0(int x, int y, int z, int to_x, int to_y, int to_z)
{
    if (!FUN_00414dc0(x, y, z) || !FUN_00414dc0(to_x, to_y, to_z))
        return 0;
    if (!field_19c && FUN_00532f50(x, y, z, to_x, to_y, to_z, 3)) {
        field_19c = 3;
        return 1;
    }
    return 0;
}

// The line's points are given 0 as their layer, then its own
static __forceinline void line(Class_0072cd10 *points, int x, int y, int z, int to_x, int to_y)
{
#ifdef PORT
    Type_004127b0 from(x, y, 0), to(to_x, to_y, 0);
    FUN_00411ea0(by_value(from), by_value(to), 1, points);
#else
    FUN_00411ea0(Type_004127b0(x, y, 0), Type_004127b0(to_x, to_y, 0), 1, points);
#endif
    for (int i = 0; i < points->field_8; i++)
        points->field_4[i].field_4 = z;
}

extern "C" BYTE DAT_00781484;           // bit 0: the list below is made
extern "C" Class_0072cd10 DAT_00781470;

// It's let go of as the program ends
extern "C" void FUN_00534ab0()
{
    set_vftable(&DAT_00781470, &Class_0072cd20::vftable);
    if (DAT_00781470.field_4) {
        FUN_0071e2bc(DAT_00781470.field_4);
        DAT_00781470.field_4 = 0;
    }
    set_vftable(&DAT_00781470, &Class_0072b394::vftable);
}

int Class_00735bc4::FUN_005346a0(int x, int y, int z, int to_x, int to_y, int to_z)
{
    if (!FUN_00414dc0(x, y, z) || !FUN_00414dc0(to_x, to_y, to_z))
        return 0;
    if (field_19c != 0 && field_19c != 4)
        return 0;
    if (field_19c == 0) {
        line(&field_1c0, x, y, z, to_x, to_y);
        if (field_1c0.field_8 == 0)
            return 0;
        if (FUN_00533bf0(field_1c0.field_4[0].field_0, field_1c0.field_4[0].field_2,
                         field_1c0.field_4[0].field_4)
            || FUN_00533b50())
            field_19c = 4;
        return 1;
    }
    if (!(DAT_00781484 & 1)) {
        DAT_00781484 |= 1;
        DAT_00781470.field_4 = 0;
        DAT_00781470.field_8 = DAT_00781470.field_c = DAT_00781470.field_10 = 0;
        set_vftable(&DAT_00781470, &Class_0072cd10::vftable);
        atexit(FUN_00534ab0);
    }
    line(&DAT_00781470, x, y, z, to_x, to_y);
    int count = field_1c0.field_8;
    array_set_size(&field_1c0, count + DAT_00781470.field_8);
    Type_004127b0 *to = &field_1c0.field_4[count];
    Type_004127b0 *from = DAT_00781470.field_4;
    for (int n = DAT_00781470.field_8; n; n--, to++, from++)
        to->FUN_00413220(from);
    if (DAT_00781470.field_8 > 0)
        DAT_00781470.field_8 = 0;
    return 1;
}

int Class_00735bc4::FUN_00534b20(int x, int y, int z)
{
    if (!FUN_00414dc0(x, y, z))
        return 0;
    if (field_19c == 0) {
        int index = field_1c0.field_8;
        field_1c0.FUN_00416040(index + 1, -1, 1);
        field_1c0.field_4[index].copy(Type_004127b0(x, y, z));
        if (FUN_00533bf0(field_1c0.field_4[0].field_0, field_1c0.field_4[0].field_2,
                         field_1c0.field_4[0].field_4)
            || FUN_00533b50()) {
            field_19c = 4;
            return 1;
        }
    } else if (field_19c == 4) {
        int index = field_1c0.field_8;
        array_set_size(&field_1c0, index + 1);
        field_1c0.field_4[index].copy(Type_004127b0(x, y, z));
        return 1;
    }
    return 0;
}

void Class_00735bc4::FUN_00534e50()
{
    array_remove_all(&field_1c0);
    field_19c = 0;
}

int Class_00735bc4::FUN_00534eb0()
{
    return field_19c != 0;
}

int Class_00735bc4::FUN_00534ee0()
{
    switch (field_19c) {
    case 1:
    case 2:
    case 3:
        return field_1b8.field_0;
    case 4:
        if (field_1c0.field_8 > 0)
            return field_1c0.field_4[0].field_0;
    }
    return tile_x();
}

int Class_00735bc4::FUN_00534f40()
{
    switch (field_19c) {
    case 1:
    case 2:
    case 3:
        return field_1b8.field_2;
    case 4:
        if (field_1c0.field_8 > 0)
            return field_1c0.field_4[0].field_2;
    }
    return tile_y();
}

int Class_00735bc4::FUN_00534fb0()
{
    switch (field_19c) {
    case 1:
    case 2:
    case 3:
        return field_1b8.field_4;
    case 4:
        if (field_1c0.field_8 > 0)
            return field_1c0.field_4[0].field_4;
    }
    return layer();
}

int Class_00735bc4::FUN_00535020()
{
    if (field_19c == 0)
        return 0;
    switch (field_19c) {
    case 1:
        if (FUN_00533200())
            return 1;
        break;
    case 2:
        if (FUN_00533480())
            return 1;
        break;
    case 3:
        if (FUN_00533880())
            return 1;
        break;
    case 4:
        if (FUN_00533b50())
            return 1;
        break;
    }
    field_19c = 0;
    return 0;
}

int Class_00735bc4::FUN_005350b0()
{
    if (field_19c == 1 || field_19c == 2 || field_19c == 3)
        return 1;
    return 0;
}

int Class_00735bc4::FUN_005350f0()
{
    return field_19c == 1;
}

int Class_00735bc4::FUN_00535120()
{
    return field_19c == 2;
}

int Class_00735bc4::FUN_00535150()
{
    return field_19c == 3;
}

int Class_00735bc4::FUN_00535180()
{
    return field_19c == 4;
}

// --- the array of positions' SetSize ------------------------------------------

void Class_0072cd10::FUN_00416040(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

// --- its part ----------------------------------------------------------------

int Class_00731624::FUN_00498110(Class_00733b90 *part)
{
    field_68 = part;
    return 1;
}

Class_00733b90 *Class_00731624::FUN_00498130()
{
    return field_68;
}
