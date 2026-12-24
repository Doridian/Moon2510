// A vehicle put in the air to fall to the ground, its rotor, and the last
// few of its functions about where it's sent (Vehicle,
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
extern "C" ObjectArray DAT_0076cbd0;
extern "C" BYTE DAT_0076cbe4;               // bit 0 once it's made

// What's in the air over a tile at a height, in 64ths of a level's
extern "C" void __stdcall object_at_height(int x, int y, int height, CountedObject **out);

int Vehicle::LS_004b2800()
{
    return can_start != 0;
}

void Vehicle::LS_004b2930(int x, int y, int size)
{
    leave_route(x, y, size);
}

void Vehicle::LS_004b3bc0(Position *position, BYTE *facing)
{
    flags |= 0x8000000;
    place_at(position, facing, 1);
    int way = 0;
    while (g_tile_ways[way].angle != heading)
        ++way;
    this->way = way;
    field_162 = this->position.x;
    field_164 = this->position.y;
    field_166 = this->position.z & 0x1fff;
    field_169 = heading;
    route = 0;
    field_130 = 0;
    can_start = 0;
    field_15e = 0;
    field_16b = 0;
    field_16a = 0;
    field_168 = -1;
    field_11c = position->tile_x();
    field_11d = position->tile_y();
    field_11e = this->position.z & 0xe000 ? 0xffff : 0xfffd;
    field_156 = 0;
    field_170 = 0;
    field_158 = 0;
    field_15a = 0;
    field_15c = 0;
    set_done(1);
    if (route_regions.elements) {
        Type_0063b4f0 *region = route_regions.elements;
        for (int count = route_regions.count; count; count--, region++)
            region->~Type_0063b4f0();
        deallocate(route_regions.elements);
        route_regions.elements = 0;
    }
    route_regions.count = route_regions.room = 0;
    can_start = 0;                      // how fast it falls, from now on
    field_166 = this->position.z;       // and from what height
}

int Vehicle::LS_004b3d40()
{
    if (!(flags & 0x8000000))
        return 1;
    unsigned speed = can_start * 7;
    unsigned at = position.z;
    int layer = position.z >> 13;
    int y = tile_y();
    int x = tile_x();
    int bottom;
    if (1 << ground(g_tiles[y][x], layer) & DAT_0073a894) {
        int water = g_water_height[y][x] & 0x1fff;
        bottom = DAT_0095c8b8[layer][y][x];
        if (bottom < water)
            bottom = water;
    } else {
        bottom = DAT_0095c8b8[layer][y][x];
    }
    int height = at - speed;
    if (height < bottom) {
        // down: a blow to what it lands on, and its end
        MapObject *under = 0;
        FUN_00548d30(x, y, layer, (CountedObject **)&under);
        if (under)
            ((PlacedObject *)under)->FUN_0054a1c0(&under->position, 0, max_hp(), 3);
        FUN_0054a1c0(&position, 0, 0x7fff, 3);
        release(under);
        return 0;
    }
    can_start++;
    Position position(this->position.x, this->position.y, height);
    place_at(&position, &heading, 3);
    if (can_start > 6 && DAT_007e80a0[y][x] & 0x7fff) {
        // the flying ones it falls through, by the levels it has passed
        int from = (this->position.z - (DAT_007c00a0[y][x] & 0xfff) * 2) / 64;
        if (from > 14)
            from = 14;
        int to = ((int)speed >> 6) + from;
        if (to >= 15)
            to = 15;
        int level = 0;
        for (; to >= from; to--, level++) {
            MapObject *under = 0;
            object_at_height(x, y, level, (CountedObject **)&under);
            if (under) {
                if (under->position.z < field_166) {
                    ((PlacedObject *)under)->FUN_0054a1c0(&under->position, 0, 0x7fff, 3);
                    FUN_0054a1c0(&this->position, 0, 0x7fff, 3);
                    release(under);
                    return 0;
                }
                under->give_up();
            }
        }
    }
    return 0;
}

