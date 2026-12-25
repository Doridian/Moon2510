// The game's own commands and variables of the console (src/console.h): what a
// player types to cheat, to try the weather, or to set a rate.
//
// Each is added by a function of its own as the program starts (REGISTER):
// that puts its name and the function that does it into the console's table,
// and notes whether that worked. Lost Souls has other names for the cheats,
// which aren't to be read in its file (add_cheat_commands).
//
// Most do nothing until the cheats are allowed, which is a command too, and
// never while g_game_state is 2: see allowed(). Commands that take one number
// get it as an int; those with more read them from the rest of the line.
#include <windows.h>
#include <stdio.h>
#include <math.h>
#include "player.h"
#include "levels.h"
#include "mapview.h"
#include "game.h"
#include "view.h"
#include "array.h"
#include "string.h"
#include "console.h"
#include "building.h"
#include "lists.h"
#include "objects.h"
#include "production.h"
#include "params.h"
#include "spans.h"
#include "messages.h"
#include "objectkind.h"
#include "buildingkind.h"

// --- the registrations ------------------------------------------------------

// function adds the command name, whose work handler does, and done says whether
// it's there. record is the kind of command, by what handler takes and returns
// (Command, src/console.h)
#define REGISTER(function, done, record, name, handler)                         \
    extern "C" int done;                                                        \
    extern "C" const char name[];                                               \
    extern "C" void function()                                                  \
    {                                                                           \
        done = Command().record(name, handler)->add();                          \
    }

extern "C" void __stdcall init_timer_command();
extern "C" void __stdcall artefact_respawn_divide_command(int divisor);
extern "C" int __stdcall editor_check_sub_buildings_command();
extern "C" int __stdcall allow_cheats_command();
extern "C" int __stdcall create_from_text_command(const char *text);
extern "C" int __stdcall create_iff_command(const char *text);
extern "C" int __stdcall restore_selected_command();
extern "C" int __stdcall lay_mines_here_command();
extern "C" int __stdcall switch_to_player_command(int value);
extern "C" int __stdcall money_iff_command(const char *text);
extern "C" int __stdcall give_own_money_command(int value);
extern "C" int __stdcall weather_addrain_command(const char *text);
extern "C" int __stdcall weather_addsnow_command(const char *text);
extern "C" int __stdcall weather_addstorm_command(const char *text);
extern "C" int __stdcall weather_addrainstorm_command(const char *text);
extern "C" int __stdcall weather_addmeteorrain_command(const char *text);
extern "C" int __stdcall weather_addwind_command(const char *text);
extern "C" int __stdcall weather_removecloud_command(const char *text);
extern "C" int __stdcall world_set_wind_command(const char *text);
extern "C" int __stdcall world_add_wind_command(const char *text);
extern "C" int __stdcall world_create_meteor_command(const char *text);
extern "C" int __stdcall enable_research_command(const char *text);
extern "C" int __stdcall enable_building_command(const char *text);
extern "C" int __stdcall enable_units_limit_command(const char *text);
extern "C" int __stdcall units_limit_command(const char *text);
extern "C" int __stdcall instant_research_command(int value);
extern "C" int __stdcall instant_human_research_command(int value);
extern "C" int __stdcall kill_others_here_command();
extern "C" int __stdcall kill_all_here_command();
extern "C" int __stdcall destroy_selected_command();
extern "C" int __stdcall destroy_shown_enemies_command();
extern "C" int __stdcall damage_others_here_command();
extern "C" int __stdcall show_area_here_command();
extern "C" int __stdcall meteors_here_command();
extern "C" int __stdcall show_whole_layer_command();
extern "C" int __stdcall hide_area_here_command();
extern "C" int __stdcall faster_research_command();
extern "C" int __stdcall cheaper_research_command();
extern "C" int __stdcall show_unseen_objects_command();
extern "C" void __stdcall quit_command();
extern "C" void __stdcall play_music_command(int value);
extern "C" void __stdcall set_map_upside_down(int up);

REGISTER(add_i_wanna_cheat_command, g_i_wanna_cheat_added, add_int_function, g_i_wanna_cheat_name,
         allow_cheats_command)
REGISTER(add_one_more_please_command, g_one_more_please_added, set_int_text_function, g_one_more_please_name,
         create_from_text_command)
REGISTER(add_x_mas_pack_command, g_x_mas_pack_added, add_int_function, g_x_mas_pack_name,
         restore_selected_command)
REGISTER(add_fireworks_command, g_fireworks_added, add_int_function, g_fireworks_name, lay_mines_here_command)
REGISTER(add_i_love_this_game_command, g_i_love_this_game_added, set_int_int_function,
         g_i_love_this_game_name, give_own_money_command)
REGISTER(add_i_hate_limits_command, g_i_hate_limits_added, set_int_text_function, g_i_hate_limits_name,
         units_limit_command)
REGISTER(add_einstein_command, g_einstein_added, set_int_int_function, g_einstein_name,
         instant_research_command)
REGISTER(add_help_me_please_command, g_help_me_please_added, set_int_int_function, g_help_me_please_name,
         instant_human_research_command)
REGISTER(add_time_is_relative_command, g_time_is_relative_added, add_int_function, g_time_is_relative_name,
         faster_research_command)
REGISTER(add_dirt_cheap_research_command, g_dirt_cheap_research_added, add_int_function,
         g_dirt_cheap_research_name, cheaper_research_command)
REGISTER(add_the_hammer_of_thor_command, g_the_hammer_of_thor_added, add_int_function,
         g_the_hammer_of_thor_name, kill_others_here_command)
REGISTER(add_massacre_command, g_massacre_added, add_int_function, g_massacre_name, kill_all_here_command)
REGISTER(add_see_you_next_life_command, g_see_you_next_life_added, add_int_function, g_see_you_next_life_name,
         destroy_selected_command)
REGISTER(add_hasta_la_vista_amigos_command, g_hasta_la_vista_amigos_added, add_int_function,
         g_hasta_la_vista_amigos_name, destroy_shown_enemies_command)
