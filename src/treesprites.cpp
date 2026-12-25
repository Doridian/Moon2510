// Five of the trees' effects drawn (TreeMesh::effect): pictures
// that face the camera in their own colour (1) or the light's (13), one that
// lies as the node does (5), and two laid on the ground (4 in a colour, 2 in
// the ground's own).
#include <windows.h>
#include <string.h>
#include "objects.h"
#include "treepicture.h"

extern "C" float g_unlit_brightness;    // how bright textures that aren't lit are
extern "C" LightColour g_sun_colour;        // the sun's light

Colour *Colour::set_opaque(const float *from)
{
    parts[0] = from[0];
    parts[1] = from[1];
    parts[2] = from[2];
    parts[3] = g_colour_scale;
    return this;
}

// The tree's colour as the backend has them
static __forceinline void tree_color(Colour &color, const TreeMesh *tree)
{
    color.set_opaque(tree->colour);
    color.parts[0] *= g_colour_scale;
    color.parts[1] *= g_colour_scale;
    color.parts[2] *= g_colour_scale;
}

// Its alpha: by how far through the pictures it is, or by the effect's ticks
static __forceinline float tree_alpha(const TreeMesh *tree, const TimedEffect *effect,
                                      float part, float rest)
{
    double alpha = ((double)tree->alpha2 * part + (double)tree->alpha * rest) * g_colour_scale;
    if (tree->alpha_by_ticks) {
        int whole = effect->all_ticks;
        int done = whole - effect->ticks_left;
        if (done == 0)
            done = 1;
        double through = (double)done / whole;
        alpha = ((1.0f - through) * tree->alpha + through * tree->alpha2) * g_colour_scale;
    }
    return (float)alpha;
}

// The corners of one that faces the camera: x along the node's y and y along
// its z. FIRST: the first one's height, rounded or not
#define FACING_CORNERS(FIRST)                                                     \
    double x0 = SIZE(0), x1 = SIZE(2), y0 = SIZE(1), y1 = SIZE(3);              \
    ScreenPoint corners[4];                                                     \
    {                                                                           \
        double x = added(NODE(1, 0, x0), rounded(NODE(2, 0, y1)), PLACE(0));    \
        double y = rounded(added(rounded(NODE(1, 1, x0)), rounded(NODE(2, 1, y1)), PLACE(1))); \
        double z = FIRST(added(rounded(NODE(1, 2, x0)), rounded(NODE(2, 2, y1)), PLACE(2))); \
        ON_SCREEN(corners[0], x, y, z, rounded(z), rounded, rounded);           \
    }                                                                           \
    {                                                                           \
        double x = added(NODE(2, 0, y0), NODE(1, 0, x0), PLACE(0));             \
        double y = added(NODE(2, 1, y0), rounded(NODE(1, 1, x0)), PLACE(1));    \
        double z = added(NODE(2, 2, y0), rounded(NODE(1, 2, x0)), PLACE(2));    \
        ON_SCREEN(corners[1], x, y, z, z, rounded, rounded);                    \
    }                                                                           \
    {                                                                           \
        double x = rounded(added(NODE(1, 0, x1), rounded(NODE(2, 0, y1)), PLACE(0))); \
        double y = rounded(added(NODE(1, 1, x1), rounded(NODE(2, 1, y1)), PLACE(1))); \
        double z = added(NODE(1, 2, x1), rounded(NODE(2, 2, y1)), PLACE(2));    \
        ON_SCREEN(corners[2], x, y, z, z, (double), (double));                  \
    }                                                                           \
    {                                                                           \
        double x = added(rounded(NODE(1, 0, x1)), rounded(NODE(2, 0, y0)), PLACE(0)); \
        double y = added(rounded(NODE(1, 1, x1)), rounded(NODE(2, 1, y0)), PLACE(1)); \
        double z = added(NODE(1, 2, x1), rounded(NODE(2, 2, y0)), PLACE(2));    \
        ON_SCREEN(corners[3], x, y, z, z, rounded, rounded);                    \
    }

int TreeMesh::draw_explosion(const TimedEffect *effect)
{
    g_unlit_brightness = 1.0f;
    face_camera();
    texture->use(0, 0x1000);

    float part;
    int frame = frame_of(this, effect, part);
    float rest = rounded(1.0 - part);
    PICTURE;

    Colour color;
    tree_color(color, this);
    color.parts[3] = tree_alpha(this, effect, part, rest);
    float fog = node_fog();
    if (additive) {
        g_blend_adding();
        fog = 255.0f;
    }
    FACING_CORNERS(rounded);
    bring_nearer(this, corners);
    draw_corners(this, corners, &color, left, top, right, bottom, fog);
    return 0;
}

