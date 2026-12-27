// The meshes' readers (docs/FORMATS.md, "Meshes"; src/mesh.h): the header
// every .msh starts with, and a geometry mesh's chain of nodes.
#include <windows.h>
#include "mesh.h"
#include "meshflags.h"
#include "renderer.h"
#include "../port/runtime/filefaults.h"

// "MESH"
#define MESH_MAGIC 0x4853454d

// The header: the magic and version 1, then the fields, each read as the
// game lays it out (fixed-width fields, no pointers among them). 0 if the
// stream fails or the magic or version isn't the mesh's.
int Mesh::ReadMeshHeader(Stream *stream)
{
    DWORD magic, kind = mesh_kind;      // (as it was made, by the index's word for it)
    int version;
    if (!stream->read(&magic, 4)->good())
        return 0;
    if (!stream->read(&version, 4)->good())
        return 0;
    if (magic != MESH_MAGIC)
        return moon_fault("it isn't a mesh");
    if (version != 1)
        return moon_fault("it isn't a mesh of version 1");
    if (!stream->read(&mesh_kind, 4)->good())
        return 0;
    if (mesh_kind != kind) {
        mesh_kind = kind;
        return moon_fault("it's a mesh of another kind than its header says");
    }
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
    return first_node.read(stream) && is_whole();
}

// Whether what goes through its nodes stays inside them: each face's corners are among its
// node's vertices, and each level that's closed has been opened
bool GeometryMesh::is_whole() const
{
    const DWORD DEEPEST = 10;           // the matrices that are kept are 15, for a mesh and those on it
    DWORD level = 0;
    for (const MeshNode *node = &first_node; node; node = node->next) {
        for (int i = 0; i < node->faces.count; i++)
            for (int corner = 0; corner < 3; corner++)
                if (node->faces.elements[i].vertices[corner] >= node->vertices)
                    return moon_fault("a face has a corner that isn't there");
        if (node->animation > 3)
            return moon_fault("a node is of an animation that there isn't");
        DWORD closed = node->node_flags & NODE_LEVELS_CLOSED;
        if (closed > level)
            return moon_fault("a node closes more levels than are open");
        level -= closed;
        if (node->node_flags & NODE_OPENS_LEVEL && ++level > DEEPEST)
            return moon_fault("its nodes are too deep in each other");
    }
    return closed_levels == level + 1 || moon_fault("its levels aren't all closed at its end");
}

// The vertex count and the blocks (inline in read)
inline bool MeshNode::read_vertices(Stream *stream)
{
    if (!stream->read(&vertices, 4)->good())
        return false;
    unsigned blocks = 0;
    if (!stream->read(&blocks, 4)->good())
        return false;
    if (!stream->holds(blocks, sizeof(FourVertices)))
        return moon_fault("a node has fewer vertices than it says");
    if (vertices > blocks * 4)
        return moon_fault("a node has more vertices than blocks of them");
    if (vertices > MOST_VERTICES)
        return moon_fault("a node has too many vertices");
    set_size(blocks, -1, 1);
    void *data = elements;
    unsigned size = blocks * sizeof(FourVertices);
    return stream->read(data, size)->good();
}

// An array's count
static bool read_count(Stream *stream, int *count, unsigned size)
{
    return stream->read(count, 4)->good() && (stream->holds((unsigned)*count, size) || moon_fault("a node has fewer things than it says"));
}

int MeshNode::read(Stream *stream)
{
    const int MOST = 4096;              // nodes: each lets go of the next one, inside its own end
    int count = 0;
    for (MeshNode *node = this; node; node = node->next) {
        if (++count > MOST)
            return moon_fault("it has too many nodes");
        if (!node->read_one(stream))
            return 0;
    }
    return 1;
}

// A node: its vertices (the texture coordinates scaled for the renderer),
// its texture by name, its faces and keys, its animation, position and
// barrel, then whether there's a next one, which is made
int MeshNode::read_one(Stream *stream)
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
    if (!read_count(stream, &n, 1))
        return 0;
    char *name = (char *)allocate_cleared(n + 1);
    if (!stream->read(name, n)->good()) {
        deallocate(name);
        return 0;
    }
    name[n] = 0;
    Texture *texture = find_texture(name);
    if (this->texture)
        this->texture->release_reference();
    this->texture = texture;
    deallocate(name);

    if (!read_count(stream, &n, sizeof(MeshFace)))
        return 0;
    faces.set_size(n);
    if (n && !stream->read(faces.elements, n * sizeof(MeshFace))->good())
        return 0;
    if (!read_count(stream, &n, sizeof(MeshVector)))
        return 0;
    scales.set_size(n);
    if (n && !stream->read(scales.elements, n * sizeof(MeshVector))->good())
        return 0;
    if (!read_count(stream, &n, sizeof(MeshVector)))
        return 0;
    translations.set_size(n);
    if (n && !stream->read(translations.elements, n * sizeof(MeshVector))->good())
        return 0;
    if (!read_count(stream, &n, sizeof(Matrix)))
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
    int more;
    if (!stream->read(&more, 4)->good())
        return 0;
    if (more) {
        next = (MeshNode *)allocate_cleared(sizeof(MeshNode));
        if (next)
            next->construct_called();
    }
    return 1;
}
