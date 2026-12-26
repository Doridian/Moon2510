// The script natives for players. Each gets the player's part in the
// level (PlayerPart) as its first argument, and reports a call
// without one. __stdcall, as every native is.
#include <windows.h>
#include "player.h"
#include "unit.h"
#include "command.h"
#include "scripterror.h"
#include "array.h"
#include "game.h"
#include "levels.h"
#include "mission.h"
#include "script.h"
#include "ai.h"
#include "port.h"
#include "commandnumbers.h"
#include "objectkind.h"
#include "playercontrol.h"

// The natives' names, the original's strings, which their reports give
extern "C" const char g_add_money_name[];  // AddMoney
extern "C" const char g_set_money_name[];  // SetMoney
extern "C" const char g_get_money_name[];  // GetMoney
extern "C" const char g_get_money_collected_by_now_name[];  // GetMoneyCollectedByNow
extern "C" const char g_get_money_sent_to_base_name[];  // GetMoneySentToBase
extern "C" const char g_enable_sending_to_base_name[];  // EnableSendingToBase
extern "C" const char g_enable_military_units_limit_name[];  // EnableMilitaryUnitsLimit
extern "C" const char g_set_military_units_limit_name[];  // SetMilitaryUnitsLimit
extern "C" const char g_get_military_units_limit_name[];  // GetMilitaryUnitsLimit
extern "C" const char g_set_script_data_name[];  // SetScriptData
extern "C" const char g_get_script_data_name[];  // GetScriptData
extern "C" const char g_get_iff_name[];  // GetIFF
extern "C" const char g_enable_research_name_2[];  // EnableResearch
extern "C" const char g_enable_building_name_2[];  // EnableBuilding
extern "C" const char g_get_starting_point_x_name[];  // GetStartingPointX
extern "C" const char g_get_starting_point_y_name[];  // GetStartingPointY
extern "C" const char g_choose_enemy_name[];  // ChooseEnemy
extern "C" const char g_set_ally_name[];  // SetAlly

extern "C" const char g_get_number_name[];  // GetNumber
extern "C" const char g_get_race_name[];  // GetRace

extern "C" void __stdcall AddMoney(PlayerPart *player, int amount)
{
    if (player) {
        player->add_money(amount);
        return;
    }
    ReportScriptError_I(g_add_money_name, 0, amount);
}

extern "C" void __stdcall SetMoney(PlayerPart *player, int amount)
{
    if (player) {
        player->set_money(amount);
        return;
    }
    ReportScriptError_I(g_set_money_name, 0, amount);
}

extern "C" int __stdcall GetMoney(PlayerPart *player)
{
    if (player)
        return player->money_with_held();
    ReportScriptError_V(g_get_money_name, 0);
    return 0;
}

extern "C" int __stdcall GetMoneyCollectedByNow(PlayerPart *player)
{
    if (player)
        return player->statistics.money_by_reason[0];
    ReportScriptError_V(g_get_money_collected_by_now_name, 0);
    return 0;
}

extern "C" int __stdcall GetMoneySentToBase(PlayerPart *player)
{
    if (player)
        return player->statistics.money_by_reason[14];
    ReportScriptError_V(g_get_money_sent_to_base_name, 0);
    return 0;
}

extern "C" void __stdcall EnableSendingToBase(PlayerPart *player, int enabled)
{
    if (player) {
        player->set_can_send_money(enabled);
        return;
    }
    ReportScriptError_V(g_enable_sending_to_base_name, 0);
}

extern "C" void __stdcall EnableMilitaryUnitsLimit(PlayerPart *player, int enabled)
{
    if (player) {
        player->player->set_has_units_limit(enabled);
        return;
    }
    ReportScriptError_V(g_enable_military_units_limit_name, 0);
}

extern "C" void __stdcall SetMilitaryUnitsLimit(PlayerPart *player, int limit)
{
    if (player) {
        player->player->set_units_limit(limit);
        return;
    }
    ReportScriptError_V(g_set_military_units_limit_name, 0);
}

extern "C" int __stdcall GetMilitaryUnitsLimit(PlayerPart *player)
{
    if (player)
        return player->player->get_units_limit();
    ReportScriptError_V(g_get_military_units_limit_name, 0);
    return 0;
}

extern "C" int __stdcall GetNumber(PlayerPart *player)
{
    if (player)
        return player->player_number;
    ReportScriptError_V(g_get_number_name, 0);
    return 0;
}

extern "C" int __stdcall GetRace(PlayerPart *player)
{
    if (player)
        return player->player->race;
    ReportScriptError_V(g_get_race_name, 0);
    return 0;
}

extern "C" const char g_set_name_name[];  // SetName
extern "C" const char g_get_name_name[];  // GetName

// The string table's copy of a text (DAT_00a89d4c: added if it isn't there)

extern "C" void __stdcall SetName(PlayerPart *player, const char *name)
{
    if (player && name) {
        Player *whole = player->player;
        if (whole)
            whole->set_name(kept_text(name));
        return;
    }
    ReportScriptError_S(g_set_name_name, player, name);
}

extern "C" const WCHAR *__stdcall GetName(PlayerPart *player)
{
    if (player) {
        if (player->player)
            return player->player->name_characters();
    } else {
        ReportScriptError_V(g_get_name_name, 0);
    }
    return 0;
}

