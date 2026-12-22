// The vehicles that build (Class_0072d2e4, src/builder.h): made and let go
// of, the step of their work, what it starts with and where it's done from
#include <windows.h>
#include <string.h>
#include "builder.h"
#include "angles.h"
#include "arrays.h"
#include "building.h"
#include "player.h"
#include "script.h"

#pragma inline_depth(255)

// What changes a corner's array's base, by the vtable its destructor stores
class Class_0072d8c0 { public: static const Vftable vftable; };

// By tile: its ground and what stands on it (src/vehicle.cpp); the kinds of
// terrain, the water and the ground's height
extern "C" BYTE DAT_008780a0[256][256];
extern "C" WORD DAT_008180a0[256][256];

extern "C" int __stdcall FUN_0043fc90(int work, int x, int y, int layer,
                                      const Type_004127b0 *position, const RECT *edges, int own,
                                      int any);
extern "C" int __stdcall FUN_006ae180(int left, int top, int right, int bottom,
                                      const RECT *edges, int *height, float *volume);
extern "C" void __stdcall FUN_0054a2d0(unsigned bits, unsigned __int64 *rows);
extern "C" void __stdcall FUN_0054a320(unsigned __int64 bits, int x, int y, RECT *edges);

// The works by the points they take (src/builder.cpp's)
#define ON_SURFACE (field_198 == 2 || field_198 == 3 || field_198 == 4 || field_198 == 9)
#define ON_TILES (field_198 == 5 || field_198 == 6)
#define IN_TUNNELS (field_198 == 7 || field_198 == 8)
// Whether it's a work that digs, or changes a tile at a time
#define DIGS                                                                                  \
    (field_198 != 1 && field_198 != 2 && (!ON_TILES || field_204 || field_208))

static __forceinline int kind(DWORD cell)
{
    return cell & 15;
}

// --- made, let go of ----------------------------------------------------------

template <class A>
static __forceinline void make_empty_array(A *array, const Vftable *table)
{
    array->field_4 = 0;
    array->field_10 = 0;
    array->field_c = 0;
    array->field_8 = 0;
    set_vftable(array, table);
}

static __forceinline void set_zero(Type_004127b0 &position)
{
    position.field_0 = 0;
    position.field_2 = 0;
    position.field_4 = 0;
}

Class_0072d2e4 *Class_0072d2e4::FUN_0043a0d0()
{
    FUN_004a59b0();
    field_19c = 0;
    field_1a0 = 0;
    make_empty_array(&field_1bc, &Class_0072cd10::vftable);
    set_zero(field_1d0);
    set_zero(field_1d6);
    make_empty_array(&field_1dc, &Class_0072d8b0::vftable);
    field_1f0 = 0;
    field_1f4 = 0;
    field_214.left = 0;
    field_214.top = 0;
    field_214.right = 0;
    field_214.bottom = 0;
    field_230[0] = 0;
    field_230[1] = 0;
    field_198 = 0;
    set_vftable(this, &vftable);
    field_1b4 = -1;
    return this;
}

