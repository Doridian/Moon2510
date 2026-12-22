// The bridges' pieces (Class_00733060, src/effects.h): each is chosen by the
// sides on which there's another, of the same height.
#include <windows.h>
#include "effects.h"
#include "position.h"
#include "array.h"
#include "lists.h"
#include "params.h"
#include "mapfind.h"
#include "vehicle.h"
#include "player.h"

extern "C" DWORD DAT_008dc8a0[256][256];        // by tile, y first: what's there
extern "C" WORD DAT_0078b094;                   // the player whose sight is shown, by bit
extern "C" const BYTE DAT_007464f4[4][7];       // a piece's sides, by its angle and number: bit 0
                                                // up, 1 right, 2 down, 3 left
extern "C" const int DAT_00732de4[16][5];       // the piece for sides, by the way it goes,
extern "C" const int DAT_00732f24[16][5];       // and its angle, in quarters

int Class_00733060::FUN_004c0040()
{
    DWORD bits = field_10[0x54 / 4];
    return bits & 0xa6 || bits & 0xb00;
}

void Class_00733060::FUN_004c0080(WORD players)
{
    field_58 |= players;
    if (DAT_0078b094 & players)
        FUN_00547ac0_s318(1);
}

void Class_00733060::FUN_004c0f20(BYTE direction)
{
    field_68 = direction;
}

// Whether there's a bridge at a tile at a height
static __forceinline int bridge_at(int x, int y, unsigned height)
{
    int found = 0;
    if ((DAT_008dc8a0[y][x] & 15) == 5) {
        Class_00733060 *bridge = 0;
        FUN_00549510(x, y, 0, (Class_0073d150 **)&bridge);
        if (bridge) {
            if (bridge->field_24.field_4 == height)
                found = 1;
            bridge->give_up();
        }
    }
    return found;
}

// The piece and the angle for one of the places a bridge is built through, by
// the four places before and after it, the way it goes and the bridges beside it
extern "C" void __stdcall FUN_004c00b0(Class_0072cd10 *places, int index, int way,
                                       unsigned height, int *piece, int *facing)
{
    BYTE sides = 0;
    int first = index - 4;
    if (first < 0)
        first = 0;
    int last = places->field_8 - 1;
    if (last >= index + 4)
        last = index + 4;
    int x = places->field_4[index].field_0;
    int y = places->field_4[index].field_2;
    for (int i = first; i <= last; i++)
        if (i != index) {
            if (!places->field_4[i].field_4)
                break;
            int across = x - places->field_4[i].field_0;
            int down = y - places->field_4[i].field_2;
            if (across == 0) {
                if (down == 1)
                    sides |= 1;
                else if (down == -1)
                    sides |= 4;
            }
            if (down == 0) {
                if (across == 1)
                    sides |= 8;
                else if (across == -1)
                    sides |= 2;
            }
        }
    switch (way) {
    case 0:
        sides |= 1;
        break;
    case 1:
        sides |= 4;
        break;
    case 2:
        sides |= 8;
        break;
    case 3:
        sides |= 2;
        break;
    }
    if (bridge_at(x, y - 1, height))
        sides |= 1;
    if (bridge_at(x, y + 1, height))
        sides |= 4;
    if (bridge_at(x - 1, y, height))
        sides |= 8;
    if (bridge_at(x + 1, y, height))
        sides |= 2;
    *piece = DAT_00732de4[sides][way];
    *facing = DAT_00732f24[sides][way] << 6;
}

// The bridge at a tile told that this one's beside it
static __forceinline void tell(Class_00733060 *bridge, int x, int y, int side)
{
    if ((DAT_008dc8a0[y][x] & 15) == 5) {
        Class_00733060 *beside = 0;
        FUN_00549510(x, y, 0, (Class_0073d150 **)&beside);
        if (beside && beside->field_24.field_4 == bridge->field_24.field_4)
            beside->FUN_004c0610(side);
        release(beside);
    }
}

void Class_00733060::FUN_004c0400()
{
    int y = high_byte(field_24.field_2);
    int x = high_byte(field_24.field_0);
    tell(this, x, y - 1, 1);
    tell(this, x, y + 1, 0);
    tell(this, x - 1, y, 3);
    tell(this, x + 1, y, 2);
}

void Class_00733060::FUN_004c0610(int side)
{
    int number = field_c & 0xffff;
    BYTE sides = DAT_007464f4[field_2a >> 6][number];
    BYTE now = sides;
    switch (side) {
    case 0:
        sides |= 1;
        break;
    case 1:
        sides |= 4;
        break;
    case 2:
        sides |= 8;
        break;
    case 3:
        sides |= 2;
        break;
    default:
        return;
    }
    if (sides == now)
        return;
    int piece = DAT_00732de4[sides][(signed char)field_68];
    int facing = DAT_00732f24[sides][(signed char)field_68] << 6;
    if (facing != field_2a)
        field_2a = facing;
    if (piece != number) {
        int entry = (field_c & 0xffff0000) + piece;
        const Type_00550230 *values = DAT_00767ac0.values(entry);
        if (!values)
            return;
        field_c = entry;
        field_10 = (DWORD *)values;
        Class_0073ae94 *mesh = FUN_005ef7a0(values[1].text);
        if (!mesh)
            return;
        if (field_14)
            field_14->FUN_005efa20();
        field_14 = mesh;
    }
}
