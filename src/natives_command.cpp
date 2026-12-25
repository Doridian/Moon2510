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
    return IS_A(object, OBJECT_ACTIVE);
}

static inline void give(CountedObject *unit, UnitCommand *command)
{
    static_cast<CActive *>(unit)->take_command(command);
    release(command);
}

// The same for a command that has a point: it's there, so nothing tests it
static inline void give_point(CountedObject *unit, UnitCommand *command)
{
    static_cast<CActive *>(unit)->take_command(command);
    command->give_up();
}

// The forms, by their arguments: none; a point (x, y, z: the command's
// first three bytes); a target, held at +0x24; and six integers, of which
// only the last three are kept, as a point (the lines, double lines and
// areas: what the first three are for, the code doesn't say).
extern "C" const char g_command_stop_name[];  // CommandStop
extern "C" const char g_command_land_name[];  // CommandLand
extern "C" const char g_command_move_name[];  // CommandMove
extern "C" const char g_command_attack_name[];  // CommandAttack
extern "C" const char g_command_attack_on_point_name[];  // CommandAttackOnPoint
extern "C" const char g_command_escort_name[];  // CommandEscort
extern "C" const char g_command_hold_position_name[];  // CommandHoldPosition
extern "C" const char g_command_patrol_name[];  // CommandPatrol
extern "C" const char g_command_set_harvest_point_name[];  // CommandSetHarvestPoint
extern "C" const char g_command_repair_name[];  // CommandRepair
extern "C" const char g_command_convert_name[];  // CommandConvert
extern "C" const char g_command_repaint_name[];  // CommandRepaint
extern "C" const char g_command_upgrade_name[];  // CommandUpgrade
extern "C" const char g_command_set_container_source_name[];  // CommandSetContainerSource
extern "C" const char g_command_get_single_container_name[];  // CommandGetSingleContainer
extern "C" const char g_command_set_container_destination_name[];  // CommandSetContainerDestination
extern "C" const char g_command_enter_name[];  // CommandEnter
extern "C" const char g_command_send_supply_request_name[];  // CommandSendSupplyRequest
extern "C" const char g_command_fly_for_supply_name[];  // CommandFlyForSupply
extern "C" const char g_command_set_transporter_supply_center_name[];  // CommandSetTransporterSupplyCenter
extern "C" const char g_command_move_to_supply_center_for_loading_name[];  // CommandMoveToSupplyCenterForLoading
extern "C" const char g_command_user_no_param0_name[];  // CommandUserNoParam0
extern "C" const char g_command_user_no_param1_name[];  // CommandUserNoParam1
extern "C" const char g_command_user_no_param2_name[];  // CommandUserNoParam2
extern "C" const char g_command_user_no_param3_name[];  // CommandUserNoParam3
extern "C" const char g_command_user_no_param4_name[];  // CommandUserNoParam4
extern "C" const char g_command_user_no_param5_name[];  // CommandUserNoParam5
extern "C" const char g_command_user_no_param6_name[];  // CommandUserNoParam6
extern "C" const char g_command_user_no_param7_name[];  // CommandUserNoParam7
extern "C" const char g_command_user_no_param8_name[];  // CommandUserNoParam8
extern "C" const char g_command_user_no_param9_name[];  // CommandUserNoParam9
extern "C" const char g_command_user_object0_name[];  // CommandUserObject0
extern "C" const char g_command_user_object1_name[];  // CommandUserObject1
extern "C" const char g_command_user_object2_name[];  // CommandUserObject2
extern "C" const char g_command_user_object3_name[];  // CommandUserObject3
extern "C" const char g_command_user_object4_name[];  // CommandUserObject4
extern "C" const char g_command_user_object5_name[];  // CommandUserObject5
extern "C" const char g_command_user_object6_name[];  // CommandUserObject6
extern "C" const char g_command_user_object7_name[];  // CommandUserObject7
extern "C" const char g_command_user_object8_name[];  // CommandUserObject8
extern "C" const char g_command_user_object9_name[];  // CommandUserObject9
extern "C" const char g_command_user_point0_name[];  // CommandUserPoint0
extern "C" const char g_command_user_point1_name[];  // CommandUserPoint1
extern "C" const char g_command_user_point2_name[];  // CommandUserPoint2
extern "C" const char g_command_user_point3_name[];  // CommandUserPoint3
extern "C" const char g_command_user_point4_name[];  // CommandUserPoint4
extern "C" const char g_command_user_point5_name[];  // CommandUserPoint5
extern "C" const char g_command_user_point6_name[];  // CommandUserPoint6
extern "C" const char g_command_user_point7_name[];  // CommandUserPoint7
extern "C" const char g_command_user_point8_name[];  // CommandUserPoint8
extern "C" const char g_command_user_point9_name[];  // CommandUserPoint9
extern "C" const char g_command_user_line0_name[];  // CommandUserLine0
extern "C" const char g_command_user_line1_name[];  // CommandUserLine1
extern "C" const char g_command_user_line2_name[];  // CommandUserLine2
extern "C" const char g_command_user_line3_name[];  // CommandUserLine3
extern "C" const char g_command_user_line4_name[];  // CommandUserLine4
extern "C" const char g_command_user_line5_name[];  // CommandUserLine5
extern "C" const char g_command_user_line6_name[];  // CommandUserLine6
extern "C" const char g_command_user_line7_name[];  // CommandUserLine7
extern "C" const char g_command_user_line8_name[];  // CommandUserLine8
extern "C" const char g_command_user_line9_name[];  // CommandUserLine9
extern "C" const char g_command_user_double_line0_name[];  // CommandUserDoubleLine0
extern "C" const char g_command_user_double_line1_name[];  // CommandUserDoubleLine1
extern "C" const char g_command_user_double_line2_name[];  // CommandUserDoubleLine2
extern "C" const char g_command_user_double_line3_name[];  // CommandUserDoubleLine3
extern "C" const char g_command_user_double_line4_name[];  // CommandUserDoubleLine4
extern "C" const char g_command_user_double_line5_name[];  // CommandUserDoubleLine5
extern "C" const char g_command_user_double_line6_name[];  // CommandUserDoubleLine6
extern "C" const char g_command_user_double_line7_name[];  // CommandUserDoubleLine7
extern "C" const char g_command_user_double_line8_name[];  // CommandUserDoubleLine8
extern "C" const char g_command_user_double_line9_name[];  // CommandUserDoubleLine9
extern "C" const char g_command_user_area0_name[];  // CommandUserArea0
extern "C" const char g_command_user_area1_name[];  // CommandUserArea1
extern "C" const char g_command_user_area2_name[];  // CommandUserArea2
extern "C" const char g_command_user_area3_name[];  // CommandUserArea3
extern "C" const char g_command_user_area4_name[];  // CommandUserArea4
extern "C" const char g_command_user_area5_name[];  // CommandUserArea5
extern "C" const char g_command_user_area6_name[];  // CommandUserArea6
extern "C" const char g_command_user_area7_name[];  // CommandUserArea7
extern "C" const char g_command_user_area8_name[];  // CommandUserArea8
extern "C" const char g_command_user_area9_name[];  // CommandUserArea9

