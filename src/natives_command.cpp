// The Command* script natives (docs/HOOK.md, "The script natives"): each
// makes a command of its type, puts its parameters in, gives it to a unit
// (slot 346) and lets it go. The object a script passes is any of the map's;
// a unit is one whose kind (slot 0) has the bits 0x101.
#include <windows.h>
#include "unit.h"
#include "scripterror.h"
#include "port.h"
#include "commandnumbers.h"
#include "objectkind.h"

static inline int is_unit(CountedObject *object)
{
    return (object->class_bits() & OBJECT_ACTIVE) == OBJECT_ACTIVE;
}

static inline void give(CountedObject *unit, UnitCommand *command)
{
    static_cast<CActive *>(unit)->FUN_0040df70(command);
    release(command);
}

// The same for a command that has a point: it's there, so nothing tests it
static inline void give_point(CountedObject *unit, UnitCommand *command)
{
    static_cast<CActive *>(unit)->FUN_0040df70(command);
    command->give_up();
}

// The forms, by their arguments: none; a point (x, y, z: the command's
// first three bytes); a target, held at +0x24; and six integers, of which
// only the last three are kept, as a point (the lines, double lines and
// areas: what the first three are for, the code doesn't say).
extern "C" const char DAT_00749e80[];   // CommandStop
extern "C" const char DAT_00749e8c[];   // CommandLand
extern "C" const char DAT_00749e98[];   // CommandMove
extern "C" const char DAT_00749ea4[];   // CommandAttack
extern "C" const char DAT_00749eb4[];   // CommandAttackOnPoint
extern "C" const char DAT_00749ecc[];   // CommandEscort
extern "C" const char DAT_00749edc[];   // CommandHoldPosition
extern "C" const char DAT_00749ef0[];   // CommandPatrol
extern "C" const char DAT_00749f00[];   // CommandSetHarvestPoint
extern "C" const char DAT_00749f18[];   // CommandRepair
extern "C" const char DAT_00749f28[];   // CommandConvert
extern "C" const char DAT_00749f38[];   // CommandRepaint
extern "C" const char DAT_00749f48[];   // CommandUpgrade
extern "C" const char DAT_00749f58[];   // CommandSetContainerSource
extern "C" const char DAT_00749f74[];   // CommandGetSingleContainer
extern "C" const char DAT_00749f90[];   // CommandSetContainerDestination
extern "C" const char DAT_00749fb0[];   // CommandEnter
extern "C" const char DAT_00749fc0[];   // CommandSendSupplyRequest
extern "C" const char DAT_00749fdc[];   // CommandFlyForSupply
extern "C" const char DAT_00749ff0[];   // CommandSetTransporterSupplyCenter
extern "C" const char DAT_0074a014[];   // CommandMoveToSupplyCenterForLoading
extern "C" const char DAT_0074a038[];   // CommandUserNoParam0
extern "C" const char DAT_0074a04c[];   // CommandUserNoParam1
extern "C" const char DAT_0074a060[];   // CommandUserNoParam2
extern "C" const char DAT_0074a074[];   // CommandUserNoParam3
extern "C" const char DAT_0074a088[];   // CommandUserNoParam4
extern "C" const char DAT_0074a09c[];   // CommandUserNoParam5
extern "C" const char DAT_0074a0b0[];   // CommandUserNoParam6
extern "C" const char DAT_0074a0c4[];   // CommandUserNoParam7
extern "C" const char DAT_0074a0d8[];   // CommandUserNoParam8
extern "C" const char DAT_0074a0ec[];   // CommandUserNoParam9
extern "C" const char DAT_0074a100[];   // CommandUserObject0
extern "C" const char DAT_0074a114[];   // CommandUserObject1
extern "C" const char DAT_0074a128[];   // CommandUserObject2
extern "C" const char DAT_0074a13c[];   // CommandUserObject3
extern "C" const char DAT_0074a150[];   // CommandUserObject4
extern "C" const char DAT_0074a164[];   // CommandUserObject5
extern "C" const char DAT_0074a178[];   // CommandUserObject6
extern "C" const char DAT_0074a18c[];   // CommandUserObject7
extern "C" const char DAT_0074a1a0[];   // CommandUserObject8
extern "C" const char DAT_0074a1b4[];   // CommandUserObject9
extern "C" const char DAT_0074a1c8[];   // CommandUserPoint0
extern "C" const char DAT_0074a1dc[];   // CommandUserPoint1
extern "C" const char DAT_0074a1f0[];   // CommandUserPoint2
extern "C" const char DAT_0074a204[];   // CommandUserPoint3
extern "C" const char DAT_0074a218[];   // CommandUserPoint4
extern "C" const char DAT_0074a22c[];   // CommandUserPoint5
extern "C" const char DAT_0074a240[];   // CommandUserPoint6
extern "C" const char DAT_0074a254[];   // CommandUserPoint7
extern "C" const char DAT_0074a268[];   // CommandUserPoint8
extern "C" const char DAT_0074a27c[];   // CommandUserPoint9
extern "C" const char DAT_0074a290[];   // CommandUserLine0
extern "C" const char DAT_0074a2a4[];   // CommandUserLine1
extern "C" const char DAT_0074a2b8[];   // CommandUserLine2
extern "C" const char DAT_0074a2cc[];   // CommandUserLine3
extern "C" const char DAT_0074a2e0[];   // CommandUserLine4
extern "C" const char DAT_0074a2f4[];   // CommandUserLine5
extern "C" const char DAT_0074a308[];   // CommandUserLine6
extern "C" const char DAT_0074a31c[];   // CommandUserLine7
extern "C" const char DAT_0074a330[];   // CommandUserLine8
extern "C" const char DAT_0074a344[];   // CommandUserLine9
extern "C" const char DAT_0074a358[];   // CommandUserDoubleLine0
extern "C" const char DAT_0074a370[];   // CommandUserDoubleLine1
extern "C" const char DAT_0074a388[];   // CommandUserDoubleLine2
extern "C" const char DAT_0074a3a0[];   // CommandUserDoubleLine3
extern "C" const char DAT_0074a3b8[];   // CommandUserDoubleLine4
extern "C" const char DAT_0074a3d0[];   // CommandUserDoubleLine5
extern "C" const char DAT_0074a3e8[];   // CommandUserDoubleLine6
extern "C" const char DAT_0074a400[];   // CommandUserDoubleLine7
extern "C" const char DAT_0074a418[];   // CommandUserDoubleLine8
extern "C" const char DAT_0074a430[];   // CommandUserDoubleLine9
extern "C" const char DAT_0074a448[];   // CommandUserArea0
extern "C" const char DAT_0074a45c[];   // CommandUserArea1
extern "C" const char DAT_0074a470[];   // CommandUserArea2
extern "C" const char DAT_0074a484[];   // CommandUserArea3
extern "C" const char DAT_0074a498[];   // CommandUserArea4
extern "C" const char DAT_0074a4ac[];   // CommandUserArea5
extern "C" const char DAT_0074a4c0[];   // CommandUserArea6
extern "C" const char DAT_0074a4d4[];   // CommandUserArea7
extern "C" const char DAT_0074a4e8[];   // CommandUserArea8
extern "C" const char DAT_0074a4fc[];   // CommandUserArea9

