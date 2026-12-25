// The meshes (docs/FORMATS.md, "Meshes"): the base both kinds derive from,
// with the header every .msh starts with, and the geometry's nodes. Only
// what our code reads or writes is a field; the bytes between are unknown_.
#ifndef E2150_MESH_H
#define E2150_MESH_H

#include <windows.h>
#include "array.h"
#include "string.h"
#include "stream.h"
#include "port.h"

struct TextureImage;                    // an image (src/renderer.h)

// A texture's images (0x14 bytes, CArray's shape)
class __declspec(novtable) TextureImageArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual TextureImageArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void destruct();                    // the destructor

    typedef TextureImage Element;
    void set_size(int size, int step, int free);        // the size, as MatrixArray's

    TextureImage *elements;             // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// What a texture has besides, never filled in: elements with a block and
// images of their own
struct Type_0061b330 {
    void destruct();                    // the destructor

    BYTE *field_0;
};
struct Type_0073ae60 {
    BYTE unknown_00[0xc];
    Type_0061b330 field_c;
    TextureImageArray field_10;
};
class __declspec(novtable) Class_0073ae60 {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual Class_0073ae60 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Type_0073ae60 Element;

    Type_0073ae60 *elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// A texture, kept by name (find_texture makes or finds one; 0x60 bytes)
class Texture {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual Texture *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    __forceinline void construct();     // src/textures.cpp
    int release_reference();            // a reference given up: how many are left
    void forget_uploads();              // each of its images let go of by the renderer
                                        // (TextureImage::forget_upload)
    // Which image a number asks for: its bits 0 to 11 and 12 to 23 as the
    // texture is wide and high, 24 to 27 the side
    int image_index(unsigned number);
    void release_image(unsigned number); // a use of it over: after the last, let go of
    __forceinline int image(unsigned side, int b, int c) const
    {
        return side >> field_1b << first_shift | b << second_shift | c << third_shift;
    }
    __forceinline int image(unsigned number) const
    {
        return image(number >> 24 & 0xf, number >> 12 & second_mask, number & third_mask);
    }
    // One of its images taken for what's drawn next (0: none), with the
    // detail it's wanted at, 0x1000 all of it
    void use(int image, unsigned detail);
    void find_flags();                  // field_44 from its first image's flags
    void set_image_counts(unsigned a, unsigned b, unsigned c);  // third_mask to field_1b, for
                                        // so many images
    const char *name() const { return texture_name.buffer->text; }

    int references;                     // the references
    int writers;                        // how many are writing its pixels: once none is, the
                                        // renderer lets go of its image, to take it anew
    unsigned third_mask;                // the bits that count of the third part of an image's
    unsigned second_mask;               // number, of the second,
    unsigned first_mask;                // and of the first, the side
    BYTE third_shift;                   // where the three parts of an image's number go in it:
    BYTE second_shift;                  // see image() in src/renderer.h (set_image_counts sets these)
    BYTE first_shift;
    BYTE field_1b;
    TextureImageArray texture_images;   // its images
    Class_0073ae60 field_30;
    DWORD texture_flags;                // the .tex's flags: 8 and 0x20 its u moves by g_texture_clock;
                                        // 0x40 not lit; 0x80 its faces drawn last
    BYTE unknown_48[0x54 - 0x48];
    int field_54;                       // 0
    int field_58;                       // 0
    ByteText texture_name;              // its name
};

// A texture held: an element of the arrays of them (TextureArray's)
struct HeldMeshTexture {
    HeldMeshTexture() { texture = 0; }

    HeldMeshTexture *deleting_destructor(unsigned flags);  // the deleting destructor
    __forceinline void destroy()
    {
        if (texture)
            texture->release_reference();
    }

    Texture *texture;
};

// A slot that holds a texture given another (0 for none); the reference
// passes to the slot
inline void set_texture(Texture *&slot, Texture *texture)
{
    if (slot)
        slot->release_reference();
    slot = texture;
}

extern "C" Texture *__stdcall find_texture(const char *name);
// One made, of so many images, each width by height and all 0; flags 0x80
// gives them alpha. Its name, or 0 for one made up.
extern "C" Texture *__stdcall make_texture(int width, int height, int count, unsigned flags,
                                           const char *name);

// The textures there are (vtable 0x73ae20)
class TextureTable {
public:
    virtual unsigned class_bits();
    virtual int FUN_005eda90(int a);
    virtual int FUN_00474150(class Stream *stream);
    virtual TextureTable *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    int find_name(const char *name);        // a name's index, or -1
    __forceinline int find(const char *name);
    __forceinline void add(Texture *texture);
    void set_size(int size, int grow, int release);         // MFC's SetSize

