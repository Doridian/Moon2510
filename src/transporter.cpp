// The vehicles that carry another (Transporter, src/transporter.h): told to
// take one from a tile (ACTION_TAKE), to put it on one or, flying, to let it
// fall where it is. One on the ground stands beside the tile
// and a flying one over it; its mount goes down, takes hold or lets go, and
// comes up. The tile a vehicle is to be put on is kept free by a value of its
// own (1) for what stands there.
#include <windows.h>
#include "transporter.h"
#include "angles.h"
#include "command.h"
#include "globals.h"
#include "interface.h"
#include "level.h"
#include "mapfind.h"
#include "mesh.h"
#include "player.h"
#include "script.h"
#include "serial.h"
#include "objectkind.h"
#include "objectflags.h"
#include "unitvalues.h"
#include "unitactions.h"
#include "vehiclebits.h"

// The null object this file's functions store in a slot they clear: 0
static CountedObject *const g_null_object_transporter = 0;

// The tile Transporter::own_find_tile_to_put finds
extern "C" Position LSDAT_007aaedc;

extern "C" void clear_transporter_point()
{
    LSDAT_007aaedc.copy(Position(0, 0, 0));
}

// The actions, and what field_19c keeps of them
enum { ACTION_TAKE = 0x1b, ACTION_PUT = 0x1c, ACTION_DROP = 0x1d };
enum { TAKES = 1, PUTS = 2, DROPS = 3 };

// The states
enum {
    STATE_TURN = 0x48,                  // turning to the tile, or going up or down over it
    STATE_TURNING = 0x49,
    STATE_TURN_ONLY = 0x4a,
    STATE_WAIT = 0x4b,                  // until the vehicle stands still
    STATE_DOWN = 0x4c,                  // the mount goes down
    STATE_HOLD = 0x4d,
    STATE_PUT = 0x4e,
    STATE_DROP = 0x4f,
    STATE_UP = 0x50,                    // and up
    STATE_STOP = 0x51
};

#define STREAM_PART(part, slot) \
    if (!(&part)->slot(stream)) \
        stream->status = STATUS_MISUSE

// Whether a vehicle can be carried: one of the kinds that can, and down if it flies
static __forceinline int can_be_carried(Vehicle *unit)
{
    return unit && unit->entry_values[VALUE_MOVES] & MOVES_CAN_BE_CARRIED
        && (!unit->flies() || unit->is_down());
}

// The vehicle on a tile, held; 0 if there's none
static __forceinline void find(int x, int y, int layer, Vehicle *&found)
{
    found = 0;
    standing_vehicle_on(x, y, layer, (CountedObject **)&found);
}

// --- the mount ----------------------------------------------------------------

TransporterMount *TransporterMount::construct()
{
    Mount::construct();
    set_vftable(this, &vftable);
    return this;
}

TransporterMount *TransporterMount::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int TransporterMount::own_is_on_flier()
{
    return mounted_on->is_on_flier();
}

Position TransporterMount::holding_place()
{
    Position point(0, 0, 0);
    mesh->point_of_slot(8, 0, &point);
    return Position(point.x + place_on_parent, point.y + field_64,
                    point.z + field_66);
}

int TransporterMount::ticks_to_let_down()
{
    return entry_values[0x58 / 4] - entry_values[0x54 / 4];
}

// --- made, let go of, saved ---------------------------------------------------

Transporter *Transporter::construct()
{
    Vehicle::construct();
    start(transport_mount, 0);
    target_position.copy(Position(0, 0, 0));
    taking_tile.copy(Position(0, 0, 0));
    putting_tile.copy(Position(0, 0, 0));
    kept_tile.copy(Position(0, 0, 0));
    set_vftable(this, &vftable);
    work = 0;
    keeps_tile_free = 0;
    taking_tile.z = 0xffff;
    putting_tile.z = 0xffff;
    return this;
}

Transporter *Transporter::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(transport_mount);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int Transporter::own_make_from_entry(int entry)
{
    return Vehicle::own_make_from_entry(entry) != 0;
}

