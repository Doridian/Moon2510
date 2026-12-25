// The script natives for the mission (docs/HOOK.md, "The script natives"):
// what a level's script gets as its own object, Mission.
// The native SetTimer is the game's name; Windows' SetTimer, which this
// file doesn't call, is declared under another while windows.h is read
#define SetTimer Win32_SetTimer
#include <windows.h>
#undef SetTimer
#include "mission.h"
#include "game.h"
#include "levels.h"
#include "gamestart.h"
#include "counted.h"
#include "scripterror.h"
#include "looks.h"
#include "script.h"
#include "views.h"
#include "keys.h"
#include "missionflags.h"

// The natives' names, for their error reports
extern "C" const char g_get_world_num_name[];  // GetWorldNum
extern "C" const char g_set_timer_name[];  // SetTimer
extern "C" const char g_end_mission_name[];  // EndMission
extern "C" const char g_get_player_name[];  // GetPlayer
extern "C" const char g_enable_goal_name[];  // EnableGoal
extern "C" const char g_set_goal_state_name[];  // SetGoalState
extern "C" const char g_get_goal_state_name[];  // GetGoalState
extern "C" const char g_point_exist_name[];  // PointExist
extern "C" const char g_get_point_x_name[];  // GetPointX
extern "C" const char g_get_point_y_name[];  // GetPointY
extern "C" const char g_get_point_z_name[];  // GetPointZ
extern "C" const char g_enable_end_mission_button_name[];  // EnableEndMissionButton

extern "C" void FUN_005722f0();         // sets DAT_009d08dc and clears DAT_009d08d8
extern "C" void __stdcall FUN_005722c0(int first, int second);

// Its level's index; 0 with no level
extern "C" int __stdcall GetWorldNum(Mission *mission)
{
    if (mission) {
        if (mission->level)
            return level_index(mission->level);
    } else {
        ReportScriptError_V(g_get_world_num_name, 0);
    }
    return 0;
}

// Timer 0 to 7; 0 ticks turns it off
extern "C" void __stdcall SetTimer(Mission *mission, int timer, int ticks)
{
    if (mission && timer < 8 && ticks >= 0) {
        if (ticks == 0) {
            mission->timers[timer] = 0x7fffffff;
            return;
        }
        mission->timers[timer] = ticks;
        return;
    }
    ReportScriptError_II(g_set_timer_name, mission, timer, ticks);
}

extern "C" void __stdcall EndMission(Mission *mission, int value)
{
    if (mission) {
        mission->field_78 = value;
        FUN_005722f0();
        return;
    }
    ReportScriptError_I(g_end_mission_name, 0, value);
}

extern "C" PlayerPart *__stdcall GetPlayer(Mission *mission, int number)
{
    if (mission)
        return mission->parts_by_number[number];
    ReportScriptError_I(g_get_player_name, 0, number);
    return 0;
}

// An unnamed native: passes its two words on
extern "C" void __stdcall FUN_00590740(int first, int second)
{
    FUN_005722c0(first, second);
}

extern "C" void __stdcall EnableGoal(Mission *mission, int goal, int enabled)
{
    if (mission && goal >= 0) {
        grow_goals(mission, goal);
        mission->goals.elements[goal].is_enabled = enabled;
        return;
    }
    ReportScriptError_II(g_enable_goal_name, mission, goal, enabled);
}

// State 0 to 2
extern "C" void __stdcall SetGoalState(Mission *mission, int goal, int state)
{
    if (mission && goal >= 0 && state >= 0 && state <= 2) {
        grow_goals(mission, goal);
        mission->goals.elements[goal].state = state;
        return;
    }
    ReportScriptError_II(g_set_goal_state_name, mission, goal, state);
}

extern "C" int __stdcall GetGoalState(Mission *mission, int goal)
{
    if (mission && goal >= 0) {
        grow_goals(mission, goal);
        return mission->goals.elements[goal].state;
    }
    ReportScriptError_I(g_get_goal_state_name, mission, goal);
    return 0;
}

extern "C" int __stdcall PointExist(Mission *mission, unsigned point)
{
    if (mission) {
        int x, y;
        unsigned z;
        WORD w;
        return mission->level->numbered_point(point, &x, &y, &z, &w);
    }
    ReportScriptError_I(g_point_exist_name, 0, point);
    return 0;
}

