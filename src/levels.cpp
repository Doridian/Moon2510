// The levels, the players and the game: made, put in their places and
// destroyed.
#include <windows.h>
#include "player.h"
#include "game.h"
#include "levels.h"
#include "mission.h"
#include "view.h"
#include "mapview.h"
#include "state.h"
#include "gamestate.h"

extern "C" int g_level_in_file;
extern "C" int g_is_one_level_file;
extern "C" int g_statistics_race;
extern "C" int g_statistics_lost;
extern "C" int g_all_due_next_tick;

extern "C" int is_one_level_file()
{
    return g_is_one_level_file;
}

extern "C" int one_level_index()
{
    return g_level_in_file;
}

// What's told that a player is going
static __forceinline void take_out(Player *player)
{
    if (g_shown_player == player)
        forget_map_player(player);
    for (int i = 0; i < 4; i++)
        if (g_levels[i])
            g_levels[i]->player_removed(player);
    clear_banner(player);
}

// A player destroyed, or all of them
extern "C" int __stdcall destroy_player(Player *player)
{
    if (!player) {
        for (int i = 0; i < 16; i++) {
            Player *each = g_players[i];
            if (each) {
                take_out(each);
                if (g_players[i])
                    g_players[i]->deleting_destructor(1);
                g_players[i] = 0;
            }
        }
        return 1;
    }
    int number = player->number_in_game;
    Player *found = g_players[number];
    if (found != player)
        return 0;
    take_out(found);
    if (g_players[number])
        g_players[number]->deleting_destructor(1);
    g_players[number] = 0;
    return 1;
}

// The game destroyed
extern "C" int __stdcall destroy_interface(int)
{
    if (!g_interface)
        return 0;
    g_interface->deleting_destructor(1);
    g_interface = 0;
    return 1;
}

// A level put in its place, if that's free and its edges are whole cells of
// 16 tiles within the map; the players and the game are told. number is the
// player told apart from the others, for any but the surface
extern "C" int __stdcall place_level(Level *level, int index, int number)
{
    g_all_due_next_tick = 1;
    g_mission_records.set_size(0, -1, 1);
    g_statistics_race = 0;
    g_statistics_lost = 0;
    if (g_levels[index])
        return 0;
    RECT whole = level->edges;
    if (whole.left < 0 || whole.right > 256 || whole.top < 0 || whole.bottom > 256
        || (whole.left & 15) || (whole.right & 15) || (whole.top & 15) || (whole.bottom & 15))
        return 0;
    RECT edges = level->edges;
    int i;
    for (i = 0; i < 4; i++) {
        if (g_levels[i]) {
            RECT other = g_levels[i]->edges;
            if (other.left < edges.left)
                edges.left = other.left;
            if (other.right > edges.right)
                edges.right = other.right;
            if (other.top < edges.top)
                edges.top = other.top;
            if (other.bottom > edges.bottom)
                edges.bottom = other.bottom;
        }
    }
    (RECT &)g_all_level_edges = edges;
    g_levels[index] = level;
    g_current_level = level;
    int told = index ? number : -1;
    for (i = 0; i < 16; i++)
        if (g_players[i])
            g_players[i]->level_added(level, told < 0 ? 0 : i == told ? 1 : 2);
    if (g_interface)
        g_interface->show_level_if_none(level);
    make_level_cameras(level);
    if (!g_map_level)
        show_map_level(level);
    level->find_players_parts();
    return 1;
}

extern "C" void __stdcall tell_level_destroyed(Level *level, int everything_goes);

// A level destroyed, or all of them; the current one is what it was, or the
// last there is
extern "C" int __stdcall destroy_level(Level *level, int everything_goes)
{
    Level *current = g_current_level;
    int done = 0;
    int i;
    for (i = 0; i < 4; i++) {
        Level *each = g_levels[i];
        if ((each == level && level) || (!level && each)) {
            g_current_level = each;
            each->forget_players_parts();
            tell_level_destroyed(g_levels[i], everything_goes);
            g_current_level = g_levels[i];
            g_current_level->empty_grid();
            if (g_levels[i])
                g_levels[i]->own_deleting_destructor(1);
            g_levels[i] = 0;
            done = 1;
        }
    }
    if (!level) {
        g_current_level = 0;
        return done;
    }
    if (level != current) {
        g_current_level = current;
        return done;
    }
    g_current_level = 0;
    for (i = 0; i < 4; i++)
        if (g_levels[i])
            g_current_level = g_levels[i];
    return done;
}

extern "C" int __stdcall redraw_level(Level *level, int a)
{
    return each_level(level, a);
}

// The level a tile is in, or 0
extern "C" Level *__stdcall level_at_tile(int x, int y)
{
    for (int i = 0; i < 4; i++) {
        if (g_levels[i] && x >= g_levels[i]->edges.left && x < g_levels[i]->edges.right
            && y >= g_levels[i]->edges.top && y < g_levels[i]->edges.bottom)
            return g_levels[i];
    }
    return 0;
}

extern "C" Level *__stdcall make_flat_level(int width, int height)
{
    return flat_level(width, height, CALLS_DESTROY);
}

