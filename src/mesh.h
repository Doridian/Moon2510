// The meshes (docs/FORMATS.md, "Meshes"): the base both kinds derive from,
// with the header every .msh starts with, and the geometry's nodes. Only
// what our code reads or writes is a field; the bytes between are unknown_.
#ifndef E2150_MESH_H
#define E2150_MESH_H

#include <windows.h>
#include "array.h"
#include "string.h"
#include "stream.h"

// A texture, kept by name (0x5ece90 makes or finds one; 0x60 bytes)
class Class_0073ae70 {
public:
    void FUN_005ed2c0();                // a reference given up
};

extern "C" Class_0073ae70 *__stdcall FUN_005ece90(const char *name);

// The renderer's scale for texture coordinates (256 under Glide, else 1)
extern "C" float DAT_009dd0c0;

// A slot (ParseMeshSlots): where something goes, in 1/256; 0x8000 each
// when the mesh has no such slot
struct Type_00602090 {
    short field_0[3];                   // x, y, z
    BYTE field_6;                       // the direction from its first point to its second
    BYTE field_7;                       // the line's tenth value, else 0x80
};

// A spot light (ParseMeshLights, 'Light')
struct Type_00602340 {
    float field_0[3];                   // its point
    float field_c[3];                   // its colour
    float field_18;                     // the reach: how far its second point is
    DWORD field_1c;                     // the direction to the second point, 0 to 255
    float field_20;                     // tan(half the cone)
    float field_24;                     // the eighth value times half the reach
    float field_28;                     // the second point's rise per unit across
    float field_2c;                     // the ninth value
};

// The meshes' base (vtable 0x73ae94, constructor 0x5ee8b0; 0x370 bytes of
// its own): the header. Its slots 4 and 5 read and write it.
class Class_0073ae94 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073ae94 *FUN_005ee9a0(unsigned flags);  // the deleting destructor
    virtual int ReadMeshHeader(Class_0073d078 *stream);
    virtual int FUN_005efdc0(Class_0073d078 *stream);      // writes it

    int FUN_005efa20();                 // a reference given up: how many are left
    // A slot's point (its index in field_1e0), turned to a direction
    int FUN_005f0100(int slot, int direction, Type_004127b0 *point);
    int FUN_005f0030(int slot, int direction, Type_004127b0 *point);
    // An animation's frame count, at least 1
    __forceinline int frames(int animation) const
    {
        int count = field_14 >> (24 - animation * 8) & 0xff;
        return count == 0 ? 1 : count;
    }

    DWORD field_4;                      // the references: 1 at first
    Type_006fe590 field_8;              // the name
    DWORD field_c;                      // the kind: 0 geometry, 1 tree
    DWORD field_10;                     // the footprint: cell x + 4y is bit 15 - (x + 4y)
    DWORD field_14;                     // the four animations' frame counts, the first in the top byte
    DWORD field_18;                     // their current frames, likewise
    float field_1c[4][3];               // slots 1 to 4 again, as floats
    Type_00602340 field_4c[4];          // the spot lights
    struct {                            // the omni lights (ParseMeshLights, 'Omni')
        float field_0[3];               // its point
        float field_c[3];               // its colour
        float field_18;                 // its value
    } field_10c[4];
    short field_17c[16];                // each footprint cell's height, in 1/256
    BYTE field_19c[16];                 // each cell's four flags
    DWORD field_1ac[4];                 // the footprint turned to each facing (0x607220)
    BYTE unknown_1bc[4];
    DWORD field_1c0[4][2];              // the cells' flags turned likewise, four bits a cell
    Type_00602090 field_1e0[49];        // the slots, 1 to 49 (the game's +0x1d8 + 8n)
    WORD field_368[4];                  // the top level's extent, in 1/256 (0x6070e0)
};

// A mesh by its file's name: found, or read
extern "C" Class_0073ae94 *__stdcall FUN_005ef7a0(const char *name);

// A face: three of its node's vertices, and flags (1; 2: it faces up)
struct Type_00603300 {
    WORD field_0[3];
    WORD field_6;
};

// Four vertices side by side (0xa0 bytes): each field four floats, a
// vertex's in lane i % 4
struct Type_00608100 {
    float field_0[3][4];                // the positions
    float field_30[3][4];               // the normals
    float field_60[4];                  // u
    float field_70[4];                  // v
    float field_80[4];                  // 0 in every file
    WORD field_90[4];                   // an earlier vertex with the same normal, or 0xffff
    WORD field_98[4];                   // an earlier vertex at the same position, or 0xffff
};

// The arrays of a node: faces, vectors (scales and translations, one a
// frame) and matrices (rotations), the shape of MFC's CArray
class Class_0073afa4 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);

    typedef Type_00603300 Element;
    void set_size(int size)
    {
        array_set_size(this, size);
    }

    Type_00603300 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

struct Type_0073afb4 {
    float field_0[3];
};

class Class_0073afb4 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);

    typedef Type_0073afb4 Element;
    void set_size(int size)
    {
        array_set_size(this, size);
    }

    Type_0073afb4 *field_4;
    int field_8;
    int field_c;
    int field_10;
};

struct Type_00608380 {
    float field_0[4][4];                // a rotation, rows the axes' images
};

class Class_0073af94 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);

    // The size (MFC's SetSize with its step, -1 to keep it), out of line;
    // free: the elements given back when the size is 0
    void FUN_00608380(int size, int grow, int free);

    Type_00608380 *field_4;
    int field_8;
    int field_c;
    int field_10;
};

// A node of a geometry mesh (vtable 0x73af84, constructor 0x603f90, 0x94
// bytes): its base the array of its vertex blocks (vtable 0x73afc4)
class Class_0073af84 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073af84 *FUN_00600a90(unsigned flags);  // the deleting destructor

    Class_0073af84 *FUN_00603f90();     // the constructor
    // The vertex blocks' size, as Class_0073af94's
    void FUN_00608100(int size, int grow, int free);
    int FUN_00607910(Class_0073d078 *stream);  // reads it and the nodes after it
    __forceinline bool read_vertices(Class_0073d078 *stream);

    Type_00608100 *field_4;             // the vertex blocks
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
    unsigned field_14;                  // the vertices
    BYTE unknown_18[0x24 - 0x18];
    Class_0073af84 *field_24;           // the next node, or 0
    DWORD field_28;                     // levels closed (the low byte), and bits
    Class_0073ae70 *field_2c;           // the texture
    Class_0073afa4 field_30;            // the faces
    Class_0073afb4 field_44;            // the scales, one a frame
    Class_0073afb4 field_58;            // the translations, one a frame
    Class_0073af94 field_6c;            // the rotations, one a frame
    DWORD field_80;                     // which animation the frames are of
    float field_84[3];                  // its position when it has no translations
    BYTE field_90;                      // the barrel's number
};

// A geometry mesh (vtable 0x73af5c, constructor 0x600980, 0x670 bytes)
class Class_0073af5c : public Class_0073ae94 {
public:
    int FUN_006080a0(Class_0073d078 *stream);  // its slot 4: reads it

    BYTE unknown_370[0x5d4 - 0x370];
    DWORD field_5d4;                    // the levels closed after the last node
    Class_0073af84 field_5d8;           // the first node
};

#endif
