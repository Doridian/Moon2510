// The game's array of counted references (0x14 bytes; constructor inline,
// 0x46c640; 25 stores of its vtable): the shape of MFC's CArray, its
// elements counted references (src/counted.h). A player's part holds its
// buildings in one (+0x2c), a building the ones it carries (+0x158).
#ifndef E2150_ARRAY_H
#define E2150_ARRAY_H

#include <string.h>
#include "counted.h"

// Another of the arrays (0x14 bytes; vtable 0x733c60, its first three slots
// Class_0072bcd4's): the AI's five at +0x14c (0x579570 stores the vtable
// inline). What it holds isn't known yet.
class Class_00733c60 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004159c0(int a);
    virtual int FUN_00474150(int a);
    virtual Class_00733c60 *FUN_004d2160(unsigned flags);  // the deleting destructor

    BYTE unknown_4[0x14 - 4];
};

// An element let go of: its object released, out of line (__thiscall on the
// element; called as __fastcall, the element in ECX)
extern "C" void __fastcall FUN_00497010(Class_0073d150 **element);

class Class_0072bcd4 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004159c0(int a);
    virtual int FUN_00474150(int a);
    virtual Class_0072bcd4 *FUN_00416340(unsigned flags);  // the deleting destructor

    // The size; grow, unless -1, the step it grows by; release: the
    // elements let go of when it shrinks (the part's 0x4cbae0 and 0x4ca940)
    void FUN_0056cee0(int size, int grow, int release);

    // One element let go of and the rest moved down, as the game has it
    // inline (MFC's RemoveAt with a count of one)
    void remove_at(int index)
    {
        int move = field_8 - (index + 1);
        let_go(&field_4[index], 1);
        if (move)
            memcpy(&field_4[index], &field_4[index + 1], move * sizeof *field_4);
        field_8--;
    }

    // The next live element after index (field_4's bit 0 set), the ones no
    // longer live let go of on the way; false at the end. Inline in the
    // game, on the slot that holds the array, which it reads again after
    // each removal.
    static bool next_live(Class_0072bcd4 **slot, int &index)
    {
        Class_0072bcd4 *array = *slot;
        if (!array || index >= array->field_8 || ++index >= array->field_8)
            return false;
        while (!(array->field_4[index]->field_4 & 1)) {
            array->remove_at(index);
            array = *slot;
            if (index >= array->field_8)
                return false;
        }
        return true;
    }

    Class_0073d150 **field_4;           // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by

private:
    static void let_go(Class_0073d150 **elements, int count)
    {
        for (; count--; elements++)
            FUN_00497010(elements);
    }
};

// The grid's cells' arrays (Class_00733c70, 0x14 bytes; constructor 0x56cbb0):
// the same template with another element type. Its users have the release
// inline where Class_0072bcd4's call 0x497010.
class Class_00733c70 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004159c0(int a);
    virtual int FUN_00474150(int a);
    virtual Class_00733c70 *FUN_004d0e60(unsigned flags);  // the deleting destructor

    void remove_at(int index)
    {
        int move = field_8 - (index + 1);
        let_go(&field_4[index], 1);
        if (move)
            memcpy(&field_4[index], &field_4[index + 1], move * sizeof *field_4);
        field_8--;
    }

    static bool next_live(Class_00733c70 **slot, int &index)
    {
        Class_00733c70 *array = *slot;
        if (!array || index >= array->field_8 || ++index >= array->field_8)
            return false;
        while (!(array->field_4[index]->field_4 & 1)) {
            array->remove_at(index);
            array = *slot;
            if (index >= array->field_8)
                return false;
        }
        return true;
    }

    Class_0073d150 **field_4;           // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by

private:
    static void let_go(Class_0073d150 **elements, int count)
    {
        for (; count--; elements++)
            release(*elements);
    }
};

// The map's grid: 64 by 64 cells of four tiles each way, each an array of
// the objects in it (0 while it has none); by y * 64 + x
const int GRID_WIDTH = 64;
extern "C" Class_00733c70 *DAT_009cc8b8[GRID_WIDTH * GRID_WIDTH];

// By cell, a byte for each of the 16 players: whether the player has a
// stake in the cell (GetNumberOfUnits counts only those cells)
extern "C" BYTE DAT_0088a0a0[GRID_WIDTH * GRID_WIDTH][16];
// By cell, in the two layers (0 and 1, as IsPointLocated_450 and
// CreateArtefact take them): players' bits (a player's at its +0x30)
extern "C" WORD DAT_00767f70[2][GRID_WIDTH][GRID_WIDTH];

#endif