extern "C" int __stdcall GetIFF(PlayerPart *player)
{
    if (player)
        return player->player->player_bit;
    ReportScriptError_V(g_get_iff_name, 0);
    return 0;
}

extern "C" int __stdcall GetScriptData(PlayerPart *player, int index)
{
    if (player)
        return player->player->script_data[index];
    ReportScriptError_I(g_get_script_data_name, 0, index);
    return 0;
}

extern "C" void __stdcall SetScriptData(PlayerPart *player, int index, int value)
{
    if (player) {
        player->player->script_data[index] = value;
        return;
    }
    ReportScriptError_II(g_set_script_data_name, 0, index, value);
}

extern "C" void __stdcall EnableResearch(PlayerPart *player, const char *name, int enabled)
{
    if (player) {
        player->enable_research(name, enabled);
        return;
    }
    ReportScriptError_SI(g_enable_research_name_2, 0, name, enabled);
}

extern "C" void __stdcall EnableBuilding(PlayerPart *player, const char *name, int enabled)
{
    if (player) {
        player->enable_building(name, enabled);
        return;
    }
    ReportScriptError_SI(g_enable_building_name_2, 0, name, enabled);
}

// -1 if the player's starting point isn't set
extern "C" int __stdcall GetStartingPointX(PlayerPart *player)
{
    if (player) {
        Level *level = player->get_level();
        if (level) {
            int n = player->player_number;
            int x = !(level->header.starting_points[n].start_flags & 1) ? -1 : level->header.starting_points[n].x;
            if (x >= 0)
                x += level->edges.left;
            return x;
        }
        return 0;
    }
    ReportScriptError_V(g_get_starting_point_x_name, 0);
    return 0;
}

extern "C" int __stdcall GetStartingPointY(PlayerPart *player)
{
    if (player) {
        Level *level = player->get_level();
        if (level) {
            int n = player->player_number;
            int y = !(level->header.starting_points[n].start_flags & 1) ? -1 : level->header.starting_points[n].y;
            if (y >= 0)
                y += level->edges.top;
            return y;
        }
        return 0;
    }
    ReportScriptError_V(g_get_starting_point_y_name, 0);
    return 0;
}

extern "C" void __stdcall ChooseEnemy(PlayerPart *player, PlayerPart *enemy)
{
    if (player && enemy && player != enemy) {
        int number = enemy->player_number;
        if (g_players[number])
            player->get_ai()->chosen_enemy = number;
        return;
    }
    // the message prints the enemy as a 32-bit word, as the original does
    ReportScriptError_X(g_choose_enemy_name, player, SHOWN_ADDRESS(enemy));
}

// The player's command of this type about the other player, carried out
// at once (carry_out_player_command)
static inline void diplomacy(WORD type, PlayerPart *player, PlayerPart *other)
{
    UnitCommand *command = (UnitCommand *)allocate_command(sizeof(UnitCommand));
    command = command ? command->construct(type) : 0;
    command->parameters[0] = (BYTE)number_of(player);
    command->parameters[1] = (BYTE)number_of(other);
    player->carry_out_player_command(command);
    command->give_up();
}

extern "C" void __stdcall SetEnemy(PlayerPart *player, PlayerPart *enemy)
{
    if (player && enemy) {
        diplomacy(0x159, player, enemy);
        return;
    }
    ReportScriptError_X(g_set_enemy_name, player, SHOWN_ADDRESS(enemy));
}

extern "C" void __stdcall SetAlly(PlayerPart *player, PlayerPart *ally)
{
    if (player && ally) {
        diplomacy(0x15b, player, ally);
        return;
    }
    ReportScriptError_X(g_set_ally_name, player, SHOWN_ADDRESS(ally));
}

extern "C" void __stdcall SetNeutral(PlayerPart *player, PlayerPart *other)
{
    if (player && other) {
        diplomacy(0x15a, player, other);
        return;
    }
    ReportScriptError_X(g_set_neutral_name, player, SHOWN_ADDRESS(other));
}

extern "C" void __stdcall AIEnableFeatures(PlayerPart *player, unsigned features, int enable)
{
    if (player && g_ai_natives_work) {
        if (enable) {
            player->get_ai()->features |= features & 0xfffffff2;
            return;
        }
        player->get_ai()->features &= ~(features & 0xfffffff2);
        return;
    }
    ReportScriptError_I(g_ai_enable_features_name, player, features);
}

// The methods behind them

void PlayerPart::add_money(int amount)
{
    money += amount;
    statistics.money_by_reason[0] += amount;
    statistics.money_by_reason[2] += amount;
}

void PlayerPart::set_money(int amount)
{
    money = amount;
    statistics.money_by_reason[0] += amount;
    statistics.money_by_reason[2] += amount;
}

void Player::set_has_units_limit(int enabled)
{
    has_units_limit_set = enabled;
}

void Player::set_units_limit(int limit)
{
    units_limit = limit;
}

int Player::has_units_limit()
{
    return has_units_limit_set;
}

int Player::get_units_limit()
{
    return units_limit;
}

void PlayerPart::enable_building(const char *name, int enabled)
{
    player->enable_building(level_index, name, enabled);
}