extern "C" void __stdcall CommandStop(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_STOP));
        return;
    }
    ReportScriptError_V(DAT_00749e80, unit);
}

extern "C" void __stdcall CommandLand(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_LAND));
        return;
    }
    ReportScriptError_V(DAT_00749e8c, unit);
}

extern "C" void __stdcall CommandMove(CountedObject *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_MOVE);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(DAT_00749e98, unit, x, y, z);
}

extern "C" void __stdcall CommandAttack(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_ATTACK);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_00749ea4, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandAttackOnPoint(CountedObject *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_ATTACK_ON_POINT);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(DAT_00749eb4, unit, x, y, z);
}

extern "C" void __stdcall CommandEscort(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_ESCORT);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_00749ecc, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandHoldPosition(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_HOLD_POSITION));
        return;
    }
    ReportScriptError_V(DAT_00749edc, unit);
}

extern "C" void __stdcall CommandPatrol(CountedObject *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_PATROL);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(DAT_00749ef0, unit, x, y, z);
}

extern "C" void __stdcall CommandSetHarvestPoint(CountedObject *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_SET_HARVEST_POINT);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(DAT_00749f00, unit, x, y, z);
}

extern "C" void __stdcall CommandRepair(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_REPAIR);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_00749f18, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandConvert(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_CONVERT);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_00749f28, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandRepaint(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_REPAINT);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_00749f38, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUpgrade(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_UPGRADE);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_00749f48, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandSetContainerSource(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_SET_CONTAINER_SOURCE);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_00749f58, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandGetSingleContainer(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_GET_SINGLE_CONTAINER);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_00749f74, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandSetContainerDestination(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_SET_CONTAINER_DESTINATION);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_00749f90, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandEnter(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_ENTER);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_00749fb0, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandSendSupplyRequest(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_SEND_SUPPLY_REQUEST));
        return;
    }
    ReportScriptError_V(DAT_00749fc0, unit);
}

