// The objects' shadows: a picture of the mesh as the sun sees it, laid on the
// ground; the mesh's shadow from above, for what flies; the sides of what
// goes from the one to the other; and which of them each object has.
#include <windows.h>
#include "globals.h"
#include "mesh.h"
#include "region.h"
#include "renderer.h"
#include "scene.h"
#include "terrain.h"
#include "unit.h"
#include "vehicle.h"

extern "C" int DAT_007501c4;            // the shadows are drawn (Graph.Mesh.Shadows)
extern "C" int DAT_009db788;            // and those of what moves
extern "C" int DAT_00748ecc;            // how high above the ground the flying ones are,
extern "C" int DAT_00748ed0;            // and how much higher than the bottom the water
extern "C" float DAT_007501bc;          // how high the kind 12 is, in tiles
extern "C" Class_0073ae70 *DAT_009db850;    // the shadows of the kinds 2 to 5, an image each
extern "C" const char DAT_00750be8[];   // the picture for testing
extern "C" float DAT_007501ec;          // the kinds 2 to 5's rectangle around their middle: left,
extern "C" float DAT_007501f0;          // right,
extern "C" float DAT_007501f4;          // top,
extern "C" float DAT_007501f8;          // bottom

// The node's rows, times a place's part along them
#define NODE(row, axis, by) ((double)DAT_009dccd0.field_0[row][axis] * (by))
#define PLACE(axis) DAT_009dccd0.field_0[3][axis]

static __forceinline float least(float a, float b) { return b > a ? a : b; }
static __forceinline float most(float a, float b) { return b > a ? b : a; }

// The corners of a rectangle on the ground, by the node
struct Corners {
    __forceinline void put(float left, float right, float top, float bottom)
    {
        double right_x = NODE(0, 0, right), bottom_x = NODE(1, 0, bottom);
        float right_y = rounded(NODE(0, 1, right));
        double bottom_y = NODE(1, 1, bottom);
        x[0] = rounded(added(right_x, bottom_x, PLACE(0)));
        y[0] = rounded(added(NODE(0, 1, right), bottom_y, PLACE(1)));
        float left_x = rounded(NODE(0, 0, left)), left_y = rounded(NODE(0, 1, left));
        x[1] = rounded(added(NODE(0, 0, left), bottom_x, PLACE(0)));
        y[1] = rounded(added(NODE(0, 1, left), bottom_y, PLACE(1)));
        float top_x = rounded(NODE(1, 0, top));
        double top_y = NODE(1, 1, top);
        x[2] = rounded(added(NODE(1, 0, top), right_x, PLACE(0)));
        y[2] = rounded(added(right_y, top_y, PLACE(1)));
        x[3] = rounded(added(top_x, left_x, PLACE(0)));
        y[3] = rounded(added(top_y, left_y, PLACE(1)));
    }
    __forceinline float first(const float *of) const
    {
        return least(least(of[0], of[1]), least(of[2], of[3]));
    }
    __forceinline float last(const float *of) const
    {
        return most(most(of[0], of[1]), most(of[2], of[3]));
    }

    float x[4];
    float y[4];
};

// A mesh's shadow by the sun, facing one of the four directions
extern "C" void __stdcall FUN_005d17b0(int direction, Class_0073af5c *mesh)
{
    float left, right, top, bottom;
    Class_0073ae70 *texture =
        mesh->FUN_006055d0(direction / 64, DAT_009db894, &left, &right, &top, &bottom);
    if (!texture)
        return;
    if (DAT_009db8ec) {
        Class_0073ae70 *test = FUN_005ece90(DAT_00750be8);
        if (test)
            ++test->field_4;
        test->FUN_005ed240(0, 0x1000);
        if (test)
            test->FUN_005ed2c0();
    } else {
        texture->FUN_005ed240(0, 0x1000);
    }
    DAT_009dd110(0);
    Corners corners;
    corners.put(left, right, top, bottom);
    float first_x = corners.first(corners.x), last_x = corners.last(corners.x);
    float first_y = corners.first(corners.y), last_y = corners.last(corners.y);
#define LAY(angle, left, top, right, bottom)                                    \
    DAT_009dcfb4((int)first_x, (int)first_y, (int)(last_x + 1.0), (int)(last_y + 1.0), corners.x[2], \
                 corners.y[2], angle, left, top, right, bottom)
    switch (direction) {
    case 0:
        LAY(0xc0, top, right, bottom, left);
        break;
    case 0x40:
        LAY(0x80, right, top, left, bottom);
        break;
    case 0x80:
        LAY(0x40, top, right, bottom, left);
        break;
    case 0xc0:
        LAY(0, right, top, left, bottom);
        break;
    }
#undef LAY
    DAT_009dd110(1);
    texture->FUN_005ed2c0();
}

