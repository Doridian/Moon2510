// The vehicles (Class_00732688, src/vehicle.h): what the script natives ask
// of them through the base's slots 97 to 156, the actions taken up, the
// destination, and the tile a vehicle is in or steps to. The steps
// themselves are in src/vehiclemove.cpp.
#include <windows.h>
#include "address.h"
#include "vehicle.h"
#include "angles.h"
#include "building.h"
#include "mesh.h"
#include "player.h"
#include "unitbase.h"
#include "weapon.h"
#include "resize.h"
#include "serial.h"

// The null object the vehicles store in a slot they clear: 0, in .rdata
static Class_0073d150 *const DAT_00732684 = 0;

// The angle of a slope, in 256ths of a turn: by 256 times the slope, -256 to
// 256
extern "C" const int DAT_00757140[];

// What slot 112 found (0x4b6060): the angle, the layer, y and x, which slots
// 113 to 115 return
extern "C" int DAT_0076cc84;
extern "C" int DAT_0076cc88;
extern "C" int DAT_0076cc8c;
extern "C" int DAT_0076cc90;

// And slots 148 and 152: the layer, y and x
extern "C" int DAT_0076cc78;
extern "C" int DAT_0076cc7c;
extern "C" int DAT_0076cc80;
extern "C" int DAT_0076cc6c;
extern "C" int DAT_0076cc70;
extern "C" int DAT_0076cc74;

// A weapon among the mounts
static inline int is_weapon(Class_00730aec *object)
{
    return (object->FUN_00404110() & 0x102) == 0x102;
}

static inline int is_mount_802(Class_00730aec *object)
{
    return (object->FUN_00404110() & 0x802) == 0x802;
}

static inline int is_building(Class_0073d150 *object)
{
    return (object->FUN_00404110() & 0x10101) == 0x10101;
}

// How high an object's mesh is, in its first cell
static inline short height(Class_00730aec *object)
{
    return object->field_14->field_17c[0];
}

// The way out of a tile that has an angle
static inline int way_of(BYTE angle)
{
    int way = 0;
    while (1) {
        if (DAT_0073a8b8[way].field_2 == angle)
            break;
        ++way;
    }
    return way;
}

// The angle from a point to another: 0 up, 0x40 right
static inline int angle_to(int from_x, int from_y, int to_x, int to_y)
{
    int x = to_x - from_x;
    int y = to_y - from_y;
    if (!y)
        return x < 0 ? 0xc0 : 0x40;
    if (!x)
        return -(y >= 0) & 0x80;
    if (x > 0) {
        if (y > 0) {
            if (x > y)
                return DAT_00757140[y * 256 / x] + 0x40;
            return 0x80 - DAT_00757140[x * 256 / y];
        }
        if (x > -y)
            return 0x40 - DAT_00757140[-(y * 256 / x)] & 0xff;
        return DAT_00757140[-(x * 256 / y)] + 0x100;
    }
    if (y > 0) {
        if (-x > y)
            return 0xc0 - DAT_00757140[-(y * 256 / x)];
        return DAT_00757140[-(x * 256 / y)] + 0x80;
    }
    if (x < y)
        return DAT_00757140[y * 256 / x] + 0xc0;
    return 0x100 - DAT_00757140[x * 256 / y];
}

// An angle by its high three bits, up from the last of the low ones
static inline int eighth(int angle)
{
    if ((angle & 0x1f) < 15)
        return angle & 0xe0;
    return (BYTE)((angle & 0xe0) + 0x20);
}

// Made, let go of

int Class_00732688::FUN_004a5ca0(int entry)
{
    if (!FUN_0040c020(entry))
        return 0;
    field_6c = 0;
    field_18c = field_14->field_17c[0];
    return 1;
}

void Class_00732688::FUN_004a5ff0()
{
    FUN_005356e0();
}

void Class_00732688::FUN_004a6ef0()
{
    FUN_004b34c0(field_17c, -1, 0x31, 0x31, 1, 1);
    FUN_004b34c0(field_184, -1, 0x31, 0x31, 1, 1);
    clear(field_194, DAT_00732684);
    FUN_00535700();
}

void Class_00732688::FUN_004a6f70(Class_0073a940 *level)
{
    FUN_00535750(level);
    if (field_194 && field_194->FUN_00477690() && field_194->FUN_00477690()->FUN_004c82b0() == level) {
        clear(field_194, DAT_00732684);
    }
}

int Class_00732688::FUN_004a5f90(int x, int y, int z, int facing)
{
    ++field_8;
    FUN_00476a20(0);
    FUN_0049bd80(x, y, z, facing, 1);
    this->give_up();
    return 1;
}

// Its slot 355, and its player changed

void Class_00732688::FUN_004a7db0()
{
    if (flies() && !is_down())
        FUN_0054a1c0(&field_24, 0, 0x7fff, 3);
    else
        Class_0072b6fc::FUN_00411e50();
}

void Class_00732688::FUN_004a7e20(Class_00733b90 *part, int b)
{
    Class_00733b90 *old = FUN_00477690();
    if (!old->is_friend(part)) {
        switch (field_f8) {
        case 2:
        case 3: {
            int x, y, z;
            BYTE angle;
            FUN_004b29a0(&x, &y, &z, &angle);
            FUN_00535bf0(2);
            break;
        }
        case 4:
        case 5:
            FUN_00535bf0(5);
            break;
        case 6:
            FUN_00535bf0(7);
            break;
        }
    }
    FUN_00477690()->FUN_004cb810(this, b ? 2 : 1);
    FUN_00535850(part, b);
    FUN_00477690()->FUN_004cb670(this, b ? 3 : 2, 0);
}

// The action asked for taken up; without one, the vehicle stops

void Class_00732688::FUN_004a8980()
{
    int asked = field_100.field_0;
    if (asked >= 2 && asked <= 12) {
        if (field_f8 == 0 || field_f8 > 1 && field_f8 <= 7) {
            FUN_004a8a40();
            return;
        }
    } else if (field_f8 >= 2 && field_f8 <= 7) {
        switch (field_f8) {
        case 2:
        case 3: {
            int x, y, z;
            BYTE angle;
            FUN_004b29a0(&x, &y, &z, &angle);
            FUN_00535bf0(2);
            break;
        }
        case 4:
        case 5:
            FUN_00535bf0(5);
            break;
        case 6:
            FUN_00535bf0(7);
            break;
        }
        return;
    }
    Class_0073619c::FUN_00535c60();
}

