// The scene drawn: what its parts share (src/screendraw.cpp calls them in
// turn). The objects gathered for a frame; the day's light and the sun, for
// the shadows; the matrices a point goes through to the screen, and an
// object's put there; a texture's image held.
#ifndef E2150_SCENE_H
#define E2150_SCENE_H

#include <windows.h>
#include <math.h>
#include "array.h"
#include "mesh.h"
#include "renderer.h"
#include "terrain.h"
#include "unit.h"
#include "view.h"
#include "../port/runtime/smooth.h"
#include "../port/runtime/smooth_meshes.h"

// The objects to draw this frame, in the order they're drawn in
class DrawnObjectArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual DrawnObjectArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void set_size(int size, int grow, int release);         // MFC's SetSize

    // MFC's Add
    inline void add(MapObject *object)
    {
        int index = count;
        if (index >= count)
            set_size(index + 1, -1, 1);
        elements[index] = object;
    }

    typedef MapObject *Element;

    MapObject **elements;               // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};
extern "C" DrawnObjectArray g_seen_objects; // the meshes, the nearest first,
extern "C" DrawnObjectArray g_seen_effects; // the trees,
extern "C" DrawnObjectArray g_seen_first_effects; // and those of three kinds (TreeMesh::is_drawn_first)

// qsort's: which is further from the camera
extern "C" int nearer_first(const void *a, const void *b);

// --- the parts, in their order -----------------------------------------------------------

extern "C" void set_day_light();        // the light by the day's time
// The objects in sight gathered: all, or what the player sees; the surface's
// (0) or a tunnel's
extern "C" void gather_objects(int all, int layer);
// The meshes drawn. object: what's under the mouse, held
extern "C" void draw_objects(MapObject **object);
extern "C" void draw_shadows();
extern "C" void draw_lamp_beams();
extern "C" void draw_effects();
extern "C" void draw_bars(MapObject *object);
extern "C" void draw_test_pictures();

// --- the light ---------------------------------------------------------------------------

// A day's, in six parts of it (set_day_light), and what each part has
#define PARTS 6
extern "C" float g_underwater_ambient_colours[PARTS][3];
extern "C" float g_underwater_sun_colours[PARTS][3];
extern "C" float g_ambient_light_colours[PARTS][3];  // the light everywhere,
extern "C" float g_sun_light_colours[PARTS][3];  // the sun's,
extern "C" float g_fog_colours[PARTS][3];   // the fog's colour,
extern "C" float g_light_sun_directions[PARTS][3];  // and where the sun is
extern "C" float g_rain_colours[PARTS][4];  // the rain's and the snow's colours
extern "C" float g_rain_end_colours[PARTS][4];  // (src/rainsnow.cpp)
extern "C" float g_snow_colours[PARTS][4];
extern "C" float g_snow_end_colours[PARTS][4];
extern "C" float g_fog_a[PARTS];            // the fog's three numbers (src/terrain.cpp)
extern "C" float g_fog_b[PARTS];
extern "C" float g_fog_c[PARTS];

// Now
extern "C" float g_fog_colour[3];       // the fog's colour
extern "C" LightColour g_ambient_light;  // the light everywhere, as an object takes it,
extern "C" LightColour g_scene_ambient_light;  // and as the hour has it, kept while an object changes it
extern "C" int g_sun_light_angle;       // the angle the sun stands at at its highest, 256 to a turn
                                        // (Graph.SunLightAngle)

// The sun, for the shadows
extern "C" int g_sun_direction;         // the direction it shines in, 256 a turn,
extern "C" float g_shadow_length;       // and how far a shadow goes for a height of 1
extern "C" int g_sun_place;             // where it is, as the shadows' pictures are made by
extern "C" int g_tests_shadows;         // the shadows are of a picture for testing

// An image of a texture, by its number (Texture::image), held while
// its pixels are used
struct HeldImage {
    inline HeldImage(Texture *texture, unsigned number)
        : held(texture), index(texture->image(number))
    {
        held->writers++;
        pixels = held->texture_images.elements[index].pixels;
    }
    inline ~HeldImage()
    {
        if (--held->writers == 0)
            held->texture_images.elements[index].forget_upload();
    }

    Texture *held;
    int index;
    DWORD *pixels;
};

