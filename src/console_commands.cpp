// The game's own commands and variables of the console (src/console.h): what a
// player types to cheat, to try the weather, or to set a rate.
//
// Each is added by a function of its own as the program starts (REGISTER):
// that puts its name and the function that does it into the console's table,
// and notes whether that worked. Lost Souls has other names for the cheats,
// which aren't to be read in its file (LS_00401030).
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
extern "C" void __stdcall FUN_00402420(int divisor);
extern "C" int __stdcall editor_check_sub_buildings_command();
extern "C" int __stdcall FUN_004027c0();
extern "C" int __stdcall FUN_00402820(const char *text);
extern "C" int __stdcall create_iff_command(const char *text);
extern "C" int __stdcall FUN_00402ca0();
extern "C" int __stdcall FUN_00402e40();
extern "C" int __stdcall switch_to_player_command(int value);
extern "C" int __stdcall FUN_004031d0(const char *text);
extern "C" int __stdcall FUN_00403280(int value);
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
extern "C" int __stdcall FUN_004039f0(const char *text);
extern "C" int __stdcall FUN_00403a50(int value);
extern "C" int __stdcall FUN_00403a90(int value);
extern "C" int __stdcall FUN_00403ad0();
extern "C" int __stdcall FUN_00403b90();
extern "C" int __stdcall FUN_00403c30();
extern "C" int __stdcall FUN_00403da0();
extern "C" int __stdcall FUN_00404200();
extern "C" int __stdcall FUN_004042c0();
extern "C" int __stdcall FUN_00404370();
extern "C" int __stdcall FUN_00404400();
extern "C" int __stdcall FUN_00404490();
extern "C" int __stdcall FUN_00404540();
extern "C" int __stdcall FUN_00404570();
extern "C" int __stdcall FUN_004045a0();
extern "C" void __stdcall quit_command();
extern "C" void __stdcall play_music_command(int value);
extern "C" void __stdcall LS_00607c80(int up);

REGISTER(FUN_00401030, DAT_00759e64, add_int_function, DAT_00740860, FUN_004027c0)
REGISTER(FUN_004010a0, DAT_00759e60, set_int_text_function, DAT_00740870, FUN_00402820)
REGISTER(FUN_00401110, DAT_00759e5c, add_int_function, DAT_00740880, FUN_00402ca0)
REGISTER(FUN_00401180, DAT_00759e58, add_int_function, DAT_0074088c, FUN_00402e40)
REGISTER(FUN_004011f0, DAT_00759e54, set_int_int_function, DAT_00740898, FUN_00403280)
REGISTER(FUN_00401260, DAT_00759e50, set_int_text_function, DAT_007408ac, FUN_004039f0)
REGISTER(FUN_004012d0, DAT_00759e4c, set_int_int_function, DAT_007408bc, FUN_00403a50)
REGISTER(FUN_00401340, DAT_00759e48, set_int_int_function, DAT_007408c8, FUN_00403a90)
REGISTER(FUN_004013b0, DAT_00759e44, add_int_function, DAT_007408dc, FUN_00404540)
REGISTER(FUN_00401420, DAT_00759e40, add_int_function, DAT_007408f0, FUN_00404570)
REGISTER(FUN_00401490, DAT_00759e3c, add_int_function, DAT_00740904, FUN_00403ad0)
REGISTER(FUN_00401500, DAT_00759e38, add_int_function, DAT_00740918, FUN_00403b90)
REGISTER(FUN_00401570, DAT_00759e34, add_int_function, DAT_00740924, FUN_00403c30)
REGISTER(FUN_004015e0, DAT_00759e30, add_int_function, DAT_00740938, FUN_00403da0)
REGISTER(FUN_00401650, DAT_00759e2c, add_int_function, DAT_00740950, FUN_00404200)
REGISTER(FUN_004016c0, DAT_00759e28, add_int_function, DAT_00740964, FUN_004042c0)
REGISTER(FUN_00401730, DAT_00759e24, add_int_function, DAT_00740970, FUN_00404490)
REGISTER(FUN_004017a0, DAT_00759e20, add_int_function, DAT_00740980, FUN_004045a0)
REGISTER(FUN_00401810, DAT_00759e1c, add_int_function, DAT_00740990, FUN_00404400)
REGISTER(FUN_00401880, DAT_00759e18, add_int_function, DAT_007409a0, FUN_00404370)
REGISTER(add_init_timer_command, g_init_timer_added, set_function, g_init_timer_name, init_timer_command)
REGISTER(add_editor_check_sub_buildings_command, g_editor_check_sub_buildings_added, add_int_function,
         g_editor_check_sub_buildings_name, editor_check_sub_buildings_command)
