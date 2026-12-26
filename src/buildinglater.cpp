// The buildings (Building, src/building.h): what they do as a vehicle
// comes in and leaves, as they're destroyed or hung from a transport, and
// which of their units is free.
#include <windows.h>
#include "building.h"
#include "buildingstate.h"
#include "lists.h"
#include "params.h"
#include "effects.h"
#include "weapon.h"
#include "interface.h"
#include "buildingkind.h"
#include "commandnumbers.h"
#include "race.h"
#include "objectkind.h"
#include "footprint.h"

extern "C" WORD g_ground_height[256][256];  // the ground's height, by tile

class SelectionCommandArrayBase { public: static const Vftable vftable; };

// The null object the game stores in a slot it clears: 0, in .rdata
static CountedObject *const g_null_object_building = 0;

struct Edges : public RECT {
    __forceinline Edges(int left_, int top_, int right_, int bottom_)
    {
        left = left_;
        top = top_;
        right = right_;
        bottom = bottom_;
    }
};

// The way (0 to 7) that a step goes, whatever its length
static __forceinline int one(int value)
{
    return value < -1 ? -1 : value > 1 ? 1 : value;
}

static __forceinline int step_to(int x, int y)
{
    for (int way = 0;; way++)
        if (one(x) == g_tile_ways[way].dx && one(y) == g_tile_ways[way].dy)
            return way;
}

static __forceinline int magnitude(int value)
{
    return value < 0 ? -value : value;
}

static __forceinline int distance(int x, int y)
{
    return x > y ? y / 2 + x : x / 2 + y;
}

// --- a vehicle let in, or a tick of it ----------------------------------------

// A vehicle that asks to come in: 1 it can, 0 it can't, -1 not yet (the door
// opens). One without the building it goes with (linked_building) forgets that one.
int Building::own_let_vehicle_in(ScriptedUnit *vehicle)
{
    if (building_kind != BUILDING_RECYCLE_CENTER && (!linked_building || !(linked_building->flags & 2))) {
        clear(linked_building, g_null_object_building);
        return 0;
    }
    if (!is_on || (linked_building && !linked_building->is_on))
        return 0;
    if (leaving_vehicle && leaving_vehicle != vehicle)
        return 0;
    if (!has_passing_vehicle && linked_building && linked_building->state)
        return 0;
    if (building_kind == BUILDING_RECYCLE_CENTER && state == STATE_WORKING)
        return -1;
    if (mesh->frames(1) > 1 && state != STATE_DOOR_OPENS) {
        if (building_kind != BUILDING_RECYCLE_CENTER) {
            has_passing_vehicle = 1;
            linked_building->state = STATE_USED_BY_LINKED;
        }
        state = STATE_DOOR_OPENS;
        state_ticks = mesh->frames(1);
        set_frame(1, 0);
        return -1;
    }
    if (mesh->frames(1) <= 1) {
        if (building_kind != BUILDING_RECYCLE_CENTER) {
            has_passing_vehicle = 1;
            linked_building->state = STATE_USED_BY_LINKED;
        }
    } else if (animation_frames[1] < mesh->frames(1) - 1) {
        return -1;
    }
    hold(leaving_vehicle, (CActive *)vehicle);
    state = STATE_VEHICLE_ENTERS;
    if (building_kind != BUILDING_RECYCLE_CENTER) {
        UnitCommand *command = (UnitCommand *)vehicle->command_in_hand.object;
        if (command && command->type == COMMAND_ENTER && command->target_object == this
            && (!(vehicle->command_flags & 4) || vehicle->command_index == vehicle->commands.count - 1))
            exit_target_to_send = 1;
        else
            exit_target_to_send = 0;
    }
    return 1;
}

