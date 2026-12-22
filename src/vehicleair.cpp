// A vehicle put in the air to fall to the ground, its rotor, and the last
// few of its functions about where it's sent (Class_00732688,
// src/vehicle.h).
#include <windows.h>
#include <string.h>
#include "vehicle.h"
#include "building.h"
#include "player.h"
#include "editor.h"
#include "mapfind.h"
#include "region.h"
#include "lists.h"
#include "arrays.h"

extern "C" const BYTE DAT_00745df4[3];      // how fast a rotor turns for each of its pictures
extern "C" const BYTE LSDAT_00764809;       // and at once

extern "C" int __cdecl FUN_0071e4c5(void (__cdecl *function)());   // the C runtime's atexit
// The buildings 0x4b2fc0 looks through, kept between its calls
extern "C" Class_0072bcd4 DAT_0076cbd0;
extern "C" BYTE DAT_0076cbe4;               // bit 0 once it's made

// What's in the air over a tile at a height, in 64ths of a level's
extern "C" void __stdcall FUN_00549c30(int x, int y, int height, Class_0073d150 **out);

int Class_00732688::LS_004b2800()
{
    return field_160 != 0;
}

void Class_00732688::LS_004b2930(int x, int y, int size)
{
    int left = 8;
    int ways = 0;
    unsigned __int64 route = field_138 >> 8;
    while (route) {
        step(x, y, (int)((unsigned __int64)field_128 >> ways) & 7);
        FUN_004b22f0(0, x, y, ((int)route & 15) - 1, ((int)(field_138 >> (left + 4)) & 15) - 1,
                     size);
        ways += 3;
        left += 8;
        route = field_138 >> left;
    }
    field_138 &= 0xff;
}

void Class_00732688::LS_004b3bc0(Type_004127b0 *position, BYTE *facing)
{
    field_4 |= 0x8000000;
    FUN_00477700(position, facing, 1);
    int way = 0;
    while (DAT_0073a8b8[way].field_2 != field_2a)
        ++way;
    field_128 = way;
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
    field_11c = position->tile_x();
    field_11d = position->tile_y();
    field_11e = field_24.field_4 & 0xe000 ? 0xffff : 0xfffd;
    field_156 = 0;
    field_170 = 0;
    field_158 = 0;
    field_15a = 0;
    field_15c = 0;
    FUN_00536610(1);
    if (field_140.field_4) {
        Type_0063b4f0 *region = field_140.field_4;
        for (int count = field_140.field_8; count; count--, region++)
            region->~Type_0063b4f0();
        FUN_0071e2bc(field_140.field_4);
        field_140.field_4 = 0;
    }
    field_140.field_8 = field_140.field_c = 0;
    field_160 = 0;                      // how fast it falls, from now on
    field_166 = field_24.field_4;       // and from what height
}

int Class_00732688::LS_004b3d40()
{
    if (!(field_4 & 0x8000000))
        return 1;
    unsigned speed = field_160 * 7;
    unsigned at = field_24.field_4;
    int layer = field_24.field_4 >> 13;
    int y = tile_y();
    int x = tile_x();
    int bottom;
    if (1 << ground(DAT_008dc8a0[y][x], layer) & DAT_0073a894) {
        int water = DAT_008180a0[y][x] & 0x1fff;
        bottom = DAT_0095c8b8[layer][y][x];
        if (bottom < water)
            bottom = water;
    } else {
        bottom = DAT_0095c8b8[layer][y][x];
    }
    int height = at - speed;
    if (height < bottom) {
        // down: a blow to what it lands on, and its end
        Class_00730aec *under = 0;
        FUN_00548d30(x, y, layer, (Class_0073d150 **)&under);
        if (under)
            ((Class_007372b8 *)under)->FUN_0054a1c0(&under->field_24, 0, FUN_005463b0_s49(), 3);
        FUN_0054a1c0(&field_24, 0, 0x7fff, 3);
        release(under);
        return 0;
    }
    field_160++;
    Type_004127b0 position(field_24.field_0, field_24.field_2, height);
    FUN_00477700(&position, &field_2a, 3);
    if (field_160 > 6 && DAT_007e80a0[y][x] & 0x7fff) {
        // the flying ones it falls through, by the levels it has passed
        int from = (field_24.field_4 - (DAT_007c00a0[y][x] & 0xfff) * 2) / 64;
        if (from > 14)
            from = 14;
        int to = ((int)speed >> 6) + from;
        if (to >= 15)
            to = 15;
        int level = 0;
        for (; to >= from; to--, level++) {
            Class_00730aec *under = 0;
            FUN_00549c30(x, y, level, (Class_0073d150 **)&under);
            if (under) {
                if (under->field_24.field_4 < field_166) {
                    ((Class_007372b8 *)under)->FUN_0054a1c0(&under->field_24, 0, 0x7fff, 3);
                    FUN_0054a1c0(&field_24, 0, 0x7fff, 3);
                    release(under);
                    return 0;
                }
                under->give_up();
            }
        }
    }
    return 0;
}

