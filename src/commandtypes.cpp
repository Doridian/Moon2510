// The types of the commands (CommandType, src/command.h): what the game knows
// of each, put in their sorted array as it starts. src/command.cpp has the
// array and what reads it.
#include <windows.h>
#include "command.h"
#include "commandnumbers.h"

extern "C" UnitCommandArray g_command_types;
extern "C" void __stdcall add_command_type(UnitCommandArray *array, const CommandType *element);
extern "C" void fill_characters_by_key();  // the keys' codes by character
extern "C" void fill_command_places();  // the places in the table of names by command

// One, by its fields; TYPE_8 and the one after it with one or two more
#define TYPE(type_, a, b, c)                                                                      \
    made.clear();                                                                                 \
    made.type = type_;                                                                            \
    made.click_kind = a;                                                                          \
    made.target_kind = b;                                                                         \
    made.layers = c;                                                                              \
    add_command_type(&g_command_types, &made);
#define TYPE_8(type_, a, b, c, d)                                                                 \
    made.clear();                                                                                 \
    made.type = type_;                                                                            \
    made.click_kind = a;                                                                          \
    made.target_kind = b;                                                                         \
    made.layers = c;                                                                              \
    made.cursor = d;                                                                              \
    add_command_type(&g_command_types, &made);
#define TYPE_C(type_, a, b, c, d, e)                                                              \
    made.clear();                                                                                 \
    made.type = type_;                                                                            \
    made.click_kind = a;                                                                          \
    made.target_kind = b;                                                                         \
    made.layers = c;                                                                              \
    made.mark = e;                                                                                \
    made.cursor = d;                                                                              \
    add_command_type(&g_command_types, &made);