void Class_00732688::FUN_004a8f40()
{
    Class_0073619c::FUN_00535dd0();
    switch (field_f8) {
    case 2:
    case 3: {
        int x, y, z;
        BYTE angle;
        FUN_004b29a0(&x, &y, &z, &angle);
        FUN_00535bf0(2);
        break;
    }
    case 4:
    case 5:
        FUN_00535bf0(5);
        break;
    case 6:
        FUN_00535bf0(7);
        break;
    }
}

// Turned to an angle

static inline void turn(Class_00732688 *vehicle, BYTE angle)     // FUN_004a9070's
{
    vehicle->FUN_004b2800(-1, -1, -1, angle, 0xff, -1);
    if (!(vehicle->field_4 & 0x1000)) {
        if (vehicle->flies())
            vehicle->FUN_004ad420();
        else
            vehicle->FUN_004a96c0();
    }
}

static inline void turn_at(Class_00732688 *vehicle, BYTE angle, WORD height)     // FUN_004a8fc0's
{
    if (vehicle->flies()) {
        vehicle->FUN_004b2800(-1, -1, 1, angle, 0xff, -1);
        vehicle->field_120 = height;
        vehicle->field_4 |= 0x200000;
        vehicle->FUN_004ad420();
        return;
    }
    turn(vehicle, angle);
}

void Class_00732688::FUN_004a8a40()
{
    Type_00535210 action;
    action.field_10.field_0 = 0;
    action.FUN_0043bc50(field_100);
    field_100.field_0 = 0;
    clear(field_100.field_10.field_0, DAT_00732684);
    switch (action.field_0) {
    case 2:
        FUN_004b2800(action.field_2, action.field_4, action.field_6, 0xff, 0xff, -1);
        FUN_00536610(1);
        FUN_00535bf0(2);
        break;
    case 3:
        FUN_004b2800(action.field_2, action.field_4, action.field_6, 0xff, 0xf1, -1);
        FUN_00536610(1);
        FUN_00535bf0(2);
        break;
    case 4:
        if (flies())
            FUN_004b2800(action.field_2, action.field_4, 1, (BYTE)action.field_e, 0xff, -1);
        else
            FUN_004b2800(action.field_2, action.field_4, action.field_6, (BYTE)action.field_e, 0xff, -1);
        FUN_00536610(1);
        FUN_00535bf0(2);
        break;
    case 5:
        if (flies())
            FUN_004b2800(action.field_2, action.field_4, 1, (BYTE)action.field_e, 0xf1, -1);
        else
            FUN_004b2800(action.field_2, action.field_4, action.field_6, (BYTE)action.field_e, 0xf1, -1);
        FUN_00536610(1);
        FUN_00535bf0(2);
        break;
    case 6:
        if (flies())
            FUN_004b2800(action.field_2, action.field_4, 2, 0xff, 0xff, -1);
        else
            FUN_004b2800(action.field_2, action.field_4, action.field_6, 0xff, 0xff, -1);
        FUN_00536610(1);
        FUN_00535bf0(2);
        break;
    case 7:
        if (flies())
            FUN_004b2800(action.field_2, action.field_4, 2, 0xff, 0xf1, -1);
        else
            FUN_004b2800(action.field_2, action.field_4, action.field_6, 0xff, 0xf1, -1);
        FUN_00536610(1);
        FUN_00535bf0(2);
        break;
    case 8:
        if (flies())
            FUN_004b2800(action.field_2, action.field_4, 2, 0xff, 0xff, action.field_e);
        else
            FUN_004b2800(action.field_2, action.field_4, action.field_6, 0xff, 0xff, action.field_e);
        FUN_00536610(1);
        FUN_00535bf0(2);
        break;
    case 9:
        FUN_004b2800(-1, -1, -1, (BYTE)action.field_e, 0xff, -1);
        FUN_00535bf0(3);
        break;
    case 10: {
        int x, y, z;
        BYTE angle;
        FUN_004b29a0(&x, &y, &z, &angle);
        FUN_00536610(1);
        FUN_00535bf0(2);
        break;
    }
    case 11:
        if (flies()) {
            FUN_00536610(1);
            FUN_004b2800(-1, -1, 1, 0xff, 0xff, -1);
            FUN_00535bf0(2);
        }
        break;
    case 12:
        if (flies()) {
            Class_0073d150 *object = 0;
            FUN_00549010(tile_x(), tile_y(), layer(), &object);
            if (object) {
                if (is_building(object) && ((Class_0072c744 *)object)->field_fc == 8) {
                    Type_004127b0 position(0, 0, 0);
                    int angle;
                    ((Class_0072c744 *)object)->FUN_004310b0(&position, &angle);
                    if (!((field_24.field_0 ^ position.field_0) & ~0xff)
                        && !((field_24.field_2 ^ position.field_2) & ~0xff)
                        && !((position.field_4 ^ field_24.field_4) & 0xe000)) {
                        turn_at(this, angle, position.field_4);
                        FUN_00535bf0(4);
                    }
                }
                let_go(object);
            }
        }
        break;
    }
    let_go(action.field_10.field_0);
}

int Class_00732688::FUN_004a90d0()
{
    if (!flies()) {
        if (FUN_004a9330())
            return 1;
        FUN_004a96c0();
    } else if ((field_10[38] >> 3 & 7) == 3 || (field_10[38] >> 3 & 7) == 4) {
        if (FUN_004acf50())
            return 1;
        FUN_004ad420();
    } else if (FUN_004b1e30()) {
        return 1;
    }
    return field_4 >> 12 & 1;
}

void Class_00732688::FUN_004a9150()
{
    field_4 &= ~0x200000;
}

// By the kind of thing a click is on, what it would do: 8 and 9 with
// weapons, 16 without one