REGISTER(add_switch_to_player_command, g_switch_to_player_added, set_int_int_function,
         g_switch_to_player_name, switch_to_player_command)
REGISTER(add_ai_local_command, g_ai_local_added, set_int_int_function, g_ai_local_name,
         switch_to_player_command)
REGISTER(add_create_iff_command, g_create_iff_added, set_int_text_function, g_create_iff_name,
         create_iff_command)
REGISTER(FUN_00401d20, DAT_00759df4, set_int_text_function, DAT_00740a24, FUN_004031d0)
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
REGISTER(FUN_00402340, DAT_00759dbc, set_int_text_function, DAT_00740b20, FUN_00402820)
REGISTER(FUN_004023b0, DAT_00759db8, set_int_function, DAT_00740b28, FUN_00402420)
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
extern "C" int __stdcall FUN_00401900(int);
extern "C" int __stdcall FUN_00401920(int);
REGISTER_RATE(FUN_004019b0, DAT_00759e10, set_unsigned_function, DAT_007409b8,
              (void (__stdcall *)(unsigned))set_tick_rate)
REGISTER_RATE(FUN_00401a40, DAT_00759e0c, set_int_int_function, DAT_007409c4,
              FUN_00401900)
REGISTER_RATE(FUN_00401ad0, DAT_00759e08, set_int_int_function, DAT_007409d0,
              FUN_00401920)

// Two variables, the second only if the first was taken
extern "C" int DAT_00759db4;
extern "C" int g_resource_load;
extern "C" int g_money_per_load;
extern "C" const char DAT_00740b5c[];
extern "C" const char DAT_00740b40[];
extern "C" void FUN_00402440()
{
    DAT_00759db4 = Command().add_int(DAT_00740b5c, g_resource_load)->add()
                   && Command().add_int(DAT_00740b40, g_money_per_load)->add();
}

// And the map view's bits, 0 at least, with a variable
extern "C" int DAT_0078a090;
extern "C" int g_private_info_type;
extern "C" const char g_world_map_flags_name[];
extern "C" const char g_private_info_type_name[];
extern "C" int __stdcall FUN_0055b450(int bits);
extern "C" void FUN_0055b550()
{
    DAT_0078a090 = Command().set_int_int_function(g_world_map_flags_name, FUN_0055b450)
                       ->FUN_006f1460(-1)->add()
                   && Command().add_int(g_private_info_type_name, g_private_info_type)->add();
}

// What the hint to ask for the cheats does: the map drawn upside down
extern "C" int __stdcall LS_004029b0()
{
    LS_00607c80(1);
    return 1;
}

// The commands that cheat, which WinMain registers: their names are hidden
// in the program, each letter raised by 17 and 7 more for each before it
#define HIDDEN(letter, place) (char)((letter) + 0x11 + 7 * (place))

extern "C" char LSDAT_0077ab68[260];       // a name as it's registered

static __forceinline char *shown(char *hidden)
{
    char *to = LSDAT_0077ab68;
    char raised = 0x11;
    do {
        *to++ = *hidden++ - raised;
        raised += 7;
    } while (*hidden);
    *to = 0;
    return LSDAT_0077ab68;
}

