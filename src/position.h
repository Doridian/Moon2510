// A position, three words (src/unit.h, src/array.h)
#ifndef E2150_POSITION_H
#define E2150_POSITION_H

#include <windows.h>

class Stream;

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
class Position {
public:
    Position();
    // Cleared or set inline
    __forceinline Position(WORD x, WORD y, WORD z) : x(x), y(y), z(z) {}

    // Copied and added to, out of line where the game calls these and inline
    // elsewhere (copy, add)
    Position *FUN_0042cb30(const Position *other);
    void FUN_00418d30(const Position *other);
    void assign(const Position *other);                 // copied too, nothing returned
    __forceinline void copy(const Position &other)
    {
        x = other.x;
        y = other.y;
        z = other.z;
    }
    __forceinline void add(const Position &other)
    {
        x += other.x;
        y += other.y;
        z += other.z;
    }
    void clear()
    {
        x = 0;
        y = 0;
        z = 0;
    }

    // Its words, the height without its layer, out of line
    WORD FUN_00544f20();
    WORD FUN_00544f30();
    WORD FUN_00544f40();

    // The tile it's on, and its layer (0 the surface, 1 the tunnels)
    int tile_x() const { return high_byte(x); }
    int tile_y() const { return high_byte(y); }
    int layer() const { return z >> 13; }

    int read(Stream *stream);                   // read from a stream; 1
    int write(Stream *stream);                  // written to one; 1
    int FUN_006ff990(Stream *stream);           // read, as 0x6ff8e0
    // Left alone until its words are given; and 0x44b790, which gives them
    enum Unset { unset };
    __forceinline Position(Unset) {}
    // From another, word by word
    __forceinline Position(const Position *other)
        : x(other->x), y(other->y), z(other->z) {}
    Position *FUN_0044b790(WORD x, WORD y, WORD z);

    WORD x;
    WORD y;
    WORD z;
};

// Three words read by a function of their own: at a building's +0x84 and
// +0x90 (0x416cf0), at +0x2a8 of what the AI has in a level (0x57a710), which
// writes them as Position, and in another class
class Type_006ff990 {
public:
    Type_006ff990() : field_0(0), field_2(0), field_4(0) {}

    int FUN_006ff990(Stream *stream);           // read from a stream; 1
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
class Angles {
public:
    int read(Stream *stream);                   // read from a stream; 1
    int write(Stream *stream);                  // written to one; 1
    void LS_005593f0(const Angles *from);           // made another's

    BYTE heading;
    BYTE field_1;
    BYTE field_2;
};

// A RECT that saves itself: a level's edges (0x55d340)
class SavedRect : public RECT {
public:
    int read(Stream *stream);                   // read from a stream; 1
    int write(Stream *stream);                  // written to one; 1
};

// A position handed over by value: the copy constructor, which VC6 calls where
// it's pushed, is 0x42cb30 (Position's here), whose address its name gives
// to tools/hook.py
struct Type_0042cb30 {
#ifdef PORT
    Type_0042cb30(const Type_0042cb30 &other)
        : field_0(other.field_0), field_2(other.field_2), field_4(other.field_4) {}
#else
    Type_0042cb30(const Type_0042cb30 &other);
#endif
    const Position *position() const { return (const Position *)this; }

    WORD field_0;
    WORD field_2;
    WORD field_4;
};
// (a macro: VC6 doesn't inline a function in such an argument)
#define by_value(position) (*(const Type_0042cb30 *)&(position))

#endif