extern "C" void __stdcall CommandStop(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_STOP));
        return;
    }
    ReportScriptError_V(g_command_stop_name, unit);
}

extern "C" void __stdcall CommandLand(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_LAND));
        return;
    }
    ReportScriptError_V(g_command_land_name, unit);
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
    ReportScriptError_III(g_command_move_name, unit, x, y, z);
}

extern "C" void __stdcall CommandAttack(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_ATTACK);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(g_command_attack_name, unit, SHOWN_ADDRESS(target));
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
    ReportScriptError_III(g_command_attack_on_point_name, unit, x, y, z);
}

extern "C" void __stdcall CommandEscort(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_ESCORT);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(g_command_escort_name, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandHoldPosition(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_HOLD_POSITION));
        return;
    }
    ReportScriptError_V(g_command_hold_position_name, unit);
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
    ReportScriptError_III(g_command_patrol_name, unit, x, y, z);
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
    ReportScriptError_III(g_command_set_harvest_point_name, unit, x, y, z);
}

extern "C" void __stdcall CommandRepair(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_REPAIR);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(g_command_repair_name, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandConvert(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_CONVERT);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(g_command_convert_name, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandRepaint(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_REPAINT);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(g_command_repaint_name, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUpgrade(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_UPGRADE);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(g_command_upgrade_name, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandSetContainerSource(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_SET_CONTAINER_SOURCE);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(g_command_set_container_source_name, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandGetSingleContainer(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_GET_SINGLE_CONTAINER);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(g_command_get_single_container_name, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandSetContainerDestination(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_SET_CONTAINER_DESTINATION);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(g_command_set_container_destination_name, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandEnter(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_ENTER);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(g_command_enter_name, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandSendSupplyRequest(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_SEND_SUPPLY_REQUEST));
        return;
    }
    ReportScriptError_V(g_command_send_supply_request_name, unit);
}

extern "C" void __stdcall CommandFlyForSupply(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_FLY_FOR_SUPPLY));
        return;
    }
    ReportScriptError_V(g_command_fly_for_supply_name, unit);
}

extern "C" void __stdcall CommandSetTransporterSupplyCenter(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_SET_TRANSPORTER_SUPPLY_CENTER);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(g_command_set_transporter_supply_center_name, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandMoveToSupplyCenterForLoading(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_MOVE_TO_SUPPLY_CENTER_FOR_LOADING));
        return;
    }
    ReportScriptError_V(g_command_move_to_supply_center_for_loading_name, unit);
}

