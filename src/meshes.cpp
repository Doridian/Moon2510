// The meshes, kept by their names: g_mesh_table finds each, let go of with
// its last reference; g_level_meshes holds the ones loaded in a level. Their
// base: its header, its slots' places; and a rotation turned.
#include <windows.h>
#include <math.h>
#include <string.h>
#include "address.h"
#include "renderer.h"
#include "widgets.h"
#include "looks.h"
#include "pages.h"
#include "meshtext.h"
#include "terrain.h"
#include "names.h"
#include "console.h"
#include "serial.h"
#include "../port/runtime/filefaults.h"
#include "../port/runtime/models.h"

#pragma inline_depth(255)

// The meshes by name (0x1c bytes)
class MeshTable : public NameMap<MeshTable, Mesh> {
public:
    MeshTable *own_deleting_destructor(unsigned flags);  // slot 3: the deleting destructor
    void free_entry_called(Entry *entry);  // MFC's FreeAssoc
    inline Entry *new_entry() { return make_entry(); }

    // MFC's FreeAssoc, inline
    inline void free_entry(Entry *entry)
    {
        destruct_strings(&entry->name, 1);
        entry->next = free_entries;
        free_entries = entry;
        if (--count == 0)
            remove_all();
    }
    // MFC's RemoveKey
    inline void remove(const char *name)
    {
        if (!buckets)
            return;
        Entry **previous = &buckets[hash_ignoring_case(name) % bucket_count];
        for (Entry *entry = *previous; entry; entry = entry->next) {
            if (is_same_text(&entry->name, &name)) {
                *previous = entry->next;
                free_entry(entry);
                return;
            }
            previous = &entry->next;
        }
    }

    static const Vftable vftable;
};

extern "C" MeshTable g_mesh_table;
extern "C" Meshes g_level_meshes;       // those of this level, held till it ends
extern "C" BYTE g_ended_mesh_statics;   // a bit for each of the statics let go of
extern "C" Texture *g_mesh_snow_texture;    // the snow (src/meshdraw.cpp)
extern "C" Texture *g_white_flare_texture;
extern "C" Texture *g_light_flare_texture;
extern "C" Texture *g_beam_texture;
extern "C" Texture *g_mesh_colour_texture;
extern "C" char g_mesh_text_line[256];  // a text source's line

extern "C" int g_mesh_variables_added;  // whether the variables below were added
extern "C" float g_graph_mesh_light_distance;  // the lights' distance,
extern "C" float g_graph_mesh_light_mul;  // how bright they are,
extern "C" float g_graph_mesh_spot_mul;  // the spots,
extern "C" float g_graph_mesh_omni_mul;  // the omnis,
extern "C" float g_graph_mesh_spot_flare_mul;  // the flares,
extern "C" int g_graph_mesh_cache;      // and whether a level's meshes are held
extern "C" const char g_graph_mesh_cache_name[];  // their names
extern "C" const char g_graph_mesh_spot_flare_mul_name[];
extern "C" const char g_graph_mesh_omni_mul_name[];
extern "C" const char g_graph_mesh_spot_mul_name[];
extern "C" const char g_graph_mesh_light_mul_name[];
extern "C" const char g_graph_mesh_light_distance_name[];
extern "C" const char g_graph_mesh_snow_name[];
extern "C" const char g_snow_texture_name[];  // the textures' names
extern "C" const char g_white_flare_texture_name[];
extern "C" const char g_light_flare_texture_name[];
extern "C" const char g_beam_texture_name[];
extern "C" const char g_mesh_colour_texture_name[];
extern "C" const char g_default_texture_name[];
extern "C" const char g_default_mesh_name[];  // the mesh for those that aren't there
extern "C" const char g_dynamic_name[];  // a tree's first line

// The console's commands, destroyed by a call
struct Registered : public ConsoleEntry {
    inline ~Registered() { destruct_called(); }
};

// --- a rotation turned -------------------------------------------------------

// The sine is rounded to a float, the cosine isn't; nor, in two of them, is
// the sine in the first product
template <class First>
static inline void turn(float &a, float &b, double c, First &first, volatile float &s)
{
    double turned = c * a - s * b;
    b = first * a + c * b;
    a = turned;
}