#define NEAREST 0.0005f                 // over everything on the screen

// --- the view ----------------------------------------------------------------------------

extern "C" int g_mouse_in_drawn_view;   // the mouse is in the view that's drawn
extern "C" int g_looks_under_mouse;     // what's under it is looked for

// The record of the current view's camera
inline CameraRecord &view_camera()
{
    return g_camera_records.elements[g_drawn_view_list[g_view_index].camera_index];
}

// --- the node's matrix -------------------------------------------------------------------

// The matrices a node's was made from: how many are kept
const int MOST_MATRICES = 15;
extern "C" Matrix g_matrix_stack[MOST_MATRICES];
extern "C" int g_matrix_stack_size;
extern "C" Matrix g_node_to_map;        // the node's to the map
extern "C" Matrix g_map_to_camera;      // the map's to the camera
extern "C" float g_tile_pixels;         // pixels to a tile at a depth of 1
extern "C" float g_screen_middle_x;     // the middle of the screen
extern "C" float g_screen_middle_y;

extern "C" int g_node_direction;        // the direction it faces, and 0x40
extern "C" int g_barrel_tilt;           // its barrel's angle
extern "C" int g_view_turn;             // what a unit's rotor_angle_drawn gives: another angle
extern "C" int g_image_over_view;       // an image drawn over all that has one's place, or 0
extern "C" int g_camera_direction;      // the camera's direction,
extern "C" int g_camera_tilt;           // how far it looks down, 256 a turn both,
extern "C" float g_depth_step;          // and how near depths can be to each other

static inline void push_matrix()
{
    if (g_matrix_stack_size < MOST_MATRICES)    // (meshes on meshes may be deeper than any of the game's)
        g_matrix_stack[g_matrix_stack_size] = g_node_to_map;
    g_matrix_stack_size++;
}

static inline void pop_matrix()
{
    if (--g_matrix_stack_size < MOST_MATRICES)
        g_node_to_map = g_matrix_stack[g_matrix_stack_size];
}

// The one kept last
static inline const Matrix &last_matrix()
{
    int last = g_matrix_stack_size - 1;
    return g_matrix_stack[last < MOST_MATRICES ? last : MOST_MATRICES - 1];
}

// A rotation from three angles' sines and cosines: how far it's tilted,
// where it faces, and how far it's rolled. down and along are -(tilt_sine *
// cosine) and tilt_sine * sine, rounded or not as the caller has them.
static inline void rotation(Matrix &matrix, double tilt_sine, float tilt_cosine,
                            float sine, float cosine, float roll_sine, float roll_cosine,
                            double down, double along)
{
    matrix.rows[0][2] = (float)-tilt_sine;
    matrix.rows[0][1] = -(tilt_cosine * cosine);
    matrix.rows[0][0] = tilt_cosine * sine;
    matrix.rows[1][2] = -(roll_sine * tilt_cosine);
    matrix.rows[2][2] = roll_cosine * tilt_cosine;
    matrix.rows[2][1] = (float)(roll_cosine * down + (double)roll_sine * sine);
    matrix.rows[1][1] = (float)((double)roll_cosine * sine - roll_sine * down);
    matrix.rows[2][0] = (float)(roll_cosine * along + (double)roll_sine * cosine);
    matrix.rows[1][0] = (float)((double)roll_cosine * cosine - roll_sine * along);
}

static inline void no_translation(Matrix &matrix)
{
    matrix.rows[3][0] = 0.0f;
    matrix.rows[3][1] = 0.0f;
    matrix.rows[3][2] = 0.0f;
}

#define PI 3.14159f

// The node turned to face the camera
static inline void face_camera()
{
    double direction = (g_camera_direction - g_node_direction) * (PI / 128) - PI / 2;
    double tilt = -(PI / 2 - g_camera_tilt * (PI / 128));
    double roll = 0.0;
    float cosine = rounded(cos(direction));
    float sine = rounded(sin(direction));
    double tilt_sine = sin(tilt);
    Matrix matrix;
    rotation(matrix, tilt_sine, rounded(cos(tilt)), sine, cosine, (float)sin(roll),
             (float)cos(roll), rounded(-(tilt_sine * cosine)), tilt_sine * sine);
    no_translation(matrix);
    g_node_to_map.multiply(&matrix);
}

