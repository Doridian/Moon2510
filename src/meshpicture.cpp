// The meshes in a button drawn (src/meshbutton.cpp): their light, a design's
// nine by a camera of their own, and one more by the matrix those left.
#include <windows.h>
#include <math.h>
#include "mesh.h"
#include "renderer.h"
#include "scene.h"
#include "terrain.h"
#include "view.h"

extern "C" Type_005fb9b0 DAT_009dc840;  // the current camera's record,
extern "C" Type_009dcd6c DAT_009dcd18;  // the current view's, copied
extern "C" int DAT_009dc90c;            // and which it is, below 0 for the interface's
extern "C" Class_0073a940 *DAT_00767abc;    // the current level

extern "C" Type_00617880 DAT_009dcff8;  // the light everywhere,
extern "C" Type_00617880 DAT_009dd028;  // the sun's light,
extern "C" Type_00617880 DAT_009dcfe8;  // and the light everywhere as it was

extern "C" DWORD DAT_009db8b4;          // the interface's tick, as frames
extern "C" int DAT_009db3fc;            // the view there was, and what 0x5fcc00 gave:
extern "C" int DAT_009db3f8;            // put back by the last of these
extern "C" const float DAT_0073d12c;    // pi
extern "C" const float DAT_007501b8;    // 4: the scale of the button's camera

extern "C" void __stdcall FUN_005fee20(int how);    // how the vertices are lit
extern "C" int FUN_005fcc00();          // whether the camera's distance and slope are kept together
extern "C" void __stdcall FUN_005fcc10(int set);
extern "C" void FUN_005fa4d0();         // the camera's matrix made again
extern "C" int __stdcall FUN_005fba90(int view);

static __forceinline void set_light(Type_00617880 &light, unsigned colour)
{
    light.field_0[0] = (colour & 0xff) * (1 / 256.0f);
    light.field_0[1] = (colour >> 8 & 0xff) * (1 / 256.0f);
    light.field_0[2] = (colour >> 16 & 0xff) * (1 / 256.0f);
}

// The light everywhere and the sun's, as colours, and the sun's direction
extern "C" void __stdcall FUN_005d6380(unsigned ambient, unsigned sun, float x, float y, float z)
{
    DAT_009dd048.field_0[0] = x;
    DAT_009dd048.field_0[1] = y;
    DAT_009dd048.field_0[2] = z;
    set_light(DAT_009dcff8, ambient);
    DAT_009dcfe8 = DAT_009dcff8;
    set_light(DAT_009dd028, sun);
}

// The mesh at the interface's tick, drawn: whether the mouse is on it
static __forceinline int draw(Class_0073ae94 *&mesh)
{
    mesh->field_18 = DAT_009db8b4;
    return mesh->FUN_00604410(0) != 0;
}

// What stands on a mesh's slot: put there, as the mesh faces
static __forceinline int draw_on(Class_0073ae94 *&mesh, const float *slot)
{
    push_matrix();
    put_at(slot);
    DAT_009dcd80 = 0x40;
    DAT_009dcd98 = 0;
    float sine = DAT_00a69d00[0x40], cosine = DAT_00a69900[0x40];
    rotation(DAT_009dccd0, DAT_00a69d00[0], DAT_00a69900[0], sine, cosine, DAT_00a69d00[0],
             DAT_00a69900[0], -((double)DAT_00a69d00[0] * cosine), (double)DAT_00a69d00[0] * sine);
    from_the_last();
    return draw(mesh);
}

