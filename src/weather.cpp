// A level's weather (Class_0073a9fc, src/level.h): the effects the scripts
// make, and the bytes by grid cell that say how much it rains or snows there.
#include <windows.h>
#include <math.h>
#include "player.h"
#include "params.h"
#include "mission.h"

// The height at a tile, in a layer
extern "C" WORD __stdcall FUN_004a2f70(int x, int y, int layer);

// A number below n, by the generator, as the game has it inline
static __forceinline int random_below(int n)
{
    DAT_00757134 = DAT_00757134 * 214013 + 2531011;
    return ((DAT_00757134 >> 16) & 0x7fff) % n;
}

// The effect's radius, times and strengths kept in their ranges
static __forceinline void limit_radius(int &radius)
{
    if (radius == 0)
        radius = 1;
    else if ((radius & ~3) >= 128)
        radius = 127;
}

static __forceinline void limit_time(int &time)
{
    if (time == 0)
        time = 1;
}

static __forceinline void limit_strength(int &strength)
{
    if (strength <= 0)
        strength = 1;
    else if (strength > 10)
        strength = 10;
}

void Class_0073a9fc::FUN_0056dcf0()
{
    field_8->FUN_00568090();
    int count = field_c.field_8;
    for (int i = 0; i < count; i++) {
        Class_0073a9f0 *effect = field_c.field_4;
        effect += i;
        switch (effect->field_4) {
        case 0:
            FUN_0056ee40(effect, 1);
            break;
        case 1:
            FUN_0056ee40(effect, 1);
            break;
        }
    }
}

void Class_0073a9fc::FUN_0056dd30(Class_0073a940 *level)
{
    field_8 = level;
}

void Class_0073a9fc::FUN_0056e270(int x, int y, int radius, int grow, int stay, int fade,
                                  int strength, int number)
{
    if (radius < 4)
        radius = 4;
    else if ((radius & ~3) >= 128)
        radius = 127;
    limit_time(grow);
    limit_time(stay);
    limit_time(fade);
    limit_strength(strength);
    Class_0073a9f0 effect;
    effect.field_4 = 0;
    effect.field_c = x >> 2;
    effect.field_10 = y >> 2;
    effect.field_14 = radius >> 2;
    effect.field_18 = grow;
    effect.field_1c = stay;
    effect.field_20 = fade;
    effect.field_24 = strength * 255 / 10;
    effect.field_34 = effect.field_18 + effect.field_1c;
    effect.field_38 = effect.field_18 + effect.field_1c + effect.field_20;
    effect.field_3c = 0;
    effect.field_40 = 0;
    effect.field_44 = 0;
    effect.field_48 = 40;
    effect.field_4c = 0;
    effect.field_54 = 0;
    effect.field_58 = 0;
    if (number == -1)
        effect.field_8 = field_20++;
    else
        effect.field_8 = number;
    field_c.add(effect);
    field_24++;
    FUN_0056f0a0();
}

void Class_0073a9fc::FUN_0056e3f0(int x, int y, int radius, int grow, int stay, int fade,
                                  int strength)
{
    if (radius < 4)
        radius = 4;
    else if ((radius & ~3) >= 128)
        radius = 127;
    limit_time(grow);
    limit_time(stay);
    limit_time(fade);
    limit_strength(strength);
    Class_0073a9f0 effect;
    effect.field_4 = 1;
    effect.field_c = x >> 2;
    effect.field_10 = y >> 2;
    effect.field_14 = radius >> 2;
    effect.field_18 = grow;
    effect.field_1c = stay;
    effect.field_20 = fade;
    effect.field_24 = strength * 255 / 10;
    effect.field_34 = effect.field_18 + effect.field_1c;
    effect.field_38 = effect.field_18 + effect.field_1c + effect.field_20;
    effect.field_3c = 0;
    effect.field_40 = 0;
    effect.field_44 = 0;
    effect.field_48 = 60;
    effect.field_4c = 0;
    effect.field_54 = 0;
    effect.field_58 = 0;
    effect.field_8 = field_20++;
    field_c.add(effect);
    field_28++;
    FUN_0056f0a0();
}