// The animations' frames an object is at
static inline DWORD frames_of(const MapObject *object)
{
    moon_frames_of(object);             // (and those in the tick before)
    return ((((((DWORD)object->animation_frames[0] << 8) + object->animation_frames[1]) << 8) + object->animation_frames[2]) << 8)
        + object->animation_frames[3];
}

// The node made a part's: put at a place in the one kept last, and turned as
// the part is
static inline void turn_to(const MapObject *part)
{
    g_node_direction = (BYTE)(part->heading + 0x40);
    g_barrel_tilt = 0;
    // From the tables, 256 a turn
    float sine = g_sines[g_node_direction], cosine = g_cosines[g_node_direction];
    rotation(g_node_to_map, g_sines[0], g_cosines[0], sine, cosine, g_sines[0],
             g_cosines[0], -((double)g_sines[0] * cosine), (double)g_sines[0] * sine);
}

static inline void from_the_last()
{
    Matrix matrix = last_matrix();
    matrix.multiply(&g_node_to_map);
    g_node_to_map = matrix;
}

static inline void put_at(const float *place)
{
    g_node_to_map.rows[3][0] = place[0];
    g_node_to_map.rows[3][1] = place[1];
    g_node_to_map.rows[3][2] = place[2];
    g_node_to_map.rows[3][3] = 1.0f;
}

// Where the node is on the map, in tiles
static inline void put_node(float x, float y, float z)
{
    g_node_to_map.rows[3][0] = x;
    g_node_to_map.rows[3][1] = y;
    g_node_to_map.rows[3][2] = z;
    g_node_to_map.rows[3][3] = 1.0f;
}

// The node turned: where it faces, how far it's tilted and rolled
static inline void turn_node(int direction, int tilt, int roll)
{
    g_node_direction = direction;
    g_barrel_tilt = 0;
    float cosine = g_cosines[direction], sine = g_sines[direction];
    float tilt_sine = g_sines[tilt], tilt_cosine = g_cosines[tilt];
    float roll_sine = g_sines[roll], roll_cosine = g_cosines[roll];
    rotation(g_node_to_map, tilt_sine, tilt_cosine, sine, cosine, roll_sine, roll_cosine,
             -((double)tilt_sine * cosine), (double)tilt_sine * sine);
}

// The node made an object's, its height given
static inline void place_object(const MapObject *object, int height)
{
    float z = height * (1 / 256.0f);
    float y = object->position.y * (1 / 256.0f);
    float x = object->position.x * (1 / 256.0f);
    put_node(x, y, z);
    turn_node(object->heading, -object->tilt & 0xff, object->roll);
}

// Its height, without the layer it's in
static inline int height_of(const MapObject *object)
{
    return object->position.z & 0x1fff;
}

// A place on the map, on the screen: in pixels, and how deep. The three are
// doubles; which of what's between is rounded to a float goes by UP and SCALE,
// rounded or double, and deep is z as the depth is made from it.
#define ON_SCREEN(point, x, y, z, deep, UP, SCALE)                              \
    ON_SCREEN_IN(point, 1, y, 0, x, z, deep, UP, SCALE)
// The two that are added to z's, each with its row, in this order
#define ON_SCREEN_IN(point, first, a, second, b, z, deep, UP, SCALE)            \
    {                                                                           \
        double up = UP(added(g_map_to_camera.rows[2][1] * (z),                  \
                             g_map_to_camera.rows[first][1] * (a),              \
                             g_map_to_camera.rows[second][1] * (b), g_map_to_camera.rows[3][1]));\
        point.parts[2] = rounded(added(g_map_to_camera.rows[2][2] * (deep),     \
                                       g_map_to_camera.rows[first][2] * (a),    \
                                       g_map_to_camera.rows[second][2] * (b),   \
                                       g_map_to_camera.rows[3][2]));            \
        double scale = SCALE((double)g_tile_pixels / point.parts[2]);           \
        point.parts[0] = (float)((g_map_to_camera.rows[first][0] * (a)          \
                                  + g_map_to_camera.rows[second][0] * (b)       \
                                  + g_map_to_camera.rows[3][0]) * scale + g_screen_middle_x); \
        point.parts[1] = (float)(scale * up + g_screen_middle_y);               \
    }

#endif
