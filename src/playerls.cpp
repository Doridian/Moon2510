// What a player (Player, src/player.h) can do in Lost Souls and
// couldn't in the first game: units kept in a tab of their own, and another
// player's sight bought for a while.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "lists.h"
#include "level.h"
#include "levels.h"


void Player::LS_00475560(CountedObject *unit, int added, int place)
{
    int count = field_29c.count;
    int i;
    for (i = 0; i < count; i++)
        if (field_29c.elements[i] == unit)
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

void Player::LS_00475760(int number, PlayerPart *part)
{
    if (g_players[number] && !(player_bit & g_players[number]->field_3e)
        && part->money >= 5000) {
        part->pay(5000, 0xd);
        Player *player = g_players[number];
        WORD bits = field_42;
        player->field_3e |= bits;
        player->field_40 = ~player->field_3e;
        int i;
        for (i = 0; i < 16; i++)
            if (bits & (1 << i))
                player->field_2b0[i] = 1200;
        for (i = 0; i < 4; i++)
            if (player->parts[i])
                player->parts[i]->field_22 = player->field_3e;
        FUN_00469920();
    }
}

void Player::LS_00475810()
{
    for (int i = 0; i < 16; i++)
        if (field_2b0[i] > 0 && --field_2b0[i] == 0) {
            field_3e &= ~(1 << i);
            field_40 = ~field_3e;
            for (int level = 0; level < 4; level++)
                if (parts[level])
                    parts[level]->field_22 = field_3e;
        }
}
