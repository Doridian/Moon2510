// The vehicles that carry a load from one building to another
// (CarrierVehicle): what they take comes from a building of the kinds 9,
// 0x1f and 0x20 or from the ground, and goes to one of the kinds 10, 11,
// 0x1f and 0x20
#ifndef E2150_CARRIER_H
#define E2150_CARRIER_H

#include "building.h"
#include "effects.h"
#include "objects.h"
#include "vehicle.h"

// One of them (0x1c8 bytes, kind 0x10c00101; constructor 0x459380). Its
// states: 0x19 to 0x1d go to what it takes and take it, 0x1e to 0x20 the
// animation after that, with nothing next, back to taking, or on to the
// other building; 0x21 to 0x25 and 0x26 to 0x28 the same as it gives it;
// 0x29 stops
class CarrierVehicle : public Vehicle {
public:
    static const Vftable vftable;

    CarrierVehicle *construct();        // the constructor
    // Its own functions in the base's slots
    CarrierVehicle *FUN_00459410(unsigned flags);   // 3: the deleting destructor
    int FUN_004594f0(Stream *stream);           // 1 and 2: read, written
    int FUN_004596b0(Stream *stream);
    void FUN_004597c0();                // 14 and 15: let go of by a level
    void FUN_004598a0(Level *level);
    void FUN_004599d0(int a);           // 16
    void FUN_00459a50();                // 8
    void FUN_00459b40(Class_0072eaac *cursors);  // 381: what a click on each kind of thing does
    void FUN_00459b80(PlayerPart *part, int b);         // 394, ChangePlayer
    int tick_action();                  // 399: a tick of its action
    void FUN_0045a720();                // 400: the action asked for taken up
    void FUN_0045aeb0();                // 401: stopped
    void FUN_0045b6c0();                // 209 to 211: sent to take, to give, and to take
    void FUN_0045b6f0();                // what's on the ground at a tile
    void FUN_0045b730(int x, int y, int z);
    int FUN_0045b790();                 // 212 and 213: whether it's about the one, or the
    int FUN_0045b7f0();                 // other
    int FUN_0045b850();                 // 214: whether it has a load
    int FUN_0045b880(Building *building);           // 215 to 219: where it takes from set,
    Building *FUN_0045b900();           // given, and the tile it does it at
    int FUN_0045b980();
    int FUN_0045b9c0();
    int FUN_0045ba00();
    int FUN_0045ba40(Building *building);           // 220 to 224: and where it gives
    Building *FUN_0045bac0();
    int FUN_0045bb40();
    int FUN_0045bb80();
    int FUN_0045bbc0();
    int FUN_0045bc10(int x, int y, int z);  // 225 to 227: where it would take what's on a
    int FUN_0045bd60(int x, int y, int z);  // tile from: found and x returned, then y and
    int FUN_0045bdc0(int x, int y, int z);  // the layer
    Building *FUN_0045be10();           // 228 to 230: the nearest building of the kinds 9,
    Building *FUN_0045be50();           // 10 and 11
    Building *FUN_0045be90();
    CountedObject *FUN_0045bed0();      // 231: the nearest thing on the ground it could take

    // Its other functions
    void FUN_00459a70();                // the mount it carries with found
    void FUN_0045a770();                // the actions 0x10 to 0x12 taken up
    void FUN_0045ada0(int a);           // what it's about let go of; a isn't used
    // Whether it's where a building has it take or give, and how it's to stand
    int FUN_0045af80(Building *building, BYTE *angle, WORD *height);
    int FUN_0045b130(int x, int y, int z, BYTE *angle, WORD *height);   // or one on the ground
    int FUN_0045b280(Building *building);           // slot 215 and 220's, for a building
    int FUN_0045b450(Building *building);
    int FUN_0045b620();                 // whether it has one to take from, and the tile
    void FUN_0045b630(Position *out);
    int FUN_0045b660();                 // and one to give to
    void FUN_0045b670(Position *out);

    // Whether it's in one of the states 0x1c to 0x20, and 0x24 to 0x28
    __forceinline int takes()
    {
        return action_state == 0x1c || action_state == 0x1d || action_state == 0x1e || action_state == 0x1f
            || action_state == 0x20;
    }
    __forceinline int gives()
    {
        return action_state == 0x24 || action_state == 0x25 || action_state == 0x26 || action_state == 0x27
            || action_state == 0x28;
    }
    __forceinline void unreserve();     // no building reserved any more
    __forceinline void reserve(Building *const &building);
    __forceinline void turn_back();

    Class_0072e3d8 *carrying_mount;     // the mount it carries with (kind 0x402), held
    BYTE field_19c;                     // 1: it takes from a building, 2: from the ground
    Position field_19e;                 // where from the ground, in tiles
    Building *field_1a4;                // the building it takes from, held,
    Position field_1a8;                 // and where it stands for it
    Building *field_1b0;                // and the one it gives to
    Position field_1b4;
    int field_1bc;                      // whether it has reserved one of them (0x423820),
    Building *field_1c0;                // which, held
    BYTE field_1c4;                     // how it's to stand there: the angle
    WORD field_1c6;                     // and the height
};

#endif
