// The vehicles that build (BuilderVehicle, src/builder.h): what their work
// begins with and a tick of it, by the kind of work; and the points of a
// bridge and the ground at its ends for the works 5 and 6.
#include <windows.h>
#include <string.h>
#include "builder.h"
#include "angles.h"
#include "arrays.h"
#include "bridgeends.h"
#include "building.h"
#include "effects.h"
#include "player.h"
#include "site.h"
#include "buildingkind.h"
#include "objectkind.h"

#pragma inline_depth(255)

extern "C" Level *g_current_level;              // the current level
extern "C" WORD g_ground_height[256][256];      // the ground's height, by a tile's corner
extern "C" WORD g_heights_reached[2][256][256];  // by layer that of what's on it
extern "C" WORD g_tunnel_heights[256][256];     // the tunnels', 0x200 more where there's none
extern "C" BYTE g_tunnel_tile_looks[256][256];  // by tile the tunnels' look
extern "C" BYTE g_terrain_kinds[256][256];      // the terrain's kinds, bits 0 to 2

// A tile or a corner of the map view drawn again
extern "C" int __stdcall redraw_map_tile(unsigned a, unsigned x, unsigned y, unsigned layer);
// The bridge's part on a tile, held; what was in the slot is let go of
extern "C" void __stdcall bridge_part_at(int x, int y, int layer, Scenery **part);
// The piece and the angle of a wall for a tile, with the tile that's next, and
// of a bridge (src/scenery.cpp, src/bridge.cpp)
extern "C" void __stdcall FUN_004bf670(int entry, int x, int y, int next_x, int next_y,
                                       int *piece, int *facing);
extern "C" void __stdcall bridge_piece_at(PositionArray *places, int index, int way,
                                          unsigned height, int *piece, int *facing);
extern "C" int __stdcall can_do_work_at(int work, int x, int y, int layer,
                                        const Position *position, const RECT *edges, int own,
                                        int any);

#define GROUND g_ground_height
const DWORD BRIDGE = 5;                 // the ground's kind under one
const DWORD TAKEN = 0x7000;             // what stands on a tile on the surface
const DWORD TUNNEL = 0x80000;
const int TUNNELS_GROUND = 0x800;

static __forceinline void show(int what, int x, int y, int layer)
{
    if (g_map_level == g_current_level)
        redraw_map_tile(what, x, y, layer);
}

// An object made, by its constructor
static __forceinline ConstructionSite *make_site()
{
    ConstructionSite *site = (ConstructionSite *)allocate_cleared(sizeof(ConstructionSite));
    return site ? site->construct() : 0;
}

static __forceinline Scenery *make_part()
{
    Scenery *part = (Scenery *)allocate_cleared(sizeof(Scenery));
    return part ? part->construct() : 0;
}

// A corner's terrain made the kind 3
static __forceinline void pave(int x, int y)
{
    g_terrain_kinds[y][x] = g_terrain_kinds[y][x] & ~7 | 3;
    show(8, x, y, 0);
}

static __forceinline void set_edges(RECT &edges, int left, int top, int right, int bottom)
{
    edges.left = left;
    edges.top = top;
    edges.right = right;
    edges.bottom = bottom;
}

// What stands on a tile, in a layer; 4 is a building
static __forceinline int standing(int x, int y, int layer)
{
    return g_tiles[y][x] >> (BYTE)(layer * 3 + 12) & 7;
}

// Whether there's a building on one of the four tiles about a corner
static __forceinline int by_building(int x, int y, int layer)
{
    return standing(x, y, layer) == 4 || standing(x - 1, y, layer) == 4
           || standing(x, y - 1, layer) == 4 || standing(x - 1, y - 1, layer) == 4;
}

// A corner's height, and with it that of what stands there, if nothing does
static __forceinline void set_height(int x, int y, int layer, int height)
{
    GROUND[y][x] = (WORD)height;
    show(2, x, y, 0);
    if (standing(x, y, layer) == 0
        && (layer != 0 || (g_tiles[y][x] & 15) != BRIDGE))
        g_heights_reached[layer][y][x] = (WORD)height;
}

// How much a step changes a corner by: a hundredth of the way, at least 1
static __forceinline void set_step(CornerHeight *corner)
{
    corner->step = (BYTE)(corner->to_rise / 100);
    if (corner->step == 0) {
        if (corner->to_rise > 0)
            corner->step = 1;
        else if (corner->to_rise < 0)
            corner->step = 0xff;
    }
}

// The tiles about one, in the level's edges
static __forceinline void tiles_about(const RECT &area, int x, int y, RECT *around)
{
    around->left = x < area.left ? area.left : x;
    around->right = x + 1 >= area.right ? area.right - 1 : x + 1;
    around->top = y < area.top ? area.top : y;
    around->bottom = y + 1 >= area.bottom ? area.bottom - 1 : y + 1;
}

// --- its work begun -------------------------------------------------------------

// Whether the player still has to pay for what's put down (a macro: as a
// function it's other code)
#define UNPAID(vehicle, object)                                                \
    ((object)->entry_values[0x10 / 4] && !vehicle->player_part()->money)