extern "C" Player *__stdcall make_game_player(int number, int colour, int race, int kind, int shown,
                                              int outlives_level, const WCHAR *name)
{
    return make_player(number, colour, race, kind, shown, outlives_level, name, false);
}

extern "C" GameInterface *__stdcall make_interface_for(Player *player, int level)
{
    return make_game(player, level);
}

// view_by_index (src/view.h), its two cases for the current view sharing
// the array's read
static __forceinline View *a_view(int index)
{
    if (index == -1) {
        if (g_view_index < 0 || g_view_index > 2)
            return 0;
    } else if (index >= 0)
        return g_views[index];
    return g_views[g_view_index];
}

// The level a view's camera looks at (-1 for the current view), or 0
extern "C" Level *__stdcall level_in_view(int index)
{
    if (index < -1 || index >= 3)
        return 0;
    if (!a_view(index))
        return 0;
    View *view = a_view(index);
    return g_levels[g_camera_records.elements[view->cameras[view->camera_index]->record_index].level_index];
}

extern "C" int g_saves_itself;          // whether the game saves itself, and
extern "C" int g_minutes_between_saves;  // after how many minutes
extern "C" int g_menu_ticks;            // the menus' ticks

extern "C" int autosave_game();         // the game saved by itself (src/saved.cpp)
extern "C" int __stdcall save_last_when_due();
extern "C" int __stdcall tick_campaign(int bits);
extern "C" void age_search_budgets();

// The index in g_levels of the level a view's camera looks at
static __forceinline int level_of(const View *view)
{
    return g_camera_records.elements[view->cameras[view->camera_index]->record_index].level_index;
}

// A tick of the world: the players, the scripts, each level and the game;
// in the menus and the editor only the game. bits say what's due as well:
// 1 each 19 ticks and 2 each 21, and all of them once the levels change.
extern "C" int __stdcall tick_world(unsigned bits)
{
    if (g_game_state >= GAME_EDITOR) {
        g_menu_ticks++;
        g_current_level = g_interface->get_part()->get_level();
        g_interface->update_interface(bits);
        if (g_menu_ticks % 11 == 0)
            update_map(0);
        if (get_view(-1) && g_levels[level_of(get_view(-1))])
            g_current_level = level_in_view(-1);
        return 0;
    }
    g_world_tick++;
    if (g_saves_itself && g_minutes_between_saves && g_ticks_a_second
        && g_world_tick % (unsigned)(g_ticks_a_second * g_minutes_between_saves * 60) == 0)
        autosave_game();
    save_last_when_due();
    int changed = g_all_due_next_tick;
    if (g_world_tick % 21 == 0)
        bits |= 2;
    if (changed)
        bits |= 6;
    if (g_world_tick % 19 == 0 || changed)
        bits |= 1;
    age_search_budgets();
    int i;
    for (i = 0; i < 16; i++)
        if (g_players[i])
            g_players[i]->tick(bits);
    tick_campaign(bits);
    for (i = 0; i < 4; i++) {
        if (g_levels[i]) {
            g_current_level = g_levels[i];
            g_current_level->tick(bits);
        }
    }
    g_current_level = g_interface->get_part()->get_level();
    g_interface->update_interface(bits);
    if (changed) {
        redraw_map_area(-1, -1, -1, -1, -1, 1);
        g_all_due_next_tick = 0;
    }
    if (g_world_tick % 11 == 0)
        update_map(0);
    if (current_view_level())
        g_current_level = current_view_level();
    return 0;
}

extern "C" void make_all_due_next_tick()
{
    g_all_due_next_tick = 1;
}

// The time of day set, in 256 parts: the next time it comes
extern "C" void __stdcall set_time_of_day(int time)
{
    unsigned part = time * 64;
    g_world_tick = (g_world_tick & 0x3fff) < part
        ? (g_world_tick & ~0x3fff) + part
        : (g_world_tick & ~0x3fff) + 0x4000 + part;
    set_tick_rate(g_ticks_a_second);
}

// What's told that a level is going; the players that go with it destroyed
extern "C" void __stdcall tell_level_destroyed(Level *level, int everything_goes)
{
    int i;
    for (i = 0; i < 16; i++)
        if (g_players[i])
            g_players[i]->forget_tab_units_in(level, everything_goes);
    if (g_map_level == level)
        forget_map_level(level);
    level_closed_in_views(level);
    forget_camera_objects();
    if (g_interface)
        g_interface->level_destroyed(level, everything_goes);
    for (i = 0; i < 16; i++)
        if (g_players[i])
            g_players[i]->level_removed(level, everything_goes);
    for (i = 0; i < 16; i++)
        if (g_players[i] && !g_players[i]->outlives_level)
            destroy_player(g_players[i]);
}

extern "C" void __stdcall put_in_player(Player *player)
{
    put_in(player);
}

// The game's state changed
extern "C" void __stdcall set_game_state(int state)
{
    change(state, CALLS_NONE);
}

// The same without looking at what it was, nor keeping it
extern "C" void __stdcall enter_game_state(int state)
{
    enter(state, CALLS_NONE);
}
