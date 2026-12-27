// The trees (src/mesh.h): the meshes that are effects. Made, read from a .msh
// (docs/FORMATS.md, "Trees"), and let go of.
#include <windows.h>
#include "array.h"
#include "mesh.h"
#include "string.h"
#include "../port/runtime/filefaults.h"

extern "C" const char g_default_texture_name[];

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

static inline TreeMesh *new_tree()
{
    TreeMesh *made = (TreeMesh *)allocate_cleared(sizeof(TreeMesh));
    return made ? made->construct() : 0;
}

// A name, its length first
static bool read_name(Stream *stream, ByteText *name)
{
    unsigned length;
    if (!stream->read(&length, sizeof length)->good())
        return false;
    if (!length)
        return true;
    if (!stream->holds(length, 1))
        return moon_fault("a name in it is longer than the file");
    char *text = (char *)allocate_cleared(length + 1);
    bool good = stream->read(text, length)->good();
    text[length] = 0;
    if (good)
        name->assign(text);
    deallocate(text);
    return good;
}

int TreeMesh::own_read_mesh_header(Stream *stream)
{
    static int depth;                   // how many trees this one is in
    struct Inside {
        Inside() { depth++; }
        ~Inside() { depth--; }
    } inside;
    if (depth > 8)
        return moon_fault("its trees are too deep in each other");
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

    // Its pictures are counted by these: none would be divided by
    if (columns <= 0)
        columns = 1;
    if (frame_count <= 0 && ticks_per_frame)
        frame_count = 1;

    ByteText picture;
    picture.init();
    bool good = read_name(stream, &mesh_name) && read_name(stream, &picture);
    if (good && (*picture.chars() || effect != 0 && effect != 8))
        set_texture(texture, find_texture(*picture.chars() ? picture.chars() : g_default_texture_name));
    picture.release();
    if (!good)
        return 0;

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