#define TURNED(name, from, to, first)                                                        \
    void Matrix::name(float angle)                                                          \
    {                                                                                       \
        double c = cos(angle);                                                              \
        double whole = sin(angle);                                                          \
        volatile float s = whole;                                                           \
        turn(rows[from][0], rows[to][0], c, first, s);                                      \
        turn(rows[from][1], rows[to][1], c, s, s);                                          \
        turn(rows[from][2], rows[to][2], c, s, s);                                          \
        turn(rows[from][3], rows[to][3], c, s, s);                                          \
    }

TURNED(turn_around_x, 2, 1, whole)
TURNED(turn_around_y, 0, 2, s)
TURNED(turn_around_z, 1, 0, whole)

void Matrix::multiply(const Matrix *other)
{
    Matrix made;
    const float (*o)[4] = other->rows;
    float (*m)[4] = rows;
    for (int i = 0; i < 3; i++) {
        made.rows[i][0] = o[i][0] * m[0][0] + o[i][2] * m[2][0] + o[i][1] * m[1][0];
        made.rows[i][1] = o[i][2] * m[2][1] + o[i][1] * m[1][1] + o[i][0] * m[0][1];
        made.rows[i][2] = o[i][0] * m[0][2] + m[2][2] * o[i][2] + m[1][2] * o[i][1];
        made.rows[i][3] = 0.0f;
    }
    made.rows[3][0] = o[3][0] * m[0][0] + o[3][2] * m[2][0] + o[3][1] * m[1][0] + m[3][0];
    made.rows[3][1] = o[3][2] * m[2][1] + o[3][1] * m[1][1] + o[3][0] * m[0][1] + m[3][1];
    made.rows[3][2] = o[3][0] * m[0][2] + m[2][2] * o[3][2] + m[1][2] * o[3][1] + m[3][2];
    made.rows[3][3] = 1.0f;
    *this = made;
}

// --- the statics -------------------------------------------------------------

#define TEXTURE_SLOT(made, destroyed, slot, bit)                                            \
    extern "C" void destroyed()                                                             \
    {                                                                                       \
        if (g_ended_mesh_statics & bit)                                                     \
            return;                                                                         \
        g_ended_mesh_statics |= bit;                                                        \
        if (slot)                                                                           \
            slot->release_reference();                                                      \
    }                                                                                       \
    extern "C" void made()                                                                  \
    {                                                                                       \
        slot = 0;                                                                           \
        atexit(destroyed);                                                                  \
    }

TEXTURE_SLOT(construct_mesh_colour_texture, destruct_mesh_colour_texture, g_mesh_colour_texture, 1)
TEXTURE_SLOT(construct_beam_texture, destruct_beam_texture, g_beam_texture, 2)
TEXTURE_SLOT(construct_light_flare_texture, destruct_light_flare_texture, g_light_flare_texture, 4)
TEXTURE_SLOT(construct_white_flare_texture, destruct_white_flare_texture, g_white_flare_texture, 8)
TEXTURE_SLOT(construct_mesh_snow_texture, destruct_mesh_snow_texture, g_mesh_snow_texture, 0x10)

extern "C" void add_mesh_variables()
{
    g_mesh_variables_added = TRUE
        && Command().add_int(g_graph_mesh_snow_name, g_graph_mesh_snow)
            ->limits(0, 1)->add()
        && Registered().add_float(g_graph_mesh_light_distance_name, g_graph_mesh_light_distance)
            ->limits(0.0f, 1.0f)->add()
        && Registered().add_float(g_graph_mesh_light_mul_name, g_graph_mesh_light_mul)
            ->limits(0.0f, 10.0f)->add()
        && Registered().add_float(g_graph_mesh_spot_mul_name, g_graph_mesh_spot_mul)
            ->limits(0.0f, 1.0f)->add()
        && Registered().add_float(g_graph_mesh_omni_mul_name, g_graph_mesh_omni_mul)
            ->limits(0.0f, 10.0f)->add()
        && Registered().add_float(g_graph_mesh_spot_flare_mul_name, g_graph_mesh_spot_flare_mul)
            ->limits(0.0f, 1.0f)->add()
        && Registered().add_int(g_graph_mesh_cache_name, g_graph_mesh_cache)
            ->limits(0, 1)->add();
}

