// The regions a level's tiles are in, which ways are found through
// (src/tiles.cpp has the search's parts, src/level.cpp's destructor).
#ifndef E2150_REGION_H
#define E2150_REGION_H

#include <windows.h>
#include "array.h"

class MapRegion;

// An element of the arrays of them (0x63b4f0's): a region held, which the
// game hands out by value
struct Type_0063b4f0 {
    Type_0063b4f0() : region(0) {}
    Type_0063b4f0(MapRegion *region) : region(region) {}
    ~Type_0063b4f0();
#ifdef PORT
    // `there ? one : Type_0063b4f0()` makes a copy where VC6 makes none: held
    inline Type_0063b4f0(const Type_0063b4f0 &other);
#endif
    void set(MapRegion *region);

    MapRegion *region;
};

// An array of regions, MFC's CArray (0x14 bytes; vtable 0x732c54): a
// vehicle's at +0x140, those its route goes through
class __declspec(novtable) RegionArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual RegionArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_0063b4f0(int size, int grow, int release);     // SetSize
    void add(MapRegion *region);                // MFC's Add
    void add_inline(MapRegion *region);         // the same with its SetSize inline

    // MFC's RemoveAt with a count of one, the element's destructor called
    __forceinline void remove_at(int index)
    {
        int move = count - (index + 1);
        HeldReference *gone = (HeldReference *)&elements[index];
        for (int count = 1; count; count--, gone++)
            gone->deleting_destructor(0);
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        this->count--;
    }

    // One made in a function, empty
    __forceinline void start()
    {
        set_vftable(this, &vftable);
        elements = 0;
        grow_by = 0;
        room = 0;
        count = 0;
    }

    typedef Type_0063b4f0 Element;
    Type_0063b4f0 *elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// Numbers of two bytes (0x14 bytes; vtable 0x733d80)
class __declspec(novtable) Class_00733d80 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_00733d80 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_00525b90(int size, int grow, int release);     // MFC's SetSize

    __forceinline void remove_at(int index)
    {
        int move = count - (index + 1);
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        count--;
    }

    short *elements;                    // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

extern "C" void *__stdcall FUN_00461960(unsigned size);
extern "C" void __stdcall FUN_00461aa0(void *region);

// A region of the map (0x50 bytes; vtable 0x73a9c8, made in 0x562fb0): tiles
// of one kind of ground that a vehicle can go between, in a sector of 16 by
// 16 tiles
class MapRegion : public Counted {
public:
    static const Vftable vftable;

    MapRegion *FUN_00562b30(unsigned flags);        // the deleting destructor (slot 0)
    void FUN_00562d50(int index, int closed);       // the way to a neighbour closed, or opened
    int FUN_00562d90(const MapRegion *region); // which neighbour it is; 0 too if none

    // They come from a pool of theirs
    static void *operator new(size_t size) { return FUN_00461960(size); }
    static void operator delete(void *region) { FUN_00461aa0(region); }
    __forceinline MapRegion(int x, int y, BYTE kind, const RECT &edges);
    __forceinline MapRegion() {}

    // One beside it added: the way there, 14 bits, and LINK_*
    __forceinline void link(MapRegion *region, short way);
    // One beside it taken out
    __forceinline void unlink(int index)
    {
        field_28.remove_at(index);
        field_3c.remove_at(index);
    }
    // Which of them it is, or -1
    __forceinline int find(const MapRegion *region) const
    {
        int i = field_28.count;
        while (--i >= 0)
            if (field_28.elements[i].region == region)
                break;
        return i;
    }

    int field_8;                        // a tile of it: x,
    int field_c;                        // and y
    BYTE field_10;                      // bit 0: in the tunnels; bits 1 and 2 the kind of
                                        // ground, as bits 3 to 5 of a unit's values' +0x98;
                                        // bit 7: cleared by 0x55cdb0
    BYTE unknown_11;
    WORD field_12;                      // how far it is from where the search began
    WORD field_14;                      // the search that saw it last
    RECT field_18;                      // its edges
    RegionArray field_28;               // the regions beside it, and
    Class_00733d80 field_3c;            // a number for each
};