// Each begins one kind of work: 2 if it's begun, 1 if the player can't pay for it
// yet, 0 if it can't be done. A building put down, on its site if it has one
static __forceinline BYTE begin_building(BuilderVehicle *vehicle)
{
    if (!vehicle->building_made)
        return 1;
    if (UNPAID(vehicle, vehicle->building_made))
        return 1;
    if (vehicle->building_made) {
        Position place(vehicle->building_x, vehicle->building_y, vehicle->building_layer);
        if (((Building *)vehicle->building_made)->can_stand_at(&place, vehicle->building_direction >> 6, 0)) {
            if (vehicle->building_or_site) {
                ((PlacedObject *)vehicle->building_or_site)->set_seen_by(vehicle->players_seeing());
                if (vehicle->building_or_site != vehicle->building_made) {
                    Position at(vehicle->building_x, vehicle->building_y, vehicle->building_layer);
                    ((PlacedObject *)vehicle->building_or_site)
                        ->FUN_0054b720_s322(vehicle->building_made, &at, vehicle->building_direction, 1, 0);
                }
                vehicle->building_or_site->put_at_tile(vehicle->building_x, vehicle->building_y,
                    vehicle->building_layer, vehicle->building_direction, 1);
            }
            clear(vehicle->building_made, 0);
            return 2;
        }
    }
    if (vehicle->building_made)
        vehicle->player_part()->FUN_004cc8e0(vehicle->building_x, vehicle->building_y,
            vehicle->building_layer, vehicle->building_direction, vehicle->building_made->entry_id, 0);
    clear(vehicle->building_made, 0);
    clear(vehicle->building_or_site, 0);
    return 0;
}

// A piece of a wall, or an end of a laser wall (field_1b8), at its first point
static __forceinline BYTE begin_wall(BuilderVehicle *vehicle)
{
    int piece;
    int facing;
    if (vehicle->field_1b8 == 0) {
        if (vehicle->points.count <= 0)
            return 0;
        if (!can_do_work_at(vehicle->work, vehicle->points.elements[0].x,
                            vehicle->points.elements[0].y, vehicle->layer(), &vehicle->position,
                            &vehicle->player_part()->get_level()->edges, 1, 1))
            return 0;
        int next_x = -1;
        int next_y = -1;
        if (vehicle->values()->field_c8 == -1)
            return 0;
        if (vehicle->points.count >= 2) {
            next_x = vehicle->points.elements[1].x;
            next_y = vehicle->points.elements[1].y;
        }
        FUN_004bf670(vehicle->values()->field_c8, vehicle->points.elements[0].x,
                     vehicle->points.elements[0].y, next_x, next_y, &piece, &facing);
        PlacedObject *wall = (PlacedObject *)
            make_map_object((vehicle->values()->field_c8 & 0xffff0000) + piece, 0, 1);
        if (UNPAID(vehicle, wall)) {
            wall->give_up();
            return 1;
        }
        int entry = wall->entry_values[0x5c / 4];
        if (entry != -1) {
            ConstructionSite *site = make_site();
            site->make_from_entry(entry);
            site->set_seen_by(vehicle->players_seeing());
            site->set_paying_part(vehicle->player_part());
            Position at(vehicle->points.elements[0].x, vehicle->points.elements[0].y,
                        vehicle->layer());
            site->FUN_0054b720_s322(wall, &at, facing, 0, 0);
            site->put_at_tile(vehicle->points.elements[0].x, vehicle->points.elements[0].y,
                              vehicle->layer(), facing, 1);
            hold(vehicle->building_or_site, (MapObject *)site);
            site->give_up();
        } else {
            wall->set_seen_by(vehicle->players_seeing());
            wall->put_at_tile(vehicle->points.elements[0].x, vehicle->points.elements[0].y,
                              vehicle->layer(), facing, 1);
            hold(vehicle->building_or_site, (MapObject *)wall);
        }
        wall->give_up();
        return 2;
    } else {
        if (vehicle->points.count <= 0)
            return 0;
        if (!can_do_work_at(vehicle->work, vehicle->points.elements[0].x,
                            vehicle->points.elements[0].y, vehicle->layer(), &vehicle->position,
                            &vehicle->player_part()->get_level()->edges, 1, 1))
            return 0;
        if (vehicle->values()->field_c8 == -1)
            return 0;
        PlacedObject *made =
            (PlacedObject *)make_map_object(vehicle->values()->field_c8, vehicle->player_part(), 1);
        if (UNPAID(vehicle, made)) {
            made->give_up();
            return 1;
        }
        int entry = made->entry_values[0xac / 4];
        if (entry != -1) {
            PlacedObject *site =
                (PlacedObject *)make_map_object(entry, vehicle->player_part(), 1);
            site->set_seen_by(vehicle->players_seeing());
            Position at(vehicle->points.elements[0].x, vehicle->points.elements[0].y,
                        vehicle->layer());
            site->FUN_0054b720_s322(made, &at, 0, 0, 0);
            site->put_at_tile(vehicle->points.elements[0].x, vehicle->points.elements[0].y,
                              vehicle->layer(), 0, 1);
            hold(vehicle->new_wall, (MapObject *)made);
            hold(vehicle->building_or_site, (MapObject *)site);
            site->give_up();
        } else {
            hold(vehicle->new_wall, (MapObject *)made);
            made->set_seen_by(vehicle->players_seeing());
            made->put_at_tile(vehicle->points.elements[0].x, vehicle->points.elements[0].y,
                              vehicle->layer(), 0, 1);
            hold(vehicle->building_or_site, (MapObject *)made);
        }
        made->give_up();
        return 2;
    }
}

