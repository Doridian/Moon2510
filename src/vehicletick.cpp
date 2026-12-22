// A tick of a vehicle's action (Class_00732688, src/vehicle.h), by its state:
// the step it's in, the next one, a turn, and the wait at a building.
#include <windows.h>
#include "vehicle.h"
#include "building.h"
#include "level.h"
#include "lists.h"
#include "mapview.h"
#include "player.h"

// The kind 2's frames, eight of its parameters +0x178 each: the most of it
// that each but the last goes with
extern "C" const BYTE DAT_00745df4[4];

// A vehicle's roll as it isn't turning: a step back to level
static __forceinline void level_out(signed char &roll)
{
    if (roll > 0)
        roll--;
    else if (roll < 0)
        roll++;
}

// Whether the grid's cell has another vehicle in the air at its tile that
// goes on to the same heights: what it holds there is the other's too
__forceinline int Class_00732688::shares_air()
{
    Class_00733c70 **cell = &DAT_009cc8b8[(field_28.field_2 >> 10) * GRID_WIDTH + (field_28.field_0 >> 10)];
    int i = -1;
    int shared = 0;
    while (List<Inline>::next_live(*cell, i)) {
        Class_00732688 *other = (Class_00732688 *)(*cell)->field_4[i];
        if (other)
            ++other->field_8;
        if ((other->FUN_00404110() & 0xc00101) == 0xc00101 && other->flies()
            && !((other->field_28.field_0 ^ field_28.field_0) & ~0xff)
            && !((other->field_28.field_2 ^ field_28.field_2) & ~0xff)
            && !((other->field_28.field_4 ^ field_28.field_4) & ~0x1fff)
            && (other->field_138 & 15) == (field_138 & 15)
            && (other->field_138 & 0xf0) == (field_138 & 0xf0)) {
            shared = 1;
            let_go(other);
            break;
        }
        let_go(other);
    }
    return shared;
}

// The vehicle gone, after a fault: out of its list and its part's, not live
// any more, and what it held of its tile, or of the air on its way, given
// back unless another stands or flies there
__forceinline void Class_00732688::drop()
{
    field_4 &= ~6;
    if (FUN_0040def0())
        FUN_0040def0()->FUN_004c4150(this);
    if (FUN_00477690())
        FUN_00477690()->FUN_004cb810(this, 0);
    FUN_0054c140();
    ++field_8;
    FUN_00561ad0(this, -1, -1);
    if (flies()) {
        if (!shares_air()) {
            if (flies() && field_138) {
                if (field_138 <= 15) {
                    int x = tile_x();
                    int y = tile_y();
                    FUN_004b22f0(0, x, y, top_half(x, y), (int)(field_138 & 15) - 1, 1);
                } else {
                    int y = tile_y();
                    int x = tile_x();
                    unsigned __int64 rest = field_138 >> 8;
                    int shift = 0;
                    for (int bits = 8; rest; bits += 8) {
                        step(x, y, (int)((unsigned __int64)field_128 >> shift) & 7);
                        FUN_004b22f0(0, x, y, (int)(rest & 15) - 1,
                                     (int)(field_138 >> (bits + 4) & 15) - 1, 1);
                        shift += 3;
                        rest = field_138 >> (bits + 8);
                    }
                    field_138 &= 0xff;
                    FUN_004b22f0(0, tile_x(), tile_y(), (int)(field_138 & 15) - 1,
                                 (int)(field_138 >> 4 & 15) - 1, 1);
                }
            } else {
                FUN_00547380(0, tile_x(), tile_y(), layer(), 1);
            }
        }
    } else {
        Class_0073d150 *other = 0;
        FUN_00548d30(tile_x(), tile_y(), layer(), &other);
        if (!other)
            set_occupant(tile_x(), tile_y(), layer(), 0);
        let_go(other);
    }
    give_up();
}

// 1 while it does something: a fault (its own data, or what it stands on
// gone) ends the vehicle and not the game
int Class_00732688::FUN_004a7ef0()
{
    __try {
        FUN_004a7da0_s368();
        if ((BYTE)(field_10[38] & 7) == 3 && (IsMoving() || field_138))
            field_2e += 2;
        if ((BYTE)(field_10[38] & 7) == 2) {
            field_179 += field_178 / 6;
            int frame;
            for (frame = 3; frame > 0; frame--)
                if (field_178 > DAT_00745df4[frame - 1])
                    break;
            field_3c[1] = frame * 8;
        }
        if ((BYTE)(field_10[38] & 7) == 4)
            field_3c[1] ^= 16;
        if (field_f8 != 2 && field_f8 != 3) {
            if (flies()) {
                level_out(field_175);
                if ((BYTE)(field_10[38] & 7) != 3 && field_138 > 15)
                    field_30 = field_175;
            }
            if (field_10[20] == 2) {
                level_out(field_175);
                field_30 = field_175;
            }
            if ((BYTE)(field_10[38] & 7) == 2 && field_178 > field_16b)
                field_178--;
        }
        if (Class_0073619c::FUN_00535c00())
            return 1;
        switch (field_f8) {
        case 2:                         // moves
        case 3:
            if (!flies()) {
                if (FUN_004a9330())
                    return 1;
                FUN_004a96c0();
            } else if ((field_10[38] & 0x38) == 0x18 || (field_10[38] & 0x38) == 0x20) {
                if (FUN_004acf50())
                    return 1;
                FUN_004ad420();
            } else {
                if (FUN_004b1e30())
                    return 1;
            }
            if (field_4 & 0x20000)
                return 1;
            if (field_4 & 0x1000) {
                FUN_00535bb0(field_f8);
                return 1;
            }
            FUN_00535bb0(0);
            return 1;
        case 4:                         // turns; into a building from state 4
        case 5:
            if (FUN_004a90d0())
                return 1;
            if (flies())
                field_4 &= ~0x200000;
            if (field_f8 == 4) {
                field_18e = 20;
                FUN_00535bb0(6);
                return 1;
            }
            FUN_00536610(1);
            FUN_00535bb0(0);
            return 1;
        case 6:                         // waits for the building to be there
            if (field_18e > 0) {
                field_18e--;
                FUN_00535bb0(6);
                return 1;
            } else {
                Class_0073d150 *object = 0;
                FUN_00549010(tile_x(), tile_y(), layer(), &object);
                if (object && (object->FUN_00404110() & 0x10101) == 0x10101
                    && ((Class_0072c744 *)object)->field_fc == 8) {
                    if (((Class_0072c744 *)object)->field_114) {
                        ((Class_0072c744 *)object)->FUN_00433760(this);
                        FUN_00536610(1);
                        FUN_00535bb0(0);
                    } else {
                        field_18e = 20;
                        FUN_00535bb0(6);
                    }
                } else {
                    FUN_00536610(1);
                    FUN_00535bb0(0);
                }
                let_go(object);
                return 1;
            }
        case 7:
            FUN_00536610(1);
            FUN_00535bb0(0);
            return 1;
        }
        return 0;
    } __except (1) {
        drop();
    }
    return 1;
}
