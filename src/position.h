// A position, three words (src/unit.h, src/array.h)
#ifndef E2150_POSITION_H
#define E2150_POSITION_H

#include <windows.h>

class Class_0073d078;

// Three words (constructor 0x4127b0, which clears them): a unit's at +0x28,
// which 0x536f20 copies out. The scripts read each one's high byte, and the
// third's top 3 bits (0x4b5fe0, 0x4b6000, 0x4b6020, 0x536e90 and its two
// neighbours).
class Type_004127b0 {
public:
    Type_004127b0();
    // Cleared or set inline
    Type_004127b0(WORD x, WORD y, WORD z) : field_0(x), field_2(y), field_4(z) {}

    // Copied and added to, out of line where the game calls these and inline
    // elsewhere (copy, add)
    Type_004127b0 *FUN_0042cb30(const Type_004127b0 *other);
    void FUN_00413220(const Type_004127b0 *other);
    void FUN_00418d30(const Type_004127b0 *other);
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

    // The tile it's on, and its layer (0 the surface, 1 the tunnels)
    int tile_x() const { return field_0 >> 8; }
    int tile_y() const { return field_2 >> 8; }
    int layer() const { return field_4 >> 13; }

    int FUN_006ff8e0(Class_0073d078 *stream);   // read, and
    int FUN_006ff930(Class_0073d078 *stream);   // written: 1

    WORD field_0;
    WORD field_2;
    WORD field_4;
};

#endif