void Class_00732688::FUN_004a9160(int *cursors)
{
    if (field_10[32] > 0 && !field_10[37]) {
        cursors[1] = 8;
        cursors[3] = 8;
        cursors[6] = 8;
        cursors[29] = 9;
        cursors[31] = 9;
        cursors[33] = 9;
        cursors[63] = 8;
        cursors[34] = 9;
        cursors[35] = 9;
        cursors[36] = 10;
        cursors[37] = 10;
        cursors[56] = 9;
    }
    if (field_10[35] > 0)
        cursors[4] = 8;
    if (field_10[36] > 0)
        cursors[5] = 8;
    if (field_10[37] > 0) {
        cursors[1] = 8;
        cursors[2] = 8;
        cursors[3] = 8;
        cursors[4] = 8;
        cursors[5] = 8;
        cursors[6] = 8;
        cursors[63] = 8;
        cursors[36] = 10;
        cursors[37] = 10;
        cursors[56] = 9;
    }
    if (field_c2 & 1) {
        cursors[17] = 16;
        cursors[18] = 16;
        cursors[19] = 16;
        cursors[20] = 16;
        cursors[21] = 16;
        cursors[22] = 16;
        cursors[27] = 16;
        cursors[28] = 16;
        cursors[60] = 16;
    }
}

void Class_00732688::FUN_004a9230(int a)
{
    int x = tile_x();
    int y = tile_y();
    int z = layer();
    FUN_00547ad0(flies() ? 0x20 : 0x10, x, y, z, a);
}

int Class_00732688::FUN_004a92a0()
{
    return flies();
}

int Class_00732688::FUN_004a92d0()
{
    return flies() && is_down();
}

// The destination

void Class_00732688::FUN_004b2800(int x, int y, int z, BYTE angle, BYTE flags, int speed)
{
    if (x < 0) {
        x = tile_x();
        y = tile_y();
        if (!flies())
            z = layer();
    }
    if (flies() && z < 0)
        z = 0;
    field_11c = x;
    field_11d = y;
    field_11e = field_11e & ~0xf0 | (BYTE)(angle & 0xf0);
    if (!flies())
        field_11e = field_11e & ~2 | (z ? 2 : 0);
    else
        field_11e = field_11e & ~3 | z;
    if (flags & 4)
        field_11e |= 4;
    else
        field_11e &= ~4;
    if (flags & 8)
        field_11e |= 8;
    else
        field_11e &= ~8;
    if (flags & 2)
        field_11e |= 0x100;
    else
        field_11e &= ~0x100;
    if (flags & 1)
        field_11e |= 0x200;
    else
        field_11e &= ~0x200;
    if (speed < 0)
        field_11e |= 0x800;
    else
        field_11e = field_11e & 0x7ff | speed << 12;
    if (!field_16c && !field_16e && !field_172 && !field_174 && !field_170)
        field_160 = 1;
}

void Class_00732688::FUN_004b29a0(int *x, int *y, int *z, BYTE *angle)
{
    if (FUN_004b2a90(x, y, z, angle)) {
        int way = (int)field_128 & 7;
        int next_y = *y;
        int next_x = *x;
        step(next_x, next_y, way);
        FUN_00547380(0, next_x, next_y, *z, 0);
        field_4 &= ~0x2000;
    }
    field_11c = *x;
    field_11d = *y;
    field_11e = field_11e & ~0xf0 | (BYTE)(*angle & 0xf0);
    if (!flies())
        field_11e = field_11e & ~2 | (*z ? 2 : 0);
}

// The tile it's in, or the one it steps to (bit 0x2000 of +4). 1: it hasn't
// left the first yet, and could stay

int Class_00732688::FUN_004b2a90(int *x, int *y, int *z, BYTE *angle)
{
    *x = field_24.field_0;
    *y = field_24.field_2;
    *z = field_24.field_4;
    *x >>= 8;
    *y >>= 8;
    *z >>= 13;
    *angle = field_169;
    if (!flies()) {
        if (field_4 & 0x2000) {
            step(*x, *y, (int)field_128 & 7);
            if (field_172 && field_168 == -1 && !(field_4 & 0x14000)) {
                *x = field_24.field_0;
                *y = field_24.field_2;
                *z = field_24.field_4;
                *x >>= 8;
                *y >>= 8;
                *z >>= 13;
                return 1;
            }
            *angle = DAT_0073a8b8[(int)field_128 & 7].field_2;
        }
    } else if (field_4 & 0x2000) {
        step(*x, *y, (int)field_128 & 7);
    }
    return 0;
}

int Class_00732688::FUN_004b2c10(int x, int y, int z)
{
    if (field_4 & 0x2000 && layer() == z) {
        int next_x = tile_x();
        int next_y = tile_y();
        step(next_x, next_y, (int)field_128 & 7);
        if (next_x == x && next_y == y)
            return 1;
    }
    return 0;
}

void Class_00732688::FUN_004b2c90(Type_004127b0 *position, BYTE *facing)
{
    int x, y, z;
    FUN_004b2a90(&x, &y, &z, facing);
    position->field_0 = x * 256 + 0x80;
    position->field_2 = y * 256 + 0x80;
    if (!IsMoving())
        position->field_4 = field_24.field_4;
    else
        position->field_4 = FUN_00547c50(x, y, z) + (field_24.field_4 & 0xe000);
}

// Whether it's in the tile of a point, or steps to it

int Class_00732688::FUN_004b2d20(const Type_004127b0 *position)
{
    if ((field_24.field_4 ^ position->field_4) & 0xe000)
        return 0;
    if (!((field_24.field_0 ^ position->field_0) & ~0xff)
        && !((field_24.field_2 ^ position->field_2) & ~0xff))
        return 1;
    if (field_4 & 0x2000) {
        // The game never sets the two before it steps them, so this part
        // is by whatever was in their place (the argument)
        int x;
        int y;
        step(x, y, (int)field_128 & 7);
        if (high_byte(position->field_0) == x && high_byte(position->field_2) == y)
            return 1;
    }
    return 0;
}

// Put at a point, its state cleared

