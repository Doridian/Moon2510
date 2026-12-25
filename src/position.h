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

// Three words, cleared by the constructor: x and y in 256ths of a tile, and the
// height, whose top 3 bits are the layer. The scripts see each one's high byte.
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
    int FUN_006ff990(Stream *stream);           // read, as read does
    // Left alone until its words are given; and what gives them out of line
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

// Three words read by a function of their own, and written as a Position: a
// building's beam's two ends (BuildingBeam::own_read) and the point the
// computer attacks (PartAi::own_read)
class Type_006ff990 {
public:
    Type_006ff990() : x(0), y(0), z(0) {}

    int FUN_006ff990(Stream *stream);           // read from a stream; 1
    __forceinline void copy(const Type_006ff990 &other)
    {
        x = other.x;
        y = other.y;
        z = other.z;
    }

    short x;
    short y;
    short z;
};

// The way an object is turned, three bytes: 0x100 is all the way round
class Angles {
public:
    int read(Stream *stream);                   // read from a stream; 1
    int write(Stream *stream);                  // written to one; 1
    void LS_005593f0(const Angles *from);           // made another's

    BYTE heading;
    BYTE tilt;
    BYTE roll;
};

// A RECT that saves itself: a level's edges
class SavedRect : public RECT {
public:
    int read(Stream *stream);                   // read from a stream; 1
    int write(Stream *stream);                  // written to one; 1
};

// A position handed over by value: the copy constructor, which VC6 calls where
// it's pushed, is Position's out of line one, which tools/hook.py gives it by
// this class's name
struct PositionArgument {
#ifdef PORT
    PositionArgument(const PositionArgument &other)
        : x(other.x), y(other.y), z(other.z) {}
#else
    PositionArgument(const PositionArgument &other);
#endif
    const Position *position() const { return (const Position *)this; }

    WORD x;
    WORD y;
    WORD z;
};
// (a macro: VC6 doesn't inline a function in such an argument)
#define by_value(position) (*(const PositionArgument *)&(position))

#endif
