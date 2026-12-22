// The vehicles that carry another (LSClass_00754f10, src/transporter.h): told to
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

// The null object this file's functions store in a slot they clear: 0
static Class_0073d150 *const DAT_00754f0c = 0;

// The tile 0x552d20 finds
extern "C" Type_004127b0 LSDAT_007aaedc;

extern "C" void LS_00550220()
{
    LSDAT_007aaedc.copy(Type_004127b0(0, 0, 0));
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
        stream->field_8 = STATUS_MISUSE

// Whether a vehicle can be carried: one of the kinds that can, and down if it flies
static __forceinline int can_be_carried(Class_00732688 *unit)
{
    return unit && unit->field_10[38] & 0x100 && (!unit->flies() || unit->is_down());
}

// The vehicle on a tile, held; 0 if there's none
static __forceinline void find(int x, int y, int layer, Class_00732688 *&found)
{
    found = 0;
    FUN_005499b0(x, y, layer, (Class_0073d150 **)&found);
}

// --- the mount ----------------------------------------------------------------

LSClass_007549f8 *LSClass_007549f8::LS_00550020()
{
    FUN_0045dac0();
    set_vftable(this, &vftable);
    return this;
}

LSClass_007549f8 *LSClass_007549f8::LS_00550040(unsigned flags)
{
    set_vftable(this, &vftable);
    FUN_0045dba0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int LSClass_007549f8::LS_005500b0()
{
    return field_50->LS_00557310_s37();
}

Type_004127b0 LSClass_007549f8::LS_005500c0()
{
    Type_004127b0 point(0, 0, 0);
    field_14->FUN_005f0100(8, 0, &point);
    return Type_004127b0(point.field_0 + field_62, point.field_2 + field_64,
                         point.field_4 + field_66);
}

int LSClass_007549f8::LS_005501a0()
{
    return field_10[0x58 / 4] - field_10[0x54 / 4];
}

// --- made, let go of, saved ---------------------------------------------------

LSClass_00754f10 *LSClass_00754f10::LS_00550240()
{
    FUN_004a59b0();
    start(field_198, 0);
    field_1a0.copy(Type_004127b0(0, 0, 0));
    field_1a6.copy(Type_004127b0(0, 0, 0));
    field_1ac.copy(Type_004127b0(0, 0, 0));
    field_1b8.copy(Type_004127b0(0, 0, 0));
    set_vftable(this, &vftable);
    field_19c = 0;
    field_1b4 = 0;
    field_1a6.field_4 = 0xffff;
    field_1ac.field_4 = 0xffff;
    return this;
}

LSClass_00754f10 *LSClass_00754f10::LS_005502d0(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(field_198);
    FUN_004a5b60();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int LSClass_00754f10::LS_00550330(int entry)
{
    return FUN_004a5ca0(entry) != 0;
}

int LSClass_00754f10::LS_00550350(Class_0073d078 *stream)
{
    if (!FUN_004a6ff0(stream))
        return 0;
    read_object(stream, field_198);
    read_value(stream, field_19c);
    STREAM_PART(field_1a0, FUN_006ff8e0);
    STREAM_PART(field_1a6, FUN_006ff8e0);
    STREAM_PART(field_1ac, FUN_006ff8e0);
    read_value(stream, field_1b4);
    STREAM_PART(field_1b8, FUN_006ff8e0);
    return 1;
}

int LSClass_00754f10::LS_00550430(Class_0073d078 *stream)
{
    if (!FUN_004a7400(stream))
        return 0;
    stream->FUN_006ef0b0(field_198);
    write_value(stream, field_19c);
    STREAM_PART(field_1a0, FUN_006ff930);
    STREAM_PART(field_1a6, FUN_006ff930);
    STREAM_PART(field_1ac, FUN_006ff930);
    write_value(stream, field_1b4);
    STREAM_PART(field_1b8, FUN_006ff930);
    return 1;
}

void LSClass_00754f10::LS_005504f0()
{
    FUN_004a7810();
    if (field_1b4)
        set_occupant(field_1b8.field_0, field_1b8.field_2, field_1b8.field_4, 1);
}

int LSClass_00754f10::LS_00550550()
{
    if (!LS_004b3d40())
        return 0;
    if (field_198->carried())
        field_198->carried()->LS_005477a0(&field_24);
    return 1;
}

void LSClass_00754f10::LS_005505a0()
{
    Class_00733b90 *part = FUN_00477690();
    WORD seeing = part->field_22 | part->field_20;
    WORD others = ~FUN_00477690()->field_8->field_30;
    if (field_198->carried() && field_198->carried()->FUN_00477690()) {
        part = field_198->carried()->FUN_00477690();
        WORD own = part->field_20;
        WORD allied = part->field_22;
        part = field_198->carried()->FUN_00477690();
        seeing |= part->field_22 | part->field_20 | allied | own;
        others |= ~field_198->carried()->FUN_00477690()->field_8->field_30;
    }
    if (layer() == 0)
        FUN_0040ed90(seeing, others, 0);
    else
        FUN_0040f650(seeing, others, 0);
    FUN_004a7da0_s354();
}

void LSClass_00754f10::LS_005506c0()
{
    if (field_198->carried())
        field_198->carried()->FUN_004a7da0_s14();
    FUN_004a6ef0();
}

void LSClass_00754f10::LS_00550700(Class_0073a940 *level)
{
    FUN_004a6f70(level);
    if (field_198->carried()) {
        field_198->carried()->FUN_00547ac0_s15(level);
        if (field_198->carried()->FUN_00477690() &&
            field_198->carried()->FUN_00477690()->FUN_004c82b0() == level) {
            field_198->FUN_005463a0_s35(0);
            field_198->carried()->field_4 &= ~0x4000000;
        }
    }
}

int LSClass_00754f10::LS_005507b0(int a)
{
    if (field_198->carried() && (a == 0 || a == 2) && field_198->carried()->FUN_00477690()) {
        LSClass_007549f8 *mount = field_198;
        Class_00732688 *unit = mount->carried();
        unit->FUN_00477690()->FUN_004cb810(mount->carried(), a ? 3 : 0);
    }
    return FUN_004a6000(a);
}

void LSClass_00754f10::LS_00550850()
{
    LS_00550890();
    FUN_005358a0();
}

int LSClass_00754f10::LS_00550860()
{
    return flies();
}

void LSClass_00754f10::LS_00550890()
{
    for (int i = 0; i < 4; i++) {
        Class_00730aec *object = FUN_005463a0(i);
        if (object) {
            if ((object->FUN_00404110() & 0x2002) == 0x2002 ||
                ((object = object->FUN_005463a0(i)) != 0 &&
                 (object->FUN_00404110() & 0x2002) == 0x2002)) {
                hold(field_198, (LSClass_007549f8 *)object);
                return;
            }
        }
    }
}

void LSClass_00754f10::LS_00550920(int *cursors)
{
    FUN_004a9160(cursors);
    cursors[7] = 0x12;
    cursors[9] = 0x12;
    cursors[11] = 0x12;
    cursors[13] = 0x12;
    cursors[15] = 0x12;
    cursors[17] = 0x12;
    cursors[19] = 0x12;
    cursors[21] = 0x12;
}

void LSClass_00754f10::LS_00550950(Class_00733b90 *part, int b)
{
    Class_00733b90 *ours = FUN_00477690();
    if (!part || !(part->field_8->field_30 & ours->field_20))
        LS_00551fb0(1);
    if (field_198->carried())
        field_198->carried()->ChangePlayer(part, b);
    FUN_004a7e20(part, b);
}

void LSClass_00754f10::LS_005509d0()
{
    if (field_198->carried()) {
        Class_00732688 *unit;
        start(unit, field_198->carried());
        field_198->carried()->field_60 = 0;
        field_198->FUN_005463a0_s35(0);
        unit->field_4 &= ~0x4000000;
        Type_004127b0 point(0, 0, 0);
        unit->field_14->FUN_005f0100(0x2c, 0, &point);
        Type_004127b0 position(field_24.field_0, field_24.field_2,
                               field_24.field_4 + field_198->LS_005500c0().field_4 -
                                   point.field_4);
        BYTE facing[3] = {0, 0, 0};
        facing[0] = unit->field_2a + field_2a & 0xe0;
        unit->LS_004b3bc0(&position, facing);
        release(unit);
    }
    FUN_0040d6e0();
}

// --- its action ---------------------------------------------------------------

__forceinline int LSClass_00754f10::give_up()
{
    field_19c = 0;
    FUN_00536610(1);
    LS_00552190(field_1a0.field_0, field_1a0.field_2, field_1a0.field_4, 0);
    FUN_00535bb0(0);
    return 1;
}

__forceinline int LSClass_00754f10::near_tile()
{
    if ((WORD)layer() != field_1a0.field_4)
        return 0;
    return beside(field_1a0.field_0, field_1a0.field_2);
}

__forceinline BYTE LSClass_00754f10::way_to_tile(Class_00732688 *unit)
{
    if (flies())
        return field_198->field_10[0x5c / 4] + unit->field_2a;
    return field_198->field_10[0x5c / 4] +
           (angle_of(field_1a0.field_0 - tile_x(), field_1a0.field_2 - tile_y()) & 0xe0);
}

// Whether a vehicle that can be carried is one that can be taken now: one that
// flies has to be down, with its wings folded
static __forceinline int can_be_taken(Class_00732688 *unit)
{
    if (unit->flies() &&
        (!unit->is_down() || ((unit->field_10[38] & 7) == 2 && unit->field_178 / 6 != 0)))
        return 0;
    return !unit->IsMoving();
}

int LSClass_00754f10::LS_00550ae0()
{
    if (FUN_004a7ef0())
        return 1;
    switch (field_f8) {
    case STATE_TURN: {
        Class_00732688 *unit;
        if (field_19c == PUTS) {
            unit = field_198->carried();
        } else if (field_19c == DROPS) {
            unit = field_198->carried();
        } else {
            Class_00732688 *held;
            find(field_1a0.field_0, field_1a0.field_2, field_1a0.field_4, held);
            unit = can_be_carried(held) ? held : 0;
            release(held);
        }
        if (flies()) {
            if (field_19c == DROPS) {
                field_198->FUN_0045c070();
                FUN_00535bb0(STATE_DOWN);
                return 1;
            }
            if (!unit)
                return give_up();
            if (field_19c == TAKES) {
                LS_00552090(0);
                BYTE angle = way_to_tile(unit);
                Type_004127b0 point(0, 0, 0);
                unit->field_14->FUN_005f0100(0x2c, 0, &point);
                FUN_004a8fc0(angle, field_198->field_10[0x64 / 4] + unit->field_24.field_4 -
                                        field_198->LS_005500c0().field_4 + point.field_4);
            } else {
                BYTE angle = field_2a;
                int x = field_1a0.field_0;
                int y = field_1a0.field_2;
                int layer = field_1a0.field_4;
                Type_004127b0 point(0, 0, 0);
                unit->field_14->FUN_005f0100(0x2c, 0, &point);
                FUN_004a8fc0(angle, field_198->field_10[0x64 / 4] -
                                        field_198->LS_005500c0().field_4 +
                                        unit->FUN_00547c50(x, y, layer) + point.field_4);
            }
        } else {
            if (field_19c == TAKES && unit)
                unit->FUN_00547ac0_s108((BYTE)(
                    field_198->field_10[0x60 / 4] +
                    (angle_of(tile_x() - field_1a0.field_0, tile_y() - field_1a0.field_2) & 0xe0)));
            FUN_004a8fc0(way_to_tile(unit), 0);
        }
        FUN_00535bb0(STATE_TURNING);
        return 1;
    }
    case STATE_TURNING:
    case STATE_TURN_ONLY:
        if (FUN_004a90d0())
            return 1;
        if (flies())
            FUN_004a9150();
        FUN_00536610(0);
        if (field_f8 == STATE_TURNING) {
            if (field_19c == PUTS) {
                field_198->FUN_0045c070();
                FUN_00535bb0(STATE_DOWN);
                return 1;
            }
            if (flies()) {
                LS_00552090(1);
                field_198->FUN_0045bfc0();
                FUN_00535bb0(STATE_DOWN);
                return 1;
            }
            FUN_00535bb0(STATE_WAIT);
            return 1;
        }
    case STATE_STOP:
        return give_up();
    case STATE_WAIT: {
        Class_00732688 *unit;
        find(field_1a0.field_0, field_1a0.field_2, field_1a0.field_4, unit);
        if (unit && unit->field_10[38] & 0x100) {
            if (can_be_taken(unit) && (unit->field_f8 == 0 || unit->field_f8 == 1)) {
                field_198->FUN_0045bfc0();
                FUN_00535bb0(STATE_DOWN);
            } else {
                FUN_00535bb0(STATE_WAIT);
            }
        } else {
            give_up();
        }
        release(unit);
        return 1;
    }
    case STATE_DOWN:
        if (field_19c == PUTS) {
            if (!field_198->FUN_0045c0e0())
                FUN_00535bb0(STATE_PUT);
        } else if (field_19c == DROPS) {
            if (!field_198->FUN_0045c0e0())
                FUN_00535bb0(STATE_DROP);
        } else {
            if (!field_198->FUN_0045c030())
                FUN_00535bb0(STATE_HOLD);
        }
        return 1;
    case STATE_HOLD:
        if (!field_198->carried() && near_tile()) {
            Class_00732688 *unit;
            find(field_1a0.field_0, field_1a0.field_2, field_1a0.field_4, unit);
            if (unit && unit->field_10[38] & 0x100 && can_be_taken(unit)) {
                if (unit->field_f8 != 0 && unit->field_f8 != 1) {
                    FUN_00535bb0(STATE_HOLD);
                    release(unit);
                    return 1;
                }
                unit->field_2a -= (BYTE)(field_198->field_14->slot(9).field_6 + field_2a);
                field_198->FUN_00630160_s34(unit, 0);
                unit->FUN_00476a20(1);
                unit->field_4 |= 0x4000000;
                FUN_004157b0();
            }
            release(unit);
        }
        field_198->FUN_0045c000();
        FUN_00535bb0(STATE_UP);
        return 1;
    case STATE_PUT:
        LS_00552190(field_1a0.field_0, field_1a0.field_2, field_1a0.field_4, 0);
        if (near_tile()) {
            Class_00732688 *unit;
            start(unit, field_198->carried());
            field_198->carried()->field_60 = 0;
            field_198->FUN_005463a0_s35(0);
            unit->field_4 &= ~0x4000000;
            Type_004127b0 position((field_1a0.field_0 << 8) + 0x80,
                                   (field_1a0.field_2 << 8) + 0x80, field_1a0.field_4);
            BYTE facing[3] = {0, 0, 0};
            facing[0] = unit->field_2a + field_2a & 0xe0;
            unit->FUN_004b32c0(&position, facing, 0);
            FUN_004157b0();
            release(unit);
        }
        field_198->FUN_0045c0b0();
        FUN_00535bb0(STATE_UP);
        return 1;
    case STATE_DROP:
        if ((WORD)layer() == field_1a0.field_4 && tile_x() == field_1a0.field_0 &&
            tile_y() == field_1a0.field_2) {
            Class_00732688 *unit;
            start(unit, field_198->carried());
            field_198->carried()->field_60 = 0;
            field_198->FUN_005463a0_s35(0);
            unit->field_4 &= ~0x4000000;
            Type_004127b0 point(0, 0, 0);
            unit->field_14->FUN_005f0100(0x2c, 0, &point);
            Type_004127b0 position(field_24.field_0, field_24.field_2,
                                   field_198->LS_005500c0().field_4 -
                                       field_198->field_10[0x64 / 4] - point.field_4 +
                                       field_24.field_4);
            BYTE facing[3] = {0, 0, 0};
            facing[0] = unit->field_2a + field_2a & 0xe0;
            unit->LS_004b3bc0(&position, facing);
            FUN_004157b0();
            release(unit);
        }
        field_198->FUN_0045c0b0();
        FUN_00535bb0(STATE_UP);
        return 1;
    case STATE_UP:
        if (field_19c == PUTS || field_19c == DROPS) {
            if (field_198->FUN_0045c0e0())
                return 1;
        } else {
            if (field_198->FUN_0045c030())
                return 1;
        }
        return give_up();
    }
    return 0;
}

void LSClass_00754f10::LS_00551b90()
{
    int action = field_100.field_0;
    if (action >= ACTION_TAKE && action <= ACTION_DROP) {
        if (field_f8 == 0 || (field_f8 >= STATE_TURN && field_f8 <= STATE_STOP))
            LS_00551be0();
        else
            FUN_004a8980();
    } else {
        if (field_f8 >= STATE_TURN && field_f8 <= STATE_STOP)
            LS_00551fb0(0);
        else
            FUN_004a8980();
    }
}

// Whether it's where it can reach a tile: over it, flying, or beside it
__forceinline int LSClass_00754f10::beside(int x, int y)
{
    if (flies())
        return tile_x() == x && tile_y() == y;
    return (tile_x() == x && magnitude(tile_y() - y) == 1) ||
           (tile_y() == y && magnitude(tile_x() - x) == 1);
}

void LSClass_00754f10::LS_00551be0()
{
    WORD action = field_100.field_0;
    WORD x = field_100.field_2;
    WORD y = field_100.field_4;
    WORD z = field_100.field_6;
    Class_0073d150 *object;
    start(object, field_100.field_10.field_0);
    field_100.field_0 = 0;
    clear(field_100.field_10.field_0, DAT_00754f0c);
    if (action == ACTION_TAKE) {
        if (!field_198->carried() && layer() == z && beside(x, y) &&
            LS_00479fd0_s312(x, y, z)) {
            field_1a0.field_0 = x;
            field_1a0.field_2 = y;
            field_1a0.field_4 = z;
            field_19c = TAKES;
            FUN_00536610(0);
            FUN_00535bf0(STATE_TURN);
        }
    } else if (action == ACTION_PUT) {
        if (field_198->carried() && layer() == z && beside(x, y) &&
            LS_00479fd0_s311(x, y, z)) {
            field_1a0.field_0 = x;
            field_1a0.field_2 = y;
            field_1a0.field_4 = z;
            field_19c = PUTS;
            FUN_00536610(0);
            LS_00552190(field_1a0.field_0, field_1a0.field_2, field_1a0.field_4, 1);
            FUN_00535bf0(STATE_TURN);
        }
    } else if (action == ACTION_DROP) {
        if (field_198->carried() && flies() && layer() == z && tile_x() == x && tile_y() == y) {
            field_1a0.field_0 = x;
            field_1a0.field_2 = y;
            field_1a0.field_4 = z;
            field_19c = DROPS;
            FUN_00536610(0);
            FUN_00535bf0(STATE_TURN);
        }
    }
    release(object);
}

void LSClass_00754f10::LS_00551fb0(int done)
{
    switch (field_f8) {
    case STATE_TURN:
    case STATE_WAIT:
        FUN_00535bf0(STATE_STOP);
        break;
    case STATE_TURNING:
        LS_00552190(field_1a0.field_0, field_1a0.field_2, field_1a0.field_4, 0);
        FUN_00535bf0(STATE_TURN_ONLY);
        break;
    case STATE_DOWN:
        if (field_19c == PUTS || field_19c == DROPS)
            field_198->FUN_0045c0b0();
        else
            field_198->FUN_0045c000();
        FUN_00535bf0(STATE_UP);
        break;
    case STATE_HOLD:
        field_198->FUN_0045c000();
        FUN_00535bf0(STATE_UP);
        break;
    case STATE_PUT:
    case STATE_DROP:
        field_198->FUN_0045c0b0();
        FUN_00535bf0(STATE_UP);
        break;
    }
    if (done)
        field_19c = 0;
}

void LSClass_00754f10::LS_00552070()
{
    FUN_004a8f40();
    LS_00551fb0(1);
}

void LSClass_00754f10::LS_00552090(int all)
{
    Class_00732688 *unit;
    find(field_1a0.field_0, field_1a0.field_2, field_1a0.field_4, unit);
    if (can_be_carried(unit))
        unit->FUN_005463a0_s342(all ? field_198->LS_005501a0() + 5 : 30);
    release(unit);
}

__forceinline void LSClass_00754f10::give_tile_back()
{
    if (field_1b4) {
        field_1b4 = 0;
        set_occupant(field_1b8.field_0, field_1b8.field_2, field_1b8.field_4, 0);
    }
}

void LSClass_00754f10::LS_00552190(int x, int y, int layer, int on)
{
    if (on) {
        give_tile_back();
        field_1b4 = 1;
        field_1b8.field_0 = x;
        field_1b8.field_2 = y;
        field_1b8.field_4 = layer;
        set_occupant(field_1b8.field_0, field_1b8.field_2, field_1b8.field_4, 1);
    } else {
        give_tile_back();
    }
}

int LSClass_00754f10::LS_005522c0()
{
    return field_1a6.field_4 != 0xffff;
}

void LSClass_00754f10::LS_005522d0(Type_004127b0 *point)
{
    point->copy(field_1a6);
}

int LSClass_00754f10::LS_00552300()
{
    return field_1ac.field_4 != 0xffff;
}

void LSClass_00754f10::LS_00552310(Type_004127b0 *point)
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
static __forceinline const WCHAR *name_of(Type_006ce670 *script, int slot)
{
    Class_0073cf04 *code = script->field_8.field_0;
    if (code->field_84.field_4[slot].field_0)
        return code->FUN_006cfa00(slot, script->variables());
    return LSDAT_0077ae2c;
}

static __forceinline const WCHAR *second_of(Type_006ce670 *script, int slot)
{
    Class_0073cf04 *code = script->field_8.field_0;
    if (code->field_84.field_4[slot].field_0)
        return code->FUN_006cfb20(slot);
    return LSDAT_0077ae2c;
}

static __forceinline const WCHAR *description_of(Type_006ce670 *script, int slot)
{
    Class_0073cf04 *code = script->field_8.field_0;
    if (code->field_84.field_4[slot].field_0)
        return code->FUN_006cfb60(slot);
    return LSDAT_0077ae2c;
}

static __forceinline int flag_of(Type_006ce670 *script, int slot, int flag)
{
    Class_0073cf04 *code = script->field_8.field_0;
    if (code->field_84.field_4[slot].field_0)
        return code->FUN_006cfbd0(slot) & flag;
    return 0;
}

static __forceinline int key_of(Type_006ce670 *script, int slot)
{
    Class_0073cf04 *code = script->field_8.field_0;
    if (code->field_84.field_4[slot].field_0)
        return code->FUN_006cfba0(slot);
    return 0;
}

void LSClass_00754f10::LS_00552340(Class_00731024 *commands)
{
    for (int i = 5; i <= 0x8a; i++) {
        const WCHAR *name = name_of(field_f4, i);
        if (name && *name && (flies() || !wants_flying(i)) &&
            (field_198->carried() || !wants_carried(i))) {
            const WCHAR *second = second_of(field_f4, i);
            const WCHAR *description = description_of(field_f4, i);
            int d = flag_of(field_f4, i, 1);
            int c = flag_of(field_f4, i, 2);
            int key = key_of(field_f4, i);
            Type_0047ae00 made;
            made.set(i, 0, key, name, second, description, c, d);
            commands->FUN_00477e30(made);
        }
    }
}

int LSClass_00754f10::LS_005526d0(int command)
{
    if (command >= 5 && command <= 0x8a) {
        const WCHAR *name = name_of(field_f4, command);
        if (name && *name && (flies() || !wants_flying(command)) &&
            (field_198->carried() || !wants_carried(command)))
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

void LSClass_00754f10::LS_005527c0(int x, int y, int layer)
{
    if (FUN_00414dc0(x, y, layer))
        FUN_00535ef0(ACTION_TAKE, x, y, layer);
}

void LSClass_00754f10::LS_00552830(int x, int y, int layer)
{
    if (FUN_00414dc0(x, y, layer))
        FUN_00535ef0(ACTION_PUT, x, y, layer);
}

void LSClass_00754f10::LS_005528a0(int x, int y, int layer)
{
    if (FUN_00414dc0(x, y, layer))
        FUN_00535ef0(ACTION_DROP, x, y, layer);
}

int LSClass_00754f10::LS_00552900()
{
    if (field_19c == TAKES &&
        (field_f8 == STATE_TURN || field_f8 == STATE_TURNING || field_f8 == STATE_WAIT ||
         field_f8 == STATE_DOWN || field_f8 == STATE_HOLD || field_f8 == STATE_UP))
        return 1;
    return 0;
}

int LSClass_00754f10::LS_00552960()
{
    if (field_19c == PUTS &&
        (field_f8 == STATE_TURN || field_f8 == STATE_TURNING || field_f8 == STATE_DOWN ||
         field_f8 == STATE_PUT || field_f8 == STATE_UP))
        return 1;
    return 0;
}

int LSClass_00754f10::LS_005529c0()
{
    if (field_19c == DROPS &&
        (field_f8 == STATE_TURN || field_f8 == STATE_TURNING || field_f8 == STATE_DOWN ||
         field_f8 == STATE_DROP || field_f8 == STATE_UP))
        return 1;
    return 0;
}

int LSClass_00754f10::LS_00552a20()
{
    return field_198->carried() != 0;
}

int LSClass_00754f10::LS_00552a70(int x, int y, int layer)
{
    if (!field_198->carried() ||
        (field_198->carried()->FUN_00404110() & 0xc00101) != 0xc00101 ||
        occupant(x, y, layer))
        return 0;
    DWORD flags = field_198->carried()->field_10[38];
    DWORD kind = flags >> 3 & 7;
    if ((kind == 3 || kind == 4 || kind == 5) && layer == 1)
        return 0;
    if (kind == 0 || kind == 3 || kind == 4 || kind == 5 || kind == 1 || flags & 0x1000)
        if (stands_on(DAT_008dc8a0[y][x], layer))
            return 1;
    if (kind == 2 || kind == 1 || flags & 0x1000)
        if (floats_on(DAT_008dc8a0[y][x], layer))
            return 1;
    return 0;
}

int LSClass_00754f10::LS_00552c00(int x, int y, int layer)
{
    Class_00732688 *unit;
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
    DWORD cell = DAT_008dc8a0[y][x];
    if (cell >> (layer * 3 + 12) & 7)
        return 0;
    return (on_ground && stands_on(cell, layer)) || (afloat && floats_on(cell, layer));
}

static __forceinline int found(int x, int y, int layer)
{
    LSDAT_007aaedc.field_0 = x;
    LSDAT_007aaedc.field_2 = y;
    LSDAT_007aaedc.field_4 = layer;
    return 1;
}

int LSClass_00754f10::LS_00552d20(int x, int y, int layer, int distance)
{
    if (LS_00479fd0_s311(x, y, layer))
        return found(x, y, layer);
    if (!field_198->carried() ||
        (field_198->carried()->FUN_00404110() & 0xc00101) != 0xc00101)
        return 0;
    DWORD kind = field_198->carried()->field_10[38] >> 3 & 7;
    int on_ground = kind == 0 || kind == 3 || kind == 4 || kind == 5 || kind == 1;
    int afloat = kind == 2 || kind == 1;
    if ((kind == 3 || kind == 4 || kind == 5) && layer == 1)
        return 0;
    if (distance > 0x100)
        distance = 0x100;
    RECT edges = FUN_00477690()->FUN_004c82b0()->field_8;
    int border = FUN_00477690()->FUN_004c82b0()->field_34;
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

int LSClass_00754f10::LS_005532b0()
{
    return LSDAT_007aaedc.field_0;
}

int LSClass_00754f10::LS_005532e0()
{
    return LSDAT_007aaedc.field_2;
}

int LSClass_00754f10::LS_00553310()
{
    return LSDAT_007aaedc.field_4;
}

void LSClass_00754f10::LS_00553480(int x, int y, int layer)
{
    if (!flies() || !field_198->carried())
        FUN_004b5a10(x, y, layer);
}

void LSClass_00754f10::LS_005534d0()
{
    if (!flies() || !field_198->carried())
        FUN_004b5e40();
}

void LSClass_00754f10::LS_00553510(Class_0073d150 *object)
{
    if (object && (object->FUN_00404110() & 0x4040101) == 0x4040101 && flies() &&
        field_198->carried())
        return;
    LS_004b6820(object);
}

void LSClass_00754f10::LS_00553350(int x, int y, int layer)
{
    if (FUN_00414dc0(x, y, layer)) {
        field_1a6.field_0 = x;
        field_1a6.field_2 = y;
        field_1a6.field_4 = layer;
    }
}

void LSClass_00754f10::LS_005533b0()
{
    field_1a6.copy(Type_004127b0(0, 0, 0xffff));
}

void LSClass_00754f10::LS_00553400(int x, int y, int layer)
{
    if (FUN_00414dc0(x, y, layer)) {
        field_1ac.field_0 = x;
        field_1ac.field_2 = y;
        field_1ac.field_4 = layer;
    }
}

void LSClass_00754f10::LS_00553460()
{
    field_1ac.copy(Type_004127b0(0, 0, 0xffff));
}