REGISTER(add_bad_time_bad_place_command, g_bad_time_bad_place_added, add_int_function,
         g_bad_time_bad_place_name, damage_others_here_command)
REGISTER(add_eagle_eye_command, g_eagle_eye_added, add_int_function, g_eagle_eye_name, show_area_here_command)
REGISTER(add_let_be_darkness_command, g_let_be_darkness_added, add_int_function, g_let_be_darkness_name,
         hide_area_here_command)
REGISTER(add_no_one_hides_command, g_no_one_hides_added, add_int_function, g_no_one_hides_name,
         show_unseen_objects_command)
REGISTER(add_no_more_secrets_command, g_no_more_secrets_added, add_int_function, g_no_more_secrets_name,
         show_whole_layer_command)
REGISTER(add_armageddon_command, g_armageddon_added, add_int_function, g_armageddon_name,
         meteors_here_command)
REGISTER(add_init_timer_command, g_init_timer_added, set_function, g_init_timer_name, init_timer_command)
REGISTER(add_editor_check_sub_buildings_command, g_editor_check_sub_buildings_added, add_int_function,
         g_editor_check_sub_buildings_name, editor_check_sub_buildings_command)
REGISTER(add_switch_to_player_command, g_switch_to_player_added, set_int_int_function,
         g_switch_to_player_name, switch_to_player_command)
REGISTER(add_ai_local_command, g_ai_local_added, set_int_int_function, g_ai_local_name,
         switch_to_player_command)
REGISTER(add_create_iff_command, g_create_iff_added, set_int_text_function, g_create_iff_name,
         create_iff_command)
REGISTER(add_money_iff_command, g_money_iff_added, set_int_text_function, g_money_iff_name, money_iff_command)
REGISTER(add_weather_addrain_command, g_weather_addrain_added, set_int_text_function, g_weather_addrain_name,
         weather_addrain_command)
REGISTER(add_weather_addsnow_command, g_weather_addsnow_added, set_int_text_function, g_weather_addsnow_name,
         weather_addsnow_command)
REGISTER(add_weather_addstorm_command, g_weather_addstorm_added, set_int_text_function,
         g_weather_addstorm_name, weather_addstorm_command)
REGISTER(add_weather_addrainstorm_command, g_weather_addrainstorm_added, set_int_text_function,
         g_weather_addrainstorm_name, weather_addrainstorm_command)
REGISTER(add_weather_addmeteorrain_command, g_weather_addmeteorrain_added, set_int_text_function,
         g_weather_addmeteorrain_name, weather_addmeteorrain_command)
REGISTER(add_weather_addwind_command, g_weather_addwind_added, set_int_text_function, g_weather_addwind_name,
         weather_addwind_command)
REGISTER(add_weather_removecloud_command, g_weather_removecloud_added, set_int_text_function,
         g_weather_removecloud_name, weather_removecloud_command)
REGISTER(add_world_set_wind_command, g_world_set_wind_added, set_int_text_function, g_world_set_wind_name,
         world_set_wind_command)
REGISTER(add_world_add_wind_command, g_world_add_wind_added, set_int_text_function, g_world_add_wind_name,
         world_add_wind_command)
REGISTER(add_world_create_meteor_command, g_world_create_meteor_added, set_int_text_function,
         g_world_create_meteor_name, world_create_meteor_command)
REGISTER(add_enable_research_command, g_enable_research_added, set_int_text_function, g_enable_research_name,
         enable_research_command)
REGISTER(add_enable_building_command, g_enable_building_added, set_int_text_function, g_enable_building_name,
         enable_building_command)
REGISTER(add_enable_units_limit_command, g_enable_units_limit_added, set_int_text_function,
         g_enable_units_limit_name, enable_units_limit_command)
REGISTER(add_create_command, g_create_added, set_int_text_function, g_create_name, create_from_text_command)
REGISTER(add_artefact_respawn_divide_command, g_artefact_respawn_divide_added, set_int_function,
         g_artefact_respawn_divide_name, artefact_respawn_divide_command)
REGISTER(add_play_music_command, g_play_music_added, set_int_function, g_play_music_name, play_music_command)
REGISTER(add_quit_command, g_quit_added, set_function, g_quit_name, quit_command)

// Three kept between 0 and 160
#define REGISTER_RATE(function, done, record, name, handler)                    \
    extern "C" int done;                                                        \
    extern "C" const char name[];                                               \
    extern "C" void function()                                                  \
    {                                                                           \
        done = Command().record(name, handler)                                  \
                   ->limits(0, 160)->add();                       \
    }

extern "C" void __stdcall set_tick_rate(int rate);
extern "C" int __stdcall graph_rate_command(int);
extern "C" int __stdcall graph_min_rate_command(int);
REGISTER_RATE(add_game_rate_command, g_game_rate_added, set_unsigned_function, g_game_rate_name,
              (void (__stdcall *)(unsigned))set_tick_rate)
REGISTER_RATE(add_graph_rate_command, g_graph_rate_added, set_int_int_function, g_graph_rate_name,
              graph_rate_command)
REGISTER_RATE(add_graph_min_rate_command, g_graph_min_rate_added, set_int_int_function, g_graph_min_rate_name,
              graph_min_rate_command)

// Two variables, the second only if the first was taken
extern "C" int g_resource_variables_added;
extern "C" int g_resource_load;
extern "C" int g_money_per_load;
extern "C" const char g_resources_per_container_name[];
extern "C" const char g_money_per_container_name[];
extern "C" void add_resource_variables()
{
    g_resource_variables_added = Command().add_int(g_resources_per_container_name, g_resource_load)->add()
                   && Command().add_int(g_money_per_container_name, g_money_per_load)->add();
}

