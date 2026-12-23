// The Command* script natives (docs/HOOK.md, "The script natives"): each
// makes a command of its type, puts its parameters in, gives it to a unit
// (slot 346) and lets it go. The object a script passes is any of the map's;
// a unit is one whose kind (slot 0) has the bits 0x101.
#include <windows.h>
#include "unit.h"
#include "scripterror.h"
#include "port.h"

static inline int is_unit(Class_0073d150 *object)
{
    return (object->FUN_00404110() & 0x101) == 0x101;
}

static inline void give(Class_0073d150 *unit, Class_0072dd94 *command)
{
    static_cast<Class_0072b6fc *>(unit)->FUN_0040df70(command);
    release(command);
}

// The same for a command that has a point: it's there, so nothing tests it
static inline void give_point(Class_0073d150 *unit, Class_0072dd94 *command)
{
    static_cast<Class_0072b6fc *>(unit)->FUN_0040df70(command);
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

extern "C" void __stdcall CommandStop(Class_0073d150 *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x5));
        return;
    }
    ReportScriptError_V(DAT_00749e80, unit);
}

extern "C" void __stdcall CommandLand(Class_0073d150 *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x6));
        return;
    }
    ReportScriptError_V(DAT_00749e8c, unit);
}

extern "C" void __stdcall CommandMove(Class_0073d150 *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x7);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(DAT_00749e98, unit, x, y, z);
}

extern "C" void __stdcall CommandAttack(Class_0073d150 *unit, Class_0073d150 *target)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x8);
        hold(command->field_24, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_00749ea4, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandAttackOnPoint(Class_0073d150 *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x9);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(DAT_00749eb4, unit, x, y, z);
}

extern "C" void __stdcall CommandEscort(Class_0073d150 *unit, Class_0073d150 *target)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0xa);
        hold(command->field_24, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_00749ecc, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandHoldPosition(Class_0073d150 *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0xb));
        return;
    }
    ReportScriptError_V(DAT_00749edc, unit);
}

extern "C" void __stdcall CommandPatrol(Class_0073d150 *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0xc);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(DAT_00749ef0, unit, x, y, z);
}

extern "C" void __stdcall CommandSetHarvestPoint(Class_0073d150 *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0xd);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(DAT_00749f00, unit, x, y, z);
}

extern "C" void __stdcall CommandRepair(Class_0073d150 *unit, Class_0073d150 *target)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0xe);
        hold(command->field_24, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_00749f18, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandConvert(Class_0073d150 *unit, Class_0073d150 *target)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0xf);
        hold(command->field_24, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_00749f28, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandRepaint(Class_0073d150 *unit, Class_0073d150 *target)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x10);
        hold(command->field_24, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_00749f38, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUpgrade(Class_0073d150 *unit, Class_0073d150 *target)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x11);
        hold(command->field_24, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_00749f48, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandSetContainerSource(Class_0073d150 *unit, Class_0073d150 *target)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x1a);
        hold(command->field_24, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_00749f58, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandGetSingleContainer(Class_0073d150 *unit, Class_0073d150 *target)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x1b);
        hold(command->field_24, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_00749f74, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandSetContainerDestination(Class_0073d150 *unit, Class_0073d150 *target)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x1c);
        hold(command->field_24, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_00749f90, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandEnter(Class_0073d150 *unit, Class_0073d150 *target)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x1d);
        hold(command->field_24, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_00749fb0, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandSendSupplyRequest(Class_0073d150 *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x1e));
        return;
    }
    ReportScriptError_V(DAT_00749fc0, unit);
}

extern "C" void __stdcall CommandFlyForSupply(Class_0073d150 *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x1f));
        return;
    }
    ReportScriptError_V(DAT_00749fdc, unit);
}

extern "C" void __stdcall CommandSetTransporterSupplyCenter(Class_0073d150 *unit, Class_0073d150 *target)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x2d);
        hold(command->field_24, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_00749ff0, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandMoveToSupplyCenterForLoading(Class_0073d150 *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x2e));
        return;
    }
    ReportScriptError_V(DAT_0074a014, unit);
}

