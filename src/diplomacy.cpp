// Diplomacy between players: the commands the diplomacy natives give
// (SetEnemy 0x11d, SetNeutral 0x11e, SetAlly 0x11f) and the answer to an
// offer of an alliance (0x120), which FUN_004c96e0 carries out, and the
// players' bits they keep (Player +0x3c to +0x44, +0x6c to +0x84).
#include <windows.h>
#include <string.h>
#include "player.h"
#include "game.h"
#include "levels.h"

// Set as alliances change (0x469920 is all it does)

// The players by their bits made its allies: its friends are itself and
// them, and they're no longer its neutrals or enemies
void Player::FUN_0046fce0(WORD bits)
{
    if (!(player_bit & bits)) {
        field_3c |= bits;
        field_42 = field_3c | player_bit;
        field_44 = ~field_42;
        field_46 &= ~bits;
        field_48 &= ~bits;
        for (int level = 0; level < 4; level++)
            if (parts[level])
                parts[level]->friends = field_42;
    }
}

// The players by their bits made its neutrals
void Player::FUN_0046fd40(WORD bits)
{
    if (!(player_bit & bits)) {
        field_3c &= ~bits;
        field_46 |= bits;
        field_42 = field_3c | player_bit;
        field_44 = ~field_42;
        field_48 &= ~bits;
        for (int level = 0; level < 4; level++)
            if (parts[level])
                parts[level]->friends = field_42;
    }
}

// The players by their bits made its enemies
void Player::FUN_0046fda0(WORD bits)
{
    if (!(player_bit & bits)) {
        field_3c &= ~bits;
        field_46 &= ~bits;
        field_42 = field_3c | player_bit;
        field_48 |= bits;
        field_44 = ~field_42;
        for (int level = 0; level < 4; level++)
            if (parts[level])
                parts[level]->friends = field_42;
    }
}

// The player's offer of an alliance to this one made (its bit and its
// number added) or taken back
void Player::FUN_004702b0(int player, int offered)
{
    if (offered)
        field_72 |= 1 << player;
    else
        field_72 &= ~(1 << player);
    int count = field_74.count;
    int i;
    for (i = 0; i < count; i++)
        if (player == field_74.elements[i])
            break;
    if (offered) {
        if (i == count)
            field_74.add_sized(player);
    } else if (i < count)
        field_74.remove_at(i);
}

// An offer of an alliance between the two, either way, taken back (inline)
static __forceinline void clear(WORD &bits, int k)
{
    bits &= ~(1 << k);
}

static __forceinline void withdraw(Player *player, int number, int other)
{
    if ((1 << other) & player->field_70)
        clear(player->field_70, other);
    if ((1 << number) & g_players[other]->field_72)
        g_players[other]->FUN_004702b0(number, 0);
}

// The player makes the other its enemy, and if they were allies the other
// makes it its enemy too (SetEnemy's command, 0x11d)
extern "C" void __stdcall FUN_0046fe00(int number, int other)
{
    Player *player = g_players[number];
    if (player && g_players[other]) {
        withdraw(player, number, other);
        player = g_players[number];
        WORD bit = (WORD)(1 << other);
        if (!(player->player_bit & bit)) {
            WORD allies = player->field_3c & bit;
            if (allies)
                for (int k = 0; k < 16; k++)
                    if ((allies & (1 << k)) && g_players[k])
                        g_players[k]->FUN_0046fda0(player->player_bit);
            player->FUN_0046fda0(bit);
        }
        if (g_interface)
            g_interface->FUN_0048f790(number, other, 2);
    }
}

// The same, neutral (SetNeutral's command, 0x11e)
extern "C" void __stdcall FUN_0046ff00(int number, int other)
{
    Player *player = g_players[number];
    if (player && g_players[other]) {
        withdraw(player, number, other);
        player = g_players[number];
        WORD bit = (WORD)(1 << other);
        if (!(player->player_bit & bit)) {
            WORD allies = player->field_3c & bit;
            if (allies)
                for (int k = 0; k < 16; k++)
                    if ((allies & (1 << k)) && g_players[k])
                        g_players[k]->FUN_0046fd40(player->player_bit);
            player->FUN_0046fd40(bit);
        }
        if (g_interface)
            g_interface->FUN_0048f790(number, other, 1);
    }
}

// The two made allies, each the other's (inline)
static __forceinline void ally(int number, int other)
{
    Player *player = g_players[number];
    WORD bit = (WORD)(1 << other);
    if (!(player->player_bit & bit)) {
        for (int k = 0; k < 16; k++)
            if ((bit & (1 << k)) && g_players[k])
                g_players[k]->FUN_0046fce0(player->player_bit);
        player->FUN_0046fce0(bit);
        FUN_00469920();
    }
}

// The player offers the other an alliance (SetAlly's command, 0x11f): a
// player whose +0x48 is 2 answers at once (its +0x58's 0x576ee0), any
// other has the offer to answer (0x470130)
extern "C" void __stdcall FUN_00470000(int number, int other)
{
    if (g_players[number] && g_players[other]) {
        if (g_players[other]->field_4c == 2) {
            if (g_players[other]->field_5c->FUN_00576ee0(number)) {
                ally(number, other);
                if (g_interface)
                    g_interface->FUN_0048f790(number, other, 0);
            } else if (g_interface)
                g_interface->FUN_0048f790(number, other, 4);
        } else {
            g_players[number]->field_70 |= 1 << other;
            g_players[other]->FUN_004702b0(number, 1);
            if (g_interface)
                g_interface->FUN_0048f790(number, other, 3);
        }
    }
}

// The player's offer of an alliance to the other answered (0x120): taken
// up if it was made, else taken back, refused unless accepted
extern "C" void __stdcall FUN_00470130(int number, int other, int accept)
{
    Player *player = g_players[number];
    if (player && g_players[other]) {
        if (accept && ((1 << other) & player->field_70)
            && ((1 << number) & g_players[other]->field_72)) {
            clear(player->field_70, other);
            g_players[other]->FUN_004702b0(number, 0);
            ally(number, other);
            if (g_interface)
                g_interface->FUN_0048f790(number, other, 0);
        } else {
            withdraw(player, number, other);
            if (!accept && g_interface)
                g_interface->FUN_0048f790(number, other, 4);
        }
    }
}
