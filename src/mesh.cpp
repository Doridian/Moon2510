// The meshes' readers (docs/FORMATS.md, "Meshes"; src/mesh.h): the header
// every .msh starts with, and a geometry mesh's chain of nodes.
#include <windows.h>
#include "mesh.h"

// "MESH"
#define MESH_MAGIC 0x4853454d

// The header: the magic and version 1, then the fields, each read as the
// game lays it out (fixed-width fields, no pointers among them). 0 if the
// stream fails or the magic or version isn't the mesh's.
int Class_0073ae94::ReadMeshHeader(Class_0073d078 *stream)
{
    DWORD magic;
    int version;
    if (!stream->FUN_006f4590(&magic, 4)->good())
        return 0;
    if (!stream->FUN_006f4590(&version, 4)->good())
        return 0;
    if (magic != MESH_MAGIC)
        return 0;
    if (version != 1)
        return 0;
    if (!stream->FUN_006f4590(&field_c, 4)->good())
        return 0;
    if (!stream->FUN_006f4590(&field_10, 4)->good())
        return 0;
    if (!stream->FUN_006f4590(&field_14, 4)->good())
        return 0;
    if (!stream->FUN_006f4590(&field_18, 4)->good())
        return 0;
    if (!stream->FUN_006f4590(field_1c, sizeof field_1c)->good())
        return 0;
    if (!stream->FUN_006f4590(field_4c, sizeof field_4c)->good())
        return 0;
    if (!stream->FUN_006f4590(field_10c, sizeof field_10c)->good())
        return 0;
    if (!stream->FUN_006f4590(field_17c, sizeof field_17c)->good())
        return 0;
    if (!stream->FUN_006f4590(field_19c, sizeof field_19c)->good())
        return 0;
    if (!stream->FUN_006f4590(field_1ac, sizeof field_1ac)->good())
        return 0;
    if (!stream->FUN_006f4590(field_1c0, sizeof field_1c0)->good())
        return 0;
    if (!stream->FUN_006f4590(field_1e0, sizeof field_1e0)->good())
        return 0;
    if (!stream->FUN_006f4590(field_368, sizeof field_368)->good())
        return 0;
    return 1;
}

// A geometry mesh: the header, the levels closed after the last node, and
// the nodes
int Class_0073af5c::FUN_006080a0(Class_0073d078 *stream)
{
    if (!Class_0073ae94::ReadMeshHeader(stream))
        return 0;
    if (!stream->FUN_006f4590(&field_5d4, 4)->good())
        return 0;
    return field_5d8.FUN_00607910(stream) != 0;
}

// The vertex count and the blocks (inline in 0x607910)
__forceinline bool Class_0073af84::read_vertices(Class_0073d078 *stream)
{
    if (!stream->FUN_006f4590(&field_14, 4)->good())
        return false;
    int blocks = 0;
    if (!stream->FUN_006f4590(&blocks, 4)->good())
        return false;
    FUN_00608100(blocks, -1, 1);
    void *data = field_4;
    unsigned size = blocks * sizeof(Type_00608100);
    return stream->FUN_006f4590(data, size)->good();
}

// A node: its vertices (the texture coordinates scaled for the renderer),
// its texture by name, its faces and keys, its animation, position and
// barrel, then the next node if there's one
int Class_0073af84::FUN_00607910(Class_0073d078 *stream)
{
    if (!read_vertices(stream))
        return 0;
    for (int i = 0; (unsigned)i < field_14; i++) {
        int lane = i & 3, block = i >> 2;
        float w = field_4[block].field_80[lane];
        float v = field_4[block].field_70[lane];
        float u = field_4[block].field_60[lane];
        v *= DAT_009dd0c0;
        u *= DAT_009dd0c0;
        field_4[block].field_60[lane] = u;
        field_4[block].field_70[lane] = v;
        field_4[block].field_80[lane] = w;
    }

    if (!stream->FUN_006f4590(&field_28, 4)->good())
        return 0;
    int n;      // the name's length, then each array's count
    if (!stream->FUN_006f4590(&n, 4)->good())
        return 0;
    char *name = (char *)FUN_006f32e0(n + 1);
    if (!stream->FUN_006f4590(name, n)->good())
        return 0;
    name[n] = 0;
    Class_0073ae70 *texture = FUN_005ece90(name);
    if (field_2c)
        field_2c->FUN_005ed2c0();
    field_2c = texture;
    FUN_0071e2bc(name);

    if (!stream->FUN_006f4590(&n, 4)->good())
        return 0;
    field_30.set_size(n);
    if (n && !stream->FUN_006f4590(field_30.field_4, n * sizeof(Type_00603300))->good())
        return 0;
    if (!stream->FUN_006f4590(&n, 4)->good())
        return 0;
    field_44.set_size(n);
    if (n && !stream->FUN_006f4590(field_44.field_4, n * sizeof(Type_0073afb4))->good())
        return 0;
    if (!stream->FUN_006f4590(&n, 4)->good())
        return 0;
    field_58.set_size(n);
    if (n && !stream->FUN_006f4590(field_58.field_4, n * sizeof(Type_0073afb4))->good())
        return 0;
    if (!stream->FUN_006f4590(&n, 4)->good())
        return 0;
    field_6c.FUN_00608380(n, -1, 1);
    if (n && !stream->FUN_006f4590(field_6c.field_4, n * sizeof(Type_00608380))->good())
        return 0;

    if (!stream->FUN_006f4590(&field_80, 4)->good())
        return 0;
    if (!stream->FUN_006f4590(field_84, sizeof field_84)->good())
        return 0;
    if (!stream->FUN_006f4590(&field_90, 1)->good())
        return 0;
    if (!stream->FUN_006f4590(&field_24, 4)->good())
        return 0;
    if (field_24) {
        Class_0073af84 *next = (Class_0073af84 *)FUN_006f32e0(sizeof(Class_0073af84));
        next = next ? next->FUN_00603f90() : 0;
        if (!next->FUN_00607910(stream)) {
            field_24 = next;
            return 0;
        }
        field_24 = next;
    }
    return 1;
}
