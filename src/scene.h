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

// The objects to draw this frame, in the order they're drawn in (vtable
// 0x73ad48)
class Class_0073ad48 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073ad48 *FUN_005d9d20(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_006c5cd0(int size, int grow, int release);     // MFC's SetSize

    // MFC's Add
    __forceinline void add(Class_00730aec *object)
    {
        int index = field_8;
        if (index >= field_8)
            FUN_006c5cd0(index + 1, -1, 1);
        field_4[index] = object;
    }

    typedef Class_00730aec *Element;

    Class_00730aec **field_4;           // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};
extern "C" Class_0073ad48 DAT_009db430; // the meshes, the nearest first,
extern "C" Class_0073ad48 DAT_009db418; // the trees,
extern "C" Class_0073ad48 DAT_009db400; // and those of three kinds (0x5d36b0)

// qsort's: which is further from the camera
extern "C" int FUN_005d36d0(const void *a, const void *b);

// --- the parts, in their order -----------------------------------------------------------

extern "C" void FUN_005cff70();         // the light by the day's time
// The objects in sight gathered: all, or what the player sees; the surface's
// (0) or a tunnel's
extern "C" void __stdcall FUN_005d3020(int all, int layer);
// The meshes drawn. object: what's under the mouse, held
extern "C" void __stdcall FUN_005d41e0(Class_00730aec **object);
extern "C" void FUN_005d5690();
extern "C" void FUN_005d6050();
extern "C" void FUN_005d38d0();
extern "C" void __stdcall FUN_005d6220(Class_00730aec *object);
extern "C" void FUN_005d7ed0();

// --- the light ---------------------------------------------------------------------------

// A day's, in six parts of it (0x5cff70), and what each part has
#define PARTS 6
extern "C" float DAT_009db4e0[PARTS][3];
extern "C" float DAT_009db498[PARTS][3];
extern "C" float DAT_009db740[PARTS][3];    // the light everywhere,
extern "C" float DAT_009db6f8[PARTS][3];    // the sun's,
extern "C" float DAT_009db528[PARTS][3];    // the fog's colour,
extern "C" float DAT_009db450[PARTS][3];    // and where the sun is
extern "C" float DAT_009db698[PARTS][4];    // the rain's and the snow's colours
extern "C" float DAT_009db638[PARTS][4];    // (src/rainsnow.cpp)
extern "C" float DAT_009db5d8[PARTS][4];
extern "C" float DAT_009db578[PARTS][4];
extern "C" float DAT_009db7c0[PARTS];       // the fog's three numbers (src/terrain.cpp)
extern "C" float DAT_009db7a8[PARTS];
extern "C" float DAT_009db790[PARTS];

// Now
extern "C" float DAT_009db7f0[3];       // the fog's colour
extern "C" Type_00617880 DAT_009dcff8;  // the light everywhere, as an object takes it,
extern "C" Type_00617880 DAT_009dcfe8;  // and as it was before that
extern "C" int DAT_007501a8;            // how high the sun goes, 256 to a turn

// The sun, for the shadows
extern "C" int DAT_009db804;            // the direction it shines in, 256 a turn,
extern "C" float DAT_009db800;          // and how far a shadow goes for a height of 1
extern "C" int DAT_009db894;            // where it is, as the shadows' pictures are made by
extern "C" int DAT_009db8ec;            // the shadows are of a picture for testing

// An image of a texture, by its number (Class_0073ae70::image), held while
// its pixels are used
struct HeldImage {
    __forceinline HeldImage(Class_0073ae70 *texture, unsigned number)
        : held(texture), index(texture->image(number))
    {
        held->field_8++;
        pixels = held->field_1c.field_4[index].field_2c;
    }
    __forceinline ~HeldImage()
    {
        if (--held->field_8 == 0)
            held->field_1c.field_4[index].FUN_0061aaf0();
    }

    Class_0073ae70 *held;
    int index;
    DWORD *pixels;
};

#define NEAREST 0.0005f                 // over everything on the screen

// --- the view ----------------------------------------------------------------------------

extern "C" int DAT_009db8d0;            // the mouse is in the view that's drawn
extern "C" int DAT_009db570;            // what's under it is looked for

// The record of the current view's camera
__forceinline Type_005fb9b0 &view_camera()
{
    return DAT_009dc7e0.field_4[DAT_009dcd6c[DAT_009dc90c].field_30];
}

// --- the node's matrix -------------------------------------------------------------------

// The matrices a node's was made from: how many are kept
extern "C" Type_00608380 DAT_009dc910[15];
extern "C" int DAT_009dcd7c;
extern "C" Type_00608380 DAT_009dccd0;  // the node's to the map
extern "C" Type_00608380 DAT_009dc800;  // the map's to the camera
extern "C" float DAT_009dcd88;          // pixels to a tile at a depth of 1
extern "C" float DAT_009dcd1c;          // the middle of the screen
extern "C" float DAT_009dcd20;

extern "C" int DAT_009dcd80;            // the direction it faces, and 0x40
extern "C" int DAT_009dcd98;            // its barrel's angle
extern "C" int DAT_009dcd9c;            // what a unit's slot 41 gives: another angle
extern "C" int DAT_009dd098;            // an image drawn over all that has one's place, or 0
extern "C" int DAT_009dc880;            // the camera's direction,
extern "C" int DAT_009dc88c;            // how far it looks down, 256 a turn both,
extern "C" float DAT_009dc8bc;          // and how near depths can be to each other

static __forceinline void push_matrix()
{
    DAT_009dc910[DAT_009dcd7c++] = DAT_009dccd0;
}

static __forceinline void pop_matrix()
{
    DAT_009dccd0 = DAT_009dc910[--DAT_009dcd7c];
}

// A rotation from three angles' sines and cosines: how far it's tilted,
// where it faces, and how far it's rolled. down and along are -(tilt_sine *
// cosine) and tilt_sine * sine, rounded or not as the caller has them.
static __forceinline void rotation(Type_00608380 &matrix, double tilt_sine, float tilt_cosine,
                                   float sine, float cosine, float roll_sine, float roll_cosine,
                                   double down, double along, double along_again)
{
    matrix.field_0[0][2] = (float)-tilt_sine;
    matrix.field_0[0][1] = -(tilt_cosine * cosine);
    matrix.field_0[0][0] = tilt_cosine * sine;
    matrix.field_0[1][2] = -(roll_sine * tilt_cosine);
    matrix.field_0[2][2] = roll_cosine * tilt_cosine;
    matrix.field_0[2][1] = (float)(roll_cosine * down + (double)roll_sine * sine);
    matrix.field_0[1][1] = (float)((double)roll_cosine * sine - roll_sine * down);
    matrix.field_0[2][0] = (float)(roll_cosine * along + (double)roll_sine * cosine);
    matrix.field_0[1][0] = (float)((double)roll_cosine * cosine - roll_sine * along_again);
}

static __forceinline void rotation(Type_00608380 &matrix, double tilt_sine, float tilt_cosine,
                                   float sine, float cosine, float roll_sine, float roll_cosine,
                                   double down, double along)
{
    rotation(matrix, tilt_sine, tilt_cosine, sine, cosine, roll_sine, roll_cosine, down, along, along);
}

static __forceinline void no_translation(Type_00608380 &matrix)
{
    matrix.field_0[3][0] = 0.0f;
    matrix.field_0[3][1] = 0.0f;
    matrix.field_0[3][2] = 0.0f;
}

#define PI 3.14159f

// The node turned to face the camera
static __forceinline void face_camera()
{
    double direction = (DAT_009dc880 - DAT_009dcd80) * (PI / 128) - PI / 2;
    double tilt = -(PI / 2 - DAT_009dc88c * (PI / 128));
    double roll = 0.0;
    float cosine = rounded(cos(direction));
    float sine = rounded(sin(direction));
    double tilt_sine = sin(tilt);
    Type_00608380 matrix;
    rotation(matrix, tilt_sine, rounded(cos(tilt)), sine, cosine, (float)sin(roll),
             (float)cos(roll), rounded(-(tilt_sine * cosine)), tilt_sine * sine);
    no_translation(matrix);
    DAT_009dccd0.FUN_005ee050(&matrix);
}

// The animations' frames an object is at
static __forceinline DWORD frames_of(const Class_00730aec *object)
{
    return ((((((DWORD)object->field_34[0] << 8) + object->field_34[1]) << 8) + object->field_34[2]) << 8)
        + object->field_34[3];
}

// The node made a part's: put at a place in the one kept last, and turned as
// the part is
static __forceinline void turn_to(const Class_00730aec *part)
{
    DAT_009dcd80 = (BYTE)(part->field_2a + 0x40);
    DAT_009dcd98 = 0;
    // From the tables, 256 a turn
    float sine = DAT_00a69d00[DAT_009dcd80], cosine = DAT_00a69900[DAT_009dcd80];
    rotation(DAT_009dccd0, DAT_00a69d00[0], DAT_00a69900[0], sine, cosine, DAT_00a69d00[0],
             DAT_00a69900[0], -((double)DAT_00a69d00[0] * cosine), (double)DAT_00a69d00[0] * sine);
}

static __forceinline void from_the_last()
{
    Type_00608380 matrix = DAT_009dc910[DAT_009dcd7c - 1];
    matrix.FUN_005ee050(&DAT_009dccd0);
    DAT_009dccd0 = matrix;
}

static __forceinline void put_at(const float *place)
{
    DAT_009dccd0.field_0[3][0] = place[0];
    DAT_009dccd0.field_0[3][1] = place[1];
    DAT_009dccd0.field_0[3][2] = place[2];
    DAT_009dccd0.field_0[3][3] = 1.0f;
}

// Where the node is on the map, in tiles
static __forceinline void put_node(float x, float y, float z)
{
    DAT_009dccd0.field_0[3][0] = x;
    DAT_009dccd0.field_0[3][1] = y;
    DAT_009dccd0.field_0[3][2] = z;
    DAT_009dccd0.field_0[3][3] = 1.0f;
}

// The node turned: where it faces, how far it's tilted and rolled
static __forceinline void turn_node(int direction, int tilt, int roll)
{
    DAT_009dcd80 = direction;
    DAT_009dcd98 = 0;
    float cosine = DAT_00a69900[direction], sine = DAT_00a69d00[direction];
    float tilt_sine = DAT_00a69d00[tilt], tilt_cosine = DAT_00a69900[tilt];
    float roll_sine = DAT_00a69d00[roll], roll_cosine = DAT_00a69900[roll];
    rotation(DAT_009dccd0, tilt_sine, tilt_cosine, sine, cosine, roll_sine, roll_cosine,
             -((double)tilt_sine * cosine), (double)tilt_sine * sine);
}

// The node made an object's, its height given
static __forceinline void place_object(const Class_00730aec *object, int height)
{
    float z = height * (1 / 256.0f);
    float y = object->field_24.field_2 * (1 / 256.0f);
    float x = object->field_24.field_0 * (1 / 256.0f);
    put_node(x, y, z);
    turn_node(object->field_2a, -object->field_2b & 0xff, object->field_2c);
}

// Its height, without the layer it's in
static __forceinline int height_of(const Class_00730aec *object)
{
    return object->field_24.field_4 & 0x1fff;
}

// A place on the map, on the screen: in pixels, and how deep. The three are
// doubles; which of what's between is rounded to a float goes by UP and SCALE,
// rounded or double, and deep is z as the depth is made from it.
#define ON_SCREEN(point, x, y, z, deep, UP, SCALE)                              \
    ON_SCREEN_IN(point, 1, y, 0, x, z, deep, UP, SCALE)
// The two that are added to z's, each with its row, in this order
#define ON_SCREEN_IN(point, first, a, second, b, z, deep, UP, SCALE)            \
    {                                                                           \
        double up = UP(added(DAT_009dc800.field_0[2][1] * (z),                  \
                             DAT_009dc800.field_0[first][1] * (a),              \
                             DAT_009dc800.field_0[second][1] * (b), DAT_009dc800.field_0[3][1]));\
        point.field_0[2] = rounded(added(DAT_009dc800.field_0[2][2] * (deep),   \
                                         DAT_009dc800.field_0[first][2] * (a),  \
                                         DAT_009dc800.field_0[second][2] * (b), \
                                         DAT_009dc800.field_0[3][2]));          \
        double scale = SCALE((double)DAT_009dcd88 / point.field_0[2]);          \
        point.field_0[0] = (float)((DAT_009dc800.field_0[first][0] * (a)        \
                                    + DAT_009dc800.field_0[second][0] * (b)     \
                                    + DAT_009dc800.field_0[3][0]) * scale + DAT_009dcd1c); \
        point.field_0[1] = (float)(scale * up + DAT_009dcd20);                  \
    }

#endif
