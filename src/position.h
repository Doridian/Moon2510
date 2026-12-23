// A position, three words (src/unit.h, src/array.h)
#ifndef E2150_POSITION_H
#define E2150_POSITION_H

#include <windows.h>

class Class_0073d078;

// A word's high byte, read as a byte: Lost Souls' compiler does that to any
// `>> 8` of a word in memory, ours only when told
static __forceinline int high_byte(const WORD &word)
{
    return ((const BYTE *)&word)[1];
}

// Three words (constructor 0x4127b0, which clears them): a unit's at +0x28,
// which 0x536f20 copies out. The scripts read each one's high byte, and the
// third's top 3 bits (0x4b5fe0, 0x4b6000, 0x4b6020, 0x536e90 and its two
// neighbours).
class Type_004127b0 {
public:
    Type_004127b0();
    // Cleared or set inline
    __forceinline Type_004127b0(WORD x, WORD y, WORD z) : field_0(x), field_2(y), field_4(z) {}

    // Copied and added to, out of line where the game calls these and inline
    // elsewhere (copy, add)
    Type_004127b0 *FUN_0042cb30(const Type_004127b0 *other);
    void FUN_00418d30(const Type_004127b0 *other);
    void FUN_00413220(const Type_004127b0 *other);      // copied too, nothing returned
    __forceinline void copy(const Type_004127b0 &other)
    {
        field_0 = other.field_0;
        field_2 = other.field_2;
        field_4 = other.field_4;
    }
    __forceinline void add(const Type_004127b0 &other)
    {
        field_0 += other.field_0;
        field_2 += other.field_2;
        field_4 += other.field_4;
    }
    void clear()
    {
        field_0 = 0;
        field_2 = 0;
        field_4 = 0;
    }

    // Its words, the height without its layer, out of line
    WORD FUN_00544f20();
    WORD FUN_00544f30();
    WORD FUN_00544f40();

    // The tile it's on, and its layer (0 the surface, 1 the tunnels)
    int tile_x() const { return high_byte(field_0); }
    int tile_y() const { return high_byte(field_2); }
    int layer() const { return field_4 >> 13; }

    int FUN_006ff8e0(Class_0073d078 *stream);   // read from a stream; 1
    int FUN_006ff930(Class_0073d078 *stream);   // written to one; 1
    int FUN_006ff990(Class_0073d078 *stream);   // read, as 0x6ff8e0
    // Left alone until its words are given; and 0x44b790, which gives them
    enum Unset { unset };
    __forceinline Type_004127b0(Unset) {}
    // From another, word by word
    __forceinline Type_004127b0(const Type_004127b0 *other)
        : field_0(other->field_0), field_2(other->field_2), field_4(other->field_4) {}
    Type_004127b0 *FUN_0044b790(WORD x, WORD y, WORD z);

    WORD field_0;
    WORD field_2;
    WORD field_4;
};

// Three words read by a function of their own: at a building's +0x84 and
// +0x90 (0x416cf0), at +0x2a8 of what the AI has in a level (0x57a710), which
// writes them as Type_004127b0, and in another class
class Type_006ff990 {
public:
    Type_006ff990() : field_0(0), field_2(0), field_4(0) {}

    int FUN_006ff990(Class_0073d078 *stream);   // read from a stream; 1
    __forceinline void copy(const Type_006ff990 &other)
    {
        field_0 = other.field_0;
        field_2 = other.field_2;
        field_4 = other.field_4;
    }

    short field_0;
    short field_2;
    short field_4;
};

// Three bytes: a unit's at +0x2e, after its position (0x476a50)
class Type_006ff9e0 {
public:
    int FUN_006ff9e0(Class_0073d078 *stream);   // read from a stream; 1
    int FUN_006ffa30(Class_0073d078 *stream);   // written to one; 1
    void LS_005593f0(const Type_006ff9e0 *from);    // made another's

    BYTE field_0;
    BYTE field_1;
    BYTE field_2;
};

// A RECT that saves itself: a level's edges (0x55d340)
class Type_006ffa90 : public RECT {
public:
    int FUN_006ffa90(Class_0073d078 *stream);   // read from a stream; 1
    int FUN_006ffaf0(Class_0073d078 *stream);   // written to one; 1
};

// A position handed over by value: the copy constructor, which VC6 calls where
// it's pushed, is 0x42cb30 (Type_004127b0's here), whose address its name gives
// to tools/hook.py
struct Type_0042cb30 {
#ifdef PORT
    Type_0042cb30(const Type_0042cb30 &other)
        : field_0(other.field_0), field_2(other.field_2), field_4(other.field_4) {}
#else
    Type_0042cb30(const Type_0042cb30 &other);
#endif
    const Type_004127b0 *position() const { return (const Type_004127b0 *)this; }

    WORD field_0;
    WORD field_2;
    WORD field_4;
};
// (a macro: VC6 doesn't inline a function in such an argument)
#define by_value(position) (*(const Type_0042cb30 *)&(position))

#endif
