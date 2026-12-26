// Diplomacy between players: the commands the diplomacy natives give
// (SetEnemy, SetNeutral, SetAlly) and the answer to an offer of an alliance,
// which carry_out_player_command carries out; and the bits by which a player
// keeps who its allies, neutrals and enemies are.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "game.h"
#include "levels.h"
#include "playercontrol.h"
#include "diplomacychange.h"

// Set as alliances change (make_all_due_next_tick is all it does)

// The players by their bits made its allies: its friends are itself and
// them, and they're no longer its neutrals or enemies
void Player::make_allies(WORD bits)
{
    if (!(player_bit & bits)) {
        allies |= bits;
        friends = allies | player_bit;
        not_friends = ~friends;
        neutrals &= ~bits;
        enemies &= ~bits;
        for (int level = 0; level < 4; level++)
            if (parts[level])
                parts[level]->friends = friends;
    }
}

// The players by their bits made its neutrals
void Player::make_neutrals(WORD bits)
{
    if (!(player_bit & bits)) {
        allies &= ~bits;
        neutrals |= bits;
        friends = allies | player_bit;
        not_friends = ~friends;
        enemies &= ~bits;
        for (int level = 0; level < 4; level++)
            if (parts[level])
                parts[level]->friends = friends;
    }
}

// The players by their bits made its enemies
void Player::make_enemies(WORD bits)
{
    if (!(player_bit & bits)) {
        allies &= ~bits;
        neutrals &= ~bits;
        friends = allies | player_bit;
        enemies |= bits;
        not_friends = ~friends;
        for (int level = 0; level < 4; level++)
            if (parts[level])
                parts[level]->friends = friends;
    }
}

// The player's offer of an alliance to this one made (its bit and its
// number added) or taken back
void Player::set_alliance_offer(int player, int offered)
{
    if (offered)
        alliances_received |= 1 << player;
    else
        alliances_received &= ~(1 << player);
    int count = alliance_offer_numbers.count;
    int i;
    for (i = 0; i < count; i++)
        if (player == alliance_offer_numbers.elements[i])
            break;
    if (offered) {
        if (i == count)
            alliance_offer_numbers.add_sized(player);
    } else if (i < count)
        alliance_offer_numbers.remove_at(i);
}

// An offer of an alliance between the two, either way, taken back (inline)
static __forceinline void clear(WORD &bits, int k)
{
    bits &= ~(1 << k);
}

static __forceinline void withdraw(Player *player, int number, int other)
{
    if ((1 << other) & player->alliances_offered)
        clear(player->alliances_offered, other);
    if ((1 << number) & g_players[other]->alliances_received)
        g_players[other]->set_alliance_offer(number, 0);
}

// The player makes the other its enemy, and if they were allies the other
// makes it its enemy too (SetEnemy's command)
extern "C" void __stdcall make_enemy(int number, int other)
{
    Player *player = g_players[number];
    if (player && g_players[other]) {
        withdraw(player, number, other);
        player = g_players[number];
        WORD bit = (WORD)(1 << other);
        if (!(player->player_bit & bit)) {
            WORD allies = player->allies & bit;
            if (allies)
                for (int k = 0; k < 16; k++)
                    if ((allies & (1 << k)) && g_players[k])
                        g_players[k]->make_enemies(player->player_bit);
            player->make_enemies(bit);
        }
        if (g_interface)
            g_interface->diplomacy_changed(number, other, BECAME_ENEMIES);
    }
}

// The same, neutral (SetNeutral's command)
extern "C" void __stdcall make_neutral(int number, int other)
{
    Player *player = g_players[number];
    if (player && g_players[other]) {
        withdraw(player, number, other);
        player = g_players[number];
        WORD bit = (WORD)(1 << other);
        if (!(player->player_bit & bit)) {
            WORD allies = player->allies & bit;
            if (allies)
                for (int k = 0; k < 16; k++)
                    if ((allies & (1 << k)) && g_players[k])
                        g_players[k]->make_neutrals(player->player_bit);
            player->make_neutrals(bit);
        }
        if (g_interface)
            g_interface->diplomacy_changed(number, other, BECAME_NEUTRAL);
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
                g_players[k]->make_allies(player->player_bit);
        player->make_allies(bit);
        make_all_due_next_tick();
    }
}

// The player offers the other an alliance (SetAlly's command): a
// computer's answers at once (ResearchAi::accepts_alliance_with), a person has
// the offer to answer (answer_alliance_offer)
extern "C" void __stdcall offer_alliance(int number, int other)
{
    if (g_players[number] && g_players[other]) {
        if (g_players[other]->control == PLAYER_COMPUTER) {
            if (g_players[other]->research_ai->accepts_alliance_with(number)) {
                ally(number, other);
                if (g_interface)
                    g_interface->diplomacy_changed(number, other, BECAME_ALLIES);
            } else if (g_interface)
                g_interface->diplomacy_changed(number, other, ALLIANCE_REFUSED);
        } else {
            g_players[number]->alliances_offered |= 1 << other;
            g_players[other]->set_alliance_offer(number, 1);
            if (g_interface)
                g_interface->diplomacy_changed(number, other, ALLIANCE_OFFERED);
        }
    }
}

// The player's offer of an alliance to the other answered: taken
// up if it was made, else taken back, refused unless accepted
extern "C" void __stdcall answer_alliance_offer(int number, int other, int accept)
{
    Player *player = g_players[number];
    if (player && g_players[other]) {
        if (accept && ((1 << other) & player->alliances_offered)
            && ((1 << number) & g_players[other]->alliances_received)) {
            clear(player->alliances_offered, other);
            g_players[other]->set_alliance_offer(number, 0);
            ally(number, other);
            if (g_interface)
                g_interface->diplomacy_changed(number, other, BECAME_ALLIES);
        } else {
            withdraw(player, number, other);
            if (!accept && g_interface)
                g_interface->diplomacy_changed(number, other, ALLIANCE_REFUSED);
        }
    }
}