void Class_00732688::FUN_004b2de0(Type_004127b0 *position, BYTE *facing, int down)
{
    field_18c = height(this);
    if (FUN_005463a0(0))
        field_18c += height(FUN_005463a0(0));
    FUN_00477700(position, facing, 1);
    field_175 = 0;
    FUN_00547e30(&field_24, &field_2a, 1, 0);
    field_128 = way_of(field_2a);
    field_162 = field_24.field_0;
    field_164 = field_24.field_2;
    field_166 = field_24.field_4 & 0x1fff;
    field_169 = field_2a;
    field_138 = 0;
    field_130 = 0;
    field_160 = 0;
    field_15e = 0;
    field_16b = 0;
    field_16a = 0;
    field_168 = -1;
    field_156 = 0;
    field_170 = 0;
    field_158 = 0;
    field_15a = 0;
    field_15c = 0;
    FUN_00536610(1);
    if (down) {
        int x = high_byte(position->field_0);
        int y = high_byte(position->field_2);
        int z = position->field_4 >> 13;
        field_11d = y;
        field_11c = x;
        field_11e = field_2a | 0xff0f;
        if (!flies())
            field_11e = field_11e & ~3 | (z ? 3 : 0);
        if (flies())
            field_4 |= 0x40000;
        FUN_0054c020();
    }
    field_4 |= 0x20000;
    FUN_00536610(1);
    FUN_00535bb0(2);
}

void Class_00732688::FUN_004b3290(Class_0073d150 *building, int in)
{
    if (in)
        FUN_00477690()->FUN_004cb670(this, 1, building);
}

// Put at a point as a player's, and its script told

void Class_00732688::FUN_004b32c0(Type_004127b0 *position, BYTE *facing, Class_00733b90 *part)
{
    if (part)
        FUN_004776b0(part);
    FUN_00477700(position, facing, 1);
    int x = tile_x();
    int y = tile_y();
    int z = layer();
    FUN_00547380(((field_4 & 0x1800000) != 0) + 2, x, y, z, 1);
    FUN_00547ad0(flies() ? 0x20 : 0x10, x, y, z, 1);
    field_175 = 0;
    FUN_00547e30(&field_24, &field_2a, 1, 0);
    field_128 = way_of(field_2a);
    field_162 = field_24.field_0;
    field_164 = field_24.field_2;
    field_166 = field_24.field_4 & 0x1fff;
    field_169 = field_2a;
    field_138 = 0;
    field_130 = 0;
    field_160 = 0;
    field_15e = 0;
    field_16b = 0;
    field_16a = 0;
    field_168 = -1;
    field_11c = x;
    field_11d = y;
    field_11e = 0xfffd | (z ? 2 : 0);
    field_156 = 0;
    field_170 = 0;
    field_158 = 0;
    field_15a = 0;
    field_15c = 0;
    FUN_00536610(1);
    field_140.FUN_0063b4f0(0, -1, 1);
    if (flies())
        field_4 |= 0x40000;
    if (part) {
        FUN_00477690()->FUN_004cb670(this, 4, 0);
        FUN_00535960(6);
    }
}

BYTE Class_00732688::FUN_004b50b0()
{
    return field_179;
}

// Whether a place in its route is one of those it has: the first ones, and
// from 16 on a ring of them

int Class_00732688::FUN_004b5210(int index)
{
    if (flies() && field_138) {
        if (field_138 <= 15) {
            if (index < field_138)
                return 1;
        } else {
            int first = ((int)field_138 & 15) - 1;
            int last = ((int)(field_138 >> 4) & 15) - 1;
            if (first < last) {
                if (index >= first - 1 && index <= last + 1)
                    return 1;
            } else {
                if (index >= last - 1 && index <= first + 1)
                    return 1;
            }
        }
    }
    return 0;
}

// Bits 0x800000 and 0x1000000 of +4: while neither is set its tile is 3 in
// the cells, else 2

void Class_00732688::FUN_004b52d0(int on)
{
    int x = tile_x();
    int y = tile_y();
    int z = layer();
    if (on) {
        field_4 &= ~0x800000;
        if (field_4 & 4 && (!flies() || field_4 & 0xc0000) && !IsMoving() && !(field_4 & 0x1000000)
            && occupant(x, y, z) == 3)
            set_occupant(x, y, z, 2);
    } else {
        field_4 |= 0x800000;
        if (field_4 & 4 && (!flies() || field_4 & 0xc0000) && !IsMoving() && occupant(x, y, z) == 2)
            set_occupant(x, y, z, 3);
    }
}

// Its weapons, by number: each mount, then the one on it

Class_0072d8d4 *Class_00732688::FUN_004b5770(int index)
{
    for (int i = 0; i < 4; ++i) {
        Class_00730aec *mount = FUN_005463a0(i);
        if (!mount)
            continue;
        if (is_weapon(mount)) {
            if (!index)
                return (Class_0072d8d4 *)mount;
            --index;
        }
        mount = mount->FUN_005463a0(0);
        if (mount && is_weapon(mount)) {
            if (!index)
                return (Class_0072d8d4 *)mount;
            --index;
        }
    }
    return 0;
}

int Class_00732688::FUN_004b57f0(Class_0073d150 *weapon)
{
    int index = 0;
    for (int i = 0; i < 4; ++i) {
        Class_00730aec *mount = FUN_005463a0(i);
        if (!mount)
            continue;
        if (is_weapon(mount)) {
            if (mount == weapon)
                return index;
            ++index;
        }
        mount = mount->FUN_005463a0(0);
        if (mount && is_weapon(mount)) {
            if (mount == weapon)
                return index;
            ++index;
        }
    }
    return 0;
}

void Class_00732688::FUN_004b5870(Class_00730aec *weapon)
{
    if (!flies())
        FUN_00477690()->FUN_004ce360(this, 0);
}

void Class_00732688::FUN_004b58a0(Type_004127b0 *out)
{
    out->field_0 = field_24.field_0;
    out->field_2 = field_24.field_2;
    out->field_4 = field_24.field_4 + field_18c;
}

int Class_00732688::FUN_004b58d0()
{
    return field_24.field_4 + (WORD)field_18c * 2;
}

Class_0073d150 *Class_00732688::FUN_004b58f0()
{
    return field_194;
}

// Sent to a point

void Class_00732688::FUN_004b5930(int x, int y, int z)
{
    if (FUN_00414dc0(x, y, z)) {
        field_4 &= ~0x2000000;
        FUN_00535ef0(2, x, y, z);
    }
}

void Class_00732688::FUN_004b59a0(int x, int y, int z)
{
    if (FUN_00414dc0(x, y, z)) {
        field_4 &= ~0x2000000;
        FUN_00535ef0(3, x, y, z);
    }
}

void Class_00732688::FUN_004b5a10(int x, int y, int z)
{
    if (FUN_00414dc0(x, y, z)) {
        field_4 &= ~0x2000000;
        FUN_00535f40(4, x, y, z, 0xff);
    }
}

