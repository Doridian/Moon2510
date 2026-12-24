// The buildings (Building, src/building.h) and the tiles they stand
// on: what goes with each of its footprint's when it's put there or taken
// away, and what flies over them moved out of the way or hit.
#include <windows.h>
#include "building.h"
#include "lists.h"
#include "level.h"
#include "player.h"
#include "vehicle.h"
#include "command.h"
#include "mesh.h"
#include "transport.h"
#include "shot.h"
#include "effects.h"
#include "buildingkind.h"
#include "commandnumbers.h"

extern "C" void __stdcall FUN_0054a2d0(unsigned bits, unsigned __int64 *rows);
extern "C" void __stdcall edges_of_bits(unsigned __int64 bits, int x, int y, RECT *edges);
// What stands or flies on a tile at a height in tiles, into a slot
extern "C" void __stdcall object_at_height(int x, int y, int height, CountedObject **out);

// The ground's height by tile, its low 12 bits in halves
extern "C" WORD DAT_007c00a0[256][256];

// The null object the game stores in a slot it clears: 0, in .rdata
static CountedObject *const DAT_0072c740 = 0;

// How high the footprint's cell is, turned to a facing
static __forceinline int cell_height(const Mesh *mesh, int facing, int along, int down)
{
    switch (facing) {
    case 0:
        return (WORD)mesh->footprint_heights[along * 4 + 3 - down];
    case 1:
        return (WORD)mesh->footprint_heights[along + down * 4];
    case 2:
        return (WORD)mesh->footprint_heights[12 - along * 4 + down];
    default:
        return (WORD)mesh->footprint_heights[15 - along - down * 4];
    }
}

// Slot 357: each tile of the footprint told what stands there and how high
// (what 0: nothing any more), its highest point kept, and the tiles around
// shown again. Not for what stands on another's
void Building::occupy_tiles(int what, int x, int y, int layer, int direction)
{
    if (!what
        && ((building_flags & 0x10 && values()->field_ac != -1)
            || (building_kind == BUILDING_COPULA && state == 0x17 && field_25c != -1)))
        return;
    if (layer == -1 || y == -1 || x == -1) {
        x = position.tile_x();
        y = position.tile_y();
        layer = position.layer();
    }
    if (direction == -1)
        direction = heading;
    unsigned cells = FUN_00546c20(direction);
    int cell = 0x8000;
    int left = x - (cells >> 30);
    int up = cells >> 28 & 3;
    int top = y - up;
    cells &= 0xffff;
    int down;
    int along;
    if (!what) {
        for (down = 0; down < 4; down++)
            for (along = 0; along < 4; along++) {
                if (cell & cells) {
                    int height = cell_height(mesh, direction >> 6, along, down);
                    FUN_0054bcf0(0, left + along, top + down, layer, height);
                    FUN_00547ad0(0x40, left + along, top + down, layer, 0);
                }
                cell >>= 1;
            }
    } else {
        int highest = -10;
        for (down = 0; down < 4; down++)
            for (along = 0; along < 4; along++) {
                if (cell & cells) {
                    int height = cell_height(mesh, direction >> 6, along, down);
                    FUN_0054bcf0(what, left + along, top + down, layer, height);
                    FUN_00547ad0(0x40, left + along, top + down, layer, 1);
                    if (height > highest) {
                        highest = height;
                        x = left + along;
                        y = top + down;
                    }
                }
                cell >>= 1;
            }
        field_104.x = (WORD)(x * 0x100 + 0x80);
        field_104.y = (WORD)(y * 0x100 + 0x80);
        field_104.z = (WORD)(position.z + highest);
    }
    unsigned __int64 rows;
    RECT edges = { 0, 0, 0, 0 };
    FUN_0054a2d0(cells, &rows);
    edges_of_bits(rows, left - 1, top - 1, &edges);
    edges.left -= 2;
    edges.top -= 2;
    edges.right += 3;
    edges.bottom += 3;
    player_part()->get_level()->ground_changed(&edges, layer);
}

// What's on a tile at a height hit by it
__forceinline void hit_at(int x, int y, int height, CountedObject *&found)
{
    object_at_height(x, y, height, &found);
    if (found) {
        CActive *unit = (CActive *)found;
        unit->FUN_0054a1c0(&unit->position, 0, 0x7fff, 3);
    }
}

