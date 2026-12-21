// Diplomacy between players: the commands the diplomacy natives give
// (SetEnemy 0x11d, SetNeutral 0x11e, SetAlly 0x11f) and the answer to an
// offer of an alliance (0x120), which FUN_004c96e0 carries out, and the
// players' bits they keep (Class_00730a1c +0x3c to +0x44, +0x6c to +0x84).
#include <windows.h>
#include <string.h>
#include "player.h"
#include "game.h"

// Set as alliances change (0x469920 is all it does)
extern "C" void FUN_00469920();

// The players by their bits made its allies: its friends are itself and
// them, and they're no longer its neutrals or enemies
void Class_00730a1c::FUN_0046fce0(WORD bits)
{
    if (!(field_30 & bits)) {
        field_3c |= bits;
        field_3e = field_3c | field_30;
        field_40 = ~field_3e;
        field_42 &= ~bits;
        field_44 &= ~bits;
        for (int level = 0; level < 4; level++)
            if (field_8[level])
                field_8[level]->field_24 = field_3e;
    }
}

// The players by their bits made its neutrals
void Class_00730a1c::FUN_0046fd40(WORD bits)
{
    if (!(field_30 & bits)) {
        field_3c &= ~bits;
        field_42 |= bits;
        field_3e = field_3c | field_30;
        field_40 = ~field_3e;
        field_44 &= ~bits;
        for (int level = 0; level < 4; level++)
            if (field_8[level])
                field_8[level]->field_24 = field_3e;
    }
}

// The players by their bits made its enemies
void Class_00730a1c::FUN_0046fda0(WORD bits)
{
    if (!(field_30 & bits)) {
        field_3c &= ~bits;
        field_42 &= ~bits;
        field_3e = field_3c | field_30;
        field_44 |= bits;
        field_40 = ~field_3e;
        for (int level = 0; level < 4; level++)
            if (field_8[level])
                field_8[level]->field_24 = field_3e;
    }
}

// The player's offer of an alliance to this one made (its bit and its
// number added) or taken back
void Class_00730a1c::FUN_004702b0(int player, int offered)
{
    if (offered)
        field_6e |= 1 << player;
    else
        field_6e &= ~(1 << player);
    int count = field_70.field_8;
    int i;
    for (i = 0; i < count; i++)
        if (player == field_70.field_4[i])
            break;
    if (offered) {
        if (i == count)
            field_70.add_sized(player);
    } else if (i < count)
        field_70.remove_at(i);
}

// An offer of an alliance between the two, either way, taken back (inline)
static __forceinline void clear(WORD &bits, int k)
{
    bits &= ~(1 << k);
}

static __forceinline void withdraw(Class_00730a1c *player, int number, int other)
{
    if ((1 << other) & player->field_6c)
        clear(player->field_6c, other);
    if ((1 << number) & DAT_00767a6c[other]->field_6e)
        DAT_00767a6c[other]->FUN_004702b0(number, 0);
}

// The player makes the other its enemy, and if they were allies the other
// makes it its enemy too (SetEnemy's command, 0x11d)
extern "C" void __stdcall FUN_0046fe00(int number, int other)
{
    Class_00730a1c *player = DAT_00767a6c[number];
    if (player && DAT_00767a6c[other]) {
        withdraw(player, number, other);
        player = DAT_00767a6c[number];
        WORD bit = (WORD)(1 << other);
        if (!(player->field_30 & bit)) {
            WORD allies = player->field_3c & bit;
            if (allies)
                for (int k = 0; k < 16; k++)
                    if ((allies & (1 << k)) && DAT_00767a6c[k])
                        DAT_00767a6c[k]->FUN_0046fda0(player->field_30);
            player->FUN_0046fda0(bit);
        }
        if (DAT_00767a68)
            DAT_00767a68->FUN_0048f790(number, other, 2);
    }
}

// The same, neutral (SetNeutral's command, 0x11e)
extern "C" void __stdcall FUN_0046ff00(int number, int other)
{
    Class_00730a1c *player = DAT_00767a6c[number];
    if (player && DAT_00767a6c[other]) {
        withdraw(player, number, other);
        player = DAT_00767a6c[number];
        WORD bit = (WORD)(1 << other);
        if (!(player->field_30 & bit)) {
            WORD allies = player->field_3c & bit;
            if (allies)
                for (int k = 0; k < 16; k++)
                    if ((allies & (1 << k)) && DAT_00767a6c[k])
                        DAT_00767a6c[k]->FUN_0046fd40(player->field_30);
            player->FUN_0046fd40(bit);
        }
        if (DAT_00767a68)
            DAT_00767a68->FUN_0048f790(number, other, 1);
    }
}

// The two made allies, each the other's (inline)
static __forceinline void ally(int number, int other)
{
    Class_00730a1c *player = DAT_00767a6c[number];
    WORD bit = (WORD)(1 << other);
    if (!(player->field_30 & bit)) {
        for (int k = 0; k < 16; k++)
            if ((bit & (1 << k)) && DAT_00767a6c[k])
                DAT_00767a6c[k]->FUN_0046fce0(player->field_30);
        player->FUN_0046fce0(bit);
        FUN_00469920();
    }
}

// The player offers the other an alliance (SetAlly's command, 0x11f): a
// player whose +0x48 is 2 answers at once (its +0x58's 0x576ee0), any
// other has the offer to answer (0x470130)
extern "C" void __stdcall FUN_00470000(int number, int other)
{
    if (DAT_00767a6c[number] && DAT_00767a6c[other]) {
        if (DAT_00767a6c[other]->field_48 == 2) {
            if (DAT_00767a6c[other]->field_58->FUN_00576ee0(number)) {
                ally(number, other);
                if (DAT_00767a68)
                    DAT_00767a68->FUN_0048f790(number, other, 0);
            } else if (DAT_00767a68)
                DAT_00767a68->FUN_0048f790(number, other, 4);
        } else {
            DAT_00767a6c[number]->field_6c |= 1 << other;
            DAT_00767a6c[other]->FUN_004702b0(number, 1);
            if (DAT_00767a68)
                DAT_00767a68->FUN_0048f790(number, other, 3);
        }
    }
}

// The player's offer of an alliance to the other answered (0x120): taken
// up if it was made, else taken back, refused unless accepted
extern "C" void __stdcall FUN_00470130(int number, int other, int accept)
{
    Class_00730a1c *player = DAT_00767a6c[number];
    if (player && DAT_00767a6c[other]) {
        if (accept && ((1 << other) & player->field_6c)
            && ((1 << number) & DAT_00767a6c[other]->field_6e)) {
            clear(player->field_6c, other);
            DAT_00767a6c[other]->FUN_004702b0(number, 0);
            ally(number, other);
            if (DAT_00767a68)
                DAT_00767a68->FUN_0048f790(number, other, 0);
        } else {
            withdraw(player, number, other);
            if (!accept && DAT_00767a68)
                DAT_00767a68->FUN_0048f790(number, other, 4);
        }
    }
}