// A design: its chassis (or 0 for none at all), four things on its first four
// slots, and one on the first slot of each of those; turned about x, y and z
// and moved, seen from a distance and a height. Whether the mouse is on it.
extern "C" int __stdcall FUN_005d6480(Class_0073ae94 **meshes, const RECT *place, float distance,
                                      float angle, float slope, float x, float y, float z,
                                      float right, float down, int image)
{
    if (!meshes[0])
        return 1;
    DAT_009dcdb8 = 0;
    DAT_009dd094 = image << 12;
    DAT_009db3fc = DAT_009dc90c;
    DAT_009db3f8 = FUN_005fcc00();
    FUN_005fcc10(0);
    FUN_005fee20(3);

    Type_005fb9b0 camera;
    Type_009dcd6c view;
    camera.field_88 = -1;
    camera.field_c8 = 1;
    camera.FUN_005fa7b0(16.0f, 16.0f, distance, angle, slope);
    view.FUN_005fb820(place, 0);
    camera.field_58 = DAT_007501b8;
    DAT_009dc840.FUN_005d6b70(camera);
    DAT_009dc90c = -1;
    DAT_009dc8bc = 1.0f / (distance * 10.0f);
    DAT_009dcd18 = view;
    FUN_005fa4d0();

    // Its middle, slot 45, where the camera looks
    Type_004127b0 middle(0, 0, 0);
    meshes[0]->FUN_005f0030(0x2d, 0, &middle);
    if ((short)middle.field_0 == -0x8000)
        middle.field_0 = middle.field_2 = 0;
    double cosine = cos(x), sine = sin(x);
    float middle_x = (short)middle.field_0;
    int middle_y = (short)middle.field_2;
    put_node((float)(right + 16.0f - middle_x * cosine * (1 / 256.0f)
                     + middle_y * sine * (1 / 256.0f)),
             (float)(down + 16.0f - sine * middle_x * (1 / 256.0f)
                     - middle_y * cosine * (1 / 256.0f)), 0.0f);
    DAT_009dcd80 = (int)(x * 40.7436981f) & 0xff;
    // As rotation has it, but for what's rounded to a float
    float cosine_kept = rounded(cosine);
    float tilt_sine = rounded(sin(-y)), tilt_cosine = rounded(cos(-y));
    double roll_sine = sin(z), roll_cosine = cos(z);
    double lower = -((double)tilt_sine * cosine_kept), along = tilt_sine * sine;
    DAT_009dccd0.field_0[0][2] = -tilt_sine;
    DAT_009dccd0.field_0[0][1] = -(tilt_cosine * cosine_kept);
    DAT_009dccd0.field_0[0][0] = (float)(tilt_cosine * sine);
    DAT_009dccd0.field_0[1][2] = (float)-(roll_sine * tilt_cosine);
    DAT_009dccd0.field_0[2][2] = (float)(roll_cosine * tilt_cosine);
    DAT_009dccd0.field_0[2][1] = (float)(roll_sine * sine + lower * roll_cosine);
    DAT_009dccd0.field_0[1][1] = (float)(roll_cosine * sine - lower * roll_sine);
    DAT_009dccd0.field_0[2][0] = (float)(roll_sine * cosine_kept + along * roll_cosine);
    DAT_009dccd0.field_0[1][0] = (float)(roll_cosine * cosine_kept - along * roll_sine);

    int under_mouse = draw(meshes[0]);
    for (int i = 0; i < 4; i++) {
        if (!meshes[1 + i])
            continue;
        under_mouse |= draw_on(meshes[1 + i], meshes[0]->field_1c[i]);
        if (meshes[5 + i]) {
            under_mouse |= draw_on(meshes[5 + i], meshes[1 + i]->field_1c[0]);
            DAT_009dcd7c--;
        }
        pop_matrix();
    }
    return under_mouse;
}

// How far a place in the node is along one of the map's axes
static __forceinline float on_map(int axis, float x, float y, float z)
{
    return z * DAT_009dccd0.field_0[2][axis] + y * DAT_009dccd0.field_0[1][axis]
        + x * DAT_009dccd0.field_0[0][axis] + DAT_009dccd0.field_0[3][axis];
}

// Another, moved from the last and turned: whether the mouse is on it
extern "C" int __stdcall FUN_005d6d60(Class_0073ae94 *mesh, float turn, float lean, float roll,
                                      float x, float y, float z)
{
    push_matrix();
    DAT_009dccd0.field_0[3][0] = on_map(0, x, y, z);
    DAT_009dccd0.field_0[3][1] = on_map(1, x, y, z);
    DAT_009dccd0.field_0[3][2] = on_map(2, x, y, z);
    double direction = DAT_0073d12c * 0.5f + turn;
    double cosine = cos(direction), sine = sin(direction);
    double tilt_sine = sin(-lean);
    Type_00608380 matrix;
    // As rotation has it, but for what's rounded to a float
    float tilt_cosine = rounded(cos(-lean));
    float roll_sine = rounded(sin(roll)), roll_cosine = rounded(cos(roll));
    float lower = rounded(-(tilt_sine * cosine));
    double along = tilt_sine * sine;
    matrix.field_0[0][2] = (float)-tilt_sine;
    matrix.field_0[0][1] = (float)-(tilt_cosine * cosine);
    matrix.field_0[0][0] = (float)(tilt_cosine * sine);
    matrix.field_0[1][2] = -(roll_sine * tilt_cosine);
    matrix.field_0[2][2] = roll_cosine * tilt_cosine;
    matrix.field_0[2][1] = (float)(lower * roll_cosine + roll_sine * sine);
    matrix.field_0[1][1] = (float)(roll_cosine * sine - lower * roll_sine);
    matrix.field_0[2][0] = (float)(along * roll_cosine + roll_sine * cosine);
    matrix.field_0[1][0] = (float)(roll_cosine * cosine - rounded(along) * roll_sine);
    no_translation(matrix);
    DAT_009dccd0.FUN_005ee050(&matrix);
    int under_mouse = draw(mesh);
    pop_matrix();
    return under_mouse;
}

// The end of it: the faces kept are drawn, and the view there was is the
// current one again
extern "C" void __stdcall FUN_005d6f30(const RECT *)
{
    DAT_009dd110(0);
    DAT_009dd070(0);
    DAT_009dd110(1);
    Class_0073a940 *level = DAT_00767abc;
    if (DAT_009db3fc >= 0)
        FUN_005fba90(DAT_009db3fc);
    DAT_00767abc = level;
    FUN_005fcc10(DAT_009db3f8);
    FUN_005fee20(0);
}
