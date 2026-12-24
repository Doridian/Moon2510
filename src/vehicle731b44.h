// A vehicle of the kind 0x4c00101 (0x1d0 bytes; vtable 0x731b44; constructor
// 0x498c60), as far as the code so far looks at it. The script natives
// 0x49b460 to 0x49b9f0 (src/natives_unit.cpp) ask it through its slots 178
// to 196.
#ifndef E2150_VEHICLE731B44_H
#define E2150_VEHICLE731B44_H

#include "vehicle.h"
#include "effects.h"
#include "building.h"

class Class_00731b44 : public Vehicle {
public:
    static const Vftable vftable;

    // Its own functions in the base's slots
    int FUN_00498fa0(Stream *stream);           // 1: read
    int FUN_00499120(Stream *stream);           // 2: written
    void FUN_00498e50();                // 14: let go of by a level,
    void FUN_00498f30(Level *level);            // 15: and by the one its building's in
    Class_00731b44 *FUN_00498cf0(unsigned flags);   // 3: the deleting destructor
    int FUN_00498d90(int entry);        // 6: made from a parameter entry
    void FUN_00498de0(int a);           // 16
    void FUN_00499260(class Class_0072eaac *cursors); // 350: what a click on each kind of thing does
    void FUN_00499330();                // 355
    void FUN_004993d0();                // 356
    void FUN_004992a0(PlayerPart *part, int b);         // 360, ChangePlayer
    void FUN_0049b120(SelectionCommandArray *commands);  // 361: its script's commands added
    int FUN_004993f0();                 // 364: a tick of its action
    void FUN_00499c70();                // 365: the action asked for taken up
    void FUN_0049a4e0();                // 366: stopped
    void FUN_0049b480();                // 178 and 179: the actions 0xe and 0xf
    void FUN_0049b4b0();
    int FUN_0049b4e0();                 // 180: whether its state is one of the first's, 0xd to 0x11,
    int FUN_0049b530();                 // 181: or of the second's, 0x12 to 0x18
    int FUN_0049b590(Building *building);           // 182: a building given it, or none
    Building *FUN_0049b660();           // 183: it, while it's live
    void FUN_0049b6f0(int x, int y, int layer);     // 184: a tile given it
    void FUN_0049b750();                // 185: and none
    int FUN_0049b780();                 // 186 to 188: the building's place's tile
    int FUN_0049b7c0();
    int FUN_0049b800();
    int FUN_0049b840();                 // 189: whether +0x198 is at its values' +0xc4
    int FUN_0049b880();                 // 190: or above 0
    int FUN_0049b8b0();                 // 191: the next tile found
    int FUN_0049b940();                 // 192 to 194: that tile
    int FUN_0049b970();
    int FUN_0049b9a0();
    Building *FUN_0049b9d0();           // 195 and 196: a building of the kinds 10 and 11 with
    Building *FUN_0049ba10();           // bit 5 of its values' +0xf4

    Class_00731b44 *construct();        // the constructor
    void FUN_00499cc0();                // the actions 0xe and 0xf taken up
    void FUN_0049a2a0(int a);           // what it's doing given up
    int FUN_0049a530(Building *building);           // a building given it
    void FUN_0049ad00();                // two effects, at its mesh's slots 36 and 37
    void FUN_0049af70();                // its two effects ended
    int FUN_0049b0a0();                 // whether it has a tile, and the tile
    void FUN_0049b0b0(Position *tile);
    int LS_0049c7d0(int command);       // LS 396: whether its script has a command
    int FUN_0049b0e0();                 // whether it has a building, and its place's tile
    void FUN_0049b0f0(Position *tile);

    // The mesh's third animation to its last frame, the one at its values' +0xe4
    __forceinline void lift()
    {
        if (entry_values[0xe0 / 4] < entry_values[0xe4 / 4]) {
            field_1a4 = 1;
            field_1a0 = entry_values[0xe4 / 4] - animation_frames[2];
        } else {
            field_1a4 = -1;
            field_1a0 = animation_frames[2] - entry_values[0xe4 / 4];
        }
    }

    BYTE field_198;                     // the loads of resources it has, up to its values' +0xc4
    int field_19c;                      // the ticks until the next is in or they're all out
    int field_1a0;                      // how many frames are left of its mesh's third
    int field_1a4;                      // animation, and which way they go (1 at first)
    Building *building;                 // the building, held
    int field_1ac;                      // whether it's at the building
    Position field_1b0;                 // the place there,
    BYTE field_1b6;                     // the angle to stand at,
    BYTE unknown_1b7;
    WORD field_1b8;                     // and the height
    BYTE unknown_1ba[2];
    PuffSource *field_1bc[2];           // two effects, held
    Position field_1c4;                 // the tile; its layer 2 for none
    BYTE unknown_1ca[0x1d0 - 0x1ca];
};

#endif
