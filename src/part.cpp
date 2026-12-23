// A player's part in a level (Class_00733b90): its lists of buildings and
// vehicles, its money, its messages, the commands it carries out, and what
// it tells the game's interface, its AI and its player.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "unit.h"
#include "building.h"
#include "transport.h"
#include "command.h"
#include "lists.h"
#include "index.h"
#include "game.h"
#include "mission.h"
#include "arrays.h"
#include "params.h"
#include "serial.h"

// The null object a slot is set to as it's let go of: 0, in .rdata
static Class_0073d150 *const DAT_00733b8c = 0;

// How many of the world's ticks a second has (20)
extern "C" int DAT_00740f20;

// By message, whether it's said through the player's part that's shown when
// this one isn't
extern "C" int DAT_00749010[];

// The resources of a tile in money
extern "C" int DAT_0074119c;            // what ResourcesLeftInMoney divides by, and
extern "C" int DAT_007411a0;            // multiplies by
extern "C" int __cdecl FUN_0071e4c5(void (__cdecl *function)());   // the C runtime's atexit

// --- the lists --------------------------------------------------------------

static __forceinline Class_0072c744 *building_at(Class_0072bcd4 *list, int index)
{
    return static_cast<Class_0072c744 *>(list->field_4[index]);
}

// --- its fields -------------------------------------------------------------

void Class_00733b90::FUN_004c8100()
{
    field_4c = (DAT_00767a50 >> 6) & 0xff;
}

// The number of the lowest bit set, or 0
static __forceinline int bit_number(WORD bits)
{
    for (int i = 0; i < 16; i++)
        if (bits & (1 << i))
            return i;
    return 0;
}

extern "C" int __stdcall FUN_004c8120(WORD bits)
{
    return bit_number(bits);
}

static __forceinline void set_voice(Class_0073cc3c *&slot, Class_0073cc3c *voice)
{
    if (slot)
        slot->FUN_00675910();
    slot = voice;
}

void Class_00733b90::FUN_004c8230(Class_00730f90 *game)
{
    field_14 = game;
    if (field_8) {
        if (game)
            field_8->field_54 = 1;
        else
            field_8->field_54 = 0;
    }
}

Class_00730f90 *Class_00733b90::FUN_004c8260()
{
    return field_14;
}

void Class_00733b90::FUN_004c8270(Class_0073a940 *level, BYTE base)
{
    field_c = level;
    field_10 = level_index(level);
    field_24 = base;
}

int Class_00733b90::FUN_004c82c0()
{
    return field_10;
}

Class_0072bcd4 **Class_00733b90::FUN_004c82d0()
{
    return &field_28;
}

Class_0072bcd4 **Class_00733b90::FUN_004cb610()
{
    return &field_2c;
}

Class_0072bcd4 **Class_00733b90::FUN_004cb620()
{
    return &field_30;
}

Class_0072bcd4 **Class_00733b90::FUN_004cb630()
{
    return &field_34;
}

Class_0072bcd4 **Class_00733b90::FUN_004cb640()
{
    return &field_280;
}

Class_00733c60 **Class_00733b90::FUN_004cc930()
{
    return &field_38;
}

Class_00733c50 **Class_00733b90::FUN_004cd390()
{
    return &field_40;
}

Class_0072c744 *Class_00733b90::FUN_004cf3d0()
{
    return field_120;
}

Class_0072cd70 *Class_00733b90::FUN_004cf900()
{
    return &field_8->field_58->field_94[field_10];
}

int Class_00733b90::FUN_004cfa60(BYTE bits)
{
    return field_128 & bits;
}

// Whether an ally's part in the same level has its AI's bit 0
int Class_00733b90::FUN_004c9000()
{
    if (field_8->field_3c) {
        for (int i = 0; i < 16; i++)
            if ((field_8->field_3c & (1 << i)) && DAT_00767a6c[i]
                && DAT_00767a6c[i]->FUN_0046ded0(field_10)
                && DAT_00767a6c[i]->FUN_0046ded0(field_10)->field_12c
                && (DAT_00767a6c[i]->FUN_0046ded0(field_10)->field_12c->field_1c4 & 1))
                return 1;
    }
    return 0;
}

// Its player, whose bit, number and friends it keeps, and the voice of the
// player's race while the player has a part shown
void Class_00733b90::FUN_004c8150(Class_00730a1c *player)
{
    field_8 = player;
    if (player) {
        field_18 = player->field_30;
        field_1c = bit_number(field_18);
        field_20 = player->field_42;
        if (player->field_54) {
            int entry = -1;
            switch (player->field_2c) {
            case 1:
                entry = DAT_00767ac0.FUN_004ba710(0xb);
                break;
            case 2:
                entry = DAT_00767ac0.FUN_004ba710(0xa);
                break;
            case 3:
                entry = DAT_00767ac0.FUN_004ba710(0xc);
                break;
            }
            if (entry != -1)
                set_voice(field_d8, FUN_00675a30(entry));
            else
                set_voice(field_d8, (Class_0073cc3c *)DAT_00733b8c);
        } else
            set_voice(field_d8, (Class_0073cc3c *)DAT_00733b8c);
    }
    // The commands a script has to enable
    if (field_288.FUN_0052e210(0x12c) == -1)
        field_288.FUN_0052e030(0x12c);
    if (field_288.FUN_0052e210(0x13a) == -1)
        field_288.FUN_0052e030(0x13a);
    if (field_288.FUN_0052e210(0x13b) == -1)
        field_288.FUN_0052e030(0x13b);
    if (field_288.FUN_0052e210(0x13c) == -1)
        field_288.FUN_0052e030(0x13c);
    if (field_288.FUN_0052e210(0x13d) == -1)
        field_288.FUN_0052e030(0x13d);
    if (field_288.FUN_0052e210(0x13e) == -1)
        field_288.FUN_0052e030(0x13e);
    if (field_288.FUN_0052e210(0x13f) == -1)
        field_288.FUN_0052e030(0x13f);
    LS_004d0bc0(0x140, 0);
    LS_004d0bc0(0x141, 0);
    LS_004d0bc0(0x142, 0);
    LS_004d0bc0(0x143, 0);
    LS_004d0bc0(0x144, 0);
    LS_004d0bc0(0x145, 0);
    LS_004d0bc0(0x146, 0);
    LS_004d0bc0(0x147, 0);
    LS_004d0bc0(0x148, 0);
    LS_004d0bc0(0x149, 0);
}

// --- money ------------------------------------------------------------------

void Class_00733b90::FUN_004c9090(int amount, int reason)
{
    field_48 += amount;
    field_134.field_0[reason] += amount;
    field_134.field_0[0] += amount;
}

void Class_00733b90::FUN_004c90d0(int amount, int reason)
{
    field_48 += amount;
    field_134.field_0[reason] -= amount;
    field_134.field_0[4] -= amount;
}

// Paid out, by reason, and 0x4c9220's gain: inline where 0x4ca760 has both
static __forceinline void pay(Class_00733b90 *part, int amount, int reason)
{
    part->field_48 -= amount;
    part->field_134.field_0[reason] += amount;
    part->field_134.field_0[4] += amount;
}

static __forceinline void gain(Class_00733b90 *part, int amount)
{
    part->field_48 += amount;
    part->field_134.field_0[2] += amount;
    part->field_134.field_0[0] += amount;
}

void Class_00733b90::FUN_004c9110(int amount, int reason)
{
    pay(this, amount, reason);
}

void Class_00733b90::FUN_004c9150(int amount)
{
    field_48 -= amount;
}

int Class_00733b90::FUN_004c9170(int amount)
{
    if (field_8->LS_0054c0a0()) {
        if (field_8->FUN_004734c0() >= amount) {
            field_8->FUN_004734d0(amount);
            return amount;
        }
        return 0;
    }
    return amount;
}

void Class_00733b90::FUN_004c91c0(int amount)
{
    if (field_8->LS_0054c0a0())
        field_8->FUN_004734f0(amount);
}

