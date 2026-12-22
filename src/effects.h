// Four classes on the map's object base (src/unit.h): the puffs one object
// leaves behind another (Class_007367d0), what blows up as something comes
// near (Class_00737df8), the turn of a unit's weapon into another
// (Class_0073832c), and Class_00736cf8, a unit that is shown on its own
// tile. src/effects.cpp has their functions; src/kinds.cpp their kinds.
#ifndef E2150_EFFECTS_H
#define E2150_EFFECTS_H

#include "unit.h"
#include "objects.h"
#include "mesh.h"

// A puff (0x14 bytes, from the pool 0x4608d0)
struct Type_00545c30 {
    // A mesh of its owner's, held
    __forceinline void set_mesh(Class_0073ae94 *mesh)
    {
        Class_0073ae94 *old = field_8;
        field_8 = mesh;
        if (field_8)
            ++field_8->field_4;
        if (old)
            old->FUN_005efa20();
    }

    Type_004127b0 field_0;              // where it is
    BYTE field_6;                       // its heading
    BYTE field_7;                       // which of its owner's three meshes it has
    Class_0073ae94 *field_8;            // that mesh, held
    WORD field_c;                       // the ticks it has left
    WORD field_e;                       // of how many
    Type_00545c30 *field_10;            // the one before it
};

// One that leaves puffs behind it (0xb4 bytes, kind 0x80401; from the pool
// 0x460670). Its state goes from 0 to 3, each for so many ticks by its
// entry; in 3, and with the last puff gone, it's over. Of its entry's
// values, +0x54 to +0x5c name the puffs' three meshes and +0x60 to +0x68
// how long each lasts.
class Class_007367d0 : public Class_0072eabc {
public:
    static const Vftable vftable;

    Class_007367d0 *FUN_00544f50();     // the constructor
    Class_007367d0 *FUN_00544fc0(unsigned flags);   // slot 3, the deleting destructor
    int FUN_00545070(unsigned entry);   // slot 6: made of an entry
    void FUN_00545110();                // slot 14
    int FUN_00545160(Class_0073d078 *stream);   // slot 1: read
    int FUN_005454d0(Class_0073d078 *stream);   // slot 2: written
    void FUN_005456e0(int a);           // slot 303: seen by those who see what it follows
    int FUN_00545710(int a);            // slot 40: a tick
    void FUN_00545c30();                // a puff left where it is
    void FUN_00545d10();                // the ticks to the next
    void FUN_00545d80(Class_00730aec *object);  // an object to follow
    void FUN_00545fb0(const Type_004127b0 *position, int a);    // moved: a puff left once
                                        // it's far enough from the last, unless a
    void FUN_005460e0();                // bits of +0x7c set
    void FUN_005460f0();
    void FUN_00546100();
    void FUN_00546110();
    void FUN_00546120();
    void FUN_00546130();                // to go on for as long as it's told
    void FUN_00546170();                // and begun again
    void FUN_005461a0();                // to be over with its last puff
    void FUN_005461d0();                // the mark its entry names left on the ground

    __forceinline void finish()
    {
        field_78 = 3;
        field_74 &= ~3;
        field_7c = 100000;
        field_80 = 100000;
    }

    Type_00545c30 *field_70;            // its puffs, the last first
    BYTE field_74;                      // bits: 1 state 2 leads to 0, 2 to 4 (which lasts),
                                        // 4 its puffs stay where they are, 8 it goes with
                                        // what it follows, 0x10 and turns with it, 0x20
                                        // seen by those who see that
    int field_78;                       // its state
    int field_7c;                       // the ticks left in it
    int field_80;                       // the ticks to the next puff
    Type_004127b0 field_84;             // where the last was left
    Class_00730aec *field_8c;           // what it follows, held
    int field_90;                       // which of the meshes the last had
    Type_004127b0 field_94;             // where what it follows was
    BYTE field_9a;                      // the angle from that to it, less that one's heading
    WORD field_9c;                      // how far that is, and
    WORD field_9e;                      // how much higher it is
    Class_0073ae94 *field_a0[3];        // the puffs' meshes, held
};

// A unit (0xf4 bytes, kind 0x80101) shown at its tile as 0x50 (0x547ad0)
class Class_00736cf8 : public Class_0072b6fc {
public:
    static const Vftable vftable;

    Class_00736cf8 *FUN_00546280();     // the constructor
    Class_00736cf8 *FUN_005462a0(unsigned flags);   // slot 3, the deleting destructor
    int FUN_005462d0(int x, int y, int z, int facing, int a);   // slot 13: put at a tile
    void FUN_00546330(int a);           // slot 16: off the map
    void FUN_00546370(int a);           // slot 318
};

// What stands on the map without being a unit, an artefact's base among
// others (0x74 bytes, kind 0x201; src/scenery.cpp)
class Class_00733060 : public Class_007372b8 {
public:
    static const Vftable vftable;

