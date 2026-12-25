// The meshes in a button drawn (src/meshbutton.cpp): their light, a design's
// nine by a camera of their own, and one more by the matrix those left.
#include <windows.h>
#include <math.h>
#include "mesh.h"
#include "renderer.h"
#include "scene.h"
#include "terrain.h"
#include "view.h"

extern "C" CameraRecord g_camera_record;   // the current camera's record,
extern "C" DrawnView g_current_view;    // the current view's, copied
extern "C" int g_view_index;            // and which it is, below 0 for the interface's
extern "C" Level *g_current_level;          // the current level

extern "C" LightColour g_ambient_light;  // the light everywhere,
extern "C" LightColour g_sun_colour;        // the sun's light,
extern "C" LightColour g_scene_ambient_light;  // and the light everywhere as the hour has it, kept while an
                                               // object
                                        // changes it

extern "C" DWORD DAT_009db8b4;          // the interface's tick, as frames
extern "C" int DAT_009db3fc;            // the view there was, and what 0x5fcc00 gave:
extern "C" int DAT_009db3f8;            // put back by the last of these
extern "C" const float g_pi;            // pi
extern "C" const float DAT_007501b8;    // 4: the scale of the button's camera

extern "C" void __stdcall choose_vertex_lighting(int how);  // how the vertices are lit
extern "C" int FUN_005fcc00();          // whether the camera's distance and slope are kept together
extern "C" void __stdcall set_distance_follows_slope(int set);
extern "C" void make_camera_matrix();   // the camera's matrix made again
extern "C" int __stdcall use_view(int view);

static __forceinline void set_light(LightColour &light, unsigned colour)
{
    light.parts[0] = (colour & 0xff) * (1 / 256.0f);
    light.parts[1] = (colour >> 8 & 0xff) * (1 / 256.0f);
    light.parts[2] = (colour >> 16 & 0xff) * (1 / 256.0f);
}

// The light everywhere and the sun's, as colours, and the sun's direction
extern "C" void __stdcall light_button_scene(unsigned ambient, unsigned sun, float x, float y, float z)
{
    g_sun_vector.direction[0] = x;
    g_sun_vector.direction[1] = y;
    g_sun_vector.direction[2] = z;
    set_light(g_ambient_light, ambient);
    g_scene_ambient_light = g_ambient_light;
    set_light(g_sun_colour, sun);
}

// The mesh at the interface's tick, drawn: whether the mouse is on it
static __forceinline int draw(Mesh *&mesh)
{
    mesh->animation_places = DAT_009db8b4;
    return mesh->draw(0) != 0;
}

// What stands on a mesh's slot: put there, as the mesh faces
static __forceinline int draw_on(Mesh *&mesh, const float *slot)
{
    push_matrix();
    put_at(slot);
    g_node_direction = 0x40;
    g_barrel_tilt = 0;
    float sine = g_sines[0x40], cosine = g_cosines[0x40];
    rotation(g_node_to_map, g_sines[0], g_cosines[0], sine, cosine, g_sines[0],
             g_cosines[0], -((double)g_sines[0] * cosine), (double)g_sines[0] * sine);
    from_the_last();
    return draw(mesh);
}

