// What the files that draw the scene share (src/screendraw.cpp, src/bars.cpp,
// src/meshdraw.cpp): a texture's image held, and a node's rotation.
#ifndef SCENE_H
#define SCENE_H
#include "mesh.h"
#include "renderer.h"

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
    matrix.field_0[2][1] = (float)(roll_cosine * down + roll_sine * sine);
    matrix.field_0[1][1] = (float)(roll_cosine * sine - roll_sine * down);
    matrix.field_0[2][0] = (float)(roll_cosine * along + roll_sine * cosine);
    matrix.field_0[1][0] = (float)(roll_cosine * cosine - roll_sine * along);
}

#endif