#define CHEAT(hidden, record, handler)                                          \
    shown(hidden);                                                              \
    Command().record(LSDAT_0077ab68, handler)->add();

extern "C" void LS_00401030()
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

    CHEAT(name_0, add_int_function, FUN_004027c0)
    CHEAT(name_1, add_int_function, LS_004029b0)
    CHEAT(name_2, set_int_text_function, FUN_00402820)
    CHEAT(name_3, add_int_function, FUN_00402ca0)
    CHEAT(name_4, add_int_function, FUN_00402e40)
    CHEAT(name_5, set_int_int_function, FUN_00403280)
    CHEAT(name_6, set_int_text_function, FUN_004039f0)
    CHEAT(name_7, set_int_int_function, FUN_00403a50)
    CHEAT(name_8, set_int_int_function, FUN_00403a90)
    CHEAT(name_9, add_int_function, FUN_00404540)
    CHEAT(name_10, add_int_function, FUN_00404570)
    CHEAT(name_11, add_int_function, FUN_00403ad0)
    CHEAT(name_12, add_int_function, FUN_00403b90)
    CHEAT(name_13, add_int_function, FUN_00403c30)
    CHEAT(name_14, add_int_function, FUN_00403da0)
    CHEAT(name_15, add_int_function, FUN_00404200)
    CHEAT(name_16, add_int_function, FUN_004042c0)
    CHEAT(name_17, add_int_function, FUN_00404490)
    CHEAT(name_18, add_int_function, FUN_004045a0)
    CHEAT(name_19, add_int_function, FUN_00404400)
    CHEAT(name_20, add_int_function, FUN_00404370)
}

// --- what they do -----------------------------------------------------------

extern "C" int g_game_state;            // the game's state (src/gamestate.h)
extern "C" int DAT_00759e68;            // whether the cheats are allowed

// Whether a cheat may do anything
static __forceinline bool allowed()
{
    return g_game_state != 2 && DAT_00759e68 && g_interface;
}

extern "C" int g_greatest_frame_rate;   // frames a second, at most
extern "C" int DAT_00740f1c;            // and at least
extern "C" int g_ticks_a_second;
extern "C" void __stdcall set_tick_rate(int rate);
extern "C" void __stdcall set_frame_rates(int greatest, int least);

extern "C" void __stdcall init_timer_command()
{
    set_tick_rate(g_ticks_a_second);
}

extern "C" int __stdcall FUN_00401900(int greatest)
{
    set_frame_rates(greatest, DAT_00740f1c);
    return 1;
}

extern "C" int __stdcall FUN_00401920(int least)
{
    set_frame_rates(g_greatest_frame_rate, least);
    return 1;
}

extern "C" int DAT_0074112c;            // what the time until an artefact is back is divided by

extern "C" void __stdcall FUN_00402420(int divisor)
{
    if (divisor == 0)
        divisor = 1;
    DAT_0074112c = divisor;
}

extern "C" GameInterface *FUN_004027b0()
{
    return g_interface;
}

extern "C" int __stdcall FUN_004027c0()
{
    DAT_00759e68 = 1;
    return 1;
}

// What the commands changed set back, as a game starts or ends
extern "C" int g_fog_mode;
extern "C" int DAT_0076bf70;            // research is done at once (src/research.cpp),
extern "C" int DAT_0076bf74;            // or only that of players of control 1
extern "C" int g_research_divisor;      // what the time research takes is divided by,
extern "C" int DAT_00748e9c;            // and what it costs
extern "C" int DAT_009db8c4;            // what the player doesn't see is drawn too
extern "C" int g_private_info_type;
extern "C" int DAT_00a30898;            // the heights to stand on are shown (src/terrain.cpp)

extern "C" void __stdcall LS_00607c80(int up);     // src/camera.cpp

