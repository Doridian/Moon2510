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

extern "C" HINSTANCE g_instance;       // the strings' module

// The effect the line's word is, after Type: by name, the most common first as the original asks
static __forceinline int effect_here()
{
    if (!_stricmp(g_mesh_line + 5, "Laser"))
        return 6;
    if (!_stricmp(g_mesh_line + 5, "Lighting"))
        return 12;
    if (!_stricmp(g_mesh_line + 5, "ElectricalCannon"))
        return 11;
    if (!_stricmp(g_mesh_line + 5, "LaserWall"))
        return 7;
    if (!_stricmp(g_mesh_line + 5, "Explosion"))
        return 1;
    if (!_stricmp(g_mesh_line + 5, "FlatExplosion"))
        return 5;
    if (!_stricmp(g_mesh_line + 5, "ScaleableObject"))
        return 3;
    if (!_stricmp(g_mesh_line + 5, "MappedExplosion"))
        return 4;
    if (!_stricmp(g_mesh_line + 5, "Shockwave"))
        return 8;
    if (!_stricmp(g_mesh_line + 5, "Track"))
        return 2;
    if (!_stricmp(g_mesh_line + 5, "line"))
        return 9;
    if (!_stricmp(g_mesh_line + 5, "Sphere"))
        return 10;
    if (!_stricmp(g_mesh_line + 5, "Smoke"))
        return 13;
    if (!_stricmp(g_mesh_line + 5, "Kilwater"))
        return 14;
    return 0;
}

// Whether the line starts with a word, and what's after it and the space
#define IS(word) !_strnicmp(g_mesh_line, word, sizeof(word) - 1)
#define AFTER(word) (g_mesh_line + sizeof(word))

// As it is where the source says nothing
static __forceinline void set_defaults(TreeMesh *tree)
{
    tree->effect = 0;
    tree->light_type = 0;
    tree->additive = 0;
    tree->size_extra = tree->half_width = 0.25f;
    tree->size[1] = tree->size[2] = 0.25f;
    tree->size[0] = tree->size[3] = -0.25f;
    tree->size2[0] = tree->size[0];
    tree->size2[1] = tree->size[1];
    tree->size2[2] = tree->size[2];
    tree->size2[3] = tree->size[3];
    tree->colour[0] = tree->colour[1] = tree->colour[2] = 1.0f;
    tree->light[0] = tree->light[1] = tree->light[2] = 0.0f;
    tree->colour_scale = 1.0f;
    tree->alpha_by_ticks = 0;
    tree->position[0] = tree->position[1] = tree->position[2] = 0.0f;
    tree->position2[0] = tree->position2[1] = tree->position2[2] = 0.0f;
    tree->alpha2 = 1.0f;
    tree->alpha = 1.0f;
}

// A square that wide about the middle
static __forceinline void set_width(float *size, float half)
{
    size[0] = -half;
    size[1] = half;
    size[2] = half;
    size[3] = -half;
}

int TreeMesh::FUN_005c8610(Stream *stream)
{
    if (_stricmp(g_mesh_line, "Dynamic"))
        return 0;
    if (!read_mesh_line(stream))
        return 0;
    if (_stricmp(g_mesh_line, "{"))
        return 0;
    do
        read_mesh_line(stream);
    while (_stricmp(g_mesh_line, "}"));
    read_mesh_line(stream);
    if (IS("Materials"))
        return 0;
    if (IS("Object") && !FUN_005c8710(stream))
        return 0;
    return 1;
}

