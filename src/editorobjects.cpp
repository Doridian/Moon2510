// The map editor's objects (0x6a6680, 0x6bfc50 to 0x6c0430, 0x6c3c90): the
// one clicked on taken away or picked up, a player gone with all it has, a
// building with those it carries.
#include <windows.h>
#include <stdlib.h>
#include "editor.h"
#include "building.h"
#include "lists.h"
#include "mission.h"
#include "points.h"
#include "params.h"
#include "widgets.h"

extern "C" BYTE DAT_00a3d44a;           // bit 7: the left shift key is down
extern "C" int DAT_009dcd8c;            // the tile the mouse is over
extern "C" int DAT_009dcd90;
extern "C" int __stdcall FUN_00561e90(Type_004127b0 *position);     // the ground's height there

// The number of a map object's entry that says what it does (0x10, 0x19 and
// 0x1b here: kinds of building that go together with another)
static __forceinline unsigned building_type(Class_00730aec *object)
{
    return object->field_10[31];
}

// Whether two objects are of the same player's part, the first one asked first
static __forceinline int same_part(Class_00730aec *first, Class_00730aec *second)
{
    Class_00733b90 *part = first->FUN_00477690();
    return second->FUN_00477690() == part;
}

// --- the marks at the mouse -------------------------------------------------

// What's held or shown at the mouse marked at a tile, and whether it may be
// put there
__forceinline void Class_0073cd9c::mark_at(int x, int y)
{
    DAT_00a66a24 = 0;
    if (field_874
        || DAT_00a66a1c & 0x400 && field_8b8 > 0 && field_8c4 >= 0 && field_8ec
           && is_kind(field_8ec, 0x10101)) {
        field_8d8 = !DAT_00a66a24;
        if (field_8d8)
            field_8d8 = field_3c.FUN_00539a20(x, y, !shown_surface(), 0, 1, field_8e0);
    }
}

// --- taken away -------------------------------------------------------------

extern "C" Class_0072bcd4 DAT_00a3ea20;     // those a building carried, held while they go
extern "C" BYTE DAT_00a3ea34;               // bit 0: it's made

extern "C" void FUN_006c01d0()
{
    set_vftable(&DAT_00a3ea20, &Class_0072bce4::vftable);
    if (DAT_00a3ea20.field_4) {
        destruct_elements((Class_0073d150 **)DAT_00a3ea20.field_4, DAT_00a3ea20.field_8);
        FUN_0071e2bc(DAT_00a3ea20.field_4);
        DAT_00a3ea20.field_4 = 0;
    }
    set_vftable(&DAT_00a3ea20, &Class_0072b394::vftable);
}

void Class_0073cd9c::FUN_006bfee0(Class_0072c744 *building)
{
    if (!building || !is_kind(building, 0x10101))
        return;
    ++building->field_8;
    building->FUN_00421990();
    if (!(DAT_00a3ea34 & 1)) {
        DAT_00a3ea34 |= 1;
        construct_array(&DAT_00a3ea20);
        atexit(FUN_006c01d0);
    }
    Class_0072bcd4 *gone = &DAT_00a3ea20;
    int i;
    if (gone->field_8 > 0) {
        Class_0073d150 **slot = (Class_0073d150 **)gone->field_4;
        for (int count = gone->field_8; count; count--, slot++)
            FUN_00497010(slot);
        gone->field_8 = 0;
    }
    gone->FUN_0056cee0(building->field_158.field_8, -1, 1);
    int carried = building->field_158.field_8;
    Class_0073d150 **from = (Class_0073d150 **)building->field_158.field_4;
    for (Class_0073d150 **to = (Class_0073d150 **)gone->field_4; carried; carried--, to++, from++)
        hold(*to, *from);
    for (i = 0; i < gone->field_8; i++) {
        ((Class_0072c744 *)gone->field_4[i])->FUN_00421990();
        ((Class_0072c744 *)gone->field_4[i])->FUN_00476a20(0);
    }
    if (gone->field_8 > 0) {
        destruct_elements((Class_0073d150 **)gone->field_4, gone->field_8);
        gone->field_8 = 0;
    }
    building->FUN_00476a20(0);
    FUN_006c0250(building->FUN_00477690());
    mark_at((WORD)DAT_009dcd8c, (WORD)DAT_009dcd90);
    building->give_up();
}

