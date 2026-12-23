// The scene drawn: what its parts share. The matrices a point goes through to
// the screen, an object's put there; the objects gathered for a frame, and
// their shadows (src/objectsdraw.cpp, src/shadows.cpp, src/treedraw.cpp,
// src/meshdraw.cpp, src/screendraw.cpp).
#ifndef E2150_SCENE_H
#define E2150_SCENE_H

#include <windows.h>
#include <math.h>
#include "array.h"
#include "mesh.h"
#include "renderer.h"
#include "terrain.h"
#include "unit.h"

// The objects to draw this frame, in the order they're drawn in (vtable
// 0x73ad48)
class Class_0073ad48 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073ad48 *FUN_005d9d20(unsigned flags);  // the deleting destructor

    typedef Class_00730aec *Element;

    Class_00730aec **field_4;           // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};
extern "C" Class_0073ad48 DAT_009db430;
extern "C" Class_0073ad48 DAT_009db418;
extern "C" Class_0073ad48 DAT_009db400;

extern "C" Type_00608380 DAT_009dccd0;  // the node's to the map
extern "C" Type_00608380 DAT_009dc800;  // the map's to the camera
extern "C" float DAT_009dcd88;          // pixels to a tile at a depth of 1
extern "C" float DAT_009dcd1c;          // the middle of the screen
extern "C" float DAT_009dcd20;

extern "C" int DAT_009dcd80;            // the direction it faces, and 0x40
extern "C" int DAT_009dcd98;            // its barrel's angle
extern "C" int DAT_009dc880;            // the camera's direction,
extern "C" int DAT_009dc88c;            // how far it looks down, 256 a turn both,
extern "C" float DAT_009dc8bc;          // and how near depths can be to each other

// The sun, for the shadows
extern "C" int DAT_009db804;            // the direction it shines in, 256 a turn,
extern "C" float DAT_009db800;          // and how far a shadow goes for a height of 1
extern "C" int DAT_009db894;            // where it is, as the shadows' pictures are made by
extern "C" int DAT_009db8ec;            // the shadows are of a picture for testing

// A rotation from three angles' sines and cosines: how far it's tilted,
// where it faces, and how far it's rolled. down and along are -(tilt_sine *
// cosine) and tilt_sine * sine, rounded or not as the caller has them.
static __forceinline void rotation(Type_00608380 &matrix, double tilt_sine, float tilt_cosine,
                                   float sine, float cosine, float roll_sine, float roll_cosine,
                                   double down, double along)
{
    matrix.field_0[0][2] = (float)-tilt_sine;
    matrix.field_0[0][1] = -(tilt_cosine * cosine);
    matrix.field_0[0][0] = tilt_cosine * sine;
    matrix.field_0[1][2] = -(roll_sine * tilt_cosine);
    matrix.field_0[2][2] = roll_cosine * tilt_cosine;
    matrix.field_0[2][1] = (float)(roll_cosine * down + (double)roll_sine * sine);
    matrix.field_0[1][1] = (float)((double)roll_cosine * sine - roll_sine * down);
    matrix.field_0[2][0] = (float)(roll_cosine * along + (double)roll_sine * cosine);
    matrix.field_0[1][0] = (float)((double)roll_cosine * cosine - roll_sine * along);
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

// The matrices a node's was made from: how many are kept
extern "C" Type_00608380 DAT_009dc910[15];
extern "C" int DAT_009dcd7c;


static __forceinline void push_matrix()
{
    DAT_009dc910[DAT_009dcd7c++] = DAT_009dccd0;
}

static __forceinline void pop_matrix()
{
    DAT_009dccd0 = DAT_009dc910[--DAT_009dcd7c];
}

// A place in a node, on the map
#define TO_MAP(axis, x, y, z)                                                   \
    ((z) * DAT_009dccd0.field_0[2][axis] + (y) * DAT_009dccd0.field_0[1][axis]  \
     + (x) * DAT_009dccd0.field_0[0][axis] + DAT_009dccd0.field_0[3][axis])

// The node moved, in its own axes
static __forceinline void move(float x, float y, float z)
{
    DAT_009dccd0.field_0[3][0] = TO_MAP(0, x, y, z);
    DAT_009dccd0.field_0[3][1] = TO_MAP(1, x, y, z);
    DAT_009dccd0.field_0[3][2] = TO_MAP(2, x, y, z);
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

// The animations' frames an object is at
static __forceinline DWORD frames_of(const Class_00730aec *object)
{
    return ((((object->field_34[0] << 8) + object->field_34[1] << 8) + object->field_34[2]) << 8)
        + object->field_34[3];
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
    {                                                                           \
        double up = UP(DAT_009dc800.field_0[2][1] * (z) + DAT_009dc800.field_0[1][1] * (y) \
                       + DAT_009dc800.field_0[0][1] * (x) + DAT_009dc800.field_0[3][1]); \
        point.field_0[2] = rounded(DAT_009dc800.field_0[2][2] * (deep)          \
                                   + DAT_009dc800.field_0[1][2] * (y)           \
                                   + DAT_009dc800.field_0[0][2] * (x)           \
                                   + DAT_009dc800.field_0[3][2]);               \
        double scale = SCALE((double)DAT_009dcd88 / point.field_0[2]);          \
        point.field_0[0] = (float)((DAT_009dc800.field_0[1][0] * (y)            \
                                    + DAT_009dc800.field_0[0][0] * (x)          \
                                    + DAT_009dc800.field_0[3][0]) * scale + DAT_009dcd1c); \
        point.field_0[1] = (float)(scale * up + DAT_009dcd20);                  \
    }

#endif