    typedef Texture *Element;

    Texture **elements;                 // the elements, by their names
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
    int (__stdcall *comes_before)(Texture **element, Texture *texture);             // whether the
                                        // element comes before the texture
};
extern "C" TextureTable g_texture_table;

// The renderer's scale for texture coordinates (256 under Glide, else 1)
extern "C" float g_texture_scale;

// A light's colour (the game's class gives its parts through inline
// functions, as src/renderer.h's points and colours)
struct LightColour {
    float red() const { return parts[0]; }
    float green() const { return parts[1]; }
    float blue() const { return parts[2]; }
    __forceinline void add(const LightColour &other)
    {
        parts[0] += other.parts[0];
        parts[1] += other.parts[1];
        parts[2] += other.parts[2];
    }

    float parts[3];
};

// A slot (ParseMeshSlots): where something goes, in 1/256; 0x8000 each
// when the mesh has no such slot
struct MeshSlot {
    short point[3];                     // x, y, z
    BYTE direction;                     // the direction from its first point to its second
    BYTE angle;                         // the line's tenth value, an angle, 256 a turn; else 0x80
};

// A spot light (ParseMeshLights, 'Light')
struct SpotLight {
    float x() const { return point[0]; }
    float y() const { return point[1]; }

    float point[3];                     // its point
    LightColour colour;                 // its colour
    float reach;                        // the reach: how far its second point is
    DWORD direction;                    // the direction to the second point, 0 to 255
    float half_cone_tangent;            // tan(half the cone)
    float inner_reach;                  // the eighth value times half the reach
    float rise;                         // the second point's rise per unit across
    float strength;                     // the ninth value
};

// An omni light (ParseMeshLights, 'Omni')
struct OmniLight {
    float x() const { return point[0]; }
    float y() const { return point[1]; }

    float point[3];                     // its point
    LightColour colour;                 // its colour
    float brightness;                   // how bright
};

class MapObject;

// A place, as GeometryMesh::spot_light_place gives it: x, y, z in 1/256, 0x8000 each for none
struct ShortPlace {
    short x;
    short y;
    short z;
};

// Four bits for each of a footprint's cells: a 64-bit number, kept where it
// needn't be aligned to 8 bytes
#pragma pack(push, 4)
struct TurnedCellFlags {
    unsigned __int64 cells;
};
#pragma pack(pop)

// The meshes' base (vtable 0x73ae94, constructor 0x5ee8b0; 0x370 bytes of
// its own): the header. Its slots 4 and 5 read and write it.
class Mesh {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual Mesh *deleting_destructor(unsigned flags);     // the deleting destructor
    virtual int ReadMeshHeader(Stream *stream);
    virtual int write_mesh(Stream *stream);                // writes it
    // The two kinds' own: drawn, for the object; its omni lights and its
    // spots put into the terrain's; its shadow drawn (TreeMesh::draw_scaleable_object's among the
    // trees')
    virtual unsigned __stdcall draw(MapObject *object) = 0;
    virtual void add_omni_lights(const MapObject *object) = 0;
    virtual void add_spot_lights(const MapObject *object) = 0;
    virtual void draw_spot_beams(const MapObject *object) = 0;     // its spots' beams

    static const Vftable vftable;

    int FUN_004a7da0();                 // gives 0, and nobody asks
    int release_reference();            // a reference given up: how many are left
    // A slot's point (its index in field_1e0), turned to a direction
    int point_of_slot(int slot, int direction, Position *point);
    int position_of_slot(int slot, int direction, Position *point);
    // A slot by its number, 1 to 49
    MeshSlot &slot(int number) { return mesh_slots[number - 1]; }
    Mesh *construct();                  // the constructor
    void destruct();                    // the destructor

    // An animation's frame count, at least 1
    __forceinline int frames(int animation) const
    {
        int count = ((const BYTE *)&animation_lengths)[3 - animation];
        return count == 0 ? 1 : count;
    }

