// The trees (src/mesh.h): the meshes that are effects. Made, read from a .msh
// (docs/FORMATS.md, "Trees"), and let go of.
#include <windows.h>
#include "array.h"
#include "mesh.h"
#include "string.h"

TreeMesh *TreeMesh::construct()
{
    Mesh::construct();
    mesh = 0;
    mesh_name.init();
    texture = 0;
    set_vftable(&children, &TreeMeshArray::vftable);
    array_construct(&children);
    set_vftable(this, &vftable);
    mesh_kind = 1;
    return this;
}

TreeMesh *TreeMesh::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    array_destruct(&children);
    if (texture)
        texture->release_reference();
    mesh_name.destroy();
    if (mesh)
        mesh->release_reference();
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

TreeMeshArray *TreeMeshArray::deleting_destructor(unsigned flags)
{
    array_destruct(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

#define READ(field)                                                                         \
    if (!stream->read(&(field), sizeof(field))->good())                                     \
        return 0

static __forceinline TreeMesh *new_tree()
{
    TreeMesh *made = (TreeMesh *)allocate_cleared(sizeof(TreeMesh));
    return made ? made->construct() : 0;
}

int TreeMesh::own_read_mesh_header(Stream *stream)
{
    if (!Mesh::ReadMeshHeader(stream))
        return 0;
    READ(effect);
    READ(light_type);
    READ(first_frame);
    READ(frame_count);
    READ(columns);
    READ(rows);
    READ(ticks_per_frame);
    READ(column_width);
    READ(row_height);
    READ(size);
    READ(size2);
    READ(size_extra);
    READ(half_width);
    READ(field_3bc);
    READ(additive);
    READ(light);
    READ(colour);
    READ(colour_scale);
    READ(alpha_by_ticks);
    READ(alpha2);
    READ(alpha);
    READ(scale2);
    READ(scale);
    READ(position);
    READ(position2);

    // Two names, each its length first
    unsigned length;
    READ(length);
    if (length) {
        char *name = (char *)allocate_cleared(length + 1);
        if (!stream->read(name, length)->good())
            return 0;
        name[length] = 0;
        mesh_name.assign(name);
        deallocate(name);
    }
    READ(length);
    if (length) {
        char *name = (char *)allocate_cleared(length + 1);
        if (!stream->read(name, length)->good())
            return 0;
        name[length] = 0;
        set_texture(texture, find_texture(name));
        deallocate(name);
    }

    unsigned count;
    READ(count);
    for (unsigned i = 0; i < count; i++) {
        TreeMesh *child = new_tree();
        int index = children.count;
        array_set_size(&children, index + 1);
        children.elements[index] = child;
        if (!children.elements[i]->ReadMeshHeader(stream))
            return 0;
    }
    return 1;
}

#define WRITE(field)                                                                        \
    if (!stream->write(&(field), sizeof(field))->good())                                    \
        return 0

int TreeMesh::own_write_mesh(Stream *stream)
{
    if (!Mesh::write_mesh(stream))
        return 0;
    WRITE(effect);
    WRITE(light_type);
    WRITE(first_frame);
    WRITE(frame_count);
    WRITE(columns);
    WRITE(rows);
    WRITE(ticks_per_frame);
    WRITE(column_width);
    WRITE(row_height);
    WRITE(size);
    WRITE(size2);
    WRITE(size_extra);
    WRITE(half_width);
    WRITE(field_3bc);
    WRITE(additive);
    WRITE(light);
    WRITE(colour);
    WRITE(colour_scale);
    WRITE(alpha_by_ticks);
    WRITE(alpha2);
    WRITE(alpha);
    WRITE(scale2);
    WRITE(scale);
    WRITE(position);
    WRITE(position2);

    unsigned length = strlen(mesh_name.chars());
    WRITE(length);
    if (!stream->write(mesh_name.chars(), length)->good())
        return 0;
    if (texture) {
        const char *name = texture->texture_name.chars();
        unsigned size = strlen(name);
        WRITE(size);
        if (!stream->write(name, size)->good())
            return 0;
    } else {
        int none = 0;
        WRITE(none);
    }

    unsigned count = children.count;
    WRITE(count);
    for (unsigned i = 0; i < count; i++)
        if (!children.elements[i]->write_mesh(stream))
            return 0;
    return 1;
}
