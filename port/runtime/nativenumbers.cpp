// The numbers that the scripts' natives take without looking at them: as a place in
// a table, or for an object that they don't expect to be missing. The original's scripts
// give them none that's wrong. A player's mod might, and is stopped (scripts.cpp).
// Found by calling each native with many arguments (port/harness/natives.cpp).
#include <unordered_map>
#include <windows.h>
#include "natives.h"
#include "../../src/address.h"
#include "../../src/game.h"
#include "../../src/mission.h"
#include "../../src/objectkind.h"
#include "../../src/player.h"
#include "../../src/scriptnatives.h"
#include "../../src/unit.h"

extern "C" int g_mission_count;
extern "C" RunningScript *g_campaign_script;

namespace {

// Whether a native can take these: what moon_wrong_number answers
typedef int (*Rule)(const int *arguments);
typedef std::unordered_map<AnyFunction, Rule> Rules;

enum { TILES = 256 };                   // in a row of the ground's tables
enum { MOST_QUARTERS = 124 };           // g_circle_columns has circles up to 31 fours of tiles
enum { MOST_GOALS = 1000, MOST_MISSIONS = 1000, MOST_POINTS = 1000 };       // of tables that grow with the number
enum { PLAYERS = 16, LEVELS = 4, TIMERS = 8, COLOURS = 16, SCRIPT_DATA = 20 };

bool below(int number, int limit) { return number >= 0 && number < limit; }

// Whether the ground's tables have a tile. One beside a level's edge can be another
// row's, as in the original
bool is_tile(int x, int y)
{
    return x > -TILES && x < 2 * TILES && y > -TILES && y < 2 * TILES && below(y * TILES + x, TILES * TILES);
}

// One that is a place in a table with so many
template <int Argument, int Limit>
int in_table(const int *a) { return below(a[Argument], Limit) ? NUMBERS_GOOD : Argument; }
// One that has to be there: an object, or a text
template <int Argument>
int there(const int *a) { return a[Argument] ? NUMBERS_GOOD : Argument; }
// A tile, from an argument on, and its layer: there's nothing on one that isn't there
template <int First>
int tile(const int *a) { return is_tile(a[First], a[First + 1]) ? NUMBERS_GOOD : NUMBERS_NOWHERE; }
template <int First>
int tile_and_layer(const int *a) { return below(a[First + 2], 2) ? tile<First>(a) : NUMBERS_NOWHERE; }
template <int Argument>
int quarters(const int *a) { return below(a[Argument], MOST_QUARTERS + 1) ? NUMBERS_GOOD : NUMBERS_NOWHERE; }
// A group without units has none that could do it
int with_units(const int *a)
{
    CountedObject *object = WORD_ADDRESS(CountedObject *, a[0]);
    return object && IS_A(object, OBJECT_UNIT_LIST) && !((UnitList *)object)->units.count ? NUMBERS_NOWHERE : NUMBERS_GOOD;
}
int never(const int *) { return NUMBERS_NOT_NOW; }

int mission_there(const int *a) { return below(a[0], g_mission_count) ? NUMBERS_GOOD : NUMBERS_NOWHERE; }
int new_mission(const int *a)
{
    return !below(a[0], MOST_MISSIONS) ? 0 : !a[1] ? 1 : !a[2] ? 2 : there<3>(a);
}
int campaign(const int *) { return g_campaign_script ? NUMBERS_GOOD : NUMBERS_NOT_NOW; }

// A player's part that a computer can play
int with_ai(const int *a)
{
    return !a[0] || WORD_ADDRESS(PlayerPart *, a[0])->get_ai() ? NUMBERS_GOOD : 0;
}
int point_of_ai(const int *a) { return below(a[1], MOST_POINTS) ? with_ai(a) : 1; }
int new_unit(const int *a) { return with_ai(a) == NUMBERS_GOOD ? tile_and_layer<1>(a) : 0; }

template <class Native>
void add(Rules &rules, Native native, Rule rule)
{
    rules[(AnyFunction)native] = rule;
}

Rules made_rules()
{
    Rules all;
    // Tiles
    add(all, native_is_supply_building_at, tile_and_layer<1>);
    add(all, native_can_stand_on_tile, tile_and_layer<1>);
    add(all, native_find_tile_to_put, tile_and_layer<1>);
    add(all, native_send_to_places, tile_and_layer<1>);
    add(all, Lighting, [](const int *a) { return a[3] < 0 ? 3 : tile<1>(a); });
    add(all, Meteor, [](const int *a) { return a[3] < 0 ? 3 : tile<1>(a); });
    add(all, native_find_nearest_artefact, quarters<2>);
    add(all, native_find_units_around, [](const int *a) {
        return quarters<7>(a) == NUMBERS_GOOD ? tile_and_layer<4>(a) : NUMBERS_NOWHERE;
    });
    add(all, CreateArtefact, tile_and_layer<2>);
    add(all, CreateArtefact2, [](const int *a) { return a[7] < -1 ? 7 : tile_and_layer<2>(a); });
    add(all, CreateDefaultUnit, new_unit);
    add(all, native_make_unit, [](const int *a) { return a[0] ? new_unit(a) : 0; });
    add(all, native_make_unit_with_shield, [](const int *a) { return a[0] ? new_unit(a) : 0; });
    add(all, native_put_at_tile, [](const int *a) { return a[0] ? tile_and_layer<1>(a) : 0; });
    // Groups
    add(all, DistanceTo, with_units);
    add(all, StopMoving_63, with_units);
    // What has to be there
    add(all, native_turn_places, there<0>);
    add(all, GetPositionX_303, there<0>);
    add(all, GetPositionY_302, there<0>);
    add(all, GetPositionZ_301, there<0>);
    add(all, native_set_places_kept, there<0>);
    add(all, GetUnit_878, there<0>);
    add(all, native_show_message, there<0>);
    add(all, SetConsoleText, there<1>);
    add(all, EnableBuilding, there<1>);
    add(all, AddResearch, there<1>);
    add(all, EnableResearch, there<1>);
    add(all, native_set_script_by_name, there<1>);
    // Players
    add(all, GetPlayer, in_table<1, PLAYERS>);
    add(all, native_colour_of_player, in_table<0, PLAYERS>);
    add(all, native_set_colour_of_player, in_table<0, PLAYERS>);
    add(all, native_show_player, [](const int *a) {
        if (!below(a[0], PLAYERS) || !below(a[1], LEVELS))
            return below(a[0], PLAYERS) ? 1 : 0;
        // (one that isn't there is the first player on the second level)
        bool there = g_levels[a[1]] && a[0] < player_count() && g_players[a[0]];
        Player *player = g_players[there ? a[0] : 0];
        return player && player->part_in(there ? a[1] : 1) ? (int)NUMBERS_GOOD : (int)NUMBERS_NOWHERE;
    });
    add(all, GetScriptData, in_table<1, SCRIPT_DATA>);
    add(all, SetScriptData, in_table<1, SCRIPT_DATA>);
    add(all, SetPointToAssemble, point_of_ai);
    add(all, SetPointToGuard, point_of_ai);
    add(all, SetPointToQuarter, point_of_ai);
    add(all, SetPointToAvoid, point_of_ai);
    add(all, native_clear_buildings_to_attack, with_ai);
    add(all, native_build_interval, with_ai);
    add(all, native_chosen_enemy_part, with_ai);
    add(all, ChooseEnemy, with_ai);
    add(all, AIEnableFeatures, with_ai);
    add(all, AIEnableFeatures2, with_ai);
    add(all, RussianAttack_423, with_ai);
    add(all, native_set_defence_group_count, with_ai);
    add(all, native_set_air_attack_group_units, with_ai);
    add(all, native_clear_building_kinds_to_attack, with_ai);
    add(all, native_add_building_to_attack, with_ai);
    add(all, native_has_ai_feature_0, with_ai);
    add(all, Attack_421, with_ai);
    add(all, AIEnable, with_ai);
    add(all, SetAIScript, with_ai);
    add(all, Victory, with_ai);
    add(all, native_set_attack_group_units, with_ai);
    add(all, RussianAttack_420, with_ai);
    add(all, native_set_build_interval, with_ai);
    add(all, native_set_ship_attack_group_count, with_ai);
    add(all, native_set_ship_defence_group_count, with_ai);
    add(all, native_set_attack_group_count, with_ai);
    add(all, native_set_ship_attack_group_units, with_ai);
    add(all, native_set_air_attack_group_count, with_ai);
    add(all, Attack_422, with_ai);
    add(all, native_set_air_defence_group_count, with_ai);
    add(all, Defeat, with_ai);
    add(all, native_add_building_kind_to_attack, with_ai);
    // Missions and the campaign
    add(all, SetTimer, in_table<1, TIMERS>);
    add(all, native_set_campaign_timer, in_table<0, TIMERS>);
    add(all, native_tell_campaign, campaign);
    add(all, native_is_mission_open, mission_there);
    add(all, native_is_mission_offered, mission_there);
    add(all, native_get_mission_outcome, mission_there);
    add(all, native_set_mission_outcome, mission_there);
    add(all, native_offer_mission, mission_there);
    add(all, native_open_mission, mission_there);
    add(all, native_next_mission, [](const int *a) { return a[1] < 0 ? 1 : a[0] < 0 ? 0 : NUMBERS_GOOD; });
    add(all, native_add_mission, new_mission);
    add(all, native_add_mission_with_next, new_mission);
    add(all, native_add_mission_with_two_next, new_mission);
    add(all, native_add_mission_with_three_next, new_mission);
    add(all, native_add_mission_with_four_next, new_mission);
    // The table they keep a camera in stays empty, in the original, too: no script of the game's has them
    add(all, native_keep_camera, never);
    add(all, native_restore_camera, never);
    add(all, native_keep_camera_of_view, never);
    add(all, native_restore_camera_of_view, never);
    add(all, IsGoalEnabled, in_table<1, MOST_GOALS>);
    add(all, GetGoalState, in_table<1, MOST_GOALS>);
    add(all, SetGoalState, in_table<1, MOST_GOALS>);
    add(all, EnableGoal, in_table<1, MOST_GOALS>);
    add(all, SetConsoleTextCol, [](const int *a) { return in_table<1, COLOURS>(a) == NUMBERS_GOOD ? there<2>(a) : 1; });
#define TEN(name) \
    ONE(name##0) ONE(name##1) ONE(name##2) ONE(name##3) ONE(name##4) \
    ONE(name##5) ONE(name##6) ONE(name##7) ONE(name##8) ONE(name##9)
#define ONE(native) add(all, native, (in_table<1, COLOURS>));
    ONE(SetConsoleTextCol2_1009) TEN(SetConsoleTextCol2_101) TEN(SetConsoleTextCol2_102)
    TEN(SetConsoleTextCol2_103) TEN(SetConsoleTextCol2_104) TEN(SetConsoleTextCol2_105)
    TEN(SetConsoleTextCol2_106) TEN(SetConsoleTextCol2_107) TEN(SetConsoleTextCol2_108)
    TEN(SetConsoleTextCol2_109) TEN(SetConsoleTextCol2_110) TEN(SetConsoleTextCol2_111)
    TEN(SetConsoleTextCol2_112) ONE(SetConsoleTextCol2_1130) ONE(SetConsoleTextCol2_1131)
    ONE(SetConsoleTextCol2_1132) ONE(SetConsoleTextCol2_1133) ONE(SetConsoleTextCol2_1134)
#undef ONE
#define ONE(native) add(all, native, (in_table<1, MOST_GOALS>));
    ONE(RegisterGoal_734) ONE(RegisterGoal_735) ONE(RegisterGoal_736) ONE(RegisterGoal_737)
    ONE(RegisterGoal_738) ONE(RegisterGoal_739) TEN(RegisterGoal_74) TEN(RegisterGoal_75) TEN(RegisterGoal_76)
    TEN(RegisterGoal_77) TEN(RegisterGoal_78) TEN(RegisterGoal_79) TEN(RegisterGoal_80) TEN(RegisterGoal_81)
    TEN(RegisterGoal_82) TEN(RegisterGoal_83) TEN(RegisterGoal_84) TEN(RegisterGoal_85) 
    
#undef ONE
#undef TEN
    add(all, RegisterGoal_862, [](const int *a) { return in_table<1, MOST_GOALS>(a) == NUMBERS_GOOD ? there<2>(a) : 1; });
    return all;
}

}

int moon_wrong_number(AnyFunction native, const int *arguments)
{
    static const Rules *const all = new Rules(made_rules());
    auto found = all->find(native);
    return found == all->end() ? NUMBERS_GOOD : found->second(arguments);
}