void Class_00733b90::FUN_004c91f0(int amount)
{
    field_48 -= amount;
    field_134.field_0[0] -= amount;
    field_134.field_0[2] -= amount;
}

// The money it has, and what its buildings of the kinds 0xb and 0x1f hold
int Class_00733b90::FUN_004c9280()
{
    int held = 0;
    int i = -1;
    while (List<Inline>::next_live(field_2c, i)) {
        Class_0072c744 *building = building_at(field_2c, i);
        if (building->field_fc == 0xb || building->field_fc == 0x20)
            held += building->field_21c;
    }
    return field_48 + held;
}

int Class_00733b90::FUN_004c9540()
{
    int others_ac = field_134.field_118 - field_134.field_ac[field_1c];
    int others_6c = field_134.field_114 - field_134.field_6c[field_1c];
    int score = (field_134.field_54 + field_134.field_3c * 2 + others_ac) * 2
        - (field_134.field_ac[field_1c] + field_134.field_6c[field_1c]) * 3
        + (others_6c + field_134.field_50 * 2) * 5 + field_134.field_58;
    if (others_6c + others_ac > field_134.field_54 + field_134.field_3c)
        score += (others_6c - field_134.field_54 - field_134.field_3c + others_ac) * 4;
    return score;
}

int __stdcall Class_00733b90::FUN_004c95d0(int time)
{
    if (time > 0x46 && time <= 0x5f)
        return (time - 0x46) * 100 / 25;
    if (time > 0xb4 && time <= 0xd2)
        return (0xd2 - time) * 100 / 30;
    if (time > 0x5f && time <= 0xb4)
        return 100;
    return 0;
}

// --- its player's research --------------------------------------------------

void Class_00733b90::FUN_004c9660(Class_0072c744 *lab)
{
    field_8->FUN_0046e2f0(lab);
}

void Class_00733b90::FUN_004c9680(Class_0072c744 *lab)
{
    field_8->FUN_0046e680(lab);
}

Class_0072cd70 *Class_00733b90::FUN_004c96a0()
{
    return field_8->FUN_0046eef0();
}

Class_00730a48 *Class_00733b90::FUN_004c96b0()
{
    return field_8->FUN_0046ef00();
}

int Class_00733b90::FUN_004c96c0(int time)
{
    return field_8->FUN_0046f0d0(time);
}

// --- the commands -----------------------------------------------------------

// A command to the player carried out: the research queue (0x116 to 0x118),
// the production records (0x119, 0x11a), a unit's own (0x11b, 0x11c),
// diplomacy (0x11d to 0x120), money for an ally (0x122) and the transports'
// (0x124 to 0x126)
int Class_00733b90::FUN_004c96e0(Class_0072dd94 *command)
{
    switch (command->field_c) {
    case 0x152:
        field_8->FUN_0046e880(command->field_18);
        return 1;
    case 0x153:
        field_8->FUN_0046ea90(command->field_18);
        return 1;
    case 0x154:
        field_8->FUN_0046ec50(command->field_18);
        return 1;
    case 0x155:
        field_8->FUN_0046f8c0(command->field_18);
        return 1;
    case 0x156:
        field_8->FUN_0046f910(command->field_18,
                              (((((command->field_10[3] << 8) + command->field_10[2]) << 8)
                                + command->field_10[1]) << 8) + command->field_10[0]);
        return 1;
    case 0x157:
        if (command->field_24 && (command->field_24->field_4 & 2)
            && (command->field_24->FUN_00404110() & 0x10101) == 0x10101)
            static_cast<Class_0072c744 *>(command->field_24)->FUN_00410d60(
                command->field_10[0], command->field_10[1], command->field_1c,
                command->field_20);
        return 1;
    case 0x158:
        if (command->field_24 && (command->field_24->field_4 & 2)
            && (command->field_24->FUN_00404110() & 0x10101) == 0x10101)
            static_cast<Class_0072c744 *>(command->field_24)->FUN_00411b30(command->field_18);
        return 1;
    case 0x160:
    case 0x161:
        field_8->FUN_00471870(command, this);
        return 1;
    case 0x162:
        field_8->FUN_00472070(command->field_10[0], command->field_1c);
        return 1;
    case 0x163:
        field_8->field_294 = command->field_10[0];
        return 1;
    case 0x164:
        field_8->field_298 = command->field_10[0];
        return 1;
    case 0x165:
        LS_004c9dd0();
        return 1;
    case 0x159:
        FUN_0046fe00(command->field_10[0], command->field_10[1]);
        return 1;
    case 0x15a:
        FUN_0046ff00(command->field_10[0], command->field_10[1]);
        return 1;
    case 0x15b:
        FUN_00470000(command->field_10[0], command->field_10[1]);
        return 1;
    case 0x15c:
        FUN_00470130(command->field_10[0], command->field_10[1], command->field_10[3]);
        return 1;
    case 0x15e:
        FUN_004ca760(command->field_10[0], command->field_18);
        return 1;
    }
    return 0;
}

// An amount of money given to an ally's part in the same level, no more
// than there is
void Class_00733b90::FUN_004ca760(int player, int amount)
{
    if (field_8->field_290 && (field_8->field_3c & (1 << player))) {
        if (field_48 < amount)
            amount = field_48;
        if (amount > 0 && DAT_00767a6c[player]
            && DAT_00767a6c[player]->FUN_0046ded0(field_10)) {
            pay(this, amount, 13);
            gain(DAT_00767a6c[player]->FUN_0046ded0(field_10), amount);
        }
    }
}

// --- messages ---------------------------------------------------------------

void Class_00733b90::FUN_004cb390(Class_0073cc3c *voice, int message, int a)
{
    if (message != -1 && voice && field_50.FUN_0054fa70(message)
        && !(field_c->field_20->field_7c & 4))
        FUN_00675530(0, voice, message, a);
}

void Class_00733b90::FUN_004cb3d0(Class_0073cc3c *voice, int message,
                                  const Type_004127b0 *position, int a)
{
    if (message != -1 && voice && field_50.FUN_0054fa70(message)
        && !(field_c->field_20->field_7c & 4)) {
        field_8->FUN_00473420(position);
        FUN_00675530(0, voice, message, a);
    }
}

// A message said, if it's long enough since it last was: through the
// player's part that's shown, for those that ask for it, and after three
// seconds if another was said since
extern "C" int LSDAT_00a60fb0;            // while set, the messages 9 to 11 aren't spoken

void Class_00733b90::FUN_004cb420(int message, int wait)
{
    if (field_14) {
        if (field_50.FUN_0054fab0(message)) {
            if (wait && field_dc + DAT_00740f20 * 3 > DAT_00767a50) {
                field_e0.add(message, field_dc + DAT_00740f20 * 3 - DAT_00767a50);
                return;
            }
            field_dc = DAT_00767a50;
            if (field_d8 && (message < 9 || message > 11 || !LSDAT_00a60fb0)
                && !(field_c->field_20->field_7c & 8))
                FUN_006755b0(field_d8, message);
        }
    } else if (DAT_00749010[message] && field_8->field_54
               && !(field_c->field_20->field_7c & 8)) {
        for (int level = 0; level < 4; level++)
            if (field_8->FUN_0046ded0(level) && field_8->FUN_0046ded0(level)->field_14) {
                field_8->FUN_0046ded0(level)->FUN_004cb420(message, wait);
                return;
            }
    }
}

void Class_00733b90::FUN_004cb510(int message, const Type_004127b0 *position, int wait)
{
    if (field_14) {
        if (field_50.FUN_0054fab0(message)) {
            field_8->FUN_00473420(position);
            if (wait && field_dc + DAT_00740f20 * 3 > DAT_00767a50) {
                field_e0.add(message, field_dc + DAT_00740f20 * 3 - DAT_00767a50);
                return;
            }
            field_dc = DAT_00767a50;
            if (field_d8 && (message < 9 || message > 11 || !LSDAT_00a60fb0)
                && !(field_c->field_20->field_7c & 8))
                FUN_006755b0(field_d8, message);
        }
    } else if (DAT_00749010[message] && field_8->field_54
               && !(field_c->field_20->field_7c & 8)) {
        for (int level = 0; level < 4; level++)
            if (field_8->FUN_0046ded0(level) && field_8->FUN_0046ded0(level)->field_14) {
                field_8->FUN_0046ded0(level)->FUN_004cb510(message, position, wait);
                return;
            }
    }
}

