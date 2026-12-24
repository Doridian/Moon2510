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
class __declspec(novtable) Class_0073ae50 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073ae50 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void destruct();                    // the destructor

    typedef TextureImage Element;
    void FUN_0061b020(int size, int step, int free);    // the size, as Class_0073af94's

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
    Class_0073ae50 field_10;
};
class __declspec(novtable) Class_0073ae60 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073ae60 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Type_0073ae60 Element;

    Type_0073ae60 *elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// A texture, kept by name (0x5ece90 makes or finds one; 0x60 bytes)
class Texture {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Texture *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    __forceinline void construct();     // src/textures.cpp
    int release_reference();            // a reference given up: how many are left
    void FUN_005ed3a0();                // each of its images let go of by the renderer (0x61aaf0)
    // Which image a number asks for: its bits 0 to 11 and 12 to 23 as the
    // texture is wide and high, 24 to 27 the side
    int FUN_00569a10(unsigned number);
    void FUN_00569a50(unsigned number); // a use of it over: after the last, let go of
    __forceinline int image(unsigned side, int b, int c) const
    {
        return side >> field_1b << field_1a | b << field_19 | c << field_18;
    }
    __forceinline int image(unsigned number) const
    {
        return image(number >> 24 & 0xf, number >> 12 & field_10, number & field_c);
    }
    // One of its images taken for what's drawn next (0: none), with the
    // detail it's wanted at, 0x1000 all of it
    void use(int image, unsigned detail);
    void FUN_005ed3d0();                // field_44 from its first image's flags
    void FUN_005ed670(unsigned a, unsigned b, unsigned c);      // field_c to field_1b, for
                                        // so many images
    const char *name() const { return field_5c.buffer->text; }

    int references;                     // the references
    int field_8;                        // how many are writing its pixels: once none is, the
                                        // renderer lets go of its image, to take it anew
    unsigned field_c;                   // the bits that count of the third part of an image's
    unsigned field_10;                  // number, of the second,
    unsigned field_14;                  // and of the first, the side
    BYTE field_18;                      // where the three parts of an image's number go in it:
    BYTE field_19;                      // see image() in src/renderer.h (0x5ed670 sets these)
    BYTE field_1a;
    BYTE field_1b;
    Class_0073ae50 texture_images;      // its images
    Class_0073ae60 field_30;
    DWORD texture_flags;                // the .tex's flags: 8 and 0x20 its u moves by DAT_009dcfe4;
                                        // 0x40 not lit; 0x80 its faces drawn last
    BYTE unknown_48[0x54 - 0x48];
    int field_54;                       // 0
    int field_58;                       // 0
    ByteText field_5c;                  // its name
};

// A texture held: an element of the arrays of them (Class_0073ae40's)
struct Type_005ca120 {
    Type_005ca120() { field_0 = 0; }

    Type_005ca120 *FUN_005ca120(unsigned flags);    // the deleting destructor
    __forceinline void destroy()
    {
        if (field_0)
            field_0->release_reference();
    }

    Texture *field_0;
};

// A slot that holds a texture given another (0 for none); the reference
// passes to the slot
inline void set_texture(Texture *&slot, Texture *texture)
{
    if (slot)
        slot->release_reference();
    slot = texture;
}

extern "C" Texture *__stdcall FUN_005ece90(const char *name);
// One made, of so many images, each width by height and all 0; flags 0x80
// gives them alpha. Its name, or 0 for one made up.
extern "C" Texture *__stdcall FUN_005ecb00(int width, int height, int count, unsigned flags,
                                           const char *name);

// The textures there are (vtable 0x73ae20)
class TextureTable {
public:
    virtual unsigned class_bits();
    virtual int FUN_005eda90(int a);
    virtual int FUN_00474150(class Stream *stream);
    virtual TextureTable *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    int FUN_005ec990(const char *name);     // a name's index, or -1
    __forceinline int find(const char *name);
    __forceinline void add(Texture *texture);
    void FUN_00496090(int size, int grow, int release);     // MFC's SetSize

    typedef Texture *Element;