// The corners whose ground is dug away, paved first
static __forceinline BYTE begin_ditch(BuilderVehicle *vehicle)
{
    if (vehicle->points.count <= 0)
        return 0;
    if (vehicle->values()->field_e0 == 0)
        return 0;
    vehicle->work_ticks = vehicle->values()->field_e0;
    vehicle->FUN_00445d20();
    vehicle->FUN_00446fe0();
    int count = vehicle->corners_to_change.count;
    if (count <= 0)
        return 0;
    for (int i = 0; i < count; i++)
        pave(vehicle->corners_to_change.elements[i].x, vehicle->corners_to_change.elements[i].y);
    int x = vehicle->points.elements[0].x;
    int y = vehicle->points.elements[0].y;
    RECT tiles;
    set_edges(tiles, x - 3, y - 3, x + 4, y + 4);
    vehicle->player_part()->get_level()->ground_changed(&tiles, 0);
    return 2;
}

// The corners about its first point that corners_left has a bit for
static __forceinline BYTE begin_flattening(BuilderVehicle *vehicle)
{
    if (vehicle->points.count <= 0)
        return 0;
    RECT area = vehicle->player_part()->get_level()->edges;
    int x = vehicle->points.elements[0].x;
    int y = vehicle->points.elements[0].y;
    RECT around;
    tiles_about(area, x, y, &around);
    for (int row = around.top; row <= around.bottom; row++)
        for (int column = around.left; column <= around.right; column++)
            if (vehicle->corners_left & 1 << ((row - y) * 2 + column - x))
                pave(column, row);
    RECT tiles;
    set_edges(tiles, around.left - 1, around.top - 1, around.right + 2, around.bottom + 2);
    vehicle->player_part()->get_level()->ground_changed(&tiles, 0);
    return 2;
}

// A bridge's ground made ready (field_204 or field_208), or its part at the point
// it's at
static __forceinline BYTE begin_bridge(BuilderVehicle *vehicle)
{
    int piece;
    int facing;
    if (vehicle->field_204 || vehicle->field_208) {
        int any = 0;
        int i;
        for (i = 0; i < vehicle->corner_count; i++) {
            CornerHeight *corner = &vehicle->corners_to_change.elements[i];
            if (corner->corner_kind == 1) {
                any = 1;
                pave(corner->x, corner->y);
            }
        }
        if (vehicle->field_208)
            for (i = 0; i < vehicle->corner_count; i++) {
                CornerHeight *corner = &vehicle->corners_to_change.elements[i];
                int ground = GROUND[corner->y][corner->x];
                if (corner->corner_kind == 1) {
                    corner->to_rise = vehicle->bridge_height - ground;
                    set_step(corner);
                } else if (ground > vehicle->bridge_height - 0x20) {
                    corner->to_rise = vehicle->bridge_height - ground - 0x20;
                    set_step(corner);
                } else {
                    corner->to_rise = 0;
                    corner->step = 0;
                }
            }
        if (!any)
            return 2;
        vehicle->player_part()->get_level()->ground_changed(&vehicle->changed_area, 0);
        return 2;
    }
    if (vehicle->points.count <= 0 || vehicle->point_index >= vehicle->points.count)
        return 0;
    Position *point = &vehicle->points.elements[vehicle->point_index];
    DWORD cell = g_tiles[point->y][point->x];
    if (((cell & TAKEN) || (cell & 15) == BRIDGE)
        && (point->x != vehicle->tile_x() || point->y != vehicle->tile_y()))
        return 0;
    if (vehicle->values()->field_d0 == -1)
        return 0;
    // The way its end goes, if it's one, and what the part keeps of it
    int way, kept;
    if (point->z == 1) {
        way = kept = -1;
        bridge_piece_at(&vehicle->points, vehicle->point_index, -1, vehicle->bridge_height, &piece,
            &facing);
    } else if (point->z == 2) {
        if (vehicle->point_index == 0 || vehicle->point_index == 1 && vehicle->work == 5) {
            kept = way = (signed char)vehicle->bridge_start_way;
            bridge_piece_at(&vehicle->points, vehicle->point_index, way, vehicle->bridge_height, &piece,
                &facing);
        } else {
            way = (signed char)vehicle->bridge_end_way;
            kept = -1;
            vehicle->field_210 = 1;
            bridge_piece_at(&vehicle->points, vehicle->point_index, way, vehicle->bridge_height, &piece,
                &facing);
            if (vehicle->last_point.z == 0xffff) {
                vehicle->last_point.x = vehicle->points.elements[vehicle->point_index].x;
                vehicle->last_point.y = vehicle->points.elements[vehicle->point_index].y;
                vehicle->last_point.z = (signed char)vehicle->bridge_end_way;
                vehicle->point_before_last.z = 0xffff;
            } else {
                vehicle->point_before_last.x = vehicle->points.elements[vehicle->point_index].x;
                vehicle->point_before_last.y = vehicle->points.elements[vehicle->point_index].y;
                vehicle->point_before_last.z = (signed char)vehicle->bridge_end_way;
            }
        }
    } else {
        clear(vehicle->building_or_site, 0);
        return 0;
    }
    int part_entry = (vehicle->values()->field_d0 & 0xffff0000) + piece;
    Scenery *part = make_part();
    part->make_from_entry(part_entry);
    if (UNPAID(vehicle, part)) {
        part->give_up();
        return 1;
    }
    int entry = part->entry_values[0x5c / 4];
    if (entry != -1) {
        ConstructionSite *site = make_site();
        site->make_from_entry(entry);
        site->set_paying_part(vehicle->player_part());
        site->FUN_0043a0b0(vehicle->bridge_height, (signed char)kept);
        Position at(vehicle->points.elements[vehicle->point_index].x,
                    vehicle->points.elements[vehicle->point_index].y, 0);
        site->FUN_0054b720_s322(part, &at, facing, 0, 0);
        site->set_seen_by(vehicle->players_seeing());
        site->lower_tile_corners(vehicle->points.elements[vehicle->point_index].x,
            vehicle->points.elements[vehicle->point_index].y, vehicle->bridge_height, way);
        site->put_at_tile(vehicle->points.elements[vehicle->point_index].x,
                          vehicle->points.elements[vehicle->point_index].y, 0, facing, 1);
        hold(vehicle->building_or_site, (MapObject *)site);
        site->give_up();
    } else {
        part->set_seen_by(vehicle->players_seeing());
        part->lower_tile_corners(vehicle->points.elements[vehicle->point_index].x,
            vehicle->points.elements[vehicle->point_index].y, vehicle->bridge_height, way);
        part->put_bridge_part(vehicle->points.elements[vehicle->point_index].x,
                              vehicle->points.elements[vehicle->point_index].y, facing,
                               vehicle->bridge_height,
                              (BYTE)kept);
        hold(vehicle->building_or_site, (MapObject *)part);
    }
    part->give_up();
    return 2;
}

