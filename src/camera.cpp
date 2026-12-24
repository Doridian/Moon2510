// The cameras' records (src/view.h, DAT_009dc7e0): moved, turned, brought
// nearer and kept above the ground; sent on their way step by step; and
// which of them each view (src/terrain.h, DAT_009dcd6c) shows.
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include "game.h"
#include "levels.h"
#include "lists.h"
#include "resize.h"
#include "terrain.h"
#include "unit.h"
#include "view.h"

#define TWO_PI 6.28318f
#define KEEP (-1.0f)                    // leaves a value as it is

extern "C" Type_00608380 DAT_009dc800;   // the map's to the camera
extern "C" int DAT_009dcd84;            // the distance follows from the slope
extern "C" int DAT_009dcd60;            // the cameras move
extern "C" Class_0073aec8 DAT_009dc7c8; // the records put away (0x5fc5e0)
extern "C" Type_009dcd6c DAT_009dcd18;  // the current view's, copied
extern "C" float LSDAT_0077004c;        // 1, or -1 to draw the map upside down
extern "C" float DAT_009dcd88;          // pixels to a tile at a depth of 1

extern "C" float DAT_0075108c;          // how much of a push is taken
extern "C" float DAT_00751090;          // and lost each time
extern "C" float DAT_00751094;          // the same as the ground rises or falls
extern "C" float DAT_00751098;
extern "C" int DAT_0075109c;            // the slope is kept between these two
extern "C" int DAT_007510a0;            // and the place inside the level's border
extern "C" float DAT_007510a4;          // the greatest slope
extern "C" float DAT_007510a8;          // the least
extern "C" float DAT_007510ac;          // the greatest distance
extern "C" float DAT_007510b0;          // the least
extern "C" float DAT_007510b4;          // the distance's share of
extern "C" float DAT_007510b8;          // and the slope's
extern "C" float DAT_007510bc;          // this
extern "C" float DAT_007510c0;          // how far the ears are beside the camera, below 0 the
                                        // other way round
extern "C" float DAT_007510c4;          // how far off a sound is as loud as it gets

// --- a record --------------------------------------------------------------------------

__forceinline void Type_005fb9b0::copy(const Type_005fb9b0 &other)
{
    field_0[0] = other.field_0[0];
    field_0[1] = other.field_0[1];
    field_0[2] = other.field_0[2];
    field_c = other.field_c;
    field_10 = other.field_10;
    field_14[0] = other.field_14[0];
    field_14[1] = other.field_14[1];
    field_1c = other.field_1c;
    field_20[0] = other.field_20[0];
    field_20[1] = other.field_20[1];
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
    field_5c[0] = other.field_5c[0];
    field_5c[1] = other.field_5c[1];
    field_64[0] = other.field_64[0];
    field_64[1] = other.field_64[1];
    field_6c[0] = other.field_6c[0];
    field_6c[1] = other.field_6c[1];
    field_74[0] = other.field_74[0];
    field_74[1] = other.field_74[1];
    field_7c = other.field_7c;
    field_80 = other.field_80;
    field_84 = other.field_84;
    field_88 = other.field_88;
    field_8c[0] = other.field_8c[0];
    field_8c[1] = other.field_8c[1];
    field_8c[2] = other.field_8c[2];
    field_98 = other.field_98;
    field_9c = other.field_9c;
    field_a0[0] = other.field_a0[0];
    field_a0[1] = other.field_a0[1];
    field_a0[2] = other.field_a0[2];
    field_ac = other.field_ac;
    field_b0 = other.field_b0;
    field_b4 = other.field_b4;
    field_b8 = other.field_b8;
    field_bc = other.field_bc;
    hold(field_c0, other.field_c0);
    field_c4 = other.field_c4;
    field_c8 = other.field_c8;
}

Type_005fb9b0 &Type_005fb9b0::FUN_005d6b70(const Type_005fb9b0 &other)
{
    copy(other);
    return *this;
}

static __forceinline float absolute(const float &value)
{
    return value < 0 ? -value : value;
}