    int references;                     // the references: 1 at first
    ByteText name;                      // the name
    DWORD mesh_kind;                    // the kind: 0 geometry, 1 tree
    DWORD footprint;                    // the footprint: cell x + 4y is bit 15 - (x + 4y)
    DWORD animation_lengths;            // the four animations' frame counts, the first in the top byte
    DWORD animation_places;             // their current frames, likewise
    float points_of_slots[4][3];        // slots 1 to 4 again, as floats
    SpotLight spot_lights[4];           // the spot lights
    OmniLight omni_lights[4];           // the omni lights
    short footprint_heights[16];        // each footprint cell's height, in 1/256
    BYTE cell_flags[16];                // each cell's four flags
    DWORD turned_footprints[4];         // the footprint turned to each facing (GeometryMesh::turn_footprint),
                                        // and its corner and size in the top byte
    BYTE unknown_1bc[4];
    TurnedCellFlags turned_cell_flags[4];  // the cells' flags turned likewise, four bits a cell, the
                                        // first cell's on top; 0xf outside the footprint
    MeshSlot mesh_slots[49];            // the slots, 1 to 49 (the game's +0x1d8 + 8n)
    WORD top_extent[4];                 // the top level's extent, in 1/256 (GeometryMesh::find_top_extent)
};

// A tree's children (vtable 0x73ad18)
class TreeMeshArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual TreeMeshArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef class TreeMesh *Element;

    TreeMesh **elements;                // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// A tree: an effect, or several, its children (0x430 bytes; docs/FORMATS.md,
// "Trees")
class TreeMesh : public Mesh {
public:
    static const Vftable vftable;

    TreeMesh *own_deleting_destructor(unsigned flags);  // the deleting destructor
    int own_read_mesh_header(Stream *stream);   // its slot 4: reads it
    TreeMesh *construct();              // the constructor
    int own_write_mesh(Stream *stream);         // and slot 5: writes it
    unsigned __stdcall draw_effect(MapObject *object);          // slot 6: drawn, for the effect
    void add_light(const MapObject *object);            // slot 7: its light put on the ground
    KeptFloat light_now(const class TimedEffect *effect);           // how bright that is now
    // Drawn, by what they are (field_370): 1, 5, 4, 2, 13, 12, 6, 11, 7 and 3
    int draw_explosion(const TimedEffect *effect);
    int draw_flat_explosion(const TimedEffect *effect);
    int draw_mapped_explosion(const TimedEffect *effect);
    int draw_track(const TimedEffect *effect);
    void draw_smoke(const TimedEffect *effect);
    int draw_lightning(const TimedEffect *effect);
    int draw_laser(const TimedEffect *effect);
    int draw_electrical_cannon(const TimedEffect *effect);
    int draw_laser_wall(const TimedEffect *effect);
    void draw_scaleable_object(const TimedEffect *effect);
    int read_text(Stream *stream);              // its text source read: 0 if it isn't one
    int read_tree(Stream *stream);              // a tree of it, from its line on, and its children
    int is_drawn_first();               // whether it's one of three effects (src/scenemeshes.cpp)
    int draw_puff(const struct Puff *puff);                 // drawn for a puff (src/effects.h),
    int draw_kilwater(const Puff *puff);            // and the fourteenth effect

    int effect;                         // which effect, 1 to 14; 0 none
    int light_type;                     // LightType
    int first_frame;                    // Frames: the first,
    int frame_count;                    // how many,
    int columns;                        // and its fourth, fifth and third values
    int rows;
    int ticks_per_frame;
    float column_width;                 // 1 over the fourth
    float row_height;                   // and the fifth
    float size[4];                      // Size: x0, y0, x1, y1
    float size2[4];                     // Size2
    float size_extra;                   // Size's fifth value,
    float half_width;                   // and half its width
    float field_3bc;
    int additive;                       // Additive
    float light[3];                     // Light, by the fourth value
    float colour[3];                    // Color
    float colour_scale;                 // and its alpha
    int alpha_by_ticks;                 // Alpha
    float alpha2;
    float alpha;
    float scale2;                       // Scale
    float scale;
    float position[3];                  // Position
    float position2[3];                 // Position2
    Mesh *mesh;                         // its Mesh,
    ByteText mesh_name;                 // by this name
    Texture *texture;                   // its Texture
    TreeMeshArray children;             // its children
    BYTE unknown_42c[4];
};

// A mesh by its name, held: kept in a table by name, loaded if it isn't there
extern "C" Mesh *__stdcall load_mesh(const char *name);

// A face: three of its node's vertices, and flags (1; 2: it faces up)
struct MeshFace {
    WORD vertices[3];
    WORD face_flags;
};

// Four vertices side by side (0xa0 bytes): each field four floats, a
// vertex's in lane i % 4
struct FourVertices {
    FourVertices() { memset(this, 0, sizeof *this); }

