// What the map editor shows in the window beside its panel (its child 0x3e8):
// up to nine meshes, by the entries' names. For src/editorpanel.cpp and
// src/editorput.cpp.
#ifndef E2150_EDITORSHOWN_H
#define E2150_EDITORSHOWN_H

#include <string.h>
#include "string.h"
#include "params.h"
#include "mesh.h"
#include "widgets.h"

extern "C" const char g_editor_line_format[];  // %s # %s %s %s %s

// A mesh put in a place that holds one
static __forceinline Mesh *hold_mesh(Mesh *&place, const char *name)
{
    Mesh *mesh = load_mesh(name);
    if (place)
        place->release_reference();
    place = mesh;
    return mesh;
}

// Nothing shown there
static __forceinline void show_nothing(MeshButton *view)
{
    NineMeshes meshes;
    for (int i = 0; i < 5; i++)
        view->remove_mesh(i);
    view->set_meshes(meshes.meshes, 0, 0, 0.5f, 0, 0, 0);
    meshes.drop();
}

// How long the first word of a list's line is: 0 if there's no such line
static __forceinline int first_word(const ByteTextArray *lines, const int &line, int &length)
{
    if (line >= lines->count)
        return 0;
    ByteText text;
    text.copy(&lines->elements[line]);
    length = text.find(' ', -1);
    text.release();
    if (length < 0) {
        if (line >= lines->count)
            return 0;
        ByteText whole;
        whole.copy(&lines->elements[line]);
        length = whole.buffer->length;
        whole.release();
    }
    return line < lines->count;
}

// How an entry is shown: the values of the one its value 3 says, five numbers
static __forceinline const float *shown_look(const ParameterValue *values)
{
    return (const float *)g_parameters.values_by_id((g_parameters.special_entry_id(3) & 0xffff0000)
                                                   + values[3].word);
}

// An entry's mesh added, with the one it carries: "name@part". Without an
// entry of either name there's nothing added
static __forceinline void add_named_mesh(NineMeshes &meshes, int &count, char *name)
{
    char *part = strchr(name, '@');
    if (part) {
        *part = 0;
        int other = g_parameters.find_entry(part + 1);
        if (other == -1)
            return;
        const ParameterValue *values = g_parameters.values_by_id(other);
        if (!values || !hold_mesh(meshes.meshes[count + 4], values[1].text))
            return;
    }
    int entry = g_parameters.find_entry(name);
    if (entry == -1)
        return;
    const ParameterValue *values = g_parameters.values_by_id(entry);
    if (!values)
        return;
    hold_mesh(meshes.meshes[count++], values[1].text);
}

#endif