// --- the game's interface ---------------------------------------------------

Class_00730a68 *Class_00733b90::FUN_004cb650()
{
    return &field_8->field_d8;
}

void Class_00733b90::FUN_004cb660()
{
    if (field_14)
        field_14->FUN_00489560();
}

void Class_00733b90::FUN_004cc8e0(int a, int b, int c, int d, int e, Class_0073d150 *f)
{
    field_12c->FUN_00585140(a, b, c, d, e, f);
}

void Class_00733b90::FUN_004cc910(Class_0072c744 *building, int a)
{
    if (field_14)
        field_14->FUN_00489510(building, a);
}

void Class_00733b90::FUN_004cdb90(int id)
{
    if (field_14)
        field_14->FUN_00489a40(id);
}

void Class_00733b90::FUN_004cdbb0(Class_0072b6fc *unit, int a)
{
    if (field_14)
        field_14->FUN_00489aa0(unit, a);
}

void Class_00733b90::FUN_004cdbd0()
{
    if (field_14)
        field_14->FUN_00489b50();
}

void Class_00733b90::FUN_004cdbe0(int entry, int enabled)
{
    if (field_14)
        field_14->FUN_00489ba0(entry, enabled);
}

void Class_00733b90::FUN_004cdc00(int item, int enabled)
{
    if (field_14)
        field_14->FUN_005e4480(item, enabled);
}

// --- its buildings ----------------------------------------------------------

void Class_00733b90::FUN_004cda70(int id, int other, int change)
{
    int i = -1;
    while (List<Inline>::next_live(field_2c, i))
        building_at(field_2c, i)->FUN_0042f650(id, other, change);
    if (field_14)
        field_14->FUN_004899d0(id, other, change);
}

int Class_00733b90::FUN_004ce120()
{
    int i = -1;
    int sum = 0;
    while (List<Inline>::next_live(field_28, i))
        sum += building_at(field_28, i)->FUN_00422d30();
    return sum;
}

int Class_00733b90::FUN_004cf2d0()
{
    int count = 0;
    int i = -1;
    while (List<Inline>::next_live(field_2c, i))
        if (building_at(field_2c, i)->field_fc == 0x1d)
            count++;
    return count;
}

void Class_00733b90::FUN_004cf960(int enabled)
{
    field_124 = enabled;
    int i = -1;
    while (List<Inline>::next_live(field_2c, i))
        building_at(field_2c, i)->FUN_00423d00(enabled);
}

int Class_00733b90::FUN_004d0190()
{
    int count = 0;
    int i = -1;
    while (List<Inline>::next_live(field_40, i))
        if ((field_40->field_4[i]->FUN_00404110() & 0x4c00101) == 0x4c00101
            && static_cast<Class_0072b6fc *>(field_40->field_4[i])->field_9a != 0x400)
            count++;
    return count;
}

int Class_00733b90::FUN_004d02c0()
{
    int count = 0;
    int i = -1;
    while (List<Inline>::next_live(field_40, i))
        if ((field_40->field_4[i]->FUN_00404110() & 0x10c00101) == 0x10c00101
            && static_cast<Class_0072b6fc *>(field_40->field_4[i])->field_9a != 0x400)
            count++;
    return count;
}

int Class_00733b90::FUN_004d03f0()
{
    int count = 0;
    int i = -1;
    while (List<Inline>::next_live(field_2c, i)) {
        Class_0072c744 *building = building_at(field_2c, i);
        if ((building->field_fc == 9 || building->field_fc == 0x1f || building->field_fc == 0x20)
            && building->field_110 && building->field_114)
            count++;
    }
    return count;
}

int Class_00733b90::FUN_004d0520()
{
    int count = 0;
    int i = -1;
    while (List<Inline>::next_live(field_2c, i)) {
        Class_0072c744 *building = building_at(field_2c, i);
        if ((building->field_fc == 0xb || building->field_fc == 0x20)
            && building->field_110 && building->field_114)
            count++;
    }
    return count;
}

static __forceinline bool works(const Class_0072c744 *building)
{
    return building->field_110 && building->field_114;
}

static __forceinline bool is_refinery(const Class_0072c744 *building)
{
    return (building->field_fc == 0xb || building->field_fc == 0x20) && works(building);
}

// How many of its buildings are refineries that work
static __forceinline int refineries(Class_00733b90 *part)
{
    int count = 0;
    int i = -1;
    while (((Type_00455890 *)&part->field_2c)->FUN_00455890(&i))
        if (is_refinery(building_at(part->field_2c, i)))
            count++;
    return count;
}

static __forceinline int mines(Class_00733b90 *part)
{
    int count = 0;
    int i = -1;
    while (((Type_00455890 *)&part->field_2c)->FUN_00455890(&i)) {
        Class_0072c744 *building = building_at(part->field_2c, i);
        if ((building->field_fc == 9 || building->field_fc == 0x1f || building->field_fc == 0x20)
            && works(building))
            count++;
    }
    return count;
}

static __forceinline int harvesters(Class_00733b90 *part)
{
    int count = 0;
    int i = -1;
    while (((Type_00455890 *)&part->field_40)->FUN_00455890(&i))
        if ((part->field_40->field_4[i]->FUN_00404110() & 0x4c00101) == 0x4c00101
            && static_cast<Class_0072b6fc *>(part->field_40->field_4[i])->field_9a != 0x400)
            count++;
    return count;
}

// Whether it has what mining takes, by its player's race
static __forceinline int can_mine(Class_00733b90 *part)
{
    switch (part->field_8->field_2c) {
    case 3:
        return part->FUN_004d0520() > 0;
    case 2:
        if (refineries(part) > 0 && mines(part) > 0 && part->FUN_004d02c0() > 0)
            return 1;
        break;
    case 1:
        if (refineries(part) > 0 && harvesters(part) > 0)
            return 1;
        break;
    }
    return 0;
}

// What its refineries hold
static __forceinline int held(Class_00733b90 *part)
{
    int sum = 0;
    int i = -1;
    while (((Type_00455890 *)&part->field_2c)->FUN_00455890(&i)) {
        Class_0072c744 *building = building_at(part->field_2c, i);
        if (is_refinery(building))
            sum += building->field_218 + building->field_21c;
    }
    return sum;
}

static __forceinline int worth(Class_00733b90 *part)
{
    int resources, count;
    switch (part->field_8->field_2c) {
    case 2:
    case 3:
        resources = part->FUN_004cfcc0(&count);
        break;
    default:
        return 0;
    case 1:
        resources = part->FUN_004cfba0();
        break;
    }
    int loads;
    if (resources % DAT_0074119c)
        loads = resources / DAT_0074119c + 1;
    else
        loads = resources / DAT_0074119c;
    return DAT_007411a0 * loads + part->field_48 + held(part);
}

// Whether it has money to send, and how much: its own, what its refineries
// hold, and what the resources left for it to mine are worth
int Class_00733b90::FUN_004d0640(int *money)
{
    *money = 0;
    if (!can_mine(this))
        return 0;
    int sum = worth(this);
    *money = sum;
    return sum > 0;
}

// --- the orbit's lists ------------------------------------------------------

void Class_00733b90::FUN_004ce220(Class_0072c744 *building)
{
    field_8->FUN_00470410(building);
}

void Class_00733b90::FUN_004ce240(Class_0072b6fc *a, Class_0072c744 *b, int c)
{
    field_8->FUN_004706b0(a, b, c);
}