    Texture **elements;                 // the elements, by their names
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
    int (__stdcall *field_14)(Texture **element, Texture *texture);                 // whether the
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
    BYTE field_6;                       // the direction from its first point to its second
    BYTE field_7;                       // the line's tenth value, an angle, 256 a turn; else 0x80
};

// A spot light (ParseMeshLights, 'Light')
struct Type_00602340 {
    float x() const { return field_0[0]; }
    float y() const { return field_0[1]; }

    float field_0[3];                   // its point
    LightColour field_c;                // its colour
    float field_18;                     // the reach: how far its second point is
    DWORD field_1c;                     // the direction to the second point, 0 to 255
    float field_20;                     // tan(half the cone)
    float field_24;                     // the eighth value times half the reach
    float field_28;                     // the second point's rise per unit across
    float field_2c;                     // the ninth value
};

// An omni light (ParseMeshLights, 'Omni')
struct Type_0073ae94_omni {
    float x() const { return field_0[0]; }
    float y() const { return field_0[1]; }

    float field_0[3];                   // its point
    LightColour field_c;                // its colour
    float field_18;                     // how bright
};

class MapObject;

// A place, as 0x605f50 gives it: x, y, z in 1/256, 0x8000 each for none
struct Type_00605f50 {
    short field_0;
    short field_2;
    short field_4;
};

// Four bits for each of a footprint's cells: a 64-bit number, kept where it
// needn't be aligned to 8 bytes
#pragma pack(push, 4)
struct Type_00607220 {
    unsigned __int64 field_0;
};
#pragma pack(pop)

// The meshes' base (vtable 0x73ae94, constructor 0x5ee8b0; 0x370 bytes of
// its own): the header. Its slots 4 and 5 read and write it.
class Mesh {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Mesh *deleting_destructor(unsigned flags);     // the deleting destructor
    virtual int ReadMeshHeader(Stream *stream);
    virtual int FUN_005efdc0(Stream *stream);              // writes it
    // The two kinds' own: drawn, for the object; its omni lights and its
    // spots put into the terrain's; its shadow drawn (0x5c8370's among the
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
    int FUN_005f0030(int slot, int direction, Position *point);
    // A slot by its number, 1 to 49
    MeshSlot &slot(int number) { return mesh_slots[number - 1]; }
    Mesh *construct();                  // the constructor
    void destruct();                    // the destructor

    // An animation's frame count, at least 1
    __forceinline int frames(int animation) const
    {
        int count = ((const BYTE *)&field_14)[3 - animation];
        return count == 0 ? 1 : count;
    }

    int references;                     // the references: 1 at first
    ByteText name;                      // the name
    DWORD mesh_kind;                    // the kind: 0 geometry, 1 tree
    DWORD field_10;                     // the footprint: cell x + 4y is bit 15 - (x + 4y)
    DWORD field_14;                     // the four animations' frame counts, the first in the top byte
    DWORD field_18;                     // their current frames, likewise
    float field_1c[4][3];               // slots 1 to 4 again, as floats
    Type_00602340 field_4c[4];          // the spot lights
    Type_0073ae94_omni field_10c[4];    // the omni lights
    short footprint_heights[16];        // each footprint cell's height, in 1/256
    BYTE field_19c[16];                 // each cell's four flags
    DWORD turned_footprints[4];         // the footprint turned to each facing (0x607220), and its
                                        // corner and size in the top byte
    BYTE unknown_1bc[4];
    Type_00607220 field_1c0[4];         // the cells' flags turned likewise, four bits a cell, the
                                        // first cell's on top; 0xf outside the footprint
    MeshSlot mesh_slots[49];            // the slots, 1 to 49 (the game's +0x1d8 + 8n)
    WORD field_368[4];                  // the top level's extent, in 1/256 (0x6070e0)
};

// A tree's children (vtable 0x73ad18)
class TreeMeshArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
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

    TreeMesh *FUN_005c2920(unsigned flags);        // the deleting destructor
    int FUN_005c9470(Stream *stream);           // its slot 4: reads it
    TreeMesh *construct();              // the constructor
    int FUN_005c9bf0(Stream *stream);           // and slot 5: writes it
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
    int FUN_005c8610(Stream *stream);           // its text source read: 0 if it isn't one
    int FUN_005c8710(Stream *stream);           // a tree of it, from its line on, and its children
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
struct Type_00603300 {
    WORD field_0[3];
    WORD field_6;
};

