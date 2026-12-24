// A player's objects on the map (Player's +0x29c, src/player.h), as a
// level goes
#include <windows.h>
#include "player.h"
#include "lists.h"

// Those of its part in the level let go of (the first level's for 0)
void Player::LS_0046e880(Level *level, int a)
{
    int index = 0;
    if (level)
        index = level_index(level);
    PlayerPart *part = parts[index];
    if (!part)
        return;
    int count = field_29c.count;
    for (int i = 0; i < count;) {
        if (((MapObject *)field_29c.elements[i])->player_part() == part) {
            List<Inline>::remove_at(&field_29c, i);
            count--;
        } else {
            i++;
        }
    }
}
