// The vehicles that carry another (LSClass_00754f10, kind 0x40c00101) with
// what they hold it by (LSClass_007549f8, kind 0x2002): only in Lost Souls,
// where the scripts' CommandTransporter... natives tell them what to do
// (src/transporter.cpp).
#ifndef E2150_TRANSPORTER_H
#define E2150_TRANSPORTER_H

#include "vehicle.h"
#include "objects.h"

// The mount (0x6c bytes; constructor 0x550020). Its first place holds the
// vehicle carried
class LSClass_007549f8 : public Class_0072e3d8 {
public:
    static const Vftable vftable;

    LSClass_007549f8 *LS_00550020();    // the constructor
    LSClass_007549f8 *LS_00550040(unsigned flags);  // slot 3, the deleting destructor
    int LS_005500b0();                  // slot 37: what it's on's
    Type_004127b0 LS_005500c0();        // where it holds it, by what it's on
    int LS_005501a0();                  // how many ticks it takes to let it down

    // The vehicle carried, or 0
    __forceinline Class_00732688 *carried() { return (Class_00732688 *)FUN_005463a0_s33(0); }
};

class LSClass_00754f10 : public Class_00732688 {
public:
    static const Vftable vftable;

    LSClass_00754f10 *LS_00550240();    // the constructor
    // Its own functions in the bases' slots
    LSClass_00754f10 *LS_005502d0(unsigned flags);  // 3: the deleting destructor
    int LS_00550330(int entry);         // 6: made from a parameter entry
    int LS_00550350(Class_0073d078 *stream);    // 1: read
    int LS_00550430(Class_0073d078 *stream);    // 2: written
    void LS_005504f0();                 // 322: put on the map from a saved game
    int LS_00550550();                  // 398
    void LS_005505a0();                 // 387: seen by its players, and by the carried's
    void LS_005506c0();                 // 14 and 15: let go of by a level
    void LS_00550700(Class_0073a940 *level);
    void LS_005507b0(int a);             // 16
    void LS_00550850();                 // 8
    int LS_00550860();                  // 47: whether it flies
    void LS_00550920(int *cursors);     // 381: what a click on each kind of thing does
    void LS_00550950(Class_00733b90 *part, int b);  // 394, ChangePlayer
    int LS_00550ae0();                  // 399: a tick of its action
    void LS_00551b90();                 // 400: the action asked for taken up
    void LS_00552070();                 // 401: stopped, as its script is
    void LS_00552340(Class_00731024 *commands); // 395: its script's commands added
    int LS_005526d0(int slot);          // 396: whether it can be given a command
    // What the scripts ask (slots 304 to 320)
    void LS_005527c0(int x, int y, int layer);  // 304 to 306: told to take one from a tile, to
    void LS_00552830(int x, int y, int layer);  // put it on one, and to let it fall
    void LS_005528a0(int x, int y, int layer);
    int LS_00552900();                  // 307 to 309: whether it's at each of them
    int LS_00552960();
    int LS_005529c0();
    int LS_00552a20();                  // 310: whether it carries one
    int LS_00552a70(int x, int y, int layer);   // 311: whether it can put it on a tile,
    int LS_00552c00(int x, int y, int layer);   // 312: and take one from there
    int LS_00552d20(int x, int y, int layer, int distance); // 313: the tile nearest where it
                                        // can put it,
    int LS_005532b0();                  // 314 to 316: and that one
    int LS_005532e0();
    int LS_00553310();
    void LS_00553350(int x, int y, int layer);  // 317 and 318: the tile to take from set, and none
    void LS_005533b0();
    void LS_00553400(int x, int y, int layer);  // 319 and 320: and the one to put on
    void LS_00553460();
    void LS_00553480(int x, int y, int layer);  // 105: a flying one with something sent low
    void LS_005534d0();                 // 113
    void LS_00553510(Class_0073d150 *object);   // 111

    // Its other functions
    void LS_00550890();                 // its mount found
    void LS_005509d0();                 // what it carries let fall
    void LS_00551be0();                 // actions 0x1b to 0x1d taken up
    void LS_00551fb0(int done);         // its state led back to none
    void LS_00552090(int all);          // what it's about to take told to wait for it
    void LS_00552190(int x, int y, int layer, int on);   // a tile kept free for what it
                                        // carries, or no longer
    int LS_005522c0();                  // whether it has a tile to take from on its own
    void LS_005522d0(Type_004127b0 *point);
    int LS_00552300();                  // and to put on
    void LS_00552310(Type_004127b0 *point);
    __forceinline void give_tile_back();
    __forceinline int give_up();        // back to nothing to do; 1
    __forceinline int near_tile();      // whether it's where it can reach field_1a0
    __forceinline BYTE way_to_tile(Class_00732688 *unit);  // the angle to turn to
    __forceinline int beside(int x, int y);
    __forceinline Type_004127b0 above(Class_00732688 *unit);

    LSClass_007549f8 *field_198;        // its mount, held
    int field_19c;                      // what it does: 1 takes one, 2 puts it down, 3 lets
                                        // it fall
    Type_004127b0 field_1a0;            // on this tile
    Type_004127b0 field_1a6;            // the tile it takes from on its own; layer 0xffff none
    Type_004127b0 field_1ac;            // and the one it puts on
    int field_1b4;                      // whether it keeps a tile free
    Type_004127b0 field_1b8;            // which
};

#endif