// A design: its chassis (or 0 for none at all), four things on its first four
// slots, and one on the first slot of each of those; turned about x, y and z
// and moved, seen from a distance and a height. Whether the mouse is on it.
extern "C" int __stdcall FUN_005d6480(Mesh **meshes, const RECT *place, float distance,
                                      float angle, float slope, float x, float y, float z,
                                      float right, float down, int image)
{
    if (!meshes[0])
        return 1;
    g_kept_face_count = 0;
    g_texture_image_index = image << 12;
    DAT_009db3fc = g_view_index;
    DAT_009db3f8 = FUN_005fcc00();
    set_distance_follows_slope(0);
    choose_vertex_lighting(3);

    CameraRecord camera;
    DrawnView view;
    camera.level_index = -1;
    camera.height_at_once = 1;
    camera.set_view(16.0f, 16.0f, distance, angle, slope);
    view.set_place(place, 0);
    camera.scale = DAT_007501b8;
    g_camera_record.assign_called(camera);
    g_view_index = -1;
    g_depth_step = 1.0f / (distance * 10.0f);
    g_current_view = view;
    make_camera_matrix();

    // Its middle, slot 45, where the camera looks
    Position middle(0, 0, 0);
    meshes[0]->position_of_slot(0x2d, 0, &middle);
    if ((short)middle.x == -0x8000)
        middle.x = middle.y = 0;
    double cosine = cos(x), sine = sin(x);
    float middle_x = (short)middle.x;
    int middle_y = (short)middle.y;
    put_node((float)(right + 16.0f - middle_x * cosine * (1 / 256.0f)
                     + middle_y * sine * (1 / 256.0f)),
             (float)(down + 16.0f - sine * middle_x * (1 / 256.0f)
                     - middle_y * cosine * (1 / 256.0f)), 0.0f);
    g_node_direction = (int)(x * 40.7436981f) & 0xff;
    // As rotation has it, but for what's rounded to a float
    float cosine_kept = rounded(cosine);
    float tilt_sine = rounded(sin(-y)), tilt_cosine = rounded(cos(-y));
    double roll_sine = sin(z), roll_cosine = cos(z);
    double lower = -((double)tilt_sine * cosine_kept), along = tilt_sine * sine;
    g_node_to_map.rows[0][2] = -tilt_sine;
    g_node_to_map.rows[0][1] = -(tilt_cosine * cosine_kept);
    g_node_to_map.rows[0][0] = (float)(tilt_cosine * sine);
    g_node_to_map.rows[1][2] = (float)-(roll_sine * tilt_cosine);
    g_node_to_map.rows[2][2] = (float)(roll_cosine * tilt_cosine);
    g_node_to_map.rows[2][1] = (float)(roll_sine * sine + lower * roll_cosine);
    g_node_to_map.rows[1][1] = (float)(roll_cosine * sine - lower * roll_sine);
    g_node_to_map.rows[2][0] = (float)(roll_sine * cosine_kept + along * roll_cosine);
    g_node_to_map.rows[1][0] = (float)(roll_cosine * cosine_kept - along * roll_sine);

    int under_mouse = draw(meshes[0]);
    for (int i = 0; i < 4; i++) {
        if (!meshes[1 + i])
            continue;
        under_mouse |= draw_on(meshes[1 + i], meshes[0]->points_of_slots[i]);
        if (meshes[5 + i]) {
            under_mouse |= draw_on(meshes[5 + i], meshes[1 + i]->points_of_slots[0]);
            g_matrix_stack_size--;
        }
        pop_matrix();
    }
    return under_mouse;
}

// How far a place in the node is along one of the map's axes
static __forceinline float on_map(int axis, float x, float y, float z)
{
    return z * g_node_to_map.rows[2][axis] + y * g_node_to_map.rows[1][axis]
        + x * g_node_to_map.rows[0][axis] + g_node_to_map.rows[3][axis];
}

// Another, moved from the last and turned: whether the mouse is on it
extern "C" int __stdcall FUN_005d6d60(Mesh *mesh, float turn, float lean, float roll,
                                      float x, float y, float z)
{
    push_matrix();
    g_node_to_map.rows[3][0] = on_map(0, x, y, z);
    g_node_to_map.rows[3][1] = on_map(1, x, y, z);
    g_node_to_map.rows[3][2] = on_map(2, x, y, z);
    double direction = g_pi * 0.5f + turn;
    double cosine = cos(direction), sine = sin(direction);
    double tilt_sine = sin(-lean);
    Matrix matrix;
    // As rotation has it, but for what's rounded to a float
    float tilt_cosine = rounded(cos(-lean));
    float roll_sine = rounded(sin(roll)), roll_cosine = rounded(cos(roll));
    float lower = rounded(-(tilt_sine * cosine));
    double along = tilt_sine * sine;
    matrix.rows[0][2] = (float)-tilt_sine;
    matrix.rows[0][1] = (float)-(tilt_cosine * cosine);
    matrix.rows[0][0] = (float)(tilt_cosine * sine);
    matrix.rows[1][2] = -(roll_sine * tilt_cosine);
    matrix.rows[2][2] = roll_cosine * tilt_cosine;
    matrix.rows[2][1] = (float)(lower * roll_cosine + roll_sine * sine);
    matrix.rows[1][1] = (float)(roll_cosine * sine - lower * roll_sine);
    matrix.rows[2][0] = (float)(along * roll_cosine + roll_sine * cosine);
    matrix.rows[1][0] = (float)(roll_cosine * cosine - rounded(along) * roll_sine);
    no_translation(matrix);
    g_node_to_map.multiply(&matrix);
    int under_mouse = draw(mesh);
    pop_matrix();
    return under_mouse;
}

// The end of it: the faces kept are drawn, and the view there was is the
// current one again
extern "C" void __stdcall FUN_005d6f30(const RECT *)
{
    g_write_depth(0);
    g_draw_kept_faces(0);
    g_write_depth(1);
    Level *level = g_current_level;
    if (DAT_009db3fc >= 0)
        use_view(DAT_009db3fc);
    g_current_level = level;
    set_distance_follows_slope(DAT_009db3f8);
    choose_vertex_lighting(0);
}