// The highest cell between two columns and two rows, on the ground or the
// water: 8 tiles in the tunnels
static __forceinline int highest(int left, int right, int top, int bottom, int layer,
                                 const Class_0073a940 *level)
{
    int most = 0;
    if (left < level->field_8.left)
        left = level->field_8.left;
    if (right >= level->field_8.right - 1)
        right = level->field_8.right - 1;
    if (top < level->field_8.top)
        top = level->field_8.top;
    if (bottom >= level->field_8.bottom - 1)
        bottom = level->field_8.bottom - 1;
    for (int x = left; x < right; x++) {
        for (int y = top; y < bottom; y++) {
            int height;
            if (layer == 0) {
                height = DAT_008180a0[y][x] & 0x1fff;
                if (DAT_0099c8b8[y][x] >= height)
                    height = DAT_0099c8b8[y][x];
            } else {
                height = 0x800;
            }
            if (most < height)
                most = height;
        }
    }
    return most;
}

// The same around a point, going over from cell to cell, in tiles
static __forceinline double height_around(float x, float y, int column, int row, int layer,
                                          const Class_0073a940 *level)
{
    float here = (float)highest(column - 2, column + 2, row - 2, row + 2, layer, level);
    float below = (float)highest(column - 2, column + 2, row - 1, row + 3, layer, level);
    float right = (float)highest(column - 1, column + 3, row - 2, row + 2, layer, level);
    float across = (float)highest(column - 1, column + 3, row - 1, row + 3, layer, level);
    double part = x - column;
    double upper = (right - here) * part + here;
    return ((y - row) * ((across - below) * part + below - upper) + upper) * 0.00390625f;
}