// What the command 0x24 asks for: a tile's ground made the kind 4
static __forceinline BYTE begin_ground_4(BuilderVehicle *vehicle)
{
    if (vehicle->points.count <= 0)
        return 0;
    if (vehicle->values()->field_d8 == 0)
        return 0;
    int x = vehicle->points.elements[0].x;
    int y = vehicle->points.elements[0].y;
    int on = vehicle->layer();
    if (on == 0) {
        if ((g_tiles[y][x] & 15) == 4)
            return 0;
        g_tiles[y][x] = g_tiles[y][x] & ~0xb | 4;
        show(1, x, y, 0);
    } else {
        g_tiles[y][x] &= ~(1 << (vehicle->layer() + 0x12));
        show(1, x, y, on);
        show(1, x, y, on);
    }
    x = vehicle->points.elements[0].x;
    y = vehicle->points.elements[0].y;
    RECT tiles;
    set_edges(tiles, x - 1, y - 1, x + 2, y + 2);
    vehicle->player_part()->get_level()->ground_changed(&tiles, 0);
    vehicle->work_ticks = vehicle->values()->field_d8;
    return 2;
}

BYTE BuilderVehicle::FUN_0043cbb0()
{
    switch (work) {
    case 1:
        return begin_building(this);
    case 2:
        return begin_wall(this);
    case 3:
        return begin_ditch(this);
    case 4:
        return begin_flattening(this);
    case 5:
    case 6:
        return begin_bridge(this);
    case 7:
    case 8:
        if (values()->field_e4 == 0)
            return 0;
        work_ticks = values()->field_e4;
        return 2;
    case 9:
        return begin_ground_4(this);
    }
    return 0;
}

// --- a tick of it ---------------------------------------------------------------

// MFC's RemoveAt of one corner, inline
static __forceinline void remove_corner(GroundPointArray *corners, int index)
{
    int move = corners->count - index - 1;
    if (move)
        memcpy(&corners->elements[index], &corners->elements[index + 1],
               move * sizeof *corners->elements);
    corners->count--;
}

// The way a bridge's end goes written in its part
static __forceinline void tell_end(Position *end)
{
    if ((short)end->z != -1) {
        Scenery *part = 0;
        bridge_part_at(end->x, end->y, 0, &part);
        if (part)
            part->set_way((BYTE)end->z);
        end->z = 0xffff;
        let_go(part);
    }
}

// As high as the ground at a corner of its second array
static __forceinline int ground_at(const CornerHeight *corner, int layer)
{
    return layer ? TUNNELS_GROUND : GROUND[corner->y][corner->x];
}

// Each goes on with one kind of work for a tick: 1 as long as there's more to do
static __forceinline int go_on_building(BuilderVehicle *vehicle)
{
    if (!vehicle->building_or_site)
        return 0;
    if (vehicle->building_or_site->flags & 2) {
        if (IS_A(vehicle->building_or_site, OBJECT_BUILDING)) {
            Building *building = (Building *)vehicle->building_or_site;
            if (building->building_kind == BUILDING_COPULA && building->state == 0x13
                && !(building->building_flags & 7))
                return 1;
        } else if (((PlacedObject *)vehicle->building_or_site)->FUN_0049bd90_s323()) {
            return 1;
        }
    }
    clear(vehicle->building_or_site, 0);
    return 0;
}

