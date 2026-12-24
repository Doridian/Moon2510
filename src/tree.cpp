// The trees (src/mesh.h): the meshes that are effects. Made, read from a .msh
// (docs/FORMATS.md, "Trees"), and let go of.
#include <windows.h>
#include "array.h"
#include "mesh.h"
#include "string.h"

Class_0073acf0 *Class_0073acf0::FUN_005c28c0()
{
    FUN_005ee8b0();
    field_40c = 0;
    field_410.init();
    field_414 = 0;
    set_vftable(&field_418, &Class_0073ad18::vftable);
    array_construct(&field_418);
    set_vftable(this, &vftable);
    field_c = 1;
    return this;
}

Class_0073acf0 *Class_0073acf0::FUN_005c2920(unsigned flags)
{
    set_vftable(this, &vftable);
    array_destruct(&field_418);
    if (field_414)
        field_414->FUN_005ed2c0();
    field_410.destroy();
    if (field_40c)
        field_40c->FUN_005efa20();
    FUN_005ee9f0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073ad18 *Class_0073ad18::FUN_005ca0e0(unsigned flags)
{
    array_destruct(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

#define READ(field)                                                                         \
    if (!stream->FUN_006f4590(&(field), sizeof(field))->good())                             \
        return 0

static __forceinline Class_0073acf0 *new_tree()
{
    Class_0073acf0 *made = (Class_0073acf0 *)FUN_006f32e0(sizeof(Class_0073acf0));
    return made ? made->FUN_005c28c0() : 0;
}

int Class_0073acf0::FUN_005c9470(Class_0073d078 *stream)
{
    if (!Class_0073ae94::ReadMeshHeader(stream))
        return 0;
    READ(field_370);
    READ(field_374);
    READ(field_378);
    READ(field_37c);
    READ(field_380);
    READ(field_384);
    READ(field_388);
    READ(field_38c);
    READ(field_390);
    READ(field_394);
    READ(field_3a4);
    READ(field_3b4);
    READ(field_3b8);
    READ(field_3bc);
    READ(field_3c0);
    READ(field_3c4);
    READ(field_3d0);
    READ(field_3dc);
    READ(field_3e0);
    READ(field_3e4);
    READ(field_3e8);
    READ(field_3ec);
    READ(field_3f0);
    READ(field_3f4);
    READ(field_400);

    // Two names, each its length first
    unsigned length;
    READ(length);
    if (length) {
        char *name = (char *)FUN_006f32e0(length + 1);
        if (!stream->FUN_006f4590(name, length)->good())
            return 0;
        name[length] = 0;
        field_410.assign(name);
        FUN_0071e2bc(name);
    }
    READ(length);
    if (length) {
        char *name = (char *)FUN_006f32e0(length + 1);
        if (!stream->FUN_006f4590(name, length)->good())
            return 0;
        name[length] = 0;
        set_texture(field_414, FUN_005ece90(name));
        FUN_0071e2bc(name);
    }

    unsigned count;
    READ(count);
    for (unsigned i = 0; i < count; i++) {
        Class_0073acf0 *child = new_tree();
        int index = field_418.field_8;
        array_set_size(&field_418, index + 1);
        field_418.field_4[index] = child;
        if (!field_418.field_4[i]->ReadMeshHeader(stream))
            return 0;
    }
    return 1;
}

#define WRITE(field)                                                                        \
    if (!stream->FUN_006f4990(&(field), sizeof(field))->good())                             \
        return 0

int Class_0073acf0::FUN_005c9bf0(Class_0073d078 *stream)
{
    if (!Class_0073ae94::FUN_005efdc0(stream))
        return 0;
    WRITE(field_370);
    WRITE(field_374);
    WRITE(field_378);
    WRITE(field_37c);
    WRITE(field_380);
    WRITE(field_384);
    WRITE(field_388);
    WRITE(field_38c);
    WRITE(field_390);
    WRITE(field_394);
    WRITE(field_3a4);
    WRITE(field_3b4);
    WRITE(field_3b8);
    WRITE(field_3bc);
    WRITE(field_3c0);
    WRITE(field_3c4);
    WRITE(field_3d0);
    WRITE(field_3dc);
    WRITE(field_3e0);
    WRITE(field_3e4);
    WRITE(field_3e8);
    WRITE(field_3ec);
    WRITE(field_3f0);
    WRITE(field_3f4);
    WRITE(field_400);

    unsigned length = strlen(field_410.chars());
    WRITE(length);
    if (!stream->FUN_006f4990(field_410.chars(), length)->good())
        return 0;
    if (field_414) {
        const char *name = field_414->field_5c.chars();
        unsigned size = strlen(name);
        WRITE(size);
        if (!stream->FUN_006f4990(name, size)->good())
            return 0;
    } else {
        int none = 0;
        WRITE(none);
    }

    unsigned count = field_418.field_8;
    WRITE(count);
    for (unsigned i = 0; i < count; i++)
        if (!field_418.field_4[i]->FUN_005efdc0(stream))
            return 0;
    return 1;
}