// A player's starting point, from the level's left edge: -1 without one
static __forceinline int starting_x(Class_0073a940 *level, int player)
{
    const Type_00568a30::Start &start = level->field_48.field_24[player];
    int x = !(start.field_4 & 1) ? -1 : start.field_0;
    if (x >= 0)
        x += level->field_8.left;
    return x;
}

void Class_0073cd9c::FUN_006bfc50(int player)
{
    Class_0073a940 *level = DAT_00767abc;
    if (!DAT_00767a6c[player])
        return;
    for (int y = level->field_8.top >> 2; y < level->field_8.bottom >> 2; y++)
        for (int x = level->field_8.left >> 2; x < level->field_8.right >> 2; x++) {
            Class_00733c70 *&cell = DAT_009cc8b8[y * GRID_WIDTH + x];
            int index = -1;
            while (List<ByDestructor>::next_live(cell, index)) {
                Class_00730aec *object = (Class_00730aec *)cell->field_4[index];
                if (is_kind(object, 0x101) && object->FUN_0049bd90_s81() == player) {
                    object->FUN_00476a20(0);
                    index = -1;
                }
            }
        }
    if (starting_x(level, player) >= 0) {
        level->field_48.FUN_00568b00(player, -1, -1);
        ((Class_00730aec *)field_10c0[player])->FUN_00476a20(0);
        clear(field_10c0[player], DAT_0073cd98);
    }
    if (field_8ec
        && DAT_00767a6c[player]->FUN_0046ded0(0)
           == ((Class_00730aec *)field_8ec)->FUN_00477690()) {
        clear(field_8ec, DAT_0073cd98);
        FUN_006afac0();
    }
    FUN_00468ee0(DAT_00767a6c[player]);
}

// Every point given back (MFC's RemoveAll, inline)
static __forceinline void empty_points(Class_0073a978 &points)
{
    if (points.field_4)
        FUN_0071e2bc(points.field_4);
    points.field_4 = 0;
    points.field_c = 0;
    points.field_10 = 0;
    points.field_14->FUN_006ffe50();
    points.field_14 = 0;
}

// A point of the level taken out of its numbers (MFC's RemoveKey, inline)
static __forceinline void remove_point(Class_0073a978 &points, unsigned number)
{
    if (!points.field_4)
        return;
    Class_0073a978::Entry **previous = &points.field_4[(number >> 4) % points.field_8];
    for (Class_0073a978::Entry *entry = *previous; entry; entry = entry->field_0) {
        if (entry->field_8 == number) {
            *previous = entry->field_0;
            entry->field_0 = points.field_10;
            points.field_10 = entry;
            if (--points.field_c == 0)
                empty_points(points);
            return;
        }
        previous = &entry->field_0;
    }
}