void PlayerPart::enable_research(const char *name, int enabled)
{
    player->enable_research(name, enabled);
}

Level *PlayerPart::get_level()
{
    return level;
}

PartAi *PlayerPart::get_ai()
{
    return ai;
}

extern "C" const char g_get_money_sent_to_orbit_name[];  // GetMoneySentToOrbit

extern "C" int __stdcall GetMoneySentToOrbit_521(PlayerPart *player)
{
    if (player)
        return player->player->money_sent_to_orbit;
    ReportScriptError_V(g_get_money_sent_to_orbit_name, 0);
    return 0;
}

extern "C" void __stdcall native_set_in_statistics(PlayerPart *player, int on)
{
    if (player)
        player->is_in_statistics = on;
}

extern "C" void __stdcall native_set_attack_group_units(PlayerPart *player, int count)
{
    if (player && count >= 0 && count < 32)
        player->get_ai()->attack_group_units = count;
}

extern "C" int __stdcall native_has_ai_feature_0(PlayerPart *player)
{
    if (player)
        return player->get_ai()->features & 1;
    return 0;
}

extern "C" const char g_is_point_located_name[];  // IsPointLocated

// Whether the point (in tiles, in layer 0 or 1) is in the level and not
// marked with the player's bit
extern "C" int __stdcall IsPointLocated_531(PlayerPart *player, int x, int y, int layer)
{
    if (player && (layer == 0 || layer == 1)) {
        RECT *edges = &player->get_level()->edges;
        POINT pt;
        pt.x = x;
        pt.y = y;
        if (PtInRect(edges, pt))
            return (g_unseen_cells[layer][y / 4][x / 4] & player->player->player_bit) == 0;
    }
    ReportScriptError_III(g_is_point_located_name, player, x, y, layer);
    return 0;
}

extern "C" const char g_get_script_unit_name[];  // GetScriptUnit

extern "C" CountedObject *__stdcall GetScriptUnit_548(PlayerPart *player, int number)
{
    if (player) {
        Player *owner = player->player;
        return owner->get_script_unit(number);
    }
    ReportScriptError_I(g_get_script_unit_name, 0, number);
    return 0;
}

extern "C" void __stdcall native_put_camera(int x, int y, int distance, int angle, int slope, int layer,
                                            int level);

// The player's level's index, the level asked for each time round
static inline int level_index_of(PlayerPart *player)
{
    for (int i = 0; i < 4; i++)
        if (g_levels[i] == player->get_level())
            return i;
    return -1;
}

// Only for the part GameInterface::get_part gives: its arguments and its level's index to
// native_put_camera
extern "C" void __stdcall native_put_player_camera(PlayerPart *player, int x, int y, int distance, int angle,
                                                   int slope, int layer)
{
    if (player == g_interface->get_part())
        native_put_camera(x, y, distance, angle, slope, layer, level_index_of(player));
}

// How many attack and defence groups the AI has, up to 31 (PartAi::set_group_count,
// which acts only for a computer's player)
extern "C" void __stdcall native_set_attack_group_count(PlayerPart *player, int index)
{
    if (player && index >= 0 && index < 32)
        player->get_ai()->set_group_count(&player->get_ai()->attack_groups, index);
}

extern "C" void __stdcall native_set_defence_group_count(PlayerPart *player, int index)
{
    if (player && index >= 0 && index < 32)
        player->get_ai()->set_group_count(&player->get_ai()->defence_groups, index);
}

extern "C" const char g_defeat_name[];  // Defeat
extern "C" const char g_defeat_message_key[];  // the key of the text Defeat shows its own player
extern "C" int g_game_state;            // 2: Defeat shows its text with show_text_at_turn_end
extern "C" void __stdcall send_game_line(int a);
extern "C" void __stdcall show_text_at_turn_end(const WCHAR *text);
extern "C" void __stdcall end_game_with_text(const WCHAR *text);
extern "C" class Dialog *__stdcall show_message_box(
    const WCHAR *text, unsigned kind,
    int (__stdcall *procedure)(Dialog *window, unsigned message, int id, int param),
    int *out, class Look *look, Look *text_look, int slides);

// The player defeated, once (the AI's features say whether it's still in): for the part the
// game object gives, its mission's field_78 cleared and a text shown; for the
// others, a text with the player's name
extern "C" void __stdcall Defeat(PlayerPart *player)
{
    if (player && (player->get_ai()->features & 1)) {
        player->get_ai()->features &= ~1;
        if (g_interface->get_part() == player) {
            player->get_level()->mission->result = 0;
            WideText text;
            text.init();
            look_up_text(&text, g_defeat_message_key);
            if (player->get_ai()->features_2 & 0x80000000) {
                player->get_ai()->features_2 &= 0x7fffffff;
                send_game_line(0);
            }
            if (g_game_state == 2)
                show_text_at_turn_end(text.buffer->text);
            else
                end_game_with_text(text.buffer->text);
            text.release();
        } else {
            Player *owner = player->player;
            if (owner && !g_interface->is_defeated) {
                WideText text;
                text.init();
                translate(&text, g_eliminated_message_key, owner->name_characters(), LAST_TEXT);
                show_message_box(text.buffer->text, 0, 0, 0, 0, 0, 1);
                text.release();
            }
        }
    } else
        ReportScriptError_V(g_defeat_name, player);
}

