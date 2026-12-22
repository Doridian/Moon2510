// What a player (Class_00730a1c, src/player.h) can do in Lost Souls and
// couldn't in the first game: units kept in a tab of their own, and another
// player's sight bought for a while.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "lists.h"
#include "level.h"
#include "levels.h"


void Class_00730a1c::LS_00475560(Class_0073d150 *unit, int added, int place)
{
    int count = field_29c.field_8;
    int i;
    for (i = 0; i < count; i++)
        if (field_29c.field_4[i] == unit)
            break;
    if (added) {
        if (i == count) {
            if (place < 0 || place >= count)
                add(&field_29c, unit);
            else
                insert_at(&field_29c, place, unit);
        }
    } else if (i < count) {
        List<Inline>::remove_at(&field_29c, i);
    }
}

void Class_00730a1c::LS_00475760(int number, Class_00733b90 *part)
{
    if (DAT_00767a6c[number] && !(field_30 & DAT_00767a6c[number]->field_3e)
        && part->field_48 >= 5000) {
        part->FUN_004c9110(5000, 0xd);
        Class_00730a1c *player = DAT_00767a6c[number];
        WORD bits = field_42;
        player->field_3e |= bits;
        player->field_40 = ~player->field_3e;
        int i;
        for (i = 0; i < 16; i++)
            if (bits & (1 << i))
                player->field_2b0[i] = 1200;
        for (i = 0; i < 4; i++)
            if (player->field_8[i])
                player->field_8[i]->field_22 = player->field_3e;
        FUN_00469920();
    }
}

void Class_00730a1c::LS_00475810()
{
    for (int i = 0; i < 16; i++)
        if (field_2b0[i] > 0 && --field_2b0[i] == 0) {
            field_3e &= ~(1 << i);
            field_40 = ~field_3e;
            for (int level = 0; level < 4; level++)
                if (field_8[level])
                    field_8[level]->field_22 = field_3e;
        }
}