void Type_005fb9b0::FUN_005fa7b0(float x, float y, float distance, float angle, float slope)
{
    Class_0073a940 *current = DAT_00767abc;
    Class_0073a940 *level = 0;
    if (field_88 >= 0)
        DAT_00767abc = DAT_00767aac[field_88];
    if (x < 0)
        x = field_14[0];
    if (y < 0)
        y = field_14[1];
    if (angle < 0)
        angle = field_3c;
    if (slope < 0)
        slope = field_54;
    else if (DAT_007510b4 * field_1c + DAT_007510b8 * slope > DAT_007510bc || DAT_009dcd84)
        field_1c = (DAT_007510bc - DAT_007510b8 * slope) / DAT_007510b4;
    if (distance < 0)
        distance = field_1c;
    else if (DAT_007510b4 * field_1c + DAT_007510b8 * slope > DAT_007510bc || DAT_009dcd84)
        slope = (DAT_007510bc - DAT_007510b4 * distance) / DAT_007510b8;

    if (field_88 >= 0) {
        int followed = 0;
        if (field_c0) {
            if ((field_c0->field_4 & 4 || (field_c0->FUN_00404110() & 0x20101) == 0x20101)
                && field_c0->field_4 & 2) {
                if (((Class_007372b8 *)field_c0)
                        ->FUN_0054b6c0(DAT_00767a68->FUN_0047e0a0()->field_8->field_30)) {
                    x = ((Class_007372b8 *)field_c0)->FUN_004786b0() * 0.00390625f;
                    y = ((Class_007372b8 *)field_c0)->FUN_004786c0() * 0.00390625f;
                    if (field_c4)
                        angle = rounded(((Class_007372b8 *)field_c0)->field_2a * 0.0245436728f);
                    followed = 1;
                }
            }
            if (!followed && !(field_c0->field_4 & 0x20000)) {
                field_c0->give_up();
                field_c0 = 0;
            }
        }
        level = DAT_00767aac[field_88];
        int border = level->field_34;
        if (!DAT_007510a0)
            border = 0;
        if (x < level->field_8.left + (float)border + 1.0f)
            x = level->field_8.left + (float)border + 1.0f;
        if (x > level->field_8.right - 2.0f - (float)border)
            x = level->field_8.right - 2.0f - (float)border;
        if (y < level->field_8.top + (float)border + 1.0f)
            y = level->field_8.top + (float)border + 1.0f;
        if (y > level->field_8.bottom - 2.0f - (float)border)
            y = level->field_8.bottom - 2.0f - (float)border;
        if (DAT_0075109c) {
            if (slope > DAT_007510a4)
                slope = DAT_007510a4;
            if (slope < DAT_007510a8)
                slope = DAT_007510a8;
        } else if (slope > 1.55334175f) {
            slope = 1.55334175f;
        } else if (slope < 0) {
            slope = 0;
        }
        if (distance > DAT_007510ac)
            distance = DAT_007510ac;
        if (distance < DAT_007510b0)
            distance = DAT_007510b0;
        while (angle > TWO_PI)
            angle = rounded(angle - TWO_PI);
        while (angle < 0)
            angle = rounded(angle + TWO_PI);
    }

    double cosine = cos(angle);
    double sine = sin(angle);
    int turn = (int)(angle * 40.7436981f) & 0xff;
    field_5c[0] = (float)cosine;
    field_40 = turn;
    field_3c = angle;
    field_5c[1] = (float)sine;
    field_64[0] = (float)-sine;
    field_64[1] = (float)cosine;

    double down = cos(slope);
    float ahead = rounded(sin(slope));
    turn = (int)(slope * 40.7436981f) & 0xff;
    field_6c[0] = (float)down;
    field_74[0] = -ahead;
    field_4c = turn;
    field_74[1] = (float)down;
    field_50 = slope;
    field_6c[1] = ahead;

    int column = (int)x;
    int row = (int)y;
    double height = 0;
    if (field_88 >= 0)
        height = height_around(x, y, column, row, field_84, level);
    field_1c = distance;
    if (field_c8) {
        field_c = (float)height;
        field_c8 = 0;
    }
    if (down * distance + field_c < DAT_007510b0 + height)
        field_c = (float)height;
    double rise = height - field_c;
    float way = rise > 0.3f ? 1.0f : rise < -0.3f ? -1.0f : 0.0f;
    field_2c = DAT_00751094 * way - DAT_00751098 * field_2c;
    if (absolute(field_2c) < DAT_00751098 * 0.01f)
        field_2c = 0;
    float ground = rounded(field_c + field_2c);
    field_14[0] = x;
    field_c = ground;
    field_14[1] = y;
    field_0[2] = (float)(ground / down + distance);

    if (field_88 >= 0) {
        field_54 = slope;
        double camera_z = rounded(down * distance) + ground;
        for (;;) {
            // What's under the camera itself: while that's in the way, it goes up
            float camera_x = rounded(x - multiplied(ahead, field_5c[1], distance));
            float camera_y = rounded(multiplied(ahead, field_64[1], distance) + y);
            column = (int)camera_x;
            row = (int)camera_y;
            if (column < level->field_8.left + 1 || column > level->field_8.right - 2
                || row < level->field_8.top + 1 || row > level->field_8.bottom - 2)
                break;
            if (height_around(camera_x, camera_y, column, row, field_84, level) + 3.0f <= camera_z)
                break;
            slope = rounded(slope - 0.0174532793f);
            int last = 0;
            if (DAT_0075109c) {
                if (slope < DAT_007510a8) {
                    slope = DAT_007510a8;
                    last = 1;
                }
            } else if (slope < 0) {
                slope = 0;
                last = 1;
            }
            down = cos(slope);
            ahead = rounded(sin(slope));
            field_4c = (int)(slope * 40.7436981f) & 0xff;
            field_50 = slope;
            field_54 = slope;
            if (DAT_009dcd84)
                field_1c = (DAT_007510bc - DAT_007510b8 * slope) / DAT_007510b4;
            field_6c[0] = (float)down;
            field_74[0] = -ahead;
            field_74[1] = (float)down;
            field_6c[1] = ahead;
            if (last)
                break;
            camera_z = down * distance + ground;
        }
    }

    if (field_88 >= 0) {
        float camera_z = rounded(down * distance + ground);
        column = (int)(x - multiplied(ahead, field_5c[1], distance));
        row = (int)(multiplied(ahead, field_64[1], distance) + y);
        if (column >= level->field_8.left + 1 && column <= level->field_8.right - 2
            && row >= level->field_8.top + 1 && row <= level->field_8.bottom - 2) {
            float least = highest(column - 2, column + 2, row - 2, row + 2, field_84, level)
                * 0.00390625f + 1.0f;
            if (camera_z < least) {
                float more = least - camera_z;
                field_0[2] += more;
                field_c = ground + more;
            }
        }
    }
    double along = -ahead * (field_c / down);
    field_0[0] = (float)(along * field_5c[1] - x);
    field_0[1] = (float)(-(along * field_64[1]) - y);
    DAT_00767abc = current;
}