// A point's x; the level's middle if there's no such point
extern "C" int __stdcall GetPointX(Mission *mission, unsigned point)
{
    if (mission) {
        int x, y;
        unsigned z;
        WORD w;
        if (mission->level->numbered_point(point, &x, &y, &z, &w))
            return x;
        ReportScriptError_I(g_get_point_x_name, mission, point);
        Level *level = mission->level;
        return (level->edges.right + level->edges.left) / 2;
    }
    ReportScriptError_I(g_get_point_x_name, 0, point);
    return 0;
}

extern "C" int __stdcall GetPointY(Mission *mission, unsigned point)
{
    if (mission) {
        int x, y;
        unsigned z;
        WORD w;
        if (mission->level->numbered_point(point, &x, &y, &z, &w))
            return y;
        ReportScriptError_I(g_get_point_y_name, mission, point);
        Level *level = mission->level;
        return (level->edges.bottom + level->edges.top) / 2;
    }
    ReportScriptError_I(g_get_point_y_name, 0, point);
    return 0;
}

// A point's bit 16
extern "C" unsigned __stdcall GetPointZ(Mission *mission, unsigned point)
{
    if (mission) {
        int x, y;
        unsigned z;
        WORD w;
        if (mission->level->numbered_point(point, &x, &y, &z, &w))
            return z;
        ReportScriptError_I(g_get_point_z_name, mission, point);
        return 0;
    }
    ReportScriptError_I(g_get_point_z_name, 0, point);
    return 0;
}

extern "C" void __stdcall EnableEndMissionButton_873(Mission *mission, int enable)
{
    if (mission) {
        if (enable) {
            mission->mission_flags |= MISSION_END_BUTTON;
            return;
        }
        mission->mission_flags &= ~MISSION_END_BUTTON;
        return;
    }
    ReportScriptError_I(g_enable_end_mission_button_name, 0, enable);
}

// The same, and EndMission's word
extern "C" void __stdcall EnableEndMissionButton_872(Mission *mission, int enable, int value)
{
    if (mission) {
        mission->field_78 = value;
        if (enable) {
            mission->mission_flags |= MISSION_END_BUTTON;
            return;
        }
        mission->mission_flags &= ~MISSION_END_BUTTON;
        return;
    }
    ReportScriptError_I(g_enable_end_mission_button_name, 0, enable);
}

// The methods behind them

PlayerPart *Player::part_in(int level)
{
    return parts[level];
}

extern "C" const char g_get_mission_time_name[];  // GetMissionTime
extern "C" const char g_resources_left_in_money_name[];  // ResourcesLeftInMoney
extern "C" int g_resource_load;         // ResourcesLeftInMoney divides by it; FUN_005912e0 sets it
extern "C" int g_money_per_load;        // ResourcesLeftInMoney multiplies by it
extern "C" int g_computer_level;        // FUN_00572a00 returns it
extern "C" int g_campaign_mesh_index;   // FUN_00572a30 sets it, 0 to 255

extern "C" int __stdcall GetMissionTime(Mission *mission)
{
    if (mission)
        return mission->level->mission_ticks;
    ReportScriptError_V(g_get_mission_time_name, 0);
    return 0;
}

extern "C" int __stdcall ResourcesLeftInMoney(Mission *mission)
{
    if (mission)
        return mission->level->header.resources_left * g_money_per_load / g_resource_load;
    ReportScriptError_V(g_resources_left_in_money_name, 0);
    return 0;
}

// These three are registered without the script's object (flag 1)

extern "C" int __stdcall FUN_00572a00()
{
    return g_computer_level;
}

extern "C" void __stdcall FUN_00572a30(int index)
{
    if (index >= 0 && index < 256)
        g_campaign_mesh_index = index;
}

extern "C" void __stdcall FUN_005912e0(int load)
{
    g_resource_load = load;
}

extern "C" const char g_snow_name[];    // Snow

extern "C" void __stdcall Snow(Mission *mission, int x, int y, int radius, int grow, int stay,
                               int fade, int strength)
{
    if (mission) {
        mission->level->FUN_00567f10(x, y, radius, grow, stay, fade, strength);
        return;
    }
    ReportScriptError_IIIIIII(g_snow_name, 0, x, y, radius, grow, stay, fade, strength);
}

extern "C" const char g_create_artefact_name[];  // CreateArtefact
extern "C" void __stdcall FUN_004165d0(const char *name, int a, int b, int layer, int c, int d, int e);