int Transporter::own_read(Stream *stream)
{
    if (!Vehicle::own_read(stream))
        return 0;
    read_object(stream, transport_mount);
    read_value(stream, work);
    STREAM_PART(target_position, read);
    STREAM_PART(taking_tile, read);
    STREAM_PART(putting_tile, read);
    read_value(stream, keeps_tile_free);
    STREAM_PART(kept_tile, read);
    return 1;
}

int Transporter::own_write(Stream *stream)
{
    if (!Vehicle::own_write(stream))
        return 0;
    stream->write_object(transport_mount);
    write_value(stream, work);
    STREAM_PART(target_position, write);
    STREAM_PART(taking_tile, write);
    STREAM_PART(putting_tile, write);
    write_value(stream, keeps_tile_free);
    STREAM_PART(kept_tile, write);
    return 1;
}

void Transporter::own_put_from_save()
{
    Vehicle::own_put_from_save();
    if (keeps_tile_free)
        set_occupant(kept_tile.x, kept_tile.y, kept_tile.z, OCCUPANT_MOVES);
}

int Transporter::own_tick_fall()
{
    if (!Vehicle::own_tick_fall())
        return 0;
    if (transport_mount->carried())
        transport_mount->carried()->set_position(&position);
    return 1;
}

void Transporter::own_look_around()
{
    PlayerPart *part = player_part();
    WORD seeing = part->lent_view | part->friends;
    WORD others = ~player_part()->player->player_bit;
    if (transport_mount->carried() && transport_mount->carried()->player_part()) {
        part = transport_mount->carried()->player_part();
        WORD own = part->friends;
        WORD allied = part->lent_view;
        part = transport_mount->carried()->player_part();
        seeing |= part->lent_view | part->friends | allied | own;
        others |= ~transport_mount->carried()->player_part()->player->player_bit;
    }
    if (layer() == 0)
        uncover_around(seeing, others, 0);
    else
        uncover_around_in_tunnel(seeing, others, 0);
    find_mines_around();
}

void Transporter::own_release_all()
{
    if (transport_mount->carried())
        transport_mount->carried()->release_all();
    Vehicle::own_release_all();
}

void Transporter::own_leave_level(Level *level)
{
    Vehicle::own_leave_level(level);
    if (transport_mount->carried()) {
        transport_mount->carried()->leave_level(level);
        if (transport_mount->carried()->player_part() &&
            transport_mount->carried()->player_part()->get_level() == level) {
            transport_mount->unmount_object(0);
            transport_mount->carried()->flags &= ~FLAG_CARRIED;
        }
    }
}

void Transporter::own_leave_map(int how)
{
    if (transport_mount->carried() && (how == 0 || how == 2)
        && transport_mount->carried()->player_part()) {
        TransporterMount *mount = transport_mount;
        Vehicle *unit = mount->carried();
        unit->player_part()->remove_vehicle(mount->carried(), how ? 3 : 0);
    }
    Vehicle::own_leave_map(how);
}

void Transporter::own_after_set_up()
{
    find_transport_mount();
    ScriptedUnit::own_after_set_up();
}

int Transporter::own_flies()
{
    return flies();
}

void Transporter::find_transport_mount()
{
    for (int i = 0; i < 4; i++) {
        MapObject *object = child(i);
        if (object) {
            if ((object->class_bits() & 0x2002) == 0x2002 ||
                ((object = object->child(i)) != 0 &&
                 (object->class_bits() & 0x2002) == 0x2002)) {
                hold(transport_mount, (TransporterMount *)object);
                return;
            }
        }
    }
}

void Transporter::own_set_cursors(CursorTable *cursors)
{
    Vehicle::own_set_cursors(cursors);
    cursors->cursors.cursor_by_target[6] = 0x12;
    cursors->cursors.cursor_by_target[8] = 0x12;
    cursors->cursors.cursor_by_target[10] = 0x12;
    cursors->cursors.cursor_by_target[12] = 0x12;
    cursors->cursors.cursor_by_target[14] = 0x12;
    cursors->cursors.cursor_by_target[16] = 0x12;
    cursors->cursors.cursor_by_target[18] = 0x12;
    cursors->cursors.cursor_by_target[20] = 0x12;
}