extern "C" void destruct_mesh_table()
{
    if (g_ended_mesh_statics & 0x20)
        return;
    g_ended_mesh_statics |= 0x20;
    set_vftable(&g_mesh_table, &MeshTable::vftable);
    g_mesh_table.remove_all();
    set_vftable(&g_mesh_table, &ArrayRoot::vftable);
}

extern "C" void construct_mesh_table()
{
    set_vftable(&g_mesh_table, &MeshTable::vftable);
    g_mesh_table.buckets = 0;
    g_mesh_table.bucket_count = 17;
    g_mesh_table.count = 0;
    g_mesh_table.free_entries = 0;
    g_mesh_table.blocks = 0;
    g_mesh_table.block_size = 10;
    atexit(destruct_mesh_table);
}

// A reference given up: with the last, the name's taken out of the table
static inline int give_up(Mesh *mesh)
{
    int left = --mesh->references;
    if (left == 0) {
        g_mesh_table.remove(mesh->name.buffer->text);
        mesh->deleting_destructor(1);
        left = 0;
    }
    return left;
}

extern "C" void destruct_level_meshes()
{
    if (g_ended_mesh_statics & 0x40)
        return;
    g_ended_mesh_statics |= 0x40;
    set_vftable(&g_level_meshes, &MeshArray::vftable);
    if (g_level_meshes.elements) {
        Mesh **mesh = g_level_meshes.elements;
        for (int count = g_level_meshes.count; count; count--, mesh++)
            if (*mesh)
                give_up(*mesh);
        deallocate(g_level_meshes.elements);
        g_level_meshes.elements = 0;
    }
    set_vftable(&g_level_meshes, &ArrayRoot::vftable);
}

extern "C" void construct_level_meshes()
{
    g_level_meshes.construct();
    atexit(destruct_level_meshes);
}

// --- the textures the lights and the snow are drawn with ----------------------

extern "C" int load_mesh_textures()
{
    set_texture(g_mesh_colour_texture, find_texture(g_mesh_colour_texture_name));
    set_texture(g_beam_texture, find_texture(g_beam_texture_name));
    set_texture(g_light_flare_texture, find_texture(g_light_flare_texture_name));
    set_texture(g_white_flare_texture, find_texture(g_white_flare_texture_name));
    set_texture(g_mesh_snow_texture, find_texture(g_snow_texture_name));
    for (int i = 0; i < g_beam_texture->texture_images.count; i++)
        g_beam_texture->texture_images.elements[i].image_flags |= 0x40;    // one of IMAGE_HAS_FULL_ALPHA
    if (!g_mesh_colour_texture || !g_beam_texture || !g_light_flare_texture || !g_white_flare_texture
        || !g_mesh_snow_texture)
        return 0;
    return 1;
}

extern "C" void forget_mesh_textures()
{
    set_texture(g_mesh_colour_texture, 0);
    set_texture(g_beam_texture, 0);
    set_texture(g_light_flare_texture, 0);
    set_texture(g_white_flare_texture, 0);
    set_texture(g_mesh_snow_texture, 0);
}

// --- the base ----------------------------------------------------------------

Mesh *Mesh::construct()
{
    set_vftable(this, &ArrayRoot::vftable);
    name.buffer = 0;
    name.init();
    int i;
    for (i = 0; i < 49; i++) {
        mesh_slots[i].point[0] = 0;
        mesh_slots[i].point[1] = 0;
        mesh_slots[i].point[2] = 0;
    }
    mesh_kind = footprint = animation_lengths = animation_places = 0;
    set_vftable(this, &vftable);
    references = 1;
    memset(points_of_slots, 0, sizeof points_of_slots);
    memset(spot_lights, 0, sizeof spot_lights);
    memset(omni_lights, 0, sizeof omni_lights);
    memset(footprint_heights, 0, sizeof footprint_heights);
    memset(cell_flags, 0, sizeof cell_flags);
    memset(turned_footprints, 0, sizeof turned_footprints);
    memset(turned_cell_flags, 0, sizeof turned_cell_flags);
    for (i = 0; i < 49; i++) {
        mesh_slots[i].point[0] = -0x8000;
        mesh_slots[i].point[1] = -0x8000;
        mesh_slots[i].point[2] = -0x8000;
    }
    memset(top_extent, 0, sizeof top_extent);
    return this;
}