extern "C" void __stdcall CommandUserNoParam0(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_USER_NO_PARAM_0));
        return;
    }
    ReportScriptError_V(g_command_user_no_param0_name, unit);
}

extern "C" void __stdcall CommandUserNoParam1(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x41));
        return;
    }
    ReportScriptError_V(g_command_user_no_param1_name, unit);
}

extern "C" void __stdcall CommandUserNoParam2(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x42));
        return;
    }
    ReportScriptError_V(g_command_user_no_param2_name, unit);
}

extern "C" void __stdcall CommandUserNoParam3(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x43));
        return;
    }
    ReportScriptError_V(g_command_user_no_param3_name, unit);
}

extern "C" void __stdcall CommandUserNoParam4(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x44));
        return;
    }
    ReportScriptError_V(g_command_user_no_param4_name, unit);
}

extern "C" void __stdcall CommandUserNoParam5(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x45));
        return;
    }
    ReportScriptError_V(g_command_user_no_param5_name, unit);
}

extern "C" void __stdcall CommandUserNoParam6(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x46));
        return;
    }
    ReportScriptError_V(g_command_user_no_param6_name, unit);
}

extern "C" void __stdcall CommandUserNoParam7(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x47));
        return;
    }
    ReportScriptError_V(g_command_user_no_param7_name, unit);
}

extern "C" void __stdcall CommandUserNoParam8(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(0x48));
        return;
    }
    ReportScriptError_V(g_command_user_no_param8_name, unit);
}

extern "C" void __stdcall CommandUserNoParam9(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_USER_NO_PARAM_9));
        return;
    }
    ReportScriptError_V(g_command_user_no_param9_name, unit);
}