void Class_00732688::FUN_004b5a80(int x, int y, int z)
{
    if (FUN_00414dc0(x, y, z)) {
        field_4 &= ~0x2000000;
        FUN_00535f40(5, x, y, z, 0xff);
    }
}

void Class_00732688::FUN_004b5af0(int x, int y, int z)
{
    if (FUN_00414dc0(x, y, z)) {
        field_4 &= ~0x2000000;
        FUN_00535ef0(6, x, y, z);
    }
}

void Class_00732688::FUN_004b5b60(int x, int y, int z)
{
    if (FUN_00414dc0(x, y, z)) {
        field_4 &= ~0x2000000;
        FUN_00535ef0(7, x, y, z);
    }
}

void Class_00732688::FUN_004b5bd0(int x, int y, int z)
{
    if (FUN_00414dc0(x, y, z)) {
        field_4 &= ~0x2000000;
        FUN_00535f40(8, x, y, z, 1);
    }
}

void Class_00732688::FUN_004b5c40(int x, int y, int z, int e)
{
    if (FUN_00414dc0(x, y, z)) {
        field_4 &= ~0x2000000;
        FUN_00535f40(8, x, y, z, e);
    }
}

// Sent to an object: a building of the kinds 0x10 and 0x19 at the point it
// gives, and one that flies up to another vehicle

void Class_00732688::FUN_004b5ca0(Class_0072b6fc *object)
{
    field_4 &= ~0x2000000;
    if (is_building(object) && (object->field_10[31] == 0x10 || object->field_10[31] == 0x19
                                || object->field_10[31] == 0x1e)) {
        if (flies() && object->field_10[31] == 0x1e) {
            // over the one place and turned from the other
            field_4 |= 0x2000000;
            Type_004127b0 from(0, 0, 0);
            Type_004127b0 to(0, 0, 0);
            int direction;
            int other;
            object->FUN_00410c40(&from, &direction);
            object->FUN_005e4480_s331(&to, &other);
            int angle = angle_of(from.tile_x() - to.tile_x(), from.tile_y() - to.tile_y());
            FUN_00535f40(5, to.field_0 >> 8, to.field_2 >> 8, to.field_4 >> 13, angle & 0xffe0);
            return;
        }
        Type_004127b0 position(0, 0, 0);
        int direction;
        object->FUN_00410c40(&position, &direction);
        FUN_00535ef0(3, position.field_0 >> 8, position.field_2 >> 8, position.field_4 >> 13);
        return;
    }
    if ((object->FUN_00404110() & 0x4040101) == 0x4040101) {
        if (flies()) {
            Type_004127b0 position(Type_004127b0::unset);
            position.copy(object->field_24);
            FUN_00535f40(5, position.field_0 >> 8, position.field_2 >> 8, position.field_4 >> 13,
                         0xff);
        } else {
            Type_004127b0 position(Type_004127b0::unset);
            position.copy(object->field_24);
            FUN_00535ef0(3, position.field_0 >> 8, position.field_2 >> 8, position.field_4 >> 13);
        }
        return;
    }
    Type_004127b0 position(Type_004127b0::unset);
    position.copy(object->field_24);
    FUN_00535ef0(2, position.field_0 >> 8, position.field_2 >> 8, position.field_4 >> 13);
}

void Class_00732688::FUN_004b5e10()
{
    field_4 &= ~0x2000000;
    FUN_00535e10(10);
}

void Class_00732688::FUN_004b5e40()
{
    field_4 &= ~0x2000000;
    FUN_00535e10(11);
}

void Class_00732688::FUN_004b5e70(int e)
{
    field_4 &= ~0x2000000;
    FUN_00535e40(9, e);
}

void Class_00732688::FUN_004b5eb0()
{
    FUN_00535e10(12);
}

int Class_00732688::FUN_004b5ee0()
{
    return field_4 & 0x1000;
}

int Class_00732688::FUN_004b5f10()
{
    return field_f8 == 4 || field_f8 == 6;
}

// Where it is, or steps to

int Class_00732688::FUN_004b6060()
{
    FUN_004b2a90(&DAT_0076cc90, &DAT_0076cc8c, &DAT_0076cc88, (BYTE *)&DAT_0076cc84);
    return DAT_0076cc90;
}

int Class_00732688::FUN_004b60a0()
{
    return DAT_0076cc8c;
}

int Class_00732688::FUN_004b60d0()
{
    return DAT_0076cc88;
}

int Class_00732688::FUN_004b6100()
{
    return DAT_0076cc84 & 0xff;
}

void Class_00732688::FUN_004b6130(int a)
{
    if (a >= 0 && a < 3)
        FUN_00410bf0(a);
}

int Class_00732688::FUN_004b6180(int x, int y, int z)
{
    DWORD cell = DAT_008dc8a0[y][x];
    if (cell >> (z * 3 + 12) & 7)
        return 0;
    if (!(field_10[38] >> 3 & 7) || flies())
        return 1 << ground(cell, z) & (WORD)DAT_0073a890;
    if ((field_10[38] >> 3 & 7) == 2)
        return 1 << ground(cell, z) & DAT_0073a894;
    return (WORD)DAT_0073a890 & 1 << ground(cell, z) || DAT_0073a894 & 1 << ground(cell, z);
}

void Class_00732688::FUN_004b62e0()
{
    if (FUN_00414fe0() && !flies())
        FUN_00477690()->FUN_004ce360(this, 1);
}

// What's asked of its weapons

int Class_00732688::FUN_004b6340()
{
    int count = 0;
    for (int i = 0; i < 4; ++i) {
        Class_00730aec *mount = FUN_005463a0(i);
        if (!mount)
            continue;
        if (is_weapon(mount))
            ++count;
        mount = mount->FUN_005463a0(0);
        if (mount && is_weapon(mount))
            ++count;
    }
    return count;
}

int Class_00732688::FUN_004b63d0(int weapon)
{
    Class_0072d8d4 *object = FUN_004b5770(weapon);
    if (object)
        return object->FUN_00455670();
    return 0;
}

int Class_00732688::FUN_004b6420(int weapon)
{
    Class_0072d8d4 *object = FUN_004b5770(weapon);
    if (object)
        return object->FUN_004554c0() >> 8;
    return 0;
}