void Transporter::own_change_player(PlayerPart *part, int given)
{
    PlayerPart *ours = player_part();
    if (!part || !(part->player->player_bit & ours->friends))
        give_up_action(1);
    if (transport_mount->carried())
        transport_mount->carried()->ChangePlayer(part, given);
    Vehicle::own_change_player(part, given);
}

void Transporter::own_be_destroyed()
{
    if (transport_mount->carried()) {
        Vehicle *unit;
        start(unit, transport_mount->carried());
        transport_mount->carried()->cover = 0;
        transport_mount->unmount_object(0);
        unit->flags &= ~FLAG_CARRIED;
        Position point(0, 0, 0);
        unit->mesh->point_of_slot(0x2c, 0, &point);
        Position position(this->position.x, this->position.y,
                          this->position.z + transport_mount->holding_place().z -
                                   point.z);
        BYTE facing[3] = {0, 0, 0};
        facing[0] = unit->heading + heading & 0xe0;
        unit->start_fall_at(&position, facing);
        release(unit);
    }
    CActive::own_be_destroyed();
}

// --- its action ---------------------------------------------------------------

__forceinline int Transporter::give_up()
{
    work = 0;
    set_gives_way(1);
    keep_tile_free(target_position.x, target_position.y, target_position.z, 0);
    set_action_state(VEHICLE_IDLE);
    return 1;
}

__forceinline int Transporter::near_tile()
{
    if ((WORD)layer() != target_position.z)
        return 0;
    return beside(target_position.x, target_position.y);
}

__forceinline BYTE Transporter::way_to_tile(Vehicle *unit)
{
    if (flies())
        return transport_mount->entry_values[0x5c / 4] + unit->heading;
    return transport_mount->entry_values[0x5c / 4] +
           (angle_of(target_position.x - tile_x(), target_position.y - tile_y()) & 0xe0);
}

// Whether a vehicle that can be carried is one that can be taken now: one that
// flies has to be down, with its wings folded
static __forceinline int can_be_taken(Vehicle *unit)
{
    if (unit->flies() &&
        (!unit->is_down() || ((unit->entry_values[VALUE_MOVES] & MOVES_MASK) == MOVES_WITH_ROTOR
            && unit->rotor_speed / 6 != 0)))
        return 0;
    return !unit->IsMoving();
}

// The turn over what's to be taken, or what's to be put down, and the height it
// needs; what's only dropped needs none
static __forceinline int begin_turn(Transporter *transporter)
{
    Vehicle *unit;
    if (transporter->work == PUTS) {
        unit = transporter->transport_mount->carried();
    } else if (transporter->work == DROPS) {
        unit = transporter->transport_mount->carried();
    } else {
        Vehicle *held;
        find(transporter->target_position.x, transporter->target_position.y,
            transporter->target_position.z, held);
        unit = can_be_carried(held) ? held : 0;
        release(held);
    }
    if (transporter->flies()) {
        if (transporter->work == DROPS) {
            transporter->transport_mount->begin_reaching_out_with_load();
            transporter->set_action_state(STATE_DOWN);
            return 1;
        }
        if (!unit)
            return transporter->give_up();
        if (transporter->work == TAKES) {
            transporter->tell_unit_to_wait(0);
            BYTE angle = transporter->way_to_tile(unit);
            Position point(0, 0, 0);
            unit->mesh->point_of_slot(0x2c, 0, &point);
            transporter->turn_in_place(
                angle, transporter->transport_mount->entry_values[0x64 / 4] + unit->position.z -
                                    transporter->transport_mount->holding_place().z + point.z);
        } else {
            BYTE angle = transporter->heading;
            int x = transporter->target_position.x;
            int y = transporter->target_position.y;
            int layer = transporter->target_position.z;
            Position point(0, 0, 0);
            unit->mesh->point_of_slot(0x2c, 0, &point);
            transporter->turn_in_place(angle, transporter->transport_mount->entry_values[0x64 / 4] -
                                    transporter->transport_mount->holding_place().z +
                                    unit->height_on_tile(x, y, layer) + point.z);
        }
    } else {
        if (transporter->work == TAKES && unit)
            unit->turn_to_angle((BYTE)(
                transporter->transport_mount->entry_values[0x60 / 4] +
                (angle_of(transporter->tile_x() - transporter->target_position.x,
                          transporter->tile_y() - transporter->target_position.y) & 0xe0)));
        transporter->turn_in_place(transporter->way_to_tile(unit), 0);
    }
    transporter->set_action_state(STATE_TURNING);
    return 1;
}