// One value a step nearer to where it's to be: there if that's as near
static __forceinline int step_to(float &value, float step, float end)
{
    double next = value + step;
    double after = next - end;
    if (after < 0)
        after = -after;
    if (absolute(rounded(value - end)) <= after)
        value = end;
    else
        value = (float)next;
    return absolute(value - end) < 0.0001f;
}

void Type_005fb9b0::FUN_005f9f00()
{
    if (field_b4 && field_b8 > 0) {
        field_b8--;
        field_b4 &= step_to(field_14[0], field_a0[0], field_8c[0]);
        field_b4 &= step_to(field_14[1], field_a0[1], field_8c[1]);
        field_b4 &= step_to(field_1c, field_a0[2], field_8c[2]);
        double next = field_ac + field_3c;
        if (next >= field_98 && field_3c <= field_98 && field_ac >= 0)
            field_3c = field_98;
        else if (next <= field_98 && field_3c >= field_98 && field_ac <= 0)
            field_3c = field_98;
        else
            field_3c = (float)next;
        while (next < TWO_PI)
            next += TWO_PI;
        field_b4 &= absolute(field_3c - field_98) < 0.0001f;
        field_b4 = !(step_to(field_54, field_b0, field_9c) & field_b4);
        FUN_005fa7b0(KEEP, KEEP, KEEP, KEEP, KEEP);
    }
}

void Type_005fb9b0::FUN_005fc400(int steps, float x, float y, float distance, float angle,
                                 float slope, int up)
{
    if (x < 0)
        x = field_14[0];
    if (y < 0)
        y = field_14[1];
    if (distance < 0)
        distance = field_1c;
    if (angle < 0)
        angle = field_3c;
    if (slope < 0)
        slope = field_50;
    while (angle >= TWO_PI)
        angle -= TWO_PI;
    while (angle < 0)
        angle += TWO_PI;
    field_b8 = steps;
    field_8c[0] = x;
    field_8c[1] = y;
    field_8c[2] = distance;
    field_a0[0] = (x - field_14[0]) / steps;
    field_a0[1] = (y - field_14[1]) / steps;
    field_a0[2] = (distance - field_1c) / steps;
    field_98 = angle;
    if (up) {
        field_ac = angle - field_3c;
        if (field_ac < 0)
            field_ac += TWO_PI;
    } else {
        field_ac = -(field_3c - angle);
        if (field_ac > 0)
            field_ac -= TWO_PI;
    }
    field_b4 = 1;
    field_9c = slope;
    field_ac /= steps;
    field_b0 = (slope - field_50) / steps;
}

// --- the views' ------------------------------------------------------------------------

// A view's record
static __forceinline Type_005fb9b0 *record_of(int view)
{
    return &DAT_009dc7e0.field_4[DAT_009dcd6c[view].field_30];
}

// All of them a step on; the current level stays
extern "C" void LS_00604e50()
{
    if (!DAT_009dcd60)
        return;
    Class_0073a940 *current = DAT_00767abc;
    for (int i = 0; i < DAT_009dc7e0.field_8; i++)
        DAT_009dc7e0.field_4[i].FUN_005f9f00();
    DAT_00767abc = current;
}

// Pushed ahead and aside
extern "C" void __stdcall FUN_005fa3e0(int view, float ahead, float aside)
{
    Type_005fb9b0 *record = record_of(view);
    record->field_20[0] += DAT_0075108c * ahead - DAT_00751090 * record->field_20[0];
    if (absolute(record->field_20[0]) < DAT_00751090 * 0.01f)
        record->field_20[0] = 0;
    record = record_of(view);
    record->field_20[1] += DAT_0075108c * aside - DAT_00751090 * record->field_20[1];
    if (absolute(record->field_20[1]) < DAT_00751090 * 0.01f)
        record->field_20[1] = 0;
}

