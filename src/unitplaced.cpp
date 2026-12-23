// A vehicle back on the tiles it had after it's read (slot 322), the ground
// lowered under what crosses it, and the title of a group of units.
#include <windows.h>
#include "vehicle.h"
#include "command.h"
#include "editor.h"
#include "effects.h"
#include "interface.h"
#include "level.h"
#include "levels.h"
#include "lists.h"
#include "mapfind.h"
#include "params.h"
#include "player.h"
#include "script.h"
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
        LS_00408f00(&number, DAT_00746510, field_158 + 1);
        out->append(number.field_0->field_c);
        number.release();
    }
}

// --- the ways between a bridge's tiles --------------------------------------

// A tile's word of the ways through it (DAT_008dc8a0): what stands on it, 5
// for a bridge, the ways up and left, and those across
enum { TO_UP = 0x10, TO_LEFT = 0x20, TO_UP_LEFT = 0x40, TO_UP_RIGHT = 0x80 };

static __forceinline int has_part(int x, int y)
{
    return (DAT_008dc8a0[y][x] & 15) == 5;
}

static __forceinline int same_height(Class_0073d150 *part, Class_00733060 *own)
{
    return part && ((Class_00733060 *)part)->field_24.field_4 == own->field_24.field_4;
}

// One way made or taken by whether there's a part as high beside
#define JOIN(at_x, at_y, way_x, way_y, way)                                                 \
    if (has_part(at_x, at_y) && (FUN_00549510(at_x, at_y, 0, &a), same_height(a, this)))    \
        DAT_008dc8a0[way_y][way_x] |= way;                                                  \
    else                                                                                    \
        DAT_008dc8a0[way_y][way_x] &= ~way;
// And one across, by the three around it: the one across, one across (x), one up or down
#define JOIN_ACROSS(to_x, to_y, first, second, b_x, b_y, c_x, c_y, way_x, way_y, way)       \
    if (has_part(to_x, to_y) && first && second) {                                          \
        FUN_00549510(to_x, to_y, 0, &a);                                                    \
        FUN_00549510(b_x, b_y, 0, &b);                                                      \
        FUN_00549510(c_x, c_y, 0, &c);                                                      \
        if (same_height(a, this) && same_height(b, this) && same_height(c, this))           \
            DAT_008dc8a0[way_y][way_x] |= way;                                              \
        else                                                                                \
            DAT_008dc8a0[way_y][way_x] &= ~way;                                             \
    } else                                                                                  \
        DAT_008dc8a0[way_y][way_x] &= ~way;

// Whether nothing of the kinds a bridge is stands on a tile
static __forceinline int is_open(int x, int y)
{
    return (DAT_008dc8a0[y][x] & 0x7000) != 0x4000 && (DAT_008dc8a0[y][x] & 15) != 5;
}

void Class_00733060::FUN_004c0710()
{
    Class_0073d150 *a = 0;
    Class_0073d150 *b = 0;
    Class_0073d150 *c = 0;
    int x = field_24.tile_x();
    int y = field_24.tile_y();
    JOIN(x, y - 1, x, y, TO_UP)
    JOIN(x + 1, y, x + 1, y, TO_LEFT)
    JOIN(x, y + 1, x, y + 1, TO_UP)
    JOIN(x - 1, y, x, y, TO_LEFT)
    JOIN_ACROSS(x - 1, y - 1, has_part(x - 1, y), has_part(x, y - 1),
                x - 1, y, x, y - 1, x, y, TO_UP_LEFT)
    JOIN_ACROSS(x + 1, y - 1, has_part(x, y - 1), has_part(x + 1, y),
                x, y - 1, x + 1, y, x, y, TO_UP_RIGHT)
    JOIN_ACROSS(x - 1, y + 1, has_part(x - 1, y), has_part(x, y + 1),
                x - 1, y, x, y + 1, x - 1, y + 1, TO_UP_RIGHT)
    JOIN_ACROSS(x + 1, y + 1, has_part(x + 1, y), has_part(x, y + 1),
                x + 1, y, x, y + 1, x + 1, y + 1, TO_UP_LEFT)
    if (is_open(x, y - 1) && is_open(x - 1, y))
        DAT_008dc8a0[y][x - 1] &= ~TO_UP_RIGHT;
    if (is_open(x + 1, y) && is_open(x, y - 1))
        DAT_008dc8a0[y][x + 1] &= ~TO_UP_LEFT;
    if (is_open(x, y + 1) && is_open(x + 1, y))
        DAT_008dc8a0[y + 1][x] &= ~TO_UP_RIGHT;
    if (is_open(x - 1, y) && is_open(x, y + 1))
        DAT_008dc8a0[y + 1][x] &= ~TO_UP_LEFT;
    if (field_68 != 0xff) {
        switch ((signed char)field_68) {
        case 0:
            DAT_008dc8a0[y][x] |= TO_UP;
            break;
        case 1:
            DAT_008dc8a0[y + 1][x] |= TO_UP;
            break;
        case 2:
            DAT_008dc8a0[y][x] |= TO_LEFT;
            break;
        case 3:
            DAT_008dc8a0[y][x + 1] |= TO_LEFT;
            break;
        }
    }
    let_go(c);
    let_go(b);
    let_go(a);
}

// --- a group's commands -----------------------------------------------------

extern "C" const WCHAR LSDAT_0077ae2c[];     // no text

static __forceinline int has(Type_006ce670 *script, int slot)
{
    return script->field_8.field_0->field_84.field_4[slot].field_0 != 0;
}

void Class_00733594::FUN_004c2f90(Class_00731024 *commands)
{
    if (!field_f4)
        return;
    for (int i = 5; i <= 0x8a; i++) {
        const WCHAR *name = has(field_f4, i)
            ? field_f4->field_8.field_0->FUN_006cfa00(i, field_f4->variables()) : LSDAT_0077ae2c;
        if (!name || !*name)
            continue;
        const WCHAR *second = has(field_f4, i) ? field_f4->field_8.field_0->FUN_006cfb20(i) : LSDAT_0077ae2c;
        const WCHAR *description = has(field_f4, i) ? field_f4->field_8.field_0->FUN_006cfb60(i)
                                                    : LSDAT_0077ae2c;
        int d = has(field_f4, i) ? field_f4->field_8.field_0->FUN_006cfbd0(i) & 1 : 0;
        int c = has(field_f4, i) ? field_f4->field_8.field_0->FUN_006cfbd0(i) & 2 : 0;
        int key = has(field_f4, i) ? field_f4->field_8.field_0->FUN_006cfba0(i) : 0;
        Type_0047ae00 made;
        commands->FUN_00477e30(*made.set(i, 0, key, name, second, description, c, d));
    }
}