// Or told to fly away, five tiles on, unless it's on its way already, to a
// tile that isn't the building's
__forceinline void drive_off(Building *building, int x, int y, int height,
                             CountedObject *&found)
{
    object_at_height(x, y, height, &found);
    if (found) {
        Vehicle *vehicle = (Vehicle *)found;
        if (!vehicle->IsMoving()
            || building->FUN_005487b0(vehicle->field_11c, vehicle->field_11d, 0)) {
            UnitCommand *command = make_command(COMMAND_MOVE);
            command->parameters[1] = (BYTE)y;
            command->parameters[0] = (BYTE)(x + 5);
            command->parameters[2] = 0;
            vehicle->give_command(command);
            command->give_up();
        }
    }
}

// What flies over its tiles as it goes up or down by so much: what it
// touches is hit; put there (a), what's under or over it is sent away
void Building::FUN_0041aef0(int a, int by)
{
    int x = position.tile_x();
    int y = position.tile_y();
    CountedObject *found = 0;
    if (a && building_flags & 0x10) {
        int base = (position.z - 2 * (DAT_007c00a0[y][x] & 0xfff)) / 64;
        if (base > 14)
            return;
        unsigned cells = mesh->turned_footprints[heading >> 6];
        int left = x - (cells >> 30);
        int top = y - (cells >> 28 & 3);
        int cell = 0x8000;
        for (int down = 0; down < 4; down++)
            for (int along = 0; along < 4; along++) {
                if (cell & (cells & 0xffff)) {
                    int at_x = left + along;
                    int at_y = top + down;
                    if (DAT_007e80a0[at_y][at_x] & 0x7fff) {
                        int highest = (cell_height(mesh, heading >> 6, along, down) >> 6) + base;
                        if (highest > 14)
                            highest = 14;
                        int height;
                        for (height = base; height <= highest; height++)
                            hit_at(at_x, at_y, height, found);
                        for (; height <= 14; height++)
                            drive_off(this, at_x, at_y, height, found);
                    }
                }
                cell >>= 1;
            }
    } else {
        int base = (position.z - 2 * (DAT_007c00a0[y][x] & 0xfff)) / 64;
        if (base < 1 || base > 16)
            return;
        int count;
        if (base < 15) {
            if (!a) {
                count = by / 64;
                if (count == 0)
                    count = 1;
                if (count > base + 1)
                    count = base + 1;
            } else
                count = 1;
        } else {
            if (!a)
                return;
            base = 14;
            count = 0;
        }
        unsigned cells = mesh->turned_footprints[heading >> 6];
        int left = x - (cells >> 30);
        int top = y - (cells >> 28 & 3);
        int cell = 0x8000;
        for (int down = 0; down < 4; down++)
            for (int along = 0; along < 4; along++) {
                if (cell & (cells & 0xffff)) {
                    int at_x = left + along;
                    int at_y = top + down;
                    if (DAT_007e80a0[at_y][at_x] & 0x7fff) {
                        int up = cell_height(mesh, heading >> 6, along, down) >> 6;
                        if (up + base > 14)
                            up = 14 - base;
                        int i;
                        for (i = -up; i < count; i++)
                            hit_at(at_x, at_y, base - i, found);
                        if (a)
                            for (i = base - count; i >= 0; i--)
                                drive_off(this, at_x, at_y, i, found);
                    }
                }
                cell >>= 1;
            }
    }
    let_go(found);
}

// The tiles around where it stands shown again, by the footprint of it or of
// another it has there
static __forceinline void find_edges_around(Building *building, PlacedObject *print, RECT &edges)
{
    unsigned cells = print->FUN_00546c20(building->heading);
    unsigned __int64 rows;
    edges.left = edges.top = edges.right = edges.bottom = 0;
    FUN_0054a2d0(cells & 0xffff, &rows);
    int left = building->position.tile_x() - (cells >> 30);
    int top = building->position.tile_y() - (cells >> 28 & 3);
    edges_of_bits(rows, left - 1, top - 1, &edges);
    edges.left -= 2;
    edges.top -= 2;
    edges.right += 3;
    edges.bottom += 3;
}

// The bit a tile has while something can come out of a building there
// cleared, and the tile shown again
static __forceinline void close_tile(Building *building, int x, int y, int layer)
{
    if (!(g_tiles[y][x] & 0x40000))
        return;
    g_tiles[y][x] &= ~0x40000;
    RECT tile;
    tile.left = x;
    tile.top = y;
    tile.right = x + 1;
    tile.bottom = y + 1;
    building->player_part()->get_level()->ground_changed(&tile, layer);
}

// One of the two it's joined to forgotten, or both
__forceinline void Building::forget(Building *other)
{
    int i;
    if (other) {
        for (i = 0; i < 2; i++)
            if (field_270[i] == other) {
                clear(field_270[i], DAT_0072c740);
                break;
            }
    } else {
        for (i = 0; i < 2; i++)
            clear(field_270[i], DAT_0072c740);
    }
}