int Class_00732688::FUN_004b6470(int weapon)
{
    Class_0072d8d4 *object = FUN_004b5770(weapon);
    if (object)
        return object->FUN_00455560() << 2;
    return 0;
}

void Class_00732688::FUN_004b64d0(int weapon, Class_0073d150 *object, int a)
{
    if (weapon < 0) {
        for (int i = 0; i < 4; ++i) {
            Class_00730aec *mount = FUN_005463a0(i);
            if (!mount)
                continue;
            if (is_weapon(mount))
                ((Class_0072d8d4 *)mount)->FUN_0044e970(object, a, weapon);
            mount = mount->FUN_005463a0(0);
            if (mount && is_weapon(mount))
                ((Class_0072d8d4 *)mount)->FUN_0044e970(object, a, weapon);
        }
    } else {
        Class_0072d8d4 *mount = FUN_004b5770(weapon);
        if (mount && object)
            mount->FUN_0044e970(object, a, weapon);
    }
}

void Class_00732688::FUN_004b65c0(int weapon, int x, int y, int z, int a)
{
    if (!FUN_00414dc0(x, y, z))
        return;
    if (weapon < 0) {
        for (int i = 0; i < 4; ++i) {
            Class_00730aec *mount = FUN_005463a0(i);
            if (!mount)
                continue;
            if (is_weapon(mount))
                ((Class_0072d8d4 *)mount)->FUN_0044ea00(x, y, z, a, weapon);
            mount = mount->FUN_005463a0(0);
            if (mount && is_weapon(mount))
                ((Class_0072d8d4 *)mount)->FUN_0044ea00(x, y, z, a, weapon);
        }
    } else {
        Class_0072d8d4 *mount = FUN_004b5770(weapon);
        if (mount)
            mount->FUN_0044ea00(x, y, z, a, weapon);
    }
}

int Class_00732688::FUN_004b66e0(int weapon, Class_0073d150 *object)
{
    Class_0072d8d4 *mount = FUN_004b5770(weapon);
    if (mount && object)
        return mount->FUN_00452b90(object);
    return 0;
}

int Class_00732688::FUN_004b6740(int weapon, int x, int y, int z)
{
    if (FUN_00414dc0(x, y, z)) {
        Class_0072d8d4 *mount = FUN_004b5770(weapon);
        if (mount)
            return mount->FUN_00452c80(x, y, z);
    }
    return 0;
}

void Class_00732688::FUN_004b67b0(int weapon, int a)
{
    if (a != 0 && a != 1)
        return;
    if (weapon < 0) {
        for (int i = 0; i < 4; ++i) {
            Class_00730aec *mount = FUN_005463a0(i);
            if (!mount)
                continue;
            if (is_weapon(mount))
                ((Class_0072d8d4 *)mount)->FUN_00452990(a);
            mount = mount->FUN_005463a0(0);
            if (mount && is_weapon(mount))
                ((Class_0072d8d4 *)mount)->FUN_00452990(a);
        }
    } else {
        Class_0072d8d4 *mount = FUN_004b5770(weapon);
        if (mount)
            mount->FUN_00452990(a);
    }
}

void Class_00732688::FUN_004b6870(int weapon)
{
    if (weapon < 0) {
        for (int i = 0; i < 4; ++i) {
            Class_00730aec *mount = FUN_005463a0(i);
            if (!mount)
                continue;
            if (is_weapon(mount))
                ((Class_0072d8d4 *)mount)->FUN_0044ed30();
            mount = mount->FUN_005463a0(0);
            if (mount && is_weapon(mount))
                ((Class_0072d8d4 *)mount)->FUN_0044ed30();
        }
    } else {
        Class_0072d8d4 *mount = FUN_004b5770(weapon);
        if (mount)
            mount->FUN_0044ed30();
    }
}

int Class_00732688::FUN_004b6920(int weapon)
{
    if (weapon < 0) {
        for (int i = 0; i < 4; ++i) {
            Class_00730aec *mount = FUN_005463a0(i);
            if (!mount)
                continue;
            if (is_weapon(mount) && ((Class_0072d8d4 *)mount)->field_72 & 1)
                return 1;
            mount = mount->FUN_005463a0(0);
            if (mount && is_weapon(mount) && ((Class_0072d8d4 *)mount)->field_72 & 1)
                return 1;
        }
    } else {
        Class_0072d8d4 *mount = FUN_004b5770(weapon);
        if (mount)
            return mount->field_72 & 1;
    }
    return 0;
}

int Class_00732688::FUN_004b69e0(int weapon)
{
    if (weapon < 0) {
        for (int i = 0; i < 4; ++i) {
            Class_00730aec *mount = FUN_005463a0(i);
            if (!mount)
                continue;
            if (is_weapon(mount) && ((Class_0072d8d4 *)mount)->field_72 & 2)
                return 1;
            mount = mount->FUN_005463a0(0);
            if (mount && is_weapon(mount) && ((Class_0072d8d4 *)mount)->field_72 & 2)
                return 1;
        }
    } else {
        Class_0072d8d4 *mount = FUN_004b5770(weapon);
        if (mount)
            return mount->field_72 & 2;
    }
    return 0;
}

// Whether one of its mounts of the kind 0x802 has a bit

int Class_00732688::FUN_004b6aa0()
{
    for (int i = 0; i < 4; ++i) {
        Class_00730aec *mount = FUN_005463a0(i);
        if (!mount)
            continue;
        if (is_mount_802(mount) && ((Class_0073118c *)mount)->field_6c & 1)
            return 1;
        mount = mount->FUN_005463a0(0);
        if (mount && is_mount_802(mount) && ((Class_0073118c *)mount)->field_6c & 1)
            return 1;
    }
    return 0;
}

int Class_00732688::FUN_004b6b30()
{
    for (int i = 0; i < 4; ++i) {
        Class_00730aec *mount = FUN_005463a0(i);
        if (!mount)
            continue;
        if (is_mount_802(mount) && ((Class_0073118c *)mount)->field_6c & 2)
            return 1;
        mount = mount->FUN_005463a0(0);
        if (mount && is_mount_802(mount) && ((Class_0073118c *)mount)->field_6c & 2)
            return 1;
    }
    return 0;
}