extern "C" void __stdcall CommandUserNoParam0(Class_0073d150 *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x40));
        return;
    }
    ReportScriptError_V(DAT_0074a038, unit);
}

extern "C" void __stdcall CommandUserNoParam1(Class_0073d150 *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x41));
        return;
    }
    ReportScriptError_V(DAT_0074a04c, unit);
}

extern "C" void __stdcall CommandUserNoParam2(Class_0073d150 *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x42));
        return;
    }
    ReportScriptError_V(DAT_0074a060, unit);
}

extern "C" void __stdcall CommandUserNoParam3(Class_0073d150 *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x43));
        return;
    }
    ReportScriptError_V(DAT_0074a074, unit);
}

extern "C" void __stdcall CommandUserNoParam4(Class_0073d150 *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x44));
        return;
    }
    ReportScriptError_V(DAT_0074a088, unit);
}

extern "C" void __stdcall CommandUserNoParam5(Class_0073d150 *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x45));
        return;
    }
    ReportScriptError_V(DAT_0074a09c, unit);
}

extern "C" void __stdcall CommandUserNoParam6(Class_0073d150 *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x46));
        return;
    }
    ReportScriptError_V(DAT_0074a0b0, unit);
}

extern "C" void __stdcall CommandUserNoParam7(Class_0073d150 *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x47));
        return;
    }
    ReportScriptError_V(DAT_0074a0c4, unit);
}

extern "C" void __stdcall CommandUserNoParam8(Class_0073d150 *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x48));
        return;
    }
    ReportScriptError_V(DAT_0074a0d8, unit);
}

extern "C" void __stdcall CommandUserNoParam9(Class_0073d150 *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x49));
        return;
    }
    ReportScriptError_V(DAT_0074a0ec, unit);
}

extern "C" void __stdcall CommandUserObject0(Class_0073d150 *unit, Class_0073d150 *target)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x54);
        hold(command->field_24, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_0074a100, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUserObject1(Class_0073d150 *unit, Class_0073d150 *target)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x55);
        hold(command->field_24, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_0074a114, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUserObject2(Class_0073d150 *unit, Class_0073d150 *target)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x56);
        hold(command->field_24, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_0074a128, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUserObject3(Class_0073d150 *unit, Class_0073d150 *target)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x57);
        hold(command->field_24, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_0074a13c, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUserObject4(Class_0073d150 *unit, Class_0073d150 *target)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x58);
        hold(command->field_24, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_0074a150, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUserObject5(Class_0073d150 *unit, Class_0073d150 *target)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x59);
        hold(command->field_24, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_0074a164, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUserObject6(Class_0073d150 *unit, Class_0073d150 *target)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x5a);
        hold(command->field_24, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_0074a178, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUserObject7(Class_0073d150 *unit, Class_0073d150 *target)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x5b);
        hold(command->field_24, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_0074a18c, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUserObject8(Class_0073d150 *unit, Class_0073d150 *target)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x5c);
        hold(command->field_24, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_0074a1a0, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUserObject9(Class_0073d150 *unit, Class_0073d150 *target)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x5d);
        hold(command->field_24, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(DAT_0074a1b4, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUserPoint0(Class_0073d150 *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x5e);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(DAT_0074a1c8, unit, x, y, z);
}

extern "C" void __stdcall CommandUserPoint1(Class_0073d150 *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x5f);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(DAT_0074a1dc, unit, x, y, z);
}

extern "C" void __stdcall CommandUserPoint2(Class_0073d150 *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x60);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(DAT_0074a1f0, unit, x, y, z);
}

extern "C" void __stdcall CommandUserPoint3(Class_0073d150 *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x61);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(DAT_0074a204, unit, x, y, z);
}

extern "C" void __stdcall CommandUserPoint4(Class_0073d150 *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x62);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(DAT_0074a218, unit, x, y, z);
}