// In the light there is
void TreeMesh::draw_smoke(const TimedEffect *effect)
{
    face_camera();
    texture->use(0, 0x1000);

    float part;
    int frame = frame_of(this, effect, part);
    float rest = rounded(1.0 - part);
    PICTURE;

    LightColour light = g_sun_colour;
    LightColour there;
    light_at((int)g_node_to_map.rows[3][0], (int)g_node_to_map.rows[3][1], &there);
    light.parts[0] = rounded((double)light.parts[0] * colour_scale);
    light.parts[1] = rounded((double)light.parts[1] * colour_scale);
    double blue = (double)colour_scale * light.parts[2];
    if (light.parts[0] > 1.0f)
        light.parts[0] = 1.0f;
    if (light.parts[1] > 1.0f)
        light.parts[1] = 1.0f;
    if (blue > 1.0f)
        blue = 1.0f;
    Colour color;
    color.parts[0] = rounded((double)colour[0] * light.parts[0]);
    color.parts[1] = rounded((double)colour[1] * light.parts[1]);
    blue *= colour[2];
    color.parts[0] *= g_colour_scale;
    color.parts[1] *= g_colour_scale;
    color.parts[2] = (float)(blue * g_colour_scale);
    color.parts[3] = tree_alpha(this, effect, part, rest);
    float fog = node_fog();
    if (additive) {
        g_blend_adding();
        fog = 255.0f;
    }
    FACING_CORNERS((double));
    bring_nearer(this, corners);
    draw_corners(this, corners, &color, left, top, right, bottom, fog);
}

// A picture lying in the plane of its node, not turned to the camera
int TreeMesh::draw_flat_explosion(const TimedEffect *effect)
{
    g_unlit_brightness = 1.0f;
    texture->use(0, 0x1000);

    float part;
    int frame = frame_of(this, effect, part);
    float rest = rounded(1.0 - part);
    PICTURE;

    Colour color;
    tree_color(color, this);
    color.parts[3] = tree_alpha(this, effect, part, rest);
    float fog = node_fog();
    if (additive) {
        fog = 255.0f;
        g_blend_adding();
    }

    // Its corners, along the node's x and y, so far up its z
    double x0 = SIZE(0), x1 = SIZE(2), y0 = SIZE(1), y1 = SIZE(3);
    float up_z = size_extra;
    ScreenPoint corners[4];
    {
        double x = rounded(added(NODE(2, 0, up_z), rounded(NODE(0, 0, x0)), rounded(NODE(1, 0, y1)), PLACE(0)));
        double y = rounded(added(NODE(2, 1, up_z), rounded(NODE(0, 1, x0)), rounded(NODE(1, 1, y1)), PLACE(1)));
        double z = added(NODE(2, 2, up_z), PLACE(2), rounded(NODE(0, 2, x0)), rounded(NODE(1, 2, y1)));
        ON_SCREEN_IN(corners[0], 0, x, 1, y, z, z, (double), (double));
    }
    {
        double x = added(NODE(2, 0, up_z), rounded(NODE(1, 0, y0)), rounded(NODE(0, 0, x0)), PLACE(0));
        double y = added(NODE(2, 1, up_z), rounded(NODE(1, 1, y0)), rounded(NODE(0, 1, x0)), PLACE(1));
        double z = added(NODE(2, 2, up_z), PLACE(2), rounded(NODE(1, 2, y0)), rounded(NODE(0, 2, x0)));
        ON_SCREEN(corners[1], x, y, z, z, rounded, rounded);
    }
    {
        double x = rounded(added(NODE(2, 0, up_z), rounded(NODE(0, 0, x1)), rounded(NODE(1, 0, y1)), PLACE(0)));
        double y = rounded(added(NODE(2, 1, up_z), rounded(NODE(0, 1, x1)), rounded(NODE(1, 1, y1)), PLACE(1)));
        double z = added(NODE(2, 2, up_z), NODE(0, 2, x1), PLACE(2), rounded(NODE(1, 2, y1)));
        ON_SCREEN(corners[2], x, y, z, z, (double), (double));
    }
    {
        double x = added(NODE(2, 0, up_z), rounded(NODE(0, 0, x1)), rounded(NODE(1, 0, y0)), PLACE(0));
        double y = added(NODE(2, 1, up_z), rounded(NODE(0, 1, x1)), rounded(NODE(1, 1, y0)), PLACE(1));
        double z = added(NODE(2, 2, up_z), NODE(0, 2, x1), PLACE(2), rounded(NODE(1, 2, y0)));
        ON_SCREEN(corners[3], x, y, z, z, rounded, rounded);
    }
    draw_corners(this, corners, &color, left, top, right, bottom, fog);
    return 0;
}

