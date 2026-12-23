// A tree's text source read (docs/FORMATS.md, "Trees"): a block of lines, a
// word and its values each.
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "array.h"
#include "mesh.h"
#include "meshtext.h"
#include "stream.h"

extern "C" HINSTANCE DAT_00a6a104;     // the strings' module

// The effect the line's word is, after Type: by name, the most common first as the original asks
static __forceinline int effect_here()
{
    if (!_stricmp(DAT_009dc4d8 + 5, "Laser"))
        return 6;
    if (!_stricmp(DAT_009dc4d8 + 5, "Lighting"))
        return 12;
    if (!_stricmp(DAT_009dc4d8 + 5, "ElectricalCannon"))
        return 11;
    if (!_stricmp(DAT_009dc4d8 + 5, "LaserWall"))
        return 7;
    if (!_stricmp(DAT_009dc4d8 + 5, "Explosion"))
        return 1;
    if (!_stricmp(DAT_009dc4d8 + 5, "FlatExplosion"))
        return 5;
    if (!_stricmp(DAT_009dc4d8 + 5, "ScaleableObject"))
        return 3;
    if (!_stricmp(DAT_009dc4d8 + 5, "MappedExplosion"))
        return 4;
    if (!_stricmp(DAT_009dc4d8 + 5, "Shockwave"))
        return 8;
    if (!_stricmp(DAT_009dc4d8 + 5, "Track"))
        return 2;
    if (!_stricmp(DAT_009dc4d8 + 5, "line"))
        return 9;
    if (!_stricmp(DAT_009dc4d8 + 5, "Sphere"))
        return 10;
    if (!_stricmp(DAT_009dc4d8 + 5, "Smoke"))
        return 13;
    if (!_stricmp(DAT_009dc4d8 + 5, "Kilwater"))
        return 14;
    return 0;
}

// Whether the line starts with a word, and what's after it and the space
#define IS(word) !_strnicmp(DAT_009dc4d8, word, sizeof(word) - 1)
#define AFTER(word) (DAT_009dc4d8 + sizeof(word))

// As it is where the source says nothing
static __forceinline void set_defaults(Class_0073acf0 *tree)
{
    tree->field_370 = 0;
    tree->field_374 = 0;
    tree->field_3c0 = 0;
    tree->field_3b4 = tree->field_3b8 = 0.25f;
    tree->field_394[1] = tree->field_394[2] = 0.25f;
    tree->field_394[0] = tree->field_394[3] = -0.25f;
    tree->field_3a4[0] = tree->field_394[0];
    tree->field_3a4[1] = tree->field_394[1];
    tree->field_3a4[2] = tree->field_394[2];
    tree->field_3a4[3] = tree->field_394[3];
    tree->field_3d0[0] = tree->field_3d0[1] = tree->field_3d0[2] = 1.0f;
    tree->field_3c4[0] = tree->field_3c4[1] = tree->field_3c4[2] = 0.0f;
    tree->field_3dc = 1.0f;
    tree->field_3e0 = 0;
    tree->field_3f4[0] = tree->field_3f4[1] = tree->field_3f4[2] = 0.0f;
    tree->field_400[0] = tree->field_400[1] = tree->field_400[2] = 0.0f;
    tree->field_3e4 = 1.0f;
    tree->field_3e8 = 1.0f;
}

// A square that wide about the middle
static __forceinline void set_width(float *size, float half)
{
    size[0] = -half;
    size[1] = half;
    size[2] = half;
    size[3] = -half;
}

int Class_0073acf0::FUN_005c8610(Class_0073d078 *stream)
{
    if (_stricmp(DAT_009dc4d8, "Dynamic"))
        return 0;
    if (!FUN_005ef9a0(stream))
        return 0;
    if (_stricmp(DAT_009dc4d8, "{"))
        return 0;
    do
        FUN_005ef9a0(stream);
    while (_stricmp(DAT_009dc4d8, "}"));
    FUN_005ef9a0(stream);
    if (IS("Materials"))
        return 0;
    if (IS("Object") && !FUN_005c8710(stream))
        return 0;
    return 1;
}

