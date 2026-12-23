// The marks on the map's tiles (src/marks.cpp): what the interface draws
// over the terrain where an order would go, where the builders and the
// buildings waiting will work, how far the buildings reach. A mark is 5 bits
// of a tile's word (DAT_008dc8a0), from 22 on the surface and from 27 in
// the tunnels, that picks its picture from DAT_00a30474.
#ifndef E2150_MARKS_H
#define E2150_MARKS_H

#include <windows.h>
#include "array.h"
#include "position.h"

class Class_00733b90;
class Class_00730aec;
class Class_0072c744;
class Class_0072b6fc;
class Class_0072d2e4;
class Class_00735bc4;
class Class_00732688;
class Class_0072dd94;
class Type_0046b560;

// The marks' pictures, by the mark
extern "C" int DAT_00a30474[63];        // cleared with each level; 0x53d720 and the editor fill it

// How far a building reaches (0x10 bytes; 0x53de20)
struct Type_00544a00 {
    Type_004127b0 field_0;              // the tile, and its layer
    int field_8;                        // two distances, in tiles: Type_00417cb0's
    int field_c;                        // field_e8 and field_ec
};

// Them (0x14 bytes)
class __declspec(novtable) Class_0073679c {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00544110(Class_0073d078 *stream);
    virtual int FUN_00544230(Class_0073d078 *stream);
    virtual Class_0073679c *FUN_00544ee0(unsigned flags);   // the deleting destructor

    static const Vftable vftable;

    void FUN_00544a00(int size, int grow, int release);     // MFC's SetSize

    typedef Type_00544a00 Element;

    Type_00544a00 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// Its base
class Class_007367ac { public: static const Vftable vftable; };

// What one order marks (0x6c bytes; constructor 0x5376c0)
class __declspec(novtable) Class_00736760 {
public:
    virtual Class_00736760 *FUN_00537720(unsigned flags);   // the deleting destructor

    static const Vftable vftable;

    Class_00736760 *FUN_005376c0();     // the constructor
    __forceinline void construct();     // and inline
    __forceinline void destroy();       // the destructor, inline
    void LS_00538400();                 // the destructor
    Class_00736760 *FUN_005377f0(const Class_00736760 *from);   // the assignment

    int field_4;                        // what it marks: 0 a building, 1 a tile a building's
                                        // vehicle goes to, 2 a work's place, 3 and on lists of points
                                        // (0x5432c0)
    int field_8;                        // whose place it is: 0 its own
    Class_0072dd94 *field_c;            // the command, held
    Class_00730aec *field_10;           // the building's entry, held
    int field_14;                       // the tile,
    int field_18;
    int field_1c;                       // its layer,
    int field_20;                       // the direction
    int field_24;                       // what 0x428600, 0x41e4c0 or 0x43fc90 says of it
    int field_28;                       // the marks: where it can be,
    int field_2c;                       // and where it can't
    Class_0072cd10 field_30;            // the tiles; each one's third word how it is
    int field_44;
    BYTE field_48;
    Type_004127b0 field_4a;             // the two ends,
    Type_004127b0 field_50;
    Type_004127b0 field_56;             // and where the builder is,
    int field_5c;                       // its direction, or -1
    Type_004127b0 field_60;             // the tile marked last
    Class_00730aec *field_68;           // the target, held
};

// The marks (0x14 bytes; constructor 0x53f090)
class __declspec(novtable) Class_00736768 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00543ec0(Class_0073d078 *stream);
    virtual int FUN_00544090(Class_0073d078 *stream);
    virtual Class_00736768 *FUN_00537df0(unsigned flags);   // the deleting destructor

    static const Vftable vftable;

    Class_00736768 *FUN_0053f090();     // the constructor: empty
    void FUN_005449b0();                // the destructor
    void FUN_00544640(int size, int grow, int release);     // MFC's SetSize
    __forceinline void remove_at(int index);

    typedef Class_00736760 Element;
    Class_00736760 *field_4;            // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// Its base
class Class_00736778 { public: static const Vftable vftable; };

// One unit's, or the player's buildings ordered (0x30 bytes; constructor
// 0x537d20)
class __declspec(novtable) Class_00736764 {
public:
    virtual Class_00736764 *FUN_00537d50(unsigned flags);   // the deleting destructor

    static const Vftable vftable;

    Class_00736764 *FUN_00537d20();     // the constructor
    Class_00736764 *FUN_00537e60(const Class_00736764 *from);   // the assignment

    int field_4;                        // 0 the player's, 1 a unit's commands', 2 where a
                                        // building's vehicles gather
    int field_8;                        // how many of the marks are of the unit's command
                                        // being carried out
    Class_0072b6fc *field_c;            // the unit, held
    int field_10;
    int field_14;
    int field_18;
    Class_00736768 field_1c;
};

// Them all (0x14 bytes)
class __declspec(novtable) Class_0073678c {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00544300(Class_0073d078 *stream);
    virtual int FUN_005444f0(Class_0073d078 *stream);
    virtual Class_0073678c *FUN_005383f0(unsigned flags);   // the deleting destructor

