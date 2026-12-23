// What the mouse and the keys do in the map editor (0x6a56b0 to 0x6a5fe0,
// 0x6b22c0 to 0x6b27e0).
#include <windows.h>
#include "editor.h"
#include "points.h"
#include "params.h"
#include "marks.h"

extern "C" int __stdcall FUN_00443e00(WORD x, WORD y, WORD to_x, WORD to_y, int look);
extern "C" int __stdcall FUN_00444140(WORD x, WORD y, WORD to_x, WORD to_y, int look);

// One of the bits set in a word, by its number, at random: the set ones
// counted round, the first after so many
static __forceinline int random_bit(unsigned bits)
{
    int left = (land_random() & 15) + 1;
    unsigned bit = 1;
    int number = 0;
    for (;;) {
        if (bits & bit && --left == 0)
            return number;
        if (bit == 0x8000) {
            number = 0;
            bit = 1;
        } else {
            bit += bit;
            number++;
        }
    }
}

// The left button on a tile: what water has run over drawn again, and then
// what the mode puts there
void Class_0073cd9c::FUN_006a5fe0(int x, int y)
{
    field_110c = x;
    field_1110 = y;
    if (DAT_00a469c8.left < DAT_00a469c8.right && DAT_00a469c8.top < DAT_00a469c8.bottom) {
        FUN_006ab5f0(0);
        if (DAT_00a66a1c & 0x200) {
            if (!FUN_006c3d80(DAT_00a469c8, 1, 0x200))
                FUN_006bc570(DAT_00a469c8, 0xffff);
            field_8a4 = 0;
        } else
            FUN_006bc570(DAT_00a469c8, 0xffff);
        RECT none = {1000, 1000, 0, 0};
        DAT_00a469c8 = none;
    }
    int keys = field_1114;
    if (!keys || keys == 2 || DAT_00a66a24 || x < 0 || y < 0)
        return;
    if (field_8d8 && DAT_00a66a1c & 0x3400) {
        unsigned put = DAT_00a66a1c & 0x400;
        Type_004127b0 tile(x, y, !shown_surface());
        if (put && field_8b8 > 0 && field_8ec && is_kind(field_8ec, 0x10101)) {
            field_3c.FUN_0053ae20(x, y, !shown_surface());
            int entry;
            field_3c.FUN_0053b9d0(&entry, &tile, &field_8c0);
            field_3c.FUN_00539510(entry, 3);
        }
        FUN_006ad5f0(tile);
        return;
    }
    if (DAT_00a66a1c & 0x100 && DAT_00a66a1c & 0x10) {
        Class_0073a940 *level = DAT_00767abc;
        RECT tiles;
        tiles.left = x - (field_87c >> 1);
        tiles.top = y - (field_87c >> 1);
        tiles.right = tiles.left + field_87c;
        tiles.bottom = tiles.top + field_87c;
        if (tiles.left <= level->field_8.left)
            tiles.left = level->field_8.left;
        if (tiles.right >= level->field_8.right)
            tiles.right = level->field_8.right;
        if (tiles.top <= level->field_8.top)
            tiles.top = level->field_8.top;
        if (tiles.bottom >= level->field_8.bottom)
            tiles.bottom = level->field_8.bottom;
        FUN_006a9ee0(tiles, keys);
        FUN_006bc570(tiles, 2);
        return;
    }
    if (DAT_00a66a1c & 0x800 && field_8d8) {
        if (field_3c.FUN_0053ae20(x, y, !shown_surface())) {
            Type_004127b0 from(0, 0, 0), to(0, 0, 0);
            field_3c.FUN_0053ba90(&from, &to);
            const char *name = field_f98[field_1018];
            if (field_8b4 == 1)
                FUN_004432b0((BYTE)from.field_0, (BYTE)from.field_2, (BYTE)to.field_0,
                             (BYTE)to.field_2, DAT_00767ac0.FUN_004ba660(name));
            else
                FUN_004421a0((BYTE)from.field_0, (BYTE)from.field_2, (BYTE)to.field_0,
                             (BYTE)to.field_2, DAT_00767ac0.FUN_004ba660(name));
            if (field_8b4 == 1)
                field_3c.FUN_005393b0(1);
            else
                field_3c.FUN_00539310(1);
            field_874 = 1;
            field_8d8 = 0;
        }
        return;
    }
    if (DAT_00a66a1c & 0x80 && field_874) {
        if (field_3c.FUN_0053ae20(x, y, !shown_surface())) {
            // A tunnel dug from one tile to the other
            Type_004127b0 from(0, 0, 0), to(0, 0, 0);
            field_3c.FUN_0053ba90(&from, &to);
            if (!field_f84) {
                land_random();
                return;
            }
            int look = random_bit(field_f84) + field_f80 * 16;
            if (field_f88 <= 1)
                FUN_00444140((BYTE)from.field_0, (BYTE)from.field_2, (BYTE)to.field_0,
                             (BYTE)to.field_2, look);
            else
                FUN_00443e00((BYTE)from.field_0, (BYTE)from.field_2, (BYTE)to.field_0,
                             (BYTE)to.field_2, look);
            if (field_f88 > 1)
                field_3c.FUN_00539450(2);
            else
                field_3c.FUN_00539490(2);
            field_874 = 1;
            field_8d8 = 0;
        }
    }
}