// Its arguments, and -1, to FUN_004165d0; the layer is 0 or 1
extern "C" void __stdcall CreateArtefact(Mission *mission, const char *name, int x, int y,
                                         int layer, int script_number, int message_kind)
{
    if (mission && (layer == 0 || layer == 1)) {
        FUN_004165d0(name, x, y, layer, script_number, message_kind, -1);
        return;
    }
    ReportScriptError_SIIIII(g_create_artefact_name, mission, name, x, y, layer, script_number,
                             message_kind);
}

// Registered without the script's object (flag 1): native_assign and FUN_00469510
// with some of their arguments fixed

extern "C" void __stdcall native_assign(int index, const char *mission_name,
                                        const char *script_name, const char *text_key, int groups,
                                        int longitude, int latitude, int time_1, int time_2,
                                        int time_3, int next_1, int next_2, int next_3, int next_4);

extern "C" void __stdcall FUN_00571b20(int index, const char *mission_name, const char *script_name,
                                       const char *text_key, int groups, int longitude,
                                       int latitude, int time_1, int time_2, int time_3)
{
    native_assign(index, mission_name, script_name, text_key, groups, longitude, latitude, time_1,
                  time_2, time_3, -1, -1, -1, -1);
}

extern "C" void __stdcall FUN_00571ae0(int index, const char *mission_name, const char *script_name,
                                       const char *text_key, int groups, int longitude,
                                       int latitude, int time_1, int time_2, int time_3, int next_1)
{
    native_assign(index, mission_name, script_name, text_key, groups, longitude, latitude, time_1,
                  time_2, time_3, next_1, -1, -1, -1);
}

// a 0 to 14, b 1 to 3; the string isn't used
extern "C" void __stdcall FUN_005723a0(int number, int race, int by_computer, const char *)
{
    if ((race == 1 || race == 2 || race == 3) && number >= 0 && number < 15)
        FUN_00469510(number, number, race, by_computer ? PLACE_COMPUTER : 0, by_computer == 0, 1,
                     0);
}

extern "C" void __stdcall FUN_00571f70(int a, int b, int c);

extern "C" void __stdcall FUN_00572280(int index, int mission, int player)
{
    if (index >= 0 && index < 4) {
        if (index == 0)
            DAT_009d0900 = mission;
        if (mission < g_mission_count && mission >= 0)
            FUN_00571f70(index, mission, player);
    }
}

extern "C" const char g_register_goal_name[];  // RegisterGoal

extern "C" void __stdcall RegisterGoal_862(Mission *mission, int goal, const char *key)
{
    if (!mission || goal < 0) {
        ReportScriptError_IS(g_register_goal_name, mission, goal, key);
        return;
    }
    grow_goals(mission, goal);
    WideText &text = mission->goals.elements[goal].goal_text;
    text.assign(kept_text(key));
}

extern "C" const char g_get_unit_name[];  // GetUnit

// The object at the point, or 0. Its reference is given back before it's
// returned. There's no test of the mission.
extern "C" CountedObject *__stdcall GetUnit_878(Mission *mission, int x, int y, int layer)
{
    if (layer == 0 || layer == 1) {
        POINT pt = {x, y};
        Level *level = mission->level;
        if (PtInRect(&level->edges, pt)) {
            CountedObject *object = 0;
            find_object_at(x, y, layer, &object);
            CountedObject *found = object;
            if (object)
                object->give_up();
            return found;
        }
    }
    ReportScriptError_III(g_get_unit_name, mission, x, y, layer);
    return 0;
}


// The object at a point of the level, in layer 0, or 0: as GetUnit_878
extern "C" CountedObject *__stdcall GetUnit_879(Mission *mission, int x, int y)
{
    if (mission) {
        POINT pt = {x, y};
        Level *level = mission->level;
        if (PtInRect(&level->edges, pt)) {
            CountedObject *object = 0;
            find_object_at(x, y, 0, &object);
            CountedObject *found = object;
            if (object)
                object->give_up();
            return found;
        }
    }
    ReportScriptError_II(g_get_unit_name, mission, x, y);
    return 0;
}

extern "C" const char g_show_area_name[];  // ShowArea
extern "C" const char g_kill_area_name[];  // KillArea
extern "C" void __stdcall show_area(Level *level, WORD a, int x, int y, int layer, int b,
                                      int c);
extern "C" void __stdcall kill_area(Level *level, int a, int x, int y, int layer, int b);