// The corners about its first point brought to one height by steps, and at the
// end, whatever they lack, at once
static __forceinline int go_on_flattening(BuilderVehicle *vehicle)
{
    if (vehicle->work_ticks > 0) {
        vehicle->work_ticks--;
        if (vehicle->points.count) {
            int on = vehicle->layer();
            RECT area = vehicle->player_part()->get_level()->edges;
            int x = vehicle->points.elements[0].x;
            int y = vehicle->points.elements[0].y;
            RECT around;
            tiles_about(area, x, y, &around);
            for (int row = around.top; row <= around.bottom; row++)
                for (int column = around.left; column <= around.right; column++) {
                    int bit = 1 << ((row - y) * 2 + column - x);
                    if (!(vehicle->corners_left & bit))
                        continue;
                    int now = on ? TUNNELS_GROUND : GROUND[row][column];
                    int height = vehicle->level_height;
                    if (absolute(now - height) > vehicle->height_step) {
                        height = now > height ? now - vehicle->height_step : now + vehicle->height_step;
                        if (!by_building(column, row, on) && absolute(vehicle->height_step) < 0x40)
                            set_height(column, row, on, height);
                    } else {
                        if (!by_building(column, row, on) && absolute(height - now) < 0x40)
                            set_height(column, row, on, height);
                        vehicle->corners_left &= ~bit;
                    }
                }
            return 1;
        }
    } else if (vehicle->work_ticks == 0) {
        vehicle->work_ticks = -1;
        if (vehicle->points.count) {
            int on = vehicle->layer();
            RECT area = vehicle->player_part()->get_level()->edges;
            int x = vehicle->points.elements[0].x;
            int y = vehicle->points.elements[0].y;
            RECT around;
            tiles_about(area, x, y, &around);
            for (int row = around.top; row <= around.bottom; row++)
                for (int column = around.left; column <= around.right; column++) {
                    if (!(vehicle->corners_left & 1 << ((row - y) * 2 + column - x)))
                        continue;
                    if (!by_building(column, row, on)
                        && absolute(vehicle->level_height - GROUND[row][column]) < 0x40)
                        set_height(column, row, on, vehicle->level_height);
                }
            RECT tiles;
            set_edges(tiles, around.left - 3, around.top - 3, around.right + 4,
                      around.bottom + 4);
            vehicle->player_part()->get_level()->ground_changed(&tiles, 0);
            vehicle->make_way_off();
        }
    }
    return 0;
}

static __forceinline int go_on_ground_4(BuilderVehicle *vehicle)
{
    if (vehicle->work_ticks > 0) {
        vehicle->work_ticks--;
        return 1;
    }
    if (vehicle->work_ticks == 0)
        vehicle->work_ticks = -1;
    return 0;
}

// A laser wall's end, once it stands, is led on to from the one before
static __forceinline int go_on_wall(BuilderVehicle *vehicle)
{
    if (!vehicle->building_or_site)
        return 0;
    if (vehicle->building_or_site->flags & 2) {
        if (((PlacedObject *)vehicle->building_or_site)->FUN_0049bd90_s323())
            return 1;
        if (vehicle->field_1b8 == 1) {
            if (vehicle->last_wall && vehicle->new_wall)
                ((Building *)vehicle->new_wall)
                    ->FUN_0042bc20((Building *)vehicle->last_wall, 0);
            hold(vehicle->last_wall, vehicle->new_wall);
            clear(vehicle->new_wall, 0);
        }
    }
    clear(vehicle->building_or_site, 0);
    return 0;
}

// The ground dug away by steps; at the end what each corner lacks at once
static __forceinline int go_on_ditch(BuilderVehicle *vehicle)
{
    if (vehicle->work_ticks > 0) {
        vehicle->work_ticks--;
        int count = vehicle->corners_to_change.count;
        for (int i = 0; i < count;) {
            int now = ground_at(&vehicle->corners_to_change.elements[i], vehicle->layer());
            CornerHeight *corner = &vehicle->corners_to_change.elements[i];
            int height = (signed char)corner->step + now;
            if (height < 0)
                height = 0;
            if (!by_building(corner->x, corner->y, vehicle->layer())
                && absolute(height - now) < 0x40)
                set_height(corner->x, corner->y, vehicle->layer(), height);
            vehicle->corners_to_change.elements[i].field_8
                += (signed char)vehicle->corners_to_change.elements[i].step;
            if (absolute(vehicle->corners_to_change.elements[i].field_8)
                < absolute(vehicle->corners_to_change.elements[i].to_rise)) {
                i++;
            } else {
                remove_corner(&vehicle->corners_to_change, i);
                count--;
            }
        }
        return 1;
    }
    if (vehicle->work_ticks == 0 && vehicle->points.count) {
        vehicle->work_ticks = -1;
        int count = vehicle->corners_to_change.count;
        for (int i = 0; i < count; i++) {
            int now = ground_at(&vehicle->corners_to_change.elements[i], vehicle->layer());
            CornerHeight *corner = &vehicle->corners_to_change.elements[i];
            int height = corner->to_rise - corner->field_8 + now;
            if (height < 0)
                height = 0;
            if (!by_building(corner->x, corner->y, vehicle->layer())
                && absolute(height - now) < 0x40)
                set_height(corner->x, corner->y, vehicle->layer(), height);
        }
        if (vehicle->corners_to_change.count > 0)
            vehicle->corners_to_change.count = 0;
        int x = vehicle->points.elements[0].x;
        int y = vehicle->points.elements[0].y;
        RECT tiles;
        set_edges(tiles, x - 3, y - 3, x + 4, y + 4);
        vehicle->player_part()->get_level()->ground_changed(&tiles, 0);
        vehicle->make_way_off();
    }
    return 0;
}