void Class_00733b90::FUN_004ce260(Class_0072b6fc *a)
{
    field_8->FUN_004709e0(a);
}

void Class_00733b90::FUN_004ce280(Class_0072b6fc *a)
{
    field_8->FUN_00471430(a);
}

void Class_00733b90::FUN_004ce2a0(Class_0072b6fc *a)
{
    field_8->FUN_00471490(a);
}

void Class_00733b90::FUN_004ce2c0(Class_0072c744 *building)
{
    field_8->FUN_00471650(building);
}

void Class_00733b90::FUN_004ce2e0(Class_0072b6fc *a, int b, int c, int d, int e)
{
    field_8->FUN_00472170(a, b, c, d, e);
}

void Class_00733b90::FUN_004ce310(Class_0072b6fc *a, int count, int speed)
{
    field_8->FUN_004725e0(a, count, speed);
}

void Class_00733b90::LS_004ce970(Class_0072b6fc *vehicle)
{
    field_8->LS_00473b60(vehicle);
}

void Class_00733b90::LS_004cff70(int player)
{
    field_8->LS_00475760(player, this);
}

void Class_00733b90::FUN_004ce330(int a, int x, int y, int z, int angle, int number,
                                  Class_0073d150 *orderer)
{
    field_8->FUN_00472650(a, x, y, z, angle, number, orderer);
}

void Class_00733b90::FUN_004cf5a0(Class_0072b6fc *a)
{
    field_8->FUN_00472bf0(a);
}

int Class_00733b90::FUN_004cf5c0(Class_00733b90 *from, Class_00733b90 *to)
{
    return field_8->FUN_00472e90(from, to);
}

// --- its lists' elements ----------------------------------------------------

// A unit's cost, less what it lacks of its shield, and those of what it
// carries: a unit with bit 0 of its slot 294, or of the kind 0x8c00101
extern "C" int __stdcall FUN_004cba20(Class_0072b6fc *unit)
{
    int cost = unit->field_10[4];
    int shield = unit->field_10[25];
    if (shield != -1 && unit->field_a8 != -1) {
        shield = (shield & 0xffff0000) + unit->field_a8;
        if (shield != -1)
            cost += DAT_00767ac0.field_4.field_4[shield >> 16].entry((WORD)shield)->field_18->word
                - unit->field_b4;
    }
    for (int i = 0; i < 4; i++) {
        Class_00730aec *carried = unit->FUN_005463a0(i);
        if (carried) {
            cost += carried->field_10[4];
            carried = carried->FUN_005463a0(0);
            if (carried)
                cost += carried->field_10[4];
        }
    }
    return cost;
}

// A vehicle added: made (kind 0), there from the start (1), given (2) or
// come from another level (3)
// The same for a unit that counts as military, 0 for another
static __forceinline int military_cost(Class_0072b6fc *unit)
{
    if ((unit->FUN_00546c40_s294() & 1) || (unit->FUN_00404110() & 0x8c00101) == 0x8c00101)
        return FUN_004cba20(unit);
    return 0;
}
extern "C" int __stdcall LS_004cc3f0(Class_0072b6fc *unit)
{
    return military_cost(unit);
}

void Class_00733b90::FUN_004cb670(Class_0072b6fc *vehicle, int kind, Class_0073d150 *building)
{
    if (!field_40)
        field_40 = new_array(field_40);
    add(field_40, vehicle);
    int amount;
    switch (kind) {
    case 0:
        if (field_8->LS_0054c0a0() && (amount = LS_004cc3f0(vehicle)) > 0)
            field_8->FUN_004734d0(amount);
    case 1:
        field_134.field_54++;
        break;
    case 2:
        field_134.field_58++;
        if (field_8->LS_0054c0a0() && (amount = military_cost(vehicle)) > 0)
            field_8->FUN_004734d0(amount);
        break;
    case 3:
        field_134.field_5c++;
        if (field_8->LS_0054c0a0() && (amount = military_cost(vehicle)) > 0)
            field_8->FUN_004734d0(amount);
        break;
    }
    if (field_12c)
        field_12c->FUN_00583fd0(vehicle, building);
    if (field_14) {
        field_14->FUN_004897c0(vehicle, kind, building);
        return;
    }
    if (field_8->field_54) {
        for (int level = 0; level < 4; level++)
            if (field_8->FUN_0046ded0(level) && field_8->FUN_0046ded0(level)->field_14) {
                Class_00733b90 *shown = field_8->FUN_0046ded0(level);
                shown->field_14->FUN_004897c0(vehicle, kind, building);
                return;
            }
    }
}

void Class_00733b90::FUN_004cb810(Class_0072b6fc *vehicle, int kind)
{
    Class_0073d150 *held = 0;
    int i = -1;
    while (List<ByDeleting>::next_live(field_40, i)) {
        hold(held, field_40->field_4[i]);
        if (held == vehicle) {
            ((Type_00455890 *)&field_40)->FUN_0056cbf0(i);
            break;
        }
    }
    int amount;
    switch (kind) {
    case 0:
        field_134.field_60++;
        field_134.field_ec[vehicle->field_ba]++;
        if (field_8->LS_0054c0a0() && (amount = military_cost(vehicle)) > 0)
            field_8->FUN_004734f0(amount);
        break;
    case 1:
        field_134.field_64++;
        if (field_8->LS_0054c0a0() && (amount = military_cost(vehicle)) > 0)
            field_8->FUN_004734f0(amount);
        break;
    case 2:
        field_134.field_68++;
        if (field_8->LS_0054c0a0() && (amount = military_cost(vehicle)) > 0)
            field_8->FUN_004734f0(amount);
        break;
    }
    if (field_12c)
        field_12c->FUN_00585ed0(vehicle);
    if (field_14)
        field_14->FUN_00489820(vehicle);
    release(held);
}

void Class_00733b90::FUN_004cbae0(Class_0072c744 *building)
{
    if (!field_2c) {
        Class_0072bcd4 *array = (Class_0072bcd4 *)FUN_006f32e0(sizeof(Class_0072bcd4));
        field_2c = array ? array->FUN_0046c640() : 0;
    }
    add(field_2c, building);
    if (field_14)
        field_14->FUN_004892c0(building);
    if (building->field_fc == 0x1c)
        field_8->FUN_00470360(building);
    if (building->field_fc == 8 && field_f4.field_8 > 0) {
        int count = field_f4.field_8;
        for (int i = 0; i < count; i++) {
            Class_0073d150 *object = field_f4.field_4[i];
            if (object->field_4 & 2)
                building->FUN_004313d0(object, -1, 0);
        }
        field_f4.FUN_0056cee0(0, -1, 1);
    }
    if (building->field_fc == 0x1d) {
        if (!field_120) {
            hold(field_120, building);
            field_120->FUN_004346c0(1);
        }
        if (field_24 == 1 && !field_8->field_170) {
            Class_007398f0 *transport = static_cast<Class_007398f0 *>(
                FUN_00475550(building->field_10[0x110 / 4], this, 1));
            transport->FUN_00558900(building);
            field_8->FUN_00472e40(transport);
            release(transport);
        }
    }
    if (field_12c)
        field_12c->FUN_00585110(building);
}

void Class_00733b90::FUN_004cbca0(Class_0072c744 *building)
{
    Class_0073d150 *held = 0;
    int i = -1;
    while (List<ByDeleting>::next_live(field_2c, i)) {
        hold(held, field_2c->field_4[i]);
        if (held == building) {
            ((Type_00455890 *)&field_2c)->FUN_0056cbf0(i);
            break;
        }
    }
    if (field_14)
        field_14->FUN_00489310(building);
    if (building->field_fc == 0x1c)
        field_8->FUN_004703b0(building);
    if (building->field_fc == 0x1d && field_120 == building) {
        clear(field_120, DAT_00733b8c);
        int j = -1;
        while (List<ByDestructor>::next_live(field_2c, j))
            if (building_at(field_2c, j)->field_fc == 0x1d) {
                hold(field_120, building_at(field_2c, j));
                field_120->FUN_004346c0(1);
                break;
            }
    }
    if (field_12c)
        field_12c->FUN_00585ab0(building);
    release(held);
}