// The step (0 to 7) that takes a vehicle on from its tile, or what it's to do
// there: 0x80000001 wait, 0x80000002 it's in, 0x80000003 wait for the door;
// -1 none
int Building::step_through(CActive *vehicle, int from_x, int from_y)
{
    Position point(0, 0, 0);
    int direction;
    int x = vehicle->position.tile_x();
    int y = vehicle->position.tile_y();
    place_outside_door(&point, &direction);
    int to_x = point.tile_x();
    int to_y = point.tile_y();
    if (leaving_vehicle != vehicle) {
        int let_in = let_vehicle_in((ScriptedUnit *)vehicle);
        if (!let_in)
            return -1;
        if (let_in == -1)
            return 0x80000003;
    }
    if (leaving_vehicle != vehicle)
        return -1;
    switch (state) {
    case STATE_DOOR_OPENS:
        break;
    case STATE_VEHICLE_LEAVES:
        if (x == to_x && y == to_y) {
            if (vehicle->IsMoving())
                return 0x80000001;
            vehicle_has_left(vehicle);
            return 0x80000002;
        }
        return step_to(to_x - x, to_y - y);
    case STATE_VEHICLE_ENTERS:
        place_and_facing(&point, &direction);
        to_x = point.tile_x();
        to_y = point.tile_y();
        if (x == to_x && y == to_y) {
            if (vehicle->IsMoving())
                return 0x80000001;
            vehicle_has_entered(vehicle);
            break;
        }
        return step_to(to_x - x, to_y - y);
    }
    return -1;
}

// --- its units ----------------------------------------------------------------

// --- destroyed ----------------------------------------------------------------

// Its recycle percent: its own, if a script has given it one, or else the one its
// player has for its kind
int Building::own_recycle_percent()
{
    int own = CActive::get_recycle_percent();
    if (own != 0xff)
        return own;
    return player_part()->get_building_type_recycle_percent(building_kind);
}

// Taken down with those it carries and the one it goes with
void Building::take_down()
{
    if ((building_flags & BUILDING_IS_TAKEN_DOWN) && values()->kind == BUILDING_TUNNEL_ENTRANCE)
        return;
    building_flags = building_flags & ~BUILDING_IS_SOLD | BUILDING_IS_TAKEN_DOWN;
    {
        Room<ObjectArray> carried;
        carried->elements = 0;
        carried->grow_by = 0;
        carried->room = 0;
        carried->count = 0;
        set_vftable(carried.words, &ObjectArray::vftable);
        carried->set_size(this->carried.count, -1, 1);
        CountedObject **from = this->carried.elements;
        CountedObject **to = carried->elements;
        for (int n = this->carried.count; n; n--, to++, from++)
            hold(*to, *from);
        for (int i = 0; i < carried->count; i++)
            ((Building *)carried->elements[i])->take_down();
        if ((values()->kind == BUILDING_TUNNEL_ENTRANCE || building_kind == BUILDING_COPULA)
            && linked_building)
            linked_building->take_down();
        if (player_part()->player->race == RACE_LC && values()->field_c8 != -1
            && values()->base_entry == -1) {
            if (!(((BYTE *)&position.z)[1] & 0xe0)) {
                switch_off();
                player_part()->add_order_without_command(this);
                set_changed();
            } else if (!linked_building) {
                take_hit(&position, 0, 0x7fff, 3);
            }
        } else if (values()->base_entry != -1) {
            if (leaving_vehicle)
                leaving_vehicle->take_hit(&position, 0, 0x7fff, 3);
            switch_off();
            Building *ruin =
                (Building *)make_map_object(values()->base_entry, player_part(), 1);
            ruin->set_seen_by(players_seeing());
            ruin->cover = cover;
            ruin->begin_taking_down(this);
            ruin->put_at_tile(position.tile_x(), position.tile_y(), position.layer(), heading, 1);
            ruin->levelled_height = position.z;
            set_changed();
            ruin->give_up();
        } else {
            take_hit(&position, 0, 0x7fff, 3);
        }
        set_vftable(carried.words, &HeldObjectArrayBase::vftable);
        if (carried->elements) {
            destruct_held(carried->elements, carried->count, (Inline *)0);
            deallocate(carried->elements);
        }
    }
}

// --- hung from a transport ----------------------------------------------------