extern "C" void __stdcall CommandFlyForSupply(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_FLY_FOR_SUPPLY));
        return;
    }
    ReportScriptError_V(DAT_00749fdc, unit);
}

extern "C" void __stdcall CommandSetTransporterSupplyCenter(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_SET_TRANSPORTER_SUPPLY_CENTER);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_00749ff0, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandMoveToSupplyCenterForLoading(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_MOVE_TO_SUPPLY_CENTER_FOR_LOADING));
        return;
    }
    ReportScriptError_V(DAT_0074a014, unit);
}

extern "C" void __stdcall CommandUserNoParam0(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_USER_NO_PARAM_0));
        return;
    }
    ReportScriptError_V(DAT_0074a038, unit);
}

extern "C" void __stdcall CommandUserNoParam1(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x41));
        return;
    }
    ReportScriptError_V(DAT_0074a04c, unit);
}

extern "C" void __stdcall CommandUserNoParam2(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x42));
        return;
    }
    ReportScriptError_V(DAT_0074a060, unit);
}

extern "C" void __stdcall CommandUserNoParam3(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x43));
        return;
    }
    ReportScriptError_V(DAT_0074a074, unit);
}

extern "C" void __stdcall CommandUserNoParam4(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x44));
        return;
    }
    ReportScriptError_V(DAT_0074a088, unit);
}

extern "C" void __stdcall CommandUserNoParam5(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x45));
        return;
    }
    ReportScriptError_V(DAT_0074a09c, unit);
}

extern "C" void __stdcall CommandUserNoParam6(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x46));
        return;
    }
    ReportScriptError_V(DAT_0074a0b0, unit);
}

extern "C" void __stdcall CommandUserNoParam7(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x47));
        return;
    }
    ReportScriptError_V(DAT_0074a0c4, unit);
}

extern "C" void __stdcall CommandUserNoParam8(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x48));
        return;
    }
    ReportScriptError_V(DAT_0074a0d8, unit);
}

extern "C" void __stdcall CommandUserNoParam9(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_USER_NO_PARAM_9));
        return;
    }
    ReportScriptError_V(DAT_0074a0ec, unit);
}

extern "C" void __stdcall CommandUserObject0(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_USER_OBJECT_0);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_0074a100, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUserObject1(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x55);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_0074a114, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUserObject2(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x56);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_0074a128, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUserObject3(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x57);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_0074a13c, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUserObject4(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x58);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_0074a150, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUserObject5(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x59);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_0074a164, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUserObject6(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x5a);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_0074a178, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUserObject7(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x5b);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_0074a18c, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUserObject8(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x5c);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_0074a1a0, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUserObject9(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_USER_OBJECT_9);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_0074a1b4, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUserPoint0(CountedObject *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_USER_POINT_0);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(DAT_0074a1c8, unit, x, y, z);
}

extern "C" void __stdcall CommandUserPoint1(CountedObject *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x5f);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(DAT_0074a1dc, unit, x, y, z);
}

extern "C" void __stdcall CommandUserPoint2(CountedObject *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x60);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(DAT_0074a1f0, unit, x, y, z);
}

extern "C" void __stdcall CommandUserPoint3(CountedObject *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x61);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(DAT_0074a204, unit, x, y, z);
}

extern "C" void __stdcall CommandUserPoint4(CountedObject *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x62);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(DAT_0074a218, unit, x, y, z);
}

extern "C" void __stdcall CommandUserPoint5(CountedObject *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x63);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(DAT_0074a22c, unit, x, y, z);
}

extern "C" void __stdcall CommandUserPoint6(CountedObject *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x64);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(DAT_0074a240, unit, x, y, z);
}

extern "C" void __stdcall CommandUserPoint7(CountedObject *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x65);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(DAT_0074a254, unit, x, y, z);
}

extern "C" void __stdcall CommandUserPoint8(CountedObject *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x66);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(DAT_0074a268, unit, x, y, z);
}

extern "C" void __stdcall CommandUserPoint9(CountedObject *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_USER_POINT_9);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(DAT_0074a27c, unit, x, y, z);
}