    static const Vftable vftable;

    void FUN_00544be0(int size, int grow, int release);     // MFC's SetSize
    typedef Class_00736764 Element;
    __forceinline void remove_at(int index);
    __forceinline void remove_all();

    Class_00736764 *field_4;            // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// Its base
class Class_007367bc { public: static const Vftable vftable; };

// Where the interface shows an order's place: a building's to be put, a
// line's, an area's (0xac bytes; vtable 0x736788; the game's +0x3c)
class __declspec(novtable) Type_005381f0 {
public:
    virtual Type_005381f0 *FUN_005382e0(unsigned flags);    // the deleting destructor


    Type_005381f0 *FUN_005381f0();      // the constructor
    void FUN_00538460();                // the destructor
    void LS_005398b0(Class_0073a940 *level);    // what's in a level let go of

    void FUN_005389c0();                // all of them again, the pictures too
    void FUN_00538a60();                // nothing held any more
    void FUN_00538b30(Class_00733b90 *part);    // another player's part's
    void FUN_00538cf0(Class_0073a940 *level);

    // An order's place begun: layers, the layers it can be in; command, its
    // type. By kind, 0 to 9: 3 and 4 a bridge two tiles wide and one
    // (0x4402b0, 0x4403e0), 7 from one tile to another, 8 a building's, 9 a
    // builder's
    void FUN_00539180(BYTE layers, int shown, int a);
    void FUN_00539290(BYTE layers, int command);
    void FUN_005392d0(BYTE layers, int command);
    void FUN_00539310(BYTE layers);
    void FUN_005393b0(BYTE layers);
    void FUN_00539450(BYTE layers);
    void FUN_00539490(BYTE layers);
    void FUN_005394d0(BYTE layers, int command);
    void FUN_00539510(int entry, BYTE layers);
    void FUN_00539600(Class_00730aec *builder, BYTE layers);
    // A command's marks and which builders it's for
    void FUN_005396c0(int command, int *a, BYTE *kinds, int *mark, int *other,
                      Class_00730aec *builder);

    int FUN_00539a20(int x, int y, int layer, int keys, int a, int b);     // the cursor to
                                        // show over a tile
    // The marks where a building can be put, by its tile and layer: whether
    // it was given
    int FUN_0053ae20(int x, int y, int layer);
    void FUN_0053b390();                // the building turned
    void FUN_0053b500();                // no longer shown
    // Where it is: the tile; the two; and with the entry and the direction
    void FUN_0053b9a0(Type_004127b0 *tile);
    void FUN_0053ba90(Type_004127b0 *from, Type_004127b0 *to);
    void FUN_0053b9d0(int *entry, Type_004127b0 *tile, int *direction);

    // Marked, or no longer
    void FUN_0053bd80(Class_0072cd10 *tiles, int layer, int mark, int other, int on);
    void FUN_0053c190(Class_0072cd10 *tiles, int layer, int on);
    void FUN_0053c300(Class_0072cd10 *tiles, int layer, int on);
    // The same where a mark needs a kind of ground: by kinds, bits
    void FUN_0053bad0(RECT edges, int border, Class_0072cd10 *tiles,
                      int layer, int a, int kinds);     // found, not marked
    void FUN_0053be70(RECT edges, int border, Class_0072cd10 *tiles,
                      int a, int kinds, int mark, int other, int on);
    void FUN_0053c430(RECT edges, int border,
                      const Type_004127b0 *from, const Type_004127b0 *to, int layer, int a,
                      int kinds, int other, int mark, int on);
    // The two rectangles left of one between two corners as the corner at tile moves by a side
    void FUN_0053c770(RECT edges, int border, const Type_004127b0 *from, const Type_004127b0 *to,
                      int layer, const Type_004127b0 *tile, int side, int a, int kinds, int other,
                      int mark, int on);
    void FUN_0053ca20(const RECT *edges, Class_00730aec *building, const Type_004127b0 *tile,
                      int direction, int how, int on);
    void FUN_0053d0b0(const Type_004127b0 *tile, int how, int on);
    void FUN_0053d140(Class_00730aec *object, Type_004127b0 *tile, int mark, int on);
    void FUN_0053d270(int on);          // the tiles in field_60 a bridge can begin at

    void FUN_0053d410();                // the order's place again
    int FUN_0053d500();                 // whether it has a place yet
    void FUN_0053d590();                // forgotten: placed again the next time
    void FUN_0053d5a0();                // every 10 or 15 calls: brought up to date
    void FUN_0053d720();                // the marks' pictures

    // The rectangle the player drags drawn, or taken away
    void FUN_0053d860(int drawn, const Type_004127b0 *from, const Type_004127b0 *to, int camera,
                      BYTE keys);
    void FUN_0053d8b0(int drawn, const Type_004127b0 *from, const Type_004127b0 *to, BYTE keys);
    void FUN_0053dab0(int drawn, const Type_004127b0 *from, const Type_004127b0 *to, int camera,
                      BYTE keys);