// One of the pictures from above, always turned the same way
extern "C" void __stdcall FUN_005d1c90(int image)
{
    if (DAT_009db8ec) {
        Class_0073ae70 *test = FUN_005ece90(DAT_00750be8);
        if (test)
            ++test->field_4;
        test->FUN_005ed240(image, 0x1000);
        if (test)
            test->FUN_005ed2c0();
    } else {
        DAT_009db850->FUN_005ed240(image, 0x1000);
    }
    DAT_009dd110(0);
    Corners corners;
    corners.put(DAT_007501ec, DAT_007501f0, DAT_007501f4, DAT_007501f8);
    float first_x = corners.first(corners.x), last_x = corners.last(corners.x);
    float first_y = corners.first(corners.y), last_y = corners.last(corners.y);
    Type_005f0a20 color;
    color.field_0[0] = 0.0f;
    color.field_0[1] = 0.0f;
    color.field_0[2] = 0.0f;
    color.field_0[3] = DAT_009dd0bc;
    DAT_009dcfb0((int)first_x, (int)first_y, (int)(last_x + 1.0), (int)(last_y + 1.0), corners.x[0],
                 corners.y[0], (DAT_009db804 - 0x40) & 0xff, DAT_007501f4, -DAT_007501f0,
                 DAT_007501f8, -DAT_007501ec, &color, 1);
    DAT_009dd110(1);
}

// A mesh's extents as they are on the map, in tiles
#define EXTENT(which) (mesh->field_368[which] * (double)(1 / 256.0f))

// The shadow from above, held
static __forceinline Class_0073ae70 *shadow_of(Class_0073af5c *mesh)
{
    if (!mesh->field_370)
        mesh->FUN_00605bd0();
    ++mesh->field_370->field_4;
    return mesh->field_370;
}

// The point, a corner of the box a little larger than the mesh
#define BOX(point, x, y, UP, SCALE)                                             \
    {                                                                           \
        double map_x = rounded(added(NODE(1, 0, y), NODE(0, 0, x), NODE(2, 0, 0.05f), PLACE(0))); \
        double map_y = rounded(added(NODE(1, 1, y), NODE(0, 1, x), NODE(2, 1, 0.05f), PLACE(1))); \
        double map_z = added(NODE(1, 2, y), NODE(0, 2, x), PLACE(2), higher);   \
        ON_SCREEN(point, map_x, map_y, map_z, map_z, UP, SCALE);                \
    }

