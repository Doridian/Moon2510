// The trees drawn: a rectangle with a picture of their texture's, which
// changes in size and brightness as time goes by, facing the camera or flat
// on the ground.
#include <windows.h>
#include "effects.h"
#include "globals.h"
#include "treepicture.h"

extern "C" Type_00617880 DAT_009dd028;  // the light there is everywhere
extern "C" Type_005f0a20 DAT_00a203f8;  // the ground's
extern "C" float DAT_00751248;          // how bright textures that aren't lit are

// For a puff: 0, nothing of it can be pointed at
int Class_0073acf0::FUN_005c4070(const Type_00545c30 *puff)
{
    if (field_370 == 14)
        return FUN_005c48d0(puff);
    face_camera();
    field_414->FUN_005ed240(0, 0x1000);

    float part;
    int frame = frame_of(this, puff->field_c, puff->field_e, part);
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
    color.field_0[3] = (float)(((double)field_3e4 * part + (double)field_3e8 * rest) * DAT_009dd0bc);
    float fog = node_fog();
    if (field_3c0) {
        DAT_009dd100();
        fog = 255.0f;
    }

    // Its corners, x along the node's y and y along its z
    double x0 = SIZE(0), x1 = SIZE(2), y0 = SIZE(1), y1 = SIZE(3);
    Type_005f12e0 corners[4];
    {
        double x = NODE(1, 0, x0) + rounded(NODE(2, 0, y1)) + PLACE(0);
        double y = rounded((double)rounded(NODE(1, 1, x0)) + rounded(NODE(2, 1, y1)) + PLACE(1));
        double z = (double)rounded(NODE(1, 2, x0)) + rounded(NODE(2, 2, y1)) + PLACE(2);
        ON_SCREEN(corners[0], x, y, z, rounded(z), rounded, rounded);
    }
    {
        double x = NODE(2, 0, y0) + NODE(1, 0, x0) + PLACE(0);
        double y = NODE(2, 1, y0) + rounded(NODE(1, 1, x0)) + PLACE(1);
        double z = NODE(2, 2, y0) + rounded(NODE(1, 2, x0)) + PLACE(2);
        ON_SCREEN(corners[1], x, y, z, z, rounded, rounded);
    }
    {
        double x = rounded(NODE(1, 0, x1) + rounded(NODE(2, 0, y1)) + PLACE(0));
        double y = rounded(NODE(1, 1, x1) + rounded(NODE(2, 1, y1)) + PLACE(1));
        double z = NODE(1, 2, x1) + rounded(NODE(2, 2, y1)) + PLACE(2);
        ON_SCREEN(corners[2], x, y, z, z, (double), (double));
    }
    {
        double x = (double)rounded(NODE(1, 0, x1)) + rounded(NODE(2, 0, y0)) + PLACE(0);
        double y = (double)rounded(NODE(1, 1, x1)) + rounded(NODE(2, 1, y0)) + PLACE(1);
        double z = NODE(1, 2, x1) + rounded(NODE(2, 2, y0)) + PLACE(2);
        ON_SCREEN(corners[3], x, y, z, z, rounded, rounded);
    }
    bring_nearer(this, corners);
    draw_corners(this, corners, &color, left, top, right, bottom, fog);
    return 0;
}

// The fourteenth effect: flat, in the ground's light
int Class_0073acf0::FUN_005c48d0(const Type_00545c30 *puff)
{
    DAT_00751248 = 1.0f;
    field_414->FUN_005ed240(0, 0x1000);

    float part;
    int frame = frame_of(this, puff->field_c, puff->field_e, part);
    float rest = rounded(1.0 - part);
    PICTURE;

    Type_005f0a20 color = DAT_00a203f8;
    color.field_0[3] = (float)(((double)field_3e4 * part + (double)field_3e8 * rest) * DAT_009dd0bc);
    float fog = node_fog();
    if (field_3c0) {
        fog = 255.0f;
        DAT_009dd100();
    }

    // Its corners, along the node's x and y
    double x0 = SIZE(0), x1 = SIZE(2), y0 = SIZE(1), y1 = SIZE(3);
    // Along its z, by a sum the original does too
    float flat = rounded(0.0);
    float flat_y = rounded(NODE(2, 1, flat)), flat_z = rounded(NODE(2, 2, flat));
    Type_005f12e0 corners[4];
    {
        double x = NODE(0, 0, x0) + rounded(NODE(1, 0, y1) + NODE(2, 0, flat)) + PLACE(0);
        double y = rounded(NODE(0, 1, x0) + rounded(NODE(1, 1, y1) + flat_y) + PLACE(1));
        double z = (double)PLACE(2) + rounded(NODE(0, 2, x0)) + rounded(NODE(1, 2, y1) + flat_z);
        ON_SCREEN(corners[0], x, y, z, rounded(z), rounded, rounded);
    }
    {
        double x = (double)rounded(NODE(1, 0, y0) + NODE(2, 0, flat)) + rounded(NODE(0, 0, x0)) + PLACE(0);
        double y = NODE(1, 1, y0) + flat_y + rounded(NODE(0, 1, x0)) + PLACE(1);
        double z = (double)PLACE(2) + rounded(NODE(1, 2, y0) + flat_z) + rounded(NODE(0, 2, x0));
        ON_SCREEN(corners[1], x, y, z, z, rounded, rounded);
    }
    {
        double x = rounded(NODE(0, 0, x1) + rounded(NODE(1, 0, y1) + NODE(2, 0, flat)) + PLACE(0));
        double y = rounded(NODE(0, 1, x1) + rounded(NODE(1, 1, y1) + flat_y) + PLACE(1));
        double z = PLACE(2) + NODE(0, 2, x1) + rounded(NODE(1, 2, y1) + flat_z);
        ON_SCREEN(corners[2], x, y, z, z, (double), (double));
    }
    {
        double x = (double)rounded(NODE(0, 0, x1)) + rounded(NODE(1, 0, y0) + NODE(2, 0, flat)) + PLACE(0);
        double y = (double)rounded(NODE(0, 1, x1)) + rounded(NODE(1, 1, y0) + flat_y) + PLACE(1);
        double z = PLACE(2) + NODE(0, 2, x1) + rounded(NODE(1, 2, y0) + flat_z);
        ON_SCREEN(corners[3], x, y, z, z, rounded, rounded);
    }
    bring_nearer(this, corners);
    draw_corners(this, corners, &color, left, top, right, bottom, fog);
    return 0;
}
