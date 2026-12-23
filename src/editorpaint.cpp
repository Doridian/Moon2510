// The map editor's painting of the ground's kinds (0x6a9ee0, 0x6b51c0).
#include <windows.h>
#include "editor.h"

extern "C" int __stdcall FUN_006abbd0(const int *corners);

// The four corners of a cell, as 0x562620 takes them: round it, from its first
static __forceinline void corners_of(int *corners, int x, int y)
{
    corners[0] = kind_at(x, y);
    corners[1] = kind_at(x + 1, y);
    corners[2] = kind_at(x + 1, y + 1);
    corners[3] = kind_at(x, y + 1);
}

// The kinds of some cells' corners that are to be painted over made another;
// 0x562620 says what each becomes, where no tile has them
static __forceinline void paint(int left, int top, int right, int bottom, int kind)
{
    for (int y = top; y < bottom; y++)
        for (int x = left; x < right; x++) {
            int corners[4];
            WORD tiles[16];
            corners_of(corners, x, y);
            for (int i = 0; i < 4; i++)
                if (DAT_00753b60[corners[i]])
                    corners[i] = kind;
            FUN_00562620(corners, 0, tiles, 0);
            set_kind(x, y, corners[0]);
            set_kind(x + 1, y, corners[1]);
            set_kind(x + 1, y + 1, corners[2]);
            set_kind(x, y + 1, corners[3]);
        }
}

// A corner of what was painted made its old kind again, if no tile has the
// four kinds of the cell beyond it
static __forceinline void mend(int cell_x, int cell_y, int x, int y, int before)
{
    int corners[4];
    WORD tiles[16];
    corners_of(corners, cell_x, cell_y);
    if (!FUN_00562620(corners, 0, tiles, 0))
        set_kind(x, y, before);
}

// A tile within the brush, at random
static __forceinline int within(int size)
{
    return (int)((float)(size + 1) * land_random() * 3.0518509e-05f);
}

// Some tiles painted: with the left button (keys' bit 0) the kind chosen, with
// the right one sand (3). With the state's bit 0x10 it's the second layer of a
// point's ground, and with DAT_00a66a28 set one point alone
void Class_0073cd9c::FUN_006a9ee0(RECT tiles, int keys)
{
    Class_0073a940 *level = DAT_00767abc;
    if (tiles.right >= level->field_8.right - 1)
        tiles.right = level->field_8.right - 1;
    if (tiles.bottom >= level->field_8.bottom - 1)
        tiles.bottom = level->field_8.bottom - 1;
    if (DAT_00a66a1c & 0x10) {
        if (keys & 1) {
            int x = 0, y = 0;
            if (field_8b0 > 1) {
                x = within(field_8b0);
                y = within(field_8b0);
            }
            x += tiles.left;
            y += tiles.top;
            if (x < tiles.right && y < tiles.bottom)
                FUN_006acc90(-1, 1, x, y);
        } else if (keys & 2) {
            if (DAT_00a66a28) {
                FUN_006acc90(-1, 0, tiles.left, tiles.top);
                return;
            }
            for (int y = tiles.top; y < tiles.bottom; y++)
                for (int x = tiles.left; x < tiles.right; x++)
                    FUN_006acc90(-1, 0, x, y);
        }
    } else {
        int before[4];                  // the corners of it all, as they were
        if (keys & 3) {
            int kind = keys & 1 ? field_878 : 3;
            if (DAT_00a66a28) {
                FUN_006acc90(kind, 0, tiles.left, tiles.top);
                return;
            }
            before[0] = kind_at(tiles.left, tiles.top);
            before[1] = kind_at(tiles.right, tiles.top);
            before[2] = kind_at(tiles.right, tiles.bottom);
            before[3] = kind_at(tiles.left, tiles.bottom);
            paint(tiles.left, tiles.top, tiles.right, tiles.bottom, kind);
        }
        if (tiles.left > level->field_8.left && tiles.top > level->field_8.top)
            mend(tiles.left - 1, tiles.top - 1, tiles.left, tiles.top, before[0]);
        if (tiles.right + 1 < level->field_8.right && tiles.top > level->field_8.top)
            mend(tiles.right, tiles.top - 1, tiles.right, tiles.top, before[1]);
        if (tiles.right + 1 < level->field_8.right && tiles.bottom + 1 < level->field_8.bottom)
            mend(tiles.right, tiles.bottom, tiles.right, tiles.bottom, before[2]);
        if (tiles.left > level->field_8.left && tiles.bottom + 1 < level->field_8.bottom)
            mend(tiles.left - 1, tiles.bottom, tiles.left, tiles.bottom, before[3]);
    }
    if (keys) {
        level = DAT_00767abc;
        RECT round;
        round.left = tiles.left - 1;
        round.top = tiles.top - 1;
        round.right = tiles.right + 1;
        round.bottom = tiles.bottom + 1;
        if (round.left <= level->field_8.left)
            round.left = level->field_8.left;
        if (round.right >= level->field_8.right)
            round.right = level->field_8.right;
        if (round.top <= level->field_8.top)
            round.top = level->field_8.top;
        if (round.bottom >= level->field_8.bottom)
            round.bottom = level->field_8.bottom;
        FUN_006bc570(round, 1);
    }
}

// Every cell of the level painted, the kinds that are to be painted over
void Class_0073cd9c::FUN_006b51c0()
{
    Class_0073a940 *level = DAT_00767abc;
    for (int y = level->field_8.top; y < level->field_8.bottom - 1; y++)
        for (int x = level->field_8.left; x < level->field_8.right - 1; x++) {
            int corners[4];
            WORD tiles[16];
            corners_of(corners, x, y);
            for (int i = 0; i < 4; i++)
                if (DAT_00753b60[corners[i]])
                    corners[i] = field_878;
            int count = FUN_00562620(corners, 0, tiles, 0);
            set_kind(x, y, corners[0]);
            set_kind(x + 1, y, corners[1]);
            set_kind(x + 1, y + 1, corners[2]);
            set_kind(x, y + 1, corners[3]);
            // One of the tiles that have them, at random
            DAT_0091c8b8[y][x]
                = tiles[-(int)((land_random() - 1) * count * -3.0518509e-05f)];
            DAT_008dc8a0[y][x] = DAT_008dc8a0[y][x] & ~15 | FUN_006abbd0(corners);
            tell_map(1, x, y, 0);
        }
    FUN_006bc570(level->field_8, 0x29);
}
