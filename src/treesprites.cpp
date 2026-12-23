// Five of the trees' effects drawn (Class_0073acf0::field_370): pictures
// that face the camera in their own colour (1) or the light's (13), one that
// lies as the node does (5), and two laid on the ground (4 in a colour, 2 in
// the ground's own).
#include <windows.h>
#include <string.h>
#include "objects.h"
#include "treepicture.h"

extern "C" float DAT_00751248;          // how bright textures that aren't lit are
extern "C" Type_00617880 DAT_009dd028;  // the light there is everywhere

Type_005f0a20 *Type_005f0a20::FUN_005b5c30(const float *from)
{
    field_0[0] = from[0];
    field_0[1] = from[1];
    field_0[2] = from[2];
    field_0[3] = DAT_009dd0bc;
    return this;
}

// The tree's colour as the backend has them
static __forceinline void tree_color(Type_005f0a20 &color, const Class_0073acf0 *tree)
{
    color.FUN_005b5c30(tree->field_3d0);
    color.field_0[0] *= DAT_009dd0bc;
    color.field_0[1] *= DAT_009dd0bc;
    color.field_0[2] *= DAT_009dd0bc;
}

// Its alpha: by how far through the pictures it is, or by the effect's ticks
static __forceinline float tree_alpha(const Class_0073acf0 *tree, const Class_0072eabc *effect,
                                      float part, float rest)
{
    double alpha = ((double)tree->field_3e4 * part + (double)tree->field_3e8 * rest) * DAT_009dd0bc;
    if (tree->field_3e0) {
        int whole = effect->field_6c;
        int done = whole - effect->field_68;
        if (done == 0)
            done = 1;
        double through = (double)done / whole;
        alpha = ((1.0f - through) * tree->field_3e8 + through * tree->field_3e4) * DAT_009dd0bc;
    }
    return (float)alpha;
}

// The corners of one that faces the camera: x along the node's y and y along
// its z. FIRST: the first one's height, rounded or not
#define FACING_CORNERS(FIRST)                                                     \
    double x0 = SIZE(0), x1 = SIZE(2), y0 = SIZE(1), y1 = SIZE(3);              \
    Type_005f12e0 corners[4];                                                   \
    {                                                                           \
        double x = NODE(1, 0, x0) + rounded(NODE(2, 0, y1)) + PLACE(0);         \
        double y = rounded((double)rounded(NODE(1, 1, x0)) + rounded(NODE(2, 1, y1)) + PLACE(1)); \
        double z = FIRST((double)rounded(NODE(1, 2, x0)) + rounded(NODE(2, 2, y1)) + PLACE(2)); \
        ON_SCREEN(corners[0], x, y, z, rounded(z), rounded, rounded);           \
    }                                                                           \
    {                                                                           \
        double x = NODE(2, 0, y0) + NODE(1, 0, x0) + PLACE(0);                  \
        double y = NODE(2, 1, y0) + rounded(NODE(1, 1, x0)) + PLACE(1);         \
        double z = NODE(2, 2, y0) + rounded(NODE(1, 2, x0)) + PLACE(2);         \
        ON_SCREEN(corners[1], x, y, z, z, rounded, rounded);                    \
    }                                                                           \
    {                                                                           \
        double x = rounded(NODE(1, 0, x1) + rounded(NODE(2, 0, y1)) + PLACE(0)); \
        double y = rounded(NODE(1, 1, x1) + rounded(NODE(2, 1, y1)) + PLACE(1)); \
        double z = NODE(1, 2, x1) + rounded(NODE(2, 2, y1)) + PLACE(2);         \
        ON_SCREEN(corners[2], x, y, z, z, (double), (double));                  \
    }                                                                           \
    {                                                                           \
        double x = (double)rounded(NODE(1, 0, x1)) + rounded(NODE(2, 0, y0)) + PLACE(0); \
        double y = (double)rounded(NODE(1, 1, x1)) + rounded(NODE(2, 1, y0)) + PLACE(1); \
        double z = NODE(1, 2, x1) + rounded(NODE(2, 2, y0)) + PLACE(2);         \
        ON_SCREEN(corners[3], x, y, z, z, rounded, rounded);                    \
    }

