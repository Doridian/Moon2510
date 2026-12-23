// A wall or a bridge being built (src/site.h)
#include <windows.h>
#include "site.h"
#include "building.h"
#include "lists.h"
#include "objects.h"
#include "player.h"
#include "serial.h"

// Of its entry's value 0x54 (src/scenery.cpp's)
enum {
    WALL = 2,
    BRIDGE = 0x100
};

extern "C" Class_0073a940 *DAT_00767abc;        // the current level
extern "C" WORD DAT_0099c8b8[256][256];         // the ground's height,
extern "C" WORD DAT_0095c8b8[2][256][256];      // by layer that of what's on it

// The player's part it's of, read and written
extern "C" int __stdcall FUN_00477350(Class_0073d078 *stream, Class_00733b90 **part);
extern "C" int __stdcall FUN_004773e0(Class_0073d078 *stream, Class_00733b90 *part);

extern "C" void __stdcall FUN_0054a2d0(unsigned bits, unsigned __int64 *rows);
extern "C" void __stdcall FUN_0054a320(unsigned __int64 bits, int x, int y, RECT *edges);

// --- made, saved ------------------------------------------------------------

Class_0072cdc4 *Class_0072cdc4::FUN_00439470()
{
    FUN_004bdae0();
    field_70 = 0;
    field_6c = 0;
    field_74 = 0;
    set_vftable(this, &vftable);
    return this;
}

