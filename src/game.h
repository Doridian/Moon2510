// The object at DAT_00767a68 (Class_00730f90, 0x81c bytes; constructor
// 0x47b4b0), made as a game starts (0x46328d, 0x464725, 0x4695dc) and
// destroyed as it ends. Only what our code calls or reads is declared.
#ifndef E2150_GAME_H
#define E2150_GAME_H

#include <windows.h>
#include "string.h"

class Class_0073a940;
class Class_00733b90;
class Class_00733594;
class Class_0072b6fc;
class Class_0073d150;
class Class_0072c744;
class Class_0073d078;
struct Vftable;

// Its base: the vtable and one word (constructor 0x6ffb60). The counted
// base, Class_0073d150, shares four of its six slots.
class Class_0073d138 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_006ffb90(Class_0073d078 *stream);   // read from a stream: field_4
    virtual int FUN_006ffbb0(Class_0073d078 *stream);   // written to one
    virtual Class_0073d138 *FUN_006ef080(unsigned flags);  // the deleting destructor
    virtual void FUN_006ffb70();
    virtual void FUN_006ffb80();

    static const Vftable vftable;

    Class_0073d138 *FUN_006ffb60();     // the constructor

    DWORD field_4;                      // 0 at first
};

// The slots are written by tools/vtable.py (00730f90 0073d138)
class Class_00730f90 : public Class_0073d138 {
public:
    virtual int FUN_0047cfa0();
    virtual int FUN_0047e0b0(int a);
    virtual int FUN_0047d950(int a);
    virtual int FUN_0047d9a0(int a, int b);
    virtual int FUN_00482ac0(int a);
    virtual int FUN_004827c0(int a, int b);
    virtual int FUN_004834b0();
    virtual int FUN_00483980(int a, int b);
    virtual int FUN_00483cc0(int a);
    virtual int FUN_00487c60(int a, int b);
    virtual int FUN_00487c80(int a, int b, int c);
    virtual int FUN_00487e70(int a, int b);
    virtual int FUN_00487f10(int a, int b);
    virtual int FUN_00488410(int a, int b);
    virtual int FUN_00488420(int a, int b);
    virtual int FUN_00488430(int a, int b);
    virtual int FUN_004880f0(int a, int b);
    virtual int FUN_004882c0(int a, int b);
    virtual int FUN_0048a3a0(int a, int b, int c, int d);
    virtual int FUN_00481a20();  // arguments unknown
    virtual int FUN_004834d0(int a, int b);
    virtual int FUN_00488d60();  // arguments unknown
    virtual int FUN_004889f0(int a, int b);
    virtual int FUN_004834c0();  // arguments unknown
    virtual int FUN_00481e10(int a);
    virtual int FUN_00481c60();  // arguments unknown
    virtual int FUN_0048a390();

    // Text to the console in a level: SetConsoleText2's, and with a colour,
    // SetConsoleTextCol2's
    void FUN_0048e370();                // 0x571440's, as a mission ends
    // The interface told of a change in diplomacy between two players, by
    // number: 0 allied, 1 neutral, 2 enemies, 3 an alliance offered, 4 one
    // refused (as src/diplomacy.cpp passes them)
    void FUN_0048f790(int number, int other, int change);
    void FUN_0048e460(Class_0073a940 *level, const char *text);
    void FUN_0048e840(Class_0073a940 *level, int colour, const char *text);
    Class_00733b90 *FUN_0047e0a0();     // a player's part, its +8: 0x5884b0 acts for it alone
    void FUN_00489990(const Type_006fe590 &text);   // 0x5723f0's
    void FUN_0048e690(Class_0073a940 *level, const Type_006fe590 &text);    // SetConsoleText's
    void FUN_0048e990(Class_0073a940 *level, int colour, const Type_006fe590 &text);  // SetConsoleTextCol's
    void FUN_004895e0(Class_00733594 *unit, Class_0073d150 *object);   // 0x4c6130's
    void FUN_0047d650(Class_00733b90 *part);        // 0x4030e0's: its +8 set
    void FUN_0047f9e0(Class_0072b6fc *unit);        // 0x410030's: its level's bit in +0x2d4
    void FUN_0047fe50(Class_0073d150 *object);      // 0x5b55a0's, with its flag set
    void FUN_0047fe00(Class_0073d150 *object);      // 0x5b55a0's, with it clear

    // What a player's part (src/part.cpp) tells it while it's shown
    void FUN_004892c0(Class_0072c744 *building);    // a building added
    void FUN_00489310(Class_0072c744 *building);    // and removed
    void FUN_00489490(Class_0073d150 *object);      // one of +0x30's or +0x284's added
    void FUN_004894d0(Class_0073d150 *object);      // and removed
    void FUN_00489510(Class_0072c744 *building, int a);
    void FUN_00489560();
    void FUN_00489570(Class_00733594 *unit);        // a unit with a list added
    void FUN_004895c0(Class_0073d150 *unit);        // and removed
    void FUN_004897c0(Class_0072b6fc *vehicle, int kind, int a);    // a vehicle added
    void FUN_00489820(Class_0072b6fc *vehicle);     // and removed
    void FUN_00489840(int item, int a);             // a research item done
    void FUN_004899d0(int id, int other, int change);   // a production record changed
    void FUN_00489a40(int id);                      // and added
    void FUN_00489aa0(Class_0072b6fc *unit, int a);
    void FUN_00489b50();                            // the player's labs changed
    void FUN_00489ba0(int entry, int enabled);      // a building enabled or not
    void FUN_005e4480(int item, int enabled);       // a research item: it does nothing

    BYTE unknown_8[0x2e0 - 8];
    int field_2e0;                      // while set, Defeat says nothing of other players
    BYTE unknown_2e4[0x81c - 0x2e4];
};

extern "C" Class_00730f90 *DAT_00767a68;

#endif