void Mesh::destruct()
{
    set_vftable(this, &vftable);
    name.release();
    name.buffer = 0;
    set_vftable(this, &ArrayRoot::vftable);
}

Mesh *Mesh::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    name.release();
    name.buffer = 0;
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

#define WRITTEN(data, size)                                                                 \
    if (!good_at_once(stream->write(data, size)))                                           \
        return 0

int Mesh::write_mesh(Stream *stream)
{
    DWORD magic = 0x4853454d;           // "MESH"
    WRITTEN(&magic, sizeof magic);
    DWORD version = 1;
    WRITTEN(&version, sizeof version);
    WRITTEN(&mesh_kind, sizeof mesh_kind);
    WRITTEN(&footprint, sizeof footprint);
    WRITTEN(&animation_lengths, sizeof animation_lengths);
    WRITTEN(&animation_places, sizeof animation_places);
    WRITTEN(points_of_slots, sizeof points_of_slots);
    WRITTEN(spot_lights, sizeof spot_lights);
    WRITTEN(omni_lights, sizeof omni_lights);
    WRITTEN(footprint_heights, sizeof footprint_heights);
    WRITTEN(cell_flags, sizeof cell_flags);
    WRITTEN(turned_footprints, sizeof turned_footprints);
    WRITTEN(turned_cell_flags, sizeof turned_cell_flags);
    WRITTEN(mesh_slots, sizeof mesh_slots);
    WRITTEN(top_extent, sizeof top_extent);
    return 1;
}

int Mesh::position_of_slot(int slot, int direction, Position *point)
{
    if (mesh_slots[slot].point[0] == -0x8000) {
        point->x = mesh_slots[slot].point[0];
        point->y = mesh_slots[slot].point[1];
        point->z = mesh_slots[slot].point[2];
        return 0;
    }
    point->x = (WORD)(int)(g_sines[direction] * mesh_slots[slot].point[0]
                           + g_cosines[direction] * mesh_slots[slot].point[1]);
    point->y = (WORD)(int)(g_sines[direction] * mesh_slots[slot].point[1]
                           - g_cosines[direction] * mesh_slots[slot].point[0]);
    point->z = mesh_slots[slot].point[2];
    return 1;
}

int Mesh::point_of_slot(int slot, int direction, Position *point)
{
    if (mesh_slots[slot].point[0] == -0x8000) {
        point->x = mesh_slots[slot].point[0];
        point->y = mesh_slots[slot].point[1];
        point->z = mesh_slots[slot].point[2];
        return 0;
    }
    if (direction == 0) {
        point->x = mesh_slots[slot].point[1];
        point->y = -mesh_slots[slot].point[0];
    } else if (direction == 0x40) {
        point->x = mesh_slots[slot].point[0];
        point->y = mesh_slots[slot].point[1];
    } else if (direction == 0x80) {
        point->x = -mesh_slots[slot].point[1];
        point->y = mesh_slots[slot].point[0];
    } else {
        point->x = -mesh_slots[slot].point[0];
        point->y = -mesh_slots[slot].point[1];
    }
    point->z = mesh_slots[slot].point[2];
    return 1;
}

// --- a text source's lines ----------------------------------------------------

static inline void read_line(Stream *stream)
{
    memset(g_mesh_text_line, 0, sizeof g_mesh_text_line);
    stream->read_line(g_mesh_text_line, sizeof g_mesh_text_line, '\n');
    for (g_mesh_line = g_mesh_text_line; *g_mesh_line == ' ' || *g_mesh_line == '\t'; g_mesh_line++)
        ;
    for (int i = strlen(g_mesh_text_line); i && g_mesh_text_line[i - 1] < ' ' && g_mesh_text_line[i - 1] > 0;
         i--)
        g_mesh_text_line[i - 1] = 0;
}

extern "C" int read_mesh_line(Stream *stream)
{
    read_line(stream);
    return 1;
}

// DestructElements for an array of words: there's nothing to do
extern "C" void destruct_words_called(int *words, int count)
{
}

// --- all of them ---------------------------------------------------------------

int Mesh::release_reference()
{
    return give_up(this);
}

MeshTable *MeshTable::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    remove_all();
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

void MeshTable::free_entry_called(Entry *entry)
{
    free_entry(entry);
}