void Class_00733b90::FUN_004cbf60(Class_0072c744 *carrier, Class_0072c744 *building, int told)
{
    if (!field_30)
        field_30 = new_array(field_30);
    add(field_30, building);
    if (told && carrier)
        field_12c->FUN_00586120(carrier, building);
    if (field_14)
        field_14->FUN_00489490(building);
}

void Class_00733b90::FUN_004cc020(Class_0072c744 *, Class_0072c744 *building)
{
    Class_0073d150 *held = 0;
    int i = -1;
    while (List<Inline>::next_live(field_30, i)) {
        hold(held, field_30->field_4[i]);
        if (held == building) {
            List<ByDeleting>::remove(field_30, i);
            break;
        }
    }
    if (field_14)
        field_14->FUN_004894d0(building);
    release(held);
}

void Class_00733b90::FUN_004cc440(Class_0073d150 *object)
{
    Class_0073d150 *held = 0;
    int i = -1;
    while (List<Inline>::next_live(field_34, i)) {
        hold(held, field_34->field_4[i]);
        if (held == object) {
            List<Inline>::remove(field_34, i);
            break;
        }
    }
    release(held);
}

void Class_00733b90::FUN_004cc640(Class_0072c744 *building)
{
    if (!field_280)
        field_280 = new_array(field_280);
    add(field_280, building);
    if (field_14)
        field_14->FUN_00489490(building);
}

void Class_00733b90::FUN_004cc6f0(Class_0072c744 *building)
{
    Class_0073d150 *held = 0;
    int i = -1;
    while (List<Inline>::next_live(field_280, i)) {
        hold(held, field_280->field_4[i]);
        if (held == building) {
            List<ByDeleting>::remove(field_280, i);
            break;
        }
    }
    if (field_14)
        field_14->FUN_004894d0(building);
    release(held);
}

// A unit with a list, put before the first with a higher +0x158, or the same
// and a higher entry
void Class_00733b90::FUN_004cd3a0(Class_00733594 *unit)
{
    Class_00733c60 *array = field_38;
    if (!array) {
        if (!field_38) {
            Class_00733c60 *made = (Class_00733c60 *)FUN_006f32e0(sizeof(Class_00733c60));
            field_38 = made ? made->FUN_004d2140() : 0;
        }
        add(field_38, unit);
    } else {
        int count = array->field_8;
        for (int i = 0; i < count; i++) {
            Class_00733594 *other = array->field_4[i];
            if (unit->field_158 < other->field_158
                || (unit->field_158 == other->field_158 && unit->field_c < other->field_c)) {
                insert_at(array, i, unit);
                goto added;
            }
        }
        if (!field_38)
            field_38 = new_array(field_38);
        add(field_38, unit);
    }
added:
    if (field_14)
        field_14->FUN_00489570(unit);
}

void Class_00733b90::FUN_004cd620(Class_00733594 *unit)
{
    Class_00733594 *held = 0;
    int i = -1;
    while (List<Inline>::next_live(field_38, i)) {
        hold(held, field_38->field_4[i]);
        if (held == unit) {
            List<ByDeleting>::remove(field_38, i);
            break;
        }
    }
    if (field_14)
        field_14->FUN_004895c0(held);
    release(held);
}

// A research item its player now has
void Class_00733b90::FUN_004cd800(int item, int a)
{
    int i = -1;
    while (List<ByDestructor>::next_live(field_2c, i))
        building_at(field_2c, i)->FUN_0042f5e0(item);
    i = -1;
    while (List<ByDestructor>::next_live(field_30, i))
        building_at(field_30, i)->FUN_0042f5e0(item);
    i = -1;
    while (List<ByDestructor>::next_live(field_280, i))
        building_at(field_280, i)->FUN_0042f5e0(item);
    if (field_14)
        field_14->FUN_00489840(item, a);
    if (a == 0) {
        field_134.field_50++;
        if (field_8->field_14c[field_10] > 0)
            FUN_004cb420(8, 0);
    }
}

void Class_00733b90::FUN_004ce070(Class_00730aec *object, int value)
{
    for (Type_004ce070 *values = field_44; values; values = values->field_1c)
        if (((values->field_0 ^ object->field_c) & 0xffff0000) == 0) {
            if (values) {
                int index = values->field_4.index_of(value);
                if (index != -1)
                    values->field_4.remove_at(index);
            }
            return;
        }
}

// The building of kind 0x1d chosen, or another instead of it: whether one was
int Class_00733b90::FUN_004cf3e0(Class_0072c744 *building, int chosen)
{
    if (chosen) {
        if (field_120)
            field_120->FUN_004346c0(0);
        hold(field_120, building);
        return 1;
    }
    int i = -1;
    while (List<Inline>::next_live(field_2c, i))
        if (building_at(field_2c, i) != building && building_at(field_2c, i)->field_fc == 0x1d) {
            hold(field_120, building_at(field_2c, i));
            field_120->FUN_004346c0(1);
            return 1;
        }
    return 0;
}

void Class_00733b90::FUN_004cf8a0(Class_0072c744 *building)
{
    Class_007398f0 *transport = static_cast<Class_007398f0 *>(
                FUN_00475550(building->field_10[0x110 / 4], this, 1));
    transport->FUN_00558900(building);
    field_8->FUN_00472e40(transport);
    release(transport);
}

// The bits of the AI's +0x1c4 a bit of +0x128 stands for
static __forceinline int ai_bits(BYTE bit)
{
    switch (bit) {
    case 1:
        return 0x1000;
    case 2:
        return 2;
    case 4:
        return 0x20000000;
    case 8:
        return 0x2000;
    default:
        return 0;
    }
}

int Class_00733b90::FUN_004cfa80(BYTE bit, int set)
{
    if (set) {
        field_128 |= bit;
        return 1;
    }
    field_128 &= ~bit;
    field_12c->FUN_0058e010(ai_bits(bit), 0);
    return 1;
}

int Class_00733b90::FUN_004cfb30(BYTE bit, int set)
{
    field_12c->FUN_0058e010(ai_bits(bit), set);
    return 1;
}

// The resources left in the cells of the level its player hasn't seen
int Class_00733b90::FUN_004cfba0()
{
    int sum = 0;
    int left = field_c->field_8.left >> 2;
    int top = field_c->field_8.top >> 2;
    int right = (field_c->field_8.right - 1) >> 2;
    int bottom = (field_c->field_8.bottom - 1) >> 2;
    for (int y = top; y <= bottom; y++)
        for (int x = left; x <= right; x++) {
            WORD bits = DAT_00767f70[0][y][x];
            WORD seen = field_8->field_30 & bits;
            if (!seen) {
                RECT cell;
                cell.top = y * 4;
                cell.left = x * 4;
                cell.bottom = cell.top + 3;
                cell.right = cell.left + 3;
                for (int row = cell.top; row <= cell.bottom; row++)
                    for (int tile = cell.left; tile <= cell.right; tile++)
                        sum += DAT_009bc8b8[row][tile];
            }
        }
    return sum;
}

// 0x4cfcc0's: the tiles the mines can reach, kept between its calls
extern "C" Class_007309b0 DAT_0076cf48;
extern "C" BYTE DAT_0076cf5c;               // bit 0 once it's made
extern "C" BYTE DAT_0078c0a0[256][256];     // the tiles counted already

void __cdecl FUN_004cffa0()
{
    destruct_array(&DAT_0076cf48, &Class_007309c0::vftable, DAT_0076cf48.field_4);
}