extern "C" const char g_script_file_ending[];  // the suffix of the AI's scripts

// The player's AI given a script, by its name, to run
extern "C" void __stdcall SetAIScript(PlayerPart *player, const char *name)
{
    if (player && name) {
        PartAi *ai = player->get_ai();
        ByteText path;
        path.init();
        path.assign(g_ai_scripts_directory);
        path.append(name);
        path.append(g_script_file_ending);
        LoadedScript *script = load_script_by_path(path.buffer->text);
#ifdef PORT
        // One that isn't there, or can't be run: it keeps the script it has
        if (!script) {
            path.release();
            return;
        }
#endif
        ScriptOwner owner;
        owner.player = ai->part;
        ai->ai_script = start_script_copy(script, owner);
        tick_script(ai->ai_script);
        if (script)
            script->release_reference();
        path.release();
    }
}

// The other four of the AI's arrays, as native_set_attack_group_count's
extern "C" void __stdcall native_set_ship_attack_group_count(PlayerPart *player, int index)
{
    if (player && index >= 0 && index < 32)
        player->get_ai()->set_group_count(&player->get_ai()->ship_attack_groups, index);
}

extern "C" void __stdcall native_set_air_attack_group_count(PlayerPart *player, int index)
{
    if (player && index >= 0 && index < 32)
        player->get_ai()->set_group_count(&player->get_ai()->air_attack_groups, index);
}

extern "C" void __stdcall native_set_ship_defence_group_count(PlayerPart *player, int index)
{
    if (player && index >= 0 && index < 32)
        player->get_ai()->set_group_count(&player->get_ai()->ship_defence_groups, index);
}

extern "C" void __stdcall native_set_air_defence_group_count(PlayerPart *player, int index)
{
    if (player && index >= 0 && index < 32)
        player->get_ai()->set_group_count(&player->get_ai()->air_defence_groups, index);
}

// The ticks between the AI's buildings, when above 200
extern "C" void __stdcall native_set_build_interval(PlayerPart *player, int value)
{
    if (player && value > 200)
        player->get_ai()->attack_interval = value;
}

extern "C" const char g_victory_name[];  // Victory
extern "C" const char g_victory_message_key[];  // the key of the text Victory shows

// The player's victory, for the part the game object gives: its mission's
// field_78 set and a text shown, the music for a victory shared or alone (whether
// it's still in is only tested)
extern "C" void __stdcall Victory(PlayerPart *player)
{
    if (player && (player->get_ai()->features & 1)) {
        if (g_interface->get_part() == player) {
            player->get_level()->mission->result = 1;
            WideText text;
            text.init();
            look_up_text(&text, g_victory_message_key);
            if (player->get_ai()->features_2 & 0x80000000) {
                player->get_ai()->features_2 &= 0x7fffffff;
                int another = 0;
                for (int i = 0; i < 16; i++)
                    if (g_players[i]
                        && g_players[i]->part_in(player->get_level_index())
                        && g_players[i]->part_in(player->get_level_index())->player->control
                           != PLAYER_COMPUTER
                        && !(g_players[i]->part_in(player->get_level_index())->get_ai()->features & 1))
                        another = 1;
                send_game_line(another ? 1 : 2);
            }
            if (g_game_state == 2)
                show_text_at_turn_end(text.buffer->text);
            else
                end_game_with_text(text.buffer->text);
            text.release();
        }
    } else
        ReportScriptError_V(g_victory_name, player);
}

extern "C" void __stdcall native_send_camera(int x, int y, int distance, int angle, int slope, int layer,
                                             int level, int steps, int up);

// As native_put_player_camera, with eight arguments, to native_send_camera
extern "C" void __stdcall native_send_player_camera(PlayerPart *player, int x, int y, int distance, int angle,
                                                    int slope, int layer, int steps, int up)
{
    if (player == g_interface->get_part())
        native_send_camera(x, y, distance, angle, slope, layer, level_index_of(player), steps, up);
}

// An object made from its names (make_unit_by_names), or 0
extern "C" CountedObject *__stdcall make_unit_by_names(PlayerPart *player, const char *a,
                                                       const char *b, const char *c, const char *d,
                                                       const char *e, const char *f, int g);

// An object made from its names and put on the map for the player's AI;
// returned if that worked and its bit 2 at +4 is set, else 0
extern "C" CountedObject *__stdcall native_make_unit_with_shield(PlayerPart *player, int x, int y, int layer,
                                                                 const char *script, const char *name,
                                                                 const char *first, const char *second,
                                                                 const char *on_first, const char *on_second,
                                                                 int shield)
{
    CountedObject *object = make_unit_by_names(player, script, name, first, second, on_first, on_second,
                                               shield);
    if (!object)
        return 0;
    object->references++;
    release(object);
    int b, c;
    if (!player->get_ai()->put_on_map_near(object, layer, x, y, &b, &c)
        && !player->get_ai()->put_on_map_near(object, layer, x, y, &b, &c)) {
        release(object);
        return 0;
    }
    if (object->flags & 4) {
        release(object);
        return object;
    }
    release(object);
    return 0;
}

