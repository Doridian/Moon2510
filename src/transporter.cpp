// The vehicles that carry another (Transporter, src/transporter.h): told to
// take one from a tile (action 0x1b), to put it on one (0x1c) or, flying, to
// let it fall where it is (0x1d). One on the ground stands beside the tile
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

// The null object this file's functions store in a slot they clear: 0
static CountedObject *const DAT_00754f0c = 0;

// The tile 0x552d20 finds
extern "C" Position LSDAT_007aaedc;

extern "C" void LS_00550220()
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
    return unit && unit->entry_values[38] & 0x100 && (!unit->flies() || unit->is_down());
}

// The vehicle on a tile, held; 0 if there's none
static __forceinline void find(int x, int y, int layer, Vehicle *&found)
{
    found = 0;
    FUN_005499b0(x, y, layer, (CountedObject **)&found);
}

// --- the mount ----------------------------------------------------------------

TransporterMount *TransporterMount::construct()
{
    Class_0072f50c::construct();
    set_vftable(this, &vftable);
    return this;
}

TransporterMount *TransporterMount::LS_00550040(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int TransporterMount::LS_005500b0()
{
    return mounted_on->LS_00557310_s37();
}

Position TransporterMount::LS_005500c0()
{
    Position point(0, 0, 0);
    mesh->point_of_slot(8, 0, &point);
    return Position(point.x + field_62, point.y + field_64,
                    point.z + field_66);
}

int TransporterMount::LS_005501a0()
{
    return entry_values[0x58 / 4] - entry_values[0x54 / 4];
}

// --- made, let go of, saved ---------------------------------------------------

Transporter *Transporter::construct()
{
    Vehicle::construct();
    start(transport_mount, 0);
    target_position.copy(Position(0, 0, 0));
    field_1a6.copy(Position(0, 0, 0));
    field_1ac.copy(Position(0, 0, 0));
    field_1b8.copy(Position(0, 0, 0));
    set_vftable(this, &vftable);
    field_19c = 0;
    field_1b4 = 0;
    field_1a6.z = 0xffff;
    field_1ac.z = 0xffff;
    return this;
}

Transporter *Transporter::LS_005502d0(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(transport_mount);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int Transporter::LS_00550330(int entry)
{
    return FUN_004a5ca0(entry) != 0;
}

int Transporter::LS_00550350(Stream *stream)
{
    if (!FUN_004a6ff0(stream))
        return 0;
    read_object(stream, transport_mount);
    read_value(stream, field_19c);
    STREAM_PART(target_position, read);
    STREAM_PART(field_1a6, read);
    STREAM_PART(field_1ac, read);
    read_value(stream, field_1b4);
    STREAM_PART(field_1b8, read);
    return 1;
}

int Transporter::LS_00550430(Stream *stream)
{
    if (!FUN_004a7400(stream))
        return 0;
    stream->write_object(transport_mount);
    write_value(stream, field_19c);
    STREAM_PART(target_position, write);
    STREAM_PART(field_1a6, write);
    STREAM_PART(field_1ac, write);
    write_value(stream, field_1b4);
    STREAM_PART(field_1b8, write);
    return 1;
}

void Transporter::LS_005504f0()
{
    FUN_004a7810();
    if (field_1b4)
        set_occupant(field_1b8.x, field_1b8.y, field_1b8.z, 1);
}

int Transporter::LS_00550550()
{
    if (!LS_004b3d40())
        return 0;
    if (transport_mount->carried())
        transport_mount->carried()->LS_005477a0(&position);
    return 1;
}

void Transporter::LS_005505a0()
{
    PlayerPart *part = player_part();
    WORD seeing = part->field_22 | part->friends;
    WORD others = ~player_part()->player->player_bit;
    if (transport_mount->carried() && transport_mount->carried()->player_part()) {
        part = transport_mount->carried()->player_part();
        WORD own = part->friends;
        WORD allied = part->field_22;
        part = transport_mount->carried()->player_part();
        seeing |= part->field_22 | part->friends | allied | own;
        others |= ~transport_mount->carried()->player_part()->player->player_bit;
    }
    if (layer() == 0)
        uncover_around(seeing, others, 0);
    else
        FUN_0040f650(seeing, others, 0);
    FUN_004a7da0_s354();
}

void Transporter::LS_005506c0()
{
    if (transport_mount->carried())
        transport_mount->carried()->FUN_004a7da0_s14();
    FUN_004a6ef0();
}

void Transporter::LS_00550700(Level *level)
{
    FUN_004a6f70(level);
    if (transport_mount->carried()) {
        transport_mount->carried()->FUN_00547ac0_s15(level);
        if (transport_mount->carried()->player_part() &&
            transport_mount->carried()->player_part()->get_level() == level) {
            transport_mount->FUN_005463a0_s35(0);
            transport_mount->carried()->flags &= ~0x4000000;
        }
    }
}

void Transporter::LS_005507b0(int a)
{
    if (transport_mount->carried() && (a == 0 || a == 2) && transport_mount->carried()->player_part()) {
        TransporterMount *mount = transport_mount;
        Vehicle *unit = mount->carried();
        unit->player_part()->FUN_004cb810(mount->carried(), a ? 3 : 0);
    }
    FUN_004a6000(a);
}

void Transporter::LS_00550850()
{
    LS_00550890();
    FUN_005358a0();
}

int Transporter::LS_00550860()
{
    return flies();
}

void Transporter::LS_00550890()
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

void Transporter::LS_00550920(Class_0072eaac *cursors)
{
    FUN_004a9160(cursors);
    cursors->field_4.field_0[6] = 0x12;
    cursors->field_4.field_0[8] = 0x12;
    cursors->field_4.field_0[10] = 0x12;
    cursors->field_4.field_0[12] = 0x12;
    cursors->field_4.field_0[14] = 0x12;
    cursors->field_4.field_0[16] = 0x12;
    cursors->field_4.field_0[18] = 0x12;
    cursors->field_4.field_0[20] = 0x12;
}

void Transporter::LS_00550950(PlayerPart *part, int b)
{
    PlayerPart *ours = player_part();
    if (!part || !(part->player->player_bit & ours->friends))
        LS_00551fb0(1);
    if (transport_mount->carried())
        transport_mount->carried()->ChangePlayer(part, b);
    FUN_004a7e20(part, b);
}

void Transporter::LS_005509d0()
{
    if (transport_mount->carried()) {
        Vehicle *unit;
        start(unit, transport_mount->carried());
        transport_mount->carried()->field_60 = 0;
        transport_mount->FUN_005463a0_s35(0);
        unit->flags &= ~0x4000000;
        Position point(0, 0, 0);
        unit->mesh->point_of_slot(0x2c, 0, &point);
        Position position(this->position.x, this->position.y,
                          this->position.z + transport_mount->LS_005500c0().z -
                                   point.z);
        BYTE facing[3] = {0, 0, 0};
        facing[0] = unit->heading + heading & 0xe0;
        unit->LS_004b3bc0(&position, facing);
        release(unit);
    }
    FUN_0040d6e0();
}

// --- its action ---------------------------------------------------------------

__forceinline int Transporter::give_up()
{
    field_19c = 0;
    set_done(1);
    LS_00552190(target_position.x, target_position.y, target_position.z, 0);
    set_action_state(0);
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
        (!unit->is_down() || ((unit->entry_values[38] & 7) == 2 && unit->field_178 / 6 != 0)))
        return 0;
    return !unit->IsMoving();
}

// The turn over what's to be taken, or what's to be put down, and the height it
// needs; what's only dropped needs none
static __forceinline int begin_turn(Transporter *transporter)
{
    Vehicle *unit;
    if (transporter->field_19c == PUTS) {
        unit = transporter->transport_mount->carried();
    } else if (transporter->field_19c == DROPS) {
        unit = transporter->transport_mount->carried();
    } else {
        Vehicle *held;
        find(transporter->target_position.x, transporter->target_position.y,
            transporter->target_position.z, held);
        unit = can_be_carried(held) ? held : 0;
        release(held);
    }
    if (transporter->flies()) {
        if (transporter->field_19c == DROPS) {
            transporter->transport_mount->FUN_0045c070();
            transporter->set_action_state(STATE_DOWN);
            return 1;
        }
        if (!unit)
            return transporter->give_up();
        if (transporter->field_19c == TAKES) {
            transporter->LS_00552090(0);
            BYTE angle = transporter->way_to_tile(unit);
            Position point(0, 0, 0);
            unit->mesh->point_of_slot(0x2c, 0, &point);
            transporter->turn_in_place(
                angle, transporter->transport_mount->entry_values[0x64 / 4] + unit->position.z -
                                    transporter->transport_mount->LS_005500c0().z + point.z);
        } else {
            BYTE angle = transporter->heading;
            int x = transporter->target_position.x;
            int y = transporter->target_position.y;
            int layer = transporter->target_position.z;
            Position point(0, 0, 0);
            unit->mesh->point_of_slot(0x2c, 0, &point);
            transporter->turn_in_place(angle, transporter->transport_mount->entry_values[0x64 / 4] -
                                    transporter->transport_mount->LS_005500c0().z +
                                    unit->FUN_00547c50(x, y, layer) + point.z);
        }
    } else {
        if (transporter->field_19c == TAKES && unit)
            unit->FUN_00547ac0_s108((BYTE)(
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
    if (unit && unit->entry_values[38] & 0x100) {
        if (can_be_taken(unit) && (unit->action_state == 0 || unit->action_state == 1)) {
            transporter->transport_mount->FUN_0045bfc0();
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
        if (unit && unit->entry_values[38] & 0x100 && can_be_taken(unit)) {
            if (unit->action_state != 0 && unit->action_state != 1) {
                transporter->set_action_state(STATE_HOLD);
                release(unit);
                return;
            }
            unit->heading -= (BYTE)(transporter->transport_mount->mesh->slot(9).field_6
                                    + transporter->heading);
            transporter->transport_mount->FUN_00630160_s34(unit, 0);
            unit->FUN_00476a20(1);
            unit->flags |= 0x4000000;
            transporter->set_changed();
        }
        release(unit);
    }
    transporter->transport_mount->FUN_0045c000();
    transporter->set_action_state(STATE_UP);
}

// What it carries put on the tile it was told
static __forceinline void put_unit(Transporter *transporter)
{
    transporter->LS_00552190(transporter->target_position.x, transporter->target_position.y,
        transporter->target_position.z, 0);
    if (transporter->near_tile()) {
        Vehicle *unit;
        start(unit, transporter->transport_mount->carried());
        transporter->transport_mount->carried()->field_60 = 0;
        transporter->transport_mount->FUN_005463a0_s35(0);
        unit->flags &= ~0x4000000;
        Position position((transporter->target_position.x << 8) + 0x80,
            (transporter->target_position.y << 8) + 0x80, transporter->target_position.z);
        BYTE facing[3] = {0, 0, 0};
        facing[0] = unit->heading + transporter->heading & 0xe0;
        unit->FUN_004b32c0(&position, facing, 0);
        transporter->set_changed();
        release(unit);
    }
    transporter->transport_mount->FUN_0045c0b0();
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
        transporter->transport_mount->carried()->field_60 = 0;
        transporter->transport_mount->FUN_005463a0_s35(0);
        unit->flags &= ~0x4000000;
        Position point(0, 0, 0);
        unit->mesh->point_of_slot(0x2c, 0, &point);
        Position position(transporter->position.x, transporter->position.y,
                          transporter->transport_mount->LS_005500c0().z -
                                   transporter->transport_mount->entry_values[0x64 / 4] - point.z +
                                   transporter->position.z);
        BYTE facing[3] = {0, 0, 0};
        facing[0] = unit->heading + transporter->heading & 0xe0;
        unit->LS_004b3bc0(&position, facing);
        transporter->set_changed();
        release(unit);
    }
    transporter->transport_mount->FUN_0045c0b0();
    transporter->set_action_state(STATE_UP);
}

int Transporter::LS_00550ae0()
{
    if (FUN_004a7ef0())
        return 1;
    switch (action_state) {
    case STATE_TURN:
        return begin_turn(this);
    case STATE_TURNING:
    case STATE_TURN_ONLY:
        if (FUN_004a90d0())
            return 1;
        if (flies())
            FUN_004a9150();
        set_done(0);
        if (action_state == STATE_TURNING) {
            if (field_19c == PUTS) {
                transport_mount->FUN_0045c070();
                set_action_state(STATE_DOWN);
                return 1;
            }
            if (flies()) {
                LS_00552090(1);
                transport_mount->FUN_0045bfc0();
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
        if (field_19c == PUTS) {
            if (!transport_mount->FUN_0045c0e0())
                set_action_state(STATE_PUT);
        } else if (field_19c == DROPS) {
            if (!transport_mount->FUN_0045c0e0())
                set_action_state(STATE_DROP);
        } else {
            if (!transport_mount->FUN_0045c030())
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
        if (field_19c == PUTS || field_19c == DROPS) {
            if (transport_mount->FUN_0045c0e0())
                return 1;
        } else {
            if (transport_mount->FUN_0045c030())
                return 1;
        }
        return give_up();
    }
    return 0;
}

void Transporter::LS_00551b90()
{
    int action = asked_action.action;
    if (action >= ACTION_TAKE && action <= ACTION_DROP) {
        if (action_state == 0 || (action_state >= STATE_TURN && action_state <= STATE_STOP))
            start_transporter_order();
        else
            FUN_004a8980();
    } else {
        if (action_state >= STATE_TURN && action_state <= STATE_STOP)
            LS_00551fb0(0);
        else
            FUN_004a8980();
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
    WORD x = asked_action.field_2;
    WORD y = asked_action.field_4;
    WORD z = asked_action.field_6;
    CountedObject *object;
    start(object, asked_action.action_object.object);
    asked_action.action = 0;
    clear(asked_action.action_object.object, DAT_00754f0c);
    if (action == ACTION_TAKE) {
        if (!transport_mount->carried() && layer() == z && beside(x, y) &&
            LS_00479fd0_s312(x, y, z)) {
            target_position.x = x;
            target_position.y = y;
            target_position.z = z;
            field_19c = TAKES;
            set_done(0);
            set_state(STATE_TURN);
        }
    } else if (action == ACTION_PUT) {
        if (transport_mount->carried() && layer() == z && beside(x, y) &&
            LS_00479fd0_s311(x, y, z)) {
            target_position.x = x;
            target_position.y = y;
            target_position.z = z;
            field_19c = PUTS;
            set_done(0);
            LS_00552190(target_position.x, target_position.y, target_position.z, 1);
            set_state(STATE_TURN);
        }
    } else if (action == ACTION_DROP) {
        if (transport_mount->carried() && flies() && layer() == z && tile_x() == x && tile_y() == y) {
            target_position.x = x;
            target_position.y = y;
            target_position.z = z;
            field_19c = DROPS;
            set_done(0);
            set_state(STATE_TURN);
        }
    }
    release(object);
}

void Transporter::LS_00551fb0(int done)
{
    switch (action_state) {
    case STATE_TURN:
    case STATE_WAIT:
        set_state(STATE_STOP);
        break;
    case STATE_TURNING:
        LS_00552190(target_position.x, target_position.y, target_position.z, 0);
        set_state(STATE_TURN_ONLY);
        break;
    case STATE_DOWN:
        if (field_19c == PUTS || field_19c == DROPS)
            transport_mount->FUN_0045c0b0();
        else
            transport_mount->FUN_0045c000();
        set_state(STATE_UP);
        break;
    case STATE_HOLD:
        transport_mount->FUN_0045c000();
        set_state(STATE_UP);
        break;
    case STATE_PUT:
    case STATE_DROP:
        transport_mount->FUN_0045c0b0();
        set_state(STATE_UP);
        break;
    }
    if (done)
        field_19c = 0;
}

void Transporter::LS_00552070()
{
    FUN_004a8f40();
    LS_00551fb0(1);
}

void Transporter::LS_00552090(int all)
{
    Vehicle *unit;
    find(target_position.x, target_position.y, target_position.z, unit);
    if (can_be_carried(unit))
        unit->FUN_005463a0_s342(all ? transport_mount->LS_005501a0() + 5 : 30);
    release(unit);
}

__forceinline void Transporter::give_tile_back()
{
    if (field_1b4) {
        field_1b4 = 0;
        set_occupant(field_1b8.x, field_1b8.y, field_1b8.z, 0);
    }
}

void Transporter::LS_00552190(int x, int y, int layer, int on)
{
    if (on) {
        give_tile_back();
        field_1b4 = 1;
        field_1b8.x = x;
        field_1b8.y = y;
        field_1b8.z = layer;
        set_occupant(field_1b8.x, field_1b8.y, field_1b8.z, 1);
    } else {
        give_tile_back();
    }
}

int Transporter::LS_005522c0()
{
    return field_1a6.z != 0xffff;
}

void Transporter::LS_005522d0(Position *point)
{
    point->copy(field_1a6);
}

int Transporter::LS_00552300()
{
    return field_1ac.z != 0xffff;
}

void Transporter::LS_00552310(Position *point)
{
    point->copy(field_1ac);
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

// What a script says of a command, inline here (0x536230 and those after it)
static __forceinline const WCHAR *name_of(RunningScript *script, int slot)
{
    LinkedScriptImage *code = script->script.loaded;
    if (code->handlers.elements[slot].field_0)
        return code->FUN_006cfa00(slot, script->variables());
    return g_empty_wide_text;
}

static __forceinline const WCHAR *second_of(RunningScript *script, int slot)
{
    LinkedScriptImage *code = script->script.loaded;
    if (code->handlers.elements[slot].field_0)
        return code->FUN_006cfb20(slot);
    return g_empty_wide_text;
}

static __forceinline const WCHAR *description_of(RunningScript *script, int slot)
{
    LinkedScriptImage *code = script->script.loaded;
    if (code->handlers.elements[slot].field_0)
        return code->FUN_006cfb60(slot);
    return g_empty_wide_text;
}

static __forceinline int flag_of(RunningScript *script, int slot, int flag)
{
    LinkedScriptImage *code = script->script.loaded;
    if (code->handlers.elements[slot].field_0)
        return code->FUN_006cfbd0(slot) & flag;
    return 0;
}

static __forceinline int key_of(RunningScript *script, int slot)
{
    LinkedScriptImage *code = script->script.loaded;
    if (code->handlers.elements[slot].field_0)
        return code->FUN_006cfba0(slot);
    return 0;
}

void Transporter::LS_00552340(SelectionCommandArray *commands)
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

int Transporter::LS_005526d0(int command)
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
    return DAT_0073a890 & 0xffff & 1 << ground(cell, layer);
}

static __forceinline int floats_on(DWORD cell, int layer)
{
    return DAT_0073a894 & 1 << ground(cell, layer);
}

void Transporter::LS_005527c0(int x, int y, int layer)
{
    if (is_in_level(x, y, layer))
        FUN_00535ef0(ACTION_TAKE, x, y, layer);
}

void Transporter::LS_00552830(int x, int y, int layer)
{
    if (is_in_level(x, y, layer))
        FUN_00535ef0(ACTION_PUT, x, y, layer);
}

void Transporter::LS_005528a0(int x, int y, int layer)
{
    if (is_in_level(x, y, layer))
        FUN_00535ef0(ACTION_DROP, x, y, layer);
}

int Transporter::LS_00552900()
{
    if (field_19c == TAKES &&
        (action_state == STATE_TURN || action_state == STATE_TURNING || action_state == STATE_WAIT ||
         action_state == STATE_DOWN || action_state == STATE_HOLD || action_state == STATE_UP))
        return 1;
    return 0;
}

int Transporter::LS_00552960()
{
    if (field_19c == PUTS &&
        (action_state == STATE_TURN || action_state == STATE_TURNING || action_state == STATE_DOWN ||
         action_state == STATE_PUT || action_state == STATE_UP))
        return 1;
    return 0;
}

int Transporter::LS_005529c0()
{
    if (field_19c == DROPS &&
        (action_state == STATE_TURN || action_state == STATE_TURNING || action_state == STATE_DOWN ||
         action_state == STATE_DROP || action_state == STATE_UP))
        return 1;
    return 0;
}

int Transporter::LS_00552a20()
{
    return transport_mount->carried() != 0;
}

int Transporter::LS_00552a70(int x, int y, int layer)
{
    if (!transport_mount->carried() ||
        !IS_A(transport_mount->carried(), OBJECT_VEHICLE) ||
        occupant(x, y, layer))
        return 0;
    DWORD flags = transport_mount->carried()->entry_values[38];
    DWORD kind = flags >> 3 & 7;
    if ((kind == 3 || kind == 4 || kind == 5) && layer == 1)
        return 0;
    if (kind == 0 || kind == 3 || kind == 4 || kind == 5 || kind == 1 || flags & 0x1000)
        if (stands_on(g_tiles[y][x], layer))
            return 1;
    if (kind == 2 || kind == 1 || flags & 0x1000)
        if (floats_on(g_tiles[y][x], layer))
            return 1;
    return 0;
}

int Transporter::LS_00552c00(int x, int y, int layer)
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

int Transporter::LS_00552d20(int x, int y, int layer, int distance)
{
    if (LS_00479fd0_s311(x, y, layer))
        return found(x, y, layer);
    if (!transport_mount->carried() ||
        !IS_A(transport_mount->carried(), OBJECT_VEHICLE))
        return 0;
    DWORD kind = transport_mount->carried()->entry_values[38] >> 3 & 7;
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

int Transporter::LS_005532b0()
{
    return LSDAT_007aaedc.x;
}

int Transporter::LS_005532e0()
{
    return LSDAT_007aaedc.y;
}

int Transporter::LS_00553310()
{
    return LSDAT_007aaedc.z;
}

void Transporter::LS_00553480(int x, int y, int layer)
{
    if (!flies() || !transport_mount->carried())
        FUN_004b5a10(x, y, layer);
}

void Transporter::LS_005534d0()
{
    if (!flies() || !transport_mount->carried())
        FUN_004b5e40();
}

void Transporter::LS_00553510(CountedObject *object)
{
    if (object && IS_A(object, OBJECT_TRANSPORT) && flies() &&
        transport_mount->carried())
        return;
    LS_004b6820(object);
}

void Transporter::LS_00553350(int x, int y, int layer)
{
    if (is_in_level(x, y, layer)) {
        field_1a6.x = x;
        field_1a6.y = y;
        field_1a6.z = layer;
    }
}

void Transporter::LS_005533b0()
{
    field_1a6.copy(Position(0, 0, 0xffff));
}

void Transporter::LS_00553400(int x, int y, int layer)
{
    if (is_in_level(x, y, layer)) {
        field_1ac.x = x;
        field_1ac.y = y;
        field_1ac.z = layer;
    }
}

void Transporter::LS_00553460()
{
    field_1ac.copy(Position(0, 0, 0xffff));
}
