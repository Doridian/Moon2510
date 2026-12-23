// The day's light: a view's part of the scene (src/scene.h), as the time of
// day has it, or a tunnel's.
#include <windows.h>
#include <math.h>
#include <string.h>
#include "mission.h"
#include "scene.h"

extern "C" Type_005f0a20 DAT_00a20450;  // the rain's and the snow's colours
extern "C" Type_005f0a20 DAT_00a20440;  // (src/rainsnow.cpp)
extern "C" Type_005f0a20 DAT_00a20430;
extern "C" Type_005f0a20 DAT_00a20420;
extern "C" float DAT_00a30874;          // the fog's three numbers
extern "C" float DAT_00a30878;          // (src/terrain.cpp)
extern "C" float DAT_00a3087c;
extern "C" Type_00617880 DAT_009dd028;  // the sun's light
extern "C" Type_00617880 DAT_009dd008;
extern "C" Type_00617880 DAT_009dd018;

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

static __forceinline void between(Type_00617880 &light, const float table[PARTS][3], int part,
                                  int next, double along)
{
    light.field_0[0] = (float)BETWEEN_AT(table, 0);
    light.field_0[1] = (float)BETWEEN_AT(table, 1);
    light.field_0[2] = (float)BETWEEN_AT(table, 2);
}

static __forceinline void between(Type_005f0a20 &colour, const float table[PARTS][4], int part,
                                  int next, double along)
{
    colour.field_0[0] = (float)BETWEEN_AT(table, 0);
    colour.field_0[1] = (float)BETWEEN_AT(table, 1);
    colour.field_0[2] = (float)BETWEEN_AT(table, 2);
    colour.field_0[3] = (float)BETWEEN_AT(table, 3);
}

static __forceinline void set_light(Type_00617880 &light, float red, float green, float blue)
{
    light.field_0[0] = red;
    light.field_0[1] = green;
    light.field_0[2] = blue;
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

extern "C" void FUN_005cff70()
{
    int time;
    if (DAT_009db8c0)
        time = (unsigned)DAT_009dd0c8 % DAY;
    else
        time = within_day((int)((DAT_00767a50 & (DAY_TICKS - 1)) + DAT_009db8bc + PART / 2)) * DAY
            / DAY_TICKS;
    DAT_009db894 = time;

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

    between(DAT_009dcff8, DAT_009db740, part, next, along);
    DAT_009dcfe8 = DAT_009dcff8;
    between(DAT_009dd028, DAT_009db6f8, part, next, along);
    between(DAT_009dd008, DAT_009db4e0, part, next, along);
    if (DAT_009db8c8)
        set_light(DAT_009dd008, 1.0f, 1.0f, 1.0f);
    between(DAT_009dd018, DAT_009db498, part, next, along);
    if (DAT_009db8c8)
        set_light(DAT_009dd018, 1.0f, 1.0f, 1.0f);
    between(DAT_00a20450, DAT_009db698, part, next, along);
    between(DAT_00a20440, DAT_009db638, part, next, along);
    between(DAT_00a20430, DAT_009db5d8, part, next, along);
    between(DAT_00a20420, DAT_009db578, part, next, along);
    DAT_009db7f0[0] = (float)BETWEEN_AT(DAT_009db528, 0);
    DAT_009db7f0[1] = (float)BETWEEN_AT(DAT_009db528, 1);
    DAT_009db7f0[2] = (float)BETWEEN_AT(DAT_009db528, 2);
    DAT_00a30874 = (float)BETWEEN(DAT_009db7c0);
    DAT_00a30878 = (float)BETWEEN(DAT_009db7a8);
    DAT_00a3087c = (float)BETWEEN(DAT_009db790);

    // Where the sun is, going round once a day: x and y, and z from them
    double angle = DAT_009db894 * (2 * PI_DOUBLE / DAY);
    float x = rounded(sin(angle));
    double y = -cos(angle) * DAT_00a69d00[DAT_007501a8];
    float y_square = rounded(y * y);
    float x_square = rounded((double)x * x);
    double square = (double)x * x + y_square;
    float across = rounded(square);
    double z = square < 1.0f ? sqrt(1.0f - square) : 0.0f;
    double scale = 1.0f / sqrt(z * z + x_square + y_square);
    DAT_009dd048.field_0[0] = (float)(x * scale);
    DAT_009dd048.field_0[1] = (float)(y * scale);
    DAT_009dd048.field_0[2] = (float)(z * scale);
    DAT_009db800 = (float)(sqrt((double)across) / (z + 1.0f));
    DAT_009db804 = (-(TURN / 4) - (int)(atan2(y, (double)x) * (TURN / 2 / PI_DOUBLE))) & (TURN - 1);

    if (view_camera().field_84) {
        // A tunnel: one light everywhere, no sun and no fog
        DAT_009db7f0[0] = 0;
        DAT_009db7f0[1] = 0;
        DAT_009db7f0[2] = 0;
        DAT_009dcff8 = DAT_00a30868;
        DAT_009dcfe8 = DAT_00a30868;
        set_light(DAT_009dd028, 0, 0, 0);
        set_light(DAT_009dd018, 0, 0, 0);
        DAT_009dd048.field_0[0] = DAT_009db450[3][0];
        DAT_009dd048.field_0[1] = DAT_009db450[3][1];
        DAT_009dd048.field_0[2] = DAT_009db450[3][2];
        DAT_009dd008 = DAT_00a30868;
    }
}