// a below 0x10000; the point (in tiles) in the level, in layer 0 or 1
#define AREA_NATIVE(name, report, function)                                 \
    extern "C" void __stdcall name(Mission *mission, unsigned a, int x, int y,          \
                                   int layer, int b)                         \
    {                                                                        \
        if (mission && !(a & 0xffff0000)) {                                  \
            POINT pt = {x, y};                                               \
            Level *level = mission->level;                                   \
            if (PtInRect(&level->edges, pt) && (layer == 0 || layer == 1)) {   \
                function(mission->level, a, x, y, layer, b);                 \
                return;                                                      \
            }                                                                \
        }                                                                    \
        ReportScriptError_IIIII(report, mission, a, x, y, layer, b);         \
    }

#define SHOW_AREA(level, a, x, y, layer, b) show_area(level, a, x, y, layer, b, 0)
AREA_NATIVE(ShowArea, g_show_area_name, SHOW_AREA)
AREA_NATIVE(KillArea, g_kill_area_name, kill_area)

extern "C" const char g_hide_area_name[];  // HideArea
extern "C" void __stdcall hide_area(Level *level, int a, int x, int y, int layer, int b);

AREA_NATIVE(HideArea, g_hide_area_name, hide_area)

extern "C" const char g_damage_area_name[];  // DamageArea
extern "C" void __stdcall damage_area(Level *level, int a, int x, int y, int layer,
                                      int b, int c);

// As the area natives, with an amount from 0 to 100
extern "C" void __stdcall DamageArea(Mission *mission, unsigned players, int x, int y,
                                     int layer, int radius, int amount)
{
    if (mission && !(players & 0xffff0000)) {
        POINT pt = {x, y};
        Level *level = mission->level;
        if (PtInRect(&level->edges, pt) && (layer == 0 || layer == 1)
            && amount >= 0 && amount <= 100) {
            damage_area(mission->level, players, x, y, layer, radius, amount);
            return;
        }
    }
    ReportScriptError_IIIIII(g_damage_area_name, mission, players, x, y, layer, radius, amount);
}

extern "C" int g_levels_taking_part;    // FUN_00572550 sets it

extern "C" void __stdcall FUN_00572550(int level_bits)
{
    g_levels_taking_part = level_bits;
}

extern "C" void __stdcall FUN_00571aa0(int index, const char *mission_name, const char *script_name,
                                       const char *text_key, int groups, int longitude,
                                       int latitude, int time_1, int time_2, int time_3, int next_1,
                                       int next_2)
{
    native_assign(index, mission_name, script_name, text_key, groups, longitude, latitude, time_1,
                  time_2, time_3, next_1, next_2, -1, -1);
}

// The text, as a string of the game's, to the game object (GameInterface::show_text)
extern "C" void __stdcall FUN_005723f0(const char *text)
{
    if (text && g_interface) {
        ByteText string;
        string.make(text);
        g_interface->show_text(string);
        string.release();
    }
}

extern "C" int g_can_choose_mission;    // FUN_00572540 sets it

extern "C" void __stdcall FUN_00572540(int can_choose)
{
    g_can_choose_mission = can_choose;
}

extern "C" const char g_is_goal_enabled_name[];  // IsGoalEnabled

extern "C" int __stdcall IsGoalEnabled(Mission *mission, int goal)
{
    if (!mission || goal < 0) {
        ReportScriptError_I(g_is_goal_enabled_name, mission, goal);
        return 0;
    }
    grow_goals(mission, goal);
    return mission->goals.elements[goal].is_enabled;
}

// The table at g_mission_table (src/mission.h): flag 1 natives

extern "C" void __stdcall FUN_005715d0(int index);  // the table grown to the index

extern "C" void __stdcall native_assign(int index, const char *mission_name,
                                        const char *script_name, const char *text_key, int groups,
                                        int longitude, int latitude, int time_1, int time_2,
                                        int time_3, int next_1, int next_2, int next_3, int next_4)
{
    FUN_005715d0(index);
    g_mission_entries[index].state_bits = 0;
    g_mission_entries[index].file_name.assign(script_name);
    g_mission_entries[index].field_4.assign(mission_name);
    look_up_text(&g_mission_entries[index].text, text_key);
    g_mission_entries[index].field_10 = groups;
    g_mission_entries[index].field_14 = longitude;
    g_mission_entries[index].field_18 = latitude;
    g_mission_entries[index].travel_times[0] = time_1;
    g_mission_entries[index].travel_times[1] = time_2;
    g_mission_entries[index].travel_times[2] = time_3;
    g_mission_entries[index].travel_times[3] = next_1;
    g_mission_entries[index].travel_times[4] = next_2;
    g_mission_entries[index].travel_times[5] = next_3;
    g_mission_entries[index].travel_times[6] = next_4;
}