extern "C" void __stdcall CommandUserPoint5(Class_0073d150 *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x63);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(DAT_0074a22c, unit, x, y, z);
}

extern "C" void __stdcall CommandUserPoint6(Class_0073d150 *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x64);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(DAT_0074a240, unit, x, y, z);
}

extern "C" void __stdcall CommandUserPoint7(Class_0073d150 *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x65);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(DAT_0074a254, unit, x, y, z);
}

extern "C" void __stdcall CommandUserPoint8(Class_0073d150 *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x66);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(DAT_0074a268, unit, x, y, z);
}

extern "C" void __stdcall CommandUserPoint9(Class_0073d150 *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x67);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(DAT_0074a27c, unit, x, y, z);
}

extern "C" void __stdcall CommandUserLine0(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x68);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a290, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserLine1(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x69);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a2a4, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserLine2(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x6a);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a2b8, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserLine3(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x6b);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a2cc, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserLine4(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x6c);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a2e0, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserLine5(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x6d);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a2f4, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserLine6(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x6e);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a308, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserLine7(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x6f);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a31c, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserLine8(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x70);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a330, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserLine9(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x71);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a344, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserDoubleLine0(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x72);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a358, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserDoubleLine1(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x73);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a370, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserDoubleLine2(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x74);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a388, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserDoubleLine3(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x75);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a3a0, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserDoubleLine4(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x76);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a3b8, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserDoubleLine5(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x77);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a3d0, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserDoubleLine6(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x78);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a3e8, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserDoubleLine7(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x79);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a400, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserDoubleLine8(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x7a);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a418, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserDoubleLine9(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x7b);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a430, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserArea0(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x7c);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a448, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserArea1(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x7d);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a45c, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserArea2(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x7e);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a470, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserArea3(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x7f);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a484, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserArea4(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x80);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a498, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserArea5(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x81);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a4ac, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserArea6(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x82);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a4c0, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserArea7(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x83);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a4d4, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserArea8(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x84);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_IIIIII(DAT_0074a4e8, unit, a, b, c, x, y, z);
}

extern "C" void __stdcall CommandUserArea9(Class_0073d150 *unit, int a, int b, int c, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x85);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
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

extern "C" void __stdcall BeginRecord(Class_0073d150 *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x11a));
        return;
    }
    ReportScriptError_V(LSDAT_0076887c, unit);
}

extern "C" void __stdcall EndRecord(Class_0073d150 *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x11b));
        return;
    }
    ReportScriptError_V(LSDAT_00768888, unit);
}

extern "C" void __stdcall BeginQuickRecord(Class_0073d150 *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x11d));
        return;
    }
    ReportScriptError_V(LSDAT_00768894, unit);
}

extern "C" void __stdcall EndQuickRecord(Class_0073d150 *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x11e));
        return;
    }
    ReportScriptError_V(LSDAT_007688a8, unit);
}

extern "C" void __stdcall RepeatRecordExecution(Class_0073d150 *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x11f));
        return;
    }
    ReportScriptError_V(LSDAT_007688b8, unit);
}

extern "C" void __stdcall ExecuteRecord(Class_0073d150 *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x11c));
        return;
    }
    ReportScriptError_V(LSDAT_007688d0, unit);
}

extern "C" void __stdcall CommandTransporterGetUnit(Class_0073d150 *unit, Class_0073d150 *target)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x2f);
        hold(command->field_24, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(LSDAT_00768ce0, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandTransporterPutUnit(Class_0073d150 *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x30));
        return;
    }
    ReportScriptError_V(LSDAT_00768cfc, unit);
}

extern "C" void __stdcall CommandTransporterPutUnitToPoint(Class_0073d150 *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x31);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(LSDAT_00768d18, unit, x, y, z);
}

extern "C" void __stdcall CommandTransporterDropUnit(Class_0073d150 *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x32));
        return;
    }
    ReportScriptError_V(LSDAT_00768d3c, unit);
}