// What's left for the mines its buildings have, and how many mines: each
// one's own (0x423600) while there's one, else the resources within three
// tiles of any, each tile counted once
int Class_00733b90::FUN_004cfcc0(int *mines)
{
    if (!(DAT_0076cf5c & 1)) {
        DAT_0076cf5c |= 1;
        construct_array(&DAT_0076cf48);
        FUN_0071e4c5(FUN_004cffa0);
    }
    if (DAT_0076cf48.field_8 > 0)
        DAT_0076cf48.field_8 = 0;
    Inline_006ffa90 near_it;
    *mines = 0;
    int kind;
    switch (field_8->field_2c) {
    case 1:
        return 0;
    case 2:
        kind = 9;
        break;
    case 3:
        kind = 0x20;
        break;
    default:
        return 0;
    }
    int sum = 0;
    int i = -1;
    while (List<ByDeleting>::next_live(field_2c, i)) {
        Class_0072c744 *building = building_at(field_2c, i);
        if (building->field_fc == kind && building->field_110 && building->field_114) {
            int left_there = building->FUN_00423600();
            if (left_there > 0) {
                sum += left_there;
                ++*mines;
                Class_0073a940 *level = field_c;
                int x = building->field_24.tile_x();
                int y = building->field_24.tile_y();
                near_it.left = x - 3;
                if (near_it.left < level->field_8.left)
                    near_it.left = level->field_8.left;
                near_it.top = y - 3;
                if (near_it.top < level->field_8.top)
                    near_it.top = level->field_8.top;
                near_it.right = x + 3;
                if (near_it.right >= level->field_8.right)
                    near_it.right = level->field_8.right - 1;
                near_it.bottom = y + 3;
                if (near_it.bottom >= level->field_8.bottom)
                    near_it.bottom = level->field_8.bottom - 1;
                int index = DAT_0076cf48.field_8;
                DAT_0076cf48.FUN_0046afc0(index + 1, -1, 1);
                DAT_0076cf48.field_4[index] = near_it;
            }
        }
    }
    if (*mines <= 1)
        return sum;
    memset(DAT_0078c0a0, 0, sizeof DAT_0078c0a0);
    int resources = 0;
    for (int k = 0; k < DAT_0076cf48.field_8; k++)
        for (int y = DAT_0076cf48.field_4[k].top; y <= DAT_0076cf48.field_4[k].bottom; y++)
            for (int x = DAT_0076cf48.field_4[k].left; x <= DAT_0076cf48.field_4[k].right; x++)
                if (!DAT_0078c0a0[y][x]) {
                    DAT_0078c0a0[y][x] = 1;
                    resources += DAT_009bc8b8[y][x];
                }
    return resources;
}

int Class_00733b90::FUN_004cffe0()
{
    for (int i = 0; i < 16; i++) {
        if ((DAT_00767a6c[i] && DAT_00767a6c[i]->FUN_0046ded0(field_10)
             && ((1 << i) & field_8->field_48))
            || ((1 << i) & field_8->field_46)) {
            Class_0072bcd4 *&buildings = DAT_00767a6c[i]->FUN_0046ded0(field_10)->field_2c;
            int j = -1;
            if (buildings) {
                if (!((Type_00455890 *)&buildings)->FUN_00455890(&j) && buildings) {
                    delete_array(buildings);
                    buildings = 0;
                }
                if (buildings)
                    return 0;
            }
            Class_00733c50 *&vehicles = DAT_00767a6c[i]->FUN_0046ded0(field_10)->field_40;
            int k = -1;
            if (vehicles && !List<Inline>::next_live(vehicles, k) && vehicles) {
                delete_array(vehicles);
                vehicles = 0;
            }
            if (vehicles)
                return 0;
        }
    }
    return 1;
}

// Slot 291 of each of its units with lists
void Class_00733b90::FUN_004c8000()
{
    int i = -1;
    while (List<Inline>::next_live(field_38, i))
        field_38->field_4[i]->FUN_00546bc0();
}

void Class_00733b90::FUN_004c8520(Class_0072c744 *building)
{
    int i = -1;
    while (List<Inline>::next_live(field_28, i))
        if (field_28->field_4[i] == building) {
            List<Inline>::remove(field_28, i);
            return;
        }
}

// Slot 7: its lists let go of, and its building of kind 0x1d
void Class_00733b90::FUN_004ca940()
{
    empty(field_28);
    empty(field_2c);
    empty(field_30);
    empty(field_34);
    empty(field_280);
    empty(field_38);
    empty(field_40);
    field_f4.FUN_0056cee0(0, -1, 1);
    field_10c.FUN_004d22b0(0, -1, 1);
    clear(field_120, DAT_00733b8c);
}

// --- commands to several objects --------------------------------------------

int Class_00733b90::FUN_004c9910(Class_0072dd94 *command, Class_0072b384 *objects)
{
    switch (command->field_c) {
    case 0x151:
        FUN_004ca340(objects);
        return 1;
    case 0x15d:
        FUN_004ca660(command->field_10[0], objects);
        return 1;
    case 0x15f:
        FUN_004ca820(*(GUID *)command->field_10, objects);
        return 1;
    case 0x166: {
        int count = objects->field_8;
        for (int i = 0; i < count; i++) {
            Class_0072b6fc *object = (Class_0072b6fc *)objects->field_4[i];
            if ((object->field_4 & 2) && object->FUN_00477690() == this)
                field_8->LS_00475560(objects->field_4[i], 1, -1);
        }
        break;
    }
    case 0x167: {
        int count = objects->field_8;
        for (int i = 0; i < count; i++) {
            Class_0072b6fc *object = (Class_0072b6fc *)objects->field_4[i];
            if ((object->field_4 & 2) && object->FUN_00477690() == this)
                field_8->LS_00475560(objects->field_4[i], 0, -1);
        }
        break;
    }
    default:
        return 0;
    }
    return 1;
}

void Class_00733b90::FUN_004ca660(int player, Class_0072b384 *objects)
{
    if (field_8->field_28c && (field_8->field_3c & (1 << player)) && DAT_00767a6c[player]
        && DAT_00767a6c[player]->FUN_0046ded0(field_10)) {
        Class_00733b90 *part = DAT_00767a6c[player]->FUN_0046ded0(field_10);
        int count = objects->field_8;
        for (int i = 0; i < count; i++) {
            Class_0072b6fc *unit = static_cast<Class_0072b6fc *>(objects->field_4[i]);
            if (unit->FUN_00477690() == this && (unit->field_4 & 2) && (unit->field_4 & 4)
                && (unit->FUN_00404110() & 0xc00101) == 0xc00101) {
                if (part->field_8->LS_0054c0a0()) {
                    int amount = military_cost(unit);
                    if (amount > part->field_8->FUN_004734c0())
                        continue;
                }
                unit->ChangePlayer(part, 1);
            }
        }
    }
}

// Its record brought up to date: the vehicles by their +0xc2, the sums, the
// score, and what it says of the player
Type_004c93a0 *Class_00733b90::FUN_004c93a0()
{
    int i = -1;
    while (((Type_00455890 *)&field_40)->FUN_00455890(&i)) {
        Class_0072b6fc *vehicle = static_cast<Class_0072b6fc *>(field_40->field_4[i]);
        if ((vehicle->field_4 & 2) && (vehicle->field_4 & 4))
            field_134.field_ec[vehicle->field_ba]++;
    }
    field_134.field_114 = 0;
    int j;
    for (j = 0; j < 16; j++)
        field_134.field_114 += field_134.field_6c[j];
    field_134.field_118 = 0;
    for (j = 0; j < 16; j++)
        field_134.field_118 += field_134.field_ac[j];
    field_134.field_110 = FUN_004c9540();
    field_134.field_11c.assign(field_8->FUN_0046de30());
    field_134.field_120 = field_8->field_4c;
    field_134.field_124 = field_8->field_54;
    field_134.field_128 = field_8->field_30;
    field_134.field_12c = field_1c;
    field_134.field_130 = field_8->field_2c;
    field_134.field_134 = field_8->field_38;
    field_134.field_138 = field_48;
    field_134.field_13c = field_8->FUN_0046dea0();
    return &field_134;
}