extern "C" void __stdcall FUN_00571a50(int index, const char *mission_name, const char *script_name,
                                       const char *text_key, int groups, int longitude,
                                       int latitude, int time_1, int time_2, int time_3, int next_1,
                                       int next_2, int next_3)
{
    native_assign(index, mission_name, script_name, text_key, groups, longitude, latitude, time_1,
                  time_2, time_3, next_1, next_2, next_3, -1);
}

extern "C" void __stdcall FUN_00571b60(int index, int set)
{
    set_entry_bits(index, MISSION_IS_OFFERED, set);
}

extern "C" void __stdcall FUN_00571bb0(int index, int set)
{
    set_entry_bits(index, MISSION_IS_OPEN, set);
}

// Every entry offered, or no longer, whose groups under the mask are these
extern "C" void __stdcall FUN_00571c00(unsigned mask, unsigned bits, int set)
{
    for (int i = 0; i < g_mission_count; i++)
        if ((g_mission_entries[i].field_10 & mask) == bits)
            set_entry_bits(i, MISSION_IS_OFFERED, set);
}

// Every entry with any group of the mask
extern "C" void __stdcall FUN_00571c70(unsigned mask, int set)
{
    for (int i = 0; i < g_mission_count; i++)
        if (g_mission_entries[i].field_10 & mask)
            set_entry_bits(i, MISSION_IS_OFFERED, set);
}

extern "C" void __stdcall FUN_00571cd0(unsigned mask, unsigned bits, int set)
{
    for (int i = 0; i < g_mission_count; i++)
        if ((g_mission_entries[i].field_10 & mask) == bits)
            set_entry_bits(i, MISSION_IS_OPEN, set);
}

extern "C" void __stdcall FUN_00571d40(unsigned mask, int set)
{
    for (int i = 0; i < g_mission_count; i++)
        if (g_mission_entries[i].field_10 & mask)
            set_entry_bits(i, MISSION_IS_OPEN, set);
}

// Whether an entry with any bit of the mask is open
extern "C" int __stdcall FUN_00571da0(unsigned mask)
{
    for (int i = 0; i < g_mission_count; i++)
        if ((g_mission_entries[i].field_10 & mask)
            && (g_mission_entries[i].state_bits & MISSION_IS_OPEN))
            return 1;
    return 0;
}

extern "C" int __stdcall FUN_00571de0(unsigned mask)
{
    for (int i = 0; i < g_mission_count; i++)
        if ((g_mission_entries[i].field_10 & mask)
            && (g_mission_entries[i].state_bits & MISSION_IS_OFFERED))
            return 1;
    return 0;
}

extern "C" int __stdcall FUN_00571e20(unsigned mask, unsigned bits)
{
    for (int i = 0; i < g_mission_count; i++)
        if ((g_mission_entries[i].field_10 & mask) == bits
            && (g_mission_entries[i].state_bits & MISSION_IS_OPEN))
            return 1;
    return 0;
}

extern "C" int __stdcall FUN_00571e70(unsigned mask, unsigned bits)
{
    for (int i = 0; i < g_mission_count; i++)
        if ((g_mission_entries[i].field_10 & mask) == bits
            && (g_mission_entries[i].state_bits & MISSION_IS_OFFERED))
            return 1;
    return 0;
}

extern "C" int __stdcall FUN_00571ec0(int index, int which)
{
    if (index < g_mission_count && which < 4)
        return g_mission_entries[index].travel_times[3 + which];
    return -1;
}

// No check of the index
extern "C" int __stdcall FUN_00571f20(int index)
{
    return g_mission_entries[index].state_bits & MISSION_IS_OPEN;
}

extern "C" int __stdcall FUN_00571f40(int index)
{
    return g_mission_entries[index].state_bits & MISSION_IS_OFFERED;
}

extern "C" int __stdcall FUN_00571f60()
{
    return DAT_009d0900;
}

// Bits 0 to 3
extern "C" void __stdcall FUN_00572a90(int index, unsigned value)
{
    if (index < g_mission_count && !(value & ~MISSION_OUTCOME)) {
        g_mission_entries[index].state_bits &= ~MISSION_OUTCOME;
        g_mission_entries[index].state_bits |= value;
    }
}