// Down to the unit it takes once that stands still
static __forceinline void wait_for_unit(Transporter *transporter)
{
    Vehicle *unit;
    find(transporter->target_position.x, transporter->target_position.y,
        transporter->target_position.z, unit);
    if (unit && unit->entry_values[VALUE_MOVES] & MOVES_CAN_BE_CARRIED) {
        if (can_be_taken(unit) && (unit->action_state == VEHICLE_IDLE
            || unit->action_state == VEHICLE_WAITS)) {
            transporter->transport_mount->begin_reaching_out();
            transporter->set_action_state(STATE_DOWN);
        } else {
            transporter->set_action_state(STATE_WAIT);
        }
    } else {
        transporter->give_up();
    }
    release(unit);
}

// The unit it came for taken, and up again
static __forceinline void take_unit(Transporter *transporter)
{
    if (!transporter->transport_mount->carried() && transporter->near_tile()) {
        Vehicle *unit;
        find(transporter->target_position.x, transporter->target_position.y,
            transporter->target_position.z, unit);
        if (unit && unit->entry_values[VALUE_MOVES] & MOVES_CAN_BE_CARRIED && can_be_taken(unit)) {
            if (unit->action_state != VEHICLE_IDLE && unit->action_state != VEHICLE_WAITS) {
                transporter->set_action_state(STATE_HOLD);
                release(unit);
                return;
            }
            unit->heading -= (BYTE)(transporter->transport_mount->mesh->slot(9).direction
                                    + transporter->heading);
            transporter->transport_mount->mount_object(unit, 0);
            unit->leave_map(1);
            unit->flags |= FLAG_CARRIED;
            transporter->set_changed();
        }
        release(unit);
    }
    transporter->transport_mount->begin_drawing_load_back();
    transporter->set_action_state(STATE_UP);
}

// What it carries put on the tile it was told
static __forceinline void put_unit(Transporter *transporter)
{
    transporter->keep_tile_free(transporter->target_position.x, transporter->target_position.y,
        transporter->target_position.z, 0);
    if (transporter->near_tile()) {
        Vehicle *unit;
        start(unit, transporter->transport_mount->carried());
        transporter->transport_mount->carried()->cover = 0;
        transporter->transport_mount->unmount_object(0);
        unit->flags &= ~FLAG_CARRIED;
        Position position((transporter->target_position.x << 8) + 0x80,
            (transporter->target_position.y << 8) + 0x80, transporter->target_position.z);
        BYTE facing[3] = {0, 0, 0};
        facing[0] = unit->heading + transporter->heading & 0xe0;
        unit->put_down_at(&position, facing, 0);
        transporter->set_changed();
        release(unit);
    }
    transporter->transport_mount->begin_drawing_back_empty();
    transporter->set_action_state(STATE_UP);
}

// What it carries let go where it is in the air
static __forceinline void drop_unit(Transporter *transporter)
{
    if ((WORD)transporter->layer() == transporter->target_position.z
        && transporter->tile_x() == transporter->target_position.x
        && transporter->tile_y() == transporter->target_position.y) {
        Vehicle *unit;
        start(unit, transporter->transport_mount->carried());
        transporter->transport_mount->carried()->cover = 0;
        transporter->transport_mount->unmount_object(0);
        unit->flags &= ~FLAG_CARRIED;
        Position point(0, 0, 0);
        unit->mesh->point_of_slot(0x2c, 0, &point);
        Position position(transporter->position.x, transporter->position.y,
                          transporter->transport_mount->holding_place().z -
                                   transporter->transport_mount->entry_values[0x64 / 4] - point.z +
                                   transporter->position.z);
        BYTE facing[3] = {0, 0, 0};
        facing[0] = unit->heading + transporter->heading & 0xe0;
        unit->start_fall_at(&position, facing);
        transporter->set_changed();
        release(unit);
    }
    transporter->transport_mount->begin_drawing_back_empty();
    transporter->set_action_state(STATE_UP);
}

