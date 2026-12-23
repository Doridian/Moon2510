// A level's weather (Class_0073a9fc, src/level.h): the effects the scripts
// make, and the bytes by grid cell that say how much it rains or snows there.
#include <windows.h>
#include <math.h>
#include "player.h"
#include "params.h"
#include "unit.h"
#include "mission.h"
#include "resize.h"

// The height at a tile, in a layer
extern "C" int __stdcall FUN_004a2f70(int x, int y, int layer);

// The generator's next number, up to 0x7fff, as the game has it inline
static __forceinline int next_random()
{
    DAT_00757134 = DAT_00757134 * 214013 + 2531011;
    return (DAT_00757134 >> 16) & 0x7fff;
}

static __forceinline int random_below(int n)
{
    return next_random() % n;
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
    int wind_x = field_8->field_f0, wind_y = field_8->field_f4;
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

// --- what the weather does as time goes ------------------------------------------

// By radius and row, from a radius above the middle to one below: the
// columns a circle has there, first and last, 32 the middle
extern "C" int DAT_0075a158[][64][2];

// By grid cell, how much it rains or snows there
extern "C" BYTE DAT_0078b09c[GRID_WIDTH][GRID_WIDTH];

// By an effect's second strength, tenths a lightning or meteor's own is one
// of: twenty to pick from
extern "C" int DAT_0074947c[][20];

// By angle, 0 to 255: the sine, the cosine and the tangent
extern "C" float DAT_00a69900[256];
extern "C" float DAT_00a69d00[256];
extern "C" float DAT_00a69500[256];

static __forceinline float sine(BYTE angle) { return DAT_00a69900[angle]; }
static __forceinline float cosine(BYTE angle) { return DAT_00a69d00[angle]; }
static __forceinline float tangent(int angle) { return DAT_00a69500[angle]; }

// To the nearest whole number, as the FPU rounds
static __forceinline void round_to(float value, int *whole)
{
#ifdef PORT
    *whole = (int)lrintf(value);
#else
    __asm {
        fld value
        mov eax, whole
        fistp dword ptr [eax]
    }
#endif
}

#define ABS(a) ((a) >= 0 ? (a) : -(a))

// How much of an effect's strength a cell gets, by how far it is from the
// middle: all, three quarters at the edge, half beyond it
static __forceinline int share(int column, int row, int x, int y, int radius, int strength,
                               int edge, int beyond)
{
    int dy = ABS(row - y);
    int dx = ABS(column - x);
    int distance = dx < dy ? dx / 2 + dy : dy / 2 + dx;
    if (distance < radius - 1)
        return strength;
    if (distance == radius - 1)
        return edge;
    return beyond;
}

void Class_0073a9fc::FUN_0056f1b0(int x, int y, int radius, int strength)
{
    if (strength > 0xff)
        strength = 0xff;
    int beyond = strength * 50 / 100, edge = strength * 75 / 100;
    RECT edges = field_8->field_8;
    int left = edges.left >> 2;
    if (x - radius >= left)
        left = x - radius;
    int right = x + radius;
    if (right >= edges.right >> 2)
        right = (edges.right - 1) >> 2;
    int top = y - radius;
    if (top < edges.top >> 2)
        top = edges.top >> 2;
    int bottom = y + radius;
    if (bottom >= edges.bottom >> 2)
        bottom = (edges.bottom - 1) >> 2;
    for (int row = top; row <= bottom; row++) {
        const int *span = DAT_0075a158[radius][radius + y - row];
        int column = span[0] + x - 32;
        if (column < left)
            column = left;
        int last = span[1] + x - 32;
        if (last > right)
            last = right;
        for (; column <= last; column++) {
            int amount = DAT_0078b09c[row][column]
                         + share(column, row, x, y, radius, strength, edge, beyond);
            if (amount < 0)
                amount = 0;
            else if (amount > 0xff)
                amount = 0xff;
            DAT_0078b09c[row][column] = amount;
        }
    }
}

void Class_0073a9fc::FUN_0056f3d0(int x, int y, int radius, int strength)
{
    if (strength > 0xff)
        strength = 0xff;
    int beyond = strength * 50 / 100, edge = strength * 75 / 100;
    RECT edges = field_8->field_8;
    int left = edges.left >> 2;
    if (x - radius >= left)
        left = x - radius;
    int right = x + radius;
    if (right >= edges.right >> 2)
        right = (edges.right - 1) >> 2;
    int top = y - radius;
    if (top < edges.top >> 2)
        top = edges.top >> 2;
    int bottom = y + radius;
    if (bottom >= edges.bottom >> 2)
        bottom = (edges.bottom - 1) >> 2;
    for (int row = top; row <= bottom; row++) {
        const int *span = DAT_0075a158[radius][radius + y - row];
        int column = span[0] + x - 32;
        if (column < left)
            column = left;
        int last = span[1] + x - 32;
        if (last > right)
            last = right;
        for (; column <= last; column++)
            DAT_0078b09c[row][column] =
                share(column, row, x, y, radius, strength, edge, beyond);
    }
}

// A random place in an effect's circle, in tiles
static __forceinline void random_place(const Class_0073a9f0 *effect, int *x, int *y)
{
    int tiles = next_random() % (effect->field_14 + 1);
    int angle = random_below(256);
    float distance = (float)tiles;
    round_to(cosine(angle) * distance, x);
    round_to(sine(angle) * distance, y);
    *x += effect->field_c;
    *y = effect->field_10 - *y;
}

// How strong the next one is, in tenths of the strongest
static __forceinline int next_strength(int strength)
{
    return DAT_0074947c[strength][random_below(20)];
}

void Class_0073a9fc::FUN_0056f8d0(Class_0073a9f0 *effect)
{
    RECT edges = {0, 0, 0, 0};
    Type_004127b0 position(0, 0, 0);
    edges = field_8->field_8;
    int x, y;
    random_place(effect, &x, &y);
    if (x < edges.left || x >= edges.right || y < edges.top || y >= edges.bottom)
        return;
    int height;
    FUN_00570120(&x, &y, &height, &edges);
    position.field_4 = height;
    position.field_0 = (x << 8) + 0x80;
    position.field_2 = (y << 8) + 0x80;
    FUN_0056fe20(&position, next_strength(effect->field_28) * (field_64 - 1) / 10);
}

void Class_0073a9fc::FUN_0056fab0(Class_0073a9f0 *effect)
{
    RECT edges = {0, 0, 0, 0};
    Type_004127b0 to(0, 0, 0), from(0, 0, 0);
    edges = field_8->field_8;
    int x, y;
    random_place(effect, &x, &y);
    if (x < edges.left || x >= edges.right || y < edges.top || y >= edges.bottom)
        return;
    to.field_0 = (x << 8) + 0x80;
    to.field_2 = (y << 8) + 0x80;
    int water = DAT_008180a0[y][x] & 0x1fff;
    int ground = DAT_0099c8b8[y][x];
    to.field_4 = ground >= water ? ground : water;
    int direction = random_below(8) + effect->field_2c - 4;
    int angle = random_below(4) + effect->field_30 - 4;
    int distance;
    if (angle != 0 && angle != 0x80)
        round_to(4096.0f / tangent(angle), &distance);
    else
        distance = 0;
    int from_x, from_y;
    round_to(cosine(direction) * distance, &from_x);
    round_to(sine(direction) * distance, &from_y);
    from_x += to.field_0;
    from_y = to.field_2 - from_y;
    if (from_x >> 8 < edges.left)
        from_x = edges.left << 8;
    else if (from_x >> 8 >= edges.right)
        from_x = (edges.right << 8) - 0x100;
    if (from_y >> 8 < edges.top)
        from_y = edges.top << 8;
    else if (from_y >> 8 >= edges.bottom)
        from_y = (edges.bottom << 8) - 0x100;
    from.field_0 = from_x;
    from.field_2 = from_y;
    if (to.field_4 + 0x1000 >= 0x1f00)
        from.field_4 = 0x1f00;
    else
        from.field_4 = to.field_4 + 0x1000;
    FUN_0056ff90(&from, &to,
                 next_strength(effect->field_28) * (field_6c - 1) / 10);
}

void Class_0073a9fc::FUN_00570120(int *x, int *y, int *height, const RECT *edges)
{
    int radius = random_below(3) == 0 ? random_below(3) + 4 : random_below(3) + 6;
    int left = *x - radius < edges->left ? edges->left : *x - radius;
    int right = *x + radius >= edges->right ? edges->right - 1 : *x + radius;
    int top = *y - radius >= edges->top ? *y - radius : edges->top;
    int bottom = *y + radius >= edges->bottom ? edges->bottom - 1 : *y + radius;
    *height = 0;
    for (int row = top; row <= bottom; row++) {
        for (int column = left; column <= right; column++) {
            int here = FUN_004a2f70(column, row, 0);
            if (here > *height) {
                *height = here;
                *x = column;
                *y = row;
            }
        }
    }
}

// Kept from -4 to 4
static __forceinline void limit_wind(int &wind, int change)
{
    int next = wind + change;
    if (next < -4)
        wind = -4;
    else if (next > 4)
        wind = 4;
    else
        wind = next;
}

void Class_0073a9fc::FUN_00570260()
{
    int x = random_below(3) - 1, y = random_below(3) - 1;
    limit_wind(field_50, x);
    limit_wind(field_54, y);
    field_8->change_wind(field_50, field_54);
}

// The units in the cells: covered where it snows, bit by bit, up to what
// the cell has; elsewhere less so each time
int Class_0073a9fc::FUN_0056f5c0()
{
    int some = 0;
    RECT edges = field_8->field_8;
    int left = edges.left >> 2, top = edges.top >> 2;
    int right = (edges.right - 1) >> 2, bottom = (edges.bottom - 1) >> 2;
    for (int row = top; row <= bottom; row++) {
        for (int column = left; column <= right; column++) {
            int amount = DAT_0078b09c[row][column];
            int step = amount / 50;
            Class_00733c70 **cell = &DAT_009cc8b8[row * GRID_WIDTH + column];
            if (step > 0) {
                int most = amount * 0xff / 0xff;
                int index = -1;
                while (List<ByDeleting>::next_live(*cell, index)) {
                    Class_007372b8 *unit = (Class_007372b8 *)(*cell)->field_4[index];
                    if ((unit->FUN_00404110() & 0x401) == 0x401 || unit->field_30
                        || unit->field_24.layer())
                        continue;
                    some = 1;
                    if (unit->field_60 + step > most)
                        unit->field_60 = most;
                    else
                        unit->field_60 += step;
                }
            } else {
                int index = -1;
                while (List<ByDestructor>::next_live(*cell, index)) {
                    Class_007372b8 *unit = (Class_007372b8 *)(*cell)->field_4[index];
                    if ((unit->FUN_00404110() & 0x401) == 0x401 || unit->field_30
                        || unit->field_24.layer())
                        continue;
                    int cover = unit->field_60;
                    if (cover > 3) {
                        some = 1;
                        unit->field_60 = cover - 3;
                    } else
                        unit->field_60 = 0;
                }
            }
        }
    }
    return some;
}

// The ticks until a storm or meteor rain has its next one, by how large and
// strong it is
static __forceinline int next_one(int ticks, const Class_0073a9f0 *effect)
{
    int middle = ticks / (effect->field_14 * effect->field_4c);
    if (middle > 1)
        return random_below(middle) + middle / 2;
    return 1;
}

int Class_0073a9fc::FUN_0056dd40(int)
{
    int overlap = field_38 || field_3c;
    int again = 0;
    if (overlap && field_40-- <= 0) {
        again = 1;
        field_3c = 0;
        field_40 = field_24 > 0 ? 40 : 60;
        field_8->FUN_00568090();
    }
    int blow = 0;
    int wind_x = 0, wind_y = 0;
    if (field_34 > 0 && field_4c-- <= 0) {
        blow = 1;
        field_4c = 90;
        field_8->set_wind(0, 0);
    }
    int count = field_c.field_8;
    for (int i = 0; i < count; i++) {
        if (overlap && (field_c.field_4[i].field_4 == 0 || field_c.field_4[i].field_4 == 1)) {
            field_c.field_4[i].field_44++;
            if (!again)
                continue;
        } else if (field_c.field_4[i].field_4 == 4) {
            field_c.field_4[i].field_44++;
            if (!blow)
                continue;
        } else {
            field_c.field_4[i].field_44++;
            if (field_c.field_4[i].field_44 != field_c.field_4[i].field_48)
                continue;
        }
        if (field_c.field_4[i].field_44 < field_c.field_4[i].field_18)
            field_c.field_4[i].field_3c = 0;
        else if (field_c.field_4[i].field_44 < field_c.field_4[i].field_34)
            field_c.field_4[i].field_3c = 1;
        else if (field_c.field_4[i].field_44 < field_c.field_4[i].field_38)
            field_c.field_4[i].field_3c = 2;
        else {
            FUN_0056efe0(&field_c.field_4[i]);
            field_c.remove_at(i);
            i--;
            count--;
            FUN_0056f0a0();
            continue;
        }
        Class_0073a9f0 *effect = &field_c.field_4[i];
        int ticks;
        switch (effect->field_4) {
        case 0:
            FUN_0056ee40(effect, again);
            ticks = 40;
            break;
        case 1:
            FUN_0056ee40(effect, again);
            ticks = 60;
            break;
        case 2:
            effect->field_4c = strength_now(effect);
            if (effect->field_4c == 0)
                ticks = 20;
            else {
                FUN_0056f8d0(effect);
                ticks = next_one(400, effect);
            }
            break;
        case 3:
            effect->field_4c = strength_now(effect);
            if (effect->field_4c == 0)
                ticks = 20;
            else {
                FUN_0056fab0(effect);
                ticks = next_one(500, effect);
            }
            break;
        case 4: {
            effect->field_4c = strength_now(effect);
            float strength = (float)effect->field_4c;
            wind_x += (int)(cosine(effect->field_2c) * strength);
            wind_y -= (int)(sine(effect->field_2c) * strength);
            ticks = 90;
            break;
        }
        default:
            ticks = 1;
        }
        field_c.field_4[i].field_40 = field_c.field_4[i].field_44;
        field_c.field_4[i].field_48 = field_c.field_4[i].field_44 + ticks;
    }
    if (blow) {
        int total = (int)sqrt(wind_x * wind_x + wind_y * wind_y);
        int strength = total * 15 / 10;
        if (strength > 15)
            strength = 15;
        if (total > 0) {
            wind_x = strength * wind_x / total;
            wind_y = strength * wind_y / total;
        } else {
            wind_x = 0;
            wind_y = 0;
        }
        field_8->set_wind(wind_x, wind_y, strength);
    }
    if (field_48-- <= 0) {
        field_48 = 60;
        if (field_28 > 0 || field_44)
            field_44 = FUN_0056f5c0();
    }
    if (field_58-- <= 0) {
        field_58 = 20;
        FUN_00570260();
    }
    int time = DAT_00767a50 >> 6 & 0xff;
    if ((time ^ field_5c) & ~3) {
        field_5c = time;
        int light = field_8->FUN_00568340();
        if (light != field_8->field_ec)
            field_8->FUN_005681b0(light);
    }
    return 1;
}

// --- the effects as the array keeps them ---------------------------------------

// The effects' vtable; Class_0073a9f0 is named by the first slot of its own
extern "C" const Vftable DAT_0073a9ec;

class Class_0073aa24 {
public:
    static const Vftable vftable;       // the base of the effects' array
};

static __forceinline void construct_elements(Class_0073a9f0 *effects, int count)
{
    memset((void *)effects, 0, count * sizeof *effects);
    for (; count; count--, effects++)
        if (effects)
            set_vftable(effects, &DAT_0073a9ec);
}

static __forceinline void destruct_elements(Class_0073a9f0 *effects, int count)
{
    for (; count; count--, effects++)
        effects->FUN_006ef080(0);
}

void Class_0073aa14::FUN_005704c0(int size, int grow, int release)
{
    resize(this, field_4, size, grow, release);
}

Class_0073aa14 *Class_0073aa14::FUN_00570720(unsigned flags)
{
    destruct_array(this, &Class_0073aa24::vftable, field_4);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073a9f0 *Class_0073a9f0::FUN_00570790(const Class_0073a9f0 &other)
{
    field_4 = other.field_4;
    field_8 = other.field_8;
    field_c = other.field_c;
    field_10 = other.field_10;
    field_14 = other.field_14;
    field_18 = other.field_18;
    field_1c = other.field_1c;
    field_20 = other.field_20;
    field_24 = other.field_24;
    field_28 = other.field_28;
    field_2c = other.field_2c;
    field_30 = other.field_30;
    field_34 = other.field_34;
    field_38 = other.field_38;
    field_3c = other.field_3c;
    field_40 = other.field_40;
    field_44 = other.field_44;
    field_48 = other.field_48;
    field_4c = other.field_4c;
    field_50 = other.field_50;
    field_54 = other.field_54;
    field_58 = other.field_58;
    return this;
}

int Class_0073aa14::FUN_00570350(Class_0073d078 *stream)
{
    int count = 0;
    int grow = 0;
    read_size(this, field_4, stream, count, grow);
    for (int i = 0; i < count; i++) {
        Class_0073a9f0 effect;
        set_vftable(&effect, &DAT_0073a9ec);
        if (!effect.FUN_0056d4a0(stream))
            stream->field_8 = STATUS_MISUSE;
        int index = field_8;
        FUN_005704c0(index + 1, -1, 1);
        field_4[index].FUN_00570790(effect);
        set_vftable(&effect, &Class_0072b394::vftable);
    }
    return 1;
}

int Class_0073aa14::FUN_00570440(Class_0073d078 *stream)
{
    write_size(this, stream);
    for (int i = 0; i < field_8; i++)
        if (!field_4[i].FUN_0056d620(stream))
            stream->field_8 = STATUS_MISUSE;
    return 1;
}

int Class_0073a9f0::FUN_0056d4a0(Class_0073d078 *stream)
{
    read_value(stream, field_4);
    read_value(stream, field_8);
    read_value(stream, field_c);
    read_value(stream, field_10);
    read_value(stream, field_14);
    read_value(stream, field_18);
    read_value(stream, field_1c);
    read_value(stream, field_20);
    read_value(stream, field_24);
    read_value(stream, field_28);
    read_value(stream, field_2c);
    read_value(stream, field_30);
    read_value(stream, field_34);
    read_value(stream, field_38);
    read_value(stream, field_3c);
    read_value(stream, field_40);
    read_value(stream, field_44);
    read_value(stream, field_48);
    read_value(stream, field_4c);
    read_value(stream, field_50);
    read_value(stream, field_54);
    read_value(stream, field_58);
    return 1;
}

int Class_0073a9f0::FUN_0056d620(Class_0073d078 *stream)
{
    write_value(stream, field_4);
    write_value(stream, field_8);
    write_value(stream, field_c);
    write_value(stream, field_10);
    write_value(stream, field_14);
    write_value(stream, field_18);
    write_value(stream, field_1c);
    write_value(stream, field_20);
    write_value(stream, field_24);
    write_value(stream, field_28);
    write_value(stream, field_2c);
    write_value(stream, field_30);
    write_value(stream, field_34);
    write_value(stream, field_38);
    write_value(stream, field_3c);
    write_value(stream, field_40);
    write_value(stream, field_44);
    write_value(stream, field_48);
    write_value(stream, field_4c);
    write_value(stream, field_50);
    write_value(stream, field_54);
    write_value(stream, field_58);
    return 1;
}

// --- the weather made, destroyed and saved --------------------------------------

Class_0073a9fc *Class_0073a9fc::FUN_0056d820()
{
    FUN_006ffb60();
    construct_array(&field_c);
    set_vftable(this, &vftable);
    field_8 = 0;
    field_20 = 0;
    field_24 = 0;
    field_28 = 0;
    field_2c = 0;
    field_30 = 0;
    field_34 = 0;
    field_38 = 0;
    field_3c = 0;
    field_40 = 0;
    field_44 = 0;
    field_48 = 60;
    field_60 = DAT_00767ac0.FUN_004ba710(0x11);
    field_64 = DAT_00767ac0.field_4.field_4[field_60 >> 16].field_c;
    field_68 = DAT_00767ac0.FUN_004ba710(0x12);
    field_6c = DAT_00767ac0.field_4.field_4[field_68 >> 16].field_c;
    field_50 = 0;
    field_54 = 0;
    field_4c = 90;
    field_58 = 20;
    field_5c = -1;
    return this;
}

void Class_0073a9fc::FUN_0056d950()
{
    set_vftable(this, &vftable);
    destruct_array(&field_c, &Class_0073aa24::vftable, field_c.field_4);
    set_vftable(this, &Class_0072b394::vftable);
}

Class_0073a9fc *Class_0073a9fc::FUN_0056d8d0(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct_array(&field_c, &Class_0073aa24::vftable, field_c.field_4);
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0073a9fc::FUN_0056d9b0(Class_0073d078 *stream)
{
    if (!Class_0073d138::FUN_006ffb90(stream))
        return 0;
    stream->FUN_006ef240((Class_0073d150 **)&field_8);
    if (!(&field_c)->FUN_00570350(stream))
        stream->field_8 = STATUS_MISUSE;
    read_value(stream, field_20);
    read_value(stream, field_24);
    read_value(stream, field_28);
    read_value(stream, field_2c);
    read_value(stream, field_30);
    read_value(stream, field_34);
    read_value(stream, field_38);
    read_value(stream, field_3c);
    read_value(stream, field_40);
    read_value(stream, field_44);
    read_value(stream, field_48);
    read_value(stream, field_4c);
    read_value(stream, field_50);
    read_value(stream, field_54);
    read_value(stream, field_58);
    read_value(stream, field_5c);
    field_60 = DAT_00767ac0.FUN_004ba710(0x11);
    field_64 = DAT_00767ac0.field_4.field_4[field_60 >> 16].field_c;
    field_68 = DAT_00767ac0.FUN_004ba710(0x12);
    field_6c = DAT_00767ac0.field_4.field_4[field_68 >> 16].field_c;
    return 1;
}

int Class_0073a9fc::FUN_0056db40(Class_0073d078 *stream)
{
    if (!Class_0073d138::FUN_006ffbb0(stream))
        return 0;
    stream->FUN_006ef0b0((Class_0073d150 *)field_8);
    if (!(&field_c)->FUN_00570440(stream))
        stream->field_8 = STATUS_MISUSE;
    write_value(stream, field_20);
    write_value(stream, field_24);
    write_value(stream, field_28);
    write_value(stream, field_2c);
    write_value(stream, field_30);
    write_value(stream, field_34);
    write_value(stream, field_38);
    write_value(stream, field_3c);
    write_value(stream, field_40);
    write_value(stream, field_44);
    write_value(stream, field_48);
    write_value(stream, field_4c);
    write_value(stream, field_50);
    write_value(stream, field_54);
    write_value(stream, field_58);
    write_value(stream, field_5c);
    return 1;
}
