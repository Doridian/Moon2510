// The meshes' readers (docs/FORMATS.md, "Meshes"; src/mesh.h): the header
// every .msh starts with, and a geometry mesh's chain of nodes.
#include <windows.h>
#include "mesh.h"

// "MESH"
#define MESH_MAGIC 0x4853454d

// The header: the magic and version 1, then the fields, each read as the
// game lays it out (fixed-width fields, no pointers among them). 0 if the
// stream fails or the magic or version isn't the mesh's.
int Mesh::ReadMeshHeader(Stream *stream)
{
    DWORD magic;
    int version;
    if (!stream->read(&magic, 4)->good())
        return 0;
    if (!stream->read(&version, 4)->good())
        return 0;
    if (magic != MESH_MAGIC)
        return 0;
    if (version != 1)
        return 0;
    if (!stream->read(&mesh_kind, 4)->good())
        return 0;
    if (!stream->read(&field_10, 4)->good())
        return 0;
    if (!stream->read(&field_14, 4)->good())
        return 0;
    if (!stream->read(&field_18, 4)->good())
        return 0;
    if (!stream->read(field_1c, sizeof field_1c)->good())
        return 0;
    if (!stream->read(field_4c, sizeof field_4c)->good())
        return 0;
    if (!stream->read(field_10c, sizeof field_10c)->good())
        return 0;
    if (!stream->read(footprint_heights, sizeof footprint_heights)->good())
        return 0;
    if (!stream->read(field_19c, sizeof field_19c)->good())
        return 0;
    if (!stream->read(turned_footprints, sizeof turned_footprints)->good())
        return 0;
    if (!stream->read(field_1c0, sizeof field_1c0)->good())
        return 0;
    if (!stream->read(mesh_slots, sizeof mesh_slots)->good())
        return 0;
    if (!stream->read(field_368, sizeof field_368)->good())
        return 0;
    return 1;
}

// A geometry mesh: the header, the levels closed after the last node, and
// the nodes
int GeometryMesh::FUN_006080a0(Stream *stream)
{
    if (!Mesh::ReadMeshHeader(stream))
        return 0;
    if (!stream->read(&field_5d4, 4)->good())
        return 0;
    return field_5d8.FUN_00607910(stream) != 0;
}

// The vertex count and the blocks (inline in 0x607910)
__forceinline bool MeshNode::read_vertices(Stream *stream)
{
    if (!stream->read(&field_14, 4)->good())
        return false;
    int blocks = 0;
    if (!stream->read(&blocks, 4)->good())
        return false;
    FUN_00608100(blocks, -1, 1);
    void *data = elements;
    unsigned size = blocks * sizeof(FourVertices);
    return stream->read(data, size)->good();
}

// A node: its vertices (the texture coordinates scaled for the renderer),
// its texture by name, its faces and keys, its animation, position and
// barrel, then the next node if there's one
int MeshNode::FUN_00607910(Stream *stream)
{
    if (!read_vertices(stream))
        return 0;
    for (int i = 0; (unsigned)i < field_14; i++) {
        int lane = i & 3, block = i >> 2;
        float w = elements[block].field_80[lane];
        float v = elements[block].field_70[lane];
        float u = elements[block].u[lane];
        v *= g_texture_scale;
        u *= g_texture_scale;
        elements[block].u[lane] = u;
        elements[block].field_70[lane] = v;
        elements[block].field_80[lane] = w;
    }

    if (!stream->read(&node_flags, 4)->good())
        return 0;
    int n;      // the name's length, then each array's count
    if (!stream->read(&n, 4)->good())
        return 0;
    char *name = (char *)allocate_cleared(n + 1);
    if (!stream->read(name, n)->good())
        return 0;
    name[n] = 0;
    Texture *texture = FUN_005ece90(name);
    if (field_2c)
        field_2c->release_reference();
    field_2c = texture;
    deallocate(name);

    if (!stream->read(&n, 4)->good())
        return 0;
    field_30.set_size(n);
    if (n && !stream->read(field_30.elements, n * sizeof(Type_00603300))->good())
        return 0;
    if (!stream->read(&n, 4)->good())
        return 0;
    field_44.set_size(n);
    if (n && !stream->read(field_44.elements, n * sizeof(Type_0073afb4))->good())
        return 0;
    if (!stream->read(&n, 4)->good())
        return 0;
    field_58.set_size(n);
    if (n && !stream->read(field_58.elements, n * sizeof(Type_0073afb4))->good())
        return 0;
    if (!stream->read(&n, 4)->good())
        return 0;
    field_6c.FUN_00608380(n, -1, 1);
    if (n && !stream->read(field_6c.elements, n * sizeof(Matrix))->good())
        return 0;

    if (!stream->read(&field_80, 4)->good())
        return 0;
    if (!stream->read(field_84, sizeof field_84)->good())
        return 0;
    if (!stream->read(&field_90, 1)->good())
        return 0;
    if (!stream->read(&field_24, 4)->good())
        return 0;
    if (field_24) {
        MeshNode *next = (MeshNode *)allocate_cleared(sizeof(MeshNode));
        next = next ? next->FUN_00603f90() : 0;
        if (!next->FUN_00607910(stream)) {
            field_24 = next;
            return 0;
        }
        field_24 = next;
    }
    return 1;
}
