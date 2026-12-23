// The vehicles' steps (Class_00732688, src/vehicle.h): a vehicle made and put
// on a tile, a tick of the step it's in, and the heights the flying ones
// take, a bit each of 15.
#include <windows.h>
#include "vehicle.h"
#include "building.h"
#include "mission.h"
#include "objects.h"
#include "params.h"
#include "player.h"
#include "unitbase.h"

// What's found at a tile, held: 0x5499b0's in a layer (src/mapfind.h),
// 0x549c30's at a level counted from the route's low four bits
extern "C" void __stdcall FUN_005499b0(int x, int y, int layer, Class_0073d150 **out);
extern "C" void __stdcall FUN_00549c30(int x, int y, int height, Class_0073d150 **out);

// The way through a turn: 47 points of a tile's 1/256ths from its middle,
// and the angle at each
struct Type_00745e04 {
    signed char field_0;
    signed char field_1;
    signed char field_2;
};
extern "C" const Type_00745e04 DAT_00745e04[][47];

// By tile and layer, how high what's there reaches; by tile, the ground's
// own height
extern "C" WORD DAT_0095c8b8[2][256][256];
extern "C" WORD DAT_0099c8b8[256][256];

// By tile: bit 2, whether there's a mark already
extern "C" BYTE DAT_008080a0[256][256];
extern "C" int DAT_00757138;            // the marks' random generator

// The building on a tile of its kind of ground (5): the slot given takes it,
// held
extern "C" void __stdcall FUN_00549510(int x, int y, int layer, Class_00730aec **found);

Class_00732688 *Class_00732688::FUN_004a59b0()
{
    FUN_00535190();
    field_140.field_4 = 0;
    field_140.field_10 = 0;
    field_140.field_c = 0;
    field_140.field_8 = 0;
    set_vftable(&field_140, &Class_00732c54::vftable);
    memset(field_17c, 0, sizeof field_17c);
    memset(field_184, 0, sizeof field_184);
    field_194 = 0;
    set_vftable(this, &vftable);
    return this;
}

// An array of slots let go of, from the last
static __forceinline void let_go_backwards(Class_0073d150 **slots, int count)
{
    slots += count;
    do {
        --slots;
        let_go(*slots);
    } while (--count);
}

// The destructor's parts, in the order the compiler gives them
static __forceinline void destroy(Class_00732688 *unit)
{
    let_go(unit->field_194);
    let_go_backwards(unit->field_184, 2);
    let_go_backwards(unit->field_17c, 2);
    set_vftable(&unit->field_140, &Class_00732c54::vftable);
    if (unit->field_140.field_4) {
        Type_0063b4f0 *region = unit->field_140.field_4;
        for (int n = unit->field_140.field_8; n; n--, region++)
            region->~Type_0063b4f0();
        FUN_0071e2bc(unit->field_140.field_4);
        unit->field_140.field_4 = 0;
    }
    set_vftable(&unit->field_140, &Class_0072b394::vftable);
    unit->FUN_00535220();
}