// A mesh's shadow by its shape from above, which is how high over the ground:
// laid on it (how 2 or 3), or with it the box's sides from the ground to where
// the sun puts it (1)
extern "C" void __stdcall FUN_005d0600(int how, float height, int direction, Class_0073af5c *mesh)
{
    if (!DAT_009db788)
        return;
    float near_u = DAT_009dd0c0 * (1 / 64.0f), far_u = DAT_009dd0c0 * (63 / 64.0f);
    Type_005f0a20 white;
    white.field_0[0] = DAT_009dd0bc;
    white.field_0[1] = DAT_009dd0bc;
    white.field_0[2] = DAT_009dd0bc;
    if (how == 2 || how == 3) {
        height *= 1 / 256.0f;
        Class_0073ae70 *texture = shadow_of(mesh);
        texture->FUN_005ed240(0, 0x1000);
        DAT_009dd110(0);
        int angle = (DAT_009db804 + 0x40) & 0xff;
        float along = rounded(-((double)DAT_00a69900[angle] * DAT_009db800 * height));
        float across = rounded((double)DAT_00a69d00[angle] * DAT_009db800 * height);
        float left = -mesh->field_368[3] * (1 / 256.0f), right = (float)EXTENT(2);
        float top = -mesh->field_368[0] * (1 / 256.0f), bottom = (float)EXTENT(1);
        Corners corners;
#define CORNER(which, at_x, at_y)                                               \
    corners.x[which] = rounded(added(NODE(1, 0, at_y), NODE(0, 0, at_x), PLACE(0))); \
    corners.y[which] = rounded(added(NODE(1, 1, at_y), NODE(0, 1, at_x), PLACE(1)))
        CORNER(0, left, top);
        CORNER(1, right, top);
        CORNER(2, left, bottom);
        CORNER(3, right, bottom);
#undef CORNER
        double first_x = (double)corners.first(corners.x) + along;
        double last_x = (double)corners.last(corners.x) + along;
        double first_y = (double)corners.first(corners.y) + across;
        double last_y = (double)corners.last(corners.y) + across;
        Type_005f0a20 color;
        color.field_0[0] = 0.0f;
        color.field_0[1] = 0.0f;
        color.field_0[2] = 0.0f;
        color.field_0[3] = DAT_009dd0bc;
        DAT_009dcfb0((int)first_x, (int)first_y, (int)(last_x + 1.0), (int)(last_y + 1.0),
                     corners.x[0] + along, corners.y[0] + across, (0x40 - direction) & 0xff, right,
                     (float)EXTENT(0), left, -mesh->field_368[1] * (1 / 256.0f), &color, 1);
        DAT_009dd110(1);
        if (texture)
            texture->FUN_005ed2c0();
        return;
    }

    float high = rounded(((double)(WORD)mesh->field_17c[0] + height) * (1 / 256.0f));
    int cell_y = (int)DAT_009dccd0.field_0[3][1];
    int cell_x = (int)DAT_009dccd0.field_0[3][0];
    float fog;
    if (cell_x >= DAT_007518f8 && cell_x <= DAT_007518fc && cell_y >= DAT_00751900
        && cell_y <= DAT_00751904)
        fog = DAT_00a20408
                  .field_4[(cell_y - DAT_00751900) * DAT_00a2041c - DAT_007518f8 + cell_x]
                  .field_14;
    else
        fog = 255.0f;
    Class_0073ae70 *texture = shadow_of(mesh);
    texture->FUN_005ed240(0, 0x1000);
    DAT_009dd110(0);
    int angle = (direction + DAT_009db804) & 0xff;
    float along = rounded(-multiplied(DAT_00a69900[angle], DAT_009db800, high));
    double across = multiplied(DAT_00a69d00[angle], DAT_009db800, high);

    // The box's four corners where the sun puts them, and on the ground
    const double larger = 1.03f;
    float x1 = rounded((along + EXTENT(2)) * larger), y1 = rounded((EXTENT(0) + across) * larger);
    float x0 = rounded((along - EXTENT(3)) * larger), y0 = rounded((across - EXTENT(1)) * larger);
    double right_unrounded = EXTENT(2) * larger, bottom_unrounded = -EXTENT(1) * larger;
    float ground_x1 = rounded(EXTENT(2) * larger), ground_y1 = rounded(EXTENT(0) * larger);
    float ground_x0 = rounded(-EXTENT(3) * larger), ground_y0 = rounded(-EXTENT(1) * larger);
    double higher = rounded(NODE(2, 2, 0.05f));
    Type_005f12e0 put[4], ground[4];
    BOX(put[0], x1, y1, rounded, rounded);
    BOX(put[1], x0, y1, rounded, rounded);
    BOX(put[2], x1, y0, rounded, rounded);
    BOX(put[3], x0, y0, rounded, rounded);
    BOX(ground[0], ground_x1, ground_y1, rounded, rounded);
    BOX(ground[1], ground_x0, ground_y1, rounded, rounded);
    BOX(ground[2], right_unrounded, ground_y0, rounded, rounded);
    BOX(ground[3], ground_x0, bottom_unrounded, (double), (double));

    // Four triangles: the shape there, and the two sides seen
#define U_0 near_u
#define V_0 far_u
#define U_1 far_u
#define V_1 far_u
#define U_2 near_u
#define V_2 near_u
#define U_3 far_u
#define V_3 near_u
#define AT(points, which) &points[which], &white, U_##which, V_##which, fog
    if (along > 0.0f) {
        if (across > 0.0f) {
            DAT_009dd160(AT(put, 0), AT(put, 2), AT(put, 1));
            DAT_009dd160(AT(ground, 1), AT(ground, 2), AT(ground, 3));
            DAT_009dd160(AT(ground, 1), AT(put, 1), AT(put, 2));
            DAT_009dd160(AT(ground, 1), AT(put, 2), AT(ground, 2));
        } else {
            DAT_009dd160(AT(ground, 1), AT(ground, 0), AT(ground, 3));
            DAT_009dd160(AT(put, 3), AT(put, 0), AT(put, 2));
            DAT_009dd160(AT(ground, 3), AT(ground, 0), AT(put, 3));
            DAT_009dd160(AT(put, 3), AT(ground, 0), AT(put, 0));
        }
    } else {
        if (across > 0.0f) {
            DAT_009dd160(AT(put, 3), AT(put, 1), AT(put, 0));
            DAT_009dd160(AT(ground, 3), AT(ground, 0), AT(ground, 2));
            DAT_009dd160(AT(put, 3), AT(put, 0), AT(ground, 0));
            DAT_009dd160(AT(put, 3), AT(ground, 0), AT(ground, 3));
        } else {
            DAT_009dd160(AT(ground, 1), AT(ground, 0), AT(ground, 2));
            DAT_009dd160(AT(put, 1), AT(put, 2), AT(put, 3));
            DAT_009dd160(AT(put, 1), AT(ground, 1), AT(ground, 2));
            DAT_009dd160(AT(put, 1), AT(ground, 2), AT(put, 2));
        }
    }
    DAT_009dd110(1);
    if (texture)
        texture->FUN_005ed2c0();
}

