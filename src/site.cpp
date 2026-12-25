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

extern "C" Level *g_current_level;              // the current level
extern "C" WORD g_ground_height[256][256];      // the ground's height,
extern "C" WORD DAT_0095c8b8[2][256][256];      // by layer that of what's on it

// The player's part it's of, read and written
extern "C" int __stdcall FUN_00477350(Stream *stream, PlayerPart **part);
extern "C" int __stdcall FUN_004773e0(Stream *stream, PlayerPart *part);

extern "C" void __stdcall FUN_0054a2d0(unsigned bits, unsigned __int64 *rows);
extern "C" void __stdcall edges_of_bits(unsigned __int64 bits, int x, int y, RECT *edges);

// --- made, saved ------------------------------------------------------------

Class_0072cdc4 *Class_0072cdc4::construct()
{
    Scenery::construct();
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
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int Class_0072cdc4::FUN_004394f0(Stream *stream)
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

int Class_0072cdc4::FUN_00439630(Stream *stream)
{
    if (!FUN_004bdb80(stream))
        return 0;
    if (!FUN_004773e0(stream, field_6c))
        return 0;
    stream->write_object(field_70);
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
    MapObject::FUN_004a7da0();
    clear(field_70, 0);
}

// --- on the map -------------------------------------------------------------

int Class_0072cdc4::FUN_004397c0(int x, int y, unsigned layer, int facing, int a)
{
    FUN_005466c0(x, y, layer, facing, a);
    if (!(entry_values[0x54 / 4] & BRIDGE)) {
        if (layer == 0)
            position.z = (layer << 13) + g_ground_height[y][x];
        else
            position.z = (layer << 13) + 0x800;
    } else {
        position.z = field_94;
    }
    if (a & 1)
        FUN_00547380(4, -1, -1, -1, -1);
    if (entry_values[0x54 / 4] & WALL)
        FUN_004bf850();
    return 1;
}

// The height of a cell of a mesh's footprint, turned
static __forceinline WORD cell_height(const Mesh *mesh, int turned, int column, int row)
{
    switch (turned) {
    case 0:
        return mesh->footprint_heights[column * 4 + 3 - row];
    case 1:
        return mesh->footprint_heights[row * 4 + column];
    case 2:
        return mesh->footprint_heights[12 - column * 4 + row];
    default:
        return mesh->footprint_heights[15 - row * 4 - column];
    }
}

void Class_0072cdc4::FUN_00439860(int what, int x, int y, int layer, int facing)
{
    if (what == 0 && field_7c == 2)
        return;
    if (layer == -1 || y == -1 || x == -1) {
        x = high_byte(position.x);
        y = high_byte(position.y);
        layer = position.z >> 13;
    }
    if (facing == -1)
        facing = heading;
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
                        layer == 0 ? g_ground_height[row - top + y][column - left + x] : 0x800;
                    FUN_00547ad0(shown, column - left + x, row - top + y, layer, 0);
                }
                cell >>= 1;
            }
    } else {
        for (int row = 0; row < 4; row++)
            for (int column = 0; column < 4; column++) {
                if (footprint & cell) {
                    if (entry_values[0x54 / 4] & BRIDGE)
                        DAT_0095c8b8[layer][row - top + y][column - left + x] = position.z;
                    else
                        DAT_0095c8b8[layer][row - top + y][column - left + x] =
                            (layer == 0 ? g_ground_height[row - top + y][column - left + x] : 0x800)
                            + cell_height(mesh, facing >> 6, column, row);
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
    edges_of_bits(rows, x - left - 1, y - top - 1, &edges);
    edges.left--;
    edges.top--;
    edges.right++;
    edges.bottom++;
    g_current_level->ground_changed(&edges, layer);
}

// --- built --------------------------------------------------------------------

int Class_0072cdc4::FUN_00439bb0(int a)
{
    if (!PlacedObject::FUN_004be0c0(a))
        return 0;
    int frame;
    switch (field_7c) {
    case 0:
        frame = animation_frames[1] + 1;
        if (frame == 1 && entry_values[0x24 / 4] != -1) {
            GroundMark *mark = (GroundMark *)FUN_0045ff50(sizeof(GroundMark));
            mark = mark ? mark->construct() : 0;
            mark->make_from_entry(entry_values[0x24 / 4]);
            mark->set_seen_by(FUN_00477df0());
            mark->place_at(&position, &heading, 1);
            mark->FUN_0045ebd0();
            mark->give_up();
        }
        if (frame >= mesh->frames(1)) {
            field_7c = 1;
            set_flags(0x20);
        } else if (frame < mesh->frames(1)) {
            animation_frames[1] = frame;
        }
        break;
    case 1:
        FUN_00439d20();
        break;
    case 2:
        frame = animation_frames[1] - 1;
        if (frame < 0)
            FUN_00476a20(0);
        else if (frame < mesh->frames(1))
            animation_frames[1] = frame;
        break;
    }
    return 1;
}

// So much paid, or what the part has if that's less, with a message:
// whether it was all
__forceinline int Class_0072cdc4::take(int amount)
{
    int money = field_6c->money;
    if (money < amount) {
        field_6c->pay(money, 7);
        field_84 = 1;
        field_8c += money;
        if (field_6c) {
            if (field_6c->is_base == 1)
                field_6c->say(5, 0);
            else
                field_6c->say(4, 0);
        }
        return 0;
    }
    field_84 = 0;
    field_6c->pay(amount, 7);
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
        frame = (field_78 - left) * (mesh->frames(2) - 1) / field_78;
    if (frame < mesh->frames(2))
        animation_frames[2] = frame;
    if (field_74 <= 0) {
        if (field_8c >= field_90) {
            Scenery *built = field_70;
            built->set_seen_by(FUN_00477df0());
            if (entry_values[0x54 / 4] & BRIDGE)
                field_70->FUN_004be510(high_byte(position.x), high_byte(position.y),
                                       heading, field_94, field_98);
            else
                ((MapObject *)field_70)
                    ->FUN_0049bd80(high_byte(position.x), high_byte(position.y),
                                   position.z >> 13, heading, 1);
            field_7c = 2;
            animation_frames[2] = 0;
            clear_flags(0x20);
            set_timed_flags(4);
            return 1;
        }
        field_74 = 0;
    }
    return 0;
}

void Class_0072cdc4::FUN_00439fc0(CountedObject *object, const Position *, int, int, int)
{
    hold(field_70, (Scenery *)object);
    field_74 = field_78 = field_70->entry_values[0x14 / 4];
    field_7c = 0;
    if (mesh->frames(2) > 0)
        animation_frames[2] = 0;
    if (mesh->frames(1) > 0)
        animation_frames[1] = 0;
    set_timed_flags(2);
    field_80 = 0;
    field_8c = 0;
    field_90 = field_70->entry_values[0x10 / 4];
    if (field_70->entry_values[0x14 / 4] > 0)
        field_88 = field_90 / (field_70->entry_values[0x14 / 4] / 20) + 1;
    else
        field_88 = 0;
}

// The part that pays, and a bridge's height and kind
void Class_0072cdc4::FUN_0043a0a0(PlayerPart *part)
{
    field_6c = part;
}

void Class_0072cdc4::FUN_0043a0b0(int height, signed char kind)
{
    field_94 = height;
    field_98 = kind;
}
