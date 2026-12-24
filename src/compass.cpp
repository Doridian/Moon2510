// The compass on a view: a disc that lies as the ground does, and its needle.
#include <windows.h>
#include <math.h>
#include "renderer.h"
#include "terrain.h"
#include "view.h"

extern "C" Type_005fb9b0 DAT_009dc840;  // the current camera's record
extern "C" float DAT_009dd0dc[2];       // what's added to a left and a top, and to a right and a
extern "C" float DAT_009dd0e4[2];       // bottom, by the filter (src/looks.cpp)
extern "C" float DAT_009dd0f0;          // how much a texture's part is moved off its edges, in
extern "C" float DAT_009dd0f8;          // 32nds of a pixel
extern "C" int DAT_00751230;

struct Corner : public Type_005f12e0 {
    __forceinline void set(double x, double y, float z)
    {
        field_0[0] = (float)x;
        field_0[1] = (float)y;
        field_0[2] = z;
    }
};

// A texture's image in four corners, the upper two first
static __forceinline void draw(const Corner *corners, const Type_005f0a20 &white, float first, float last)
{
    DAT_009dd15c(&corners[0], &white, first, first, &corners[1], &white, last, first, &corners[2],
                 &white, first, last);
    DAT_009dd15c(&corners[2], &white, first, last, &corners[1], &white, last, first, &corners[3],
                 &white, last, last);
}

extern "C" void __stdcall FUN_005d9620(int left, int top, int right, int bottom, int direction,
                                       Class_0073ae70 *texture)
{
    texture->FUN_005ed240(0, 0x1000);
    double half_width = (right - left) * 0.5f;
    double half_height = (bottom - top) * 0.5f;
    float x = (float)(left + half_width);
    // The screen's up is down under OpenGL
    float up = DAT_009dd034 < 0 ? -DAT_009dd034 : DAT_009dd034;
    float y = (float)((top + half_height - DAT_009dd03c) * (-DAT_009dd034 / up) + DAT_009dd03c);
    half_height = -(DAT_009dd034 / up * half_height);
    if (DAT_009dd034 > 0)
        direction = -direction & 0xff;
    // The needle's corners from its middle, before it's laid flat, and each of them the other way
    float width_sine = rounded(DAT_00a69d00[direction] * half_height);
    double width_cosine = DAT_00a69900[direction] * half_width;
    float width_kept = rounded(width_cosine);
    double sum = width_cosine + width_sine;
    float ax = rounded(sum), other_ax = rounded(-sum);
    float height_cosine = rounded(DAT_00a69900[direction] * half_height);
    float height_sine = rounded(DAT_00a69d00[direction] * half_width);
    sum = height_cosine - height_sine;
    float ay = rounded(sum), other_ay = rounded(-sum);
    sum = width_kept - width_sine;
    float bx = rounded(sum), other_bx = rounded(-sum);
    sum = height_sine + height_cosine;
    float by = rounded(sum), other_by = rounded(-sum);
    float z = DAT_00751230 ? 0.001f : 0.5f;
    Type_005f0a20 white;
    white.field_0[0] = white.field_0[1] = white.field_0[2] = DAT_009dd0bc;
    float last = (DAT_009dd0f8 * 0.015625f + 1.0f) * DAT_009dd0c0;
    float first = DAT_009dd0f0 * 0.015625f;
    float flat = rounded(cos(DAT_009dc840.field_50));
    float near_edge = DAT_009dd0dc[1], far_edge = DAT_009dd0e4[1];
    Corner corners[4];
    double height = half_height * flat;
    corners[0].set(added(near_edge, -half_width, x), added(near_edge, -height, y), z);
    corners[1].set(added(near_edge, x, half_width), added(far_edge, -height, y), z);
    corners[2].set(added(far_edge, -half_width, x), added(near_edge, height, y), z);
    corners[3].set(added(far_edge, x, half_width), added(far_edge, height, y), z);
    draw(corners, white, first, last);

    texture->FUN_005ed240(1, 0x1000);
    corners[0].set(added(near_edge, other_ax, x), added(flat * other_ay, near_edge, y), z);
    corners[1].set(added(near_edge, bx, x), added(flat * other_by, far_edge, y), z);
    corners[2].set(added(far_edge, other_bx, x), added(flat * by, near_edge, y), z);
    corners[3].set(added(far_edge, ax, x), added(flat * ay, far_edge, y), z);
    draw(corners, white, first, last);
}