extern "C" void __stdcall CommandUserLine0(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_USER_LINE_0);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a290, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserLine1(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x69);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a2a4, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserLine2(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x6a);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a2b8, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserLine3(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x6b);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a2cc, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserLine4(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x6c);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a2e0, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserLine5(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x6d);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a2f4, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserLine6(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x6e);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a308, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserLine7(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x6f);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a31c, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserLine8(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x70);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a330, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserLine9(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_USER_LINE_9);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a344, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserDoubleLine0(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_USER_DOUBLE_LINE_0);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a358, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserDoubleLine1(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x73);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a370, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserDoubleLine2(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x74);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a388, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserDoubleLine3(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x75);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a3a0, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserDoubleLine4(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x76);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a3b8, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserDoubleLine5(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x77);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a3d0, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserDoubleLine6(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x78);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a3e8, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserDoubleLine7(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x79);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a400, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserDoubleLine8(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x7a);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a418, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserDoubleLine9(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_USER_DOUBLE_LINE_9);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a430, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserArea0(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_USER_AREA_0);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a448, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserArea1(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x7d);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a45c, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserArea2(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x7e);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a470, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserArea3(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x7f);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a484, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserArea4(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x80);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a498, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserArea5(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x81);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a4ac, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserArea6(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x82);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a4c0, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserArea7(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x83);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a4d4, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserArea8(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x84);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a4e8, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserArea9(CountedObject *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_USER_AREA_9);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a4fc, unit, a, b, c, x, y, z);
}

// Lost Souls' own: a game recorded into a unit's commands, the transporters', the
// buildings' that make weather and more. Their names, the reports':
extern "C" const char LSDAT_0076887c[];   // BeginRecord
extern "C" const char LSDAT_00768888[];   // EndRecord
extern "C" const char LSDAT_00768894[];   // BeginQuickRecord
extern "C" const char LSDAT_007688a8[];   // EndQuickRecord
extern "C" const char LSDAT_007688b8[];   // RepeatRecordExecution
extern "C" const char LSDAT_007688d0[];   // ExecuteRecord
extern "C" const char LSDAT_00768ce0[];   // CommandTransporterGetUnit
extern "C" const char LSDAT_00768cfc[];   // CommandTransporterPutUnit
extern "C" const char LSDAT_00768d18[];   // CommandTransporterPutUnitToPoint
extern "C" const char LSDAT_00768d3c[];   // CommandTransporterDropUnit
extern "C" const char LSDAT_00768d58[];   // CommandTransporterDropUnitToPoint
extern "C" const char LSDAT_00768d7c[];   // CommandTransporterSetAutoGetUnit
extern "C" const char LSDAT_00768da0[];   // CommandTransporterSetAutoPutUnit
extern "C" const char LSDAT_0076929c[];   // BuildingTurnOnOff
extern "C" const char LSDAT_007692b0[];   // BuildingSuperAttack
extern "C" const char LSDAT_007692c4[];   // BuildingAutodestruction
extern "C" const char LSDAT_007692dc[];   // SoldBuilding
extern "C" const char LSDAT_007692ec[];   // BuildingCreateRain
extern "C" const char LSDAT_00769300[];   // BuildingCreateSnow
extern "C" const char LSDAT_00769314[];   // BuildingCreateRainStorm
extern "C" const char LSDAT_0076932c[];   // BuildingCreateMeteorRain
extern "C" const char LSDAT_00769348[];   // BuildingCreateWind
extern "C" const char LSDAT_0076935c[];   // BuildingRemoveCloud

extern "C" void __stdcall BeginRecord(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_BEGIN_RECORD));
        return;
    }
    ReportScriptError_V(LSDAT_0076887c, unit);
}

extern "C" void __stdcall EndRecord(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_END_RECORD));
        return;
    }
    ReportScriptError_V(LSDAT_00768888, unit);
}

extern "C" void __stdcall BeginQuickRecord(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_BEGIN_QUICK_RECORD));
        return;
    }
    ReportScriptError_V(LSDAT_00768894, unit);
}

extern "C" void __stdcall EndQuickRecord(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_END_QUICK_RECORD));
        return;
    }
    ReportScriptError_V(LSDAT_007688a8, unit);
}

extern "C" void __stdcall RepeatRecordExecution(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_REPEAT_RECORD_EXECUTION));
        return;
    }
    ReportScriptError_V(LSDAT_007688b8, unit);
}

extern "C" void __stdcall ExecuteRecord(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_EXECUTE_RECORD));
        return;
    }
    ReportScriptError_V(LSDAT_007688d0, unit);
}

extern "C" void __stdcall CommandTransporterGetUnit(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_TRANSPORTER_GET_UNIT);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(LSDAT_00768ce0, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandTransporterPutUnit(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_TRANSPORTER_PUT_UNIT));
        return;
    }
    ReportScriptError_V(LSDAT_00768cfc, unit);
}

