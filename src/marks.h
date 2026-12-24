// The marks on the map's tiles (src/marks.cpp): what the interface draws
// over the terrain where an order would go, where the builders and the
// buildings waiting will work, how far the buildings reach. A mark is 5 bits
// of a tile's word (g_tiles), from 22 on the surface and from 27 in
// the tunnels, that picks its picture from DAT_00a30474.
#ifndef E2150_MARKS_H
#define E2150_MARKS_H

#include <windows.h>
#include "array.h"
#include "position.h"

class PlayerPart;
class MapObject;
class Building;
class CActive;
class BuilderVehicle;
class MineLayer;
class Vehicle;
class UnitCommand;
class OrderedVehicle;

// The marks' pictures, by the mark
extern "C" int DAT_00a30474[63];        // by the mark; cleared with each level; 0x53d720 and the editor
                                        // fill it

// How far a building reaches (0x10 bytes; 0x53de20)
struct Type_00544a00 {
    Position field_0;                   // the tile, and its layer
    int field_8;                        // two distances, in tiles: BuildingValues's
    int field_c;                        // field_e8 and field_ec
};

// Them (0x14 bytes)
class __declspec(novtable) Class_0073679c {
public:
    virtual unsigned class_bits();
    virtual int FUN_00544110(Stream *stream);
    virtual int FUN_00544230(Stream *stream);
    virtual Class_0073679c *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_00544a00(int size, int grow, int release);     // MFC's SetSize

    typedef Type_00544a00 Element;

    Type_00544a00 *elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// Its base
class Class_007367ac { public: static const Vftable vftable; };

// What one order marks (0x6c bytes; constructor 0x5376c0)
class __declspec(novtable) OrderMark {
public:
    virtual OrderMark *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    OrderMark *FUN_005376c0();          // the constructor
    __forceinline void construct();     // and inline
    __forceinline void destroy();       // the destructor, inline
    void destruct();                    // the destructor
    OrderMark *FUN_005377f0(const OrderMark *from);             // the assignment

    int field_4;                        // what it marks: 0 a building, 1 a tile a building's
                                        // vehicle goes to, 2 a work's place, 3 and on lists of points
                                        // (0x5432c0)
    int field_8;                        // whose place it is: 0 its own
    UnitCommand *field_c;               // the command, held
    MapObject *field_10;                // the building's entry, held
    int field_14;                       // the tile,
    int field_18;
    int field_1c;                       // its layer,
    int field_20;                       // the direction
    int field_24;                       // what 0x428600, 0x41e4c0 or 0x43fc90 says of it
    int field_28;                       // the marks: where it can be,
    int field_2c;                       // and where it can't
    PositionArray field_30;             // the tiles; each one's third word how it is
    int field_44;
    BYTE field_48;
    Position field_4a;                  // the two ends,
    Position field_50;
    Position field_56;                  // and where the builder is,
    int field_5c;                       // its direction, or -1
    Position last_tile;                 // the tile marked last
    MapObject *field_68;                // the target, held
};

// The marks (0x14 bytes; constructor 0x53f090)
class __declspec(novtable) OrderMarkArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_00543ec0(Stream *stream);
    virtual int FUN_00544090(Stream *stream);
    virtual OrderMarkArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    OrderMarkArray *FUN_0053f090();     // the constructor: empty
    void destruct();                    // the destructor
    void FUN_00544640(int size, int grow, int release);     // MFC's SetSize
    __forceinline void remove_at(int index);

    typedef OrderMark Element;
    OrderMark *elements;                // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// Its base
class Class_00736778 { public: static const Vftable vftable; };

// One unit's, or the player's buildings ordered (0x30 bytes; constructor
// 0x537d20)
class __declspec(novtable) OrderedUnitMarks {
public:
    virtual OrderedUnitMarks *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    OrderedUnitMarks *construct();      // the constructor
    OrderedUnitMarks *FUN_00537e60(const OrderedUnitMarks *from);  // the assignment

    int source;                         // 0 the player's, 1 a unit's commands', 2 where a
                                        // building's vehicles gather
    int current_count;                  // how many of the marks are of the unit's command
                                        // being carried out
    CActive *unit;                      // the unit, held
    int field_10;
    int field_14;
    int field_18;
    OrderMarkArray marks;
};

// Them all (0x14 bytes)
class __declspec(novtable) OrderedUnitMarksArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_00544300(Stream *stream);
    virtual int FUN_005444f0(Stream *stream);
    virtual OrderedUnitMarksArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_00544be0(int size, int grow, int release);     // MFC's SetSize
    typedef OrderedUnitMarks Element;
    __forceinline void remove_at(int index);
    __forceinline void remove_all();

    OrderedUnitMarks *elements;         // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// Its base
class Class_007367bc { public: static const Vftable vftable; };

// Where the interface shows an order's place: a building's to be put, a
// line's, an area's (0xac bytes; vtable 0x736788; the game's +0x3c)
class __declspec(novtable) OrderMarks {
public:
    virtual OrderMarks *deleting_destructor(unsigned flags);  // the deleting destructor


    OrderMarks *construct();            // the constructor
    void destruct();                    // the destructor
    void LS_005398b0(Level *level);             // what's in a level let go of

    void FUN_005389c0();                // all of them again, the pictures too
    void FUN_00538a60();                // nothing held any more
    void FUN_00538b30(PlayerPart *part);        // another player's part's
    void FUN_00538cf0(Level *level);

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
    void FUN_00539600(MapObject *builder, BYTE layers);
    // A command's marks and which builders it's for
    void FUN_005396c0(int command, int *a, BYTE *kinds, int *mark, int *other,
                      MapObject *builder);