// Slot 16: taken off the map, and what its kind does at that undone
void Building::FUN_00420860(int a)
{
    int i;
    if (building_kind == BUILDING_LASER_WALL)
        for (i = 0; i < 2; i++)
            if (field_270[i]) {
                if (field_278[i])
                    FUN_0042c0d0(field_270[i], 0, 0);
                Building *other = field_270[i];
                for (int j = 0; j < 2; j++)
                    if (other->field_270[j] == this) {
                        clear(other->field_270[j], DAT_0072c740);
                        break;
                    }
                forget(field_270[i]);
            }
    for (i = 0; i < 2; i++)
        if (field_124[i]) {
            field_124[i]->FUN_005461a0();
            clear(field_124[i], DAT_0072c740);
        }
    FUN_0041baa0(0);
    if (building_kind == BUILDING_SUPPLY_CENTER) {
        int index = -1;
        while (List<ByDestructor>::next_live(field_2a4, index))
            ((SupplyVehicle *)field_2a4->elements[index])->FUN_0054dd60(this);
        empty(field_2a4);
        player_part()->FUN_004cec10(this, &waiting_orders);
        player_part()->FUN_004cec10(this, &field_2c0);
        waiting_orders.FUN_00438ab0(0, -1, 1);
        field_2c0.FUN_00438ab0(0, -1, 1);
    }
    if ((building_kind == BUILDING_GENERATOR || building_kind == BUILDING_SOLAR_BATTERY
        || building_kind == BUILDING_SILO || building_kind == BUILDING_PLASMA_CANNON) && carrier) {
        carrier->FUN_0041ee30(this);
        hold(carrier, (Building *)0);
    }
    if (building_kind == BUILDING_HEADQUARTERS && field_2ef != -1) {
        player_part()->FUN_004cfa80((BYTE)field_2ef, 0);
        field_2ef = -1;
    }
    if (building_kind == BUILDING_SILO) {
        if (field_228 && field_228->flags & 2)
            shot()->FUN_004a1010();
        clear(field_228, DAT_0072c740);
    }
    if (building_kind == BUILDING_SPACE_STATION) {
        if (money_transport)
            money_transport->FUN_00476a20(0);
        clear(money_transport, DAT_0072c740);
    }
    if (building_kind == BUILDING_TELEPORT) {
        Position position(0, 0, 0);
        int facing;
        FUN_00410c40(&position, &facing);
        int x = position.tile_x();
        int y = position.tile_y();
        int layer = position.layer();
        if (field_294 && field_294->is_on)
            close_tile(this, x, y, layer);
    }
    if (building_kind == BUILDING_TUNNEL_ENTRANCE) {
        Position position(0, 0, 0);
        int facing;
        FUN_00410c40(&position, &facing);
        int x = position.tile_x();
        int y = position.tile_y();
        close_tile(this, x, y, position.layer());
    }
    if ((building_kind == BUILDING_FACTORY || building_kind == BUILDING_FACTORY_LC
        || building_kind == BUILDING_BASE || building_kind == BUILDING_WATER_BASE) && state == 1
        && field_1bc != -1 && field_1c0 && field_1c4 > 0) {
        player_part()->FUN_004c91c0(field_1c4);
        field_1c4 = 0;
    }
    if (building_kind == BUILDING_COPULA) {
        player_part()->FUN_004cc440(this);
        if (state_ticks > 0 && field_238) {
            RECT edges;
            find_edges_around(this, (PlacedObject *)field_238, edges);
            player_part()->get_level()->ground_changed(&edges, position.layer());
        }
    }
    ++references;
    if (building_kind == BUILDING_WALL) {
        FUN_0040d610(a);
        FUN_0041a410(0, position.tile_x(), position.tile_y(), heading);
        int x = position.tile_x();
        int y = position.tile_y();
        unsigned cells = FUN_00546c20(heading);
        int left = cells >> 30;
        int up = cells >> 28 & 3;
        int cell = 0x8000;
        for (int down = 0; down < 4; down++)
            for (int along = 0; along < 4; along++) {
                if (cell & cells & 0xffff)
                    DAT_007e80a0[y - up + down][x - left + along] &= ~0x8000;
                cell >>= 1;
            }
        RECT edges;
        find_edges_around(this, this, edges);
        player_part()->get_level()->ground_changed(&edges, position.layer() > 1 ? 0 : position.layer());
    } else {
        int shown = flags & 4;
        FUN_0040d610(a);
        if (shown)
            FUN_00547380(0, -1, -1, -1, -1);
    }
    give_up();
}