// Brought nearer or farther
extern "C" void __stdcall FUN_005fa610(int view, float more)
{
    if (DAT_009dcd60) {
        Type_005fb9b0 *record = record_of(view);
        record->FUN_005fa7b0(KEEP, KEEP, more + record->field_1c, KEEP, KEEP);
    }
}

// Turned
extern "C" void __stdcall FUN_005fa670(int view, float by)
{
    if (DAT_009dcd60) {
        by *= 0.2f;
        Type_005fb9b0 *record = record_of(view);
        record->field_34 = by;
        float angle = by * 0.4f + record->field_3c;
        while (angle < 0)
            angle += TWO_PI;
        while (angle > TWO_PI)
            angle -= TWO_PI;
        record->FUN_005fa7b0(KEEP, KEEP, KEEP, angle, KEEP);
    }
}

// Tilted
extern "C" void __stdcall FUN_005fa730(int view, float by)
{
    if (DAT_009dcd60) {
        by *= 0.2f;
        Type_005fb9b0 *record = record_of(view);
        record->field_38 = by;
        by *= 0.1f;
        if (by != 0)
            record->FUN_005fa7b0(KEEP, KEEP, KEEP, KEEP, by + record->field_54);
    }
}

// The map's matrix, of the current camera
extern "C" void FUN_005fa4d0()
{
    // (a statement for each step: the last bit shows what is multiplied by what first)
    double across = DAT_009dd038 * LSDAT_0077004c;
    DAT_009dc800.field_0[3][3] = DAT_009dc840.field_7c;
    DAT_009dc800.field_0[0][0] = (float)(DAT_009dc840.field_5c[0] * across);
    DAT_009dc800.field_0[1][0] = (float)multiplied(DAT_009dd038, DAT_009dc840.field_5c[1], LSDAT_0077004c);
    DAT_009dc800.field_0[2][0] = (float)(across * 0.0f);
    double beside = DAT_009dc840.field_0[1] * DAT_009dc840.field_5c[1]
        + DAT_009dc840.field_0[0] * DAT_009dc840.field_5c[0];
    DAT_009dc800.field_0[3][0] = (float)multiplied(beside, DAT_009dd038, LSDAT_0077004c);
    double ahead = DAT_009dc840.field_64[1] * DAT_009dc840.field_0[1]
        + DAT_009dc840.field_64[0] * DAT_009dc840.field_0[0];
    DAT_009dc800.field_0[0][1] = (float)-(multiplied(DAT_009dc840.field_74[1], DAT_009dc840.field_64[0],
                                                     DAT_009dd034) * LSDAT_0077004c);
    double leaned = DAT_009dd034 * DAT_009dc840.field_74[1];
    DAT_009dc800.field_0[1][1] = (float)-multiplied(DAT_009dc840.field_64[1], leaned, LSDAT_0077004c);
    DAT_009dc800.field_0[2][1] = (float)-multiplied(DAT_009dd034, DAT_009dc840.field_74[0], LSDAT_0077004c);
    DAT_009dc800.field_0[3][1] = (float)-multiplied(leaned, LSDAT_0077004c, ahead);
    double deep = DAT_009dc840.field_7c * DAT_009dc840.field_6c[1];
    DAT_009dc800.field_0[0][2] = (float)-(DAT_009dc840.field_64[0] * deep);
    DAT_009dc800.field_0[1][2] = (float)-(deep * DAT_009dc840.field_64[1]);
    DAT_009dc800.field_0[2][2] = -(DAT_009dc840.field_6c[0] * DAT_009dc840.field_7c);
    DAT_009dc800.field_0[3][2] = (float)((DAT_009dc840.field_0[2]
        - DAT_009dc840.field_6c[1] * ahead) * DAT_009dc840.field_7c);
    DAT_009dcd88 = (float)multiplied(DAT_009dcd18.field_2c, DAT_009dc840.field_58, DAT_009dc840.field_7c);
}

// --- the speakers -----------------------------------------------------------------------