__forceinline MapRegion::MapRegion(int x, int y, BYTE kind, const RECT &edges)
{
    construct();
    field_8 = x;
    field_c = y;
    field_10 = kind;
    field_14 = 0;
    field_18 = edges;
    field_28.start();
    set_vftable(&field_3c, &Class_00733d80::vftable);
    field_3c.elements = 0;
    field_3c.grow_by = 0;
    field_3c.room = 0;
    field_3c.count = 0;
    set_vftable(this, &vftable);
}

inline Type_0063b4f0::~Type_0063b4f0()
{
    if (region)
        region->less();
}

#ifdef PORT
inline Type_0063b4f0::Type_0063b4f0(const Type_0063b4f0 &other) : region(other.region)
{
    if (region)
        region->more();
}
#endif

__forceinline void Type_0063b4f0::set(MapRegion *region)
{
    MapRegion *old = this->region;
    this->region = region;
    if (region)
        region->more();
    if (old)
        old->less();
}

inline void destruct_elements(Type_0063b4f0 *elements, int count)
{
    for (; count; count--, elements++)
        if (elements->region)
            elements->region->release_reference();
}

inline void RegionArray::add(MapRegion *region)
{
    int index = count;
    FUN_0063b4f0(index + 1, -1, 1);
    elements[index].set(region);
}

// What the number of a region beside another has beside the way's length
enum {
    LINK_LENGTH = 0x3fff,
    LINK_STOP = 0x4000,                 // by a building's transport,
    LINK_CLOSED = 0x8000                // and not that way
};

__forceinline void MapRegion::link(MapRegion *region, short way)
{
    int index = field_3c.count;
    field_3c.FUN_00525b90(index + 1, -1, 1);
    field_3c.elements[index] = way;
    field_28.add(region);
}

inline void RegionArray::add_inline(MapRegion *region)
{
    int index = count;
    array_set_size(this, index + 1);
    elements[index].set(region);
}

// The regions of each sector, by y (the tunnels' after the surface's 16) and
// x; and by layer, kind (0 on the ground, 1 afloat or in the air), y and x,
// which of its sector's a tile is in, from 1, or 0 for none
extern "C" RegionArray DAT_0089a0a0[2 * 16][16];
extern "C" BYTE DAT_0089c8a0[2][2][256][256];

#ifdef PORT
// The original's callers look a tile past the map's edges, too. Before the
// table's start that reads the lists in front of it, where the original finds
// 0 (the high byte of a virtual table's address, or an empty list's elements)
// and a port's addresses give anything: no region is there. Within the table
// a tile past a row's end is the next row's, as in the original.
static inline int region_number_at(int x, int y, int layer, int kind)
{
    int at = ((layer * 2 + (kind & 1)) * 256 + y) * 256 + x;
    if (at < 0 || at >= (int)sizeof DAT_0089c8a0)
        return 0;
    int number = (&DAT_0089c8a0[0][0][0][0])[at];
    return number <= DAT_0089a0a0[y / 16 + layer * 16][x / 16].count ? number : 0;
}
#endif

static __forceinline MapRegion *region_at(int x, int y, int layer, int kind)
{
#ifdef PORT
    int number = region_number_at(x, y, layer, kind);
    return number ? DAT_0089a0a0[y / 16 + layer * 16][x / 16].elements[number - 1].region : 0;
#else
    return (DAT_0089c8a0[layer][kind & 1][y][x]
        ? (const Type_0063b4f0 &)DAT_0089a0a0[y / 16 + layer * 16][x / 16]
              .elements[DAT_0089c8a0[layer][kind & 1][y][x] - 1]
        : (const Type_0063b4f0 &)Type_0063b4f0(0)).region;
#endif
}

extern "C" DWORD g_tiles[256][256];             // by tile, y first: what's there

// Whether one can go from a tile one step a way: a tile has the bits of four
// ways, the others are its neighbours'
static __forceinline int is_open(int x, int y, int layer, int way)
{
    int column = x;
    int row = y;
    if (way == 1 || way == 6)
        column++;
    if (way == 7)
        column--;
    if (way == 7 || way == 2 || way == 6)
        row++;
    return g_tiles[row][column] & 1 << (way % 2 + (way / 4 + layer * 2 + 2) * 2);
}

#endif