extern "C" int __stdcall FUN_00572ae0(int index)
{
    if (index < g_mission_count)
        return g_mission_entries[index].state_bits & MISSION_OUTCOME;
    return 0;
}

// As FUN_00572280, with -1
extern "C" int DAT_009d08d4;

extern "C" void __stdcall FUN_00572240(int index, int mission)
{
    if (index >= 0 && index < 4) {
        if (index == 0)
            DAT_009d0900 = mission;
        if (mission < g_mission_count && mission >= 0) {
            FUN_00571f70(index, mission, -1);
            DAT_009d08d4 = 1;
        }
    }
}

extern "C" int __stdcall open_level_bits()
{
    return g_levels_taking_part;
}

extern "C" const char g_get_left_name[];  // GetLeft
extern "C" const char g_get_top_name[];  // GetTop
extern "C" const char g_get_right_name[];  // GetRight
extern "C" const char g_get_bottom_name[];  // GetBottom

// The edges of the mission's level, in tiles
extern "C" int __stdcall GetLeft(Mission *mission)
{
    if (mission)
        return mission->level->edges.left;
    ReportScriptError_V(g_get_left_name, 0);
    return 0;
}

extern "C" int __stdcall GetTop(Mission *mission)
{
    if (mission)
        return mission->level->edges.top;
    ReportScriptError_V(g_get_top_name, 0);
    return 0;
}

extern "C" int __stdcall GetRight(Mission *mission)
{
    if (mission)
        return mission->level->edges.right;
    ReportScriptError_V(g_get_right_name, 0);
    return 0;
}

extern "C" int __stdcall GetBottom(Mission *mission)
{
    if (mission)
        return mission->level->edges.bottom;
    ReportScriptError_V(g_get_bottom_name, 0);
    return 0;
}

extern "C" unsigned __stdcall FUN_005715c0()
{
    return g_world_tick;
}

extern "C" void __stdcall FUN_00572a10(int time)
{
    if (time >= 0 && time <= 0x3fff)
        FUN_00469930(time);
}

extern "C" const char g_set_console_text_name[];  // SetConsoleText

// A text by its key to the console of the mission's level
extern "C" void __stdcall SetConsoleText(Mission *mission, const char *key)
{
    if (mission) {
        WideText text;
        text.init();
        look_up_text(&text, key);
        g_interface->set_console_wide_text(mission->level, text);
        text.release();
    } else
        ReportScriptError_V(g_set_console_text_name, 0);
}

extern "C" const char g_rain_name[];    // Rain

extern "C" void __stdcall Rain(Mission *mission, int x, int y, int radius, int grow, int stay,
                               int fade, int strength)
{
    if (mission) {
        mission->level->FUN_00567ee0(x, y, radius, grow, stay, fade, strength);
        return;
    }
    ReportScriptError_IIIIIII(g_rain_name, 0, x, y, radius, grow, stay, fade, strength);
}

extern "C" const char g_create_artefact2_name[];  // CreateArtefact2

// As CreateArtefact, with its own last argument; the mission is only tested
extern "C" void __stdcall CreateArtefact2(Mission *mission, const char *name, int x, int y,
                                          int layer, int c, int d, int e)
{
    if (mission && (layer == 0 || layer == 1)) {
        FUN_004165d0(name, x, y, layer, c, d, e);
        return;
    }
    ReportScriptError_SIIIII(g_create_artefact2_name, mission, name, x, y, layer, c, d);
}

extern "C" int g_research_divisor;      // FUN_00591310 sets it, above 0 only

extern "C" void __stdcall FUN_00591310(int divisor)
{
    if (divisor > 0)
        g_research_divisor = divisor;
}

// A file looked up by its name: its path, or the empty string (out
// returned; __stdcall)
extern "C" ByteText *__stdcall find_file_path(ByteText *out, const char *name);
extern "C" void __stdcall set_movie(const char *name);
extern "C" void __stdcall FUN_00657bf0(int a);
extern "C" void __stdcall FUN_00657b80(const WCHAR *text);

// The file to set_movie if it's found; FUN_00657b80 either way
extern "C" void __stdcall FUN_005724d0(const char *name)
{
    if (name) {
        ByteText path;
        bool found = !find_file_path(&path, name)->is_empty();
        path.release();
        if (found) {
            set_movie(name);
            FUN_00657bf0(0);
        }
    }
    FUN_00657b80(0);
}

