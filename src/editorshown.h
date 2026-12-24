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

extern "C" const char DAT_007544a0[];   // %s # %s %s %s %s

// A mesh put in a place that holds one
static __forceinline Class_0073ae94 *hold_mesh(Class_0073ae94 *&place, const char *name)
{
    Class_0073ae94 *mesh = FUN_005ef7a0(name);
    if (place)
        place->FUN_005efa20();
    place = mesh;
    return mesh;
}

// Nothing shown there
static __forceinline void show_nothing(Class_0073bd58 *view)
{
    NineMeshes meshes;
    for (int i = 0; i < 5; i++)
        view->FUN_0062f060(i);
    view->FUN_0062ec80(meshes.field_0, 0, 0, 0.5f, 0, 0, 0);
    meshes.drop();
}

// How long the first word of a list's line is: -1 if there's no such line
static __forceinline int first_word_length(const Class_0073d17c *lines, const int &line)
{
    if (line >= lines->field_8)
        return -1;
    Type_006fe590 text;
    text.copy(&lines->field_4[line]);
    int length = text.FUN_006ff540(' ', -1);
    text.release();
    if (length < 0) {
        if (line >= lines->field_8)
            return -1;
        Type_006fe590 whole;
        whole.copy(&lines->field_4[line]);
        length = whole.field_0->field_8;
        whole.release();
    }
    return line >= lines->field_8 ? -1 : length;
}

// How an entry is shown: the values of the one its value 3 says, five numbers
static __forceinline const float *shown_look(const Type_00550230 *values)
{
    return (const float *)DAT_00767ac0.values_by_id((DAT_00767ac0.FUN_004ba710(3) & 0xffff0000)
                                                   + values[3].word);
}

// An entry's mesh added, with the one it carries: "name@part". Without an
// entry of either name there's nothing added
static __forceinline void add_named_mesh(NineMeshes &meshes, int &count, char *name)
{
    char *part = strchr(name, '@');
    if (part) {
        *part = 0;
        int other = DAT_00767ac0.FUN_004ba660(part + 1);
        if (other == -1)
            return;
        const Type_00550230 *values = DAT_00767ac0.values_by_id(other);
        if (!values || !hold_mesh(meshes.field_0[count + 4], values[1].text))
            return;
    }
    int entry = DAT_00767ac0.FUN_004ba660(name);
    if (entry == -1)
        return;
    const Type_00550230 *values = DAT_00767ac0.values_by_id(entry);
    if (!values)
        return;
    hold_mesh(meshes.field_0[count++], values[1].text);
}

#endif