void Class_0073a9fc::FUN_0056e550(int x, int y, int radius, int grow, int stay, int fade,
                                  int strength, int second, int number)
{
    limit_radius(radius);
    limit_time(grow);
    limit_time(stay);
    limit_time(fade);
    limit_strength(strength);
    limit_strength(second);
    Class_0073a9f0 effect;
    effect.field_4 = 2;
    effect.field_c = x;
    effect.field_10 = y;
    effect.field_14 = radius;
    effect.field_18 = grow;
    effect.field_1c = stay;
    effect.field_20 = fade;
    effect.field_24 = strength;
    effect.field_28 = second;
    effect.field_34 = effect.field_18 + effect.field_1c;
    effect.field_38 = effect.field_18 + effect.field_1c + effect.field_20;
    effect.field_3c = 0;
    effect.field_40 = 0;
    effect.field_44 = 0;
    effect.field_48 = 20;
    effect.field_4c = 0;
    if (number == -1)
        effect.field_8 = field_20++;
    else
        effect.field_8 = number;
    field_c.add(effect);
    field_2c++;
}

void Class_0073a9fc::FUN_0056e6a0(int x, int y, int radius, int grow, int stay, int fade,
                                  int rain, int strength, int second)
{
    int number = field_20++;
    FUN_0056e270(x, y, radius, grow, stay, fade, rain, number);
    FUN_0056e550(x, y, radius, grow, stay, fade, strength, second, number);
}

void Class_0073a9fc::FUN_0056e710(int x, int y, int radius, int grow, int stay, int fade,
                                  int strength, int second, int direction, int angle)
{
    limit_radius(radius);
    limit_time(grow);
    limit_time(stay);
    limit_time(fade);
    limit_strength(strength);
    limit_strength(second);
    if (direction != -1)
        direction &= 0xff;
    if (angle != -1) {
        if (angle < 0x30)
            angle = 0x30;
        else if (angle > 0x40)
            angle = 0x40;
    }
    Class_0073a9f0 effect;
    effect.field_4 = 3;
    effect.field_c = x;
    effect.field_10 = y;
    effect.field_14 = radius;
    effect.field_18 = grow;
    effect.field_1c = stay;
    effect.field_20 = fade;
    effect.field_24 = strength;
    effect.field_28 = second;
    if (direction != -1)
        effect.field_2c = direction;
    else
        effect.field_2c = random_below(256);
    if (angle != -1)
        effect.field_30 = angle;
    else
        effect.field_30 = random_below(17) + 0x30;
    effect.field_34 = effect.field_18 + effect.field_1c;
    effect.field_38 = effect.field_18 + effect.field_1c + effect.field_20;
    effect.field_3c = 0;
    effect.field_40 = 0;
    effect.field_44 = 0;
    effect.field_48 = 20;
    effect.field_4c = 0;
    effect.field_8 = field_20++;
    field_c.add(effect);
    field_30++;
}

void Class_0073a9fc::FUN_0056e910(int grow, int stay, int fade, int strength, int direction)
{
    limit_time(grow);
    limit_time(stay);
    limit_time(fade);
    limit_strength(strength);
    Class_0073a9f0 effect;
    effect.field_4 = 4;
    effect.field_18 = grow;
    effect.field_1c = stay;
    effect.field_20 = fade;
    effect.field_24 = strength;
    effect.field_2c = direction & 0xff;
    effect.field_34 = effect.field_18 + effect.field_1c;
    effect.field_38 = effect.field_18 + effect.field_1c + effect.field_20;
    effect.field_3c = 0;
    effect.field_40 = 0;
    effect.field_44 = 0;
    effect.field_48 = 90;
    effect.field_4c = 0;
    effect.field_8 = field_20++;
    field_c.add(effect);
    field_34++;
}