// Event n (0 to 8) to the scripts: function 11 + n of the copy at g_campaign_script,
// and 14 + n of each level's mission's script
extern "C" void __stdcall FUN_00572b10(int event, int value_1, int value_2, int value_3,
                                       int value_4)
{
    if (event >= 0 && event <= 8) {
        if (g_campaign_script)
            FUN_006ce430(g_campaign_script, event + 12, value_1, value_2, value_3, value_4);
        for (int i = 0; i < 4; i++)
            if (g_levels[i] && g_levels[i]->mission->script)
                FUN_006ce430(g_levels[i]->mission->script, event + 14, value_1, value_2, value_3,
                             value_4);
    }
}

extern "C" int __stdcall FUN_00572a50()
{
    return g_campaign_mesh_index;
}

extern "C" int DAT_00748e9c;            // FUN_005912f0 sets it, above 0 only

extern "C" void __stdcall FUN_005912f0(int divisor)
{
    if (divisor > 0)
        DAT_00748e9c = divisor;
}

extern "C" void __stdcall FUN_00571f00(int index, int ticks)
{
    if (index < 8)
        g_campaign_timers[index] = ticks;
}

extern "C" const char g_enable_mission_goals_button_name[];  // EnableMissionGoalsButton

// Whether the button for the mission's goals is there
extern "C" void __stdcall EnableMissionGoalsButton(Mission *mission, int enable)
{
    if (mission) {
        if (enable)
            mission->mission_flags |= MISSION_GOALS_BUTTON;
        else
            mission->mission_flags &= ~MISSION_GOALS_BUTTON;
        return;
    }
    ReportScriptError_I(g_enable_mission_goals_button_name, 0, enable);
}

extern "C" const char g_lighting_name[];  // Lighting
extern "C" const char g_meteor_name[];  // Meteor

extern "C" void __stdcall Lighting(Mission *mission, int x, int y, int z)
{
    if (mission) {
        mission->level->FUN_00568050(x, y, z);
        return;
    }
    ReportScriptError_III(g_lighting_name, 0, x, y, z);
}

extern "C" void __stdcall Meteor(Mission *mission, int x, int y, int z)
{
    if (mission) {
        mission->level->FUN_00568070(x, y, z);
        return;
    }
    ReportScriptError_III(g_meteor_name, 0, x, y, z);
}

// A random number below n (0 for none), from the simulation's first
// generator: the C runtime's rand(), inline on the game's own state
extern "C" int __stdcall Random(int n)
{
    if (n > 0) {
        g_random_state = g_random_state * 214013 + 2531011;
        return ((g_random_state >> 16) & 0x7fff) % n;
    }
    return 0;
}

extern "C" const char g_wind_name[];    // Wind

extern "C" void __stdcall Wind(Mission *mission, int a, int b, int c, int d, int e)
{
    if (mission) {
        mission->level->FUN_00568000(a, b, c, d, e);
        return;
    }
    ReportScriptError_IIIII(g_wind_name, 0, a, b, c, d, e);
}


// A text by its key to show_message_box
extern "C" void __stdcall FUN_00572470(const char *key)
{
    WideText text;
    text.init();
    look_up_text(&text, key);
    show_message_box(text.buffer->text, 0, 0, 0, 0, 0, 0);
    text.release();
}

extern "C" const char g_meteor_rain_name[];  // MeteorRain
extern "C" const char g_storm_name[];   // Storm

extern "C" void __stdcall MeteorRain(Mission *mission, int a, int b, int c, int d, int e,
                                     int f, int g, int h)
{
    if (mission) {
        mission->level->FUN_00567fc0(a, b, c, d, e, f, g, h, -1, -1);
        return;
    }
    ReportScriptError_IIIIIIII(g_meteor_rain_name, 0, a, b, c, d, e, f, g, h);
}

extern "C" void __stdcall Storm(Mission *mission, int a, int b, int c, int d, int e,
                                int f, int g, int h, int i)
{
    if (mission) {
        mission->level->FUN_00567f80(a, b, c, d, e, f, g, h, i);
        return;
    }
    ReportScriptError_IIIIIIIII(g_storm_name, 0, a, b, c, d, e, f, g, h, i);
}

extern "C" const char g_set_console_text_col_name[];  // SetConsoleTextCol

// As SetConsoleText, in a colour
extern "C" void __stdcall SetConsoleTextCol(Mission *mission, int colour, const char *key)
{
    if (mission) {
        WideText text;
        text.init();
        look_up_text(&text, key);
        g_interface->set_coloured_console_wide_text(mission->level, colour, text);
        text.release();
    } else
        ReportScriptError_V(g_set_console_text_col_name, 0);
}