int Class_0073acf0::FUN_005c8710(Class_0073d078 *stream)
{
    set_defaults(this);
    if (!IS("Object"))
        return 1;
    field_8.assign(AFTER("Object"));
    FUN_005ef9a0(stream);
    if (_stricmp(DAT_009dc4d8, "{"))
        return 0;
    for (;;) {
        FUN_005ef9a0(stream);
        if (IS("Type")) {
            int effect = effect_here();
            if (!effect)
                return 0;
            field_370 = effect;
        } else if (IS("Mesh")) {
            field_410.assign(AFTER("Mesh"));
        } else if (IS("Alpha")) {
            int alpha = 0;
            if (sscanf(AFTER("Alpha"), "%f,%f,%d", &field_3e8, &field_3e4, &alpha) == 3)
                field_3e0 = alpha;
            else if (sscanf(AFTER("Alpha"), "%f,%f", &field_3e8, &field_3e4) != 2)
                return 0;
        } else if (IS("Scale")) {
            if (sscanf(AFTER("Scale"), "%f,%f", &field_3f0, &field_3ec) != 2)
                return 0;
        } else if (IS("LightType")) {
            if (!_stricmp(AFTER("LightType"), "Const"))
                field_374 = 0;
            else if (!_stricmp(AFTER("LightType"), "Pyramid"))
                field_374 = 1;
            else if (!_stricmp(AFTER("LightType"), "Trapezium"))
                field_374 = 2;
            else if (!_stricmp(AFTER("LightType"), "Random"))
                field_374 = 3;
        } else if (IS("Frames")) {
            int last;
            if (sscanf(AFTER("Frames"), "%d,%d,%d,%d,%d", &field_378, &last, &field_388, &field_380,
                       &field_384) != 5)
                return 0;
            field_37c = last - field_378 + 1;
            field_38c = 1.0f / field_380;
            field_390 = 1.0f / field_384;
        } else if (IS("Width2")) {
            float width;
            if (sscanf(AFTER("Width2"), "%f", &width) != 1)
                return 0;
            set_width(field_3a4, width * 0.5f);
        } else if (IS("Width")) {
            float width;
            if (sscanf(AFTER("Width"), "%f", &width) != 1)
                return 0;
            float half = width * 0.5f;
            set_width(field_394, half);
            set_width(field_3a4, half);
            field_3b8 = half;
            field_3b4 = half;
        } else if (IS("Size2")) {
            float x0, y0, x1, y1;
            if (sscanf(AFTER("Size2"), "%f,%f,%f,%f", &x0, &y0, &x1, &y1) != 4)
                return 0;
            field_3a4[0] = x0;
            field_3a4[1] = y0;
            field_3a4[2] = x1;
            field_3a4[3] = y1;
        } else if (IS("Size")) {
            float x0, y0, x1, y1, fifth;
            if (sscanf(AFTER("Size"), "%f,%f,%f,%f,%f", &x0, &y0, &x1, &y1, &fifth) != 5)
                return 0;
            field_394[0] = x0;
            field_394[1] = y0;
            field_394[2] = x1;
            field_394[3] = y1;
            field_3a4[0] = field_394[0];
            field_3a4[1] = field_394[1];
            field_3a4[2] = field_394[2];
            field_3a4[3] = field_394[3];
            field_3b4 = fifth;
            field_3b8 = (x1 - x0) * 0.5f;
        } else if (IS("Light")) {
            float red, green, blue, bright;
            if (sscanf(AFTER("Light"), "%f,%f,%f,%f", &red, &green, &blue, &bright) != 4)
                return 0;
            field_3c4[0] = red * bright;
            field_3c4[1] = green * bright;
            field_3c4[2] = blue * bright;
        } else if (IS("Color")) {
            float red, green, blue;
            if (sscanf(AFTER("Color"), "%f,%f,%f,%f", &red, &green, &blue, &field_3dc) != 4)
                return 0;
            field_3d0[0] = red;
            field_3d0[1] = green;
            field_3d0[2] = blue;
        } else if (IS("Additive")) {
            field_3c0 = atoi(AFTER("Additive"));
        } else if (IS("Position2")) {
            float x, y, z;
            sscanf(AFTER("Position2"), "%f,%f,%f", &x, &y, &z);
            field_400[0] = x;
            field_400[1] = -y;
            field_400[2] = z;
        } else if (IS("Position")) {
            float x, y, z;
            sscanf(AFTER("Position"), "%f,%f,%f", &x, &y, &z);
            field_3f4[0] = x;
            field_3f4[1] = -y;
            field_3f4[2] = z;
            field_400[0] = x;
            field_400[1] = -y;
            field_400[2] = z;
        } else if (IS("Object")) {
            Class_0073acf0 *child = (Class_0073acf0 *)FUN_006f32e0(sizeof(Class_0073acf0));
            if (child)
                child = child->FUN_005c28c0();
            int index = field_418.field_8;
            array_set_size(&field_418, index + 1);
            field_418.field_4[index] = child;
            child->FUN_005c8710(stream);
        } else if (IS("Texture")) {
            char text[256];
            unsigned length = LoadStringA(DAT_00a6a104, 0x1000, text, 255);
            Type_006fe590 directory;
            directory.make(text, length);
            char name[MAX_PATH];
            sprintf(name, "%s\\%s", directory.chars(), AFTER("Texture"));
            directory.destroy();
            Class_0073ae70 *texture = FUN_005ece90(name);
            Class_0073ae70 *old = field_414;
            field_414 = texture;
            if (texture)
                texture->field_4++;
            if (old)
                old->FUN_005ed2c0();
            if (texture)
                texture->FUN_005ed2c0();
        } else {
            if (_stricmp(DAT_009dc4d8, "}"))
                return 0;
            return !_stricmp(DAT_009dc4d8, "}");
        }
    }
}
