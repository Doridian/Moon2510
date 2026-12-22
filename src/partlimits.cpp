// What a script lets a player's part do in a level (src/player.h): the
// commands it forbids, how much of a building's cost comes back when it's
// recycled, by type, and how far from its friends' starting places it may
// act.
#include <windows.h>
#include <string.h>
#include "part.h"
#include "player.h"
#include "level.h"

// EnableCommand's: the types forbidden are kept in order in +0x288
void Class_00733b90::LS_004d0bc0(int type, int enabled)
{
    if (enabled) {
        int index = field_288.index_of(type);
        if (index != -1)
            field_288.remove_at(index);
    } else {
        Class_0072cd70 *forbidden = &field_288;
        if (forbidden->index_of(type) == -1)
            forbidden->insert_grown(type);
    }
}

// IsCommandDisabled's
int Class_00733b90::LS_004d0ed0(int type)
{
    return field_288.index_of(type) != -1;
}

// IsCommandEnabled's
int Class_00733b90::LS_004d0f60(int type)
{
    return field_288.index_of(type) == -1;
}

// SetBuildingTypeRecyclePercent's; type -1 is all of them
void Class_00733b90::LS_004d0ff0(int type, BYTE percent)
{
    if (type == -1)
        memset(field_2a0, percent, sizeof field_2a0);
    else if (type >= 0 && type < (int)sizeof field_2a0)
        field_2a0[type] = percent;
}

// GetBuildingTypeRecyclePercent's
int Class_00733b90::LS_004d1040(int type)
{
    if (type >= 0 && type < (int)sizeof field_2a0)
        return field_2a0[type];
    return 0;
}

// SetDefaultUnitsRecyclePercent's
void Class_00733b90::LS_004d1070(BYTE percent)
{
    field_2c5 = percent;
}

// GetDefaultUnitsRecyclePercent's
int Class_00733b90::LS_004d1080()
{
    return field_2c5;
}

// Whether a tile is within +0x2c8 tiles of the starting place of the player
// or of a friend with a part here (of the last with one, for a friend
// without; of the tile itself before any); always, for a player whose +0x4c
// is 0x10
int Class_00733b90::LS_004d1090(int x, int y, int)
{
    if (field_8->field_4c == 0x10)
        return 1;
    int start_x = x, start_y = x;       // the original's: y isn't used before there's a start
    int i;
    for (i = 0; i < 16; i++) {
        if (!DAT_00767a6c[i])
            continue;
        Class_00733b90 *part = DAT_00767a6c[i]->FUN_0046ded0(field_10);
        if (part && (part == this || is_friend(part))) {
            const Type_00568a30::Start *starts = field_c->field_48.field_24;
            int number = part->field_1c;
            if (starts[number].field_4 & 1) {
                start_x = starts[number].field_0 + field_c->field_8.left;
                start_y = starts[number].field_1 + field_c->field_8.top;
            }
            int across = start_x - x, down = start_y - y;
            if ((unsigned)(down * down + across * across) <=
                (unsigned)(part->field_2c8 * part->field_2c8))
                break;
        }
    }
    return i != 16;
}
