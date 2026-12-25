// A vehicle of the kind 0x4c00101 (0x1d0 bytes; vtable 0x731b44; constructor
// 0x498c60), as far as the code so far looks at it. The script natives
// 0x49b460 to 0x49b9f0 (src/natives_unit.cpp) ask it through its slots 178
// to 196.
#ifndef E2150_VEHICLE731B44_H
#define E2150_VEHICLE731B44_H

#include "vehicle.h"
#include "effects.h"
#include "building.h"

class HarvesterVehicle : public Vehicle {
public:
    static const Vftable vftable;

    // Its own functions in the base's slots
    int own_read(Stream *stream);               // 1: read
    int own_write(Stream *stream);              // 2: written
    void own_release_all();             // 14: let go of by a level,
    void own_leave_level(Level *level);         // 15: and by the one its building's in
    HarvesterVehicle *own_deleting_destructor(unsigned flags);  // 3: the deleting destructor
    int own_make_from_entry(int entry);  // 6: made from a parameter entry
    void own_leave_map(int a);          // 16
    void own_set_cursors(class CursorTable *cursors); // 350: what a click on each kind of thing does
    void FUN_00499330();                // 355
    void FUN_004993d0();                // 356
    void own_change_player(PlayerPart *part, int b);    // 360, ChangePlayer
    void own_add_script_commands(SelectionCommandArray *commands);  // 361: its script's commands added
    int own_carry_out_action();         // 364: a tick of its action
    void own_take_up_action();          // 365: the action asked for taken up
    void own_stop_action();             // 366: stopped
    void FUN_0049b480();                // 178 and 179: the actions 0xe and 0xf
    void FUN_0049b4b0();
    int FUN_0049b4e0();                 // 180: whether its state is one of the first's, 0xd to 0x11,
    int FUN_0049b530();                 // 181: or of the second's, 0x12 to 0x18
    int own_set_harvest_building(Building *building);  // 182: a building given it, or none
    Building *own_get_harvest_building();  // 183: it, while it's live
    void own_set_harvest_tile(int x, int y, int layer);  // 184: a tile given it
    void own_clear_harvest_tile();      // 185: and none
    int own_harvest_place_x();          // 186 to 188: the building's place's tile
    int own_harvest_place_y();
    int own_harvest_place_layer();
    int own_is_harvester_full();        // 189: whether +0x198 is at its values' +0xc4
    int own_has_harvest();              // 190: or above 0
    int own_find_harvest_tile();        // 191: the next tile found
    int own_found_harvest_x();          // 192 to 194: that tile
    int own_found_harvest_y();
    int own_found_harvest_layer();
    Building *FUN_0049b9d0();           // 195 and 196: a building of the kinds 10 and 11 with
    Building *FUN_0049ba10();           // bit 5 of its values' +0xf4

    HarvesterVehicle *construct();      // the constructor
    void FUN_00499cc0();                // the actions 0xe and 0xf taken up
    void give_up_work(int a);           // what it's doing given up
    int FUN_0049a530(Building *building);           // a building given it
    void make_loading_effects();        // two effects, at its mesh's slots 36 and 37
    void end_loading_effects();         // its two effects ended
    int has_source_tile();              // whether it has a tile, and the tile
    void get_source_tile(Position *tile);
    int own_has_command(int command);   // LS 396: whether its script has a command
    int has_target_tile();              // whether it has a building, and its place's tile
    void get_target_tile(Position *tile);

    // The mesh's third animation to its last frame, the one at its values' +0xe4
    __forceinline void lift()
    {
        if (entry_values[0xe0 / 4] < entry_values[0xe4 / 4]) {
            frame_step = 1;
            frames_left = entry_values[0xe4 / 4] - animation_frames[2];
        } else {
            frame_step = -1;
            frames_left = animation_frames[2] - entry_values[0xe4 / 4];
        }
    }

    BYTE loads;                         // the loads of resources it has, up to its values' +0xc4
    int load_ticks;                     // the ticks until the next is in or they're all out
    int frames_left;                    // how many frames are left of its mesh's third
    int frame_step;                     // animation, and which way they go (1 at first)
    Building *building;                 // the building, held
    int is_at_building;                 // whether it's at the building
    Position building_place;            // the place there,
    BYTE stand_heading;                 // the angle to stand at,
    BYTE unknown_1b7;
    WORD stand_height;                  // and the height
    BYTE unknown_1ba[2];
    PuffSource *loading_effects[2];     // two effects, held
    Position harvest_tile;              // the tile; its layer 2 for none
    BYTE unknown_1ca[0x1d0 - 0x1ca];
};

#endif