extern "C" void free_level_meshes()
{
    if (g_level_meshes.elements) {
        destruct_meshes(g_level_meshes.elements, g_level_meshes.count);
        deallocate(g_level_meshes.elements);
        g_level_meshes.elements = 0;
    }
    g_level_meshes.count = g_level_meshes.room = 0;
}

static inline void destruct_elements(Mesh **meshes, int count)
{
    destruct_meshes(meshes, count);
}

// Held till the level ends, if they're to be
static inline void keep(Mesh *mesh, bool grow_inline)
{
    if (!g_graph_mesh_cache)
        return;
    int index = g_level_meshes.count;
    if (index >= g_level_meshes.count) {
        if (grow_inline)
            g_level_meshes.set_size(index + 1);
        else
            g_level_meshes.set_mesh_count(index + 1, -1, 1);
    }
    Mesh *old = g_level_meshes.elements[index];
    g_level_meshes.elements[index] = mesh;
    mesh->references++;
    if (old)
        give_up(old);
}

static inline GeometryMesh *new_geometry()
{
    GeometryMesh *made = (GeometryMesh *)allocate_cleared(ROOM_OF(GeometryMesh, 0x670));
    return made ? made->construct() : 0;
}

static inline TreeMesh *new_tree()
{
    TreeMesh *made = (TreeMesh *)allocate_cleared(sizeof(TreeMesh));
    return made ? made->construct() : 0;
}

// A name's file opened: the mesh, or its text source
static inline int open_mesh(IndexedFile &file, unsigned number, const char *name,
                            unsigned mode)
{
    ByteText path;
    int opened = file.open(resource_name(&path, number, 0, name)->buffer->text, mode);
    path.release();
    return opened;
}

// The kind the index has for a mesh: 0 geometry, else a tree
static inline int kind_of(const char *name)
{
    ByteText path;
    resource_name(&path, 0x1201, 0, name);
    int kind = 0;
    {
        IndexRecord entry;
        entry.construct();
        if (g_index.find_file(path.buffer->text, &entry))
            kind = entry.value;
        if (entry.archive_id)
            entry.archive_id->less();
        entry.entry_name.release();
        entry.entry_name.buffer = 0;
    }
    path.release();
    return kind;
}

// A mesh without anything in it, for one that can't be read
static Mesh *empty_mesh(const char *name)
{
    GeometryMesh *made = new_geometry();
    made->name.assign(name);
    made->first_node.texture = find_texture(g_default_texture_name);
    made->closed_levels = 1;
    keep(made, false);
    return made;
}

// The default mesh as this one, or an empty one
static Mesh *mesh_instead(const char *name)
{
    moon_file_refused(name);
    IndexedFile file;
    file.construct_called();
    Mesh *made = 0;
    if (open_mesh(file, 0x1201, g_default_mesh_name, 1)) {
        made = new_geometry();
        made->name.assign(name);
        if (made->ReadMeshHeader(&file))
            keep(made, false);
        else {
            made->deleting_destructor(1);
            made = 0;
        }
    }
    file.destruct_called();
    return made ? made : empty_mesh(name);
}

const char *moon_model_fault(const Mesh *games, const Mesh *ours)
{
    // (byte for byte as they were read: also what's the same number otherwise written isn't the original's)
    // NOLINTBEGIN(bugprone-suspicious-memory-comparison)
#define DIFFERS(field) memcmp(&games->field, &ours->field, sizeof games->field) != 0
    if (DIFFERS(footprint) || DIFFERS(animation_lengths) || DIFFERS(animation_places) || DIFFERS(points_of_slots)
        || DIFFERS(spot_lights) || DIFFERS(omni_lights) || DIFFERS(footprint_heights) || DIFFERS(cell_flags)
        || DIFFERS(turned_footprints) || DIFFERS(turned_cell_flags) || DIFFERS(mesh_slots) || DIFFERS(top_extent))
        return "its header isn't the original's";
    // NOLINTEND(bugprone-suspicious-memory-comparison)
#undef DIFFERS
    const GeometryMesh *one = (const GeometryMesh *)games, *other = (const GeometryMesh *)ours;
    const MeshNode *was = &one->first_node, *is = &other->first_node;
    for (; was && is; was = was->next, is = is->next) {
        if (was->node_flags != is->node_flags || was->barrel_angle != is->barrel_angle)
            return "a node isn't of the original's kind";
        if (was->animation != is->animation || was->scales.count != is->scales.count
            || was->translations.count != is->translations.count || was->rotations.count != is->rotations.count)
            return "a node doesn't move as long as the original's";
        if (!_stricmp(is->texture->name(), g_default_texture_name))
            return "a texture of it isn't there";
    }
    return was || is ? "it has another number of nodes than the original" : 0;
}