Class_0072cdc4 *Class_0072cdc4::FUN_00439490(unsigned flags)
{
    set_vftable(this, &vftable);
    if (field_70)
        field_70->give_up();
    FUN_004bdb30();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0072cdc4::FUN_004394f0(Class_0073d078 *stream)
{
    if (!FUN_004bdb40(stream))
        return 0;
    if (!FUN_00477350(stream, &field_6c))
        return 0;
    read_object(stream, field_70);
    read_value(stream, field_74);
    read_value(stream, field_78);
    read_value(stream, field_7c);
    read_value(stream, field_80);
    read_value(stream, field_84);
    read_value(stream, field_88);
    read_value(stream, field_8c);
    read_value(stream, field_90);
    read_value(stream, field_94);
    read_value(stream, field_98);
    return 1;
}

int Class_0072cdc4::FUN_00439630(Class_0073d078 *stream)
{
    if (!FUN_004bdb80(stream))
        return 0;
    if (!FUN_004773e0(stream, field_6c))
        return 0;
    stream->FUN_006ef0b0(field_70);
    write_value(stream, field_74);
    write_value(stream, field_78);
    write_value(stream, field_7c);
    write_value(stream, field_80);
    write_value(stream, field_84);
    write_value(stream, field_88);
    write_value(stream, field_8c);
    write_value(stream, field_90);
    write_value(stream, field_94);
    write_value(stream, field_98);
    return 1;
}

void Class_0072cdc4::FUN_00439770()
{
    Class_00730aec::FUN_004a7da0();
    clear(field_70, 0);
}

// --- on the map -------------------------------------------------------------

int Class_0072cdc4::FUN_004397c0(int x, int y, unsigned layer, int facing, int a)
{
    FUN_005466c0(x, y, layer, facing, a);
    if (!(field_10[0x54 / 4] & BRIDGE)) {
        if (layer == 0)
            field_24.field_4 = (layer << 13) + DAT_0099c8b8[y][x];
        else
            field_24.field_4 = (layer << 13) + 0x800;
    } else {
        field_24.field_4 = field_94;
    }
    if (a & 1)
        FUN_00547380(4, -1, -1, -1, -1);
    if (field_10[0x54 / 4] & WALL)
        FUN_004bf850();
    return 1;
}

// The height of a cell of a mesh's footprint, turned
static __forceinline WORD cell_height(const Class_0073ae94 *mesh, int turned, int column, int row)
{
    switch (turned) {
    case 0:
        return mesh->field_17c[column * 4 + 3 - row];
    case 1:
        return mesh->field_17c[row * 4 + column];
    case 2:
        return mesh->field_17c[12 - column * 4 + row];
    default:
        return mesh->field_17c[15 - row * 4 - column];
    }
}

void Class_0072cdc4::FUN_00439860(int what, int x, int y, int layer, int facing)
{
    if (what == 0 && field_7c == 2)
        return;
    if (layer == -1 || y == -1 || x == -1) {
        x = high_byte(field_24.field_0);
        y = high_byte(field_24.field_2);
        layer = field_24.field_4 >> 13;
    }
    if (facing == -1)
        facing = field_2a;
    DWORD footprint = FUN_00546c20(facing);
    int left = footprint >> 30;
    int top = footprint >> 28 & 3;
    footprint &= 0xffff;
    int cell = 0x8000;
    BYTE shown = FUN_004be030();
    if (what == 0) {
        for (int row = 0; row < 4; row++)
            for (int column = 0; column < 4; column++) {
                if (footprint & cell) {
                    DAT_0095c8b8[layer][row - top + y][column - left + x] =
                        layer == 0 ? DAT_0099c8b8[row - top + y][column - left + x] : 0x800;
                    FUN_00547ad0(shown, column - left + x, row - top + y, layer, 0);
                }
                cell >>= 1;
            }
    } else {
        for (int row = 0; row < 4; row++)
            for (int column = 0; column < 4; column++) {
                if (footprint & cell) {
                    if (field_10[0x54 / 4] & BRIDGE)
                        DAT_0095c8b8[layer][row - top + y][column - left + x] = field_24.field_4;
                    else
                        DAT_0095c8b8[layer][row - top + y][column - left + x] =
                            (layer == 0 ? DAT_0099c8b8[row - top + y][column - left + x] : 0x800)
                            + cell_height(field_14, facing >> 6, column, row);
                    FUN_00547ad0(shown, column - left + x, row - top + y, layer, 1);
                }
                cell >>= 1;
            }
    }
    unsigned __int64 rows;
    RECT edges;
    edges.left = 0;
    edges.top = 0;
    edges.right = 0;
    edges.bottom = 0;
    FUN_0054a2d0(footprint, &rows);
    FUN_0054a320(rows, x - left - 1, y - top - 1, &edges);
    edges.left--;
    edges.top--;
    edges.right++;
    edges.bottom++;
    DAT_00767abc->FUN_00561180(&edges, layer);
}

// --- built --------------------------------------------------------------------

int Class_0072cdc4::FUN_00439bb0(int a)
{
    if (!Class_007372b8::FUN_004be0c0(a))
        return 0;
    int frame;
    switch (field_7c) {
    case 0:
        frame = field_34[1] + 1;
        if (frame == 1 && field_10[0x24 / 4] != -1) {
            Class_0072f9b0 *mark = (Class_0072f9b0 *)FUN_0045ff50(sizeof(Class_0072f9b0));
            mark = mark ? mark->FUN_0045eaf0() : 0;
            mark->FUN_004768f0(field_10[0x24 / 4]);
            mark->FUN_0054b6f0(FUN_00477df0());
            mark->FUN_00477700(&field_24, &field_2a, 1);
            mark->FUN_0045ebd0();
            mark->give_up();
        }
        if (frame >= field_14->frames(1)) {
            field_7c = 1;
            FUN_00477830(0x20);
        } else if (frame < field_14->frames(1)) {
            field_34[1] = frame;
        }
        break;
    case 1:
        FUN_00439d20();
        break;
    case 2:
        frame = field_34[1] - 1;
        if (frame < 0)
            FUN_00476a20(0);
        else if (frame < field_14->frames(1))
            field_34[1] = frame;
        break;
    }
    return 1;
}

// So much paid, or what the part has if that's less, with a message:
// whether it was all
__forceinline int Class_0072cdc4::take(int amount)
{
    int money = field_6c->field_48;
    if (money < amount) {
        field_6c->FUN_004c9110(money, 7);
        field_84 = 1;
        field_8c += money;
        if (field_6c) {
            if (field_6c->field_24 == 1)
                field_6c->FUN_004cb420(5, 0);
            else
                field_6c->FUN_004cb420(4, 0);
        }
        return 0;
    }
    field_84 = 0;
    field_6c->FUN_004c9110(amount, 7);
    field_8c += amount;
    return 1;
}

int Class_0072cdc4::FUN_00439d20()
{
    if (field_80-- <= 0) {
        field_80 = 0x14;
        if (field_8c < field_90) {
            int amount = field_88;
            if (field_8c + amount > field_90)
                amount = field_90 - field_8c;
            if (!take(amount))
                return 0;
            if (field_74 < field_80 - 1 && !take(field_90 - field_8c))
                return 0;
        } else {
            field_84 = 0;
        }
    } else if (field_84) {
        return 0;
    }
    int left = --field_74;
    int frame = 0;
    if (field_78 > 0)
        frame = (field_78 - left) * (field_14->frames(2) - 1) / field_78;
    if (frame < field_14->frames(2))
        field_34[2] = frame;
    if (field_74 <= 0) {
        if (field_8c >= field_90) {
            field_70->FUN_0054b6f0(FUN_00477df0());
            if (field_10[0x54 / 4] & BRIDGE)
                field_70->FUN_004be510(high_byte(field_24.field_0), high_byte(field_24.field_2),
                                       field_2a, field_94, field_98);
            else
                ((Class_00730aec *)field_70)
                    ->FUN_0049bd80(high_byte(field_24.field_0), high_byte(field_24.field_2),
                                   field_24.field_4 >> 13, field_2a, 1);
            field_7c = 2;
            field_34[2] = 0;
            FUN_00477880(0x20);
            FUN_004778a0(4);
            return 1;
        }
        field_74 = 0;
    }
    return 0;
}

void Class_0072cdc4::FUN_00439fc0(Class_0073d150 *object, const Type_004127b0 *, int, int, int)
{
    hold(field_70, (Class_00733060 *)object);
    field_74 = field_78 = field_70->field_10[0x14 / 4];
    field_7c = 0;
    if (field_14->frames(2) > 0)
        field_34[2] = 0;
    if (field_14->frames(1) > 0)
        field_34[1] = 0;
    FUN_004778a0(2);
    field_80 = 0;
    field_8c = 0;
    field_90 = field_70->field_10[0x10 / 4];
    if (field_70->field_10[0x14 / 4] > 0)
        field_88 = field_90 / (field_70->field_10[0x14 / 4] / 20) + 1;
    else
        field_88 = 0;
}

// The part that pays, and a bridge's height and kind
void Class_0072cdc4::FUN_0043a0a0(Class_00733b90 *part)
{
    field_6c = part;
}

void Class_0072cdc4::FUN_0043a0b0(int height, signed char kind)
{
    field_94 = height;
    field_98 = kind;
}