// And the map view's bits, 0 at least, with a variable
extern "C" int g_world_map_settings_added;
extern "C" int g_private_info_type;
extern "C" const char g_world_map_flags_name[];
extern "C" const char g_private_info_type_name[];
extern "C" int __stdcall set_level_map_bits(int bits);
extern "C" void add_world_map_settings()
{
    g_world_map_settings_added = Command().set_int_int_function(g_world_map_flags_name, set_level_map_bits)
                       ->set_default(-1)->add()
                   && Command().add_int(g_private_info_type_name, g_private_info_type)->add();
}

// What the hint to ask for the cheats does: the map drawn upside down
extern "C" int __stdcall turn_map_over_command()
{
    set_map_upside_down(1);
    return 1;
}

// The commands that cheat, which WinMain registers: their names are hidden
// in the program, each letter raised by 17 and 7 more for each before it
#define HIDDEN(letter, place) (char)((letter) + 0x11 + 7 * (place))

extern "C" char g_shown_command_name[260];  // a name as it's registered

static __forceinline char *shown(char *hidden)
{
    char *to = g_shown_command_name;
    char raised = 0x11;
    do {
        *to++ = *hidden++ - raised;
        raised += 7;
    } while (*hidden);
    *to = 0;
    return g_shown_command_name;
}

#define CHEAT(hidden, record, handler)                                          \
    shown(hidden);                                                              \
    Command().record(g_shown_command_name, handler)->add();

extern "C" void add_cheat_commands()
{
    char name_0[] = {HIDDEN('c', 0), HIDDEN('h', 1), HIDDEN('e', 2), HIDDEN('a', 3), HIDDEN('t', 4),
        HIDDEN('e', 5), HIDDEN('r', 6), 0};
    char name_1[] = {HIDDEN('I', 0), HIDDEN('_', 1), HIDDEN('w', 2), HIDDEN('a', 3), HIDDEN('n', 4),
        HIDDEN('n', 5), HIDDEN('a', 6), HIDDEN('_', 7), HIDDEN('c', 8), HIDDEN('h', 9),
        HIDDEN('e', 10), HIDDEN('a', 11), HIDDEN('t', 12), 0};
    char name_2[] = {HIDDEN('N', 0), HIDDEN('e', 1), HIDDEN('w', 2), HIDDEN('O', 3), HIDDEN('n', 4),
        HIDDEN('e', 5), 0};
    char name_3[] = {HIDDEN('I', 0), HIDDEN('D', 1), HIDDEN('K', 2), HIDDEN('F', 3), HIDDEN('A', 4),
        0};
    char name_4[] = {HIDDEN('H', 0), HIDDEN('o', 1), HIDDEN('t', 2), HIDDEN('G', 3), HIDDEN('r', 4),
        HIDDEN('o', 5), HIDDEN('u', 6), HIDDEN('n', 7), HIDDEN('d', 8), 0};
    char name_5[] = {HIDDEN('M', 0), HIDDEN('o', 1), HIDDEN('n', 2), HIDDEN('e', 3), HIDDEN('y', 4),
        HIDDEN('F', 5), HIDDEN('o', 6), HIDDEN('r', 7), HIDDEN('N', 8), HIDDEN('o', 9),
        HIDDEN('t', 10), HIDDEN('h', 11), HIDDEN('i', 12), HIDDEN('n', 13), HIDDEN('g', 14), 0};
    char name_6[] = {HIDDEN('L', 0), HIDDEN('i', 1), HIDDEN('m', 2), HIDDEN('i', 3), HIDDEN('t', 4),
        HIDDEN('_', 5), HIDDEN('u', 6), HIDDEN('p', 7), 0};
    char name_7[] = {HIDDEN('N', 0), HIDDEN('o', 1), HIDDEN('b', 2), HIDDEN('e', 3), HIDDEN('l', 4),
        HIDDEN('P', 5), HIDDEN('r', 6), HIDDEN('i', 7), HIDDEN('z', 8), HIDDEN('e', 9), 0};
    char name_8[] = {HIDDEN('M', 0), HIDDEN('y', 1), HIDDEN('B', 2), HIDDEN('r', 3), HIDDEN('a', 4),
        HIDDEN('i', 5), HIDDEN('n', 6), HIDDEN('I', 7), HIDDEN('s', 8), HIDDEN('F', 9),
        HIDDEN('a', 10), HIDDEN('s', 11), HIDDEN('t', 12), HIDDEN('e', 13), HIDDEN('r', 14), 0};
    char name_9[] = {HIDDEN('U', 0), HIDDEN('l', 1), HIDDEN('t', 2), HIDDEN('r', 3), HIDDEN('a', 4),
        HIDDEN('S', 5), HIDDEN('c', 6), HIDDEN('i', 7), HIDDEN('e', 8), HIDDEN('n', 9),
        HIDDEN('c', 10), HIDDEN('e', 11), 0};
    char name_10[] = {HIDDEN('S', 0), HIDDEN('c', 1), HIDDEN('i', 2), HIDDEN('e', 3),
        HIDDEN('n', 4), HIDDEN('c', 5), HIDDEN('e', 6), HIDDEN('F', 7), HIDDEN('o', 8),
        HIDDEN('r', 9), HIDDEN('N', 10), HIDDEN('o', 11), HIDDEN('t', 12), HIDDEN('h', 13),
        HIDDEN('i', 14), HIDDEN('n', 15), HIDDEN('g', 16), 0};
    char name_11[] = {HIDDEN('J', 0), HIDDEN('u', 1), HIDDEN('d', 2), HIDDEN('g', 3),
        HIDDEN('e', 4), HIDDEN('m', 5), HIDDEN('e', 6), HIDDEN('n', 7), HIDDEN('t', 8),
        HIDDEN('D', 9), HIDDEN('a', 10), HIDDEN('y', 11), 0};
    char name_12[] = {HIDDEN('S', 0), HIDDEN('m', 1), HIDDEN('a', 2), HIDDEN('s', 3),
        HIDDEN('h', 4), 0};
    char name_13[] = {HIDDEN('G', 0), HIDDEN('o', 1), HIDDEN('H', 2), HIDDEN('o', 3),
        HIDDEN('m', 4), HIDDEN('e', 5), HIDDEN('!', 6), 0};
    char name_14[] = {HIDDEN('B', 0), HIDDEN('y', 1), HIDDEN('e', 2), HIDDEN('B', 3),
        HIDDEN('y', 4), HIDDEN('e', 5), 0};
    char name_15[] = {HIDDEN('T', 0), HIDDEN('r', 1), HIDDEN('o', 2), HIDDEN('m', 3),
        HIDDEN('a', 4), HIDDEN('v', 5), HIDDEN('i', 6), HIDDEN('l', 7), HIDDEN('l', 8),
        HIDDEN('e', 9), 0};
    char name_16[] = {HIDDEN('M', 0), HIDDEN('o', 1), HIDDEN('o', 2), HIDDEN('n', 3),
        HIDDEN('l', 4), HIDDEN('i', 5), HIDDEN('g', 6), HIDDEN('h', 7), HIDDEN('t', 8), 0};
    char name_17[] = {HIDDEN('H', 0), HIDDEN('i', 1), HIDDEN('d', 2), HIDDEN('e', 3), 0};
    char name_18[] = {HIDDEN('H', 0), HIDDEN('e', 1), HIDDEN('r', 2), HIDDEN('e', 3),
        HIDDEN('Y', 4), HIDDEN('o', 5), HIDDEN('u', 6), HIDDEN('A', 7), HIDDEN('r', 8),
        HIDDEN('e', 9), HIDDEN('!', 10), 0};
    char name_19[] = {HIDDEN('B', 0), HIDDEN('e', 1), HIDDEN('a', 2), HIDDEN('u', 3),
        HIDDEN('t', 4), HIDDEN('i', 5), HIDDEN('f', 6), HIDDEN('u', 7), HIDDEN('l', 8),
        HIDDEN('M', 9), HIDDEN('o', 10), HIDDEN('o', 11), HIDDEN('n', 12), 0};
    char name_20[] = {HIDDEN('S', 0), HIDDEN('h', 1), HIDDEN('o', 2), HIDDEN('w', 3),
        HIDDEN('e', 4), HIDDEN('r', 5), 0};

    CHEAT(name_0, add_int_function, allow_cheats_command)
    CHEAT(name_1, add_int_function, turn_map_over_command)
    CHEAT(name_2, set_int_text_function, create_from_text_command)
    CHEAT(name_3, add_int_function, restore_selected_command)
    CHEAT(name_4, add_int_function, lay_mines_here_command)
    CHEAT(name_5, set_int_int_function, give_own_money_command)
    CHEAT(name_6, set_int_text_function, units_limit_command)
    CHEAT(name_7, set_int_int_function, instant_research_command)
    CHEAT(name_8, set_int_int_function, instant_human_research_command)
    CHEAT(name_9, add_int_function, faster_research_command)
    CHEAT(name_10, add_int_function, cheaper_research_command)
    CHEAT(name_11, add_int_function, kill_others_here_command)
    CHEAT(name_12, add_int_function, kill_all_here_command)
    CHEAT(name_13, add_int_function, destroy_selected_command)
    CHEAT(name_14, add_int_function, destroy_shown_enemies_command)
    CHEAT(name_15, add_int_function, damage_others_here_command)
    CHEAT(name_16, add_int_function, show_area_here_command)
    CHEAT(name_17, add_int_function, hide_area_here_command)
    CHEAT(name_18, add_int_function, show_unseen_objects_command)
    CHEAT(name_19, add_int_function, show_whole_layer_command)
    CHEAT(name_20, add_int_function, meteors_here_command)
}