Class_0072d2e4 *Class_0072d2e4::FUN_0043a1b0(unsigned flags)
{
    set_vftable(this, &vftable);
    Class_007367d0 **effect = &field_230[2];
    for (int count = 2; count; count--)
        if (*--effect)
            (*effect)->give_up();
    if (field_1f4)
        field_1f4->give_up();
    if (field_1f0)
        field_1f0->give_up();
    destruct_array(&field_1dc, &Class_0072d8c0::vftable, field_1dc.field_4);
    destruct_array(&field_1bc, &Class_0072cd20::vftable, field_1bc.field_4);
    if (field_1a0)
        field_1a0->give_up();
    if (field_19c)
        field_19c->give_up();
    FUN_004a5b60();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0072d8b0 *Class_0072d8b0::FUN_0044c720(unsigned flags)
{
    return delete_array(this, &Class_0072d8c0::vftable, field_4, flags);
}

// --- a tick of its work ---------------------------------------------------------

// A frame on, while its animation has any left
#define STEP                                                                                  \
    {                                                                                         \
        --field_1ac;                                                                          \
        int frame = field_34[2] + field_1b0;                                                  \
        if (frame < field_14->frames(2))                                                      \
            field_34[2] = (BYTE)frame;                                                        \
        return 1;                                                                             \
    }

// The end of its work begun, and the work over
#define END                                                                                   \
    {                                                                                         \
        if (field_1c & 0x20)                                                                  \
            FUN_00477880(0x20);                                                               \
        if (DIGS)                                                                             \
            FUN_004778a0(1);                                                                  \
        FUN_0043c240();                                                                       \
        FUN_00535bb0(0x45);                                                                   \
        return 1;                                                                             \
    }

#define DONE                                                                                  \
    {                                                                                         \
        FUN_00536610(1);                                                                      \
        FUN_00535bb0(0);                                                                      \
        return 1;                                                                             \
    }

// It begins to do it, by what its beginning said
#define BEGIN                                                                                 \
    switch (FUN_0043cbb0()) {                                                                 \
    case 2:                                                                                   \
        if (DIGS)                                                                             \
            FUN_00477830(0x20);                                                               \
        FUN_0043c0d0();                                                                       \
        FUN_00535bb0(0x44);                                                                   \
        return 1;                                                                             \
    case 0:                                                                                   \
        END                                                                                   \
    default:                                                                                  \
        field_1ac = 0;                                                                        \
        FUN_00535bb0(0x43);                                                                   \
        return 1;                                                                             \
    }

int Class_0072d2e4::FUN_0043afb0()
{
    if (FUN_004a7ef0())
        return 1;
    switch (field_f8) {
    case 0x3f: {
        if (!FUN_0043c4c0())
            DONE
        BYTE facing = 0;
        Type_004127b0 *at = 0;
        if (field_198 == 1) {
            if (field_1a0)
                facing = ((Class_007372b8 *)field_1a0)
                             ->FUN_0054b2e0(field_1a4, field_1a5, field_1a6, field_1a7, tile_x(),
                                            tile_y(), layer());
        } else if (ON_SURFACE) {
            if (field_1bc.field_8 > 0)
                at = field_1bc.field_4;
        } else if (ON_TILES) {
            if (field_204 || field_208) {
                FUN_004a9070(field_1ab);
                FUN_00535bb0(0x40);
                return 1;
            }
            if (field_1bc.field_8 > 0 && field_224 < field_1bc.field_8)
                at = &field_1bc.field_4[field_224];
        } else {
            if (field_1bc.field_8 > 0 && field_224 < field_1bc.field_8)
                at = &field_1bc.field_4[field_224];
        }
        if (at)
            facing = angle_of(at->field_0 - tile_x(), at->field_2 - tile_y());
        BYTE off;
        switch (field_198) {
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
        FUN_00535bb0(0x40);
        return 1;
    }
    case 0x40:
    case 0x41:
        if (FUN_004a90d0())
            return 1;
        if (field_f8 != 0x40)
            DONE
        if (DIGS)
            FUN_004778a0(1);
        FUN_0043bf80();
        FUN_00535bb0(0x42);
        return 1;
    case 0x42:
        if (field_1ac > 0)
            STEP
        BEGIN
    case 0x43:
        if (field_1ac > 0) {
            --field_1ac;
            return 1;
        }
        if (FUN_00477690()->field_48 <= 0) {
            FUN_00410800();
            field_1ac = 0x14;
            FUN_00535bb0(0x43);
            return 1;
        }
        BEGIN
    case 0x44: {
        int more = FUN_0043e0b0();
        if (field_1ac > 0)
            STEP
        if (more) {
            FUN_0043c0d0();
            FUN_00535bb0(0x44);
            return 1;
        }
        END
    }
    case 0x45:
    case 0x46:
        if (field_1ac > 0)
            STEP
        if (field_1c & 0x20)
            FUN_00477880(0x20);
        if (field_f8 == 0x45)
            DONE
        FUN_00535bb0(0x3f);
        return 1;
    case 0x47:
        if (field_1c & 0x20)
            FUN_00477880(0x20);
        DONE
    }
    return 0;
}

// --- its work begun -----------------------------------------------------------

static __forceinline int ground(int layer, int x, int y)
{
    return layer == 0 ? DAT_0099c8b8[y][x] : 0x800;
}

static __forceinline int standing(int layer, int x, int y)
{
    return DAT_008dc8a0[y][x] >> (layer * 3 + 12) & 7;
}

// The kind of ground of a cell, rock in the tunnels where they aren't dug
static __forceinline int ground_kind(DWORD cell, int layer)
{
    return layer == 0 ? cell & 15 : cell >> (layer + 18) & 1 ? 0 : 15;
}

// Whether it can begin: its building can be put there, its point worked at;
// for the work 4, the corners of the tile to make level, and by how much
int Class_0072d2e4::FUN_0043c4c0()
{
    switch (field_198) {
    case 1:
        if (field_19c) {
            Type_004127b0 place(field_1a4, field_1a5, field_1a6);
            if (((Class_0072c744 *)field_19c)->FUN_00428600(&place, field_1a7 >> 6, 0))
                return 1;
        }
        if (field_19c)
            FUN_00477690()->FUN_004cc8e0(field_1a4, field_1a5, field_1a6, field_1a7,
                                         field_19c->field_c, 0);
        clear(field_19c, 0);
        clear(field_1a0, 0);
        return 0;
    case 2:
        if (field_1bc.field_8 > 0) {
            Class_0073a940 *level = FUN_00477690()->FUN_004c82b0();
            if (FUN_0043fc90((short)field_198, field_1bc.field_4->field_0,
                             field_1bc.field_4->field_2, layer(), &field_24,
                             (const RECT *)&level->field_8, 1, 1))
                return 1;
        }
        return 0;
    case 3:
    case 7:
    case 8:
    case 9:
        return 1;
    case 4: {
        if (field_1bc.field_8 <= 0 || !values()->field_dc)
            return 0;
        int sum = 0;
        int count = 0;
        field_1f8 = 0;
        int level = layer();
        const RECT edges = *(const RECT *)&FUN_00477690()->FUN_004c82b0()->field_8;
        int x = field_1bc.field_4->field_0;
        int y = field_1bc.field_4->field_2;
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
                    && !(DAT_0073a894 & 1 << ground_kind(DAT_008dc8a0[row][column], level))) {
                    int water = DAT_008180a0[row][column] & 0x1fff;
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
        if (field_1bc.field_8 <= 0 || field_224 >= field_1bc.field_8)
            return 0;
        int x = field_1bc.field_4[field_224].field_0;
        int y = field_1bc.field_4[field_224].field_2;
        if (!(DAT_008dc8a0[y][x] & 0x7000) && kind(DAT_008dc8a0[y][x]) != 5)
            return 1;
        return x == tile_x() && y == tile_y();
    }
    }
    return 0;
}

// --- its points -----------------------------------------------------------------

// Where to stand for a point of the works 5 and 6: at one of the four before
// it that's beside it and done, if it's free
int Class_0072d2e4::FUN_0043fda0(int index, Type_004127b0 *out)
{
    if (index >= field_1bc.field_8)
        return 0;
    if (index == 0)
        return FUN_00445480(field_1bc.field_4->field_0, field_1bc.field_4->field_2, 0, out) != 0;
    Type_004127b0 *point = &field_1bc.field_4[index];
    int x = point->field_0;
    int y = point->field_2;
    for (int i = index - 1; i >= 0 && i - index + 4 > 0; i--) {
        const Type_004127b0 *before = &field_1bc.field_4[i];
        if (abs(x - before->field_0) == 0 && abs(y - before->field_2) == 1
            || abs(x - before->field_0) == 1 && abs(y - before->field_2) == 0) {
            DWORD cell = DAT_008dc8a0[before->field_2][before->field_0];
            if (kind(cell) == 5
                && (!(cell & 0x7000)
                    || before->field_0 == tile_x() && before->field_2 == tile_y())) {
                out->field_0 = field_1bc.field_4[i].field_0;
                out->field_2 = field_1bc.field_4[i].field_2;
                return 1;
            }
        }
    }
    if (index == 1 && field_198 == 5)
        return FUN_00445480(field_1bc.field_4[1].field_0, field_1bc.field_4[1].field_2, 0, out) != 0;
    return 0;
}

int Class_0072d2e4::FUN_0043ff80()
{
    while (field_224 < field_1bc.field_8) {
        const Type_004127b0 *point = &field_1bc.field_4[field_224];
        DWORD cell = DAT_008dc8a0[point->field_2][point->field_0];
        if (kind(cell) != 5
            && (!(cell & 0x7000) || point->field_0 == tile_x() && point->field_2 == tile_y()))
            return 1;
        field_224++;
    }
    array_remove_all(&field_1bc);
    return 0;
}

int Class_0072d2e4::FUN_00449f50()
{
    if (field_198 == 1 && field_1a0)
        return field_1a0->field_4 >> 2 & 1;
    return 1;
}

// The points left, copied
int Class_0072d2e4::FUN_00449f80(Class_0072cd10 *list)
{
    if (list->field_8 > 0)
        list->field_8 = 0;
    int at = current();
    if (at == -1)
        return 0;
    if (at >= field_1bc.field_8)
        return 0;
    if (at == 0) {
        list->FUN_00416040(field_1bc.field_8, -1, 1);
        Type_004127b0 *to = list->field_4;
        const Type_004127b0 *from = field_1bc.field_4;
        for (int count = field_1bc.field_8; count; count--)
            *to++ = *from++;
    } else {
        for (int i = at; i < field_1bc.field_8; i++) {
            const Type_004127b0 *point = &field_1bc.field_4[i];
            int index = list->field_8;
            list->set_size(index + 1);
            list->field_4[index] = *point;
        }
    }
    return 1;
}

// The tile it's to go to for its work, kept at +0x1a8: its x
int Class_0072d2e4::FUN_0044aa20()
{
    Type_004127b0 found(0, 0, 0);
    if (field_198 == 1 && field_1a0) {
        RECT edges;
        edges.left = 0;
        edges.top = 0;
        edges.right = 0;
        edges.bottom = 0;
        DWORD footprint = ((Class_007372b8 *)field_1a0)->FUN_00546c20(field_1a7);
        unsigned __int64 rows;
        FUN_0054a2d0(footprint & 0xffff, &rows);
        FUN_0054a320(rows, field_1a4 - (footprint >> 30) - 1,
                     field_1a5 - (footprint >> 28 & 3) - 1, &edges);
        int height = field_1a6 == 0 ? DAT_0099c8b8[field_1a5][field_1a4] : 0x800;
        float volume;
        FUN_006ae180(edges.left, edges.top, edges.right, edges.bottom,
                     (const RECT *)&FUN_00477690()->FUN_004c82b0()->field_8, &height, &volume);
        int a;
        int b;
        int c;
        int d;
        if (((Class_0072c744 *)field_1a0)->field_fc != 0x1a)
            ((Class_0072c744 *)field_1a0)
                ->FUN_00429e00(field_1a4, field_1a5, field_1a7, &a, &b, &c, &d);
        else if (field_19c)
            ((Class_0072c744 *)field_19c)
                ->FUN_00429e00(field_1a4, field_1a5, field_1a7, &a, &b, &c, &d);
        else
            a = b = c = d = -1;
        if (((Class_007372b8 *)field_1a0)
                ->FUN_0054ad70(field_1a4, field_1a5, field_1a6, field_1a7, &field_24,
                               field_10[0x98 / 4] >> 3 & 7, height, a, b, c, d, &found)) {
            field_1a8 = found.field_0;
            field_1a9 = found.field_2;
            field_1aa = found.field_4;
        } else {
            field_1a8 = field_1a4;
            field_1a9 = field_1a5;
            field_1aa = field_1a6;
        }
        return field_1a8;
    }
    if (ON_SURFACE) {
        if (field_1bc.field_8 > 0) {
            if (FUN_00444750(field_198, &found, 1)) {
                field_1a8 = found.field_0;
                field_1a9 = found.field_2;
                field_1aa = found.field_4;
            } else {
                field_1a8 = field_1bc.field_4->field_0;
                field_1a9 = field_1bc.field_4->field_2;
                field_1aa = 0;
            }
            return field_1a8;
        }
    } else if (ON_TILES) {
        if (field_204 || field_208)
            return field_1a8;
        if (field_1bc.field_8 > 0 && field_224 < field_1bc.field_8) {
            if (FUN_0043fda0(field_224, &found)) {
                field_1a8 = found.field_0;
                field_1a9 = found.field_2;
            } else {
                field_1a8 = field_1bc.field_4[field_224].field_0;
                field_1a9 = field_1bc.field_4[field_224].field_2;
            }
            field_1aa = 0;
            return field_1a8;
        }
    } else if (IN_TUNNELS) {
        if (field_1bc.field_8 > 0 && field_224 < field_1bc.field_8) {
            int index = field_224;
            if (FUN_004443b0(index, &found)) {
                field_1a8 = found.field_0;
                field_1a9 = found.field_2;
                field_1aa = found.field_4;
            } else {
                field_1a8 = field_1bc.field_4[index].field_0;
                field_1a9 = field_1bc.field_4[index].field_2;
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
Type_004127b0 *Type_004127b0::FUN_0044b790(WORD x, WORD y, WORD z)
{
    field_0 = x;
    field_2 = y;
    field_4 = z;
    return this;
}