int Class_00732688::FUN_004b6bc0()
{
    for (int i = 0; i < 4; ++i) {
        Class_00730aec *mount = FUN_005463a0(i);
        if (!mount)
            continue;
        if (is_mount_802(mount) && ((Class_0073118c *)mount)->field_6c & 4)
            return 1;
        mount = mount->FUN_005463a0(0);
        if (mount && is_mount_802(mount) && ((Class_0073118c *)mount)->field_6c & 4)
            return 1;
    }
    return 0;
}

int Class_00732688::FUN_004b6c50()
{
    for (int i = 0; i < 4; ++i) {
        Class_00730aec *mount = FUN_005463a0(i);
        if (!mount)
            continue;
        if (is_mount_802(mount) && ((Class_0073118c *)mount)->field_6c & 8)
            return 1;
        mount = mount->FUN_005463a0(0);
        if (mount && is_mount_802(mount) && ((Class_0073118c *)mount)->field_6c & 8)
            return 1;
    }
    return 0;
}

void Class_00732688::FUN_004b6d10()
{
    clear(field_cc, DAT_00732684);
}

void Class_00732688::FUN_004b6d80(Class_0073d150 *object)
{
    Class_0073d150 *old = field_194;
    field_194 = (Class_00730aec *)object;
    if (object)
        ++object->field_8;
    release(old);
}

void Class_00732688::FUN_004b6df0(int a)
{
    if (a >= 0 && a < 7)
        FUN_00410690(a);
}

// The angles

int Class_00732688::FUN_004b6e30(Class_00730aec *object)
{
    if (object) {
        Type_004127b0 to(Type_004127b0::unset);
        to.copy(object->field_24);
        int angle = angle_to(field_24.field_0, field_24.field_2, to.field_0, to.field_2);
        angle &= 0xe0;
        return eighth(angle);
    }
    return 0;
}

int Class_00732688::FUN_004b7000(int x, int y, int z)
{
    if (!FUN_00414dc0(x, y, z))
        return 0;
    int angle = angle_to(field_24.field_0, field_24.field_2, x << 8, y << 8);
    angle &= 0xe0;
    return eighth(angle);
}

int Class_00732688::FUN_004b71c0(int weapon, Class_0073d150 *object)
{
    if (object) {
        Class_0072d8d4 *mount = FUN_004b5770(weapon);
        if (mount)
            return mount->FUN_00453200(object);
    }
    return 0;
}

int Class_00732688::FUN_004b7220(int weapon, int x, int y, int z)
{
    if (FUN_00414dc0(x, y, z)) {
        Class_0072d8d4 *mount = FUN_004b5770(weapon);
        if (mount) {
            Type_004127b0 position((BYTE)x << 8, (BYTE)y << 8, 0);
            return mount->FUN_004533e0(position);
        }
    }
    return 0;
}

int Class_00732688::FUN_004b72c0(int weapon)
{
    Class_0072d8d4 *object = FUN_004b5770(weapon);
    if (object)
        return object->field_5c;
    return 0;
}

void Class_00732688::FUN_004b7500(int on)
{
    int x = tile_x();
    int y = tile_y();
    int z = layer();
    if (on) {
        field_4 &= ~0x1000000;
        if (field_4 & 4 && !IsMoving() && (!flies() || field_4 & 0xc0000) && !(field_4 & 0x800000)
            && occupant(x, y, z) == 3)
            set_occupant(x, y, z, 2);
    } else {
        field_4 |= 0x1000000;
        if (field_4 & 4 && !IsMoving() && (!flies() || field_4 & 0xc0000) && occupant(x, y, z) == 2)
            set_occupant(x, y, z, 3);
    }
}

int Class_00732688::FUN_004b7680()
{
    return !(field_4 & 0x1800000);
}

// The building of kind 8 it finds, and the one it stands in

int Class_00732688::FUN_004b76b0()
{
    Class_0072c744 *building = FUN_00413240(8);
    if (building) {
        Type_004127b0 position(0, 0, 0);
        int direction;
        building->FUN_004310b0(&position, &direction);
        DAT_0076cc80 = position.field_0 >> 8;
        DAT_0076cc7c = position.field_2 >> 8;
        DAT_0076cc78 = position.field_4 >> 13;
        return 1;
    }
    DAT_0076cc80 = tile_x();
    DAT_0076cc7c = tile_y();
    DAT_0076cc78 = layer();
    return 0;
}

int Class_00732688::FUN_004b7780()
{
    return DAT_0076cc80;
}

int Class_00732688::FUN_004b77b0()
{
    return DAT_0076cc7c;
}

int Class_00732688::FUN_004b77e0()
{
    return DAT_0076cc78;
}

int Class_00732688::FUN_004b7810()
{
    Class_0073d150 *object = 0;
    FUN_00549010(tile_x(), tile_y(), layer(), &object);
    if (object && is_building(object) && ((Class_0072c744 *)object)->field_fc == 8) {
        // Its words as they are, not in tiles
        Type_004127b0 position(0, 0, 0);
        ((Class_0072c744 *)object)->FUN_004346e0(&position);
        DAT_0076cc74 = position.field_0;
        DAT_0076cc70 = position.field_2;
        DAT_0076cc6c = position.field_4;
    } else {
        DAT_0076cc74 = tile_x();
        DAT_0076cc70 = tile_y();
        DAT_0076cc6c = layer();
    }
    int x = DAT_0076cc74;
    let_go(object);
    return x;
}

int Class_00732688::FUN_004b7940()
{
    return DAT_0076cc70;
}

int Class_00732688::FUN_004b7970()
{
    return DAT_0076cc6c;
}

int Class_00732688::FUN_004b79a0()
{
    Class_0073d150 *object = 0;
    FUN_00549010(tile_x(), tile_y(), layer(), &object);
    if (object) {
        if (is_building(object)) {
            Class_0072c744 *building = (Class_0072c744 *)object;
            if (building->field_fc == 8 && building->field_114) {
                let_go(building);
                return 1;
            }
        }
        let_go(object);
    }
    return 0;
}

int Class_00732688::FUN_004b7ab0(int x, int y, int z)
{
    Class_0073d150 *object = 0;
    FUN_00549010(x, y, z, &object);
    if (object) {
        if (is_building(object)) {
            Class_0072c744 *building = (Class_0072c744 *)object;
            if (building->field_fc == 8 && building->field_114) {
                let_go(building);
                return 1;
            }
        }
        let_go(object);
    }
    return 0;
}