// The left button on an object. With the left shift key and a mode that puts
// objects it's taken away: a point of the level (kind 0x80101) with its
// number, but not a player's starting point; a building with those it
// carries. Else it's held, or given up if it was
void Class_0073cd9c::FUN_006a6680(Held<Class_00730aec> clicked)
{
    Class_00730aec *object = clicked.field_0;
    if (DAT_00a3d44a & 0x80 && DAT_00a66a1c & 0x3c00) {
        if (is_kind(object, 0x80101)) {
            if (field_10c0[object->FUN_0049bd90_s81()] == object)
                return;
            Class_0073a940 *level = DAT_00767abc;
            int x = object->field_24.tile_x(), y = object->field_24.tile_y();
            unsigned point = -1;
            int point_x = -1, point_y = -1;
            unsigned z;
            WORD w;
            Class_0073a978::Entry *entry = level->FUN_00562a70();
            while (entry && (x != point_x || y != point_y))
                entry = level->FUN_00562a80(entry, &point, &point_x, &point_y, &z, &w);
            if (DAT_00a66a1c & 0x400 && DAT_00a66a1c & 4) {
                int line = -1;          // the point's line in the list
                for (int i = 0; i <= (int)point; i++)
                    if (level->FUN_00562890(i, &point_x, &point_y, &z, &w))
                        line++;
                ((Class_0073b8b0 *)field_14d4[2]->FUN_0062a140(0x528))->FUN_006331e0(line);
            }
            remove_point(level->field_178, point);
            object->FUN_00476a20(0);
            return;
        }
        Class_0072c744 *building = (Class_0072c744 *)object;
        if (field_101c == object) {
            if (field_101c == field_e04)
                clear(field_e04, DAT_0073cd98);
            building = (Class_0072c744 *)field_101c;
            if (is_kind(building, 0x10101) && building_type(building) == 0x19
                && building->FUN_00430d00())
                building->FUN_00430d00()->FUN_00476a20(0);
            if (is_kind(building, 0x10101))
                FUN_006bfee0(building);
            else
                building->FUN_00476a20(0);
            clear(field_101c, DAT_0073cd98);
        } else {
            if (is_kind(building, 0x10101) && building_type(building) == 0x19
                && building->FUN_00430d00())
                building->FUN_00430d00()->FUN_00476a20(0);
            if (is_kind(building, 0x10101))
                FUN_006bfee0(building);
            else
                building->FUN_00476a20(0);
        }
        return;
    }
    if (is_kind(object, 0x101)) {
        if (field_101c != object) {
            Class_0072c744 *building = (Class_0072c744 *)object;
            Class_0072c744 *held = (Class_0072c744 *)field_101c;
            if (is_kind(object, 0x10101)) {
                // Two of the player's that belong together, one after the other
                if (building_type(building) == 0x1b && held && is_kind(held, 0x10101)
                    && building_type(held) == 0x1b
                    && same_part(held, building)) {
                    building->FUN_0042d6a0(held);
                    hold(field_e04, (Class_0073d150 *)building);
                } else if (building_type(building) == 0x10 && held && is_kind(held, 0x10101)
                           && building_type(held) == 0x10
                           && same_part(held, building))
                    held->FUN_00430ba0(building);
            }
            FUN_0047fe90(object, 1);
            hold(field_101c, (Class_0073d150 *)object);
        } else {
            FUN_0047fe90(0, 1);
            clear(field_101c, DAT_0073cd98);
            clear(field_e04, DAT_0073cd98);
        }
    }
    if (DAT_00a66a1c & 0x800 && field_8d8) {
        if (field_3c.FUN_0053ae20(DAT_009dcd8c, DAT_009dcd90, !shown_surface())) {
            // The way from one tile to the other, of the wall or the pipe chosen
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
            field_8d8 = 0;
        } else
            field_87c = 0;
    }
}

// The objects of the kind 0x201 on some tiles taken away
extern "C" void __stdcall FUN_006b1260(int left, int top, int right, int bottom)
{
    Class_0073a940 *level = DAT_00767abc;
    if (right >= level->field_8.right - 1)
        right = level->field_8.right - 1;
    if (bottom >= level->field_8.bottom - 1)
        bottom = level->field_8.bottom - 1;
    WORD first_y = top;
    int columns = 0, rows = 0;
    for (int cell_y = top >> 2; cell_y <= bottom >> 2; cell_y++) {
        WORD first_x = left;
        for (int cell_x = left >> 2; cell_x <= right >> 2; cell_x++) {
            Class_00733c70 *&cell = DAT_009cc8b8[cell_y * GRID_WIDTH + cell_x];
            rows = 0;
            for (int y = first_y; y >> 2 == cell_y && y < bottom; y++) {
                columns = 0;
                for (int x = first_x; x >> 2 == cell_x && x < right; x++) {
                    int index = -1;
                    while (List<Inline>::next_live(cell, index)) {
                        Class_00730aec *object = (Class_00730aec *)cell->field_4[index];
                        if (is_kind(object, 0x201)) {
                            WORD at_x = object->field_24.field_0, at_y = object->field_24.field_2;
                            if (at_x >> 8 == x && at_y >> 8 == y)
                                object->FUN_00476a20(0);
                        }
                    }
                    columns++;
                }
                rows++;
            }
            first_x += columns;
        }
        first_y += rows;
    }
}

