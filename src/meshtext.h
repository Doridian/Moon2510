// What a mesh's text source says (the .msh files' other form), as the readers
// in src/meshtext.cpp keep it until its nodes are made
#ifndef E2150_MESHTEXT_H
#define E2150_MESHTEXT_H

#include "mesh.h"

extern "C" char *g_mesh_line;           // the line read last, from its first character
extern "C" int __stdcall read_mesh_line(Stream *stream);        // reads the next

// A pair of texture coordinates, v up from the bottom
struct TextCoordinates {
    float u() const { return numbers[0]; }
    float v() const { return numbers[1]; }
    void set(float u, float v)
    {
        numbers[0] = u;
        numbers[1] = v;
    }

    float numbers[2];
};

class __declspec(novtable) TextCoordinatesArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual TextCoordinatesArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void destruct();                    // the destructor

    typedef TextCoordinates Element;
    void set_size(int size)
    {
        array_set_size(this, size);
    }

    TextCoordinates *elements;
    int count;
    int room;
    int grow_by;
};

// A face: its three positions, texture coordinates and normals, by their
// numbers, and its texture's (0x28 bytes)
struct TextFace {
    int positions[3];
    int coordinates[3];                 // -1: none
    int normals[3];
    int texture_index;
};

class __declspec(novtable) TextFaceArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual TextFaceArray *deleting_destructor(unsigned flags);   // the deleting destructor

    static const Vftable vftable;

    void destruct();                    // the destructor

    typedef TextFace Element;
    void set_size(int size)
    {
        array_set_size(this, size);
    }

    TextFace *elements;
    int count;
    int room;
    int grow_by;
};

// A node's vertex: the position, texture coordinates and normal it's made
// of, and its own number (0x10 bytes)
struct TextVertex {
    void set(int position, int coordinate, int normal, int number)
    {
        position_index = position;
        coordinate_index = coordinate;
        normal_index = normal;
        this->number = number;
    }

    int position_index;
    int coordinate_index;
    int normal_index;
    int number;
};

class __declspec(novtable) TextVertexArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual TextVertexArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void destruct();                    // the destructor

    typedef TextVertex Element;
    void set_size(int size, int step, int free);        // the size

    TextVertex *elements;
    int count;
    int room;
    int grow_by;
};

// The heights of the levels above a node, while GeometryMesh::top_height looks for the
// mesh's top
class __declspec(novtable) HeightArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual HeightArray *deleting_destructor(unsigned flags);     // the deleting destructor

    static const Vftable vftable;

    typedef float Element;
    // The size (MFC's SetSize), out of line
    void set_size_called(int size, int step, int free);

    float *elements;
    int count;
    int room;
    int grow_by;
};

// A block of them, from its first line (the count) to its closing brace: 0
// if it isn't as it should be. y is the other way round in the file.
extern "C" int __stdcall read_positions(Stream *stream, MeshVectorArray *positions);
extern "C" int __stdcall read_coordinates(Stream *stream, TextCoordinatesArray *coordinates);
extern "C" int __stdcall read_normals(Stream *stream, MeshVectorArray *normals);

extern "C" int __stdcall read_faces(Stream *stream, TextFaceArray *faces);

// A kind of slot, by the two letters a Line has for it
struct SlotKind {
    const char *letters;
    int most;                           // how many a mesh can have
    int first_slot;                     // the first one's number, less 1
    int has_floats;                     // kept as floats too (field_1c)
    int is_spot_light;                  // the spot lights' points: their node is marked
};
extern "C" const SlotKind g_slot_kinds[17];

// Orders the faces by texture, for qsort
extern "C" int __cdecl compare_faces(const TextFace *a, const TextFace *b);

#endif
