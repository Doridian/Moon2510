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
extern "C" int g_statistics_lost;       // 0x46a1c0's first argument
extern "C" int DAT_00767b34;
extern "C" int DAT_00767b38;

extern "C" void __stdcall clear_player_from_level(int player);  // a player's things destroyed

static __forceinline void destruct_elements(PartStatistics *elements, int count)
{
    for (; count; count--, elements++) {
        elements->player_name.release();
        elements->player_name.buffer = 0;
    }
}

extern "C" int __cdecl FUN_0046a400()
{
    g_game_state = GAME_NOT_YET;
    g_is_one_level_file = 0;
    g_statistics_race = 0;
    g_statistics_lost = 0;
    DAT_00767b34 = 0;
    DAT_00767b38 = 0;
    return 1;
}

extern "C" void __cdecl FUN_0046a140()
{
    if (g_mission_records.elements) {
        destruct_elements(g_mission_records.elements, g_mission_records.count);
        deallocate(g_mission_records.elements);
        g_mission_records.elements = 0;
    }
    g_mission_records.count = g_mission_records.room = 0;
    g_statistics_race = 0;
    g_statistics_lost = 0;
}

// The records taken at a level's end: a player's things destroyed first, if
// one's given, then each player's part's in the surface
extern "C" void __stdcall FUN_0046a1c0(int a, int player)
{
    g_mission_records.set_size(0, -1, 1);
    g_statistics_race = 0;
    g_statistics_lost = 0;
    if (player != -1)
        clear_player_from_level(player);
    if (!g_levels[0])
        return;
    g_statistics_lost = a;
    for (int i = 0; i < 16; i++)
        if (g_players[i] && g_players[i]->part_in(0)
            && g_players[i]->part_in(0)->field_130) {
            const PartStatistics *record = g_players[i]->part_in(0)->FUN_004c93a0();
            int index = g_mission_records.count;
            if (index >= g_mission_records.count)
                g_mission_records.set_size(index + 1, -1, 1);
            g_mission_records.elements[index].FUN_0046b270(record);
        }
    if (g_interface && g_interface->get_part())
        g_statistics_race = g_interface->get_part()->player->race;
}

void GameStart::set_place(int index, int a, int b, int c, const WCHAR *name,
                          RunningScript *script)
{
    place_scripts[index] = script;
    place_values[index] = (c ? 0x20 : 0) | b << 8 | a;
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

void GameStart::set_game(const GUID *map, RunningScript *script, int b, int c, int d, int e)
{
    map_id = *map;
    kind_script = script;
    start_flags = (c ? 0x40000000 : 0) | (e ? 0x20000000 : 0) | (d ? 0x80000000 : 0) | b;
}