void Vehicle::LS_004b4030()
{
    if ((BYTE)(entry_values[38] & 7) == 2)
        field_178 = LSDAT_00764809;
}

void Vehicle::LS_004b4050()
{
    if ((BYTE)(entry_values[38] & 7) == 2) {
        field_179 += field_178 / 6;
        int frame;
        for (frame = 3; frame > 0; frame--)
            if (field_178 > DAT_00745df4[frame - 1])
                break;
        animation_frames[1] = frame * 8;
    }
}

void Vehicle::turn_in_place(BYTE angle, WORD height)
{
    if (flies()) {
        set_destination(-1, -1, 1, angle, 0xff, -1);
        field_120 = height;
        flags |= 0x200000;
    } else {
        set_destination(-1, -1, -1, angle, 0xff, -1);
        if (flags & 0x1000)
            return;
        if (!flies()) {
            begin_next_step();
            return;
        }
    }
    FUN_004ad420();
}

void Vehicle::FUN_004a9070(BYTE angle)
{
    set_destination(-1, -1, -1, angle, 0xff, -1);
    if (!(flags & 0x1000)) {
        if (!flies())
            begin_next_step();
        else
            FUN_004ad420();
    }
}

void __cdecl FUN_004b3210()
{
    set_vftable(&DAT_0076cbd0, &Class_0072bce4::vftable);
    if (DAT_0076cbd0.elements) {
        CountedObject **gone = DAT_0076cbd0.elements;
        for (int count = DAT_0076cbd0.count; count; count--, gone++)
            let_go(*gone);
        deallocate(DAT_0076cbd0.elements);
        DAT_0076cbd0.elements = 0;
    }
    set_vftable(&DAT_0076cbd0, &ArrayRoot::vftable);
}

// Whether a vehicle was sent to a position's tile
static __forceinline int sent_to(Vehicle *vehicle, const Position &position)
{
    return position.x >> 8 == vehicle->field_11c
        && position.y >> 8 == vehicle->field_11d
        && (vehicle->flies() || position.z >> 13 == ((BYTE)vehicle->field_11e >> 1 & 1));
}

void Vehicle::FUN_004b2fc0(CActive *building, const Position *position)
{
    Position at(0, 0, 0);
    int facing;
    if (!(DAT_0076cbe4 & 1)) {
        DAT_0076cbe4 |= 1;
        DAT_0076cbd0.elements = 0;
        DAT_0076cbd0.grow_by = 0;
        DAT_0076cbd0.room = 0;
        DAT_0076cbd0.count = 0;
        set_vftable(&DAT_0076cbd0, &ObjectArray::vftable);
        FUN_0071e4c5(FUN_004b3210);
    }
    if (DAT_0076cbd0.count > 0) {
        CountedObject **gone = DAT_0076cbd0.elements;
        for (int count = DAT_0076cbd0.count; count; count--, gone++)
            FUN_00497010(gone);
        DAT_0076cbd0.count = 0;
    }
    building->FUN_00410c40(&at, &facing);
    int found = sent_to(this, at);
    if (!found) {
        ((Building *)building)->FUN_00430d10(&DAT_0076cbd0);
        for (int i = 0; i < DAT_0076cbd0.count; i++) {
            ((CActive *)DAT_0076cbd0.elements[i])->FUN_00410c40(&at, &facing);
            if (sent_to(this, at)) {
                found = 1;
                break;
            }
        }
    }
    if (found) {
        int layer = position->z >> 13;
        field_11d = position->y >> 8;
        field_11c = position->x >> 8;
        if (!flies())
            field_11e = layer ? 0xffff : 0xfffd;
        else
            field_11e = 0xffff;
    }
    if (DAT_0076cbd0.count > 0) {
        CountedObject **gone = DAT_0076cbd0.elements;
        for (int count = DAT_0076cbd0.count; count; count--, gone++)
            let_go(*gone);
        DAT_0076cbd0.count = 0;
    }
}