extern "C" void fill_command_types()
{
    CommandType made;
    made.construct();
    fill_characters_by_key();
    fill_command_places();
    g_command_types.remove_all();
    TYPE(COMMAND_STOP, 0, 0, 3) TYPE(COMMAND_LAND, 0, 0, 3) TYPE_8(COMMAND_MOVE, 2, 4, 3, 0x8)
    TYPE_8(COMMAND_ATTACK, 2, 3, 3, 0x10) TYPE_8(COMMAND_ATTACK_ON_POINT, 2, 4, 3, 0x10)
    TYPE_8(COMMAND_ESCORT, 1, 3, 3, 0x3) TYPE(COMMAND_HOLD_POSITION, 0, 0, 3)
    TYPE_8(COMMAND_PATROL, 2, 4, 3, 0xf) TYPE_8(COMMAND_SET_HARVEST_POINT, 1, 4, 1, 0x4)
    TYPE_8(COMMAND_REPAIR, 1, 3, 3, 0xb) TYPE_8(COMMAND_CONVERT, 1, 3, 3, 0xc)
    TYPE_8(COMMAND_REPAINT, 2, 3, 3, 0xd) TYPE_8(COMMAND_UPGRADE, 2, 3, 3, 0xe) TYPE(0x12, 0, 1, 3)
    TYPE(0x13, 0, 1, 3) TYPE(0x14, 0, 1, 3) TYPE(0x15, 0, 1, 3) TYPE(0x16, 0, 1, 3)
    TYPE(0x17, 0, 1, 3) TYPE(0x18, 0, 1, 3) TYPE(0x19, 0, 2, 3)
    TYPE_8(COMMAND_SET_CONTAINER_SOURCE, 1, 3, 3, 0x5)
    TYPE_8(COMMAND_GET_SINGLE_CONTAINER, 1, 3, 3, 0x6)
    TYPE_8(COMMAND_SET_CONTAINER_DESTINATION, 1, 3, 3, 0x7) TYPE_8(COMMAND_ENTER, 1, 3, 3, 0x8)
    TYPE(COMMAND_SEND_SUPPLY_REQUEST, 0, 0, 3) TYPE(COMMAND_FLY_FOR_SUPPLY, 0, 0, 3)
    TYPE(COMMAND_BUILD, 0, 5, 3) TYPE_8(COMMAND_DITCH, 4, 6, 1, 0x16)
    TYPE_8(COMMAND_FLATTEN, 4, 6, 1, 0x17) TYPE_8(COMMAND_WALL, 4, 6, 1, 0x18)
    TYPE_8(0x24, 5, 6, 1, 0x19) TYPE_8(COMMAND_WIDE_BRIDGE, 8, 6, 1, 0x1a)
    TYPE_8(COMMAND_NARROW_BRIDGE, 9, 6, 1, 0x1a) TYPE_8(COMMAND_WIDE_TUNNEL, 10, 6, 2, 0x1b)
    TYPE_8(COMMAND_NARROW_TUNNEL, 11, 6, 2, 0x1b) TYPE_8(COMMAND_MINE, 7, 6, 3, 0x1c)
    TYPE_8(0x2a, 7, 6, 3, 0x1c) TYPE_8(0x2b, 7, 6, 3, 0x1c) TYPE_8(0x2c, 4, 6, 3, 0x1c)
    TYPE_8(COMMAND_SET_TRANSPORTER_SUPPLY_CENTER, 1, 3, 3, 0x2a)
    TYPE(COMMAND_MOVE_TO_SUPPLY_CENTER_FOR_LOADING, 0, 0, 3)
    TYPE_8(COMMAND_TRANSPORTER_GET_UNIT, 1, 3, 3, 0x12) TYPE(COMMAND_TRANSPORTER_PUT_UNIT, 0, 0, 3)
    TYPE_8(COMMAND_TRANSPORTER_PUT_UNIT_TO_POINT, 1, 4, 3, 0x13)
    TYPE(COMMAND_TRANSPORTER_DROP_UNIT, 0, 0, 3)
    TYPE_8(COMMAND_TRANSPORTER_DROP_UNIT_TO_POINT, 1, 4, 3, 0x14) TYPE(0x34, 0, 1, 3)
    TYPE_C(COMMAND_TRANSPORTER_SET_AUTO_GET_UNIT, 3, 4, 3, 0x21, 31)
    TYPE_C(COMMAND_TRANSPORTER_SET_AUTO_PUT_UNIT, 3, 4, 3, 0x22, 10)
    TYPE_8(COMMAND_BUILDING_ADD_PART, 6, 4, 1, 0x15)
    TYPE_8(COMMAND_SET_TELEPORT_DESTINATION, 1, 3, 1, 0x1f)
    TYPE_C(COMMAND_SET_ASSEMBLY_POINT, 3, 4, 3, 0x20, 15)
    TYPE(COMMAND_SET_SUPPLIERS_RESPONSE, 0, 1, 3) TYPE(COMMAND_TRANSPORT_CENTER_ACTIVE, 0, 1, 3)
    TYPE(COMMAND_GET_MONEY_TO_TRANSPORT_BASE, 0, 1, 3)
    TYPE(COMMAND_GET_MONEY_TO_SPACE_STATION, 0, 1, 3)
    TYPE(COMMAND_PUT_MONEY_FROM_SPACE_STATION, 0, 1, 3) TYPE(COMMAND_UPGRADE_ALL_WEAPONS, 0, 0, 3)
    TYPE_8(COMMAND_CREATE_RAIN, 1, 4, 1, 0x23) TYPE_8(COMMAND_CREATE_SNOW, 1, 4, 1, 0x24)
    TYPE_8(COMMAND_CREATE_RAIN_STORM, 1, 4, 1, 0x25)
    TYPE_8(COMMAND_CREATE_METEOR_RAIN, 1, 4, 1, 0x26) TYPE_8(COMMAND_CREATE_WIND, 1, 4, 1, 0x27)
    TYPE_8(COMMAND_REMOVE_CLOUD, 1, 4, 1, 0x28) TYPE_8(0x135, 1, 3, 1, 0x29)
    TYPE(COMMAND_CALL_TRANSPORTER, 0, 0, 3) TYPE(COMMAND_CALL_RESOURCE_TRANSPORTER, 0, 0, 3)
    TYPE(COMMAND_HEADQUARTERS_AI, 0, 2, 3) TYPE(COMMAND_HEADQUARTERS_AI_STOP, 0, 0, 3)
    TYPE(COMMAND_SPY_PLAYER_0, 0, 0, 3) TYPE(0x13b, 0, 0, 3) TYPE(0x13c, 0, 0, 3)
    TYPE(0x13d, 0, 0, 3) TYPE(0x13e, 0, 0, 3) TYPE(0x13f, 0, 0, 3) TYPE(0x140, 0, 0, 3)
    TYPE(0x141, 0, 0, 3) TYPE(0x142, 0, 0, 3) TYPE(0x143, 0, 0, 3) TYPE(0x144, 0, 0, 3)
    TYPE(0x145, 0, 0, 3) TYPE(0x146, 0, 0, 3) TYPE(0x147, 0, 0, 3) TYPE(0x148, 0, 0, 3)
    TYPE(0x149, 0, 0, 3) TYPE(COMMAND_KEEP_FORMATION, 0, 0, 3) TYPE(COMMAND_SET_LIGHTS, 0, 1, 3)
    TYPE(0x39, 0, 1, 3) TYPE(0x3a, 0, 1, 3) TYPE(COMMAND_PLATOON_DISPOSE, 0, 0, 3)
    TYPE_8(COMMAND_PLATOON_ADD_UNIT, 2, 3, 3, 0x1d)
    TYPE_8(COMMAND_PLATOON_REMOVE_UNIT, 2, 3, 3, 0x1e) TYPE(COMMAND_PLATOON_ROTATE_LEFT, 0, 0, 3)
    TYPE(COMMAND_PLATOON_ROTATE_RIGHT, 0, 0, 3) TYPE(COMMAND_BUILDING_TURN_ON_OFF, 0, 1, 3)
    TYPE_8(COMMAND_BUILDING_SUPER_ATTACK, 1, 4, 1, 0x11)
    TYPE(COMMAND_BUILDING_AUTODESTRUCTION, 0, 0, 3) TYPE(COMMAND_SELL_BUILDING, 0, 0, 3)
    TYPE(COMMAND_SET_REPEAT_PRODUCTION_MODE, 0, 1, 3) TYPE(COMMAND_TRANSPORTER_UNLOAD, 0, 0, 3)
    TYPE(COMMAND_TRANSPORTER_MOVE_TO_MISSION, 0, 2, 3)
    TYPE(COMMAND_TRANSPORTER_MOVE_TO_MAIN_BASE, 0, 2, 3)
    TYPE(COMMAND_TRANSPORTER_MOVE_TO_BASE_1, 0, 2, 3)
    TYPE(COMMAND_TRANSPORTER_MOVE_TO_BASE_2, 0, 2, 3) TYPE(0x14f, 0, 0, 3) TYPE(0x150, 0, 0, 3)
    TYPE(COMMAND_USER_NO_PARAM_0, 0, 0, 3) TYPE(0x41, 0, 0, 3) TYPE(0x42, 0, 0, 3)
    TYPE(0x43, 0, 0, 3) TYPE(0x44, 0, 0, 3) TYPE(0x45, 0, 0, 3) TYPE(0x46, 0, 0, 3)
    TYPE(0x47, 0, 0, 3) TYPE(0x48, 0, 0, 3) TYPE(COMMAND_USER_NO_PARAM_9, 0, 0, 3)
    TYPE(0x4a, 0, 1, 3) TYPE(0x4b, 0, 1, 3) TYPE(0x4c, 0, 1, 3) TYPE(0x4d, 0, 1, 3)
    TYPE(0x4e, 0, 1, 3) TYPE(0x4f, 0, 1, 3) TYPE(0x50, 0, 1, 3) TYPE(0x51, 0, 1, 3)
    TYPE(0x52, 0, 1, 3) TYPE(0x53, 0, 1, 3) TYPE_8(COMMAND_USER_OBJECT_0, 1, 3, 3, 0x2b)
    TYPE_8(0x55, 1, 3, 3, 0x2b) TYPE_8(0x56, 1, 3, 3, 0x2b) TYPE_8(0x57, 1, 3, 3, 0x2b)
    TYPE_8(0x58, 1, 3, 3, 0x2b) TYPE_8(0x59, 1, 3, 3, 0x2b) TYPE_8(0x5a, 1, 3, 3, 0x2b)
    TYPE_8(0x5b, 1, 3, 3, 0x2b) TYPE_8(0x5c, 1, 3, 3, 0x2b)
    TYPE_8(COMMAND_USER_OBJECT_9, 1, 3, 3, 0x2b) TYPE_8(COMMAND_USER_POINT_0, 2, 4, 3, 0x2c)
    TYPE_8(0x5f, 2, 4, 3, 0x2c) TYPE_8(0x60, 2, 4, 3, 0x2c) TYPE_8(0x61, 2, 4, 3, 0x2c)
    TYPE_8(0x62, 2, 4, 3, 0x2c) TYPE_8(0x63, 2, 4, 3, 0x2c) TYPE_8(0x64, 2, 4, 3, 0x2c)
    TYPE_8(0x65, 2, 4, 3, 0x2c) TYPE_8(0x66, 2, 4, 3, 0x2c)
    TYPE_8(COMMAND_USER_POINT_9, 2, 4, 3, 0x2c) TYPE_8(COMMAND_USER_LINE_0, 4, 6, 3, 0x2d)
    TYPE_8(0x69, 4, 6, 3, 0x2d) TYPE_8(0x6a, 4, 6, 3, 0x2d) TYPE_8(0x6b, 4, 6, 3, 0x2d)
    TYPE_8(0x6c, 4, 6, 3, 0x2d) TYPE_8(0x6d, 4, 6, 3, 0x2d) TYPE_8(0x6e, 4, 6, 3, 0x2d)
    TYPE_8(0x6f, 4, 6, 3, 0x2d) TYPE_8(0x70, 4, 6, 3, 0x2d)
    TYPE_8(COMMAND_USER_LINE_9, 4, 6, 3, 0x2d) TYPE_8(COMMAND_USER_DOUBLE_LINE_0, 5, 6, 3, 0x2e)
    TYPE_8(0x73, 5, 6, 3, 0x2e) TYPE_8(0x74, 5, 6, 3, 0x2e) TYPE_8(0x75, 5, 6, 3, 0x2e)
    TYPE_8(0x76, 5, 6, 3, 0x2e) TYPE_8(0x77, 5, 6, 3, 0x2e) TYPE_8(0x78, 5, 6, 3, 0x2e)
    TYPE_8(0x79, 5, 6, 3, 0x2e) TYPE_8(0x7a, 5, 6, 3, 0x2e)
    TYPE_8(COMMAND_USER_DOUBLE_LINE_9, 5, 6, 3, 0x2e) TYPE_8(COMMAND_USER_AREA_0, 7, 6, 3, 0x2f)
    TYPE_8(0x7d, 7, 6, 3, 0x2f) TYPE_8(0x7e, 7, 6, 3, 0x2f) TYPE_8(0x7f, 7, 6, 3, 0x2f)
    TYPE_8(0x80, 7, 6, 3, 0x2f) TYPE_8(0x81, 7, 6, 3, 0x2f) TYPE_8(0x82, 7, 6, 3, 0x2f)
    TYPE_8(0x83, 7, 6, 3, 0x2f) TYPE_8(0x84, 7, 6, 3, 0x2f)
    TYPE_8(COMMAND_USER_AREA_9, 7, 6, 3, 0x2f) TYPE(COMMAND_CREATE_PLATOON, 0, 0, 3)
    TYPE(COMMAND_BUILD_FROM_ORBIT, 0, 5, 1) TYPE(0x161, 0, 6, 1) TYPE(0x162, 0, 5, 1)
    TYPE(COMMAND_ADD_UNIT_TO_SPECIAL_TAB, 0, 0, 3)
    TYPE(COMMAND_REMOVE_UNIT_FROM_SPECIAL_TAB, 0, 0, 3) TYPE(COMMAND_ROTATE_BUILDING, 0, 0, 3)
    TYPE(0x87, 0, 0, 3) TYPE(COMMAND_CHANGE_UNITS_SCRIPT, 0, 0, 3)
    TYPE(COMMAND_TRANSPORTER_SHOW_GET_POINT, 0, 0, 3)
    TYPE(COMMAND_TRANSPORTER_SHOW_PUT_POINT, 0, 0, 3) TYPE(COMMAND_SAVE, 0, 0, 3)
    TYPE(COMMAND_LOAD, 0, 0, 3) TYPE(COMMAND_QUICK_SAVE, 0, 0, 3)
    TYPE(COMMAND_CONSTRUCTION, 0, 0, 3) TYPE(COMMAND_RESEARCH, 0, 0, 3)
    TYPE(COMMAND_CHANGE_WEAPON, 0, 0, 3) TYPE(COMMAND_ALLIANCES, 0, 0, 3) TYPE(0x9c, 0, 0, 3)
    TYPE(COMMAND_GIVE_MONEY, 0, 0, 3) TYPE(COMMAND_SHOW_ASSEMBLY_POINT, 0, 0, 3)
    TYPE(COMMAND_SHOW_TELEPORT_DESTINATION, 0, 0, 3) TYPE(COMMAND_POWER_NETWORK, 0, 0, 3)
    TYPE(COMMAND_COMMAND_SELECTION, 0, 0, 3) TYPE(COMMAND_EXTENDED_COMMAND_SELECTION, 0, 0, 3)
    TYPE(COMMAND_TUNNEL_SELECTION, 0, 0, 3) TYPE(COMMAND_SHOW_LAST_TALK_EVENT, 0, 0, 3)
    TYPE(COMMAND_FOLLOW, 0, 0, 3) TYPE(COMMAND_SHOW_SELECTED_UNIT, 0, 0, 3)
    TYPE(COMMAND_SHOW_NORTH, 0, 0, 3) TYPE(COMMAND_PAUSE, 0, 0, 3) TYPE(COMMAND_RECORD, 0, 0, 3)
    TYPE(COMMAND_QUICK_RECORD, 0, 0, 3) TYPE(COMMAND_REPEAT, 0, 0, 3) TYPE(COMMAND_EXECUTE, 0, 0, 3)
    TYPE(COMMAND_CREATE_GROUP_1, 0, 0, 3) TYPE(0xb4, 0, 0, 3) TYPE(0xb5, 0, 0, 3)
    TYPE(0xb6, 0, 0, 3) TYPE(0xb7, 0, 0, 3) TYPE(0xb8, 0, 0, 3) TYPE(0xb9, 0, 0, 3)
    TYPE(0xba, 0, 0, 3) TYPE(0xbb, 0, 0, 3) TYPE(COMMAND_CREATE_GROUP_10, 0, 0, 3)
    TYPE(COMMAND_SELECT_GROUP_1, 0, 0, 3) TYPE(0xbe, 0, 0, 3) TYPE(0xbf, 0, 0, 3)
    TYPE(0xc0, 0, 0, 3) TYPE(0xc1, 0, 0, 3) TYPE(0xc2, 0, 0, 3) TYPE(0xc3, 0, 0, 3)
    TYPE(0xc4, 0, 0, 3) TYPE(0xc5, 0, 0, 3) TYPE(COMMAND_SELECT_GROUP_10, 0, 0, 3)
    TYPE(COMMAND_SELECT_PLATOON_1, 0, 0, 3) TYPE(0xc8, 0, 0, 3) TYPE(0xc9, 0, 0, 3)
    TYPE(0xca, 0, 0, 3) TYPE(0xcb, 0, 0, 3) TYPE(0xcc, 0, 0, 3) TYPE(0xcd, 0, 0, 3)
    TYPE(0xce, 0, 0, 3) TYPE(0xcf, 0, 0, 3) TYPE(COMMAND_SELECT_PLATOON_10, 0, 0, 3)
    TYPE(COMMAND_SELECT_VISIBLE, 0, 0, 3) TYPE(COMMAND_SELECT_AIR_VISIBLE, 0, 0, 3)
    TYPE(COMMAND_SELECT_GROUND_VISIBLE, 0, 0, 3) TYPE(COMMAND_SELECT_MILITARY_VISIBLE, 0, 0, 3)
    TYPE(COMMAND_SELECT_CIVIL_VISIBLE, 0, 0, 3) TYPE(COMMAND_TOGGLE_MAP, 0, 0, 3)
    TYPE(COMMAND_TOGGLE_PANEL, 0, 0, 3) TYPE(COMMAND_TOGGLE_TUNNELS, 0, 0, 3)
    TYPE(COMMAND_NEXT_WORLD, 0, 0, 3) TYPE(COMMAND_GO_TO_MISSION, 0, 0, 3)
    TYPE(COMMAND_GO_TO_MAIN_BASE, 0, 0, 3) TYPE(COMMAND_GO_TO_BASE_1, 0, 0, 3)
    TYPE(COMMAND_GO_TO_BASE_2, 0, 0, 3) TYPE(COMMAND_VIEW_MODE, 0, 0, 3)
    TYPE(COMMAND_SELECT_SELECTED_TAB, 0, 0, 3) TYPE(COMMAND_SELECT_BUILD_TAB, 0, 0, 3)
    TYPE(COMMAND_SELECT_BUILDINGS_TAB, 0, 0, 3) TYPE(COMMAND_SELECT_PLATOONS_TAB, 0, 0, 3)
    TYPE(COMMAND_SELECT_UNITS_TAB, 0, 0, 3) TYPE(COMMAND_NEXT_PANEL_TAB, 0, 0, 3)
    TYPE(COMMAND_NEXT_BUILDER_TAB, 0, 0, 3) TYPE(COMMAND_SCROLL_HORZ_PREV, 0, 0, 3)
    TYPE(COMMAND_SCROLL_HORZ_NEXT, 0, 0, 3) TYPE(COMMAND_SCROLL_VERT_PREV, 0, 0, 3)
    TYPE(COMMAND_SCROLL_VERT_NEXT, 0, 0, 3) TYPE(COMMAND_GO_TO_NEXT_UNIT, 0, 0, 3)
    TYPE(COMMAND_CREATE_MARKER_1, 0, 0, 3) TYPE(0xed, 0, 0, 3) TYPE(0xee, 0, 0, 3)
    TYPE(0xef, 0, 0, 3) TYPE(0xf0, 0, 0, 3) TYPE(0xf1, 0, 0, 3) TYPE(0xf2, 0, 0, 3)
    TYPE(0xf3, 0, 0, 3) TYPE(0xf4, 0, 0, 3) TYPE(COMMAND_CREATE_MARKER_10, 0, 0, 3)
    TYPE(COMMAND_SELECT_MARKER_1, 0, 0, 3) TYPE(0xf7, 0, 0, 3) TYPE(0xf8, 0, 0, 3)
    TYPE(0xf9, 0, 0, 3) TYPE(0xfa, 0, 0, 3) TYPE(0xfb, 0, 0, 3) TYPE(0xfc, 0, 0, 3)
    TYPE(0xfd, 0, 0, 3) TYPE(0xfe, 0, 0, 3) TYPE(COMMAND_SELECT_MARKER_10, 0, 0, 3)
    TYPE(COMMAND_BUILD_POWER_PLANT, 0, 0, 3) TYPE(COMMAND_BUILD_ENERGY_TRANSMITTER, 0, 0, 3)
    TYPE(COMMAND_BUILD_ENERGY_BATTERY, 0, 0, 3) TYPE(COMMAND_BUILD_BASE, 0, 0, 3)
    TYPE(COMMAND_BUILD_FACTORY, 0, 0, 3) TYPE(COMMAND_BUILD_WATER_BASE, 0, 0, 3)
    TYPE(COMMAND_BUILD_SUPPLY_CENTER, 0, 0, 3) TYPE(COMMAND_BUILD_MINE, 0, 0, 3)
    TYPE(COMMAND_BUILD_REFINERY, 0, 0, 3) TYPE(COMMAND_BUILD_RESOURCE_TRANSPORT_BASE, 0, 0, 3)
    TYPE(COMMAND_BUILD_RESEARCH_CENTER, 0, 0, 3) TYPE(COMMAND_BUILD_HEADQUARTERS, 0, 0, 3)
    TYPE(COMMAND_BUILD_BALLISTIC_CONTROL, 0, 0, 3) TYPE(COMMAND_BUILD_PLASMA_CONTROL, 0, 0, 3)
    TYPE(COMMAND_BUILD_TELEPORT, 0, 0, 3) TYPE(COMMAND_BUILD_SDI_DEFENCE, 0, 0, 3)
    TYPE(COMMAND_BUILD_SHADOW_TOWER, 0, 0, 3) TYPE(COMMAND_BUILD_RADAR, 0, 0, 3)
    TYPE(COMMAND_BUILD_WEATHER_CONTROL, 0, 0, 3) TYPE(COMMAND_BUILD_TUNNEL_ENTRANCE, 0, 0, 3)
    TYPE(COMMAND_BUILD_TRANSPORT_CENTER, 0, 0, 3) TYPE(COMMAND_BUILD_RECYCLE_CENTER, 0, 0, 3)
    TYPE(COMMAND_BUILD_SMALL_TOWER, 0, 0, 3) TYPE(COMMAND_BUILD_MEDIUM_TOWER, 0, 0, 3)
    TYPE(COMMAND_BUILD_BIG_TOWER, 0, 0, 3) TYPE(COMMAND_BUILD_LASER_WALL, 0, 0, 3)
}
