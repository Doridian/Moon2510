// What a mesh's text source says (the .msh files' other form), as the readers
// of 0x601000 to 0x603fff keep it until its nodes are made
#ifndef E2150_MESHTEXT_H
#define E2150_MESHTEXT_H

#include "mesh.h"

extern "C" char *DAT_009dc4d8;          // the line read last, from its first character
extern "C" int __stdcall FUN_005ef9a0(Class_0073d078 *stream);  // reads the next

// A pair of texture coordinates, v up from the bottom
struct Type_0073b010 {
    float u() const { return field_0[0]; }
    float v() const { return field_0[1]; }
    void set(float u, float v)
    {
        field_0[0] = u;
        field_0[1] = v;
    }

    float field_0[2];
};

class __declspec(novtable) Class_0073b010 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073b010 *FUN_006086b0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_00608510();                // the destructor

    typedef Type_0073b010 Element;
    void set_size(int size)
    {
        array_set_size(this, size);
    }

    Type_0073b010 *field_4;
    int field_8;
    int field_c;
    int field_10;
};

// A face: its three positions, texture coordinates and normals, by their
// numbers, and its texture's (0x28 bytes)
struct Type_0073b000 {
    int field_0[3];
    int field_c[3];                     // -1: none
    int field_18[3];
    int field_24;
};

class __declspec(novtable) Class_0073b000 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073b000 *FUN_006086f0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_00608540();                // the destructor

    typedef Type_0073b000 Element;
    void set_size(int size)
    {
        array_set_size(this, size);
    }

    Type_0073b000 *field_4;
    int field_8;
    int field_c;
    int field_10;
};

// A node's vertex: the position, texture coordinates and normal it's made
// of, and its own number (0x10 bytes)
struct Type_0073afe8 {
    void set(int position, int coordinate, int normal, int number)
    {
        field_0 = position;
        field_4 = coordinate;
        field_8 = normal;
        field_c = number;
    }

    int field_0;
    int field_4;
    int field_8;
    int field_c;
};

class __declspec(novtable) Class_0073afe8 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073afe8 *FUN_00608670(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_006084e0();                // the destructor

    typedef Type_0073afe8 Element;
    void FUN_004741c0(int size, int step, int free);    // the size

    Type_0073afe8 *field_4;
    int field_8;
    int field_c;
    int field_10;
};

// The heights of the levels above a node, while 0x6041c0 looks for the
// mesh's top
class __declspec(novtable) Class_0073b030 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073b030 *FUN_00608730(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef float Element;
    // The size (MFC's SetSize), out of line
    void FUN_006c5cd0(int size, int step, int free);

    float *field_4;
    int field_8;
    int field_c;
    int field_10;
};

// A block of them, from its first line (the count) to its closing brace: 0
// if it isn't as it should be. y is the other way round in the file.
extern "C" int __stdcall FUN_006015f0(Class_0073d078 *stream, Class_0073afb4 *positions);
extern "C" int __stdcall FUN_00601830(Class_0073d078 *stream, Class_0073b010 *coordinates);
extern "C" int __stdcall FUN_00601a50(Class_0073d078 *stream, Class_0073afb4 *normals);

extern "C" int __stdcall FUN_00601c90(Class_0073d078 *stream, Class_0073b000 *faces);

// A kind of slot, by the two letters a Line has for it
struct Type_00751538 {
    const char *field_0;
    int field_4;                        // how many a mesh can have
    int field_8;                        // the first one's number, less 1
    int field_c;                        // kept as floats too (field_1c)
    int field_10;                       // the spot lights' points: their node is marked
};
extern "C" const Type_00751538 DAT_00751538[17];

// Orders the faces by texture, for qsort
extern "C" int __cdecl FUN_006012a0(const Type_0073b000 *a, const Type_0073b000 *b);

#endif