extern "C" void __stdcall CommandUserObject0(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_USER_OBJECT_0);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(g_command_user_object0_name, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUserObject1(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x55);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(g_command_user_object1_name, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUserObject2(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x56);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(g_command_user_object2_name, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUserObject3(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x57);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(g_command_user_object3_name, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUserObject4(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x58);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(g_command_user_object4_name, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUserObject5(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x59);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(g_command_user_object5_name, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUserObject6(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x5a);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(g_command_user_object6_name, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUserObject7(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x5b);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(g_command_user_object7_name, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUserObject8(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(0x5c);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(g_command_user_object8_name, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandUserObject9(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_USER_OBJECT_9);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(g_command_user_object9_name, unit, SHOWN_ADDRESS(target));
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
    ReportScriptError_III(g_command_user_point0_name, unit, x, y, z);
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
    ReportScriptError_III(g_command_user_point1_name, unit, x, y, z);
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
    ReportScriptError_III(g_command_user_point2_name, unit, x, y, z);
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
    ReportScriptError_III(g_command_user_point3_name, unit, x, y, z);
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
    ReportScriptError_III(g_command_user_point4_name, unit, x, y, z);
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
    ReportScriptError_III(g_command_user_point5_name, unit, x, y, z);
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
    ReportScriptError_III(g_command_user_point6_name, unit, x, y, z);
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
    ReportScriptError_III(g_command_user_point7_name, unit, x, y, z);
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
    ReportScriptError_III(g_command_user_point8_name, unit, x, y, z);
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
    ReportScriptError_III(g_command_user_point9_name, unit, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_line0_name, unit, a, b, c, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_line1_name, unit, a, b, c, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_line2_name, unit, a, b, c, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_line3_name, unit, a, b, c, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_line4_name, unit, a, b, c, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_line5_name, unit, a, b, c, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_line6_name, unit, a, b, c, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_line7_name, unit, a, b, c, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_line8_name, unit, a, b, c, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_line9_name, unit, a, b, c, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_double_line0_name, unit, a, b, c, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_double_line1_name, unit, a, b, c, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_double_line2_name, unit, a, b, c, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_double_line3_name, unit, a, b, c, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_double_line4_name, unit, a, b, c, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_double_line5_name, unit, a, b, c, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_double_line6_name, unit, a, b, c, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_double_line7_name, unit, a, b, c, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_double_line8_name, unit, a, b, c, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_double_line9_name, unit, a, b, c, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_area0_name, unit, a, b, c, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_area1_name, unit, a, b, c, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_area2_name, unit, a, b, c, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_area3_name, unit, a, b, c, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_area4_name, unit, a, b, c, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_area5_name, unit, a, b, c, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_area6_name, unit, a, b, c, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_area7_name, unit, a, b, c, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_area8_name, unit, a, b, c, x, y, z);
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
    ReportScriptError_IIIIII(g_command_user_area9_name, unit, a, b, c, x, y, z);
}

// Lost Souls' own: a game recorded into a unit's commands, the transporters', the
// buildings' that make weather and more. Their names, the reports':
extern "C" const char g_begin_record_name[];  // BeginRecord
extern "C" const char g_end_record_name[];  // EndRecord
extern "C" const char g_begin_quick_record_name[];  // BeginQuickRecord
extern "C" const char g_end_quick_record_name[];  // EndQuickRecord
extern "C" const char g_repeat_record_execution_name[];  // RepeatRecordExecution
extern "C" const char g_execute_record_name[];  // ExecuteRecord
extern "C" const char g_command_transporter_get_unit_name[];  // CommandTransporterGetUnit
extern "C" const char g_command_transporter_put_unit_name[];  // CommandTransporterPutUnit
extern "C" const char g_command_transporter_put_unit_to_point_name[];  // CommandTransporterPutUnitToPoint
extern "C" const char g_command_transporter_drop_unit_name[];  // CommandTransporterDropUnit
extern "C" const char g_command_transporter_drop_unit_to_point_name[];  // CommandTransporterDropUnitToPoint
extern "C" const char g_command_transporter_set_auto_get_unit_name[];  // CommandTransporterSetAutoGetUnit
extern "C" const char g_command_transporter_set_auto_put_unit_name[];  // CommandTransporterSetAutoPutUnit
extern "C" const char g_building_turn_on_off_name[];  // BuildingTurnOnOff
extern "C" const char g_building_super_attack_name[];  // BuildingSuperAttack
extern "C" const char g_building_autodestruction_name[];  // BuildingAutodestruction
extern "C" const char g_sold_building_name[];  // SoldBuilding
extern "C" const char g_building_create_rain_name[];  // BuildingCreateRain
extern "C" const char g_building_create_snow_name[];  // BuildingCreateSnow
extern "C" const char g_building_create_rain_storm_name[];  // BuildingCreateRainStorm
extern "C" const char g_building_create_meteor_rain_name[];  // BuildingCreateMeteorRain
extern "C" const char g_building_create_wind_name[];  // BuildingCreateWind
extern "C" const char g_building_remove_cloud_name[];  // BuildingRemoveCloud

extern "C" void __stdcall BeginRecord(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_BEGIN_RECORD));
        return;
    }
    ReportScriptError_V(g_begin_record_name, unit);
}

extern "C" void __stdcall EndRecord(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_END_RECORD));
        return;
    }
    ReportScriptError_V(g_end_record_name, unit);
}

extern "C" void __stdcall BeginQuickRecord(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_BEGIN_QUICK_RECORD));
        return;
    }
    ReportScriptError_V(g_begin_quick_record_name, unit);
}