    int FUN_00539a20(int x, int y, int layer, int keys, int a, int b);     // the cursor to
                                        // show over a tile
    // The marks where a building can be put, by its tile and layer: whether
    // it was given
    int FUN_0053ae20(int x, int y, int layer);
    void FUN_0053b390();                // the building turned
    void FUN_0053b500();                // no longer shown
    // Where it is: the tile; the two; and with the entry and the direction
    void FUN_0053b9a0(Position *tile);
    void FUN_0053ba90(Position *from, Position *to);
    void FUN_0053b9d0(int *entry, Position *tile, int *direction);

    // Marked, or no longer
    void FUN_0053bd80(PositionArray *tiles, int layer, int mark, int other, int on);
    void FUN_0053c190(PositionArray *tiles, int layer, int on);
    void FUN_0053c300(PositionArray *tiles, int layer, int on);
    // The same where a mark needs a kind of ground: by kinds, bits
    void FUN_0053bad0(RECT edges, int border, PositionArray *tiles,
                      int layer, int a, int kinds);     // found, not marked
    void FUN_0053be70(RECT edges, int border, PositionArray *tiles,
                      int a, int kinds, int mark, int other, int on);
    void FUN_0053c430(RECT edges, int border,
                      const Position *from, const Position *to, int layer, int a,
                      int kinds, int other, int mark, int on);
    // The two rectangles left of one between two corners as the corner at tile moves by a side
    void FUN_0053c770(RECT edges, int border, const Position *from, const Position *to,
                      int layer, const Position *tile, int side, int a, int kinds, int other,
                      int mark, int on);
    void FUN_0053ca20(const RECT *edges, MapObject *building, const Position *tile,
                      int direction, int how, int on);
    void FUN_0053d0b0(const Position *tile, int how, int on);
    void FUN_0053d140(MapObject *object, Position *tile, int mark, int on);
    void FUN_0053d270(int on);          // the tiles in field_60 a bridge can begin at

    void FUN_0053d410();                // the order's place again
    int FUN_0053d500();                 // whether it has a place yet
    void FUN_0053d590();                // forgotten: placed again the next time
    void FUN_0053d5a0();                // every 10 or 15 calls: brought up to date
    void FUN_0053d720();                // the marks' pictures

    // The rectangle the player drags drawn, or taken away
    void FUN_0053d860(int drawn, const Position *from, const Position *to, int camera,
                      BYTE keys);
    void FUN_0053d8b0(int drawn, const Position *from, const Position *to, BYTE keys);
    void FUN_0053dab0(int drawn, const Position *from, const Position *to, int camera,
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
    void FUN_0053f0b0(OrderedUnitMarks *orders);
    void FUN_0053f9f0(CActive *unit, OrderedUnitMarks *orders);         // what it does of itself
    void FUN_0053f480(OrderMark *mark, const OrderedVehicle *ordered, int a);
    void FUN_0053f690(CActive *unit, OrderedUnitMarks *orders);
    int FUN_0053ff90(MapObject *unit, UnitCommand *command, int a, OrderMark *mark);
    // A builder's command, and that of one that lays
    int mark_builder_order(BuilderVehicle *builder, UnitCommand *command, int now,
                           OrderMark *mark);
    int FUN_00540820(MineLayer *layer, UnitCommand *command, int now,
                     OrderMark *mark);
    void FUN_00540ac0(CActive *unit, OrderedUnitMarks *orders);
    BYTE FUN_00540cf0();                // the orders again: bit 0 one new, 1 one gone
    // One's: the player's orders from the orbit, and a unit's commands
    BYTE FUN_00540f60(OrderedUnitMarks *orders);
    BYTE FUN_005414e0(OrderedUnitMarks *orders);
    // A carrier's own target and tiles marked too
    void FUN_00542430(OrderedUnitMarks *orders, BYTE *found);
    int FUN_005429d0(BuilderVehicle *builder, OrderMark *mark, BYTE *gone);
    int FUN_00542b10(MineLayer *layer, OrderMark *mark, BYTE *gone);
    // The same for a unit that carries: its target, or the tiles it takes
    // from and brings to (marks 9, 10 and 11)
    int FUN_00542ca0(Vehicle *unit, OrderMark *mark, BYTE *gone);
    BYTE FUN_00543110(OrderedUnitMarks *orders);
    void FUN_00543220(int on);
    void FUN_00543280(OrderedUnitMarks *orders, int on);
    void FUN_005432c0(OrderMark *mark, int on);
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
    PlayerPart *marked_part;            // the part shown
    BYTE order_step;                    // how far the order's come: 0 none
    PositionArray field_28;             // the tiles; each one's third word how it is
    Position marked_tile;               // the tile, and its layer
    Position field_42;                  // the other end's
    BYTE field_48;                      // what 0x428600 and the like said of the tile
    int field_4c;                       // the entry of the building held
    int field_50;                       // saved, and not seen used
    MapObject *object;                  // one of it, held
    int field_58;                       // its direction, 0 to 3
    MapObject *field_5c;                // 9's builder, held
    SavedRect field_60;                        // the tiles the camera shows
    int field_70;                       // whether the buildings' reach is shown
    Class_0073679c field_74;
    int field_88;                       // and the ground's bit 19
    int field_8c;                       // and the orders,
    int field_90;                       // every unit's
    OrderedUnitMarksArray units;
    int field_a8;                       // how many of the player's buildings are ordered
};

// A mark and the lot of them written to a stream and read from one
extern "C" Stream *__stdcall FUN_005379a0(Stream *stream, OrderMark *mark);
extern "C" Stream *__stdcall FUN_00537b40(Stream *stream, OrderMark *mark);
extern "C" Stream *__stdcall FUN_00538560(Stream *stream, OrderMarks *marks);
extern "C" Stream *__stdcall FUN_00538790(Stream *stream, OrderMarks *marks);

#endif