// Its script's events

void Class_00732688::FUN_004b7b80()
{
    FUN_00535960(0);
}

void Class_00732688::FUN_004b7b90(Class_0073d150 *weapon)
{
    FUN_00535980(1, FUN_004b57f0(weapon));
}

void Class_00732688::FUN_004b7bb0(Class_0073d150 *weapon)
{
    FUN_00535980(2, FUN_004b57f0(weapon));
}

int Class_00732688::FUN_004b7bd0(Class_0073d150 *weapon, Class_0073d150 *target)
{
    return FUN_005359a0(3, FUN_004b57f0(weapon), ADDRESS_WORD(target));
}

void Class_00732688::FUN_004b7c00(Class_0073d150 *weapon, int a)
{
    FUN_005359a0(4, FUN_004b57f0(weapon), a);
}

void Class_00732688::FUN_004b7c30(int a)
{
    FUN_00535980(5, a);
}

Class_00732c54 *Class_00732c54::FUN_004b7c50(unsigned flags)
{
    destruct_array(this, &vftable, (Class_0073d168 **)0);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// --- read and written ---------------------------------------------------------

// An object read, held, into a slot
static __forceinline void read_held(Class_0073d078 *stream, Class_0073d150 *&slot)
{
    let_go(slot);
    slot = 0;
    stream->FUN_006ef240(&slot);
}

int Class_00732688::FUN_004a6ff0(Class_0073d078 *stream)
{
    if (!FUN_005352b0(stream))
        return 0;
    read_value(stream, field_11c);
    read_value(stream, field_11d);
    read_value(stream, field_11e);
    read_value(stream, field_120);
    read_value(stream, field_128);
    read_value(stream, field_138);
    read_value(stream, field_130);
    read_value(stream, field_154);
    read_value(stream, field_155);
    read_value(stream, field_158);
    read_value(stream, field_15a);
    read_value(stream, field_15c);
    read_value(stream, field_15e);
    read_value(stream, field_160);
    read_value(stream, field_162);
    read_value(stream, field_164);
    read_value(stream, field_166);
    read_value(stream, field_168);
    read_value(stream, field_169);
    read_value(stream, field_16a);
    read_value(stream, field_16b);
    read_value(stream, field_16c);
    read_value(stream, field_16e);
    read_value(stream, field_170);
    read_value(stream, field_172);
    read_value(stream, field_173);
    read_value(stream, field_174);
    read_value(stream, field_175);
    read_value(stream, field_176);
    read_value(stream, field_177);
    read_value(stream, field_178);
    read_value(stream, field_179);
    read_held(stream, field_17c[0]);
    read_held(stream, field_17c[1]);
    read_held(stream, field_184[0]);
    read_held(stream, field_184[1]);
    read_value(stream, field_18c);
    read_value(stream, field_18e);
    read_value(stream, field_190);
    read_held(stream, (Class_0073d150 *&)field_194);
    return 1;
}

int Class_00732688::FUN_004a7400(Class_0073d078 *stream)
{
    if (!FUN_00535440(stream))
        return 0;
    write_value(stream, field_11c);
    write_value(stream, field_11d);
    write_value(stream, field_11e);
    write_value(stream, field_120);
    write_value(stream, field_128);
    write_value(stream, field_138);
    write_value(stream, field_130);
    write_value(stream, field_154);
    write_value(stream, field_155);
    write_value(stream, field_158);
    write_value(stream, field_15a);
    write_value(stream, field_15c);
    write_value(stream, field_15e);
    write_value(stream, field_160);
    write_value(stream, field_162);
    write_value(stream, field_164);
    write_value(stream, field_166);
    write_value(stream, field_168);
    write_value(stream, field_169);
    write_value(stream, field_16a);
    write_value(stream, field_16b);
    write_value(stream, field_16c);
    write_value(stream, field_16e);
    write_value(stream, field_170);
    write_value(stream, field_172);
    write_value(stream, field_173);
    write_value(stream, field_174);
    write_value(stream, field_175);
    write_value(stream, field_176);
    write_value(stream, field_177);
    write_value(stream, field_178);
    write_value(stream, field_179);
    stream->FUN_006ef0b0(field_17c[0]);
    stream->FUN_006ef0b0(field_17c[1]);
    stream->FUN_006ef0b0(field_184[0]);
    stream->FUN_006ef0b0(field_184[1]);
    write_value(stream, field_18c);
    write_value(stream, field_18e);
    write_value(stream, field_190);
    stream->FUN_006ef0b0(field_194);
    return 1;
}

// --- only in Lost Souls ----------------------------------------------------------

// Where LS_004b8410 found what it looked for (src/natives_unit.cpp)
extern "C" int LSDAT_0078de1c;          // x
extern "C" int LSDAT_0078de18;          // y
extern "C" int LSDAT_0078de14;          // the layer

int Class_00732688::LS_004b70a0()
{
    if (flies() && !(field_4 & 0xc0000))
        return 0;
    return 1;
}

int Class_00732688::LS_004b7150()
{
    return field_10[0x98 / 4] >> 8 & 1;
}

// Whether something it carries is a weapon with bit 0x100 of its +0x72
static __forceinline int is_marked(Class_00730aec *object)
{
    return (object->FUN_00404110() & 0x102) == 0x102
           && static_cast<Class_0072d8d4 *>(object)->field_72 & 0x100;
}

int Class_00732688::LS_004b78e0(int weapon)
{
    if (weapon < 0) {
        for (int i = 0; i < 4; i++) {
            Class_00730aec *held = FUN_005463a0(i);
            if (held) {
                if (is_marked(held))
                    return 1;
                held = held->FUN_005463a0(0);
                if (held && is_marked(held))
                    return 1;
            }
        }
    } else {
        Class_0072d8d4 *mount = FUN_004b5770(weapon);
        if (mount)
            return mount->field_72 & 0x100;
    }
    return 0;
}

Class_0073d150 *Class_00732688::FUN_004b6ce0()
{
    return FUN_0040de10();
}

int Class_00732688::LS_004b84b0()
{
    return LSDAT_0078de1c;
}

int Class_00732688::LS_004b84e0()
{
    return LSDAT_0078de18;
}

int Class_00732688::LS_004b8510()
{
    return LSDAT_0078de14;
}