// The part of a bridge that's going up; or the ground at its ends brought to its
// height as a ditch's is
static __forceinline int go_on_bridge(BuilderVehicle *vehicle)
{
    if (!vehicle->field_204 && !vehicle->field_208) {
        if (!vehicle->building_or_site)
            return 0;
        if (vehicle->building_or_site->flags & 2
            && ((PlacedObject *)vehicle->building_or_site)->FUN_0049bd90_s323())
            return 1;
        clear(vehicle->building_or_site, 0);
        return 0;
    }
    if (vehicle->work_ticks > 0) {
        vehicle->work_ticks--;
        for (int i = 0; i < vehicle->corner_count;) {
            int now = ground_at(&vehicle->corners_to_change.elements[i], vehicle->layer());
            CornerHeight *corner = &vehicle->corners_to_change.elements[i];
            int height = (signed char)corner->step + now;
            if (height < 0)
                height = 0;
            if (absolute(now - height) < 0x40)
                set_height(corner->x, corner->y, vehicle->layer(), height);
            vehicle->corners_to_change.elements[i].field_8
                += (signed char)vehicle->corners_to_change.elements[i].step;
            if (absolute(vehicle->corners_to_change.elements[i].field_8)
                < absolute(vehicle->corners_to_change.elements[i].to_rise)) {
                i++;
            } else {
                remove_corner(&vehicle->corners_to_change, i);
                vehicle->corner_count--;
            }
        }
        return 1;
    }
    if (vehicle->work_ticks != 0)
        return 0;
    vehicle->work_ticks = -1;
    while (vehicle->corner_count > 0) {
        int now = ground_at(vehicle->corners_to_change.elements, vehicle->layer());
        CornerHeight *corner = vehicle->corners_to_change.elements;
        int height = corner->to_rise - corner->field_8 + now;
        if (height < 0)
            height = 0;
        if (absolute(now - height) < 0x80)
            set_height(corner->x, corner->y, vehicle->layer(), height);
        remove_corner(&vehicle->corners_to_change, 0);
        vehicle->corner_count--;
    }
    if (vehicle->field_208) {
        tell_end(&vehicle->last_point);
        tell_end(&vehicle->point_before_last);
    }
    vehicle->player_part()->get_level()->ground_changed(&vehicle->changed_area, 0);
    return 0;
}

// A tile of a tunnel opened when its time is up
static __forceinline int go_on_tunnel(BuilderVehicle *vehicle)
{
    if (vehicle->work_ticks > 0) {
        vehicle->work_ticks--;
        return 1;
    }
    if (vehicle->work_ticks != 0)
        return 0;
    vehicle->work_ticks = -1;
    if (vehicle->point_index >= vehicle->points.count)
        return 0;
    int x = vehicle->points.elements[vehicle->point_index].x;
    int y = vehicle->points.elements[vehicle->point_index].y;
    if (!(g_tiles[y][x] & TUNNEL))
        g_tunnel_heights[y][x] -= 0x200;
    g_tiles[y][x] |= TUNNEL;
    show(1, x, y, 1);
    show(1, x, y, 1);
    // Its ends look like one another, and what's between by turns
    int look = vehicle->values()->field_d4;
    if (!(vehicle->work == 8 && (vehicle->point_index == 0
        || vehicle->point_index == vehicle->points.count - 1))
        && !(vehicle->work == 7 && (vehicle->point_index <= 1
        || vehicle->point_index >= vehicle->points.count - 2)))
        look += vehicle->point_index % 4;
    g_tunnel_tile_looks[y][x] = (BYTE)look;
    RECT tiles;
    set_edges(tiles, x - 1, y - 1, x + 2, y + 2);
    vehicle->player_part()->get_level()->ground_changed(&tiles, 1);
    return 0;
}

int BuilderVehicle::FUN_0043e0b0()
{
    switch (work) {
    case 1:
        return go_on_building(this);
    case 2:
        return go_on_wall(this);
    case 3:
        return go_on_ditch(this);
    case 4:
        return go_on_flattening(this);
    case 5:
    case 6:
        return go_on_bridge(this);
    case 7:
    case 8:
        return go_on_tunnel(this);
    case 9:
        return go_on_ground_4(this);
    }
    return 0;
}

// --- a bridge's points ----------------------------------------------------------

