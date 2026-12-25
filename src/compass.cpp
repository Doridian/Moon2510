// The compass on a view: a disc that lies as the ground does, and its needle.
#include <windows.h>
#include <math.h>
#include "renderer.h"
#include "terrain.h"
#include "view.h"

extern "C" CameraRecord g_camera_record;   // the current camera's record
extern "C" float g_picture_edge_offset[2];  // what's added to a left and a top, and to a right and a
extern "C" float g_picture_far_edge_offset[2];  // bottom, by the filter (src/looks.cpp)
extern "C" float g_texture_edge_near;   // how much a texture's part is moved off its edges, in
extern "C" float g_texture_edge_far;    // 32nds of a pixel
extern "C" int g_nearer_is_smaller;

struct Corner : public ScreenPoint {
    __forceinline void set(double x, double y, float z)
    {
        parts[0] = (float)x;
        parts[1] = (float)y;
        parts[2] = z;
    }
};

// A texture's image in four corners, the upper two first
static __forceinline void draw(const Corner *corners, const Colour &white, float first, float last)
{
    g_draw_opaque_fogged_triangle(&corners[0], &white, first, first, &corners[1], &white, last, first,
                                  &corners[2],
                                  &white, first, last);
    g_draw_opaque_fogged_triangle(&corners[2], &white, first, last, &corners[1], &white, last, first,
                                  &corners[3],
                                  &white, last, last);
}

extern "C" void __stdcall FUN_005d9620(int left, int top, int right, int bottom, int direction,
                                       Texture *texture)
{
    texture->use(0, 0x1000);
    double half_width = (right - left) * 0.5f;
    double half_height = (bottom - top) * 0.5f;
    float x = (float)(left + half_width);
    // The screen's up is down under OpenGL
    float up = g_projection_scale_y < 0 ? -g_projection_scale_y : g_projection_scale_y;
    float y = (float)((top + half_height - g_half_screen_height) * (-g_projection_scale_y / up)
                      + g_half_screen_height);
    half_height = -(g_projection_scale_y / up * half_height);
    if (g_projection_scale_y > 0)
        direction = -direction & 0xff;
    // The needle's corners from its middle, before it's laid flat, and each of them the other way
    float width_sine = rounded(g_sines[direction] * half_height);
    double width_cosine = g_cosines[direction] * half_width;
    float width_kept = rounded(width_cosine);
    double sum = width_cosine + width_sine;
    float ax = rounded(sum), other_ax = rounded(-sum);
    float height_cosine = rounded(g_cosines[direction] * half_height);
    float height_sine = rounded(g_sines[direction] * half_width);
    sum = height_cosine - height_sine;
    float ay = rounded(sum), other_ay = rounded(-sum);
    sum = width_kept - width_sine;
    float bx = rounded(sum), other_bx = rounded(-sum);
    sum = height_sine + height_cosine;
    float by = rounded(sum), other_by = rounded(-sum);
    float z = g_nearer_is_smaller ? 0.001f : 0.5f;
    Colour white;
    white.parts[0] = white.parts[1] = white.parts[2] = g_colour_scale;
    float last = (g_texture_edge_far * 0.015625f + 1.0f) * g_texture_scale;
    float first = g_texture_edge_near * 0.015625f;
    float flat = rounded(cos(g_camera_record.slope));
    float near_edge = g_picture_edge_offset[1], far_edge = g_picture_far_edge_offset[1];
    Corner corners[4];
    double height = half_height * flat;
    corners[0].set(added(near_edge, -half_width, x), added(near_edge, -height, y), z);
    corners[1].set(added(near_edge, x, half_width), added(far_edge, -height, y), z);
    corners[2].set(added(far_edge, -half_width, x), added(near_edge, height, y), z);
    corners[3].set(added(far_edge, x, half_width), added(far_edge, height, y), z);
    draw(corners, white, first, last);

    texture->use(1, 0x1000);
    corners[0].set(added(near_edge, other_ax, x), added(flat * other_ay, near_edge, y), z);
    corners[1].set(added(near_edge, bx, x), added(flat * other_by, far_edge, y), z);
    corners[2].set(added(far_edge, other_bx, x), added(flat * by, near_edge, y), z);
    corners[3].set(added(far_edge, ax, x), added(flat * ay, far_edge, y), z);
    draw(corners, white, first, last);
}
