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
#include "objectkind.h"

extern "C" int g_shadows_on;            // the shadows are drawn (Graph.Mesh.Shadows)
extern "C" int g_moving_shadows_on;     // and those of what moves
extern "C" int g_shadow_flying_height;  // how high above the ground the flying ones are,
extern "C" int g_floating_depth;        // and how deep in the water what swims lies
extern "C" float g_ship_shadow_height;  // how high AT_A_HEIGHT is, in tiles
extern "C" Texture *g_shadow_pictures;      // the shadows of the kinds 2 to 5, an image each
extern "C" const char g_test_shadow_texture_name[];  // the picture for testing
extern "C" float g_shadow_picture_left;  // the kinds 2 to 5's rectangle around their middle: left,
extern "C" float g_shadow_picture_right;  // right,
extern "C" float g_shadow_picture_top;  // top,
extern "C" float g_shadow_picture_bottom;  // bottom

// The node's rows, times a place's part along them
#define NODE(row, axis, by) ((double)g_node_to_map.rows[row][axis] * (by))
#define PLACE(axis) g_node_to_map.rows[3][axis]

static inline float least(float a, float b) { return b > a ? a : b; }
static inline float most(float a, float b) { return b > a ? b : a; }

// The corners of a rectangle on the ground, by the node
struct Corners {
    inline void put(float left, float right, float top, float bottom)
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
    inline float first(const float *of) const
    {
        return least(least(of[0], of[1]), least(of[2], of[3]));
    }
    inline float last(const float *of) const
    {
        return most(most(of[0], of[1]), most(of[2], of[3]));
    }

    float x[4];
    float y[4];
};