// The kinds of shadow, by what the object's entry says
#define ON_GROUND 1
#define IMAGES 2                        // to 5
#define BOXED 6
#define FLYING 7
#define ON_WATER 11
#define AT_A_HEIGHT 12
#define FLYING_TOO 13

// The shadows of the frame's objects
extern "C" void FUN_005d5690()
{
    if (!DAT_007501c4)
        return;
    for (int i = 0; i < DAT_009db430.field_8; i++) {
        Class_00730aec *object = DAT_009db430.field_4[i];
        Class_0073af5c *mesh = (Class_0073af5c *)object->field_14;
        switch (object->FUN_00477680()) {
        case ON_GROUND:
        case 9:
            if ((object->field_24.field_4 & 0xe000) == 0x2000)
                break;
            place_object(object, height_of(object));
            FUN_005d17b0(object->field_2a, mesh);
            break;
        case BOXED:
            place_object(object, height_of(object));
            FUN_005d0600(1, 0.0f, object->field_2a, mesh);
            break;
        case ON_WATER: {
            int height = height_of(object);
            if (DAT_0073a894 & 1 << ground(DAT_008dc8a0[object->field_24.tile_y()]
                                                      [object->field_24.tile_x()],
                                           object->field_24.layer()))
                height += DAT_00748ed0;
            place_object(object, height);
            FUN_005d0600(1, 0.0f, object->field_2a, mesh);
            break;
        }
        case IMAGES:
        case 3:
        case 4:
        case 5: {
            // Half a tile away from the sun
            int direction = (-0x80 - DAT_009db804) & 0xff;
            put_node((float)(DAT_00a69d00[direction] * 0.5
                             + object->field_24.field_0 * (double)(1 / 256.0f)),
                     (float)(object->field_24.field_2 * (double)(1 / 256.0f)
                             - DAT_00a69900[direction] * 0.5),
                     (height_of(object) - DAT_00748ecc) * (1 / 256.0f));
            turn_node(direction, 0, 0);
            unsigned most = object->FUN_005463b0_s49(), harm = 0;
            if (most)
                harm = (most - object->GetHP()) * 16 / (most + 1);
            FUN_005d1c90(object->FUN_00477680() - IMAGES + (harm << 24));
            break;
        }
        case AT_A_HEIGHT:
            place_object(object, height_of(object));
            FUN_005d0600(2, DAT_007501bc * 256.0f, object->field_2a, mesh);
            break;
        case FLYING:
        case FLYING_TOO:
            place_object(object, height_of(object) - DAT_00748ecc);
            FUN_005d0600(2, (float)DAT_00748ecc, object->field_2a, mesh);
            break;
        }

        // What it carries
        if ((object->FUN_00404110() & 0x40c00101) != 0x40c00101)
            continue;
        Class_00730aec *carrier = object->FUN_005463a0(0);
        if (!carrier)
            continue;
        Class_00730aec *carried = carrier->FUN_005463a0_s33(0);
        if (!carried)
            continue;
        place_object(object, height_of(object) - DAT_00748ecc);
        FUN_005d0600(2, 0.0f, object->field_2a, (Class_0073af5c *)carried->field_14);
    }
}