// Four vertices side by side (0xa0 bytes): each field four floats, a
// vertex's in lane i % 4
struct FourVertices {
    FourVertices() { memset(this, 0, sizeof *this); }

    float positions[3][4];              // the positions
    float normals[3][4];                // the normals
    float u[4];                         // u
    float field_70[4];                  // v
    float field_80[4];                  // 0 in every file
    WORD field_90[4];                   // an earlier vertex with the same normal, or 0xffff
    WORD field_98[4];                   // an earlier vertex at the same position, or 0xffff

    float x(int lane) const { return positions[0][lane]; }
    float y(int lane) const { return positions[1][lane]; }
};

// A shadow: 32 by 32 dots, each of the 32 lines a word, and what they
// cover, in tiles from the mesh's middle
struct Type_00605270 {
    // The triangle's dots set: given in tiles, and in dots
    void FUN_00605270(float x1, float y1, float x2, float y2, float x3, float y3);
    void FUN_00605350(int x1, int y1, int x2, int y2, int x3, int y3);

    DWORD field_0[32];
    float field_80;                     // left
    float field_84;                     // right
    float field_88;                     // top
    float field_8c;                     // bottom
};

// A mesh's shadow by the sun as it faces one way
struct Type_006055d0 {
    Type_00605270 field_0;
    int field_90;                       // the sun's place it was made for (0x5d17b0 gives
                                        // DAT_009db894)
};

// The arrays of a node: faces, vectors (scales and translations, one a
// frame) and matrices (rotations), the shape of MFC's CArray
class Class_0073afa4 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073afa4 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void destruct();                    // the destructor

    typedef Type_00603300 Element;
    void set_size(int size)
    {
        array_set_size(this, size);
    }
    void FUN_0046ae60(int size, int step, int free);    // the size, as Class_0073af94's

    Type_00603300 *elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

struct Type_0073afb4 {
    float x() const { return field_0[0]; }
    float y() const { return field_0[1]; }
    float z() const { return field_0[2]; }
    void set(float x, float y, float z)
    {
        field_0[0] = x;
        field_0[1] = y;
        field_0[2] = z;
    }

    float field_0[3];
};

class __declspec(novtable) Class_0073afb4 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073afb4 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void destruct();                    // the destructor

    typedef Type_0073afb4 Element;
    void set_size(int size)
    {
        array_set_size(this, size);
    }
    void FUN_004bd970(int size, int step, int free);    // the size, as Class_0073af94's
    __forceinline int add(const Type_0073afb4 &element)
    {
        int index = count;
        FUN_004bd970(index + 1, -1, 1);
        elements[index] = element;
        return index;
    }

    Type_0073afb4 *elements;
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
    void FUN_005ede80(float angle);
    void FUN_005edf20(float angle);
    void FUN_005edfc0(float angle);
    // other, then what it did already
    void multiply(const Matrix *other);

    float rows[4][4];                   // a rotation, rows the axes' images
};

class Class_0073af94 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073af94 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Matrix Element;
    // The size (MFC's SetSize with its step, -1 to keep it), out of line;
    // free: the elements given back when the size is 0
    void FUN_00608380(int size, int grow, int free);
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
class Class_0073afc4 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073afc4 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void destruct();                    // the destructor

    typedef FourVertices Element;
    // The size, as Class_0073af94's
    void FUN_00608100(int size, int step, int free);

    FourVertices *elements;             // the vertex blocks
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// The same with the count of vertices in the blocks (vtable 0x73b020; the
// text's reader 0x603300 has one of its own)
class Class_0073b020 : public Class_0073afc4 {
public:
    static const Vftable vftable;

    Class_0073b020 *construct();        // the constructor

    unsigned field_14;                  // the vertices
};

// A node of a geometry mesh (vtable 0x73af84, constructor 0x603f90, 0x94
// bytes)
class MeshNode : public Class_0073afc4 {
public:
    static const Vftable vftable;