int Transporter::own_carry_out_action()
{
    if (Vehicle::own_carry_out_action())
        return 1;
    switch (action_state) {
    case STATE_TURN:
        return begin_turn(this);
    case STATE_TURNING:
    case STATE_TURN_ONLY:
        if (tick_move())
            return 1;
        if (flies())
            forget_height_to_keep();
        set_gives_way(0);
        if (action_state == STATE_TURNING) {
            if (work == PUTS) {
                transport_mount->begin_reaching_out_with_load();
                set_action_state(STATE_DOWN);
                return 1;
            }
            if (flies()) {
                tell_unit_to_wait(1);
                transport_mount->begin_reaching_out();
                set_action_state(STATE_DOWN);
                return 1;
            }
            set_action_state(STATE_WAIT);
            return 1;
        }
    case STATE_STOP:
        return give_up();
    case STATE_WAIT:
        wait_for_unit(this);
        return 1;
    case STATE_DOWN:
        if (work == PUTS) {
            if (!transport_mount->play_backward())
                set_action_state(STATE_PUT);
        } else if (work == DROPS) {
            if (!transport_mount->play_backward())
                set_action_state(STATE_DROP);
        } else {
            if (!transport_mount->play_forward())
                set_action_state(STATE_HOLD);
        }
        return 1;
    case STATE_HOLD:
        take_unit(this);
        return 1;
    case STATE_PUT:
        put_unit(this);
        return 1;
    case STATE_DROP:
        drop_unit(this);
        return 1;
    case STATE_UP:
        if (work == PUTS || work == DROPS) {
            if (transport_mount->play_backward())
                return 1;
        } else {
            if (transport_mount->play_forward())
                return 1;
        }
        return give_up();
    }
    return 0;
}

void Transporter::own_take_up_action()
{
    int action = asked_action.action;
    if (action >= ACTION_TAKE && action <= ACTION_DROP) {
        if (action_state == VEHICLE_IDLE || (action_state >= STATE_TURN
            && action_state <= STATE_STOP))
            start_transporter_order();
        else
            Vehicle::own_take_up_action();
    } else {
        if (action_state >= STATE_TURN && action_state <= STATE_STOP)
            give_up_action(0);
        else
            Vehicle::own_take_up_action();
    }
}

// Whether it's where it can reach a tile: over it, flying, or beside it
__forceinline int Transporter::beside(int x, int y)
{
    if (flies())
        return tile_x() == x && tile_y() == y;
    return (tile_x() == x && magnitude(tile_y() - y) == 1) ||
           (tile_y() == y && magnitude(tile_x() - x) == 1);
}

void Transporter::start_transporter_order()
{
    WORD action = asked_action.action;
    WORD x = asked_action.x;
    WORD y = asked_action.y;
    WORD z = asked_action.z;
    CountedObject *object;
    start(object, asked_action.action_object.object);
    asked_action.action = 0;
    clear(asked_action.action_object.object, g_null_object_transporter);
    if (action == ACTION_TAKE) {
        if (!transport_mount->carried() && layer() == z && beside(x, y) &&
            can_take_unit_at(x, y, z)) {
            target_position.x = x;
            target_position.y = y;
            target_position.z = z;
            work = TAKES;
            set_gives_way(0);
            set_state(STATE_TURN);
        }
    } else if (action == ACTION_PUT) {
        if (transport_mount->carried() && layer() == z && beside(x, y) &&
            can_put_unit_at(x, y, z)) {
            target_position.x = x;
            target_position.y = y;
            target_position.z = z;
            work = PUTS;
            set_gives_way(0);
            keep_tile_free(target_position.x, target_position.y, target_position.z, 1);
            set_state(STATE_TURN);
        }
    } else if (action == ACTION_DROP) {
        if (transport_mount->carried() && flies() && layer() == z && tile_x() == x && tile_y() == y) {
            target_position.x = x;
            target_position.y = y;
            target_position.z = z;
            work = DROPS;
            set_gives_way(0);
            set_state(STATE_TURN);
        }
    }
    release(object);
}

