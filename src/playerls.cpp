// What a player (Player, src/player.h) can do in Lost Souls and
// couldn't in the first game: units kept in a tab of their own, and another
// player's sight bought for a while.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "lists.h"
#include "level.h"
#include "levels.h"


void Player::change_special_tab(CountedObject *unit, int added, int place)
{
    int count = special_tab_units.count;
    int i;
    for (i = 0; i < count; i++)
        if (special_tab_units.elements[i] == unit)
            break;
    if (added) {
        if (i == count) {
            if (place < 0 || place >= count)
                add(&special_tab_units, unit);
            else
                insert_at(&special_tab_units, place, unit);
        }
    } else if (i < count) {
        List<Inline>::remove_at(&special_tab_units, i);
    }
}

void Player::buy_sight_of(int number, PlayerPart *part)
{
    if (g_players[number] && !(player_bit & g_players[number]->lent_views)
        && part->money >= 5000) {
        part->pay(5000, 0xd);
        Player *player = g_players[number];
        WORD bits = friends;
        player->lent_views |= bits;
        player->views_not_lent = ~player->lent_views;
        int i;
        for (i = 0; i < 16; i++)
            if (bits & (1 << i))
                player->lent_view_ticks[i] = 1200;
        for (i = 0; i < 4; i++)
            if (player->parts[i])
                player->parts[i]->lent_view = player->lent_views;
        make_all_due_next_tick();
    }
}

void Player::tick_lent_views()
{
    for (int i = 0; i < 16; i++)
        if (lent_view_ticks[i] > 0 && --lent_view_ticks[i] == 0) {
            lent_views &= ~(1 << i);
            views_not_lent = ~lent_views;
            for (int level = 0; level < 4; level++)
                if (parts[level])
                    parts[level]->lent_view = lent_views;
        }
}