void Class_0073a9fc::FUN_0056ec00(int x, int y, int strength)
{
    Type_004127b0 position(0, 0, 0);
    if (strength > 10)
        strength = 10;
    position.field_0 = (x << 8) + 0x80;
    position.field_2 = (y << 8) + 0x80;
    position.field_4 = FUN_004a2f70(x, y, 0);
    FUN_0056fe20(&position, (field_64 - 1) * strength / 10);
}

// From above a tile's ground or water, 0x1000 up but no higher than 0x1f00
void Class_0073a9fc::FUN_0056ec80(int x, int y, int strength)
{
    if (strength > 10)
        strength = 10;
    Type_004127b0 to((x << 8) + 0x80, (y << 8) + 0x80, 0);
    int water = DAT_008180a0[y][x] & 0x1fff;
    int ground = DAT_0099c8b8[y][x];
    int height = ground >= water ? ground : water;
    to.field_4 = height;
    Type_004127b0 from(to.field_0, to.field_2, 0);
    if (to.field_4 + 0x1000 >= 0x1f00)
        from.field_4 = 0x1f00;
    else
        from.field_4 = height + 0x1000;
    FUN_0056ff90(&from, &to, (field_6c - 1) * strength / 10);
}

int Class_0073a9fc::FUN_0056ed40()
{
    return field_24 > 0 || field_28 > 0 || field_2c > 0;
}

int Class_0073a9fc::FUN_0056ed60()
{
    return field_24 > 0;
}

int Class_0073a9fc::FUN_0056ed70()
{
    return field_28 > 0;
}

int Class_0073a9fc::FUN_0056ed80(int x, int y)
{
    int count = field_c.field_8;
    for (int i = 0; i < count; i++) {
        const Class_0073a9f0 *effect = &field_c.field_4[i];
        if (effect->field_4 == 0 || effect->field_4 == 1) {
            int dx = effect->field_c - (x >> 2), dy = effect->field_10 - (y >> 2);
            if ((int)sqrt(dy * dy + dx * dx) <= effect->field_14)
                return 1;
        } else if (effect->field_4 == 2) {
            int dx = effect->field_c - x, dy = effect->field_10 - y;
            if ((int)sqrt(dy * dy + dx * dx) <= effect->field_14)
                return 1;
        }
    }
    return 0;
}

// An effect's strength by its ticks: growing to the full, then fading
static __forceinline int strength_now(const Class_0073a9f0 *effect)
{
    switch (effect->field_3c) {
    case 0:
        if (effect->field_44 <= effect->field_18)
            return effect->field_24 * effect->field_44 / effect->field_18;
    case 1:
        return effect->field_24;
    case 2:
        return (effect->field_38 - effect->field_44) * effect->field_24 / effect->field_20;
    }
    return 0;
}

void Class_0073a9fc::FUN_0056ee40(Class_0073a9f0 *effect, int again)
{
    int moved = 0;
    int x = effect->field_c;
    int y = effect->field_10;
    int wind_x = field_8->field_ec, wind_y = field_8->field_f0;
    int ticks = effect->field_44 - effect->field_40;
    effect->field_54 += wind_x * ticks / 4;
    effect->field_58 += wind_y * ticks / 4;
    int step = effect->field_54 >> 10;
    if ((step < 0 ? -step : step) >= 1) {
        effect->field_c = step + x;
        if (effect->field_54 > 0)
            effect->field_54 -= 1024;
        else
            effect->field_54 += 1024;
        moved = 1;
    }
    step = effect->field_58 >> 10;
    if ((step < 0 ? -step : step) >= 1) {
        effect->field_10 = step + y;
        if (effect->field_58 > 0)
            effect->field_58 -= 1024;
        else
            effect->field_58 += 1024;
        moved = 1;
    }
    if (moved && !again && effect->field_4c > 0)
        FUN_0056f1b0(x, y, effect->field_14, -effect->field_4c);
    int strength = strength_now(effect);
    if (again)
        FUN_0056f1b0(effect->field_c, effect->field_10, effect->field_14, strength);
    else if (moved || strength != effect->field_4c)
        FUN_0056f3d0(effect->field_c, effect->field_10, effect->field_14, strength);
    effect->field_4c = strength;
}