extern "C" void __stdcall CommandTransporterDropUnitToPoint(Class_0073d150 *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x33);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(LSDAT_00768d58, unit, x, y, z);
}

extern "C" void __stdcall CommandTransporterSetAutoGetUnit(Class_0073d150 *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x35);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(LSDAT_00768d7c, unit, x, y, z);
}

extern "C" void __stdcall CommandTransporterSetAutoPutUnit(Class_0073d150 *unit, int x, int y, int z)
{
    if (unit && is_unit(unit)) {
        Class_0072dd94 *command = make_command(0x36);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(unit, command);
        return;
    }
    ReportScriptError_III(LSDAT_00768da0, unit, x, y, z);
}

extern "C" void __stdcall BuildingTurnOnOff(Class_0073d150 *building, int on)
{
    if (building && is_unit(building)) {
        Class_0072dd94 *command = make_command(0x12a);
        command->field_10[0] = (BYTE)on;
        give_point(building, command);
        return;
    }
    ReportScriptError_I(LSDAT_0076929c, building, on);
}

extern "C" void __stdcall BuildingSuperAttack(Class_0073d150 *building, int x, int y, int z)
{
    if (building && is_unit(building)) {
        Class_0072dd94 *command = make_command(0x120);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(building, command);
        return;
    }
    ReportScriptError_III(LSDAT_007692b0, building, x, y, z);
}

extern "C" void __stdcall BuildingAutodestruction(Class_0073d150 *building)
{
    if (building && is_unit(building)) {
        give(building, make_command(0x12b));
        return;
    }
    ReportScriptError_V(LSDAT_007692c4, building);
}

extern "C" void __stdcall SoldBuilding(Class_0073d150 *building)
{
    if (building && is_unit(building)) {
        give(building, make_command(0x12c));
        return;
    }
    ReportScriptError_V(LSDAT_007692dc, building);
}

extern "C" void __stdcall BuildingCreateRain(Class_0073d150 *building, int x, int y, int z)
{
    if (building && is_unit(building)) {
        Class_0072dd94 *command = make_command(0x12f);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(building, command);
        return;
    }
    ReportScriptError_III(LSDAT_007692ec, building, x, y, z);
}

extern "C" void __stdcall BuildingCreateSnow(Class_0073d150 *building, int x, int y, int z)
{
    if (building && is_unit(building)) {
        Class_0072dd94 *command = make_command(0x130);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(building, command);
        return;
    }
    ReportScriptError_III(LSDAT_00769300, building, x, y, z);
}

extern "C" void __stdcall BuildingCreateRainStorm(Class_0073d150 *building, int x, int y, int z)
{
    if (building && is_unit(building)) {
        Class_0072dd94 *command = make_command(0x131);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(building, command);
        return;
    }
    ReportScriptError_III(LSDAT_00769314, building, x, y, z);
}

extern "C" void __stdcall BuildingCreateMeteorRain(Class_0073d150 *building, int x, int y, int z)
{
    if (building && is_unit(building)) {
        Class_0072dd94 *command = make_command(0x132);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(building, command);
        return;
    }
    ReportScriptError_III(LSDAT_0076932c, building, x, y, z);
}

extern "C" void __stdcall BuildingCreateWind(Class_0073d150 *building, int x, int y, int z)
{
    if (building && is_unit(building)) {
        Class_0072dd94 *command = make_command(0x133);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(building, command);
        return;
    }
    ReportScriptError_III(LSDAT_00769348, building, x, y, z);
}

extern "C" void __stdcall BuildingRemoveCloud(Class_0073d150 *building, int x, int y, int z)
{
    if (building && is_unit(building)) {
        Class_0072dd94 *command = make_command(0x134);
        command->field_10[0] = (BYTE)x;
        command->field_10[1] = (BYTE)y;
        command->field_10[2] = (BYTE)z;
        give_point(building, command);
        return;
    }
    ReportScriptError_III(LSDAT_0076935c, building, x, y, z);
}