extern "C" CountedObject *__stdcall native_make_unit(PlayerPart *player, int x, int y, int layer,
                                                     const char *script, const char *name,
                                                     const char *first, const char *second,
                                                     const char *on_first, const char *on_second)
{
    return native_make_unit_with_shield(player, x, y, layer, script, name, first, second, on_first, on_second,
                                        -1);
}

extern "C" void __stdcall native_set_air_attack_group_units(PlayerPart *player, int count)
{
    if (player && count >= 0 && count < 32)
        player->get_ai()->air_attack_group_units = count;
}

extern "C" void __stdcall native_set_ship_attack_group_units(PlayerPart *player, int count)
{
    if (player && count >= 0 && count < 32)
        player->get_ai()->ship_attack_group_units = count;
}

// The other player's bit among this part's
extern "C" int __stdcall IsAlly(PlayerPart *player, PlayerPart *other)
{
    if (player && other)
        return other->player->player_bit & player->friends;
    return 0;
}

extern "C" void __stdcall native_set_can_give_units(PlayerPart *player, int on)
{
    if (player && player->player)
        player->player->can_give_units = on;
}

extern "C" void __stdcall native_set_can_give_money(PlayerPart *player, int on)
{
    if (player && player->player)
        player->player->can_give_money = on;
}

extern "C" int __stdcall GetMoneySentToOrbit_465(PlayerPart *player)
{
    if (player)
        return player->player->sum_money_on_its_way();
    ReportScriptError_V(g_get_money_sent_to_orbit_name, 0);
    return 0;
}

extern "C" int __cdecl count_players()
{
    return player_count();
}

extern "C" Player *__stdcall player_by_number(int number)
{
    return g_players[number];
}

// Registered without the script's object: the highest player number taken
extern "C" int __stdcall GetHighestPlayerNumber()
{
    return count_players() - 1;
}

// Whether there's a player of this number
extern "C" int __stdcall IsPlayer(int number)
{
    if (number >= 0 && number < 16)
        return player_by_number(number) != 0;
    return 0;
}

// The player of this number to make_interface_for for the level, if both are there;
// else the first player, for level 1
extern "C" void __stdcall native_show_player(int number, int level)
{
    if (g_levels[level] && number < player_count() && g_players[number]) {
        make_interface_for(g_players[number], level);
        return;
    }
    make_interface_for(g_players[0], 1);
}

extern "C" const char g_add_research_name[];  // AddResearch

extern "C" void __stdcall AddResearch(PlayerPart *player, const char *name)
{
    if (player) {
        int index = g_parameters.find_item(name);
        if (index != -1) {
            player->player->finish_researching(index);
            if (player->player->control == PLAYER_COMPUTER)
                player->player->get_research_ai()->choose_all_records();
        }
    } else
        ReportScriptError_S(g_add_research_name, 0, name);
}

extern "C" void __stdcall native_take_over_research(PlayerPart *player, PlayerPart *other)
{
    if (player && other) {
        player->player->take_over_research(other->player);
        if (player->player->control == PLAYER_COMPUTER)
            player->player->get_research_ai()->choose_all_records();
    }
}

extern "C" const char g_ai_enable_name[];  // AIEnable
extern "C" const char g_ai_enable_features2_name[];  // AIEnableFeatures2

// The AI on or off, a bit of its features
extern "C" void __stdcall AIEnable(PlayerPart *player, int enable)
{
    if (player && g_ai_natives_work) {
        if (enable) {
            player->get_ai()->features |= 0x100000;
            return;
        }
        player->get_ai()->features &= ~0x100000;
        return;
    }
    ReportScriptError_I(g_ai_enable_name, player, enable);
}

// As AIEnableFeatures, for the AI's features_2 (bits 1 to 30)
extern "C" void __stdcall AIEnableFeatures2(PlayerPart *player, unsigned features, int enable)
{
    if (player && g_ai_natives_work) {
        if (enable) {
            player->get_ai()->features_2 |= features & 0x7ffffffe;
            return;
        }
        player->get_ai()->features_2 &= ~(features & 0xfffffffe);
        return;
    }
    ReportScriptError_I(g_ai_enable_features2_name, player, features);
}

extern "C" const char g_create_default_unit_name[];  // CreateDefaultUnit
extern "C" const char g_default_unit_lc[];  // the names CreateDefaultUnit makes from, by race
extern "C" const char g_default_weapon_lc[];
extern "C" const char g_default_unit_ucs[];
extern "C" const char g_default_unit_ed[];

// An object of the player's race made at a point (native_make_unit_with_shield)
extern "C" void __stdcall CreateDefaultUnit(PlayerPart *player, int x, int y, int layer)
{
    if (player) {
        switch (player->player->race) {
        case 1:
            native_make_unit_with_shield(player, x, y, layer, 0, g_default_unit_ucs, 0, 0, 0, 0, -1);
            break;
        case 2:
            native_make_unit_with_shield(player, x, y, layer, 0, g_default_unit_ed, 0, 0, 0, 0, -1);
            break;
        case 3:
            native_make_unit_with_shield(player, x, y, layer, 0, g_default_unit_lc, g_default_weapon_lc, 0, 0,
                                         0, -1);
            break;
        }
    } else
        ReportScriptError_III(g_create_default_unit_name, 0, x, y, layer);
}

