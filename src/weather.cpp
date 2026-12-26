// A level's weather (Weather, src/level.h): the effects the scripts
// make, and the bytes by grid cell that say how much it rains or snows there.
#include <windows.h>
#include <math.h>
#include "player.h"
#include "params.h"
#include "unit.h"
#include "mission.h"
#include "resize.h"
#ifdef PORT
#include "../port/platform/error.h"
#endif

// WeatherEffect::kind, as the levels' natives call them (Storm makes a rain
// and a storm)
enum { RAIN, SNOW, STORM, METEOR_RAIN, WIND };

// WeatherEffect::phase
enum { GROWING, STAYING, FADING };

// The height at a tile, in a layer
extern "C" int __stdcall top_at_tile(int x, int y, int layer);

// The generator's next number, up to 0x7fff, as the game has it inline
static __forceinline int next_random()
{
    g_random_state = g_random_state * 214013 + 2531011;
    return (g_random_state >> 16) & 0x7fff;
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

void Weather::make_cells_again()
{
    level->clear_cell_darkness();
    int count = effects.count;
    for (int i = 0; i < count; i++) {
        WeatherEffect *effect = effects.elements;
        effect += i;
        switch (effect->kind) {
        case RAIN:
            step_rain_or_snow(effect, 1);
            break;
        case SNOW:
            step_rain_or_snow(effect, 1);
            break;
        }
    }
}

void Weather::set_level(Level *level)
{
    this->level = level;
}

void Weather::add_rain(int x, int y, int radius, int grow, int stay, int fade,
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
    WeatherEffect effect;
    effect.kind = RAIN;
    effect.centre_x = x >> 2;
    effect.centre_y = y >> 2;
    effect.radius = radius >> 2;
    effect.growing_ticks = grow;
    effect.staying_ticks = stay;
    effect.fading_ticks = fade;
    effect.full_strength = strength * 255 / 10;
    effect.fade_tick = effect.growing_ticks + effect.staying_ticks;
    effect.end_tick = effect.growing_ticks + effect.staying_ticks + effect.fading_ticks;
    effect.phase = GROWING;
    effect.last_step_ticks = 0;
    effect.ticks_so_far = 0;
    effect.next_step_tick = 40;
    effect.strength_now = 0;
    effect.drift_x = 0;
    effect.drift_y = 0;
    if (number == -1)
        effect.number = next_number++;
    else
        effect.number = number;
    effects.add(effect);
    rain_count++;
    find_overlaps();
}

void Weather::add_snow(int x, int y, int radius, int grow, int stay, int fade,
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
    WeatherEffect effect;
    effect.kind = SNOW;
    effect.centre_x = x >> 2;
    effect.centre_y = y >> 2;
    effect.radius = radius >> 2;
    effect.growing_ticks = grow;
    effect.staying_ticks = stay;
    effect.fading_ticks = fade;
    effect.full_strength = strength * 255 / 10;
    effect.fade_tick = effect.growing_ticks + effect.staying_ticks;
    effect.end_tick = effect.growing_ticks + effect.staying_ticks + effect.fading_ticks;
    effect.phase = GROWING;
    effect.last_step_ticks = 0;
    effect.ticks_so_far = 0;
    effect.next_step_tick = 60;
    effect.strength_now = 0;
    effect.drift_x = 0;
    effect.drift_y = 0;
    effect.number = next_number++;
    effects.add(effect);
    snow_count++;
    find_overlaps();
}

void Weather::add_storm(int x, int y, int radius, int grow, int stay, int fade,
                        int strength, int second, int number)
{
    limit_radius(radius);
    limit_time(grow);
    limit_time(stay);
    limit_time(fade);
    limit_strength(strength);
    limit_strength(second);
    WeatherEffect effect;
    effect.kind = STORM;
    effect.centre_x = x;
    effect.centre_y = y;
    effect.radius = radius;
    effect.growing_ticks = grow;
    effect.staying_ticks = stay;
    effect.fading_ticks = fade;
    effect.full_strength = strength;
    effect.second_strength = second;
    effect.fade_tick = effect.growing_ticks + effect.staying_ticks;
    effect.end_tick = effect.growing_ticks + effect.staying_ticks + effect.fading_ticks;
    effect.phase = GROWING;
    effect.last_step_ticks = 0;
    effect.ticks_so_far = 0;
    effect.next_step_tick = 20;
    effect.strength_now = 0;
    if (number == -1)
        effect.number = next_number++;
    else
        effect.number = number;
    effects.add(effect);
    storm_count++;
}

void Weather::add_rain_storm(int x, int y, int radius, int grow, int stay, int fade,
                             int rain, int strength, int second)
{
    int number = next_number++;
    add_rain(x, y, radius, grow, stay, fade, rain, number);
    add_storm(x, y, radius, grow, stay, fade, strength, second, number);
}

void Weather::add_meteor_rain(int x, int y, int radius, int grow, int stay, int fade,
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
    WeatherEffect effect;
    effect.kind = METEOR_RAIN;
    effect.centre_x = x;
    effect.centre_y = y;
    effect.radius = radius;
    effect.growing_ticks = grow;
    effect.staying_ticks = stay;
    effect.fading_ticks = fade;
    effect.full_strength = strength;
    effect.second_strength = second;
    if (direction != -1)
        effect.direction = direction;
    else
        effect.direction = random_below(256);
    if (angle != -1)
        effect.fall_angle = angle;
    else
        effect.fall_angle = random_below(17) + 0x30;
    effect.fade_tick = effect.growing_ticks + effect.staying_ticks;
    effect.end_tick = effect.growing_ticks + effect.staying_ticks + effect.fading_ticks;
    effect.phase = GROWING;
    effect.last_step_ticks = 0;
    effect.ticks_so_far = 0;
    effect.next_step_tick = 20;
    effect.strength_now = 0;
    effect.number = next_number++;
    effects.add(effect);
    meteor_rain_count++;
}

void Weather::add_wind(int grow, int stay, int fade, int strength, int direction)
{
    limit_time(grow);
    limit_time(stay);
    limit_time(fade);
    limit_strength(strength);
    WeatherEffect effect;
    effect.kind = WIND;
    effect.growing_ticks = grow;
    effect.staying_ticks = stay;
    effect.fading_ticks = fade;
    effect.full_strength = strength;
    effect.direction = direction & 0xff;
    effect.fade_tick = effect.growing_ticks + effect.staying_ticks;
    effect.end_tick = effect.growing_ticks + effect.staying_ticks + effect.fading_ticks;
    effect.phase = GROWING;
    effect.last_step_ticks = 0;
    effect.ticks_so_far = 0;
    effect.next_step_tick = 90;
    effect.strength_now = 0;
    effect.number = next_number++;
    effects.add(effect);
    wind_count++;
}

void Weather::strike_lightning(int x, int y, int strength)
{
    Position position(0, 0, 0);
    if (strength > 10)
        strength = 10;
    position.x = (x << 8) + 0x80;
    position.y = (y << 8) + 0x80;
    position.z = top_at_tile(x, y, 0);
    make_lightning_shot(&position, (lightning_entry_count - 1) * strength / 10);
}

// From above a tile's ground or water, 0x1000 up but no higher than 0x1f00
void Weather::drop_meteor(int x, int y, int strength)
{
    if (strength > 10)
        strength = 10;
    Position to((x << 8) + 0x80, (y << 8) + 0x80, 0);
    int water = g_water_height[y][x] & 0x1fff;
    int ground = g_ground_height[y][x];
    int height = ground >= water ? ground : water;
    to.z = height;
    Position from(to.x, to.y, 0);
    if (to.z + 0x1000 >= 0x1f00)
        from.z = 0x1f00;
    else
        from.z = height + 0x1000;
    make_meteor_shot(&from, &to, (meteor_count - 1) * strength / 10);
}

int Weather::is_bad_weather()
{
    return rain_count > 0 || snow_count > 0 || storm_count > 0;
}

int Weather::is_raining()
{
    return rain_count > 0;
}

int Weather::is_snowing()
{
    return snow_count > 0;
}

int Weather::is_tile_in_effect(int x, int y)
{
    int count = effects.count;
    for (int i = 0; i < count; i++) {
        const WeatherEffect *effect = &effects.elements[i];
        if (effect->kind == RAIN || effect->kind == SNOW) {
            int dx = effect->centre_x - (x >> 2), dy = effect->centre_y - (y >> 2);
            if ((int)sqrt(dy * dy + dx * dx) <= effect->radius)
                return 1;
        } else if (effect->kind == STORM) {
            int dx = effect->centre_x - x, dy = effect->centre_y - y;
            if ((int)sqrt(dy * dy + dx * dx) <= effect->radius)
                return 1;
        }
    }
    return 0;
}

// An effect's strength by its ticks: growing to the full, then fading
static __forceinline int strength_now(const WeatherEffect *effect)
{
    switch (effect->phase) {
    case GROWING:
        if (effect->ticks_so_far <= effect->growing_ticks)
            return effect->full_strength * effect->ticks_so_far / effect->growing_ticks;
    case STAYING:
        return effect->full_strength;
    case FADING:
        return (effect->end_tick - effect->ticks_so_far) * effect->full_strength / effect->fading_ticks;
    }
    return 0;
}

void Weather::step_rain_or_snow(WeatherEffect *effect, int again)
{
    int moved = 0;
    int x = effect->centre_x;
    int y = effect->centre_y;
    int wind_x = level->wind_x, wind_y = level->wind_y;
    int ticks = effect->ticks_so_far - effect->last_step_ticks;
    effect->drift_x += wind_x * ticks / 4;
    effect->drift_y += wind_y * ticks / 4;
    int step = effect->drift_x >> 10;
    if ((step < 0 ? -step : step) >= 1) {
        effect->centre_x = step + x;
        if (effect->drift_x > 0)
            effect->drift_x -= 1024;
        else
            effect->drift_x += 1024;
        moved = 1;
    }
    step = effect->drift_y >> 10;
    if ((step < 0 ? -step : step) >= 1) {
        effect->centre_y = step + y;
        if (effect->drift_y > 0)
            effect->drift_y -= 1024;
        else
            effect->drift_y += 1024;
        moved = 1;
    }
    if (moved && !again && effect->strength_now > 0)
        add_to_cells(x, y, effect->radius, -effect->strength_now);
    int strength = strength_now(effect);
    if (again)
        add_to_cells(effect->centre_x, effect->centre_y, effect->radius, strength);
    else if (moved || strength != effect->strength_now)
        put_in_cells(effect->centre_x, effect->centre_y, effect->radius, strength);
    effect->strength_now = strength;
}

void Weather::end_effect(WeatherEffect *effect)
{
    switch (effect->kind) {
    case RAIN:
        add_to_cells(effect->centre_x, effect->centre_y, effect->radius, -effect->strength_now);
        rain_count--;
        if (rain_count == 0 && snow_count == 0)
            level->clear_cell_darkness();
        break;
    case SNOW:
        add_to_cells(effect->centre_x, effect->centre_y, effect->radius, -effect->strength_now);
        snow_count--;
        if (rain_count == 0 && snow_count == 0)
            level->clear_cell_darkness();
        break;
    case STORM:
        storm_count--;
        break;
    case METEOR_RAIN:
        meteor_rain_count--;
        break;
    case WIND:
        wind_count--;
        break;
    }
}

// Whether any of the rains and snows overlap, each one's in does_overlap; the
// cells are made again a while after they do, and at once when they stop
int Weather::find_overlaps()
{
    int overlap = 0;
    int count = effects.count;
    for (int i = 0; i < count; i++) {
        WeatherEffect *effect = effects.elements;
        effect += i;
        if (effect->kind == RAIN || effect->kind == SNOW) {
            effect->does_overlap = 0;
            for (int j = 0; j < count; j++) {
                if (j == i)
                    continue;
                const WeatherEffect *effects = this->effects.elements;
                if (effects[j].kind != RAIN && effects[j].kind != SNOW)
                    continue;
                int dy = effects[i].centre_y - effects[j].centre_y;
                int dx = effects[i].centre_x - effects[j].centre_x;
                if ((int)sqrt(dx * dx + dy * dy) < effects[i].radius + effects[j].radius) {
                    overlap = 1;
                    this->effects.elements[i].does_overlap = 1;
                    break;
                }
            }
        }
    }
    if (has_overlaps && !overlap)
        cells_to_be_made = 1;
    has_overlaps = overlap;
    if (overlap)
        cell_ticks_left = rain_count > 0 ? 40 : 60;
    return overlap;
}

// One effect sent on: from growing or staying to fading, or halfway to the
// end of that
static __forceinline void send_on(WeatherEffectArray *effects, int index)
{
    int &ticks = effects->elements[index].ticks_so_far;
    if (ticks < effects->elements[index].fade_tick) {
        ticks = effects->elements[index].fade_tick;
        effects->elements[index].next_step_tick = effects->elements[index].ticks_so_far + 1;
    } else if (ticks < effects->elements[index].end_tick) {
        ticks += (effects->elements[index].end_tick - ticks) / 2;
        effects->elements[index].next_step_tick = effects->elements[index].ticks_so_far + 1;
    }
}

void Weather::fade_longest_at(int x, int y)
{
    int longest = -1, best = -1;
    int count = effects.count;
    for (int i = 0; i < count; i++) {
        const WeatherEffect *effect = &effects.elements[i];
        if (effect->kind == RAIN || effect->kind == SNOW) {
            int dx = effect->centre_x - (x >> 2), dy = effect->centre_y - (y >> 2);
            if ((int)sqrt(dy * dy + dx * dx) <= effect->radius
                && effect->end_tick - effect->ticks_so_far > longest) {
                longest = effect->end_tick - effect->ticks_so_far;
                best = i;
            }
        } else if (effect->kind == STORM) {
            int dx = effect->centre_x - x, dy = effect->centre_y - y;
            if ((int)sqrt(dy * dy + dx * dx) <= effect->radius
                && effect->end_tick - effect->ticks_so_far > longest) {
                longest = effect->end_tick - effect->ticks_so_far;
                best = i;
            }
        }
    }
    if (best == -1)
        return;
    // the other half of a storm has the same number
    int other = -1;
    for (int j = 0; j < count; j++) {
        if (j != best && effects.elements[j].number == effects.elements[best].number) {
            other = j;
            break;
        }
    }
    send_on(&effects, best);
    if (other != -1)
        send_on(&effects, other);
}

// --- what the weather does as time goes ------------------------------------------

// By radius and row, from a radius above the middle to one below: the
// columns a circle has there, first and last, 32 the middle
extern "C" int g_circle_columns[32][64][2];

// By grid cell, how much it rains or snows there
extern "C" BYTE g_cell_darkness[GRID_WIDTH][GRID_WIDTH];

// By an effect's second strength, tenths a lightning or meteor's own is one
// of: twenty to pick from
extern "C" int g_strength_tenths[11][20];

// By angle, 0 to 255: the sine, the cosine and the tangent
extern "C" float g_cosines[256];
extern "C" float g_sines[256];
extern "C" float g_tangents[256];

static __forceinline float cosine(BYTE angle) { return g_cosines[angle]; }
static __forceinline float sine(BYTE angle) { return g_sines[angle]; }
static __forceinline float tangent(int angle) { return g_tangents[angle]; }

// To the nearest whole number, as the FPU rounds
static __forceinline void round_to(float value, int *whole)
{
#ifdef PORT
    *whole = moon_fistp(value);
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

void Weather::add_to_cells(int x, int y, int radius, int strength)
{
    if (strength > 0xff)
        strength = 0xff;
    int beyond = strength * 50 / 100, edge = strength * 75 / 100;
    RECT edges = level->edges;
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
        const int *span = g_circle_columns[radius][radius + y - row];
        int column = span[0] + x - 32;
        if (column < left)
            column = left;
        int last = span[1] + x - 32;
        if (last > right)
            last = right;
        for (; column <= last; column++) {
            int amount = g_cell_darkness[row][column]
                         + share(column, row, x, y, radius, strength, edge, beyond);
            if (amount < 0)
                amount = 0;
            else if (amount > 0xff)
                amount = 0xff;
            g_cell_darkness[row][column] = amount;
        }
    }
}

void Weather::put_in_cells(int x, int y, int radius, int strength)
{
    if (strength > 0xff)
        strength = 0xff;
    int beyond = strength * 50 / 100, edge = strength * 75 / 100;
    RECT edges = level->edges;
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
        const int *span = g_circle_columns[radius][radius + y - row];
        int column = span[0] + x - 32;
        if (column < left)
            column = left;
        int last = span[1] + x - 32;
        if (last > right)
            last = right;
        for (; column <= last; column++)
            g_cell_darkness[row][column] =
                share(column, row, x, y, radius, strength, edge, beyond);
    }
}