int Class_0073acf0::FUN_005c29c0(const Class_0072eabc *effect)
{
    DAT_00751248 = 1.0f;
    face_camera();
    field_414->FUN_005ed240(0, 0x1000);

    float part;
    int frame = frame_of(this, effect->field_68, effect->field_6c, part);
    float rest = rounded(1.0 - part);
    PICTURE;

    Type_005f0a20 color;
    tree_color(color, this);
    color.field_0[3] = tree_alpha(this, effect, part, rest);
    float fog = node_fog();
    if (field_3c0) {
        DAT_009dd100();
        fog = 255.0f;
    }
    FACING_CORNERS(rounded);
    bring_nearer(this, corners);
    draw_corners(this, corners, &color, left, top, right, bottom, fog);
    return 0;
}

// In the light there is
void Class_0073acf0::FUN_005c52e0(const Class_0072eabc *effect)
{
    face_camera();
    field_414->FUN_005ed240(0, 0x1000);

    float part;
    int frame = frame_of(this, effect->field_68, effect->field_6c, part);
    float rest = rounded(1.0 - part);
    PICTURE;

    Type_00617880 light = DAT_009dd028;
    Type_00617880 there;
    FUN_006186d0((int)DAT_009dccd0.field_0[3][0], (int)DAT_009dccd0.field_0[3][1], &there);
    light.field_0[0] = rounded((double)light.field_0[0] * field_3dc);
    light.field_0[1] = rounded((double)light.field_0[1] * field_3dc);
    double blue = (double)field_3dc * light.field_0[2];
    if (light.field_0[0] > 1.0f)
        light.field_0[0] = 1.0f;
    if (light.field_0[1] > 1.0f)
        light.field_0[1] = 1.0f;
    if (blue > 1.0f)
        blue = 1.0f;
    Type_005f0a20 color;
    color.field_0[0] = rounded((double)field_3d0[0] * light.field_0[0]);
    color.field_0[1] = rounded((double)field_3d0[1] * light.field_0[1]);
    blue *= field_3d0[2];
    color.field_0[0] *= DAT_009dd0bc;
    color.field_0[1] *= DAT_009dd0bc;
    color.field_0[2] = (float)(blue * DAT_009dd0bc);
    color.field_0[3] = tree_alpha(this, effect, part, rest);
    float fog = node_fog();
    if (field_3c0) {
        DAT_009dd100();
        fog = 255.0f;
    }
    FACING_CORNERS((double));
    bring_nearer(this, corners);
    draw_corners(this, corners, &color, left, top, right, bottom, fog);
}