// --- what they do -----------------------------------------------------------

extern "C" int g_game_state;            // the game's state (src/gamestate.h)
extern "C" int g_cheats_allowed;        // whether the cheats are allowed

// Whether a cheat may do anything
static __forceinline bool allowed()
{
    return g_game_state != 2 && g_cheats_allowed && g_interface;
}

extern "C" int g_greatest_frame_rate;   // frames a second, at most
extern "C" int g_least_frame_rate;      // and at least
extern "C" int g_ticks_a_second;
extern "C" void __stdcall set_tick_rate(int rate);
extern "C" void __stdcall set_frame_rates(int greatest, int least);

extern "C" void __stdcall init_timer_command()
{
    set_tick_rate(g_ticks_a_second);
}

extern "C" int __stdcall graph_rate_command(int greatest)
{
    set_frame_rates(greatest, g_least_frame_rate);
    return 1;
}

extern "C" int __stdcall graph_min_rate_command(int least)
{
    set_frame_rates(g_greatest_frame_rate, least);
    return 1;
}

extern "C" int g_artefact_respawn_divide;  // what the time until an artefact is back is divided by

extern "C" void __stdcall artefact_respawn_divide_command(int divisor)
{
    if (divisor == 0)
        divisor = 1;
    g_artefact_respawn_divide = divisor;
}

extern "C" GameInterface *get_game_interface()
{
    return g_interface;
}

extern "C" int __stdcall allow_cheats_command()
{
    g_cheats_allowed = 1;
    return 1;
}

// What the commands changed set back, as a game starts or ends
extern "C" int g_fog_mode;
extern "C" int g_research_is_instant;   // research is done at once (src/research.cpp),
extern "C" int g_human_research_is_instant;  // or only that of players of control 1
extern "C" int g_research_divisor;      // what the time research takes is divided by,
extern "C" int g_research_cost_divisor;  // and what it costs
extern "C" int g_draws_unseen_objects;  // what the player doesn't see is drawn too
extern "C" int g_private_info_type;
extern "C" int g_shows_reached_heights;  // the heights to stand on are shown (src/terrain.cpp)

extern "C" void __stdcall set_map_upside_down(int up);  // src/camera.cpp