void Transporter::give_up_action(int done)
{
    switch (action_state) {
    case STATE_TURN:
    case STATE_WAIT:
        set_state(STATE_STOP);
        break;
    case STATE_TURNING:
        keep_tile_free(target_position.x, target_position.y, target_position.z, 0);
        set_state(STATE_TURN_ONLY);
        break;
    case STATE_DOWN:
        if (work == PUTS || work == DROPS)
            transport_mount->begin_drawing_back_empty();
        else
            transport_mount->begin_drawing_load_back();
        set_state(STATE_UP);
        break;
    case STATE_HOLD:
        transport_mount->begin_drawing_load_back();
        set_state(STATE_UP);
        break;
    case STATE_PUT:
    case STATE_DROP:
        transport_mount->begin_drawing_back_empty();
        set_state(STATE_UP);
        break;
    }
    if (done)
        work = 0;
}

void Transporter::own_stop_action()
{
    Vehicle::own_stop_action();
    give_up_action(1);
}

void Transporter::tell_unit_to_wait(int all)
{
    Vehicle *unit;
    find(target_position.x, target_position.y, target_position.z, unit);
    if (can_be_carried(unit))
        unit->tell_served(all ? transport_mount->ticks_to_let_down() + 5 : 30);
    release(unit);
}

__forceinline void Transporter::give_tile_back()
{
    if (keeps_tile_free) {
        keeps_tile_free = 0;
        set_occupant(kept_tile.x, kept_tile.y, kept_tile.z, OCCUPANT_NONE);
    }
}

void Transporter::keep_tile_free(int x, int y, int layer, int on)
{
    if (on) {
        give_tile_back();
        keeps_tile_free = 1;
        kept_tile.x = x;
        kept_tile.y = y;
        kept_tile.z = layer;
        set_occupant(kept_tile.x, kept_tile.y, kept_tile.z, OCCUPANT_MOVES);
    } else {
        give_tile_back();
    }
}

int Transporter::has_source_tile()
{
    return taking_tile.z != 0xffff;
}

void Transporter::get_source_tile(Position *point)
{
    point->copy(taking_tile);
}

int Transporter::has_target_tile()
{
    return putting_tile.z != 0xffff;
}

void Transporter::get_target_tile(Position *point)
{
    point->copy(putting_tile);
}

// --- its script's commands ---------------------------------------------------------

// The commands only one that flies has, and those only one that carries something has
static __forceinline int wants_flying(int command)
{
    return command == 6 || command == 0x32 || command == 0x33;
}

static __forceinline int wants_carried(int command)
{
    return command >= 0x30 && command <= 0x33;
}

// What a script says of a command
static __forceinline const WCHAR *name_of(RunningScript *script, int slot)
{
    LinkedScriptImage *code = script->script.loaded;
    if (code->handlers.elements[slot].function)
        return code->present_state_text(slot, script->variables());
    return g_empty_wide_text;
}

static __forceinline const WCHAR *second_of(RunningScript *script, int slot)
{
    LinkedScriptImage *code = script->script.loaded;
    if (code->handlers.elements[slot].function)
        return code->handler_second_name(slot);
    return g_empty_wide_text;
}

static __forceinline const WCHAR *description_of(RunningScript *script, int slot)
{
    LinkedScriptImage *code = script->script.loaded;
    if (code->handlers.elements[slot].function)
        return code->handler_description(slot);
    return g_empty_wide_text;
}

static __forceinline int flag_of(RunningScript *script, int slot, int flag)
{
    LinkedScriptImage *code = script->script.loaded;
    if (code->handlers.elements[slot].function)
        return code->get_handler_flags(slot) & flag;
    return 0;
}