extern "C" int __stdcall FUN_005fb620(int setting)
{
    if (setting == 0 && DAT_007510c0 > 0)
        return 1;
    return 0;
}

extern "C" void __stdcall FUN_005fb650(int setting)
{
    if (setting == 0 && DAT_007510c0 < 0)
        DAT_007510c0 = -DAT_007510c0;
}

extern "C" void __stdcall FUN_005fb680(int setting)
{
    if (setting == 0)
        DAT_007510c0 = -absolute(DAT_007510c0);
}

// How loud a sound at a place is in each ear, 0 to 1
extern "C" void __stdcall FUN_005fb6c0(float x, float y, float z, float *left, float *right)
{
    float camera_x = rounded(DAT_009dc840.field_14[0]
        - DAT_009dc840.field_1c * DAT_009dc840.field_6c[1] * DAT_009dc840.field_5c[1]);
    float camera_y = rounded(DAT_009dc840.field_1c * DAT_009dc840.field_6c[1] * DAT_009dc840.field_64[1]
        + DAT_009dc840.field_14[1]);
    double above = DAT_009dc840.field_1c * DAT_009dc840.field_6c[0] + DAT_009dc840.field_c - z;
    double beside_x = DAT_007510c0 * DAT_009dc840.field_5c[0];
    double beside_y = DAT_007510c0 * DAT_009dc840.field_5c[1];
    float right_x = rounded(x - (beside_x + camera_x));
    float right_y = rounded(y - (beside_y + camera_y));
    float left_x = rounded(x - (camera_x - rounded(beside_x)));
    float left_y = rounded(y - (camera_y - rounded(beside_y)));
    float kept = rounded(above);        // the second time from memory
    *left = (float)(DAT_007510c4 / sqrt(added(above * above, right_y * right_y, right_x * right_x)));
    *right = (float)(DAT_007510c4 / sqrt(added(kept * kept, left_y * left_y, left_x * left_x)));
    *left = *left < 0 ? 0 : *left > 1.0f ? 1.0f : *left;
    *right = *right < 0 ? 0 : *right > 1.0f ? 1.0f : *right;
}

// --- a view ------------------------------------------------------------------------------

void Type_009dcd6c::FUN_005fb820(const RECT *place, int camera)
{
    field_c = *place;
    unsigned left = place->left;
    unsigned top = place->top;
    unsigned right = place->right;
    unsigned bottom = place->bottom;
    if (DAT_009dd034 > 0) {
        field_1c = (float)left;
        field_20 = DAT_009dcfc4 - (float)top;
        field_24 = (float)right;
        field_28 = DAT_009dcfc4 - (float)bottom;
    } else {
        field_1c = (float)left;
        field_20 = (float)top;
        field_24 = (float)right;
        field_28 = (float)bottom;
    }
    field_0 = (float)(place->bottom - place->top) / (place->right - place->left);
    field_38.left = field_38.top = field_38.right = field_38.bottom = 0;
    field_4 = (field_24 + field_1c) * 0.5f;
    field_8 = (field_28 + field_20) * 0.5f;
    field_2c = (place->right - place->left) / DAT_009dcfc8;
    if (camera >= 0)
        field_30 = camera;
}

extern "C" void __stdcall FUN_005fb960(int view, const RECT *place, int camera)
{
    if (view < DAT_009dcd68.field_8)
        DAT_009dcd6c[view].FUN_005fb820(place, camera);
}

extern "C" void __stdcall FUN_005fb990(int view, int camera)
{
    if (camera >= 0)
        DAT_009dcd6c[view].field_30 = camera;
}

extern "C" void __stdcall FUN_005fbd40(int view, int shown)
{
    DAT_009dcd6c[view].field_34 = shown;
}

// A record's level, place and layer, each -1 to leave it. What it followed is
// let go of
extern "C" void __stdcall FUN_005fb9b0(int camera, int level, int x, int y, int layer, int at_once)
{
    if (x >= 0 || y >= 0 || layer >= 0 || level >= 0)
        clear(DAT_009dc7e0.field_4[camera].field_c0, 0);
    Type_005fb9b0 *record = &DAT_009dc7e0.field_4[camera];
    if (level >= 0)
        record->field_88 = level;
    if (layer >= 0)
        record->field_84 = layer;
    record->field_c8 = at_once;
    record->field_58 = 1.7f;
    record->FUN_005fa7b0((float)x, (float)y, KEEP, KEEP, KEEP);
}