    float positions[3][4];              // the positions
    float normals[3][4];                // the normals
    float u[4];                         // u
    float texture_v[4];                 // v
    float unused_zeros[4];              // 0 in every file
    WORD same_normal[4];                // an earlier vertex with the same normal, or 0xffff
    WORD same_position[4];              // an earlier vertex at the same position, or 0xffff

    float x(int lane) const { return positions[0][lane]; }
    float y(int lane) const { return positions[1][lane]; }
};

// A shadow: 32 by 32 dots, each of the 32 lines a word, and what they
// cover, in tiles from the mesh's middle
struct ShadowPicture {
    // The triangle's dots set: given in tiles, and in dots
    void add_triangle(float x1, float y1, float x2, float y2, float x3, float y3);
    void add_dots_triangle(int x1, int y1, int x2, int y2, int x3, int y3);

    DWORD lines[32];
    float left;                         // left
    float right;                        // right
    float top;                          // top
    float bottom;                       // bottom
};

// A mesh's shadow by the sun as it faces one way
struct SunShadow {
    ShadowPicture picture;
    int sun_place;                      // the sun's place it was made for (draw_sun_shadow gives
                                        // g_sun_place)
};

// The arrays of a node: faces, vectors (scales and translations, one a
// frame) and matrices (rotations), the shape of MFC's CArray
class MeshFaceArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual MeshFaceArray *deleting_destructor(unsigned flags);   // the deleting destructor

    static const Vftable vftable;

    void destruct();                    // the destructor

    typedef MeshFace Element;
    void set_size(int size)
    {
        array_set_size(this, size);
    }
    void set_size_called(int size, int step, int free);  // the size, as MatrixArray's

    MeshFace *elements;                 // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

struct MeshVector {
    float x() const { return numbers[0]; }
    float y() const { return numbers[1]; }
    float z() const { return numbers[2]; }
    void set(float x, float y, float z)
    {
        numbers[0] = x;
        numbers[1] = y;
        numbers[2] = z;
    }

    float numbers[3];
};

class __declspec(novtable) MeshVectorArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual MeshVectorArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void destruct();                    // the destructor

    typedef MeshVector Element;
    void set_size(int size)
    {
        array_set_size(this, size);
    }
    void set_size_called(int size, int step, int free);  // the size, as MatrixArray's
    __forceinline int add(const MeshVector &element)
    {
        int index = count;
        set_size_called(index + 1, -1, 1);
        elements[index] = element;
        return index;
    }

    MeshVector *elements;
    int count;
    int room;
    int grow_by;
};

struct Matrix {
    __forceinline void identity()
    {
        rows[0][0] = 1.0f;
        rows[1][0] = 0.0f;
        rows[2][0] = 0.0f;
        rows[3][0] = 0.0f;
        rows[0][1] = 0.0f;
        rows[1][1] = 1.0f;
        rows[2][1] = 0.0f;
        rows[3][1] = 0.0f;
        rows[0][2] = 0.0f;
        rows[1][2] = 0.0f;
        rows[2][2] = 1.0f;
        rows[3][2] = 0.0f;
        rows[0][3] = 0.0f;
        rows[1][3] = 0.0f;
        rows[2][3] = 0.0f;
        rows[3][3] = 1.0f;
    }
    // Turned by an angle (radians), before what it does already: the rows y
    // and z, x and z, x and y
    void turn_around_x(float angle);
    void turn_around_y(float angle);
    void turn_around_z(float angle);
    // other, then what it did already
    void multiply(const Matrix *other);

    float rows[4][4];                   // a rotation, rows the axes' images
};

class MatrixArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual MatrixArray *deleting_destructor(unsigned flags);     // the deleting destructor

    static const Vftable vftable;

    typedef Matrix Element;
    // The size (MFC's SetSize with its step, -1 to keep it), out of line;
    // free: the elements given back when the size is 0
    void set_size_called(int size, int grow, int free);
    void set_size(int size)
    {
        array_set_size(this, size);
    }

    Matrix *elements;
    int count;
    int room;
    int grow_by;
};

// The array of a node's vertex blocks
class FourVerticesArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual FourVerticesArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void destruct();                    // the destructor

    typedef FourVertices Element;
    // The size, as MatrixArray's
    void set_size(int size, int step, int free);

    FourVertices *elements;             // the vertex blocks
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// The same with the count of vertices in the blocks (vtable 0x73b020; the
// text's reader GeometryMesh::read_objects has one of its own)
class CountedVerticesArray : public FourVerticesArray {
public:
    static const Vftable vftable;