    Class_00733060 *FUN_004bdae0();     // the constructor
    void FUN_004bdb30();                // the destructor
    int FUN_004bdb40(Class_0073d078 *stream);   // slot 1: read
    int FUN_004bdb80(Class_0073d078 *stream);   // slot 2: written
    Class_00733060 *FUN_004bdb00(unsigned flags);   // slot 3, the deleting destructor
    void FUN_004bdd90();                // slot 5
    int FUN_004bdbf0(unsigned entry);   // slot 6: made of an entry
    int FUN_004be0d0(int x, int y, unsigned layer, int facing, int a);  // slot 13: at a tile
    void FUN_004bdda0(int a);           // slot 16: taken away
    int FUN_004bf160(const Type_004127b0 *from, Type_004127b0 *out);    // slot 23: the
    int FUN_004bf260(const Type_004127b0 *from, Type_004127b0 *out);    // slot 24: nearest
                                        // of its mesh's slots from 24, and from 28, and which
    Class_00730aec *FUN_004bf000(int amount, int kinds);    // slot 64: what it leaves, there
    int FUN_004be4b0(int x, int y, int layer, int facing);  // slot 290: moved to a tile
    void FUN_004bdbc0();                // slot 291
    int FUN_004be020();                 // slot 297
    void FUN_004bee90(int a);           // slot 318: its tiles shown
    void FUN_004be4f0();                // slot 319
    void FUN_004be9c0(int what, int x, int y, int layer, int facing);   // slot 326: what
                                        // stands on its tiles set
    int FUN_004be030();                 // what it's shown as, by its entry's +0x54

    // Of a bridge (its entry's bit 0x100), of a broken one (0x200)
    int FUN_004be510(int x, int y, int facing, WORD height, BYTE kind);     // put at a tile
    void FUN_004be560(int what, int x, int y, int facing);
    void FUN_004be810(int what, int x, int y, int facing);
    int FUN_004c0040();                 // whether it's a bridge, a wall or another of the kinds
                                        // that join
    void FUN_004c0080(WORD layers);     // seen by more players: shown, if the one here's among them
    void FUN_004c0eb0(Type_006fe590 *out);  // as the text the console makes it of
    void FUN_004c0f20(BYTE direction);  // its +0x68 set
    void FUN_004c0f30(int x, int y, int height, int way);   // the corners of its tile no higher
                                        // than under it, but at an end, by its way
    void FUN_004c0400();                // the bridges beside it, each told
    void FUN_004c0610(int side);        // one to be beside it, on a side: its piece chosen again
    void FUN_004c0710();
    // Of a wall (bit 2)
    void FUN_004bf750();                // its piece chosen again, by the walls beside it
    void FUN_004bf850();                // and theirs, of each beside it

    // Whether a place is where a vehicle docks, and which way it turns (0x45b130)
    int FUN_004bfe60(const Type_004127b0 *place, int on, int *facing, int *height);
    int FUN_004bfb40(Type_004127b0 *place, int on, int *facing);    // where one goes to (0x45bc10)

    BYTE field_68;                      // 0xff at first
    BYTE unknown_69[3];
};

// One that looks every 11 ticks for something on its tile (0x78 bytes, kind
// 0x10201), which its slot 327 is told of
class Class_00737df8 : public Class_00733060 {
public:
    virtual int FUN_0054feb0(Class_0072b6fc *object);   // destroys it

    static const Vftable vftable;

    Class_00737df8 *FUN_0054faf0();     // the constructor
    void FUN_0054fb40();                // the destructor
    Class_00737df8 *FUN_0054fb10(unsigned flags);   // slot 3, the deleting destructor
    int FUN_0054fb50(Class_0073d078 *stream);   // slot 1: read
    int FUN_0054fb90(Class_0073d078 *stream);   // slot 2: written
    void FUN_0054fbd0(int what, unsigned x, unsigned y, unsigned layer, unsigned facing);
                                        // slot 326: shown on its footprint's tiles
    int FUN_0054fdb0(int a);            // slot 40: a tick
    int FUN_0054fec0(int x, int y, unsigned layer, Class_0072b6fc **found);     // whether
                                        // something is there, held: on the ground, and on
                                        // the tile or within 0xc0 of this one

    BYTE field_6c;                      // the ticks to the next look
    BYTE unknown_6d[3];
};

// A weapon turned into another (0x88 bytes, kind 0x1002): in the weapon's
// place while its mesh's animation runs, half before the change (state 0)
// and half after it (2), with the new one's time between (1)
class Class_0073832c : public Class_0072f50c {
public:
    static const Vftable vftable;

    Class_0073832c *FUN_005507a0();     // the constructor
    Class_0073832c *FUN_005507d0(unsigned flags);   // slot 3, the deleting destructor
    int FUN_00550800(Class_0073d078 *stream);   // slot 1: read
    int FUN_00550880(Class_0073d078 *stream);   // slot 2: written
    int FUN_00550920(int a);            // slot 40: a tick
    void FUN_00550db0(Class_0072b6fc *unit, int which, int place, int entry, int other);
                                        // put on a unit in the place of one of its weapons
    int FUN_00550f10();                 // the entry of the first thing it holds, or -1
    int FUN_00550f50();                 // and of the second (both in src/production.cpp)
    void FUN_00551060(Class_00730aec *part, BYTE *a, BYTE *b);  // slot 32: of itself, by
    void FUN_00551080(Class_00730aec *part, Type_004127b0 *position);   // slot 31: what
                                        // it's on

    int field_68;                       // its state; -1 at first
    int field_6c;                       // its place on the unit
    unsigned field_70;                  // what changes: 1 the weapon, 2 the one on it
    int field_74;                       // the new weapon's entry, or -1
    int field_78;                       // and the one's on it
    int field_7c;                       // the ticks in state 1: the two's values 0x14
};

#endif