// A view made the current one, with its camera and its level. 0 if it isn't
// shown
extern "C" int __stdcall FUN_005fba90(int view)
{
    if (!DAT_009dcd60)
        return 0;
    if (!DAT_009dcd6c[view].field_34)
        return 0;
    DAT_009dcd18 = DAT_009dcd6c[view];
    DAT_009dc840.copy(DAT_009dc7e0.field_4[DAT_009dcd18.field_30]);
    DAT_009dc90c = view;
    DAT_00767abc = DAT_00767aac[DAT_009dc840.field_88];
    return 1;
}

// Where the current camera itself is
extern "C" void __stdcall FUN_005fc0a0(float *x, float *y, float *z)
{
    *x = DAT_009dc840.field_14[0]
        - DAT_009dc840.field_1c * DAT_009dc840.field_6c[1] * DAT_009dc840.field_5c[1];
    *y = DAT_009dc840.field_1c * DAT_009dc840.field_6c[1] * DAT_009dc840.field_64[1]
        + DAT_009dc840.field_14[1];
    *z = DAT_009dc840.field_1c * DAT_009dc840.field_6c[0] + DAT_009dc840.field_c;
}

// What a camera follows
extern "C" void __stdcall FUN_005fc100(int camera, Class_0073d150 *object)
{
    hold(DAT_009dc7e0.field_4[camera].field_c0, object);
}

// The camera of a view, or of the current one (-1), put somewhere at once,
extern "C" void __stdcall FUN_005fc1e0(float x, float y, float distance, float angle, float slope,
                                       int view)
{
    if (view == -1) {
        record_of(DAT_009dc90c)->field_b4 = 0;
        record_of(DAT_009dc90c)->FUN_005fa7b0(x, y, distance, angle, slope);
    } else {
        record_of(view)->field_b4 = 0;
        record_of(view)->FUN_005fa7b0(x, y, distance, angle, slope);
    }
}

// where it is,
extern "C" void __stdcall LS_006072c0(float *x, float *y, float *distance, float *angle,
                                      float *slope, int view)
{
    const Type_005fb9b0 *record;
    if (view == -1)
        record = record_of(DAT_009dc90c);
    else
        record = record_of(view);
    *x = record->field_14[0];
    *y = record->field_14[1];
    *angle = record->field_3c;
    *slope = record->field_54;
    *distance = record->field_1c;
}

// and sent there in so many steps
extern "C" void __stdcall FUN_005fc2c0(int steps, float x, float y, float distance, float angle,
                                       float slope, int up, int view)
{
    Type_005fb9b0 *record;
    if (view == -1) {
        record_of(DAT_009dc90c)->field_b4 = 1;
        record = record_of(DAT_009dc90c);
    } else {
        record_of(view)->field_b4 = 1;
        record = record_of(view);
    }
    record->FUN_005fc400(steps, x, y, distance, angle, slope, up);
}

// The angle round of a view's camera, 256 to a turn
extern "C" int __stdcall FUN_005fc5a0(int view)
{
    if (view == DAT_009dc90c)
        return DAT_009dc840.field_40;
    return record_of(view)->field_40;
}

// A view's camera (-1: the current one's) put away,
extern "C" void __stdcall FUN_005fc5e0(int view)
{
    if (view == -1)
        view = DAT_009dc90c;
    int camera = DAT_009dcd6c[view].field_30;
    DAT_009dc7c8.field_4[camera].copy(DAT_009dc7e0.field_4[camera]);
}

// and taken back
extern "C" void __stdcall FUN_005fc800(int view)
{
    if (view == -1)
        view = DAT_009dc90c;
    int camera = DAT_009dcd6c[view].field_30;
    DAT_009dc7e0.field_4[camera].copy(DAT_009dc7c8.field_4[camera]);
}