// --- Lost Souls' own --------------------------------------------------------

extern "C" void __stdcall LS_0046b500(int a);
extern "C" void __stdcall LS_0046b520();
extern "C" void __stdcall LS_0046b530();

extern "C" void __stdcall LS_00574210(int levels)
{
    LS_0046b500(levels);
}

extern "C" void __stdcall LS_00574220()
{
    LS_0046b520();
}

extern "C" void __stdcall LS_00574230()
{
    LS_0046b530();
}

// A player's colour, by its number
extern "C" int __stdcall LS_00574370(int number)
{
    if (g_players[number])
        return g_players[number]->colour;
    return 0;
}

extern "C" void __stdcall LS_00574390(int number, int color)
{
    if (g_players[number] && color >= 0 && color < 16)
        g_players[number]->colour = color;
}

extern "C" unsigned g_panels_shown;     // bits: the interface's, the panels shown

// Bits 24 and 23 of the interface's (g_panels_shown), set to turn off what they're for
extern "C" void __stdcall LS_00574520(int on)
{
    if (on)
        g_panels_shown &= ~0x1000000;
    else
        g_panels_shown |= 0x1000000;
}

extern "C" void __stdcall LS_00574550(int on)
{
    if (on)
        g_panels_shown &= ~0x800000;
    else
        g_panels_shown |= 0x800000;
}

extern "C" int __stdcall play_track_next(const char *file);  // a track played (src/music.cpp)
extern "C" void __stdcall LS_00689fb0(Sound *sound, int volume);    // at one of six volumes

extern "C" void __stdcall LS_00574bc0(const char *file)
{
    if (file)
        play_track_next(file);
}

extern "C" void __stdcall LS_00574be0(const char *name)
{
    if (name) {
        Sound *sound = load_sound(name);
        play_sound(sound);
        if (sound)
            sound->release_reference();
    }
}

extern "C" void __stdcall LS_00574c10(const char *name, int volume)
{
    if (name && volume >= 0 && volume <= 5) {
        Sound *sound = load_sound(name);
        LS_00689fb0(sound, volume);
        if (sound)
            sound->release_reference();
    }
}

extern "C" void __stdcall LS_00574c50(unsigned bits, int on)
{
    if (on)
        g_forbidden_commands |= bits & 7;
    else
        g_forbidden_commands &= ~(bits & 7);
}

// ShowArea with the last argument given
extern "C" void __stdcall LS_00593d70(Mission *mission, unsigned players, int x, int y, int layer,
                                      int radius, int c)
{
    if (mission && !(players & 0xffff0000)) {
        POINT pt = {x, y};
        Level *level = mission->level;
        if (PtInRect(&level->edges, pt) && (layer == 0 || layer == 1)) {
            show_area(mission->level, players, x, y, layer, radius, c);
            return;
        }
    }
    ReportScriptError_IIIII(g_show_area_name, mission, players, x, y, layer, radius);
}

extern "C" const char g_enable_unit_sounds_name[]; // EnableUnitSounds
extern "C" const char g_enable_building_sounds_name[]; // EnableBuildingSounds
extern "C" const char g_get_terrain_type_name[]; // GetTerrainType

// Whether the messages of its units and its buildings are said
extern "C" void __stdcall EnableUnitSounds(Mission *mission, int enable)
{
    if (mission) {
        if (enable)
            mission->mission_flags &= ~MISSION_QUIET_UNITS;
        else
            mission->mission_flags |= MISSION_QUIET_UNITS;
        return;
    }
    ReportScriptError_I(g_enable_unit_sounds_name, 0, enable);
}

extern "C" void __stdcall EnableBuildingSounds(Mission *mission, int enable)
{
    if (mission) {
        if (enable)
            mission->mission_flags &= ~MISSION_QUIET_BUILDINGS;
        else
            mission->mission_flags |= MISSION_QUIET_BUILDINGS;
        return;
    }
    ReportScriptError_I(g_enable_building_sounds_name, 0, enable);
}

extern "C" DWORD g_terrain_type;        // the terrain's type, its low byte (src/level.cpp)

extern "C" int __stdcall GetTerrainType(Mission *mission)
{
    if (mission)
        return (BYTE)g_terrain_type;
    ReportScriptError_V(g_get_terrain_type_name, 0);
    return 0;
}