extern "C" void undo_cheats()
{
    g_cheats_allowed = 0;
    g_research_is_instant = 0;
    g_human_research_is_instant = 0;
    g_research_divisor = 1;
    g_research_cost_divisor = 1;
    if (g_fog_mode == 0)
        g_fog_mode = 1;
    g_draws_unseen_objects = 0;
    g_private_info_type = 0;
    g_shows_reached_heights = 0;
    set_map_upside_down(0);
}

extern "C" int __stdcall make_object_command(const char *text);

extern "C" int __stdcall create_from_text_command(const char *text)
{
    if (allowed()) {
        return make_object_command(text);
    }
    return 0;
}

// --- the views (src/view.h) -------------------------------------------------

// A view by its index, -1 for the current one, or 0
static __forceinline View *view_of(int index)
{
    if (index == -1) {
        if (g_view_index < 0 || g_view_index > 2)
            return 0;
    } else if (index >= 0) {
        return g_views[index];
    }
    return g_views[g_view_index];
}

extern "C" View *__stdcall get_view(int index)
{
    return view_of(index);
}

Camera *View::get_camera(int index)
{
    if (index < 0)
        index = camera_index;
    return cameras[index];
}

// A camera's record, of a view's current camera
static __forceinline CameraRecord *camera(View *view)
{
    return &g_camera_records.elements[view->cameras[view->camera_index]->record_index];
}

// Whether a view's camera looks at the surface; -1 for the current view
extern "C" int __stdcall is_camera_on_surface(int index)
{
    if (index < -1 || index >= 3 || !view_of(index))
        return 0;
    return camera(view_of(index))->layer == 0;
}

// --- the game ---------------------------------------------------------------

// The game's own player shown as another's part in the view's level, and
// the interface told

extern "C" int __stdcall switch_to_player_command(int number)
{
    if (allowed() && number >= 0 && number <= 15) {
        Player *player = g_players[number];
        if (player) {
            int index = camera(view_of(-1))->level_index;
            PlayerPart *part = player->part_in(index);
            if (part) {
                g_interface->select_alone(0);
                g_interface->show_part(part);
                if (g_shown_player)
                    forget_map_player(g_shown_player);
                set_map_player(player);
                redraw_map_area(-1, -1, -1, -1, -1, 1);
                return 1;
            }
        }
    }
    return 0;
}

// Money, to a player by number and to the game's own
extern "C" const char g_money_iff_format[];

extern "C" int __stdcall money_iff_command(const char *text)
{
    if (allowed()) {
        int amount;
        int number;
        if (sscanf(text, g_money_iff_format, &amount, &number) == 2 && number >= 0 && number <= 15) {
            Player *player = g_players[number];
            if (player) {
                PlayerPart *part = player->part_in(level_index(g_current_level));
                if (part) {
                    part->receive_money(amount, 1);
                    return 1;
                }
            }
        }
    }
    return 0;
}

extern "C" int __stdcall give_own_money_command(int amount)
{
    if (allowed()) {
        g_interface->get_part()->receive_money(amount, 1);
        return 1;
    }
    return 0;
}

// --- the weather ------------------------------------------------------------

// The same as the scripts can do (src/natives_mission.cpp; src/weather.cpp has
// what the numbers mean): where, how far round it, how many ticks it grows,
// stays and fades, and how strong it is, of 10

// How the numbers are written in a line

extern "C" const char g_seven_numbers_format[];
extern "C" const char g_eight_numbers_format[];
extern "C" const char g_nine_numbers_format[];
extern "C" const char g_ten_numbers_format[];
extern "C" const char g_five_numbers_format[];
extern "C" const char g_number_pair_format[];
extern "C" const char g_meteor_format[];
extern "C" const char g_name_and_number_format[];
extern "C" const char g_enable_building_format[];
extern "C" const char g_number_format[];