// A mesh's shadow by the sun, facing one of the four directions
extern "C" void draw_sun_shadow(int direction, GeometryMesh *mesh)
{
    float left, right, top, bottom;
    Texture *texture =
        mesh->sun_shadow(direction / 64, g_sun_place, &left, &right, &top, &bottom);
    if (!texture)
        return;
    if (g_tests_shadows) {
        Texture *test = find_texture(g_test_shadow_texture_name);
        if (test)
            ++test->references;
        test->use(0, 0x1000);
        if (test)
            test->release_reference();
    } else {
        texture->use(0, 0x1000);
    }
    g_write_depth(0);
    Corners corners;
    corners.put(left, right, top, bottom);
    float first_x = corners.first(corners.x), last_x = corners.last(corners.x);
    float first_y = corners.first(corners.y), last_y = corners.last(corners.y);
#define LAY(angle, left, top, right, bottom)                                    \
    g_lay_texture_on_cells((int)first_x, (int)first_y, (int)(last_x + 1.0), (int)(last_y + 1.0), corners.x[2], \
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
    g_write_depth(1);
    texture->release_reference();
}

// One of the pictures from above, always turned the same way
extern "C" void draw_shadow_picture(int image)
{
    if (g_tests_shadows) {
        Texture *test = find_texture(g_test_shadow_texture_name);
        if (test)
            ++test->references;
        test->use(image, 0x1000);
        if (test)
            test->release_reference();
    } else {
        g_shadow_pictures->use(image, 0x1000);
    }
    g_write_depth(0);
    Corners corners;
    corners.put(g_shadow_picture_left, g_shadow_picture_right, g_shadow_picture_top, g_shadow_picture_bottom);
    float first_x = corners.first(corners.x), last_x = corners.last(corners.x);
    float first_y = corners.first(corners.y), last_y = corners.last(corners.y);
    Colour color;
    color.parts[0] = 0.0f;
    color.parts[1] = 0.0f;
    color.parts[2] = 0.0f;
    color.parts[3] = g_colour_scale;
    g_draw_ground_rectangle((int)first_x, (int)first_y, (int)(last_x + 1.0), (int)(last_y + 1.0), corners.x[0],
                            corners.y[0], (g_sun_direction - 0x40) & 0xff, g_shadow_picture_top,
                            -g_shadow_picture_right,
                            g_shadow_picture_bottom, -g_shadow_picture_left, &color, 1);
    g_write_depth(1);
}

// A mesh's extents as they are on the map, in tiles
#define EXTENT(which) (mesh->top_extent[which] * (double)(1 / 256.0f))

// The shadow from above, held
static inline Texture *shadow_of(GeometryMesh *mesh)
{
    if (!mesh->shadow_from_above)
        mesh->make_shadow_from_above();
    ++mesh->shadow_from_above->references;
    return mesh->shadow_from_above;
}

// The point, a corner of the box a little larger than the mesh
#define BOX(point, x, y, UP, SCALE)                                             \
    {                                                                           \
        double map_x = rounded(added(NODE(1, 0, y), NODE(0, 0, x), NODE(2, 0, 0.05f), PLACE(0))); \
        double map_y = rounded(added(NODE(1, 1, y), NODE(0, 1, x), NODE(2, 1, 0.05f), PLACE(1))); \
        double map_z = added(NODE(1, 2, y), NODE(0, 2, x), PLACE(2), higher);   \
        ON_SCREEN(point, map_x, map_y, map_z, map_z, UP, SCALE);                \
    }

// How draw_shape_shadow draws it; 3 is as LAID
enum { WITH_SIDES = 1, LAID = 2 };

// A mesh's shadow by its shape from above, which is how high over the ground:
// laid on it, or with it the box's sides from the ground to where the sun puts
// it
extern "C" void draw_shape_shadow(int how, float height, int direction, GeometryMesh *mesh)
{
    if (!g_moving_shadows_on)
        return;
    float near_u = g_texture_scale * (1 / 64.0f), far_u = g_texture_scale * (63 / 64.0f);
    Colour white;
    white.parts[0] = g_colour_scale;
    white.parts[1] = g_colour_scale;
    white.parts[2] = g_colour_scale;
    if (how == LAID || how == 3) {
        height *= 1 / 256.0f;
        Texture *texture = shadow_of(mesh);
        texture->use(0, 0x1000);
        g_write_depth(0);
        int angle = (g_sun_direction + 0x40) & 0xff;
        float along = rounded(-((double)g_cosines[angle] * g_shadow_length * height));
        float across = rounded((double)g_sines[angle] * g_shadow_length * height);
        float left = -mesh->top_extent[3] * (1 / 256.0f), right = (float)EXTENT(2);
        float top = -mesh->top_extent[0] * (1 / 256.0f), bottom = (float)EXTENT(1);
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
        Colour color;
        color.parts[0] = 0.0f;
        color.parts[1] = 0.0f;
        color.parts[2] = 0.0f;
        color.parts[3] = g_colour_scale;
        g_draw_ground_rectangle((int)first_x, (int)first_y, (int)(last_x + 1.0), (int)(last_y + 1.0),
                                corners.x[0] + along, corners.y[0] + across, (0x40 - direction) & 0xff, right,
                                (float)EXTENT(0), left, -mesh->top_extent[1] * (1 / 256.0f), &color, 1);
        g_write_depth(1);
        if (texture)
            texture->release_reference();
        return;
    }

    float high = rounded(((double)(WORD)mesh->footprint_heights[0] + height) * (1 / 256.0f));
    int cell_y = (int)g_node_to_map.rows[3][1];
    int cell_x = (int)g_node_to_map.rows[3][0];
    float fog;
    if (cell_x >= g_drawn_left && cell_x <= g_drawn_right && cell_y >= g_drawn_top
        && cell_y <= g_drawn_bottom)
        fog = g_cell_looks
                  .elements[(cell_y - g_drawn_top) * g_drawn_row_length - g_drawn_left + cell_x]
                  .fog;
    else
        fog = 255.0f;
    Texture *texture = shadow_of(mesh);
    texture->use(0, 0x1000);
    g_write_depth(0);
    int angle = (direction + g_sun_direction) & 0xff;
    float along = rounded(-multiplied(g_cosines[angle], g_shadow_length, high));
    double across = multiplied(g_sines[angle], g_shadow_length, high);

    // The box's four corners where the sun puts them, and on the ground
    const double larger = 1.03f;
    float x1 = rounded((along + EXTENT(2)) * larger), y1 = rounded((EXTENT(0) + across) * larger);
    float x0 = rounded((along - EXTENT(3)) * larger), y0 = rounded((across - EXTENT(1)) * larger);
    double right_unrounded = EXTENT(2) * larger, bottom_unrounded = -EXTENT(1) * larger;
    float ground_x1 = rounded(EXTENT(2) * larger), ground_y1 = rounded(EXTENT(0) * larger);
    float ground_x0 = rounded(-EXTENT(3) * larger), ground_y0 = rounded(-EXTENT(1) * larger);
    double higher = rounded(NODE(2, 2, 0.05f));
    ScreenPoint put[4], ground[4];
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
            g_draw_fogged_triangle(AT(put, 0), AT(put, 2), AT(put, 1));
            g_draw_fogged_triangle(AT(ground, 1), AT(ground, 2), AT(ground, 3));
            g_draw_fogged_triangle(AT(ground, 1), AT(put, 1), AT(put, 2));
            g_draw_fogged_triangle(AT(ground, 1), AT(put, 2), AT(ground, 2));
        } else {
            g_draw_fogged_triangle(AT(ground, 1), AT(ground, 0), AT(ground, 3));
            g_draw_fogged_triangle(AT(put, 3), AT(put, 0), AT(put, 2));
            g_draw_fogged_triangle(AT(ground, 3), AT(ground, 0), AT(put, 3));
            g_draw_fogged_triangle(AT(put, 3), AT(ground, 0), AT(put, 0));
        }
    } else {
        if (across > 0.0f) {
            g_draw_fogged_triangle(AT(put, 3), AT(put, 1), AT(put, 0));
            g_draw_fogged_triangle(AT(ground, 3), AT(ground, 0), AT(ground, 2));
            g_draw_fogged_triangle(AT(put, 3), AT(put, 0), AT(ground, 0));
            g_draw_fogged_triangle(AT(put, 3), AT(ground, 0), AT(ground, 3));
        } else {
            g_draw_fogged_triangle(AT(ground, 1), AT(ground, 0), AT(ground, 2));
            g_draw_fogged_triangle(AT(put, 1), AT(put, 2), AT(put, 3));
            g_draw_fogged_triangle(AT(put, 1), AT(ground, 1), AT(ground, 2));
            g_draw_fogged_triangle(AT(put, 1), AT(ground, 2), AT(put, 2));
        }
    }
    g_write_depth(1);
    if (texture)
        texture->release_reference();
}