// --- on the ground -----------------------------------------------------------------------

#define LESSER(a, b) ((a) < (b) ? (a) : (b))
#define GREATER(a, b) ((a) < (b) ? (b) : (a))

// The corners on the map, along the node's x and y, and the tiles between
// them. LAST: the last one's y, rounded or not
#define GROUND_CORNERS(LAST)                                                      \
    double a = SIZE(0), b = SIZE(2), c = SIZE(1), d = SIZE(3);                  \
    float corner_x[4], corner_y[3];                                             \
    corner_x[0] = rounded(added(NODE(0, 0, c), NODE(1, 0, a), PLACE(0)));       \
    corner_y[0] = rounded(added(NODE(0, 1, c), rounded(NODE(1, 1, a)), PLACE(1))); \
    corner_x[1] = rounded(added(NODE(0, 0, d), NODE(1, 0, a), PLACE(0)));       \
    corner_y[1] = rounded(added(rounded(NODE(0, 1, d)), rounded(NODE(1, 1, a)), PLACE(1))); \
    corner_x[2] = rounded(added(NODE(1, 0, b), rounded(NODE(0, 0, c)), PLACE(0))); \
    corner_y[2] = rounded(added(NODE(1, 1, b), rounded(NODE(0, 1, c)), PLACE(1))); \
    corner_x[3] = rounded(added(rounded(NODE(1, 0, b)), rounded(NODE(0, 0, d)), PLACE(0))); \
    double last_y = LAST(added(NODE(1, 1, b), rounded(NODE(0, 1, d)), PLACE(1))); \
    float one = LESSER(corner_x[2], corner_x[3]);                               \
    float other = LESSER(corner_x[0], corner_x[1]);                             \
    float left = LESSER(other, one);                                            \
    one = GREATER(corner_x[2], corner_x[3]);                                    \
    other = GREATER(corner_x[0], corner_x[1]);                                  \
    float right = GREATER(other, one);                                          \
    one = (float)LESSER(corner_y[2], last_y);                                   \
    other = LESSER(corner_y[0], corner_y[1]);                                   \
    float top = LESSER(other, one);                                             \
    one = (float)GREATER(corner_y[2], last_y);                                  \
    other = GREATER(corner_y[0], corner_y[1]);                                  \
    float bottom = GREATER(other, one)

int TreeMesh::draw_mapped_explosion(const TimedEffect *effect)
{
    g_unlit_brightness = 1.0f;
    float part;
    int frame = frame_of(this, effect, part);
    float rest = rounded(1.0 - part);
    texture->use(frame, 0x1000);
    if (additive)
        g_blend_adding();
    g_write_depth(0);
    GROUND_CORNERS((double));
    Colour color;
    tree_color(color, this);
    color.parts[3] = tree_alpha(this, effect, part, rest);
    g_draw_ground_rectangle((int)left, (int)top, (int)(right + 1.0f), (int)(bottom + 1.0f),
                            corner_x[0], corner_y[0], (0x40 - effect->heading) & 0xff,
                            size[3], -size[0], size[1], -size[2], &color, additive == 0);
    g_write_depth(1);
    if (additive)
        g_blend_off();
    return 0;
}

int TreeMesh::draw_track(const TimedEffect *effect)
{
    g_unlit_brightness = 1.0f;
    float part;
    int frame = frame_of(this, effect, part);
    float rest = rounded(1.0 - part);
    texture->use(frame, 0x1000);
    if (additive)
        g_blend_adding();
    g_write_depth(0);
    GROUND_CORNERS(rounded);
    g_draw_lit_ground_rectangle((int)left, (int)top, (int)(right + 1.0f), (int)(bottom + 1.0f),
                                corner_x[0], corner_y[0], (0x40 - effect->heading) & 0xff,
                                size[3], -size[0], size[1], -size[2],
                                tree_alpha(this, effect, part, rest), additive == 0);
    g_write_depth(1);
    if (additive)
        g_blend_off();
    return 0;
}