    MeshNode *FUN_00603f90();           // the constructor
    __forceinline void construct();
    __forceinline void destruct();
    MeshNode *FUN_00600a90(unsigned flags);        // the deleting destructor: with the
                                        // nodes after it
    int FUN_00607910(Stream *stream);          // reads it and the nodes after it
    __forceinline bool read_vertices(Stream *stream);
    int FUN_00607590(Stream *stream);          // writes them
    __forceinline bool write_vertices(Stream *stream);

    unsigned field_14;                  // the vertices
    BYTE unknown_18[0x24 - 0x18];
    MeshNode *field_24;                 // the next node, or 0
    DWORD node_flags;                   // the levels closed before it (the low byte), and bits:
                                        // 0x200 the barrel, 0x800 it opens a level, 0x1000 << n
                                        // the spot n is on it
    Texture *field_2c;                  // the texture
    Class_0073afa4 field_30;            // the faces
    Class_0073afb4 field_44;            // the scales, one a frame
    Class_0073afb4 field_58;            // the translations, one a frame
    Class_0073af94 field_6c;            // the rotations, one a frame
    DWORD field_80;                     // which animation the frames are of
    float field_84[3];                  // its position when it has no translations
    BYTE field_90;                      // the barrel's angle, 256 a turn (Barrel's radians)
};

// A geometry mesh (vtable 0x73af5c, constructor 0x600980, 0x670 bytes)
class GeometryMesh : public Mesh {
public:
    GeometryMesh *FUN_00600b80(unsigned flags);    // the deleting destructor
    int FUN_006080a0(Stream *stream);          // its slot 4: reads it
    int FUN_006078b0(Stream *stream);          // its slot 5: writes it
    unsigned __stdcall draw(MapObject *object);
    void add_omni_lights(const MapObject *object);
    void add_spot_lights(const MapObject *object);
    void draw_spot_beams(const MapObject *object);

    static const Vftable vftable;

    GeometryMesh *construct();          // the constructor
    // Its text source's footprint: the Boxes, one a cell (src/meshtext.cpp)
    int FUN_00601f30(Stream *stream);
    // Its text source's origin, a corner of its cell, made its middle
    void FUN_00604010();
    // The barrel's angle, or 0 (an argument it doesn't use)
    BYTE FUN_00605f20(int a);
    // A spot light's place, where the barrel it's on is turned to a
    // direction
    void FUN_00605f50(Type_00605f50 *place, int spot, int direction);
    void FUN_006070e0();                // the top level's extent (field_368)
    // and its slots: the Lines, for a node
    int FUN_00602090(Stream *stream, MeshNode *node);
    int FUN_00602340(Stream *stream);           // its lights
    // An Animation for a node: its scales, translations and rotations, one a
    // frame, from the ones the text has
    int FUN_006027a0(Stream *stream, MeshNode *node);
    // An Object and the ones in it, and the nodes they make after node: one
    // for each texture its faces have. closed counts the levels closed
    // since the last node.
    int FUN_00603300(Stream *stream, MeshNode *node, class Class_0073ae40 *textures,
                     DWORD *closed);
    // Its text source read: 0 if it isn't one
    int FUN_00600c60(Stream *stream);
    // and its materials: the textures, held
    int FUN_00600f10(Stream *stream, class Class_0073ae40 *textures);
    double FUN_006041c0();              // its top's height: the highest vertex
    void FUN_00607220();                // the footprint turned to each facing, and the extent
    // The shadow by the sun as it faces one way, made if it isn't yet or
    // the sun has moved: a reference and what it covers; 0 without one
    Texture *FUN_006055d0(int facing, int sun, float *left, float *right, float *top,
                          float *bottom);
    void draw_shadow(int facing, int sun);      // that shadow made
    void FUN_00605bd0();                // the shadow under it, from above

    Texture *field_370;                 // the shadow from above, or 0
    Texture *field_374[4];              // the sun's, by facing, or 0
    Type_006055d0 field_384[4];
    DWORD field_5d4;                    // the levels closed after the last node
    MeshNode field_5d8;                 // the first node
};

#endif