    void FUN_0053dc90();                // the buildings' reach shown or not,
    void FUN_0053dd60(int found);       // and again
    void FUN_0053de20();                // and found
    void FUN_0053e2b0(int on);
    void FUN_0053e350(const Type_00544a00 *source, int distance, int mark);
    void FUN_0053e480();                // the marks of the ground's bit 19 shown or not
    void FUN_0053e5b0(int on);
    void FUN_0053e6f0();                // the orders shown or not,
    void FUN_0053e7d0();                // and every unit's
    void FUN_0053ea40();                // brought up to date, what's selected having changed
    void FUN_0053f0b0(Class_00736764 *orders);
    void FUN_0053f9f0(Class_0072b6fc *unit, Class_00736764 *orders);    // what it does of itself
    void FUN_0053f480(Class_00736760 *mark, const Type_0046b560 *ordered, int a);
    void FUN_0053f690(Class_0072b6fc *unit, Class_00736764 *orders);
    int FUN_0053ff90(Class_00730aec *unit, Class_0072dd94 *command, int a, Class_00736760 *mark);
    // A builder's command, and that of one that lays
    int FUN_005401a0(Class_0072d2e4 *builder, Class_0072dd94 *command, int now,
                     Class_00736760 *mark);
    int FUN_00540820(Class_00735bc4 *layer, Class_0072dd94 *command, int now,
                     Class_00736760 *mark);
    void FUN_00540ac0(Class_0072b6fc *unit, Class_00736764 *orders);
    BYTE FUN_00540cf0();                // the orders again: bit 0 one new, 1 one gone
    // One's: the player's orders from the orbit, and a unit's commands
    BYTE FUN_00540f60(Class_00736764 *orders);
    BYTE FUN_005414e0(Class_00736764 *orders);
    // A carrier's own target and tiles marked too
    void FUN_00542430(Class_00736764 *orders, BYTE *found);
    int FUN_005429d0(Class_0072d2e4 *builder, Class_00736760 *mark, BYTE *gone);
    int FUN_00542b10(Class_00735bc4 *layer, Class_00736760 *mark, BYTE *gone);
    // The same for a unit that carries: its target, or the tiles it takes
    // from and brings to (marks 9, 10 and 11)
    int FUN_00542ca0(Class_00732688 *unit, Class_00736760 *mark, BYTE *gone);
    BYTE FUN_00543110(Class_00736764 *orders);
    void FUN_00543220(int on);
    void FUN_00543280(Class_00736764 *orders, int on);
    void FUN_005432c0(Class_00736760 *mark, int on);
    void FUN_005437a0(BYTE what);
    // Where a building of kind 7 can be, in the rectangle
    void FUN_005439c0(const RECT *tiles, int layer, int direction, int on);
    void FUN_00543cf0(int a);

    __forceinline void mark_orders(int on);
    __forceinline void mark_all(int on);
    __forceinline void mark_building(int on);
    __forceinline void mark_between(int on);
    __forceinline void show();
    __forceinline int waits() const;
    __forceinline void clear_found();

    int field_4;                        // how many calls of 0x53d5a0 before it does its work
    BYTE field_8;                       // the order's place's kind, 0 to 9 (0x539180 on)
    BYTE field_9;                       // the layers it can be in: 1, 2 or 3 for both
    int field_c;                        // whether 0's is shown
    int field_10;
    BYTE field_14;
    int field_18;                       // the mark, where it can be
    int field_1c;                       // and where it can't
    Class_00733b90 *field_20;           // the part shown
    BYTE field_24;                      // how far the order's come: 0 none
    Class_0072cd10 field_28;            // the tiles; each one's third word how it is
    Type_004127b0 field_3c;             // the tile, and its layer
    Type_004127b0 field_42;             // the other end's
    BYTE field_48;                      // what 0x428600 and the like said of the tile
    int field_4c;                       // the entry of the building held
    int field_50;                       // saved, and not seen used
    Class_00730aec *field_54;           // one of it, held
    int field_58;                       // its direction, 0 to 3
    Class_00730aec *field_5c;           // 9's builder, held
    Type_006ffa90 field_60;                    // the tiles the camera shows
    int field_70;                       // whether the buildings' reach is shown
    Class_0073679c field_74;
    int field_88;                       // and the ground's bit 19
    int field_8c;                       // and the orders,
    int field_90;                       // every unit's
    Class_0073678c field_94;
    int field_a8;                       // how many of the player's buildings are ordered
};

// A mark and the lot of them written to a stream and read from one
extern "C" Class_0073d078 *__stdcall FUN_005379a0(Class_0073d078 *stream, Class_00736760 *mark);
extern "C" Class_0073d078 *__stdcall FUN_00537b40(Class_0073d078 *stream, Class_00736760 *mark);
extern "C" Class_0073d078 *__stdcall FUN_00538560(Class_0073d078 *stream, Type_005381f0 *marks);
extern "C" Class_0073d078 *__stdcall FUN_00538790(Class_0073d078 *stream, Type_005381f0 *marks);

#endif