extern "C" void __stdcall EndQuickRecord(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_END_QUICK_RECORD));
        return;
    }
    ReportScriptError_V(g_end_quick_record_name, unit);
}

extern "C" void __stdcall RepeatRecordExecution(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_REPEAT_RECORD_EXECUTION));
        return;
    }
    ReportScriptError_V(g_repeat_record_execution_name, unit);
}

extern "C" void __stdcall ExecuteRecord(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_EXECUTE_RECORD));
        return;
    }
    ReportScriptError_V(g_execute_record_name, unit);
}

extern "C" void __stdcall CommandTransporterGetUnit(CountedObject *unit, CountedObject *target)
{
    if (unit && is_unit(unit)) {
        UnitCommand *command = make_command(COMMAND_TRANSPORTER_GET_UNIT);
        hold(command->target_object, target);
        give(unit, command);
        return;
    }
    ReportScriptError_X(g_command_transporter_get_unit_name, unit, SHOWN_ADDRESS(target));
}

extern "C" void __stdcall CommandTransporterPutUnit(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_TRANSPORTER_PUT_UNIT));
        return;
    }
    ReportScriptError_V(g_command_transporter_put_unit_name, unit);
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
    ReportScriptError_III(g_command_transporter_put_unit_to_point_name, unit, x, y, z);
}

extern "C" void __stdcall CommandTransporterDropUnit(CountedObject *unit)
{
    if (unit && is_unit(unit)) {
        give(unit, make_command(COMMAND_TRANSPORTER_DROP_UNIT));
        return;
    }
    ReportScriptError_V(g_command_transporter_drop_unit_name, unit);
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
    ReportScriptError_III(g_command_transporter_drop_unit_to_point_name, unit, x, y, z);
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
    ReportScriptError_III(g_command_transporter_set_auto_get_unit_name, unit, x, y, z);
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
    ReportScriptError_III(g_command_transporter_set_auto_put_unit_name, unit, x, y, z);
}

extern "C" void __stdcall BuildingTurnOnOff(CountedObject *building, int on)
{
    if (building && is_unit(building)) {
        UnitCommand *command = make_command(COMMAND_BUILDING_TURN_ON_OFF);
        command->parameters[0] = (BYTE)on;
        give_point(building, command);
        return;
    }
    ReportScriptError_I(g_building_turn_on_off_name, building, on);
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
    ReportScriptError_III(g_building_super_attack_name, building, x, y, z);
}

extern "C" void __stdcall BuildingAutodestruction(CountedObject *building)
{
    if (building && is_unit(building)) {
        give(building, make_command(COMMAND_BUILDING_AUTODESTRUCTION));
        return;
    }
    ReportScriptError_V(g_building_autodestruction_name, building);
}

extern "C" void __stdcall SoldBuilding(CountedObject *building)
{
    if (building && is_unit(building)) {
        give(building, make_command(COMMAND_SELL_BUILDING));
        return;
    }
    ReportScriptError_V(g_sold_building_name, building);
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
    ReportScriptError_III(g_building_create_rain_name, building, x, y, z);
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
    ReportScriptError_III(g_building_create_snow_name, building, x, y, z);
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
    ReportScriptError_III(g_building_create_rain_storm_name, building, x, y, z);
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
    ReportScriptError_III(g_building_create_meteor_rain_name, building, x, y, z);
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
    ReportScriptError_III(g_building_create_wind_name, building, x, y, z);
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
    ReportScriptError_III(g_building_remove_cloud_name, building, x, y, z);
}
