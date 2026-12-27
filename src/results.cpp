// The players' records as a level's end leaves them (g_mission_records), which
// the statistics show; and the message box's buttons (GameStart::set_place, GameStart::set_game).
#include <windows.h>
#include <string.h>
#include "arrays.h"
#include "player.h"
#include "game.h"
#include "state.h"
#include "gamestart.h"
#include "gamestate.h"

extern "C" int g_is_one_level_file;
extern "C" int g_statistics_race;       // the interface's player's race
extern "C" int g_statistics_won;        // take_mission_records's won
extern "C" int g_all_due_next_tick;
extern "C" int DAT_00788cb0;

extern "C" void clear_player_from_level(int player);            // a player's things destroyed

static inline void destruct_elements(PartStatistics *elements, int count)
{
    for (; count; count--, elements++) {
        elements->player_name.release();
        elements->player_name.buffer = 0;
    }
}

extern "C" int clear_game_state()
{
    g_game_state = GAME_NOT_YET;
    g_is_one_level_file = 0;
    g_statistics_race = 0;
    g_statistics_won = 0;
    g_all_due_next_tick = 0;
    DAT_00788cb0 = 0;
    return 1;
}

extern "C" void clear_mission_records()
{
    if (g_mission_records.elements) {
        destruct_elements(g_mission_records.elements, g_mission_records.count);
        deallocate(g_mission_records.elements);
        g_mission_records.elements = 0;
    }
    g_mission_records.count = g_mission_records.room = 0;
    g_statistics_race = 0;
    g_statistics_won = 0;
}

// The records taken at a level's end: a player's things destroyed first, if
// one's given, then each player's part's in the surface. won: the mission's result, 1 after
// the native Victory, 0 after Defeat; a game given up has 0, too
extern "C" void take_mission_records(int won, int player)
{
    g_mission_records.set_size(0, -1, 1);
    g_statistics_race = 0;
    g_statistics_won = 0;
    if (player != -1)
        clear_player_from_level(player);
    if (!g_levels[0])
        return;
    g_statistics_won = won;
    for (int i = 0; i < 16; i++)
        if (g_players[i] && g_players[i]->part_in(0)
            && g_players[i]->part_in(0)->is_in_statistics) {
            const PartStatistics *record = g_players[i]->part_in(0)->bring_statistics_up_to_date();
            int index = g_mission_records.count;
            if (index >= g_mission_records.count)
                g_mission_records.set_size(index + 1, -1, 1);
            g_mission_records.elements[index].assign(record);
        }
    if (g_interface && g_interface->get_part())
        g_statistics_race = g_interface->get_part()->player->race;
}

void GameStart::set_place(int index, int player_value, int race, int is_own, const WCHAR *name,
                          RunningScript *script)
{
    place_scripts[index] = script;
    place_values[index] = (is_own ? 0x20 : 0) | race << 8 | player_value;
    if (name) {
        player_names[index].assign(name);
    } else {
        WideText none;
        none.init();
        player_names[index].release();
        player_names[index].buffer = none.buffer;
        ++none.buffer->references;
        none.release();
    }
}

void GameStart::set_game(const GUID *map, RunningScript *script, int low_bits, int scripts_races,
                         int network, int map_races)
{
    map_id = *map;
    kind_script = script;
    start_flags = (scripts_races ? 0x40000000 : 0) | (map_races ? 0x20000000 : 0)
                  | (network ? 0x80000000 : 0) | low_bits;
}