// The ground's height taken at once
extern "C" void __stdcall FUN_005fca20(int view)
{
    if (view == -1)
        view = DAT_009dc90c;
    record_of(view)->field_c8 = 1;
}

extern "C" Class_00730aec *DAT_009dcd10;    // the object the mouse is over

// Every object they hold let go of
extern "C" void FUN_005fca60()
{
    clear(DAT_009dcd10, 0);
    int i;
    for (i = 0; i < DAT_009dc7e0.field_8; i++)
        clear(DAT_009dc7e0.field_4[i].field_c0, 0);
    for (i = 0; i < DAT_009dc7c8.field_8; i++)
        clear(DAT_009dc7c8.field_4[i].field_c0, 0);
    clear(DAT_009dc840.field_c0, 0);
}

extern "C" void FUN_005fcbc0()
{
    clear(DAT_009dcd10, 0);
}

extern "C" int FUN_005fcc00()
{
    return DAT_009dcd84;
}

extern "C" void __stdcall FUN_005fcc10(int set)
{
    DAT_009dcd84 = set;
}

// The map drawn upside down, or not
extern "C" void __stdcall LS_00607c80(int up)
{
    LSDAT_0077004c = -1.0f;
    if (up == 0)
        LSDAT_0077004c = 1.0f;
}

// --- the arrays ---------------------------------------------------------------------------

static __forceinline void destruct_elements(Type_005fb9b0 *elements, int count)
{
    for (; count; count--, elements++)
        let_go(elements->field_c0);
}

void Class_0073aec8::FUN_005fcc20(int size, int grow, int release)
{
    resize(this, field_4, size, grow, release);
}

Class_0073aec8 *Class_0073aec8::FUN_005fd000(unsigned flags)
{
    destruct_array(this, &vftable, field_4);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

extern "C" float DAT_009dc7f8;          // the mouse, on the screen
extern "C" float DAT_009dc7f4;

// The cameras' end
extern "C" void FUN_005f99d0()
{
    DAT_009dcd60 = 0;
    DAT_009dc7f8 = -10000.0f;
    DAT_009dc7f4 = -10000.0f;
    DAT_009dc7e0.FUN_005fcc20(0, -1, 1);
    if (DAT_009dcd68.field_4) {
        FUN_0071e2bc(DAT_009dcd68.field_4);
        DAT_009dcd68.field_4 = 0;
    }
    DAT_009dcd68.field_c = 0;
    DAT_009dcd68.field_8 = 0;
}

// --- the console's commands -----------------------------------------------------------------

// The current camera made to follow the first of what's selected. 0 with
// nothing selected
static __forceinline int follow(int turning)
{
    clear(record_of(DAT_009dc90c)->field_c0, 0);
    Class_0072bcd4 **selected = (Class_0072bcd4 **)DAT_00767a68->FUN_0047edc0();
    int i = -1;
    if (List<ByDestructor>::next_live(*selected, i)) {
        Class_0073d150 *object;
        start(object, (*selected)->field_4[0]);
        hold(record_of(DAT_009dc90c)->field_c0, object);
        record_of(DAT_009dc90c)->field_c4 = turning;
        let_go(object);
        return 1;
    }
    return 0;
}

extern "C" int __stdcall FUN_005fbd60()
{
    return follow(0);
}

extern "C" int __stdcall FUN_005fbf00()
{
    return follow(1);
}

extern "C" int __stdcall FUN_005fc160(const char *text)
{
    float x, y, distance, angle, slope;
    if (sscanf(text, "%f,%f,%f,%f,%f", &x, &y, &distance, &angle, &slope) != 5)
        return 0;
    record_of(DAT_009dc90c)->FUN_005fa7b0(x, y, distance, angle, slope);
    return 1;
}

extern "C" int __stdcall FUN_005fc390(const char *text)
{
    int steps, up;
    float x, y, distance, angle, slope;
    if (sscanf(text, "%d,%f,%f,%f,%f,%f,%d", &steps, &x, &y, &distance, &angle, &slope, &up) != 7)
        return 0;
    FUN_005fc2c0(steps, x, y, distance, angle, slope, up, -1);
    return 1;
}
