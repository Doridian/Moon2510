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
    if (!stream->read(&footprint, 4)->good())
        return 0;
    if (!stream->read(&animation_lengths, 4)->good())
        return 0;
    if (!stream->read(&animation_places, 4)->good())
        return 0;
    if (!stream->read(points_of_slots, sizeof points_of_slots)->good())
        return 0;
    if (!stream->read(spot_lights, sizeof spot_lights)->good())
        return 0;
    if (!stream->read(omni_lights, sizeof omni_lights)->good())
        return 0;
    if (!stream->read(footprint_heights, sizeof footprint_heights)->good())
        return 0;
    if (!stream->read(cell_flags, sizeof cell_flags)->good())
        return 0;
    if (!stream->read(turned_footprints, sizeof turned_footprints)->good())
        return 0;
    if (!stream->read(turned_cell_flags, sizeof turned_cell_flags)->good())
        return 0;
    if (!stream->read(mesh_slots, sizeof mesh_slots)->good())
        return 0;
    if (!stream->read(top_extent, sizeof top_extent)->good())
        return 0;
    return 1;
}

// A geometry mesh: the header, the levels closed after the last node, and
// the nodes
int GeometryMesh::own_read_mesh_header(Stream *stream)
{
    if (!Mesh::ReadMeshHeader(stream))
        return 0;
    if (!stream->read(&closed_levels, 4)->good())
        return 0;
    return first_node.read(stream) != 0;
}

// The vertex count and the blocks (inline in read)
__forceinline bool MeshNode::read_vertices(Stream *stream)
{
    if (!stream->read(&vertices, 4)->good())
        return false;
    int blocks = 0;
    if (!stream->read(&blocks, 4)->good())
        return false;
    set_size(blocks, -1, 1);
    void *data = elements;
    unsigned size = blocks * sizeof(FourVertices);
    return stream->read(data, size)->good();
}

// A node: its vertices (the texture coordinates scaled for the renderer),
// its texture by name, its faces and keys, its animation, position and
// barrel, then the next node if there's one
int MeshNode::read(Stream *stream)
{
    if (!read_vertices(stream))
        return 0;
    for (int i = 0; (unsigned)i < vertices; i++) {
        int lane = i & 3, block = i >> 2;
        float w = elements[block].unused_zeros[lane];
        float v = elements[block].texture_v[lane];
        float u = elements[block].u[lane];
        v *= g_texture_scale;
        u *= g_texture_scale;
        elements[block].u[lane] = u;
        elements[block].texture_v[lane] = v;
        elements[block].unused_zeros[lane] = w;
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
    Texture *texture = find_texture(name);
    if (this->texture)
        this->texture->release_reference();
    this->texture = texture;
    deallocate(name);

    if (!stream->read(&n, 4)->good())
        return 0;
    faces.set_size(n);
    if (n && !stream->read(faces.elements, n * sizeof(MeshFace))->good())
        return 0;
    if (!stream->read(&n, 4)->good())
        return 0;
    scales.set_size(n);
    if (n && !stream->read(scales.elements, n * sizeof(MeshVector))->good())
        return 0;
    if (!stream->read(&n, 4)->good())
        return 0;
    translations.set_size(n);
    if (n && !stream->read(translations.elements, n * sizeof(MeshVector))->good())
        return 0;
    if (!stream->read(&n, 4)->good())
        return 0;
    rotations.set_size_called(n, -1, 1);
    if (n && !stream->read(rotations.elements, n * sizeof(Matrix))->good())
        return 0;

    if (!stream->read(&animation, 4)->good())
        return 0;
    if (!stream->read(position, sizeof position)->good())
        return 0;
    if (!stream->read(&barrel_angle, 1)->good())
        return 0;
    if (!stream->read(&next, 4)->good())
        return 0;
    if (next) {
        MeshNode *next = (MeshNode *)allocate_cleared(sizeof(MeshNode));
        next = next ? next->construct_called() : 0;
        if (!next->read(stream)) {
            this->next = next;
            return 0;
        }
        this->next = next;
    }
    return 1;
}