// MFC's Add for a corner to be so high
static __forceinline void add_corner(GroundPointArray *corners, const Corner &at, int kind,
                                     int height)
{
    CornerHeight corner((BYTE)at.x, (BYTE)at.y, (BYTE)kind);
    corner.to_rise = height - GROUND[at.y][at.x];
    set_step(&corner);
    int index = corners->count;
    corners->FUN_0044c530(index + 1, -1, 1);
    corners->elements[index] = corner;
}

// One at a bridge's end, and the one under it, if that's too high: under a
// level found once for all of them, or under the end's own
static __forceinline void add_end(GroundPointArray *corners, const Corner &end,
                                  const Corner &under, int height, int under_height)
{
    add_corner(corners, end, 1, height);
    if (GROUND[under.y][under.x] > under_height)
        add_corner(corners, under, 2, under_height);
}

static __forceinline void add_end(GroundPointArray *corners, const Corner &end,
                                  const Corner &under, int height)
{
    add_corner(corners, end, 1, height);
    if (GROUND[under.y][under.x] > height - 0x20)
        add_corner(corners, under, 2, height - 0x20);
}

// The points from the first of no use on taken out
static __forceinline void drop_points(PositionArray *points)
{
    for (int i = 0; i < points->count; i++)
        if (points->elements[i].z == 0) {
            int count = points->count - i;
            int move = points->count - count - i;
            if (move)
                memcpy(&points->elements[i], &points->elements[i + count],
                       move * sizeof *points->elements);
            points->count -= count;
            break;
        }
}

// What its heading is off by as it works, by the work
static __forceinline BYTE heading_off(const BuilderValues *values, int work)
{
    switch (work) {
    case 1:
    case 2:
    case 5:
    case 6:
        return (BYTE)values->field_e8;
    case 3:
        return (BYTE)values->field_f0;
    case 4:
    case 7:
    case 8:
    case 9:
        return (BYTE)values->working_heading;
    }
    return 0;
}

// Which way it goes from two tiles beside each other: 0 or 1 down or up, 2 or
// 3 right or left
static __forceinline int way_of(const Position &a, const Position &b, int dx, int dy)
{
    if (absolute(a.y - b.y) == 0)
        return dy > 0 ? 0 : 1;
    if (absolute(a.x - b.x) == 0)
        return dx > 0 ? 2 : 3;
    return -1;
}

static __forceinline int way_of(int dx, int dy)
{
    if (absolute(dx) > absolute(dy))
        return dx > 0 ? 2 : 3;
    return dy > 0 ? 0 : 1;
}

// Where it stands for its first point, on a tile found; it turns to another
#define STAND(found, to_x, to_y)                                                                  \
    work_x = (BYTE)found.x;                                                                       \
    work_y = (BYTE)found.y;                                                                       \
    work_layer = 0;                                                                               \
    work_heading = (BYTE)angle_of((to_x) - (BYTE)found.x, (to_y) - (BYTE)found.y);

// The bridge's points begun again
#define BEGIN_POINTS()                                                                            \
    last_point.z = 0xffff;                                                                        \
    point_before_last.z = 0xffff;                                                                 \
    field_204 = 0;                                                                                \
    field_208 = 0;                                                                                \
    point_index = 0;                                                                              \
    corner_count = 0;                                                                             \
    field_210 = 0;                                                                                \
    points.set_size_called(0, -1, 1);

