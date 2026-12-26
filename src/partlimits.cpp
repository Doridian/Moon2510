// What a script lets a player's part do in a level (src/player.h): the
// commands it forbids, how much of a building's cost comes back when it's
// recycled, by type, and how far from its friends' starting places it may
// act.
#include <windows.h>
#include <string.h>
#include "part.h"
#include "player.h"
#include "level.h"

// A type of command allowed or forbidden: those forbidden are kept, in order
void PlayerPart::enable_command_type(int type, int enabled)
{
    if (enabled) {
        int index = disabled_commands.index_of(type);
        if (index != -1)
            disabled_commands.remove_at(index);
    } else {
        SortedNumberArray *forbidden = &disabled_commands;
        if (forbidden->index_of(type) == -1)
            forbidden->insert_grown(type);
    }
}

// IsCommandDisabled's
int PlayerPart::is_command_disabled(int type)
{
    return disabled_commands.index_of(type) != -1;
}

// IsCommandEnabled's
int PlayerPart::is_command_enabled(int type)
{
    return disabled_commands.index_of(type) == -1;
}

// SetBuildingTypeRecyclePercent's; type -1 is all of them
void PlayerPart::set_building_type_recycle_percent(int type, BYTE percent)
{
    if (type == -1)
        memset(building_recycle_percents, percent, sizeof building_recycle_percents);
    else if (type >= 0 && type < (int)sizeof building_recycle_percents)
        building_recycle_percents[type] = percent;
}

// GetBuildingTypeRecyclePercent's
int PlayerPart::get_building_type_recycle_percent(int type)
{
    if (type >= 0 && type < (int)sizeof building_recycle_percents)
        return building_recycle_percents[type];
    return 0;
}

// SetDefaultUnitsRecyclePercent's
void PlayerPart::set_unit_recycle_percent(BYTE percent)
{
    unit_recycle_percent = percent;
}

// GetDefaultUnitsRecyclePercent's
int PlayerPart::get_unit_recycle_percent()
{
    return unit_recycle_percent;
}

// Whether a tile is within so many tiles (the script says how many) of the
// starting place of the player or of a friend with a part here (of the last
// with one, for a friend without; of the tile itself before any); always, for
// the neutral player
int PlayerPart::is_near_starting_place(int x, int y, int)
{
    if (player->control == 0x10)
        return 1;
    int start_x = x, start_y = x;       // the original's: y isn't used before there's a start
    int i;
    for (i = 0; i < 16; i++) {
        if (!g_players[i])
            continue;
        PlayerPart *part = g_players[i]->part_in(level_index);
        if (part && (part == this || is_friend(part))) {
            const MissionHeader::Start *starts = level->header.starting_points;
            int number = part->player_number;
            if (starts[number].start_flags & 1) {
                start_x = starts[number].x + level->edges.left;
                start_y = starts[number].y + level->edges.top;
            }
            int across = start_x - x, down = start_y - y;
            if ((unsigned)(down * down + across * across) <=
                (unsigned)(part->starting_place_distance * part->starting_place_distance))
                break;
        }
    }
    return i != 16;
}