// Added to +0x28 and to +0x34, MFC's SetSize inline
void Class_00733b90::FUN_004c82e0(Class_0072c744 *building)
{
    if (!field_28)
        field_28 = new_array(field_28);
    add_inline(field_28, building);
}

void Class_00733b90::FUN_004cc200(Class_0073d150 *object)
{
    if (!field_34)
        field_34 = new_array(field_34);
    add_inline(field_34, object);
}

// The script under the id given to each of the objects that are live and
// this part's: to a vehicle, or to a unit with a list
void Class_00733b90::FUN_004ca820(GUID script, Class_0072b384 *objects)
{
    if (memcmp(&script, &DAT_0073ded8, sizeof script) == 0)
        return;
    Type_006fe590 name;
    __int64 found = DAT_00759f58.FUN_006f77c0(
        DAT_00759f58.FUN_006f7a70(&name, &script)->field_0->field_c);
    name.release();
    if (found == 0)
        return;
    int count = objects->field_8;
    for (int i = 0; i < count; i++) {
        Class_0073d150 *object = objects->field_4[i];
        Class_00733594 *unit = static_cast<Class_00733594 *>(object);
        if (unit->FUN_00477690() == this && (unit->field_4 & 2)
            && ((unit->field_4 & 4) || (unit->FUN_00404110() & 0x20101) == 0x20101)) {
            if ((unit->FUN_00404110() & 0x400101) == 0x400101)
                unit->FUN_00535fa0(script);
            else if ((unit->FUN_00404110() & 0x20101) == 0x20101)
                unit->FUN_004c1880(script);
        }
    }
}

// --- its constructor and destructor -------------------------------------------

Class_00733b90 *Class_00733b90::FUN_004c73b0()
{
    ((Class_0073d138 *)this)->FUN_006ffb60();
    field_28 = 0;
    field_2c = 0;
    field_30 = 0;
    field_34 = 0;
    field_38 = 0;
    field_40 = 0;
    field_50.FUN_0054f880();
    field_d8 = 0;
    construct_array(&field_e0);
    construct_array(&field_f4);
    construct_array(&field_10c);
    field_120 = 0;
    field_12c = 0;
    field_134.FUN_005263c0();
    field_280 = 0;
    field_288.field_4 = 0;
    field_288.field_10 = 0;
    field_288.field_c = 0;
    field_288.field_8 = 0;
    field_288.field_14 = FUN_004389c0;
    set_vftable(&field_288, &Class_0072cd70::vftable);
    set_vftable(this, &vftable);
    field_48 = 0;
    field_8 = 0;
    field_14 = 0;
    field_c = 0;
    field_10 = 0;
    field_24 = 0;
    field_18 = 0;
    field_1c = 0;
    field_20 = 0;
    field_22 = 0;
    field_108 = 0;
    field_dc = 0;
    field_44 = 0;
    field_124 = 1;
    field_128 = 0;
    field_130 = 1;
    field_3c = 0;
    Class_0073ab3c *made = (Class_0073ab3c *)FUN_006f32e0(sizeof(Class_0073ab3c));
    made = made ? made->FUN_00579570(this) : 0;
    if (field_12c)
        field_12c->give_up();
    field_12c = made;
    field_284 = 0;
    field_2c8 = 0x200;
    memset(field_2a0, 0x32, sizeof field_2a0);
    field_2c5 = 0x32;
    return this;
}

