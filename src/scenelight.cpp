// The day's light: a view's part of the scene (src/scene.h), as the time of
// day has it, or a tunnel's.
#include <windows.h>
#include <math.h>
#include <string.h>
#include "mission.h"
#include "scene.h"

extern "C" Colour g_rain_low_colour;    // the rain's and the snow's colours
extern "C" Colour g_rain_high_colour;   // (src/rainsnow.cpp)
extern "C" Colour DAT_00a20430;
extern "C" Colour DAT_00a20420;
extern "C" float g_fog_factor;          // the fog's three numbers
extern "C" float g_fog_power;           // (src/terrain.cpp)
extern "C" float g_fog_offset;
extern "C" LightColour g_sun_colour;        // the sun's light
extern "C" LightColour g_underwater_ambient_colour;
extern "C" LightColour g_underwater_sun_colour;

extern "C" int DAT_007501d4[PARTS];     // how long each part of the day is

// The console's commands' settings
extern "C" int DAT_009db8bc;            // so many ticks later in the day
extern "C" int DAT_009db8c0;            // a day goes by in 516 frames
extern "C" int DAT_009db8c8;            // two of the lights white

#define DAY 516                         // a day, as the parts are measured,
#define DAY_TICKS 0x4000                // and in ticks
#define PART 86

// Between two parts of the day
#define BETWEEN(table) ((table[next] - table[part]) * along + table[part])
#define BETWEEN_AT(table, i) ((table[next][i] - table[part][i]) * along + table[part][i])

static __forceinline void between(LightColour &light, const float table[PARTS][3], int part,
                                  int next, double along)
{
    light.parts[0] = (float)BETWEEN_AT(table, 0);
    light.parts[1] = (float)BETWEEN_AT(table, 1);
    light.parts[2] = (float)BETWEEN_AT(table, 2);
}

static __forceinline void between(Colour &colour, const float table[PARTS][4], int part,
                                  int next, double along)
{
    colour.parts[0] = (float)BETWEEN_AT(table, 0);
    colour.parts[1] = (float)BETWEEN_AT(table, 1);
    colour.parts[2] = (float)BETWEEN_AT(table, 2);
    colour.parts[3] = (float)BETWEEN_AT(table, 3);
}

static __forceinline void set_light(LightColour &light, float red, float green, float blue)
{
    light.parts[0] = red;
    light.parts[1] = green;
    light.parts[2] = blue;
}

// A tick's within its day, also when it's before the first
static __forceinline int within_day(int ticks)
{
    ticks %= DAY_TICKS;
    if (ticks < 0)
        ticks += DAY_TICKS;
    return ticks;
}

#define TURN 256
#define PI_DOUBLE 3.14159

extern "C" void set_day_light()
{
    int time;
    if (DAT_009db8c0)
        time = (unsigned)g_frame_number % DAY;
    else
        time = within_day((int)((g_world_tick & (DAY_TICKS - 1)) + DAT_009db8bc + PART / 2)) * DAY
            / DAY_TICKS;
    g_sun_place = time;

    int part = 0;
    int next = 1;
    int end = 0;
    for (int i = 0; i < PARTS; i++) {
        end += DAT_007501d4[i];
        if (time < end) {
            part = i;
            time += DAT_007501d4[1] - end;
            next = i < PARTS - 1 ? i + 1 : 0;
            break;
        }
    }
    double along = time * (1.0f / PART);

    between(g_ambient_light, g_ambient_light_colours, part, next, along);
    g_scene_ambient_light = g_ambient_light;
    between(g_sun_colour, g_sun_light_colours, part, next, along);
    between(g_underwater_ambient_colour, DAT_009db4e0, part, next, along);
    if (DAT_009db8c8)
        set_light(g_underwater_ambient_colour, 1.0f, 1.0f, 1.0f);
    between(g_underwater_sun_colour, DAT_009db498, part, next, along);
    if (DAT_009db8c8)
        set_light(g_underwater_sun_colour, 1.0f, 1.0f, 1.0f);
    between(g_rain_low_colour, g_rain_colours, part, next, along);
    between(g_rain_high_colour, g_rain_end_colours, part, next, along);
    between(DAT_00a20430, g_snow_colours, part, next, along);
    between(DAT_00a20420, g_snow_end_colours, part, next, along);
    g_fog_colour[0] = (float)BETWEEN_AT(g_fog_colours, 0);
    g_fog_colour[1] = (float)BETWEEN_AT(g_fog_colours, 1);
    g_fog_colour[2] = (float)BETWEEN_AT(g_fog_colours, 2);
    g_fog_factor = (float)BETWEEN(g_fog_a);
    g_fog_power = (float)BETWEEN(g_fog_b);
    g_fog_offset = (float)BETWEEN(g_fog_c);

    // Where the sun is, going round once a day: x and y, and z from them
    double angle = g_sun_place * (2 * PI_DOUBLE / DAY);
    float x = rounded(sin(angle));
    double y = -cos(angle) * g_sines[g_sun_light_angle];
    float y_square = rounded(y * y);
    float x_square = rounded((double)x * x);
    double square = (double)x * x + y_square;
    float across = rounded(square);
    double z = square < 1.0f ? sqrt(1.0f - square) : 0.0f;
    double scale = 1.0f / sqrt(z * z + x_square + y_square);
    g_sun_vector.direction[0] = (float)(x * scale);
    g_sun_vector.direction[1] = (float)(y * scale);
    g_sun_vector.direction[2] = (float)(z * scale);
    g_shadow_length = (float)(sqrt((double)across) / (z + 1.0f));
    g_sun_direction = (-(TURN / 4) - (int)(atan2(y, (double)x) * (TURN / 2 / PI_DOUBLE))) & (TURN - 1);

    if (view_camera().layer) {
        // A tunnel: one light everywhere, no sun and no fog
        g_fog_colour[0] = 0;
        g_fog_colour[1] = 0;
        g_fog_colour[2] = 0;
        g_ambient_light = g_tunnel_ambient;
        g_scene_ambient_light = g_tunnel_ambient;
        set_light(g_sun_colour, 0, 0, 0);
        set_light(g_underwater_sun_colour, 0, 0, 0);
        g_sun_vector.direction[0] = g_light_sun_directions[3][0];
        g_sun_vector.direction[1] = g_light_sun_directions[3][1];
        g_sun_vector.direction[2] = g_light_sun_directions[3][2];
        g_underwater_ambient_colour = g_tunnel_ambient;
    }
}