// Left on the ground as a wall is, at half of 100 hit points, by a transport
// that takes it
void Building::hang_to_be_taken_away()
{
    Edges edges(0, 0, 0, 0);
    is_to_be_on = 1;
    building_kind = BUILDING_WALL;
    choose_tick_function();
    set_changed();
    if (leaving_vehicle)
        leaving_vehicle->take_hit(&position, 0, 0x7fff, 3);
    if (linked_building && values()->kind == BUILDING_TUNNEL_ENTRANCE)
        linked_building->take_hit(&position, 0, 0x7fff, 3);
    int x = position.tile_x();
    int y = position.tile_y();
    set_footprint_tiles(0, -1, -1, -1, -1);
    set_tile_bits(1, x, y, heading);
    {
        unsigned cells = footprint_at(heading);
        unsigned left = cells >> 30;
        unsigned up = cells >> 28 & 3;
        cells &= 0xffff;
        int cell = 0x8000;
        for (int down = 0; down < 4; down++)
            for (int along = 0; along < 4; along++) {
                if (cell & cells)
                    g_heights_taken[down - up + y][along - left + x] |= 0x8000;
                cell >>= 1;
            }
    }
    if (max_hp() > 0)
        hit_points = GetHP() * 50 / max_hp();
    else
        hit_points = GetHP();
    max_hit_points = 50;
    flags &= ~0x10;
    make_side_panels(x, y, 0, heading);
    levelled_height = position.z;
    unsigned cells = footprint_at(heading);
    unsigned left = cells >> 30;
    unsigned up = cells >> 28 & 3;
    unsigned __int64 rows;
    turned_footprint_rows(cells & 0xffff, &rows);
    edges_of_bits(rows, x - left - 1, y - up - 1, &edges);
    edges.left -= 2;
    edges.top -= 2;
    edges.right += 3;
    edges.bottom += 3;
    player_part()->get_level()->ground_changed(&edges, 0);
}

// Let go to fall to the ground under it (STATE_FALLS)
void Building::let_fall()
{
    int height = g_ground_height[position.tile_y()][position.tile_x()];
    state = STATE_FALLS;
    levelled_height = height;
    state_ticks = 0;
    is_on = 1;
}

void Building::be_taken_away()
{
    be_destroyed();
    leave_map(0);
}

// --- its weapons that can look for targets themselves --------------------------

static __forceinline int looks_itself(MapObject *object)
{
    return IS_A(object, OBJECT_WEAPON)
        && ((Weapon *)object)->firing_kind() == 10;
}

// Told to look for targets themselves or not; with 0xff, the other than the
// first of them does
void Building::set_weapons_seek_targets(BYTE how)
{
    if (how == 0xff)
        how = (BYTE)weapons_seek_targets() == 0;
    for (int i = 0; i < 4; i++) {
        MapObject *weapon = child(i);
        if (!weapon)
            continue;
        if (looks_itself(weapon))
            ((Weapon *)weapon)->set_seeks_targets(how);
        weapon = weapon->child(0);
        if (weapon && looks_itself(weapon))
            ((Weapon *)weapon)->set_seeks_targets(how);
    }
}

// Whether the first of them does
int Building::weapons_seek_targets()
{
    for (int i = 0; i < 4; i++) {
        MapObject *weapon = child(i);
        if (!weapon)
            continue;
        if (looks_itself(weapon))
            return ((Weapon *)weapon)->seeks_targets;
        weapon = weapon->child(0);
        if (weapon && looks_itself(weapon))
            return ((Weapon *)weapon)->seeks_targets;
    }
    return 0;
}

// Whether a command is one it can be given
int Building::own_has_command(int command)
{
    Room<SelectionCommandArray> commands;
    commands->elements = 0;
    commands->grow_by = 0;
    commands->room = 0;
    commands->count = 0;
    commands->order = (SelectionCommandArray::Order)is_command_before;
    set_vftable(commands.words, &SelectionCommandArray::vftable);
    add_script_commands(commands.operator->());
    int found = commands->index_of(command) != -1;
    set_vftable(commands.words, &SelectionCommandArrayBase::vftable);
    if (commands->elements) {
        MenuCommand *element = commands->elements;
        for (int n = commands->count; n; n--, element++) {
            element->description.release_called();
            element->second_name.release_called();
            element->command_name.release_called();
        }
        deallocate(commands->elements);
    }
    return found;
}