void Class_00732688::LS_004b4030()
{
    if ((BYTE)(field_10[38] & 7) == 2)
        field_178 = LSDAT_00764809;
}

void Class_00732688::LS_004b4050()
{
    if ((BYTE)(field_10[38] & 7) == 2) {
        field_179 += field_178 / 6;
        int frame;
        for (frame = 3; frame > 0; frame--)
            if (field_178 > DAT_00745df4[frame - 1])
                break;
        field_34[1] = frame * 8;
    }
}

void Class_00732688::FUN_004a8fc0(BYTE angle, WORD height)
{
    if (flies()) {
        FUN_004b2800(-1, -1, 1, angle, 0xff, -1);
        field_120 = height;
        field_4 |= 0x200000;
    } else {
        FUN_004b2800(-1, -1, -1, angle, 0xff, -1);
        if (field_4 & 0x1000)
            return;
        if (!flies()) {
            FUN_004a96c0();
            return;
        }
    }
    FUN_004ad420();
}

void Class_00732688::FUN_004a9070(BYTE angle)
{
    FUN_004b2800(-1, -1, -1, angle, 0xff, -1);
    if (!(field_4 & 0x1000)) {
        if (!flies())
            FUN_004a96c0();
        else
            FUN_004ad420();
    }
}

void __cdecl FUN_004b3210()
{
    set_vftable(&DAT_0076cbd0, &Class_0072bce4::vftable);
    if (DAT_0076cbd0.field_4) {
        Class_0073d150 **gone = DAT_0076cbd0.field_4;
        for (int count = DAT_0076cbd0.field_8; count; count--, gone++)
            let_go(*gone);
        FUN_0071e2bc(DAT_0076cbd0.field_4);
        DAT_0076cbd0.field_4 = 0;
    }
    set_vftable(&DAT_0076cbd0, &Class_0072b394::vftable);
}

// Whether a vehicle was sent to a position's tile
static __forceinline int sent_to(Class_00732688 *vehicle, const Type_004127b0 &position)
{
    return position.field_0 >> 8 == vehicle->field_11c
        && position.field_2 >> 8 == vehicle->field_11d
        && (vehicle->flies() || position.field_4 >> 13 == ((BYTE)vehicle->field_11e >> 1 & 1));
}

void Class_00732688::FUN_004b2fc0(Class_0072b6fc *building, const Type_004127b0 *position)
{
    Type_004127b0 at(0, 0, 0);
    int facing;
    if (!(DAT_0076cbe4 & 1)) {
        DAT_0076cbe4 |= 1;
        DAT_0076cbd0.field_4 = 0;
        DAT_0076cbd0.field_10 = 0;
        DAT_0076cbd0.field_c = 0;
        DAT_0076cbd0.field_8 = 0;
        set_vftable(&DAT_0076cbd0, &Class_0072bcd4::vftable);
        FUN_0071e4c5(FUN_004b3210);
    }
    if (DAT_0076cbd0.field_8 > 0) {
        Class_0073d150 **gone = DAT_0076cbd0.field_4;
        for (int count = DAT_0076cbd0.field_8; count; count--, gone++)
            FUN_00497010(gone);
        DAT_0076cbd0.field_8 = 0;
    }
    building->FUN_00410c40(&at, &facing);
    int found = sent_to(this, at);
    if (!found) {
        ((Class_0072c744 *)building)->FUN_00430d10(&DAT_0076cbd0);
        for (int i = 0; i < DAT_0076cbd0.field_8; i++) {
            ((Class_0072b6fc *)DAT_0076cbd0.field_4[i])->FUN_00410c40(&at, &facing);
            if (sent_to(this, at)) {
                found = 1;
                break;
            }
        }
    }
    if (found) {
        int layer = position->field_4 >> 13;
        field_11d = position->field_2 >> 8;
        field_11c = position->field_0 >> 8;
        if (!flies())
            field_11e = layer ? 0xffff : 0xfffd;
        else
            field_11e = 0xffff;
    }
    if (DAT_0076cbd0.field_8 > 0) {
        Class_0073d150 **gone = DAT_0076cbd0.field_4;
        for (int count = DAT_0076cbd0.field_8; count; count--, gone++)
            let_go(*gone);
        DAT_0076cbd0.field_8 = 0;
    }
}