// Two tiles wide
int BuilderVehicle::FUN_00447450(int x, int y, int z, int to_x, int to_y, int to_z)
{
    Position from(x, y, z);
    Position to(to_x, to_y, to_z);
    BEGIN_POINTS()
    if (!plan_bridge(by_value(from), by_value(to), &points, &bridge_height))
        return 0;
    drop_points(&points);
    if (points.count < 2)
        return 0;
    int dx = to.x - from.x;
    int dy = to.y - from.y;
    Position *points = this->points.elements;
    bridge_start_way = (BYTE)way_of(points[0], points[1], dx, dy);
    int i;
    for (i = 2; i < this->points.count; i++)
        if (points[i].z == 2)
            break;
    if (i < this->points.count - 1)
        bridge_end_way = (BYTE)way_of(points[i], points[i + 1], -dx, -dy);
    else
        bridge_end_way = 0xff;
    Position before(0, 0, 0);
    Position second_before(0, 0, 0);
    int first_on = (g_tiles[points[0].y][points[0].x] & 15) == BRIDGE;
    int second_on = (g_tiles[points[1].y][points[1].x] & 15) == BRIDGE;
    Corner end[3], under[3];
    if (!first_on || !second_on) {
        before = points[0];
        second_before = points[1];
        if (absolute(points[1].y - points[0].y) == 0) {
            if (dy > 0) {
                before.y--;
                second_before.y--;
            } else {
                before.y++;
                second_before.y++;
            }
        } else {
            if (dx > 0) {
                before.x--;
                second_before.x--;
            } else {
                before.x++;
                second_before.x++;
            }
        }
        int used[3];
        find_corners(points[0], points[1], dx, dy, end, under);
        find_used(points[0], points[1], !first_on, !second_on, used);
        RECT around;
        find_edges(end, used, &around);
        changed_area.left = around.left - 3;
        changed_area.right = around.right + 4;
        changed_area.top = around.top - 3;
        changed_area.bottom = around.bottom + 4;
        if (corners_to_change.count > 0)
            corners_to_change.count = 0;
        if (used[0])
            add_end(&corners_to_change, end[0], under[0], bridge_height);
        if (used[1])
            add_end(&corners_to_change, end[1], under[1], bridge_height);
        if (used[2])
            add_end(&corners_to_change, end[2], under[2], bridge_height);
        corner_count = corners_to_change.count;
    }
    for (i = 2; i < this->points.count; i++)
        if (this->points.elements[i].z == 2)
            break;
    if (i < this->points.count - 1) {
        points = &this->points.elements[i];
        if (points[0].z == 2 && points[1].z == 2) {
            find_corners(points[0], points[1], dx > 0 ? 0 : 1, dy > 0 ? 0 : 1, end, under);
            add_end(&corners_to_change, end[0], under[0], bridge_height);
            add_end(&corners_to_change, end[1], under[1], bridge_height);
            add_end(&corners_to_change, end[2], under[2], bridge_height);
        }
    }
    Position found(0, 0, 0);
    if (first_on && second_on) {
        point_index = 2;
        if (!has_point_left())
            return 0;
        if (!find_place_for_point(point_index, &found))
            return 0;
        const Position *point = &this->points.elements[point_index];
        STAND(found, point->x, point->y)
        work_heading = (BYTE)(work_heading - heading_off(values(), work)) & 0xe0;
        return 1;
    }
    Position *stood = &before;
    if (first_on) {
        stood = &second_before;
        if (!place_beside_tile(second_before.x, second_before.y, 0, &found))
            return 0;
    } else if (!place_beside_tile(before.x, before.y, 0, &found)) {
        if (second_on)
            return 0;
        stood = &second_before;
        if (!place_beside_tile(second_before.x, second_before.y, 0, &found))
            return 0;
    }
    STAND(found, (BYTE)stood->x, (BYTE)stood->y)
    work_ticks = 100;
    field_204 = 1;
    work_heading = (BYTE)(work_heading - (BYTE)values()->working_heading) & 0xe0;
    return 1;
}

// And one
int BuilderVehicle::FUN_00449280(int x, int y, int z, int to_x, int to_y, int to_z)
{
    Position from(x, y, z);
    Position to(to_x, to_y, to_z);
    BEGIN_POINTS()
    if (!FUN_00441370(by_value(from), by_value(to), &points, &bridge_height))
        return 0;
    drop_points(&points);
    if (points.count < 1)
        return 0;
    int dx = to.x - from.x;
    int dy = to.y - from.y;
    int across = absolute(dx) > absolute(dy);
    int onward = across ? dx > 0 : dy > 0;
    bridge_start_way = (BYTE)way_of(dx, dy);
    int i;
    for (i = 1; i < points.count; i++)
        if (points.elements[i].z == 2)
            break;
    if (i < points.count)
        bridge_end_way = (BYTE)way_of(-dx, -dy);
    else
        bridge_end_way = 0xff;
    int under_level = bridge_height - 0x20;     // once; the level itself is read for each corner
    Position before(0, 0, 0);
    Corner end[2], under[2];
    Position *first = points.elements;
    if ((g_tiles[first->y][first->x] & 15) != BRIDGE) {
        before = *first;
        if (absolute(dx) > absolute(dy)) {
            if (dx > 0)
                before.x--;
            else
                before.x++;
        } else {
            if (dy > 0)
                before.y--;
            else
                before.y++;
        }
        find_ends(first->x, first->y, across, onward, end, under);
        changed_area.left = least(end[0].x, end[1].x) - 3;
        changed_area.right = most(end[0].x, end[1].x) + 4;
        changed_area.top = least(end[0].y, end[1].y) - 3;
        changed_area.bottom = most(end[0].y, end[1].y) + 4;
        if (corners_to_change.count > 0)
            corners_to_change.count = 0;
        add_end(&corners_to_change, end[0], under[0], bridge_height, under_level);
        add_end(&corners_to_change, end[1], under[1], bridge_height, under_level);
        corner_count = corners_to_change.count;
    }
    for (i = 1; i < points.count; i++)
        if (points.elements[i].z == 2)
            break;
    if (i < points.count) {
        find_ends(points.elements[i].x, points.elements[i].y, across, !onward,
                  end, under);
        add_end(&corners_to_change, end[0], under[0], bridge_height, under_level);
        add_end(&corners_to_change, end[1], under[1], bridge_height, under_level);
    }
    Position found(0, 0, 0);
    first = points.elements;
    if ((g_tiles[first->y][first->x] & 15) == BRIDGE) {
        point_index = 1;
        if (!has_point_left())
            return 0;
        if (!find_place_for_point(point_index, &found))
            return 0;
        const Position *point = &points.elements[point_index];
        STAND(found, point->x, point->y)
        work_heading = (BYTE)(work_heading - heading_off(values(), work)) & 0xe0;
        return 1;
    }
    if (!place_beside_tile(before.x, before.y, 0, &found))
        return 0;
    STAND(found, before.x, before.y)
    work_ticks = 100;
    field_204 = 1;
    work_heading = (BYTE)(work_heading - (BYTE)values()->working_heading) & 0xe0;
    return 1;
}