int Class_0073acf0::FUN_005c31a0(const Class_0072eabc *effect)
{
    DAT_00751248 = 1.0f;
    field_414->FUN_005ed240(0, 0x1000);

    float part;
    int frame = frame_of(this, effect->field_68, effect->field_6c, part);
    float rest = rounded(1.0 - part);
    PICTURE;

    Type_005f0a20 color;
    tree_color(color, this);
    color.field_0[3] = tree_alpha(this, effect, part, rest);
    float fog = node_fog();
    if (field_3c0) {
        fog = 255.0f;
        DAT_009dd100();
    }

    // Its corners, along the node's x and y, so far up its z
    double x0 = SIZE(0), x1 = SIZE(2), y0 = SIZE(1), y1 = SIZE(3);
    float up_z = field_3b4;
    Type_005f12e0 corners[4];
    {
        double x = rounded(NODE(2, 0, up_z) + rounded(NODE(0, 0, x0)) + rounded(NODE(1, 0, y1)) + PLACE(0));
        double y = rounded(NODE(2, 1, up_z) + rounded(NODE(0, 1, x0)) + rounded(NODE(1, 1, y1)) + PLACE(1));
        double z = NODE(2, 2, up_z) + PLACE(2) + rounded(NODE(0, 2, x0)) + rounded(NODE(1, 2, y1));
        ON_SCREEN(corners[0], x, y, z, z, (double), (double));
    }
    {
        double x = NODE(2, 0, up_z) + rounded(NODE(1, 0, y0)) + rounded(NODE(0, 0, x0)) + PLACE(0);
        double y = NODE(2, 1, up_z) + rounded(NODE(1, 1, y0)) + rounded(NODE(0, 1, x0)) + PLACE(1);
        double z = NODE(2, 2, up_z) + PLACE(2) + rounded(NODE(1, 2, y0)) + rounded(NODE(0, 2, x0));
        ON_SCREEN(corners[1], x, y, z, z, rounded, rounded);
    }
    {
        double x = rounded(NODE(2, 0, up_z) + rounded(NODE(0, 0, x1)) + rounded(NODE(1, 0, y1)) + PLACE(0));
        double y = rounded(NODE(2, 1, up_z) + rounded(NODE(0, 1, x1)) + rounded(NODE(1, 1, y1)) + PLACE(1));
        double z = NODE(2, 2, up_z) + NODE(0, 2, x1) + PLACE(2) + rounded(NODE(1, 2, y1));
        ON_SCREEN(corners[2], x, y, z, z, (double), (double));
    }
    {
        double x = NODE(2, 0, up_z) + rounded(NODE(0, 0, x1)) + rounded(NODE(1, 0, y0)) + PLACE(0);
        double y = NODE(2, 1, up_z) + rounded(NODE(0, 1, x1)) + rounded(NODE(1, 1, y0)) + PLACE(1);
        double z = NODE(2, 2, up_z) + NODE(0, 2, x1) + PLACE(2) + rounded(NODE(1, 2, y0));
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
    corner_x[0] = rounded(NODE(0, 0, c) + NODE(1, 0, a) + PLACE(0));            \
    corner_y[0] = rounded(NODE(0, 1, c) + rounded(NODE(1, 1, a)) + PLACE(1));   \
    corner_x[1] = rounded(NODE(0, 0, d) + NODE(1, 0, a) + PLACE(0));            \
    corner_y[1] = rounded((double)rounded(NODE(0, 1, d)) + rounded(NODE(1, 1, a)) + PLACE(1)); \
    corner_x[2] = rounded(NODE(1, 0, b) + rounded(NODE(0, 0, c)) + PLACE(0));   \
    corner_y[2] = rounded(NODE(1, 1, b) + rounded(NODE(0, 1, c)) + PLACE(1));   \
    corner_x[3] = rounded((double)rounded(NODE(1, 0, b)) + rounded(NODE(0, 0, d)) + PLACE(0)); \
    double last_y = LAST(NODE(1, 1, b) + rounded(NODE(0, 1, d)) + PLACE(1));    \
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

int Class_0073acf0::FUN_005c3870(const Class_0072eabc *effect)
{
    DAT_00751248 = 1.0f;
    float part;
    int frame = frame_of(this, effect->field_68, effect->field_6c, part);
    float rest = rounded(1.0 - part);
    field_414->FUN_005ed240(frame, 0x1000);
    if (field_3c0)
        DAT_009dd100();
    DAT_009dd110(0);
    GROUND_CORNERS((double));
    Type_005f0a20 color;
    tree_color(color, this);
    color.field_0[3] = tree_alpha(this, effect, part, rest);
    DAT_009dcfb0((int)left, (int)top, (int)(right + 1.0f), (int)(bottom + 1.0f),
                 corner_x[0], corner_y[0], (0x40 - effect->field_2a) & 0xff,
                 field_394[3], -field_394[0], field_394[1], -field_394[2], &color, field_3c0 == 0);
    DAT_009dd110(1);
    if (field_3c0)
        DAT_009dd104();
    return 0;
}

int Class_0073acf0::FUN_005c3c90(const Class_0072eabc *effect)
{
    DAT_00751248 = 1.0f;
    float part;
    int frame = frame_of(this, effect->field_68, effect->field_6c, part);
    float rest = rounded(1.0 - part);
    field_414->FUN_005ed240(frame, 0x1000);
    if (field_3c0)
        DAT_009dd100();
    DAT_009dd110(0);
    GROUND_CORNERS(rounded);
    DAT_009dcfac((int)left, (int)top, (int)(right + 1.0f), (int)(bottom + 1.0f),
                 corner_x[0], corner_y[0], (0x40 - effect->field_2a) & 0xff,
                 field_394[3], -field_394[0], field_394[1], -field_394[2],
                 tree_alpha(this, effect, part, rest), field_3c0 == 0);
    DAT_009dd110(1);
    if (field_3c0)
        DAT_009dd104();
    return 0;
}