// The kinds of shadow, by what the object's entry says
enum {
    ON_GROUND = 1,
    IMAGES = 2,                         // to 5
    BOXED = 6,
    FLYING = 7,
    ON_WATER = 11,
    AT_A_HEIGHT = 12,
    FLYING_TOO = 13
};

// The shadows of the frame's objects
extern "C" void draw_shadows()
{
    if (!g_shadows_on)
        return;
    for (int i = 0; i < g_seen_objects.count; i++) {
        MapObject *object = g_seen_objects.elements[i];
        if (!object->mesh || object->mesh->mesh_kind)
            continue;                   // a mod's tree in its place
        GeometryMesh *mesh = (GeometryMesh *)object->mesh;
        switch (object->get_shadow_kind()) {
        case ON_GROUND:
        case 9:
            if ((object->position.z & 0xe000) == 0x2000)
                break;
            place_object(object, height_of(object));
            draw_sun_shadow(object->heading, mesh);
            break;
        case BOXED:
            place_object(object, height_of(object));
            draw_shape_shadow(WITH_SIDES, 0.0f, object->heading, mesh);
            break;
        case ON_WATER: {
            int height = height_of(object);
            if (g_water_kinds & 1 << ground(g_tiles[object->position.tile_y()]
                                                      [object->position.tile_x()],
                                            object->position.layer()))
                height += g_floating_depth;
            place_object(object, height);
            draw_shape_shadow(WITH_SIDES, 0.0f, object->heading, mesh);
            break;
        }
        case IMAGES:
        case 3:
        case 4:
        case 5: {
            // Half a tile away from the sun
            int direction = (-0x80 - g_sun_direction) & 0xff;
            put_node((float)(g_sines[direction] * 0.5
                             + object->position.x * (double)(1 / 256.0f)),
                     (float)(object->position.y * (double)(1 / 256.0f)
                             - g_cosines[direction] * 0.5),
                     (height_of(object) - g_shadow_flying_height) * (1 / 256.0f));
            turn_node(direction, 0, 0);
            unsigned most = object->max_hp(), harm = 0;
            if (most)
                harm = (most - object->GetHP()) * 16 / (most + 1);
            draw_shadow_picture(object->get_shadow_kind() - IMAGES + (harm << 24));
            break;
        }
        case AT_A_HEIGHT:
            place_object(object, height_of(object));
            draw_shape_shadow(LAID, g_ship_shadow_height * 256.0f, object->heading, mesh);
            break;
        case FLYING:
        case FLYING_TOO:
            place_object(object, height_of(object) - g_shadow_flying_height);
            draw_shape_shadow(LAID, (float)g_shadow_flying_height, object->heading, mesh);
            break;
        }

        // What it carries
        if (!IS_A(object, OBJECT_TRANSPORTER))
            continue;
        MapObject *carrier = object->child(0);
        if (!carrier)
            continue;
        MapObject *carried = carrier->mounted_object(0);
        if (!carried || !carried->mesh || carried->mesh->mesh_kind)
            continue;
        place_object(object, height_of(object) - g_shadow_flying_height);
        draw_shape_shadow(LAID, 0.0f, object->heading, (GeometryMesh *)carried->mesh);
    }
}