static __forceinline int key_of(RunningScript *script, int slot)
{
    LinkedScriptImage *code = script->script.loaded;
    if (code->handlers.elements[slot].function)
        return code->handler_key(slot);
    return 0;
}

void Transporter::own_add_script_commands(SelectionCommandArray *commands)
{
    for (int i = 5; i <= 0x8a; i++) {
        const WCHAR *name = name_of(script, i);
        if (name && *name && (flies() || !wants_flying(i)) &&
            (transport_mount->carried() || !wants_carried(i))) {
            const WCHAR *second = second_of(script, i);
            const WCHAR *description = description_of(script, i);
            int d = flag_of(script, i, 1);
            int c = flag_of(script, i, 2);
            int key = key_of(script, i);
            MenuCommand made;
            made.set(i, 0, key, name, second, description, c, d);
            commands->add(made);
        }
    }
}

int Transporter::own_has_command(int command)
{
    if (command >= 5 && command <= 0x8a) {
        const WCHAR *name = name_of(script, command);
        if (name && *name && (flies() || !wants_flying(command)) &&
            (transport_mount->carried() || !wants_carried(command)))
            return 1;
    }
    return 0;
}

// --- what its script asks -----------------------------------------------------

// Whether a vehicle can stand on a kind of ground: on it, or afloat
static __forceinline int stands_on(DWORD cell, int layer)
{
    return g_ground_kinds_to_stand & 0xffff & 1 << ground(cell, layer);
}

static __forceinline int floats_on(DWORD cell, int layer)
{
    return g_water_kinds & 1 << ground(cell, layer);
}

void Transporter::own_take_unit_at(int x, int y, int layer)
{
    if (is_in_level(x, y, layer))
        start_action_at_point(ACTION_TAKE, x, y, layer);
}

void Transporter::own_put_unit_at(int x, int y, int layer)
{
    if (is_in_level(x, y, layer))
        start_action_at_point(ACTION_PUT, x, y, layer);
}

void Transporter::own_drop_unit_at(int x, int y, int layer)
{
    if (is_in_level(x, y, layer))
        start_action_at_point(ACTION_DROP, x, y, layer);
}

int Transporter::own_is_taking_unit()
{
    if (work == TAKES &&
        (action_state == STATE_TURN || action_state == STATE_TURNING || action_state == STATE_WAIT ||
         action_state == STATE_DOWN || action_state == STATE_HOLD || action_state == STATE_UP))
        return 1;
    return 0;
}

int Transporter::own_is_putting_unit()
{
    if (work == PUTS &&
        (action_state == STATE_TURN || action_state == STATE_TURNING || action_state == STATE_DOWN ||
         action_state == STATE_PUT || action_state == STATE_UP))
        return 1;
    return 0;
}

int Transporter::own_is_dropping_unit()
{
    if (work == DROPS &&
        (action_state == STATE_TURN || action_state == STATE_TURNING || action_state == STATE_DOWN ||
         action_state == STATE_DROP || action_state == STATE_UP))
        return 1;
    return 0;
}

int Transporter::own_carries_unit()
{
    return transport_mount->carried() != 0;
}

int Transporter::own_can_put_unit_at(int x, int y, int layer)
{
    if (!transport_mount->carried() ||
        !IS_A(transport_mount->carried(), OBJECT_VEHICLE) ||
        occupant(x, y, layer))
        return 0;
    DWORD flags = transport_mount->carried()->entry_values[VALUE_MOVES];
    DWORD kind = flags >> 3 & 7;
    if ((kind == 3 || kind == 4 || kind == 5) && layer == 1)
        return 0;
    if (kind == 0 || kind == 3 || kind == 4 || kind == 5 || kind == 1 || flags & 0x1000)
        if (::stands_on(g_tiles[y][x], layer))
            return 1;
    if (kind == 2 || kind == 1 || flags & 0x1000)
        if (floats_on(g_tiles[y][x], layer))
            return 1;
    return 0;
}

int Transporter::own_can_take_unit_at(int x, int y, int layer)
{
    Vehicle *unit;
    find(x, y, layer, unit);
    if (can_be_carried(unit)) {
        release(unit);
        return 1;
    }
    release(unit);
    return 0;
}

