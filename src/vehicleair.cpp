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
#include "objectflags.h"
#include "unitvalues.h"

extern "C" const BYTE DAT_00745df4[3];      // how fast a rotor turns for each of its pictures
extern "C" const BYTE LSDAT_00764809;       // and at once

extern "C" int __cdecl register_exit(void (__cdecl *function)());  // the C runtime's atexit
// The buildings FUN_004b2fc0 looks through, kept between its calls
extern "C" ObjectArray g_landing_buildings;
extern "C" BYTE DAT_0076cbe4;               // bit 0 once it's made

// What's in the air over a tile at a height, in 64ths of a level's
extern "C" void __stdcall object_at_height(int x, int y, int height, CountedObject **out);

int Vehicle::LS_004b2800()
{
    return step_ticks_left != 0;
}

void Vehicle::LS_004b2930(int x, int y, int size)
{
    leave_route(x, y, size);
}

void Vehicle::LS_004b3bc0(Position *position, BYTE *facing)
{
    flags |= FLAG_FALLING;
    place_at(position, facing, 1);
    int way = 0;
    while (g_tile_ways[way].angle != heading)
        ++way;
    this->way = way;
    step_end_x = this->position.x;
    step_end_y = this->position.y;
    step_end_z = this->position.z & 0x1fff;
    step_end_heading = heading;
    route = 0;
    kept_way = 0;
    step_ticks_left = 0;
    step_ticks = 0;
    step_end_frame = 0;
    curve_end_point = 0;
    step_curve = -1;
    destination_x = position->tile_x();
    destination_y = position->tile_y();
    destination_flags = this->position.z & 0xe000 ? 0xffff : 0xfffd;
    field_156 = 0;
    step_z = 0;
    field_158 = 0;
    waited_way = 0;
    way_wait_ticks = 0;
    set_done(1);
    if (route_regions.elements) {
        HeldRegion *region = route_regions.elements;
        for (int count = route_regions.count; count; count--, region++)
            region->~HeldRegion();
        deallocate(route_regions.elements);
        route_regions.elements = 0;
    }
    route_regions.count = route_regions.room = 0;
    step_ticks_left = 0;                // how fast it falls, from now on
    step_end_z = this->position.z;      // and from what height
}

int Vehicle::own_tick_fall()
{
    if (!(flags & FLAG_FALLING))
        return 1;
    unsigned speed = step_ticks_left * 7;
    unsigned at = position.z;
    int layer = position.z >> 13;
    int y = tile_y();
    int x = tile_x();
    int bottom;
    if (1 << ground(g_tiles[y][x], layer) & g_water_kinds) {
        int water = g_water_height[y][x] & 0x1fff;
        bottom = g_heights_reached[layer][y][x];
        if (bottom < water)
            bottom = water;
    } else {
        bottom = g_heights_reached[layer][y][x];
    }
    int height = at - speed;
    if (height < bottom) {
        // down: a blow to what it lands on, and its end
        MapObject *under = 0;
        FUN_00548d30(x, y, layer, (CountedObject **)&under);
        if (under)
            ((PlacedObject *)under)->take_hit(&under->position, 0, max_hp(), 3);
        take_hit(&position, 0, 0x7fff, 3);
        release(under);
        return 0;
    }
    step_ticks_left++;
    Position position(this->position.x, this->position.y, height);
    place_at(&position, &heading, 3);
    if (step_ticks_left > 6 && g_heights_taken[y][x] & 0x7fff) {
        // the flying ones it falls through, by the levels it has passed
        int from = (this->position.z - (g_height_halves[y][x] & 0xfff) * 2) / 64;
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
                if (under->position.z < step_end_z) {
                    ((PlacedObject *)under)->take_hit(&under->position, 0, 0x7fff, 3);
                    take_hit(&this->position, 0, 0x7fff, 3);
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
    if ((BYTE)(entry_values[VALUE_MOVES] & MOVES_MASK) == MOVES_WITH_ROTOR)
        wheel_frame = LSDAT_00764809;
}

void Vehicle::LS_004b4050()
{
    if ((BYTE)(entry_values[VALUE_MOVES] & MOVES_MASK) == MOVES_WITH_ROTOR) {
        field_179 += wheel_frame / 6;
        int frame;
        for (frame = 3; frame > 0; frame--)
            if (wheel_frame > DAT_00745df4[frame - 1])
                break;
        animation_frames[1] = frame * 8;
    }
}

void Vehicle::turn_in_place(BYTE angle, WORD height)
{
    if (flies()) {
        set_destination(-1, -1, 1, angle, 0xff, -1);
        destination_height = height;
        flags |= FLAG_KEEPS_HEIGHT;
    } else {
        set_destination(-1, -1, -1, angle, 0xff, -1);
        if (flags & FLAG_MOVING)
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
    if (!(flags & FLAG_MOVING)) {
        if (!flies())
            begin_next_step();
        else
            FUN_004ad420();
    }
}

void __cdecl FUN_004b3210()
{
    set_vftable(&g_landing_buildings, &HeldObjectArrayBase::vftable);
    if (g_landing_buildings.elements) {
        CountedObject **gone = g_landing_buildings.elements;
        for (int count = g_landing_buildings.count; count; count--, gone++)
            let_go(*gone);
        deallocate(g_landing_buildings.elements);
        g_landing_buildings.elements = 0;
    }
    set_vftable(&g_landing_buildings, &ArrayRoot::vftable);
}

// Whether a vehicle was sent to a position's tile
static __forceinline int sent_to(Vehicle *vehicle, const Position &position)
{
    return position.x >> 8 == vehicle->destination_x
        && position.y >> 8 == vehicle->destination_y
        && (vehicle->flies() || position.z >> 13 == ((BYTE)vehicle->destination_flags >> 1 & 1));
}

void Vehicle::FUN_004b2fc0(CActive *building, const Position *position)
{
    Position at(0, 0, 0);
    int facing;
    if (!(DAT_0076cbe4 & 1)) {
        DAT_0076cbe4 |= 1;
        g_landing_buildings.elements = 0;
        g_landing_buildings.grow_by = 0;
        g_landing_buildings.room = 0;
        g_landing_buildings.count = 0;
        set_vftable(&g_landing_buildings, &ObjectArray::vftable);
        register_exit(FUN_004b3210);
    }
    if (g_landing_buildings.count > 0) {
        CountedObject **gone = g_landing_buildings.elements;
        for (int count = g_landing_buildings.count; count; count--, gone++)
            FUN_00497010(gone);
        g_landing_buildings.count = 0;
    }
    building->FUN_00410c40(&at, &facing);
    int found = sent_to(this, at);
    if (!found) {
        ((Building *)building)->FUN_00430d10(&g_landing_buildings);
        for (int i = 0; i < g_landing_buildings.count; i++) {
            ((CActive *)g_landing_buildings.elements[i])->FUN_00410c40(&at, &facing);
            if (sent_to(this, at)) {
                found = 1;
                break;
            }
        }
    }
    if (found) {
        int layer = position->z >> 13;
        destination_y = position->y >> 8;
        destination_x = position->x >> 8;
        if (!flies())
            destination_flags = layer ? 0xffff : 0xfffd;
        else
            destination_flags = 0xffff;
    }
    if (g_landing_buildings.count > 0) {
        CountedObject **gone = g_landing_buildings.elements;
        for (int count = g_landing_buildings.count; count; count--, gone++)
            let_go(*gone);
        g_landing_buildings.count = 0;
    }
}