int TreeMesh::FUN_005c8710(Stream *stream)
{
    set_defaults(this);
    if (!IS("Object"))
        return 1;
    name.assign(AFTER("Object"));
    read_mesh_line(stream);
    if (_stricmp(g_mesh_line, "{"))
        return 0;
    for (;;) {
        read_mesh_line(stream);
        if (IS("Type")) {
            int effect = effect_here();
            if (!effect)
                return 0;
            this->effect = effect;
        } else if (IS("Mesh")) {
            mesh_name.assign(AFTER("Mesh"));
        } else if (IS("Alpha")) {
            int alpha = 0;
            if (sscanf(AFTER("Alpha"), "%f,%f,%d", &this->alpha, &alpha2, &alpha) == 3)
                alpha_by_ticks = alpha;
            else if (sscanf(AFTER("Alpha"), "%f,%f", &this->alpha, &alpha2) != 2)
                return 0;
        } else if (IS("Scale")) {
            if (sscanf(AFTER("Scale"), "%f,%f", &scale, &scale2) != 2)
                return 0;
        } else if (IS("LightType")) {
            if (!_stricmp(AFTER("LightType"), "Const"))
                light_type = 0;
            else if (!_stricmp(AFTER("LightType"), "Pyramid"))
                light_type = 1;
            else if (!_stricmp(AFTER("LightType"), "Trapezium"))
                light_type = 2;
            else if (!_stricmp(AFTER("LightType"), "Random"))
                light_type = 3;
        } else if (IS("Frames")) {
            int last;
            if (sscanf(AFTER("Frames"), "%d,%d,%d,%d,%d", &first_frame, &last, &ticks_per_frame, &columns,
                       &rows) != 5)
                return 0;
            frame_count = last - first_frame + 1;
            column_width = 1.0f / columns;
            row_height = 1.0f / rows;
        } else if (IS("Width2")) {
            float width;
            if (sscanf(AFTER("Width2"), "%f", &width) != 1)
                return 0;
            set_width(size2, width * 0.5f);
        } else if (IS("Width")) {
            float width;
            if (sscanf(AFTER("Width"), "%f", &width) != 1)
                return 0;
            float half = width * 0.5f;
            set_width(size, half);
            set_width(size2, half);
            half_width = half;
            size_extra = half;
        } else if (IS("Size2")) {
            float x0, y0, x1, y1;
            if (sscanf(AFTER("Size2"), "%f,%f,%f,%f", &x0, &y0, &x1, &y1) != 4)
                return 0;
            size2[0] = x0;
            size2[1] = y0;
            size2[2] = x1;
            size2[3] = y1;
        } else if (IS("Size")) {
            float x0, y0, x1, y1, fifth;
            if (sscanf(AFTER("Size"), "%f,%f,%f,%f,%f", &x0, &y0, &x1, &y1, &fifth) != 5)
                return 0;
            size[0] = x0;
            size[1] = y0;
            size[2] = x1;
            size[3] = y1;
            size2[0] = size[0];
            size2[1] = size[1];
            size2[2] = size[2];
            size2[3] = size[3];
            size_extra = fifth;
            half_width = (x1 - x0) * 0.5f;
        } else if (IS("Light")) {
            float red, green, blue, bright;
            if (sscanf(AFTER("Light"), "%f,%f,%f,%f", &red, &green, &blue, &bright) != 4)
                return 0;
            light[0] = red * bright;
            light[1] = green * bright;
            light[2] = blue * bright;
        } else if (IS("Color")) {
            float red, green, blue;
            if (sscanf(AFTER("Color"), "%f,%f,%f,%f", &red, &green, &blue, &colour_scale) != 4)
                return 0;
            colour[0] = red;
            colour[1] = green;
            colour[2] = blue;
        } else if (IS("Additive")) {
            additive = atoi(AFTER("Additive"));
        } else if (IS("Position2")) {
            float x, y, z;
            sscanf(AFTER("Position2"), "%f,%f,%f", &x, &y, &z);
            position2[0] = x;
            position2[1] = -y;
            position2[2] = z;
        } else if (IS("Position")) {
            float x, y, z;
            sscanf(AFTER("Position"), "%f,%f,%f", &x, &y, &z);
            position[0] = x;
            position[1] = -y;
            position[2] = z;
            position2[0] = x;
            position2[1] = -y;
            position2[2] = z;
        } else if (IS("Object")) {
            TreeMesh *child = (TreeMesh *)allocate_cleared(sizeof(TreeMesh));
            if (child)
                child = child->construct();
            int index = children.count;
            array_set_size(&children, index + 1);
            children.elements[index] = child;
            child->FUN_005c8710(stream);
        } else if (IS("Texture")) {
            char text[256];
            unsigned length = LoadStringA(g_instance, 0x1000, text, 255);
            ByteText directory;
            directory.make(text, length);
            char name[MAX_PATH];
            sprintf(name, "%s\\%s", directory.chars(), AFTER("Texture"));
            directory.destroy();
            Texture *texture = FUN_005ece90(name);
            Texture *old = this->texture;
            this->texture = texture;
            if (texture)
                texture->references++;
            if (old)
                old->release_reference();
            if (texture)
                texture->release_reference();
        } else {
            if (_stricmp(g_mesh_line, "}"))
                return 0;
            return !_stricmp(g_mesh_line, "}");
        }
    }
}
