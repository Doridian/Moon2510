// A vehicle back on the tiles it had after it's read (slot 322), the ground
// lowered under what crosses it, and the title of a group of units.
#include <windows.h>
#include "vehicle.h"
#include "editor.h"
#include "level.h"
#include "levels.h"
#include "params.h"
#include "player.h"
#include "string.h"
#include "unit.h"

extern "C" const char DAT_007457f0[];       // what the entries' names have before them as keys
extern "C" const WCHAR DAT_00746510[];      // a number's form after a title

// The heights at its tiles taken, those of its route's first two steps
__forceinline void Class_00732688::take_route(int x, int y)
{
    int step_at = 0;
    for (int left = 0; left < 0x10; left += 8) {
        if (!(field_138 & 0xff << left))
            break;
        FUN_004b22f0(1, x, y, ((int)(field_138 >> left) & 15) - 1,
                     ((int)(field_138 >> (left + 4)) & 15) - 1, 1);
        step(x, y, (int)((unsigned __int64)field_128 >> step_at) & 7);
        step_at += 3;
    }
}

// How many steps its route has, when it's cut to the first two
__forceinline int Class_00732688::cut_route()
{
    field_138 &= 0xffff;
    int count = 0;
    for (int left = 0; left < 0x38; left += 8) {
        if (!(field_138 & 0xff << left))
            break;
        count++;
    }
    return count;
}

void Class_00732688::FUN_004a7810()
{
    FUN_00535630();
    if (FUN_00468ec0())
        FUN_00477690()->FUN_004cb670(this, 0, 0);
    if (field_4 & 4 && !(field_4 & 0x8000000)) {
        int x = tile_x();
        int y = tile_y();
        int place = layer();
        FUN_00547ad0(flies() ? 0x20 : 0x10, x, y, place, 1);
        if (!(field_4 & 0x20000) || (BYTE)occupant(x, y, place) != 4) {
            int count;
            if (flies() && !(field_4 & 0x20000) && !(field_4 & 0xc0000)) {
                if (field_138 < 0x10)
                    // the order of these four is the game's
                    FUN_004b22f0(1, top_half(x, y),
                                 ((int)field_138 & 15) - 1, x, y, 1);
                else
                    take_route(x, y);
                count = cut_route();
            } else {
                FUN_00547380(IsMoving() ? 1 : ((field_4 & 0x1800000) != 0) + 2, x, y, place, 1);
                if (field_4 & 0x2000 && (!flies() || field_4 & 0x20000)) {
                    int next_x = x;
                    int next_y = y;
                    step(next_x, next_y, (int)field_128 & 7);
                    if (!(field_4 & 0x20000) || (BYTE)occupant(next_x, next_y, place) != 4)
                        FUN_00547380(1, next_x, next_y, place, 0);
                }
                if (field_4 & 0x2000 && flies() && !(field_4 & 0x20000))
                    take_route(x, y);
                count = cut_route();
            }
            field_156 = 0;
            if (count == 2) {
                field_128 = field_128 & 0x3f | (__int64)0xc000000 << 32;
            } else {
                field_128 = field_128 & 7 | (__int64)0x4000000 << 32;
                field_130 = field_130 & 7 | (__int64)0x4000000 << 32;
            }
            return;
        }
    }
    field_156 = 0;
}

// --- the ground -------------------------------------------------------------

// At a corner of a tile no higher than a little below what crosses it
static __forceinline void lower(int x, int y, int height)
{
    if (height < DAT_0099c8b8[y][x] + 10) {
        DAT_0099c8b8[y][x] = (WORD)height - 20;
        tell_map(2, x, y, 0);
    }
}

// The two of a side (0 to 3) of a tile, or its four for -1
extern "C" void __stdcall FUN_004c0f30(int x, int y, int height, int side)
{
    switch (side) {
    case 0:
        lower(x, y + 1, height);
        lower(x + 1, y + 1, height);
        break;
    case 1:
        lower(x, y, height);
        lower(x + 1, y, height);
        break;
    case 2:
        lower(x + 1, y, height);
        lower(x + 1, y + 1, height);
        break;
    case 3:
        lower(x, y, height);
        lower(x, y + 1, height);
        break;
    case -1:
        lower(x, y, height);
        lower(x + 1, y, height);
        lower(x, y + 1, height);
        lower(x + 1, y + 1, height);
        break;
    }
}

// --- a group's title --------------------------------------------------------

static __forceinline void empty_text(LSType_00715ff0 &to)
{
    LSType_00715ff0 empty;
    empty.init();
    share(to, empty);
    empty.release();
}

void Class_00733594::FUN_004c15a0(LSType_00715ff0 *out)
{
    if ((int)(field_c & 0xffff) < DAT_00767ac0.field_4.field_4[(int)field_c >> 16].field_c) {
        Type_006fe590 key;
        key.make(DAT_007457f0);
        key.append(DAT_00767ac0.entry_by_id(field_c)->field_4);
        if (!look_up_text(out, key.field_0->field_c))
            empty_text(*out);
        key.release();
    } else {
        empty_text(*out);
    }
    if (field_158 > 0) {
        LSType_00715ff0 number;
        number.init();
        FUN_00408c50(&number, DAT_00746510, field_158 + 1);
        out->append(number.field_0->field_c);
        number.release();
    }
}