Class_00732688 *Class_00732688::FUN_004a5a10(unsigned flags)
{
    set_vftable(this, &vftable);
    destroy(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void Class_00732688::FUN_004a5b60()
{
    set_vftable(this, &vftable);
    destroy(this);
}

int Class_00732688::FUN_004a5ce0(int x, int y, int z, BYTE facing, int flags)
{
    DWORD cell = DAT_008dc8a0[y][x];
    int kind = ground(cell, z);
    if (cell >> (z * 3 + 12) & 7)
        return 0;
    if (DAT_00745d08[kind] == 0xff || !field_10[0x7c / 4 + DAT_00745d08[kind]] && !(field_10[0x98 / 4] & 0x1000))
        return 0;
    field_175 = 0;
    FUN_005466c0(x, y, z, facing, flags);
    FUN_00547e30(&field_24, &field_2a, 1, 0);
    if (flags & 1) {
        FUN_00547380((field_4 & 0x1800000 ? 1 : 0) + 2, x, y, z, 1);
        FUN_00547ad0((flies() ? 0x10 : 0) + 0x10, x, y, z, 1);
    }
    field_168 = -1;
    field_162 = field_24.field_0;
    field_169 = field_2a;
    field_164 = field_24.field_2;
    field_166 = field_24.field_4 & 0x1fff;
    field_11c = x;
    field_154 = x;
    field_160 = 0;
    field_15e = 0;
    field_179 = 0;
    field_178 = 0;
    field_16a = 0;
    field_16b = 0;
    field_177 = 0;
    field_176 = 0;
    field_174 = 0;
    field_173 = 0;
    field_172 = 0;
    field_170 = 0;
    field_16e = 0;
    field_16c = 0;
    field_11d = y;
    field_155 = y;
    field_11e = field_2a | 0xff0f;
    if (!flies())
        field_11e = (z ? 3 : 0) | field_11e & 0xfffc;
    if (flies())
        field_4 |= 0x40000;
    field_138 = 0;
    field_128 = 0;
    field_130 = 0;
    field_140.FUN_0063b4f0(0, -1, 1);
    field_156 = 0;
    field_158 = 0;
    field_15a = 0;
    field_15c = 0;
    field_4 &= ~0x3000;
    FUN_00477690()->FUN_004cb670(this, 0, 0);
    return 1;
}

// The step's curve: which one in the low four bits of +0x168, turned or
// mirrored by the next three, and driven backwards with the last
__forceinline void Class_00732688::follow_curve()
{
    int point = field_16a - (signed char)field_173 * field_160 / field_15e - 1;
    if (point < 0)
        point = 0;
    else if (point > 46)
        point = 46;
    int x, y, angle;
    int curve = (BYTE)field_168 & 15;
    switch ((BYTE)field_168 >> 4 & 7) {
    case 0:
        x = DAT_00745e04[curve][point].field_0;
        y = DAT_00745e04[curve][point].field_1;
        angle = DAT_00745e04[curve][point].field_2;
        break;
    case 1:
        x = -DAT_00745e04[curve][point].field_1;
        y = DAT_00745e04[curve][point].field_0;
        angle = DAT_00745e04[curve][point].field_2 + 0x40;
        break;
    case 2:
        x = -DAT_00745e04[curve][point].field_0;
        y = -DAT_00745e04[curve][point].field_1;
        angle = DAT_00745e04[curve][point].field_2 + 0x80;
        break;
    case 3:
        x = DAT_00745e04[curve][point].field_1;
        y = -DAT_00745e04[curve][point].field_0;
        angle = DAT_00745e04[curve][point].field_2 + 0xc0;
        break;
    case 4:
        x = -DAT_00745e04[curve][point].field_0;
        y = DAT_00745e04[curve][point].field_1;
        angle = -DAT_00745e04[curve][point].field_2;
        break;
    case 5:
        x = -DAT_00745e04[curve][point].field_1;
        y = -DAT_00745e04[curve][point].field_0;
        angle = 0x40 - DAT_00745e04[curve][point].field_2;
        break;
    case 6:
        x = DAT_00745e04[curve][point].field_0;
        y = -DAT_00745e04[curve][point].field_1;
        angle = 0x80 - DAT_00745e04[curve][point].field_2;
        break;
    case 7:
        x = DAT_00745e04[curve][point].field_1;
        y = DAT_00745e04[curve][point].field_0;
        angle = 0xc0 - DAT_00745e04[curve][point].field_2;
        break;
    default:
        __assume(0);
    }
    field_24.field_0 = (field_24.field_0 & 0xff80 | 0x80) + x;
    field_24.field_2 = (field_24.field_2 & 0xff80 | 0x80) + y;
    BYTE facing = angle;
    if (field_168 & 0x80)
        facing += 0x80;
    field_2a = facing;
}

// Its roll, by how it turned
__forceinline void Class_00732688::roll_on(int before)
{
    if (!field_16c && !field_16e) {
        if (field_175 > 0)
            field_175--;
        else if (field_175 < 0)
            field_175++;
    } else {
        int roll = (signed char)(field_2a - before) * 4 - field_175;
        if (roll < 0)
            field_175--;
        else if (roll > 0)
            field_175++;
    }
}

__forceinline void Class_00732688::drop_waiting()
{
    // More than 200 ticks into a step of more than 0xf00: one tick is left, and
    // with bit 0x4000 the vehicle found where +0x15a says has its own +0x15a's
    // high bits set
    if (field_15e > 0xf00 && field_160 < field_15e - 200) {
        field_160 = 1;
        if (field_4 & 0x4000) {
            Class_0073d150 *found = 0;
            int x = tile_x();
            int y = tile_y();
            int way = field_15a & 15;
            if (way < 8) {
                step(x, y, way);
                FUN_005499b0(x, y, layer(), &found);
            } else if (way == 8) {
                FUN_005499b0(x, y, layer(), &found);
            } else if (way < 12) {
                FUN_00549c30(x, y, ((int)field_138 & 15) + 1 + (field_138 ? way - 9 : 0), &found);
            }
            if ((field_15a & 15) != 15 && found)
                ((Class_00732688 *)found)->field_15a |= 0xf0;
            field_4 &= ~0x4000;
            let_go(found);
        }
    }
}

int Class_00732688::FUN_004a9330()
{
    int before = (signed char)field_2a;
    if (field_160 && !--field_160) {
        field_24.field_0 = field_162;
        field_24.field_2 = field_164;
        field_2a = field_169;
        field_34[1] = field_16b;
        return 0;
    }
    if (!field_160)
        return 0;
    if ((BYTE)field_168 >= 0xfe) {
        field_24.field_0 = field_162 - (short)field_16c * field_160 / field_15e;
        field_24.field_2 = field_164 - (short)field_16e * field_160 / field_15e;
        field_2a = field_169 - (signed char)field_172 * field_160 / field_15e;
    } else {
        follow_curve();
    }
    FUN_00477700(&field_24, &field_2a, 0);
    field_34[1] = field_16b - (signed char)field_174 * field_160 / field_15e;
    roll_on(before);
    FUN_00547e30(&field_24, &field_2a, 0, 0);
    drop_waiting();
    return 1;
}

// The kinds 0x18 and 0x20, in the air: the same with the height, the pitch and
// the rotor (+0x178). Those of the kind 3 don't turn as they go
#define KIND_IN_AIR() (field_10[38] & 7)
int Class_00732688::FUN_004acf50()
{
    int before = (signed char)field_2a;
    if (field_160 && !--field_160) {
        field_24.field_0 = field_162;
        field_24.field_2 = field_164;
        field_24.field_4 = field_166;
        if (KIND_IN_AIR() != 3)
            field_2a = field_169;
        field_2b = field_176;
        field_178 = field_16b;
        roll_on(before);
        if (KIND_IN_AIR() != 3 && field_138 > 15)
            field_2c = field_175;
        return 0;
    }
    if (!field_160)
        return 0;
    if ((BYTE)field_168 >= 0xfe) {
        field_24.field_0 = field_162 - (short)field_16c * field_160 / field_15e;
        field_24.field_2 = field_164 - (short)field_16e * field_160 / field_15e;
        field_24.field_4 = field_166 - (short)field_170 * field_160 / field_15e;
        if (KIND_IN_AIR() != 3)
            field_2a = field_169 - (signed char)field_172 * field_160 / field_15e;
    } else {
        BYTE facing = field_2a;
        follow_curve();
        field_24.field_4 = field_166 - (short)field_170 * field_160 / field_15e;
        if (KIND_IN_AIR() == 3)
            field_2a = facing;
    }
    field_2b = field_176 - (signed char)field_177 * field_160 / field_15e;
    field_178 = field_16b - (signed char)field_174 * field_160 / field_15e;
    roll_on(before);
    if (KIND_IN_AIR() != 3 && field_138 > 15)
        field_2c = field_175;
    FUN_00477700(&field_24, &field_2a, 0);
    drop_waiting();
    return 1;
}

int Class_00732688::FUN_004b1e30()
{
    int before = (signed char)field_2a;
    if (field_160 && !--field_160) {
        field_24.field_0 = field_162;
        field_24.field_2 = field_164;
        field_24.field_4 = field_166;
        field_2a = field_169;
        field_34[1] = field_16b;
        return 0;
    }
    if (!field_160)
        return 0;
    if ((BYTE)field_168 >= 0xfe) {
        field_24.field_0 = field_162 - (short)field_16c * field_160 / field_15e;
        field_24.field_2 = field_164 - (short)field_16e * field_160 / field_15e;
        field_24.field_4 = field_166 - (short)field_170 * field_160 / field_15e;
        field_2a = field_169 - (signed char)field_172 * field_160 / field_15e;
    } else {
        follow_curve();
    }
    FUN_00477700(&field_24, &field_2a, 0);
    field_34[1] = field_16b - (signed char)field_174 * field_160 / field_15e;
    int roll = (signed char)(field_2a - before) * 4 - field_175;
    if (roll < 0)
        field_175--;
    else if (roll > 0)
        field_175++;
    return 1;
}

void Class_00732688::FUN_004b21d0(int kind, int x, int y, int layer, int height)
{
    Held<Class_00730aec> found((Class_0073d150 *)0, 0);
    DWORD *cell = &DAT_008dc8a0[y][x];
    *cell = *cell & ~(7 << (layer * 3 + 12)) | kind << (layer * 3 + 12);
    if (!height)
        return;
    if (kind) {
        DAT_0095c8b8[layer][y][x] = FUN_00547c50(x, y, layer) + field_18c;
    } else if (layer || (*cell & 15) != 5) {
        DAT_0095c8b8[layer][y][x] = layer ? 0x800 : DAT_0099c8b8[y][x];
        return;
    } else {
        FUN_00549510(x, y, 0, &found.field_0);
        DAT_0095c8b8[0][y][x] = found.field_0->field_24.field_4;
    }
}

// The heights from one to another, and as many more on either side as a
// vehicle takes, taken or given back
void Class_00732688::FUN_004b22f0(int on, int x, int y, int from, int to, int size)
{
    if (from < to) {
        int height = from - size > 0 ? from - size : 0;
        int last = to + size < 15 ? to + size : 14;
        for (; height <= last; height++) {
            if (on)
                DAT_007e80a0[y][x] |= 1 << height;
            else
                DAT_007e80a0[y][x] &= ~(1 << height);
        }
    } else {
        int height = from + size < 15 ? from + size : 14;
        int last = to - size > 0 ? to - size : 0;
        for (; height >= last; height--) {
            if (on)
                DAT_007e80a0[y][x] |= 1 << height;
            else
                DAT_007e80a0[y][x] &= ~(1 << height);
        }
    }
}

// Heights to be at added where there's room for the vehicle and the one
// below, or the one above, is there already; bit 0 of the flags if any was
WORD Class_00732688::FUN_004b23e0(WORD heights, WORD taken, BYTE *flags, int size)
{
    int height;
    int room = size;
    for (height = 0; height < 15; height++) {
        if (taken & 1 << height)
            room = 0;
        else
            room++;
        if (room >= size * 2 + 1) {
            int middle = height - size;
            if (!(heights & 1 << middle) && middle - 1 >= 0 && heights & 1 << (middle - 1)) {
                heights |= 1 << middle;
                *flags |= 1;
            }
        }
    }
    for (; height < size + 15; height++) {
        room++;
        if (room >= size * 2 + 1) {
            int middle = height - size;
            if (!(heights & 1 << middle) && middle - 1 >= 0 && heights & 1 << (middle - 1)) {
                heights |= 1 << middle;
                *flags |= 1;
            }
        }
    }
    room = size;
    for (height = 14; height >= 0; height--) {
        if (taken & 1 << height)
            room = 0;
        else
            room++;
        if (room >= size * 2 + 1) {
            int middle = height + size;
            if (!(heights & 1 << middle) && height + size + 1 < 15
                && heights & 1 << (height + size + 1)) {
                heights |= 1 << middle;
                *flags |= 1;
            }
        }
    }
    for (; height >= -size; height--) {
        room++;
        if (room >= size * 2 + 1) {
            int middle = height + size;
            if (!(heights & 1 << middle) && height + size + 1 < 15
                && heights & 1 << (height + size + 1)) {
                heights |= 1 << middle;
                *flags |= 1;
            }
        }
    }
    return heights;
}

// The heights a vehicle can be at in a tile, from those it can be at in the
// one before: with room for it, and not further than it climbs in a step
WORD Class_00732688::FUN_004b25c0(WORD heights, WORD taken, int up, int size, int climb)
{
    int result = 0;
    int room = size;
    int height;
    for (height = 0; height < 15; height++) {
        if (!(taken & 1 << height))
            room++;
        else
            room = 0;
        if (room >= size * 2 + 1 && height + up <= size + climb + 14
            && heights & (((1 << (climb * 2 + 1)) - 1) << 14) >> (size - height - up + climb + 14))
            result |= 1 << (height - size);
    }
    for (; height < size + 15; height++) {
        room++;
        if (room >= size * 2 + 1 && height + up <= size + climb + 14
            && heights & (((1 << (climb * 2 + 1)) - 1) << 14) >> (size - height - up + climb + 14))
            result |= 1 << (height - size);
    }
    return result;
}

// The heights between the nearest two of which one is in the first set and
// the other in the third, through the second
WORD Class_00732688::FUN_004b26f0(WORD from, WORD through, WORD to)
{
    int result = 0;
    int start = 0;
    int end = 0x7fffffff;
    int last = -1;
    int height;
    for (height = 0; height < 15; height++) {
        if (1 << height & from) {
            last = height;
        } else if (!(1 << height & through)) {
            last = -1;
        } else if (1 << height & to && last >= 0 && height - last < end - start) {
            start = last;
            end = height;
        }
    }
    last = -1;
    for (height = 15; height >= 0; height--) {
        if (1 << height & from) {
            last = height;
        } else if (!(1 << height & through)) {
            last = -1;
        } else if (1 << height & to && last >= 0 && last - height < abs(start - end)) {
            start = last;
            end = height;
        }
    }
    if (start < end) {
        for (height = start; height <= end; height++)
            result |= 1 << height;
    } else {
        for (height = end; height <= start; height++)
            result |= 1 << height;
    }
    return result;
}

void Class_00732688::FUN_004b37c0(int ground, int x, int y, int layer)
{
    if (ground != 1 && ground != 3)
        return;
    int free = (BYTE)~DAT_008080a0[y][x] >> 2 & 1;
    if (!free || field_10[0xc0 / 4] == -1)
        return;
    Class_0072f9b0 *mark = (Class_0072f9b0 *)FUN_0045ff50(sizeof(Class_0072f9b0));
    mark = mark ? mark->FUN_0045eaf0() : 0;
    DAT_00757138 = DAT_00757138 * 0x343fd + 0x269ec3;
    mark->FUN_004768f0((DAT_00757138 >> 16 & 0x7fff)
            % DAT_00767ac0.field_4.field_4[(int)field_10[0xc0 / 4] >> 16].field_c
        + (field_10[0xc0 / 4] & 0xffff0000));
    mark->FUN_0054b6f0(FUN_00477df0());
    mark->FUN_00477700(&field_24, &field_2a, 1);
    mark->FUN_0045ebd0();
    if (mark)
        mark->give_up();
}

WORD Class_00732688::FUN_004b50c0(int ground, int x, int y, int layer)
{
    const int *speeds = field_4 & 0x400000 && field_6c ? field_6c->FUN_004c5400(this)
                                                       : (const int *)&field_10[0x7c / 4];
    int speed = speeds[ground];
    if (speed) {
        int factor;
        if (FUN_00410c30() == 2
            && ((int)(DAT_00767a50 >> 6 & 0xff) < 70 || (int)(DAT_00767a50 >> 6 & 0xff) > 205
                || layer))
            factor = 2;
        else
            factor = 1;
        if (FUN_00477690()->FUN_004c82b0()->FUN_00568420(x, y, layer)) {
            if (flies() && FUN_00477690()->FUN_004c82b0()->field_f8 >= 12)
                factor = (factor > 1) + 4;
            else
                factor = (factor > 1) + 2;
        } else {
            if (flies() && FUN_00477690()->FUN_004c82b0()->field_f8 >= 12)
                factor = (factor > 1) + 3;
        }
        speed = (speed - FUN_00410b80(0)) * factor;
    }
    return speed;
}