void Class_0073a9fc::FUN_0056efe0(Class_0073a9f0 *effect)
{
    switch (effect->field_4) {
    case 0:
        FUN_0056f1b0(effect->field_c, effect->field_10, effect->field_14, -effect->field_4c);
        field_24--;
        if (field_24 == 0 && field_28 == 0)
            field_8->FUN_00568090();
        break;
    case 1:
        FUN_0056f1b0(effect->field_c, effect->field_10, effect->field_14, -effect->field_4c);
        field_28--;
        if (field_24 == 0 && field_28 == 0)
            field_8->FUN_00568090();
        break;
    case 2:
        field_2c--;
        break;
    case 3:
        field_30--;
        break;
    case 4:
        field_34--;
        break;
    }
}

// Whether any of the rains and snows overlap, each one's in field_50; the
// cells are made again a while after they do, and at once when they stop
int Class_0073a9fc::FUN_0056f0a0()
{
    int overlap = 0;
    int count = field_c.field_8;
    for (int i = 0; i < count; i++) {
        Class_0073a9f0 *effect = field_c.field_4;
        effect += i;
        if (effect->field_4 == 0 || effect->field_4 == 1) {
            effect->field_50 = 0;
            for (int j = 0; j < count; j++) {
                if (j == i)
                    continue;
                const Class_0073a9f0 *effects = field_c.field_4;
                if (effects[j].field_4 != 0 && effects[j].field_4 != 1)
                    continue;
                int dy = effects[i].field_10 - effects[j].field_10;
                int dx = effects[i].field_c - effects[j].field_c;
                if ((int)sqrt(dx * dx + dy * dy) < effects[i].field_14 + effects[j].field_14) {
                    overlap = 1;
                    field_c.field_4[i].field_50 = 1;
                    break;
                }
            }
        }
    }
    if (field_38 && !overlap)
        field_3c = 1;
    field_38 = overlap;
    if (overlap)
        field_40 = field_24 > 0 ? 40 : 60;
    return overlap;
}

// One effect sent on: from growing or staying to fading, or halfway to the
// end of that
static __forceinline void send_on(Class_0073aa14 *effects, int index)
{
    int &ticks = effects->field_4[index].field_44;
    if (ticks < effects->field_4[index].field_34) {
        ticks = effects->field_4[index].field_34;
        effects->field_4[index].field_48 = effects->field_4[index].field_44 + 1;
    } else if (ticks < effects->field_4[index].field_38) {
        ticks += (effects->field_4[index].field_38 - ticks) / 2;
        effects->field_4[index].field_48 = effects->field_4[index].field_44 + 1;
    }
}

void Class_0073a9fc::FUN_0056ea30(int x, int y)
{
    int longest = -1, best = -1;
    int count = field_c.field_8;
    for (int i = 0; i < count; i++) {
        const Class_0073a9f0 *effect = &field_c.field_4[i];
        if (effect->field_4 == 0 || effect->field_4 == 1) {
            int dx = effect->field_c - (x >> 2), dy = effect->field_10 - (y >> 2);
            if ((int)sqrt(dy * dy + dx * dx) <= effect->field_14
                && effect->field_38 - effect->field_44 > longest) {
                longest = effect->field_38 - effect->field_44;
                best = i;
            }
        } else if (effect->field_4 == 2) {
            int dx = effect->field_c - x, dy = effect->field_10 - y;
            if ((int)sqrt(dy * dy + dx * dx) <= effect->field_14
                && effect->field_38 - effect->field_44 > longest) {
                longest = effect->field_38 - effect->field_44;
                best = i;
            }
        }
    }
    if (best == -1)
        return;
    // the other half of a storm has the same number
    int other = -1;
    for (int j = 0; j < count; j++) {
        if (j != best && field_c.field_4[j].field_8 == field_c.field_4[best].field_8) {
            other = j;
            break;
        }
    }
    send_on(&field_c, best);
    if (other != -1)
        send_on(&field_c, other);
}
