// A player's objects on the map (Class_00730a1c's +0x29c, src/player.h), as a
// level goes
#include <windows.h>
#include "player.h"
#include "lists.h"

// Those of its part in the level let go of (the first level's for 0)
void Class_00730a1c::LS_0046e880(Class_0073a940 *level, int a)
{
    int index = 0;
    if (level)
        index = level_index(level);
    Class_00733b90 *part = field_8[index];
    if (!part)
        return;
    int count = field_29c.field_8;
    for (int i = 0; i < count;) {
        if (((Class_00730aec *)field_29c.field_4[i])->FUN_00477690() == part) {
            List<Inline>::remove_at(&field_29c, i);
            count--;
        } else {
            i++;
        }
    }
}