// The port's own in place of the game's that has just been read, if there's one that can be
static Mesh *own_model(Mesh *games, const char *name)
{
    ByteText path;
    resource_name(&path, 0x1201, 0, name);
    const char *own = games->mesh_kind ? 0 : moon_model_file(path.buffer->text);
    path.release();
    if (!own)
        return games;
    moon_no_fault();
    FileStream file;
    file.construct();
    file.open(own, 1, 0, -1);
    GeometryMesh *made = new_geometry();
    made->name.assign(name);
    const char *fault = file.good() && made->ReadMeshHeader(&file) ? moon_model_fault(games, made) : "";
    file.destruct();
    if (!fault) {
        games->deleting_destructor(1);
        return made;
    }
    if (*fault)
        moon_fault(fault);
    moon_file_refused(own);
    made->deleting_destructor(1);
    return games;
}

extern "C" Mesh *read_mesh_file(const char *name)
{
    moon_no_fault();
    int is_text = 0;
    IndexedFile file;
    file.construct_called();
    if (!open_mesh(file, 0x1201, name, 1)) {
        file.own_finish();
        open_mesh(file, 0x1202, name, 0x41);
        is_text = 1;
    }
    if (!file.good()) {
        file.own_finish();
        if (!open_mesh(file, 0x1201, g_default_mesh_name, 1)) {
            file.own_finish();
            open_mesh(file, 0x1202, g_default_mesh_name, 0x41);
        }
        // The original reads the default mesh as a text source, as that was
        // tried last, so it has none, and what a mod has no mesh for ends it
        else
            is_text = 0;
    }
    if (is_text) {
        read_line(&file);
        if (!_stricmp(g_mesh_line, g_dynamic_name)) {
            TreeMesh *tree = new_tree();
            tree->name.assign(name);
            tree->footprint = 0;
            memset(tree->footprint_heights, 0, sizeof tree->footprint_heights);
            if (!tree->read_text(&file)) {
                tree->deleting_destructor(1);
                file.destruct_called();
                return mesh_instead(name);
            }
            keep(tree, false);
            file.destruct_called();
            return tree;
        }
        GeometryMesh *geometry = new_geometry();
        geometry->footprint = 0;
        memset(geometry->footprint_heights, 0, sizeof geometry->footprint_heights);
        geometry->name.assign(name);
        if (!geometry->read_text(&file) || !geometry->is_whole()) {
            geometry->deleting_destructor(1);
            file.destruct_called();
            return mesh_instead(name);
        }
        if (!geometry->footprint) {
            geometry->footprint = 0x8000;
            geometry->footprint_heights[0] = (short)(int)(geometry->top_height() * 256.0f);
            geometry->cell_flags[0] = 0;
        } else
            geometry->centre_origin();
        geometry->after_text_read();
        geometry->turn_footprint();
        keep(geometry, false);
        file.destruct_called();
        return geometry;
    }
    Mesh *mesh;
    if (kind_of(name) == 0)
        mesh = new_geometry();
    else
        mesh = new_tree();
    mesh->name.assign(name);
    if (!mesh->ReadMeshHeader(&file)) {
        mesh->deleting_destructor(1);
        file.destruct_called();
        return mesh_instead(name);
    }
    mesh = own_model(mesh, name);
    keep(mesh, true);
    file.destruct_called();
    return mesh;
}

extern "C" Mesh *load_mesh(const char *name)
{
    if (!name)
        name = g_default_mesh_name;     // a mod's file that says none
    MeshTable::Entry *found = g_mesh_table.entry(name, hash_ignoring_case(name) % g_mesh_table.bucket_count);
    if (found) {
        Mesh *mesh = found->value;
        mesh->references++;
        return mesh;
    }
    Mesh *mesh = read_mesh_file(name);
    if (!mesh)
        return 0;
    g_mesh_table.at(name) = mesh;
    return mesh;
}