extern "C" int __stdcall weather_addrain_command(const char *text)
{
    if (allowed()) {
        int x, y, radius, grow, stay, fade, strength;
        if (sscanf(text, g_seven_numbers_format, &x, &y, &radius, &grow, &stay, &fade, &strength) == 7) {
            g_current_level->add_rain(x, y, radius, grow, stay, fade, strength);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall weather_addsnow_command(const char *text)
{
    if (allowed()) {
        int x, y, radius, grow, stay, fade, strength;
        if (sscanf(text, g_seven_numbers_format, &x, &y, &radius, &grow, &stay, &fade, &strength) == 7) {
            g_current_level->add_snow(x, y, radius, grow, stay, fade, strength);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall weather_addstorm_command(const char *text)
{
    if (allowed()) {
        int x, y, radius, grow, stay, fade, strength, second;
        if (sscanf(text, g_eight_numbers_format, &x, &y, &radius, &grow, &stay, &fade, &strength,
                   &second) == 8) {
            g_current_level->add_storm_without_rain(x, y, radius, grow, stay, fade, strength, second);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall weather_addrainstorm_command(const char *text)
{
    if (allowed()) {
        int x, y, radius, grow, stay, fade, rain, strength, second;
        if (sscanf(text, g_nine_numbers_format, &x, &y, &radius, &grow, &stay, &fade, &rain, &strength,
                   &second) == 9) {
            g_current_level->add_rain_storm(x, y, radius, grow, stay, fade, rain, strength, second);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall weather_addmeteorrain_command(const char *text)
{
    if (allowed()) {
        int x, y, radius, grow, stay, fade, strength, second, direction, angle;
        if (sscanf(text, g_ten_numbers_format, &x, &y, &radius, &grow, &stay, &fade, &strength, &second,
                   &direction, &angle) == 10) {
            g_current_level->add_meteor_rain(x, y, radius, grow, stay, fade, strength, second,
                                             direction, angle);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall weather_addwind_command(const char *text)
{
    if (allowed()) {
        int grow, stay, fade, strength, direction;
        if (sscanf(text, g_five_numbers_format, &grow, &stay, &fade, &strength, &direction) == 5) {
            g_current_level->add_wind(grow, stay, fade, strength, direction);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall weather_removecloud_command(const char *text)
{
    if (allowed()) {
        int x, y;
        if (sscanf(text, g_number_pair_format, &x, &y) == 2) {
            g_current_level->fade_longest_at(x, y);
            return 1;
        }
    }
    return 0;
}

// The wind set, and changed from what it was
extern "C" int __stdcall world_set_wind_command(const char *text)
{
    if (allowed()) {
        int x, y;
        if (sscanf(text, g_number_pair_format, &x, &y) == 2) {
            g_current_level->set_wind(x, y);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall world_add_wind_command(const char *text)
{
    if (allowed()) {
        int x, y;
        if (sscanf(text, g_number_pair_format, &x, &y) == 2) {
            g_current_level->change_wind(x, y);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall world_create_meteor_command(const char *text)
{
    if (allowed()) {
        int x, y, strength;
        if (sscanf(text, g_meteor_format, &x, &y, &strength) == 3) {
            g_current_level->drop_meteor(x, y, strength);
            return 1;
        }
    }
    return 0;
}

// --- the player -------------------------------------------------------------

extern "C" int __stdcall enable_research_command(const char *text)
{
    if (allowed()) {
        char name[256];
        int enabled;
        if (sscanf(text, g_name_and_number_format, name, &enabled) == 2) {
            PlayerPart *part = g_interface->get_part();
            part->player->enable_research(name, enabled);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall enable_building_command(const char *text)
{
    if (allowed()) {
        int level;
        char name[256];
        int enabled;
        if (sscanf(text, g_enable_building_format, &level, name, &enabled) == 3) {
            PlayerPart *part = g_interface->get_part();
            part->player->enable_building(level, name, enabled);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall enable_units_limit_command(const char *text)
{
    if (allowed()) {
        int enabled;
        if (sscanf(text, g_number_format, &enabled) == 1) {
            PlayerPart *part = g_interface->get_part();
            part->player->set_has_units_limit(enabled);
            return 1;
        }
    }
    return 0;
}

// How many military units the player may have, where that's limited
extern "C" int __stdcall units_limit_command(const char *text)
{
    if (allowed()) {
        int limit;
        if (sscanf(text, g_number_format, &limit) == 1) {
            PlayerPart *part = g_interface->get_part();
            part->player->set_units_limit(limit);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall instant_research_command(int is_instant)
{
    if (allowed()) {
        g_research_is_instant = is_instant;
        return 1;
    }
    return 0;
}

extern "C" int __stdcall instant_human_research_command(int is_instant)
{
    if (allowed()) {
        g_human_research_is_instant = is_instant;
        return 1;
    }
    return 0;
}

extern "C" int __stdcall faster_research_command()
{
    if (allowed()) {
        g_research_divisor = 10;
        return 1;
    }
    return 0;
}

extern "C" int __stdcall cheaper_research_command()
{
    if (allowed()) {
        g_research_cost_divisor = 10;
        return 1;
    }
    return 0;
}

extern "C" int __stdcall show_unseen_objects_command()
{
    if (allowed()) {
        g_draws_unseen_objects = 1;
        return 1;
    }
    return 0;
}

// --- at the point the camera looks at ---------------------------------------

// KillArea's, ShowArea's (src/natives_mission.cpp), and two more: with the
// players' bits, a point, a layer and a radius
extern "C" void __stdcall kill_area(Level *level, WORD players, int x, int y,
                                    int layer, int radius);
extern "C" void __stdcall damage_area(Level *level, WORD players, int x, int y,
                                      int layer, int radius, int damage);
extern "C" void __stdcall show_area(Level *level, WORD players, int x, int y,
                                    int layer, int radius, int kinds);
extern "C" void __stdcall hide_area(Level *level, WORD players, int x, int y,
                                    int layer, int radius);

extern "C" float g_camera_point_x;      // the point, in tiles
extern "C" float g_camera_point_y;

static __forceinline int within(int value, int low, int high)
{
    return value < low ? low : value > high ? high : value;
}

// The point's tile, or the nearest that belongs to the map
static __forceinline void find_camera_tile(int *at_x, int *at_y)
{
    int x = (int)g_camera_point_x;
    int y = (int)g_camera_point_y;
    *at_x = within(x, g_current_level->edges.left, g_current_level->edges.right - 1);
    *at_y = within(y, g_current_level->edges.top, g_current_level->edges.bottom - 1);
}

// What others than the player's friends have near the point destroyed, but for
// player 15 (0x8000)
extern "C" int __stdcall kill_others_here_command()
{
    if (allowed()) {
        int at_x, at_y;
        find_camera_tile(&at_x, &at_y);
        Level *level = level_at_tile(at_x, at_y);
        if (level) {
            WORD players = g_interface->get_part()->friends | 0x8000;
            kill_area(level, ~players, at_x, at_y, 0, 8);
            return 1;
        }
    }
    return 0;
}

// What anybody has near the point destroyed, the player's own too
extern "C" int __stdcall kill_all_here_command()
{
    if (allowed()) {
        int at_x, at_y;
        find_camera_tile(&at_x, &at_y);
        Level *level = level_at_tile(at_x, at_y);
        if (level) {
            kill_area(level, 0xffff, at_x, at_y, 0, 8);
            return 1;
        }
    }
    return 0;
}

// What's selected made whole again: its points, temperature, electronics,
// shield and ammunition, and a shield if its values name one
extern "C" int __stdcall restore_selected_command()
{
    if (!allowed())
        return 0;
    Held<CActive> unit(0, 0);
    ListSlot *selected = g_interface->selected_here();
    int i = -1;
    while (List<ByDestructor>::next_live(selected->array, i)) {
        hold(unit.object, (CActive *)selected->array->elements[i]);
        unit.object->restore_hp();
        unit.object->cool_down();
        unit.object->recover_electronics();
        unit.object->restore_shield();
        unit.object->restore_ammo();
        unit.object->fill_waiting_weapons();
        unit.object->fill_other_weapons();
        if (unit.object->entry_values[0x64 / 4] != -1)
            unit.object->give_shield(unit.object->entry_values[0x68 / 4]);
    }
    return 1;
}

// What's selected destroyed, of a list its units one by one
extern "C" int __stdcall destroy_selected_command()
{
    if (!allowed())
        return 0;
    int i = -1;
    ListSlot *selected = g_interface->selected_here();
    while (List<ByDestructor>::next_live(selected->array, i)) {
        if (IS_A(selected->array->elements[i], OBJECT_UNIT_LIST)) {
            while (((UnitList *)selected->array->elements[i])->get_given_unit())
                ((UnitList *)selected->array->elements[i])->get_given_unit()
                    ->tell_and_destroy(0, 0);
        } else
            ((MapObject *)selected->array->elements[i])->tell_and_destroy(0, 0);
    }
    g_interface->select_alone(0);
    return 1;
}

// What others have near the point damaged
extern "C" int __stdcall damage_others_here_command()
{
    if (allowed()) {
        int at_x, at_y;
        find_camera_tile(&at_x, &at_y);
        Level *level = level_at_tile(at_x, at_y);
        if (level) {
            WORD players = g_interface->get_part()->friends | 0x8000;
            damage_area(level, ~players, at_x, at_y, 0, 8, 50);
            return 1;
        }
    }
    return 0;
}

// The ground near the point seen by the player and its friends
extern "C" int __stdcall show_area_here_command()
{
    if (allowed()) {
        int at_x, at_y;
        find_camera_tile(&at_x, &at_y);
        Level *level = level_at_tile(at_x, at_y);
        if (level) {
            WORD players = g_interface->get_part()->friends;
            show_area(level, players, at_x, at_y, 0, 8, 0);
            return 1;
        }
    }
    return 0;
}

// It rains meteors on the point
extern "C" int __stdcall meteors_here_command()
{
    if (allowed()) {
        int at_x, at_y;
        find_camera_tile(&at_x, &at_y);
        g_current_level->add_meteor_rain(at_x, at_y, 12, 100, 500, 100, 10, 10, 32, 53);
        return 1;
    }
    return 0;
}

// All of the level's layer in view seen by the player and its friends
extern "C" int __stdcall show_whole_layer_command()
{
    if (allowed()) {
        int surface;
        View *view = current_view();
        if (view)
            surface = camera(view)->layer == 0;
        else
            surface = 0;
        PlayerPart *part = g_interface->get_part();
        part->player->uncover_level(part->level, !surface);
        return 1;
    }
    return 0;
}

// The ground near the point hidden from the player and its friends again
extern "C" int __stdcall hide_area_here_command()
{
    if (allowed()) {
        int at_x, at_y;
        find_camera_tile(&at_x, &at_y);
        Level *level = level_at_tile(at_x, at_y);
        if (level) {
            WORD players = g_interface->get_part()->friends;
            hide_area(level, players, at_x, at_y, 0, 8);
            return 1;
        }
    }
    return 0;
}

// --- things looked for and made ----------------------------------------------

extern "C" const WCHAR g_no_bad_buildings_text[];  // what's said when there's none

// The map looked through for a building that belongs to another (a silo, a
// plasma cannon, a generator or a solar battery) and isn't among those the
// other has: the first is shown and selected
extern "C" int __stdcall editor_check_sub_buildings_command()
{
    if (!g_current_level)
        return 0;
    int left = g_current_level->edges.left >> 2;
    int right = (g_current_level->edges.right - 1) >> 2;
    int top = g_current_level->edges.top >> 2;
    int bottom = (g_current_level->edges.bottom - 1) >> 2;
    for (int y = top; y <= bottom; y++)
        for (int x = left; x <= right; x++) {
            CellArray *&cell = g_cells[y * GRID_WIDTH + x];
            int i = -1;
            while (List<ByDeleting>::next_live(cell, i)) {
                if (!IS_A(cell->elements[i], OBJECT_BUILDING))
                    continue;
                Building *building = (Building *)cell->elements[i];
                int kind = building->values()->kind;
                if (kind != BUILDING_SOLAR_BATTERY && kind != BUILDING_SILO
                    && kind != BUILDING_PLASMA_CANNON && kind != BUILDING_GENERATOR)
                    continue;
                Building *other = building->carrier;
                if (other) {
                    int found;
                    for (found = 0; found < other->carried.count; found++)
                        if (other->carried.elements[found] == building)
                            break;
                    if (found != other->carried.count)
                        continue;
                }
                g_interface->show_tile(building->position.tile_x(), building->position.tile_y(),
                                       building->position.layer());
                get_game_interface()->left_clicked_object(Held<MapObject>(building));
                return 1;
            }
        }
    WideText text;
    text.make(g_no_bad_buildings_text);
    show_message(text.chars());
    text.release();
    return 1;
}

extern "C" const char g_create_with_facing_format[];
extern "C" const char g_object_with_angle_format[];
extern "C" const char g_mine_entry_name[];

// An object made of a record, held; its part given unless that's 0
extern "C" MapObject *__stdcall make_from_record(const ProductionRecord *record,
                                                 PlayerPart *part);

// Whether an entry has a place for equipment of its own there already
static __forceinline bool has_own(int id, int place)
{
    const ParameterValue *values = g_parameters.values(id);
    if ((values[0].word & OBJECT_BUILDING) != OBJECT_BUILDING)
        return false;
    switch (place) {
    case 0:
        return values[0x8c / 4].word != -1;
    case 1:
        return values[0x94 / 4].word != -1;
    case 2:
        return values[0x9c / 4].word != -1;
    case 3:
        return values[0xa4 / 4].word != -1;
    }
    return true;
}

// Whether the current view's camera looks at the surface
static __forceinline int surface_shown()
{
    View *view = current_view();
    if (view)
        return camera(view)->layer == 0;
    return 0;
}

// An object made at a tile for a player: its facing if it's given, its entry
// and up to four of equipment, each with what goes in it after an @
extern "C" int __stdcall create_iff_command(const char *text)
{
    if (allowed()) {
        int facing = 0;
        ProductionRecord record;
        record.construct();
        char names[5][256];
        for (int n = 0; n < 5; n++)
            names[n][0] = 0;
        int x;
        int y;
        int number;
        if (sscanf(text, g_create_with_facing_format, &x, &y, &number, &facing, names[0], names[1], names[2],
                   names[3], names[4]) >= 5
            || sscanf(text, g_object_with_angle_format, &x, &y, &number, names[0], names[1], names[2],
                      names[3],
                      names[4]) >= 4) {
            int id;
            if (names[0][0] && (id = g_parameters.find_entry(names[0])) != -1 && number >= 0
                && number <= 15) {
                record.product = id;
                int owned = g_parameters.groups.elements[id >> 16].side;
                record.shield = g_parameters.values(id)[0x68 / 4].word;
                for (int i = 0; i + 1 < 5; i++) {
                    char *name = names[i + 1];
                    if (!*name)
                        continue;
                    char *second = strchr(name, '@');
                    if (second) {
                        *second++ = 0;
                        int entry = g_parameters.find_entry(name);
                        if (entry == -1 || has_own(record.product, i))
                            break;
                        record.places[i].equipment = entry;
                        entry = g_parameters.find_entry(second);
                        if (entry == -1)
                            break;
                        record.places[i].entry_in_equipment = entry;
                    } else {
                        int entry = g_parameters.find_entry(name);
                        if (entry == -1)
                            break;
                        if (!has_own(record.product, i))
                            record.places[i].equipment = entry;
                    }
                }
                Player *player = g_players[number];
                if (player) {
                    PlayerPart *part = player->part_in(level_index(g_current_level));
                    if (part && x >= g_current_level->edges.left && x < g_current_level->edges.right
                        && y >= g_current_level->edges.top && y < g_current_level->edges.bottom) {
                        MapObject *object = make_from_record(&record, owned ? part : 0);
                        object->put_at_tile(x, y, !surface_shown(), facing, 1);
                        object->give_up();
                        record.destruct_called();
                        return 1;
                    }
                }
            }
        }
        record.destruct_called();
    }
    return 0;
}

extern "C" BYTE g_tiles_with_mines[256][256];  // what's laid on the tiles, by layer

// Mines laid on 25 by 25 tiles round the point the camera looks at
extern "C" int __stdcall lay_mines_here_command()
{
    if (allowed()) {
        int x = (int)g_camera_point_x;
        int y = (int)g_camera_point_y;
        int left = within(x - 12, g_current_level->edges.left, g_current_level->edges.right - 1);
        int right = within(x + 12, g_current_level->edges.left, g_current_level->edges.right - 1);
        int top = within(y - 12, g_current_level->edges.top, g_current_level->edges.bottom - 1);
        int bottom = within(y + 12, g_current_level->edges.top, g_current_level->edges.bottom - 1);
        int entry = g_parameters.find_entry(g_mine_entry_name);
        if (entry != -1) {
            Mine *mine = 0;
            int surface;
            if (get_view(-1))
                surface = camera(get_view(-1))->layer == 0;
            else
                surface = 0;
            for (int at_y = top; at_y <= bottom; at_y++)
                for (int at_x = left; at_x <= right; at_x++) {
                    if (g_tiles_with_mines[at_y][at_x] & 8 << !surface)
                        continue;
                    Mine *made = (Mine *)allocate_object(sizeof(Mine));
                    made = made ? made->construct() : 0;
                    Mine *old = mine;
                    mine = made;
                    if (old)
                        old->give_up();
                    mine->make_from_entry(entry);
                    mine->own_set_player_part(g_interface->get_part());
                    mine->put_at_tile(at_x, at_y, !surface, 0, 1);
                }
            if (mine)
                mine->give_up();
            return 1;
        }
    }
    return 0;
}

// The enemies' units that the player sees in the current view destroyed
extern "C" int __stdcall destroy_shown_enemies_command()
{
    if (!allowed())
        return 0;
    OrderArray found;
    found.construct();
    RECT cells;
    int layer = is_camera_on_surface(-1) == 0;
    g_interface->get_shown_cells(&cells);
    for (int y = cells.top; y <= cells.bottom; y++)
        for (int x = cells.left; x <= cells.right; x++) {
            if (!cell_has_corners(x, y))
                continue;
            CellArray *&cell = g_cells[y * GRID_WIDTH + x];
            int i = -1;
            while (List<ByDeleting>::next_live(cell, i)) {
                CActive *unit = ((MapObject *)cell->elements[i])->vehicle();
                if (!IS_A(unit, OBJECT_ACTIVE))
                    continue;
                if (!unit->is_seen_by(g_interface->get_part()->player->player_bit))
                    continue;
                GameInterface *game = g_interface;
                PlayerPart *part = unit->player_part();
                PlayerPart *own = game->get_part();
                if (!part || !(own->player->enemies & part->player->player_bit))
                    continue;
                Position at = unit->position;
                if (!corners(at.tile_x(), at.tile_y()) || at.layer() != layer)
                    continue;
                add(&found, unit);
            }
        }
    for (int i = 0; i < found.count; i++)
        if (found.elements[i]->flags & 2)
            ((MapObject *)found.elements[i])->tell_and_destroy(0, 0);
    set_vftable(&found, &OrderArrayBase::vftable);
    if (found.elements) {
        destruct_held(found.elements, found.count, (Inline *)0);
        deallocate(found.elements);
    }
    return 1;
}

extern "C" void __stdcall quit_command()
{
    PostQuitMessage(0);
}

// An array's elements made or destroyed, by the function that does it for one:
// the compiler calls it for arrays
extern "C" void __stdcall call_for_elements(BYTE *elements, unsigned size, int count,
                                            void (__fastcall *function)(BYTE *element))
{
    while (--count >= 0) {
        function(elements);
        elements += size;
    }
}