extern "C" void FUN_004027d0()
{
    DAT_00759e68 = 0;
    DAT_0076bf70 = 0;
    DAT_0076bf74 = 0;
    g_research_divisor = 1;
    DAT_00748e9c = 1;
    if (g_fog_mode == 0)
        g_fog_mode = 1;
    DAT_009db8c4 = 0;
    g_private_info_type = 0;
    DAT_00a30898 = 0;
    LS_00607c80(0);
}

extern "C" int __stdcall FUN_00478740(const char *text);

extern "C" int __stdcall FUN_00402820(const char *text)
{
    if (allowed()) {
        return FUN_00478740(text);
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
extern "C" const char DAT_00740be4[];

extern "C" int __stdcall FUN_004031d0(const char *text)
{
    if (allowed()) {
        int amount;
        int number;
        if (sscanf(text, DAT_00740be4, &amount, &number) == 2 && number >= 0 && number <= 15) {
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

extern "C" int __stdcall FUN_00403280(int amount)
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

extern "C" const char DAT_00740bec[];
extern "C" const char DAT_00740c08[];
extern "C" const char DAT_00740c28[];
extern "C" const char DAT_00740c4c[];
extern "C" const char DAT_00740c74[];
extern "C" const char DAT_00740c88[];
extern "C" const char DAT_00740c90[];
extern "C" const char DAT_00740c9c[];
extern "C" const char DAT_00740ca4[];
extern "C" const char g_number_format[];

extern "C" int __stdcall weather_addrain_command(const char *text)
{
    if (allowed()) {
        int x, y, radius, grow, stay, fade, strength;
        if (sscanf(text, DAT_00740bec, &x, &y, &radius, &grow, &stay, &fade, &strength) == 7) {
            g_current_level->FUN_00567ee0(x, y, radius, grow, stay, fade, strength);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall weather_addsnow_command(const char *text)
{
    if (allowed()) {
        int x, y, radius, grow, stay, fade, strength;
        if (sscanf(text, DAT_00740bec, &x, &y, &radius, &grow, &stay, &fade, &strength) == 7) {
            g_current_level->FUN_00567f10(x, y, radius, grow, stay, fade, strength);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall weather_addstorm_command(const char *text)
{
    if (allowed()) {
        int x, y, radius, grow, stay, fade, strength, second;
        if (sscanf(text, DAT_00740c08, &x, &y, &radius, &grow, &stay, &fade, &strength,
                   &second) == 8) {
            g_current_level->FUN_00567f40(x, y, radius, grow, stay, fade, strength, second);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall weather_addrainstorm_command(const char *text)
{
    if (allowed()) {
        int x, y, radius, grow, stay, fade, rain, strength, second;
        if (sscanf(text, DAT_00740c28, &x, &y, &radius, &grow, &stay, &fade, &rain, &strength,
                   &second) == 9) {
            g_current_level->FUN_00567f80(x, y, radius, grow, stay, fade, rain, strength, second);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall weather_addmeteorrain_command(const char *text)
{
    if (allowed()) {
        int x, y, radius, grow, stay, fade, strength, second, direction, angle;
        if (sscanf(text, DAT_00740c4c, &x, &y, &radius, &grow, &stay, &fade, &strength, &second,
                   &direction, &angle) == 10) {
            g_current_level->FUN_00567fc0(x, y, radius, grow, stay, fade, strength, second,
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
        if (sscanf(text, DAT_00740c74, &grow, &stay, &fade, &strength, &direction) == 5) {
            g_current_level->FUN_00568000(grow, stay, fade, strength, direction);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall weather_removecloud_command(const char *text)
{
    if (allowed()) {
        int x, y;
        if (sscanf(text, DAT_00740c88, &x, &y) == 2) {
            g_current_level->FUN_00568030(x, y);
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
        if (sscanf(text, DAT_00740c88, &x, &y) == 2) {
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
        if (sscanf(text, DAT_00740c88, &x, &y) == 2) {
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
        if (sscanf(text, DAT_00740c90, &x, &y, &strength) == 3) {
            g_current_level->FUN_00568070(x, y, strength);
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
        if (sscanf(text, DAT_00740c9c, name, &enabled) == 2) {
            PlayerPart *part = g_interface->get_part();
            part->player->FUN_00473380(name, enabled);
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
        if (sscanf(text, DAT_00740ca4, &level, name, &enabled) == 3) {
            PlayerPart *part = g_interface->get_part();
            part->player->FUN_004733d0(level, name, enabled);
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
            part->player->FUN_00473510(enabled);
            return 1;
        }
    }
    return 0;
}

// How many military units the player may have, where that's limited
extern "C" int __stdcall FUN_004039f0(const char *text)
{
    if (allowed()) {
        int limit;
        if (sscanf(text, g_number_format, &limit) == 1) {
            PlayerPart *part = g_interface->get_part();
            part->player->FUN_00473520(limit);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall FUN_00403a50(int is_instant)
{
    if (allowed()) {
        DAT_0076bf70 = is_instant;
        return 1;
    }
    return 0;
}

extern "C" int __stdcall FUN_00403a90(int is_instant)
{
    if (allowed()) {
        DAT_0076bf74 = is_instant;
        return 1;
    }
    return 0;
}

extern "C" int __stdcall FUN_00404540()
{
    if (allowed()) {
        g_research_divisor = 10;
        return 1;
    }
    return 0;
}

extern "C" int __stdcall FUN_00404570()
{
    if (allowed()) {
        DAT_00748e9c = 10;
        return 1;
    }
    return 0;
}

extern "C" int __stdcall FUN_004045a0()
{
    if (allowed()) {
        DAT_009db8c4 = 1;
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

// What others than the player's friends have near the point destroyed, but for
// player 15 (0x8000)
extern "C" int __stdcall FUN_00403ad0()
{
    if (allowed()) {
        int x = (int)g_camera_point_x;
        int y = (int)g_camera_point_y;
        int at_x = within(x, g_current_level->edges.left, g_current_level->edges.right - 1);
        int at_y = within(y, g_current_level->edges.top, g_current_level->edges.bottom - 1);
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
extern "C" int __stdcall FUN_00403b90()
{
    if (allowed()) {
        int x = (int)g_camera_point_x;
        int y = (int)g_camera_point_y;
        int at_x = within(x, g_current_level->edges.left, g_current_level->edges.right - 1);
        int at_y = within(y, g_current_level->edges.top, g_current_level->edges.bottom - 1);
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
extern "C" int __stdcall FUN_00402ca0()
{
    if (!allowed())
        return 0;
    Held<CActive> unit(0, 0);
    ListSlot *selected = g_interface->selected_here();
    int i = -1;
    while (List<ByDestructor>::next_live(selected->array, i)) {
        hold(unit.object, (CActive *)selected->array->elements[i]);
        unit.object->FUN_004152f0();
        unit.object->FUN_00415310();
        unit.object->FUN_00415340();
        unit.object->FUN_00415370();
        unit.object->FUN_004153b0();
        unit.object->FUN_004154f0();
        unit.object->FUN_00415640();
        if (unit.object->entry_values[0x64 / 4] != -1)
            unit.object->FUN_00415750(unit.object->entry_values[0x68 / 4]);
    }
    return 1;
}

// What's selected destroyed, of a list its units one by one
extern "C" int __stdcall FUN_00403c30()
{
    if (!allowed())
        return 0;
    int i = -1;
    ListSlot *selected = g_interface->selected_here();
    while (List<ByDestructor>::next_live(selected->array, i)) {
        if (IS_A(selected->array->elements[i], OBJECT_UNIT_LIST)) {
            while (((UnitList *)selected->array->elements[i])->FUN_004c2f70())
                ((UnitList *)selected->array->elements[i])->FUN_004c2f70()
                    ->tell_and_destroy(0, 0);
        } else
            ((MapObject *)selected->array->elements[i])->tell_and_destroy(0, 0);
    }
    g_interface->select_alone(0);
    return 1;
}

// What others have near the point damaged
extern "C" int __stdcall FUN_00404200()
{
    if (allowed()) {
        int x = (int)g_camera_point_x;
        int y = (int)g_camera_point_y;
        int at_x = within(x, g_current_level->edges.left, g_current_level->edges.right - 1);
        int at_y = within(y, g_current_level->edges.top, g_current_level->edges.bottom - 1);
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
extern "C" int __stdcall FUN_004042c0()
{
    if (allowed()) {
        int x = (int)g_camera_point_x;
        int y = (int)g_camera_point_y;
        int at_x = within(x, g_current_level->edges.left, g_current_level->edges.right - 1);
        int at_y = within(y, g_current_level->edges.top, g_current_level->edges.bottom - 1);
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
extern "C" int __stdcall FUN_00404370()
{
    if (allowed()) {
        int x = (int)g_camera_point_x;
        int y = (int)g_camera_point_y;
        int at_x = within(x, g_current_level->edges.left, g_current_level->edges.right - 1);
        int at_y = within(y, g_current_level->edges.top, g_current_level->edges.bottom - 1);
        g_current_level->FUN_00567fc0(at_x, at_y, 12, 100, 500, 100, 10, 10, 32, 53);
        return 1;
    }
    return 0;
}

// All of the level's layer in view seen by the player and its friends
extern "C" int __stdcall FUN_00404400()
{
    if (allowed()) {
        int surface;
        View *view = current_view();
        if (view)
            surface = camera(view)->layer == 0;
        else
            surface = 0;
        PlayerPart *part = g_interface->get_part();
        part->player->FUN_0046fbc0(part->level, !surface);
        return 1;
    }
    return 0;
}

// The ground near the point hidden from the player and its friends again
extern "C" int __stdcall FUN_00404490()
{
    if (allowed()) {
        int x = (int)g_camera_point_x;
        int y = (int)g_camera_point_y;
        int at_x = within(x, g_current_level->edges.left, g_current_level->edges.right - 1);
        int at_y = within(y, g_current_level->edges.top, g_current_level->edges.bottom - 1);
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

extern "C" const WCHAR LSDAT_0075e994[];    // what's said when there's none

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
                FUN_004027b0()->left_clicked_object(Held<MapObject>(building));
                return 1;
            }
        }
    WideText text;
    text.make(LSDAT_0075e994);
    show_message(text.chars());
    text.release();
    return 1;
}

extern "C" const char DAT_00740bbc[];
extern "C" const char DAT_00740ba0[];
extern "C" const char DAT_00740bdc[];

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
        if (sscanf(text, DAT_00740bbc, &x, &y, &number, &facing, names[0], names[1], names[2],
                   names[3], names[4]) >= 5
            || sscanf(text, DAT_00740ba0, &x, &y, &number, names[0], names[1], names[2], names[3],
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
extern "C" int __stdcall FUN_00402e40()
{
    if (allowed()) {
        int x = (int)g_camera_point_x;
        int y = (int)g_camera_point_y;
        int left = within(x - 12, g_current_level->edges.left, g_current_level->edges.right - 1);
        int right = within(x + 12, g_current_level->edges.left, g_current_level->edges.right - 1);
        int top = within(y - 12, g_current_level->edges.top, g_current_level->edges.bottom - 1);
        int bottom = within(y + 12, g_current_level->edges.top, g_current_level->edges.bottom - 1);
        int entry = g_parameters.find_entry(DAT_00740bdc);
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
                    mine->FUN_00498110(g_interface->get_part());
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
extern "C" int __stdcall FUN_00403da0()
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
            if (!FUN_004819a0(x, y))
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
extern "C" void __stdcall FUN_00401000(BYTE *elements, unsigned size, int count,
                                       void (__fastcall *function)(BYTE *element))
{
    while (--count >= 0) {
        function(elements);
        elements += size;
    }
}