// A random place in an effect's circle, in tiles
static __forceinline void random_place(const WeatherEffect *effect, int *x, int *y)
{
    int tiles = next_random() % (effect->radius + 1);
    int angle = random_below(256);
    float distance = (float)tiles;
    round_to(sine(angle) * distance, x);
    round_to(cosine(angle) * distance, y);
    *x += effect->centre_x;
    *y = effect->centre_y - *y;
}

// How strong the next one is, in tenths of the strongest
static __forceinline int next_strength(int strength)
{
    return g_strength_tenths[strength][random_below(20)];
}

void Weather::strike_storm_lightning(WeatherEffect *effect)
{
    RECT edges = {0, 0, 0, 0};
    Position position(0, 0, 0);
    edges = level->edges;
    int x, y;
    random_place(effect, &x, &y);
    if (x < edges.left || x >= edges.right || y < edges.top || y >= edges.bottom)
        return;
    int height;
    find_highest_tile_near(&x, &y, &height, &edges);
    position.z = height;
    position.x = (x << 8) + 0x80;
    position.y = (y << 8) + 0x80;
    make_lightning_shot(&position, next_strength(effect->second_strength) * (lightning_entry_count - 1) / 10);
}

void Weather::drop_rain_meteor(WeatherEffect *effect)
{
    RECT edges = {0, 0, 0, 0};
    Position to(0, 0, 0), from(0, 0, 0);
    edges = level->edges;
    int x, y;
    random_place(effect, &x, &y);
    if (x < edges.left || x >= edges.right || y < edges.top || y >= edges.bottom)
        return;
    to.x = (x << 8) + 0x80;
    to.y = (y << 8) + 0x80;
    int water = g_water_height[y][x] & 0x1fff;
    int ground = g_ground_height[y][x];
    to.z = ground >= water ? ground : water;
    int direction = random_below(8) + effect->direction - 4;
    int angle = random_below(4) + effect->fall_angle - 4;
    int distance;
    if (angle != 0 && angle != 0x80)
        round_to(4096.0f / tangent(angle), &distance);
    else
        distance = 0;
    int from_x, from_y;
    round_to(sine(direction) * distance, &from_x);
    round_to(cosine(direction) * distance, &from_y);
    from_x += to.x;
    from_y = to.y - from_y;
    if (from_x >> 8 < edges.left)
        from_x = edges.left << 8;
    else if (from_x >> 8 >= edges.right)
        from_x = (edges.right << 8) - 0x100;
    if (from_y >> 8 < edges.top)
        from_y = edges.top << 8;
    else if (from_y >> 8 >= edges.bottom)
        from_y = (edges.bottom << 8) - 0x100;
    from.x = from_x;
    from.y = from_y;
    if (to.z + 0x1000 >= 0x1f00)
        from.z = 0x1f00;
    else
        from.z = to.z + 0x1000;
    make_meteor_shot(&from, &to,
                     next_strength(effect->second_strength) * (meteor_count - 1) / 10);
}

