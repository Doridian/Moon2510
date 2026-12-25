// A player's objects on the map in its special tab (src/player.h), as a
// level goes
#include <windows.h>
#include "player.h"
#include "lists.h"

// Those of its part in the level let go of (the first level's for 0)
void Player::forget_tab_units_in(Level *level, int a)
{
    int index = 0;
    if (level)
        index = level_index(level);
    PlayerPart *part = parts[index];
    if (!part)
        return;
    int count = special_tab_units.count;
    for (int i = 0; i < count;) {
        if (((MapObject *)special_tab_units.elements[i])->player_part() == part) {
            List<Inline>::remove_at(&special_tab_units, i);
            count--;
        } else {
            i++;
        }
    }
}