extern "C" void __stdcall CommandTransporterPutUnitToPoint(CountedObject *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_TRANSPORTER_PUT_UNIT_TO_POINT);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(LSDAT_00768d18, unit, x, y, z);
}

extern "C" void __stdcall CommandTransporterDropUnit(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_TRANSPORTER_DROP_UNIT));
        return;
    }
    ReportScriptError_V(LSDAT_00768d3c, unit);
}

extern "C" void __stdcall CommandTransporterDropUnitToPoint(CountedObject *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_TRANSPORTER_DROP_UNIT_TO_POINT);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(LSDAT_00768d58, unit, x, y, z);
}

extern "C" void __stdcall CommandTransporterSetAutoGetUnit(CountedObject *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_TRANSPORTER_SET_AUTO_GET_UNIT);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(LSDAT_00768d7c, unit, x, y, z);
}

extern "C" void __stdcall CommandTransporterSetAutoPutUnit(CountedObject *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_TRANSPORTER_SET_AUTO_PUT_UNIT);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(LSDAT_00768da0, unit, x, y, z);
}

extern "C" void __stdcall BuildingTurnOnOff(CountedObject *building, int on)
{
    if (building && is_unit(building)) {
        UnitCommand *command = make_command(COMMAND_BUILDING_TURN_ON_OFF);
        command->parameters[0] = (BYTE)on;
        give_point(building, command);
        return;
    }
    ReportScriptError_I(LSDAT_0076929c, building, on);
}

extern "C" void __stdcall BuildingSuperAttack(CountedObject *building, int x, int y, int z)
{
    if (building && is_unit(building)) {
        UnitCommand *command = make_command(COMMAND_BUILDING_SUPER_ATTACK);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(building, command);
        return;
    }
    ReportScriptError_III(LSDAT_007692b0, building, x, y, z);
}

extern "C" void __stdcall BuildingAutodestruction(CountedObject *building)
{
    if (building && is_unit(building)) {
        give(building, make_command(COMMAND_BUILDING_AUTODESTRUCTION));
        return;
    }
    ReportScriptError_V(LSDAT_007692c4, building);
}

extern "C" void __stdcall SoldBuilding(CountedObject *building)
{
    if (building && is_unit(building)) {
        give(building, make_command(COMMAND_SELL_BUILDING));
        return;
    }
    ReportScriptError_V(LSDAT_007692dc, building);
}

extern "C" void __stdcall BuildingCreateRain(CountedObject *building, int x, int y, int z)
{
    if (building && is_unit(building)) {
        UnitCommand *command = make_command(COMMAND_CREATE_RAIN);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(building, command);
        return;
    }
    ReportScriptError_III(LSDAT_007692ec, building, x, y, z);
}

extern "C" void __stdcall BuildingCreateSnow(CountedObject *building, int x, int y, int z)
{
    if (building && is_unit(building)) {
        UnitCommand *command = make_command(COMMAND_CREATE_SNOW);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(building, command);
        return;
    }
    ReportScriptError_III(LSDAT_00769300, building, x, y, z);
}

extern "C" void __stdcall BuildingCreateRainStorm(CountedObject *building, int x, int y, int z)
{
    if (building && is_unit(building)) {
        UnitCommand *command = make_command(COMMAND_CREATE_RAIN_STORM);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(building, command);
        return;
    }
    ReportScriptError_III(LSDAT_00769314, building, x, y, z);
}

extern "C" void __stdcall BuildingCreateMeteorRain(CountedObject *building, int x, int y, int z)
{
    if (building && is_unit(building)) {
        UnitCommand *command = make_command(COMMAND_CREATE_METEOR_RAIN);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(building, command);
        return;
    }
    ReportScriptError_III(LSDAT_0076932c, building, x, y, z);
}

extern "C" void __stdcall BuildingCreateWind(CountedObject *building, int x, int y, int z)
{
    if (building && is_unit(building)) {
        UnitCommand *command = make_command(COMMAND_CREATE_WIND);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(building, command);
        return;
    }
    ReportScriptError_III(LSDAT_00769348, building, x, y, z);
}

extern "C" void __stdcall BuildingRemoveCloud(CountedObject *building, int x, int y, int z)
{
    if (building && is_unit(building)) {
        UnitCommand *command = make_command(COMMAND_REMOVE_CLOUD);
        command->parameters[0] = (BYTE)x;
        command->parameters[1] = (BYTE)y;
        command->parameters[2] = (BYTE)z;
        give_point(building, command);
        return;
    }
    ReportScriptError_III(LSDAT_0076935c, building, x, y, z);
}