extern "C" int __stdcall native_build_interval(PlayerPart *player)
{
    if (player)
        return player->get_ai()->attack_interval;
    return 0;
}

extern "C" void __stdcall native_add_building_kind_to_attack(PlayerPart *player, int value)
{
    if (player)
        player->get_ai()->building_kinds_to_attack.add(value);
}

extern "C" void __stdcall native_clear_building_kinds_to_attack(PlayerPart *player)
{
    if (player)
        player->get_ai()->building_kinds_to_attack.set_size(0);
}

// A point of the AI's, by its index: the array grown to it first
#define SET_POINT_NATIVE(name, string, array)                                           \
    extern "C" const char string[];                                                     \
    extern "C" void __stdcall name(PlayerPart *player, int index, int x, int y, int z)        \
    {                                                                                   \
        if (player) {                                                                   \
            if (player->get_ai()->array.count < index + 1)                              \
                player->get_ai()->array.set_size(index + 1);                            \
            player->get_ai()->array.elements[index].x = x;                              \
            player->get_ai()->array.elements[index].y = y;                              \
            player->get_ai()->array.elements[index].z = z;                              \
        } else                                                                          \
            ReportScriptError_V(string, 0);                                             \
    }

SET_POINT_NATIVE(SetPointToAssemble, g_set_point_to_assemble_name, assembly_points)
SET_POINT_NATIVE(SetPointToGuard, g_set_point_to_guard_name, points_to_guard)
SET_POINT_NATIVE(SetPointToQuarter, g_set_point_to_quarter_name, quarter_points)
SET_POINT_NATIVE(SetPointToAvoid, g_set_point_to_avoid_name, points_to_avoid)

extern "C" void __stdcall native_clear_buildings_to_attack(PlayerPart *player)
{
    if (player)
        player->get_ai()->buildings_to_attack.remove_all();
}

extern "C" void __stdcall GetScriptUnit_550(PlayerPart *player, int number, CountedObject *object)
{
    if (player) {
        player->player->set_script_unit(number, object, 0);
        return;
    }
    ReportScriptError_I(g_get_script_unit_name, 0, number);
}

extern "C" const char g_give_all_units_to_name[];  // GiveAllUnitsTo
extern "C" const char g_give_all_buildings_to_name[];  // GiveAllBuildingsTo
extern "C" const char g_give_to_name[];  // GiveTo

// These two overloads only report a missing player
extern "C" void __stdcall GiveAllUnitsTo_546(PlayerPart *player, PlayerPart *other, int a,
                                             int b, int c)
{
    if (!player || !other)
        ReportScriptError_X2(g_give_all_units_to_name, player, SHOWN_ADDRESS(other), a, b, c);
}

extern "C" void __stdcall GiveAllBuildingsTo_544(PlayerPart *player, PlayerPart *other,
                                                 int a, int b, int c)
{
    if (!player || !other)
        ReportScriptError_X2(g_give_all_buildings_to_name, player, SHOWN_ADDRESS(other), a, b, c);
}

// A unit to the other player (CActive::ChangePlayer)
extern "C" void __stdcall GiveTo(PlayerPart *player, PlayerPart *other, CActive *unit)
{
    if (player && other && unit && IS_A(unit, OBJECT_ACTIVE)) {
        unit->ChangePlayer(other, 1);
        return;
    }
    ReportScriptError_XX(g_give_to_name, player, SHOWN_ADDRESS(other), SHOWN_ADDRESS(unit));
}

// As IsPointLocated_531, in layer 0
extern "C" int __stdcall IsPointLocated_530(PlayerPart *player, int x, int y)
{
    if (player) {
        RECT *edges = &player->get_level()->edges;
        POINT pt;
        pt.x = x;
        pt.y = y;
        if (PtInRect(edges, pt))
            return (g_unseen_cells[0][y / 4][x / 4] & player->player->player_bit) == 0;
    }
    ReportScriptError_III(g_is_point_located_name, player, x, y, 0);
    return 0;
}

// A command to each unit with a list in one of the AI's arrays that has
// units in its list (give_command), as Attack and RussianAttack have it inline
static inline void give_to_groups(UnitListArray &groups, UnitCommand *command)
{
    for (int i = 0; i < groups.count; i++)
        if (groups.elements[i]->units.count)
            groups.elements[i]->give_command(command);
}

extern "C" const char g_attack_name[];  // Attack

// The AI's groups sent to a point (a move, type 7)
extern "C" void __stdcall Attack_493(PlayerPart *player, int x, int y, int layer)
{
    if (player) {
        RECT *edges = &player->get_level()->edges;
        POINT pt;
        pt.x = x;
        pt.y = y;
        if (PtInRect(edges, pt) && (layer == 0 || layer == 1)) {
            PartAi *ai = player->get_ai();
            UnitCommand *command = make_command(COMMAND_MOVE);
            command->parameters[0] = (BYTE)x;
            command->parameters[1] = (BYTE)y;
            command->parameters[2] = (BYTE)layer;
            give_to_groups(ai->attack_groups, command);
            give_to_groups(ai->air_attack_groups, command);
            give_to_groups(ai->ship_attack_groups, command);
            release(command);
            return;
        }
    }
    ReportScriptError_III(g_attack_name, player, x, y, layer);
}