static __forceinline int can_stand(int x, int y, int layer, int on_ground, int afloat)
{
    DWORD cell = g_tiles[y][x];
    if (cell >> (layer * 3 + 12) & 7)
        return 0;
    return (on_ground && stands_on(cell, layer)) || (afloat && floats_on(cell, layer));
}

static __forceinline int found(int x, int y, int layer)
{
    LSDAT_007aaedc.x = x;
    LSDAT_007aaedc.y = y;
    LSDAT_007aaedc.z = layer;
    return 1;
}

int Transporter::own_find_tile_to_put(int x, int y, int layer, int distance)
{
    if (can_put_unit_at(x, y, layer))
        return found(x, y, layer);
    if (!transport_mount->carried() ||
        !IS_A(transport_mount->carried(), OBJECT_VEHICLE))
        return 0;
    DWORD kind = transport_mount->carried()->entry_values[VALUE_MOVES] >> GOES_SHIFT & 7;
    int on_ground = kind == 0 || kind == 3 || kind == 4 || kind == 5 || kind == 1;
    int afloat = kind == 2 || kind == 1;
    if ((kind == 3 || kind == 4 || kind == 5) && layer == 1)
        return 0;
    if (distance > 0x100)
        distance = 0x100;
    RECT edges = player_part()->get_level()->edges;
    int border = player_part()->get_level()->border;
    edges.left += border;
    edges.top += border;
    edges.right -= border;
    edges.bottom -= border;
    for (int ring = 1; ring <= distance; ring++) {
        int left = x - ring;
        if (left < edges.left)
            left = edges.left;
        int right = x + ring;
        if (right > edges.right)
            right = edges.right;
        int top = y - ring;
        if (top < edges.top)
            top = edges.top;
        // The game's mistake: the last row becomes the level's until the ring reaches it
        int bottom = y + ring;
        if (bottom < edges.bottom)
            bottom = edges.bottom;
        int i;
        for (i = left + 1; i <= right; i++)
            if (can_stand(i, top, layer, on_ground, afloat))
                return found(i, top, layer);
        for (i = top + 1; i <= bottom; i++)
            if (can_stand(right, i, layer, on_ground, afloat))
                return found(right, i, layer);
        for (i = right - 1; i >= left; i--)
            if (can_stand(i, bottom, layer, on_ground, afloat))
                return found(i, bottom, layer);
        for (i = bottom - 1; i >= top; i--)
            if (can_stand(left, i, layer, on_ground, afloat))
                return found(left, i, layer);
    }
    return 0;
}

int Transporter::own_found_put_tile_x()
{
    return LSDAT_007aaedc.x;
}

int Transporter::own_found_put_tile_y()
{
    return LSDAT_007aaedc.y;
}

int Transporter::own_found_put_tile_layer()
{
    return LSDAT_007aaedc.z;
}

void Transporter::own_land_at_point(int x, int y, int layer)
{
    if (!flies() || !transport_mount->carried())
        Vehicle::own_land_at_point(x, y, layer);
}

void Transporter::own_land()
{
    if (!flies() || !transport_mount->carried())
        Vehicle::own_land();
}

void Transporter::own_move_to_object(CountedObject *object)
{
    if (object && IS_A(object, OBJECT_TRANSPORT) && flies() &&
        transport_mount->carried())
        return;
    Vehicle::own_move_to_object(object);
}

void Transporter::own_set_taking_tile(int x, int y, int layer)
{
    if (is_in_level(x, y, layer)) {
        taking_tile.x = x;
        taking_tile.y = y;
        taking_tile.z = layer;
    }
}

void Transporter::own_clear_taking_tile()
{
    taking_tile.copy(Position(0, 0, 0xffff));
}

void Transporter::own_set_putting_tile(int x, int y, int layer)
{
    if (is_in_level(x, y, layer)) {
        putting_tile.x = x;
        putting_tile.y = y;
        putting_tile.z = layer;
    }
}

void Transporter::own_clear_putting_tile()
{
    putting_tile.copy(Position(0, 0, 0xffff));
}