    CountedVerticesArray *construct();  // the constructor

    unsigned vertex_count;              // the vertices
};

// A node of a geometry mesh (vtable 0x73af84, constructor 0x603f90, 0x94
// bytes)
class MeshNode : public FourVerticesArray {
public:
    static const Vftable vftable;

    MeshNode *construct_called();       // the constructor
    __forceinline void construct();
    __forceinline void destruct();
    MeshNode *own_deleting_destructor(unsigned flags);  // the deleting destructor: with the
                                        // nodes after it
    int read(Stream *stream);                  // reads it and the nodes after it
    __forceinline bool read_vertices(Stream *stream);
    int write(Stream *stream);                 // writes them
    __forceinline bool write_vertices(Stream *stream);

    unsigned vertices;                  // the vertices
    BYTE unknown_18[0x24 - 0x18];
    MeshNode *next;                     // the next node, or 0
    DWORD node_flags;                   // the levels closed before it (the low byte), and bits:
                                        // 0x200 the barrel, 0x800 it opens a level, 0x1000 << n
                                        // the spot n is on it
    Texture *texture;                   // the texture
    MeshFaceArray faces;                // the faces
    MeshVectorArray scales;             // the scales, one a frame
    MeshVectorArray translations;       // the translations, one a frame
    MatrixArray rotations;              // the rotations, one a frame
    DWORD animation;                    // which animation the frames are of
    float position[3];                  // its position when it has no translations
    BYTE barrel_angle;                  // the barrel's angle, 256 a turn (Barrel's radians)
};

// A geometry mesh (vtable 0x73af5c, constructor 0x600980, 0x670 bytes)
class GeometryMesh : public Mesh {
public:
    GeometryMesh *own_deleting_destructor(unsigned flags);  // the deleting destructor
    int own_read_mesh_header(Stream *stream);  // its slot 4: reads it
    int own_write_mesh(Stream *stream);        // its slot 5: writes it
    unsigned __stdcall draw(MapObject *object);
    void add_omni_lights(const MapObject *object);
    void add_spot_lights(const MapObject *object);
    void draw_spot_beams(const MapObject *object);

    static const Vftable vftable;

    GeometryMesh *construct();          // the constructor
    // Its text source's footprint: the Boxes, one a cell (src/meshtext.cpp)
    int read_footprint(Stream *stream);
    // Its text source's origin, a corner of its cell, made its middle
    void centre_origin();
    // The barrel's angle, or 0 (an argument it doesn't use)
    BYTE barrel_angle(int a);
    // A spot light's place, where the barrel it's on is turned to a
    // direction
    void spot_light_place(ShortPlace *place, int spot, int direction);
    void find_top_extent();             // the top level's extent (field_368)
    // and its slots: the Lines, for a node
    int read_slots(Stream *stream, MeshNode *node);
    int read_lights(Stream *stream);            // its lights
    // An Animation for a node: its scales, translations and rotations, one a
    // frame, from the ones the text has
    int read_animation(Stream *stream, MeshNode *node);
    // An Object and the ones in it, and the nodes they make after node: one
    // for each texture its faces have. closed counts the levels closed
    // since the last node.
    int read_objects(Stream *stream, MeshNode *node, class TextureArray *textures,
                     DWORD *closed);
    // Its text source read: 0 if it isn't one
    int read_text(Stream *stream);
    // and its materials: the textures, held
    int read_materials(Stream *stream, class TextureArray *textures);
    double top_height();                // its top's height: the highest vertex
    void turn_footprint();              // the footprint turned to each facing, and the extent
    // The shadow by the sun as it faces one way, made if it isn't yet or
    // the sun has moved: a reference and what it covers; 0 without one
    Texture *sun_shadow(int facing, int sun, float *left, float *right, float *top,
                        float *bottom);
    void draw_shadow(int facing, int sun);      // that shadow made
    void make_shadow_from_above();      // the shadow under it, from above

    Texture *shadow_from_above;         // the shadow from above, or 0
    Texture *sun_shadow_textures[4];    // the sun's, by facing, or 0
    SunShadow sun_shadows[4];
    DWORD closed_levels;                // the levels closed after the last node
    MeshNode first_node;                // the first node
};

#endif