// The AI's groups sent to attack an object (type 8)
extern "C" void __stdcall Attack_492(PlayerPart *player, CountedObject *target)
{
    if (player && target) {
        PartAi *ai = player->get_ai();
        UnitCommand *command = make_command(COMMAND_ATTACK);
        command->parameters[0] = 0;
        command->parameters[1] = 0;
        command->parameters[2] = 0;
        hold(command->target_object, target);
        give_to_groups(ai->attack_groups, command);
        give_to_groups(ai->air_attack_groups, command);
        give_to_groups(ai->ship_attack_groups, command);
        release(command);
        return;
    }
    ReportScriptError_X(g_attack_name, player, SHOWN_ADDRESS(target));
}

extern "C" const char g_russian_attack_name[];  // RussianAttack

// As Attack_493, to all six of the AI's arrays
extern "C" void __stdcall RussianAttack_494(PlayerPart *player, int x, int y, int layer)
{
    if (player) {
        RECT *edges = &player->get_level()->edges;
        POINT pt;
        pt.x = x;
        pt.y = y;
        if (PtInRect(edges, pt) && (layer == 0 || layer == 1)) {
            PartAi *ai = player->get_ai();
            UnitCommand *command = make_command(COMMAND_MOVE);
            command->parameters[0] = (BYTE)x;
            command->parameters[1] = (BYTE)y;
            command->parameters[2] = (BYTE)layer;
            give_to_groups(ai->attack_groups, command);
            give_to_groups(ai->air_attack_groups, command);
            give_to_groups(ai->ship_attack_groups, command);
            give_to_groups(ai->defence_groups, command);
            give_to_groups(ai->air_defence_groups, command);
            give_to_groups(ai->ship_defence_groups, command);
            release(command);
            return;
        }
    }
    ReportScriptError_III(g_russian_attack_name, player, x, y, layer);
}

// As Attack_492, to all six
extern "C" void __stdcall RussianAttack_491(PlayerPart *player, CountedObject *target)
{
    if (player && target) {
        PartAi *ai = player->get_ai();
        UnitCommand *command = make_command(COMMAND_ATTACK);
        command->parameters[0] = 0;
        command->parameters[1] = 0;
        command->parameters[2] = 0;
        hold(command->target_object, target);
        give_to_groups(ai->attack_groups, command);
        give_to_groups(ai->air_attack_groups, command);
        give_to_groups(ai->ship_attack_groups, command);
        give_to_groups(ai->defence_groups, command);
        give_to_groups(ai->air_defence_groups, command);
        give_to_groups(ai->ship_defence_groups, command);
        release(command);
        return;
    }
    ReportScriptError_X(g_russian_attack_name, player, SHOWN_ADDRESS(target));
}

// An object made from its names (make_unit_by_names) put at a point through its slot
// 13; returned if its bit 2 at +4 is then set, else 0. As native_make_unit_with_shield, it's an
// equivalent for the reference taken and given back at once.
extern "C" CountedObject *__stdcall native_put_at_tile(PlayerPart *player, int x, int y, int layer,
                                                       const char *script, const char *name,
                                                       const char *first, const char *second,
                                                       const char *on_first, const char *on_second)
{
    MapObject *object =
        static_cast<MapObject *>(make_unit_by_names(player, script, name, first, second, on_first,
            on_second, -1));
    if (!object)
        return 0;
    object->references++;
    release(object);
    object->put_at_tile(x, y, layer, 0, 1);
    if (object->flags & 4) {
        release(object);
        return object;
    }
    release(object);
    return 0;
}

extern "C" int __stdcall native_can_give_units(PlayerPart *player)
{
    if (player && player->player)
        return player->player->can_give_units;
    return 0;
}

extern "C" int __stdcall native_can_give_money(PlayerPart *player)
{
    if (player && player->player)
        return player->player->can_give_money;
    return 0;
}

// The first person among the players: the money it sent to the orbit, or 0
extern "C" int __stdcall native_money_sent_to_orbit()
{
    for (int i = 0; i < 16; i++) {
        Player *player = g_players[i];
        if (player && player->control == PLAYER_PERSON)
            return player->money_sent_to_orbit;
    }
    return 0;
}

// Whether the other player is among this one's neutrals, or its enemies
extern "C" int __stdcall IsNeutral(PlayerPart *player, PlayerPart *other)
{
    if (player && other)
        return player->player->neutrals & other->player->player_bit;
    return 0;
}

extern "C" int __stdcall IsEnemy(PlayerPart *player, PlayerPart *other)
{
    if (player && other)
        return player->player->enemies & other->player->player_bit;
    return 0;
}

// The AI's chosen player's part in the same level, if its AI has feature
// bit 0; else 0
extern "C" PlayerPart *__stdcall native_chosen_enemy_part(PlayerPart *player)
{
    if (player) {
        PartAi *ai = player->get_ai();
        if (ai->chosen_enemy >= 0) {
            Level *level = player->get_level();
            Player *chosen = g_players[ai->chosen_enemy];
            if (chosen) {
                int index;
                for (index = 0; index < 4; index++)
                    if (g_levels[index] == level)
                        goto found;
                index = -1;
            found:
                PlayerPart *part = chosen->part_in(index);
                if (part && part->get_ai()->features & 1)
                    return part;
            }
        }
    }
    return 0;
}