// What stands on some tiles of a layer, by bit: 1 a kind 0x201, 2 a kind
// 0xc00101, 4 a kind 0x1020201 (they have the bits of the first too: never)
// and 8 a building
extern "C" int __stdcall FUN_006c5a00(const RECT *tiles, int layer)
{
    int found = 0;
    for (int cell_y = tiles->top >> 2; cell_y <= tiles->bottom >> 2; cell_y++)
        for (int cell_x = tiles->left >> 2; cell_x <= tiles->right >> 2; cell_x++) {
            Class_00733c70 *&cell = DAT_009cc8b8[cell_y * GRID_WIDTH + cell_x];
            int index = -1;
            while (List<Inline>::next_live(cell, index)) {
                Class_00730aec *object = (Class_00730aec *)cell->field_4[index];
                Type_004127b0 position(0, 0, 0);
                position.copy(object->field_24);
                int x = position.tile_x(), y = position.tile_y();
                if (position.layer() != layer || x < tiles->left || x >= tiles->right
                    || y < tiles->top || y >= tiles->bottom)
                    continue;
                if (is_kind(object, 0x201))
                    found |= 1;
                else if (is_kind(object, 0xc00101))
                    found |= 2;
                else if (is_kind(object, 0x1020201))
                    found |= 4;
                else if (is_kind(object, 0x10101))
                    found |= 8;
            }
        }
    return found;
}

// Every object of the level that's on the surface put on the ground again
extern "C" void __stdcall FUN_006c0430()
{
    Class_0073a940 *level = DAT_00767abc;
    for (int y = level->field_8.top >> 2; y < level->field_8.bottom >> 2; y++)
        for (int x = level->field_8.left >> 2; x < level->field_8.right >> 2; x++) {
            Class_00733c70 *&cell = DAT_009cc8b8[y * GRID_WIDTH + x];
            int index = -1;
            while (List<Inline>::next_live(cell, index)) {
                Class_00730aec *object = (Class_00730aec *)cell->field_4[index];
                Type_004127b0 position(0, 0, 0);
                position.copy(object->field_24);
                if (position.layer() == 0) {
                    BYTE directions[3];
                    directions[0] = object->field_2a;
                    directions[1] = object->field_2b;
                    directions[2] = object->field_2c;
                    position.field_4 = 0;
                    position.field_4 = FUN_00561e90(&position);
                    object->FUN_00477700(&position, directions, 0);
                }
            }
        }
}

// --- the points -------------------------------------------------------------

void Class_0073cd9c::FUN_006c3c90()
{
    unsigned bits = DAT_00a66a1c;
    Class_0073a940 *level = DAT_00767abc;
    DAT_00a66a1c = bits | EDIT_KEEP;
    Class_0073a978::Entry *entry = level->FUN_00562a70();
    while (entry) {
        unsigned point, z;
        int x, y;
        WORD w;
        entry = level->FUN_00562a80(entry, &point, &x, &y, &z, &w);
        FUN_00475550(field_1104, FUN_0047e0a0(), 1)->FUN_0049bd80(x, y, z, 0, 1);
    }
    DAT_00a66a1c = bits;
    if (bits & EDIT_KEEP)
        FUN_006bd650(((Class_0073b744 *)field_14d4[2]->FUN_0062a140(0x52b))->field_6c->selection(),
                     field_8b8);
}

// The tiles in +0x1128 marked before a view changes, where tunnels are and
// it shows the surface; else their marks taken away
void Class_0073cd9c::FUN_006c4b20()
{
    for (int y = field_1128.top; y < field_1128.bottom; y++)
        for (int x = field_1128.left; x < field_1128.right; x++) {
            DWORD &tile = DAT_008dc8a0[y][x];
            Class_0073c828 *view;
            if (field_f8c && (view = current_view()) != 0 && surface(view->FUN_004030c0(-1))
                && tile & TUNNEL) {
                int shift = !surface(camera(FUN_00403080(-1))) * 5 + 22;
                tile = tile & ~(0x1f << shift) | 3 << shift;
            } else
                tile &= 0x3fffff;
        }
}