void Weather::find_highest_tile_near(int *x, int *y, int *height, const RECT *edges)
{
    int radius = random_below(3) == 0 ? random_below(3) + 4 : random_below(3) + 6;
    int left = *x - radius < edges->left ? edges->left : *x - radius;
    int right = *x + radius >= edges->right ? edges->right - 1 : *x + radius;
    int top = *y - radius >= edges->top ? *y - radius : edges->top;
    int bottom = *y + radius >= edges->bottom ? edges->bottom - 1 : *y + radius;
    *height = 0;
    for (int row = top; row <= bottom; row++) {
        for (int column = left; column <= right; column++) {
            int here = top_at_tile(column, row, 0);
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

void Weather::change_own_wind()
{
    int x = random_below(3) - 1, y = random_below(3) - 1;
    limit_wind(own_wind_x, x);
    limit_wind(own_wind_y, y);
    level->change_wind(own_wind_x, own_wind_y);
}

// The units in the cells: covered where it snows, bit by bit, up to what
// the cell has; elsewhere less so each time
int Weather::cover_units_with_snow()
{
    int some = 0;
    RECT edges = level->edges;
    int left = edges.left >> 2, top = edges.top >> 2;
    int right = (edges.right - 1) >> 2, bottom = (edges.bottom - 1) >> 2;
    for (int row = top; row <= bottom; row++) {
        for (int column = left; column <= right; column++) {
            int amount = g_cell_darkness[row][column];
            int step = amount / 50;
            CellArray **cell = &g_cells[row * GRID_WIDTH + column];
            if (step > 0) {
                int most = amount * 0xff / 0xff;
                int index = -1;
                while (List<ByDeleting>::next_live(*cell, index)) {
                    PlacedObject *unit = (PlacedObject *)(*cell)->elements[index];
                    if ((unit->class_bits() & 0x401) == 0x401 || unit->parent
                        || unit->position.layer())
                        continue;
                    some = 1;
                    if (unit->cover + step > most)
                        unit->cover = most;
                    else
                        unit->cover += step;
                }
            } else {
                int index = -1;
                while (List<ByDestructor>::next_live(*cell, index)) {
                    PlacedObject *unit = (PlacedObject *)(*cell)->elements[index];
                    if ((unit->class_bits() & 0x401) == 0x401 || unit->parent
                        || unit->position.layer())
                        continue;
                    int cover = unit->cover;
                    if (cover > 3) {
                        some = 1;
                        unit->cover = cover - 3;
                    } else
                        unit->cover = 0;
                }
            }
        }
    }
    return some;
}

// The ticks until a storm or meteor rain has its next one, by how large and
// strong it is
static __forceinline int next_one(int ticks, const WeatherEffect *effect)
{
    int middle = ticks / (effect->radius * effect->strength_now);
    if (middle > 1)
        return random_below(middle) + middle / 2;
    return 1;
}

int Weather::tick(int)
{
    int overlap = has_overlaps || cells_to_be_made;
    int again = 0;
    if (overlap && cell_ticks_left-- <= 0) {
        again = 1;
        cells_to_be_made = 0;
        cell_ticks_left = rain_count > 0 ? 40 : 60;
        level->clear_cell_darkness();
    }
    int blow = 0;
    int wind_x = 0, wind_y = 0;
    if (wind_count > 0 && wind_ticks_left-- <= 0) {
        blow = 1;
        wind_ticks_left = 90;
        level->set_wind(0, 0);
    }
    int count = effects.count;
    for (int i = 0; i < count; i++) {
        if (overlap && (effects.elements[i].kind == RAIN || effects.elements[i].kind == SNOW)) {
            effects.elements[i].ticks_so_far++;
            if (!again)
                continue;
        } else if (effects.elements[i].kind == WIND) {
            effects.elements[i].ticks_so_far++;
            if (!blow)
                continue;
        } else {
            effects.elements[i].ticks_so_far++;
            if (effects.elements[i].ticks_so_far != effects.elements[i].next_step_tick)
                continue;
        }
        if (effects.elements[i].ticks_so_far < effects.elements[i].growing_ticks)
            effects.elements[i].phase = GROWING;
        else if (effects.elements[i].ticks_so_far < effects.elements[i].fade_tick)
            effects.elements[i].phase = STAYING;
        else if (effects.elements[i].ticks_so_far < effects.elements[i].end_tick)
            effects.elements[i].phase = FADING;
        else {
            end_effect(&effects.elements[i]);
            effects.remove_at(i);
            i--;
            count--;
            find_overlaps();
            continue;
        }
        WeatherEffect *effect = &effects.elements[i];
        int ticks;
        switch (effect->kind) {
        case RAIN:
            step_rain_or_snow(effect, again);
            ticks = 40;
            break;
        case SNOW:
            step_rain_or_snow(effect, again);
            ticks = 60;
            break;
        case STORM:
            effect->strength_now = strength_now(effect);
            if (effect->strength_now == 0)
                ticks = 20;
            else {
                strike_storm_lightning(effect);
                ticks = next_one(400, effect);
            }
            break;
        case METEOR_RAIN:
            effect->strength_now = strength_now(effect);
            if (effect->strength_now == 0)
                ticks = 20;
            else {
                drop_rain_meteor(effect);
                ticks = next_one(500, effect);
            }
            break;
        case WIND: {
            effect->strength_now = strength_now(effect);
            float strength = (float)effect->strength_now;
            wind_x += (int)(sine(effect->direction) * strength);
            wind_y -= (int)(cosine(effect->direction) * strength);
            ticks = 90;
            break;
        }
        default:
            ticks = 1;
        }
        effects.elements[i].last_step_ticks = effects.elements[i].ticks_so_far;
        effects.elements[i].next_step_tick = effects.elements[i].ticks_so_far + ticks;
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
        level->set_wind(wind_x, wind_y, strength);
    }
    if (cell_check_ticks-- <= 0) {
        cell_check_ticks = 60;
        if (snow_count > 0 || had_snow)
            had_snow = cover_units_with_snow();
    }
    if (wind_change_ticks-- <= 0) {
        wind_change_ticks = 20;
        change_own_wind();
    }
    int time = g_world_tick >> 6 & 0xff;
    if ((time ^ last_light_time) & ~3) {
        last_light_time = time;
        int light = level->daylight_now();
        if (light != level->daylight)
            level->set_daylight(light);
    }
    return 1;
}

// --- the effects as the array keeps them ---------------------------------------

// The effects' vtable; WeatherEffect is named by the first slot of its own
extern "C" const Vftable g_weather_effect_vftable;

class WeatherEffectArrayBase {
public:
    static const Vftable vftable;       // the base of the effects' array
};

static __forceinline void construct_elements(WeatherEffect *effects, int count)
{
    memset((void *)effects, 0, count * sizeof *effects);
    for (; count; count--, effects++)
        if (effects)
            set_vftable(effects, &g_weather_effect_vftable);
}

static __forceinline void destruct_elements(WeatherEffect *effects, int count)
{
    for (; count; count--, effects++)
        effects->deleting_destructor(0);
}

void WeatherEffectArray::set_size(int size, int grow, int release)
{
    resize(this, elements, size, grow, release);
}

WeatherEffectArray *WeatherEffectArray::deleting_destructor(unsigned flags)
{
    destruct_array(this, &WeatherEffectArrayBase::vftable, elements);
    if (flags & 1)
        deallocate(this);
    return this;
}

WeatherEffect *WeatherEffect::assign(const WeatherEffect &other)
{
    kind = other.kind;
    number = other.number;
    centre_x = other.centre_x;
    centre_y = other.centre_y;
    radius = other.radius;
    growing_ticks = other.growing_ticks;
    staying_ticks = other.staying_ticks;
    fading_ticks = other.fading_ticks;
    full_strength = other.full_strength;
    second_strength = other.second_strength;
    direction = other.direction;
    fall_angle = other.fall_angle;
    fade_tick = other.fade_tick;
    end_tick = other.end_tick;
    phase = other.phase;
    last_step_ticks = other.last_step_ticks;
    ticks_so_far = other.ticks_so_far;
    next_step_tick = other.next_step_tick;
    strength_now = other.strength_now;
    does_overlap = other.does_overlap;
    drift_x = other.drift_x;
    drift_y = other.drift_y;
    return this;
}

#ifdef PORT
// The port once wrote saves without the effects: their count, and then at once the sixteen
// numbers that Weather has after them. Five of those, from the second on, count the effects
// by kind, so they add up to the count. In a whole save the first effect is there, a byte (its
// kind) before its numbers: what lies in those five places is 256 times its place, its radius
// and how long it grows and stays, whose sum is never a count from 1 to 255. So it's certain
// which of the two a save is, and one without its effects goes on with its weather over.
enum { EFFECT_BYTES = 2 + 20 * 4, NUMBERS_AFTER = 16 };

static bool are_numbers_after(const int *numbers, int count)
{
    int kinds = 0;
    for (int i = 1; i <= 5; i++) {
        if (numbers[i] < 0 || numbers[i] > count)
            return false;
        kinds += numbers[i];
    }
    return count < 256 && kinds == count;
}

// The effects, or Weather's numbers in their place: whether it was those
static bool read_effects(WeatherEffectArray *effects, Stream *stream, int *numbers)
{
    int count = 0;
    int grow = 0;
    read_size(effects, effects->elements, stream, count, grow);
    if (count <= 0 || !stream->good())
        return false;
    unsigned char bytes[EFFECT_BYTES];
    stream->read(bytes, NUMBERS_AFTER * 4);
    memcpy(numbers, bytes, NUMBERS_AFTER * 4);
    if (are_numbers_after(numbers, count))
        return true;
    stream->read(bytes + NUMBERS_AFTER * 4, EFFECT_BYTES - NUMBERS_AFTER * 4);
    for (int i = 0; i < count && stream->good(); i++) {
        WeatherEffect effect;
        set_vftable(&effect, &g_weather_effect_vftable);
        if (i == 0) {
            unsigned char *data = bytes;
            int size = EFFECT_BYTES;
            BufferStream first;
            first.construct();
            first.open(&data, &size, MODE_READ, -1, 0);
            effect.read(&first);
            first.destruct();
        } else
            effect.read(stream);
        effects->set_size(i + 1, -1, 1);
        effects->elements[i].assign(effect);
        set_vftable(&effect, &ArrayRoot::vftable);
    }
    return false;
}
#endif

int WeatherEffectArray::read(Stream *stream)
{
    int count = 0;
    int grow = 0;
    read_size(this, elements, stream, count, grow);
    for (int i = 0; i < count; i++) {
        WeatherEffect effect;
        set_vftable(&effect, &g_weather_effect_vftable);
        if (!effect.read(stream))
            stream->status = STATUS_MISUSE;
        int index = this->count;
        set_size(index + 1, -1, 1);
        elements[index].assign(effect);
        set_vftable(&effect, &ArrayRoot::vftable);
    }
    return 1;
}

int WeatherEffectArray::write(Stream *stream)
{
    write_size(this, stream);
    for (int i = 0; i < count; i++)
        if (!elements[i].write(stream))
            stream->status = STATUS_MISUSE;
    return 1;
}

int WeatherEffect::read(Stream *stream)
{
    read_value(stream, kind);
    read_value(stream, number);
    read_value(stream, centre_x);
    read_value(stream, centre_y);
    read_value(stream, radius);
    read_value(stream, growing_ticks);
    read_value(stream, staying_ticks);
    read_value(stream, fading_ticks);
    read_value(stream, full_strength);
    read_value(stream, second_strength);
    read_value(stream, direction);
    read_value(stream, fall_angle);
    read_value(stream, fade_tick);
    read_value(stream, end_tick);
    read_value(stream, phase);
    read_value(stream, last_step_ticks);
    read_value(stream, ticks_so_far);
    read_value(stream, next_step_tick);
    read_value(stream, strength_now);
    read_value(stream, does_overlap);
    read_value(stream, drift_x);
    read_value(stream, drift_y);
    return 1;
}

int WeatherEffect::write(Stream *stream)
{
    write_value(stream, kind);
    write_value(stream, number);
    write_value(stream, centre_x);
    write_value(stream, centre_y);
    write_value(stream, radius);
    write_value(stream, growing_ticks);
    write_value(stream, staying_ticks);
    write_value(stream, fading_ticks);
    write_value(stream, full_strength);
    write_value(stream, second_strength);
    write_value(stream, direction);
    write_value(stream, fall_angle);
    write_value(stream, fade_tick);
    write_value(stream, end_tick);
    write_value(stream, phase);
    write_value(stream, last_step_ticks);
    write_value(stream, ticks_so_far);
    write_value(stream, next_step_tick);
    write_value(stream, strength_now);
    write_value(stream, does_overlap);
    write_value(stream, drift_x);
    write_value(stream, drift_y);
    return 1;
}

// --- the weather made, destroyed and saved --------------------------------------

Weather *Weather::construct()
{
    SavedObject::construct();
    construct_array(&effects);
    set_vftable(this, &vftable);
    level = 0;
    next_number = 0;
    rain_count = 0;
    snow_count = 0;
    storm_count = 0;
    meteor_rain_count = 0;
    wind_count = 0;
    has_overlaps = 0;
    cells_to_be_made = 0;
    cell_ticks_left = 0;
    had_snow = 0;
    cell_check_ticks = 60;
    lightning_entries = g_parameters.special_entry_id(0x11);
    lightning_entry_count = g_parameters.groups.elements[lightning_entries >> 16].entry_count;
    meteor_entries = g_parameters.special_entry_id(0x12);
    meteor_count = g_parameters.groups.elements[meteor_entries >> 16].entry_count;
    own_wind_x = 0;
    own_wind_y = 0;
    wind_ticks_left = 90;
    wind_change_ticks = 20;
    last_light_time = -1;
    return this;
}

void Weather::destruct()
{
    set_vftable(this, &vftable);
    destruct_array(&effects, &WeatherEffectArrayBase::vftable, effects.elements);
    set_vftable(this, &ArrayRoot::vftable);
}

Weather *Weather::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct_array(&effects, &WeatherEffectArrayBase::vftable, effects.elements);
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

int Weather::own_read(Stream *stream)
{
    if (!SavedObject::read(stream))
        return 0;
    stream->read_object((CountedObject **)&level);
#ifdef PORT
    int numbers[NUMBERS_AFTER];
    if (read_effects(&effects, stream, numbers)) {
        platform::log_line("a saved game without its weather, which goes on without: %d rains, %d snows, "
                           "%d storms, %d meteor rains, %d winds", numbers[1], numbers[2], numbers[3],
                           numbers[4], numbers[5]);
        // (the wind the effects made would blow for good)
        if (numbers[5])
            level->set_wind(0, 0);
        next_number = numbers[0];
        rain_count = snow_count = storm_count = meteor_rain_count = wind_count = 0;
        has_overlaps = 0;
        cells_to_be_made = 1;
        cell_ticks_left = 0;
        had_snow = numbers[9];
        cell_check_ticks = numbers[10];
        wind_ticks_left = numbers[11];
        own_wind_x = numbers[12];
        own_wind_y = numbers[13];
        wind_change_ticks = numbers[14];
        last_light_time = numbers[15];
    } else {
#else
    if (!(&effects)->read(stream))
        stream->status = STATUS_MISUSE;
#endif
    read_value(stream, next_number);
    read_value(stream, rain_count);
    read_value(stream, snow_count);
    read_value(stream, storm_count);
    read_value(stream, meteor_rain_count);
    read_value(stream, wind_count);
    read_value(stream, has_overlaps);
    read_value(stream, cells_to_be_made);
    read_value(stream, cell_ticks_left);
    read_value(stream, had_snow);
    read_value(stream, cell_check_ticks);
    read_value(stream, wind_ticks_left);
    read_value(stream, own_wind_x);
    read_value(stream, own_wind_y);
    read_value(stream, wind_change_ticks);
    read_value(stream, last_light_time);
#ifdef PORT
    }
#endif
    lightning_entries = g_parameters.special_entry_id(0x11);
    lightning_entry_count = g_parameters.groups.elements[lightning_entries >> 16].entry_count;
    meteor_entries = g_parameters.special_entry_id(0x12);
    meteor_count = g_parameters.groups.elements[meteor_entries >> 16].entry_count;
    return 1;
}

int Weather::own_write(Stream *stream)
{
    if (!SavedObject::write(stream))
        return 0;
    stream->write_object((CountedObject *)level);
    if (!(&effects)->write(stream))
        stream->status = STATUS_MISUSE;
    write_value(stream, next_number);
    write_value(stream, rain_count);
    write_value(stream, snow_count);
    write_value(stream, storm_count);
    write_value(stream, meteor_rain_count);
    write_value(stream, wind_count);
    write_value(stream, has_overlaps);
    write_value(stream, cells_to_be_made);
    write_value(stream, cell_ticks_left);
    write_value(stream, had_snow);
    write_value(stream, cell_check_ticks);
    write_value(stream, wind_ticks_left);
    write_value(stream, own_wind_x);
    write_value(stream, own_wind_y);
    write_value(stream, wind_change_ticks);
    write_value(stream, last_light_time);
    return 1;
}