// An object the AI is to attack, held
extern "C" void __stdcall native_add_building_to_attack(PlayerPart *player, CountedObject *object)
{
    if (player && object) {
        CountedObjectArray *objects = &player->get_ai()->buildings_to_attack;
        int index = objects->count;
        objects->set_size(index + 1);
        hold(objects->elements[index], object);
    }
}

// --- the later ones ---------------------------------------------------------

// GetScriptUnit_550 with the player's part's last argument given
extern "C" void __stdcall native_set_script_unit(PlayerPart *player, int number, CountedObject *object,
                                                 int may_be_off_map)
{
    if (player) {
        player->player->set_script_unit(number, object, may_be_off_map);
        return;
    }
    ReportScriptError_I(g_get_script_unit_name, 0, number);
}

extern "C" const char g_get_side_colour_name[]; // GetSideColor
extern "C" const char g_set_side_colour_name[]; // SetSideColor
extern "C" const char g_enable_command_name[]; // EnableCommand
extern "C" const char g_is_command_enabled_name[]; // IsCommandEnabled
extern "C" const char g_is_command_disabled_name[]; // IsCommandDisabled
extern "C" const char g_set_building_type_recycle_percent_name[]; // SetBuildingTypeRecyclePercent
extern "C" const char g_get_building_type_recycle_percent_name[]; // GetBuildingTypeRecyclePercent
extern "C" const char g_set_default_units_recycle_percent_name[]; // SetDefaultUnitsRecyclePercent
extern "C" const char g_get_default_units_recycle_percent_name[]; // GetDefaultUnitsRecyclePercent
extern "C" const char g_add_unit_to_special_tab_name[]; // AddUnitToSpecialTab

extern "C" int __stdcall GetSideColor(PlayerPart *player)
{
    if (player)
        return player->player->colour;
    ReportScriptError_V(g_get_side_colour_name, 0);
    return 0;
}

extern "C" void __stdcall SetSideColor(PlayerPart *player, int color)
{
    if (player) {
        if (color >= 0 && color < 16)
            player->player->colour = color;
        return;
    }
    ReportScriptError_V(g_set_side_colour_name, 0);
}

extern "C" void __stdcall EnableCommand(PlayerPart *player, int type, int enabled)
{
    if (player) {
        player->enable_command_type(type, enabled);
        return;
    }
    ReportScriptError_II(g_enable_command_name, 0, type, enabled);
}

extern "C" int __stdcall IsCommandEnabled(PlayerPart *player, int type)
{
    if (player)
        return player->is_command_enabled(type);
    ReportScriptError_I(g_is_command_enabled_name, 0, type);
    return 0;
}

extern "C" int __stdcall IsCommandDisabled(PlayerPart *player, int type)
{
    if (player)
        return player->is_command_disabled(type);
    ReportScriptError_I(g_is_command_disabled_name, 0, type);
    return 0;
}

extern "C" void __stdcall SetBuildingTypeRecyclePercent(PlayerPart *player, int type,
                                                        int percent)
{
    if (player) {
        player->set_building_type_recycle_percent(type, percent);
        return;
    }
    ReportScriptError_II(g_set_building_type_recycle_percent_name, 0, type, percent);
}

extern "C" int __stdcall GetBuildingTypeRecyclePercent(PlayerPart *player, int type)
{
    if (player)
        return player->get_building_type_recycle_percent(type);
    ReportScriptError_I(g_get_building_type_recycle_percent_name, 0, type);
    return 0;
}

extern "C" void __stdcall SetDefaultUnitsRecyclePercent(PlayerPart *player, int percent)
{
    if (player) {
        player->set_unit_recycle_percent(percent);
        return;
    }
    ReportScriptError_I(g_set_default_units_recycle_percent_name, 0, percent);
}

extern "C" int __stdcall GetDefaultUnitsRecyclePercent(PlayerPart *player)
{
    if (player)
        return player->get_unit_recycle_percent();
    ReportScriptError_V(g_get_default_units_recycle_percent_name, 0);
    return 0;
}

// Only for a unit of the player's own
extern "C" void __stdcall AddUnitToSpecialTab(PlayerPart *player, CountedObject *unit, int added,
                                              int place)
{
    if (player && unit && IS_A(unit, OBJECT_ACTIVE)
        && static_cast<MapObject *>(unit)->player_part()->player->player_bit
            == player->player->player_bit) {
        player->player->change_special_tab(unit, added, place);
        return;
    }
    ReportScriptError_X(g_add_unit_to_special_tab_name, player, SHOWN_ADDRESS(unit));
}

extern "C" void __stdcall native_set_starting_place_distance(PlayerPart *player, int value)
{
    if (player && value >= 0)
        player->starting_place_distance = value;
}

extern "C" int __stdcall native_starting_place_distance(PlayerPart *player)
{
    if (player)
        return player->starting_place_distance;
    return 0;
}