Class_00733b90 *Class_00733b90::FUN_004c7500(unsigned flags)
{
    FUN_004c7660();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// A list's array given back, if it has one
template <class A>
static __forceinline void drop_list(A *&list)
{
    if (list) {
        delete_array(list);
        list = 0;
    }
}

static __forceinline void delete_words(Type_004ce070 *words)
{
    if (words) {
        words->field_4.FUN_00438a50();
        FUN_0071e2bc(words);
    }
}

void Class_00733b90::FUN_004c7660()
{
    set_vftable(this, &vftable);
    while (field_44) {
        Type_004ce070 *next = field_44->field_1c;
        delete_words(field_44);
        field_44 = next;
    }
    field_288.FUN_00438a50();
    drop_list(field_280);
    field_134.field_11c.release();
    field_134.field_11c.field_0 = 0;
    if (field_12c)
        field_12c->FUN_0046c620();
    let_go(field_120);
    field_10c.FUN_004d2630();
    field_f4.FUN_004d21f0();
    field_e0.FUN_004d2280();
    if (field_d8)
        field_d8->FUN_00675910();
    field_50.FUN_0054f920();
    drop_list(field_40);
    drop_list(field_38);
    drop_list(field_34);
    drop_list(field_30);
    drop_list(field_2c);
    drop_list(field_28);
    set_vftable(this, &Class_0072b394::vftable);
}

// --- objects for its buildings of kind 8 ------------------------------------

// Kept in +0xf4 until there's such a building, once
template <class Release>
static __forceinline void keep_waiting(Class_00733b90 *part, Class_0073d150 *object,
                                       Release *how)
{
    for (int i = 0; i < part->field_f4.field_8; i++)
        if (part->field_f4.field_4[i] == object)
            return;
    add_inline(&part->field_f4, object, how);
}

void Class_00733b90::FUN_004ce360(Class_0073d150 *object, int a)
{
    Class_0072c744 *building = 0;
    int i = -1;
    while (List<ByDeleting>::next_live(field_2c, i)) {
        Class_0072c744 *found = building_at(field_2c, i);
        if (found->field_fc == 8 && found->FUN_004315d0(object)) {
            building = found;
            break;
        }
    }
    if (building) {
        building->FUN_004313d0(object, -1, a);
        return;
    }
    building = FUN_004ce6f0(object, 0);
    if (building) {
        building->FUN_004313d0(object, -1, a);
        return;
    }
    keep_waiting(this, object, (ByDestructor *)0);
}

static __forceinline int magnitude(int a)
{
    return a < 0 ? -a : a;
}

// The longer side and half the shorter
static __forceinline int distance(const Type_004127b0 &a, const Type_004127b0 &b)
{
    int y = magnitude(b.field_2 - a.field_2);
    int x = magnitude(b.field_0 - a.field_0);
    return x < y ? x / 2 + y : y / 2 + x;
}

// What a distance weighs: more by the cell the further it is
static __forceinline int distance_weight(int distance)
{
    if (distance <= 0x1000)
        return (distance >> 8) * 5;
    if (distance <= 0x2400)
        return (((distance - 0x1000) >> 8) + 8) * 10;
    if (distance <= 0x6400)
        return (((distance - 0x2400) >> 8) + 24) * 15;
    return ((distance - 0x6400) >> 8) * 25 + 1680;
}

static __forceinline int weight(const Type_004127b0 &a, const Type_004127b0 &b,
                                Class_0072c744 *building, int all, int idle)
{
    int away = distance(a, b);
    int waiting = building->field_2ac.field_8;
    int time = distance_weight(away);
    return waiting * 10 - (idle + all) * 15 + time;
}

Class_0072c744 *Class_00733b90::FUN_004ce6f0(Class_0073d150 *object, Class_0072c744 *but)
{
    Type_004127b0 from(0, 0, 0);
    Type_004127b0 to(0, 0, 0);
    int best_all = 0;
    Class_0072c744 *best = 0;
    int least = 0x7fffffff;
    from.FUN_00413220(&((Class_00730aec *)object)->field_24);
    int i = -1;
    while (List<ByDeleting>::next_live(field_2c, i)) {
        Class_0072c744 *building = building_at(field_2c, i);
        int all, idle;
        if (building->field_fc != 8 || building == but)
            continue;
        building->FUN_00433000(&all, &idle);
        if (!best) {
            best = building;
            best_all = all;
            to.FUN_00413220(&building->field_24);
            least = weight(from, to, building, all, idle);
            continue;
        }
        if (best->field_114 && !building->field_114)
            continue;
        if (building->field_114 && !best->field_114) {
            best = building;
            best_all = all;
            to.copy(building->field_24);
            least = weight(from, to, building, all, idle);
            continue;
        }
        if (best_all > 0 && all == 0)
            continue;
        if (all > 0 && best_all == 0) {
            best = building;
            best_all = all;
            to.copy(building->field_24);
            least = weight(from, to, building, all, idle);
            continue;
        }
        to.copy(building->field_24);
        int found = weight(from, to, building, all, idle);
        if (found < least) {
            least = found;
            best = building;
            best_all = all;
        }
    }
    return best;
}

// An element of a building's orders, as a copy of it
struct OrderCopy {
    int words[sizeof(Type_00437b30) / 4];       // constructed by the copy alone

    __forceinline Type_00437b30 *order()
    {
        return (Type_00437b30 *)words;
    }
    __forceinline OrderCopy(const Type_00437b30 *from)
    {
        order()->FUN_00437b60(from);
    }
    __forceinline ~OrderCopy()
    {
        order()->field_10.FUN_00438a50();
        let_go(order()->field_0);
    }
};

void Class_00733b90::FUN_004cec10(Class_0072c744 *but, Class_0072cd00 *objects)
{
    int count = objects->field_8;
    for (int i = 0; i < count; i++) {
        Class_0073d150 *object = OrderCopy(&objects->field_4[i]).order()->field_0;
        if (!(object->field_4 & 2))
            continue;
        Class_0072c744 *building = FUN_004ce6f0(object, but);
        if (building)
            building->FUN_004313d0(object, OrderCopy(&objects->field_4[i]).order()->field_c,
                                   OrderCopy(&objects->field_4[i]).order()->field_4);
        else
            keep_waiting(this, object, (ByDestructor *)0);
    }
}

void Class_00733b90::FUN_004ceff0(Class_0072c744 *, Class_0073d150 *object, int tick)
{
    if (!(object->field_4 & 2))
        return;
    Class_0072c744 *building = FUN_004ce6f0(object, 0);
    if (building) {
        building->FUN_004313d0(object, tick, 0);
        return;
    }
    keep_waiting(this, object, (Inline *)0);
}

// --- numbers and places for its buildings ----------------------------------

// Numbers for a group, none yet, as the game makes them inline
static __forceinline Type_004ce070 *construct_numbers(Type_004ce070 *numbers)
{
    construct_array(&numbers->field_4);
    numbers->field_4.field_14 = FUN_004389c0;
    numbers->field_0 = -1;
    return numbers;
}

static __forceinline Type_004ce070 *new_numbers()
{
    Type_004ce070 *numbers = (Type_004ce070 *)FUN_006f32e0(sizeof(Type_004ce070));
    return numbers ? construct_numbers(numbers) : 0;
}

// The lowest number from 1 that no building of the entry's group has in this
// part (+0x44): kept, and given
int Class_00733b90::FUN_004cdc20(Class_0072c744 *building)
{
    Type_004ce070 *numbers;
    for (numbers = field_44; numbers; numbers = numbers->field_1c)
        if (!((building->field_c ^ numbers->field_0) & 0xffff0000))
            break;
    if (numbers) {
        int count = numbers->field_4.field_8;
        int last = 0;
        int i;
        for (i = 0; i < count; i++) {
            int number = numbers->field_4.field_4[i];
            if (last + 1 < number) {
                if (i >= count)
                    break;
                last++;
                numbers->field_4.insert(last);
                return last;
            }
            last = number;
        }
        if (count > 0) {
            int number = numbers->field_4.field_4[count - 1] + 1;
            int index = numbers->field_4.field_8;
            numbers->field_4.FUN_006c5cd0(index + 1, -1, 1);
            numbers->field_4.field_4[index] = number;
            return number;
        }
        numbers->field_4.insert(1);
        return 1;
    }
    Type_004ce070 *made = new_numbers();
    made->field_0 = building->field_c;
    made->field_4.insert_grown(1);
    made->field_1c = field_44;
    field_44 = made;
    return 1;
}

// Whether the building can stand at a place, and put there if so
static __forceinline BYTE can_stand(Class_0072c744 *building, int x, int y)
{
    Type_004127b0 position(x, y, 0);
    return building->FUN_00428600(&position, 0, 0);
}

// Its building of kind 0x1d (+0x120); if there's none, one made of the first
// entry of that kind that the player can build in this level, by its starting
// point if there's one, else at the first place within the level's edges; 0
// if it has none, or no place
Class_0072c744 *Class_00733b90::FUN_004cf5e0()
{
    if (field_120)
        return field_120;
    const Class_0072cd70 &entries = field_8->field_58->field_94[field_10];
    int count = entries.field_8;
    int i;
    for (i = 0; i < count; i++)
        if (DAT_00767ac0.values(entries.field_4[i])[0x7c / 4].word == 0x1d)
            break;
    if (i < count) {
        Class_00730aec *made = FUN_00475550(entries.field_4[i], this, 1);
        Class_0072c744 *building = static_cast<Class_0072c744 *>(made);
        if (field_c->field_48.field_24[field_1c].field_4 & 1) {
            int x = field_c->field_48.field_24[field_1c].field_0 + field_c->field_8.left;
            int y = field_c->field_48.field_24[field_1c].field_1 + field_c->field_8.top;
            if (can_stand(building, x, y)) {
                building->FUN_0049bd80(x, y, 0, 0, 1);
                release(building);
                return building;
            }
            for (int by = y - 2; by < y + 2; by++)
                for (int bx = x - 2; bx < x + 2; bx++)
                    if ((bx != x || by != y) && can_stand(building, bx, by)) {
                        building->FUN_0049bd80(bx, by, 0, 0, 1);
                        release(building);
                        return building;
                    }
        }
        RECT edges = field_c->field_8;
        int border = field_c->field_34;
        int left = edges.left + border + 2;
        int right = edges.right - border - 2;
        int bottom = edges.bottom - border - 2;
        for (int y = edges.top + border + 2; y < bottom; y++)
            for (int x = left; x < right; x++)
                if (can_stand(building, x, y)) {
                    building->FUN_0049bd80(x, y, 0, 0, 1);
                    release(building);
                    return building;
                }
        release(building);
    }
    return 0;
}

// --- when its messages were last said ------------------------------------------

// The values of an entry given by its number among the sounds' entries
static __forceinline int *said_values(int number)
{
    int id = DAT_00767ac0.FUN_004ba710(number);
    return (int *)DAT_00767ac0.values(id);
}

Class_00737de4 *Class_00737de4::FUN_0054f880()
{
    set_vftable(this, &vftable);
    int i;
    for (i = 0; i < 7; i++)
        field_4[i] = -10000;
    for (i = 0; i < 24; i++)
        field_20[i] = -10000;
    field_80 = said_values(0xd);
    field_84 = said_values(0xe);
    return this;
}

int Class_00737de4::FUN_0054f930(Class_0073d078 *stream)
{
    int i;
    for (i = 0; i < 7; i++)
        read_value(stream, field_4[i]);
    for (i = 0; i < 24; i++)
        read_value(stream, field_20[i]);
    field_80 = said_values(0xd);
    field_84 = said_values(0xe);
    return 1;
}

int Class_00737de4::FUN_0054fa00(Class_0073d078 *stream)
{
    int i;
    for (i = 0; i < 7; i++)
        write_value(stream, field_4[i]);
    for (i = 0; i < 24; i++)
        write_value(stream, field_20[i]);
    return 1;
}

int Class_00737de4::FUN_0054fa70(int message)
{
    if (((int)DAT_00767a50 - field_4[message]) / DAT_00740f20 < field_80[message])
        return 0;
    field_4[message] = (int)DAT_00767a50;
    return 1;
}

int Class_00737de4::FUN_0054fab0(int message)
{
    if (((int)DAT_00767a50 - field_20[message]) / DAT_00740f20 < field_84[message])
        return 0;
    field_20[message] = (int)DAT_00767a50;
    return 1;
}
