// The trees drawn: a rectangle with a picture of their texture's, which
// changes in size and brightness as time goes by, facing the camera or flat
// on the ground.
#include <windows.h>
#include "effects.h"
#include "globals.h"
#include "treepicture.h"

extern "C" LightColour g_light_everywhere;  // the light there is everywhere
extern "C" Colour g_ground_light;       // the ground's
extern "C" float g_unlit_brightness;    // how bright textures that aren't lit are

// For a puff: 0, nothing of it can be pointed at
int TreeMesh::draw_puff(const Puff *puff)
{
    if (effect == 14)
        return draw_kilwater(puff);
    face_camera();
    texture->use(0, 0x1000);

    float part;
    int frame = frame_of(this, puff, part);
    float rest = rounded(1.0 - part);
    PICTURE;

    LightColour light = g_light_everywhere;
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
    color.parts[3] = (float)(((double)alpha2 * part + (double)alpha * rest) * g_colour_scale);
    float fog = node_fog();
    if (additive) {
        g_blend_adding();
        fog = 255.0f;
    }

    // Its corners, x along the node's y and y along its z
    double x0 = SIZE(0), x1 = SIZE(2), y0 = SIZE(1), y1 = SIZE(3);
    ScreenPoint corners[4];
    {
        double x = added(NODE(1, 0, x0), rounded(NODE(2, 0, y1)), PLACE(0));
        double y = rounded(added(rounded(NODE(1, 1, x0)), rounded(NODE(2, 1, y1)), PLACE(1)));
        double z = added(rounded(NODE(1, 2, x0)), rounded(NODE(2, 2, y1)), PLACE(2));
        ON_SCREEN(corners[0], x, y, z, rounded(z), rounded, rounded);
    }
    {
        double x = added(NODE(2, 0, y0), NODE(1, 0, x0), PLACE(0));
        double y = added(NODE(2, 1, y0), rounded(NODE(1, 1, x0)), PLACE(1));
        double z = added(NODE(2, 2, y0), rounded(NODE(1, 2, x0)), PLACE(2));
        ON_SCREEN(corners[1], x, y, z, z, rounded, rounded);
    }
    {
        double x = rounded(added(NODE(1, 0, x1), rounded(NODE(2, 0, y1)), PLACE(0)));
        double y = rounded(added(NODE(1, 1, x1), rounded(NODE(2, 1, y1)), PLACE(1)));
        double z = added(NODE(1, 2, x1), rounded(NODE(2, 2, y1)), PLACE(2));
        ON_SCREEN(corners[2], x, y, z, z, (double), (double));
    }
    {
        double x = added(rounded(NODE(1, 0, x1)), rounded(NODE(2, 0, y0)), PLACE(0));
        double y = added(rounded(NODE(1, 1, x1)), rounded(NODE(2, 1, y0)), PLACE(1));
        double z = added(NODE(1, 2, x1), rounded(NODE(2, 2, y0)), PLACE(2));
        ON_SCREEN(corners[3], x, y, z, z, rounded, rounded);
    }
    bring_nearer(this, corners);
    draw_corners(this, corners, &color, left, top, right, bottom, fog);
    return 0;
}

// The fourteenth effect: flat, in the ground's light
int TreeMesh::draw_kilwater(const Puff *puff)
{
    g_unlit_brightness = 1.0f;
    texture->use(0, 0x1000);

    float part;
    int frame = frame_of(this, puff, part);
    float rest = rounded(1.0 - part);
    PICTURE;

    Colour color = g_ground_light;
    color.parts[3] = (float)(((double)alpha2 * part + (double)alpha * rest) * g_colour_scale);
    float fog = node_fog();
    if (additive) {
        fog = 255.0f;
        g_blend_adding();
    }

    // Its corners, along the node's x and y
    double x0 = SIZE(0), x1 = SIZE(2), y0 = SIZE(1), y1 = SIZE(3);
    // Along its z, by a sum the original does too
    float flat = rounded(0.0);
    float flat_y = rounded(NODE(2, 1, flat)), flat_z = rounded(NODE(2, 2, flat));
    ScreenPoint corners[4];
    {
        double x = added(NODE(0, 0, x0), rounded(NODE(1, 0, y1) + NODE(2, 0, flat)), PLACE(0));
        double y = rounded(added(NODE(0, 1, x0), rounded(NODE(1, 1, y1) + flat_y), PLACE(1)));
        double z = added(PLACE(2), rounded(NODE(0, 2, x0)), rounded(NODE(1, 2, y1) + flat_z));
        ON_SCREEN(corners[0], x, y, z, rounded(z), rounded, rounded);
    }
    {
        double x = added(rounded(NODE(1, 0, y0) + NODE(2, 0, flat)), rounded(NODE(0, 0, x0)), PLACE(0));
        double y = added(NODE(1, 1, y0), flat_y, rounded(NODE(0, 1, x0)), PLACE(1));
        double z = added(PLACE(2), rounded(NODE(1, 2, y0) + flat_z), rounded(NODE(0, 2, x0)));
        ON_SCREEN(corners[1], x, y, z, z, rounded, rounded);
    }
    {
        double x = rounded(added(NODE(0, 0, x1), rounded(NODE(1, 0, y1) + NODE(2, 0, flat)), PLACE(0)));
        double y = rounded(added(NODE(0, 1, x1), rounded(NODE(1, 1, y1) + flat_y), PLACE(1)));
        double z = added(PLACE(2), NODE(0, 2, x1), rounded(NODE(1, 2, y1) + flat_z));
        ON_SCREEN(corners[2], x, y, z, z, (double), (double));
    }
    {
        double x = added(rounded(NODE(0, 0, x1)), rounded(NODE(1, 0, y0) + NODE(2, 0, flat)), PLACE(0));
        double y = added(rounded(NODE(0, 1, x1)), rounded(NODE(1, 1, y0) + flat_y), PLACE(1));
        double z = added(PLACE(2), NODE(0, 2, x1), rounded(NODE(1, 2, y0) + flat_z));
        ON_SCREEN(corners[3], x, y, z, z, rounded, rounded);
    }
    bring_nearer(this, corners);
    draw_corners(this, corners, &color, left, top, right, bottom, fog);
    return 0;
}
