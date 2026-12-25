// The harvester (HarvesterVehicle, kind 0x4c00101): it goes to a tile with resources, loads
// there, and brings them to a building that takes them. What its script
// asks of it comes from src/natives_unit.cpp.
#ifndef E2150_VEHICLE731B44_H
#define E2150_VEHICLE731B44_H

#include "vehicle.h"
#include "effects.h"
#include "building.h"

// Its values: how much it carries, how long a load takes, the angle to the
// building it unloads at, the effect as it loads (its entry), and frames of
// its mesh's third row: where lowering and loading begin and end, and lifting
enum HarvesterValue {
    HARVESTER_LOADS = 49,
    HARVESTER_LOAD_TIME = 50,
    UNLOADING_ANGLE = 51,
    FRAME_LIFTED = 52,
    FRAME_LOWERED = 53,
    FRAME_LOADING = 54,
    FRAME_LOADING_END = 55,
    FRAME_LIFTING = 56,
    FRAME_LIFTING_END = 57,
    LOADING_EFFECT = 59
};

class HarvesterVehicle : public Vehicle {
public:
    static const Vftable vftable;

    // Its own of what the base has
    int own_read(Stream *stream);               // read
    int own_write(Stream *stream);              // written
    void own_release_all();             // let go of by a level,
    void own_leave_level(Level *level);         // and by the one its building's in
    HarvesterVehicle *own_deleting_destructor(unsigned flags);  // the deleting destructor
    int own_make_from_entry(int entry);  // made from a parameter entry
    void own_leave_map(int a);          // 16
    void own_set_cursors(class CursorTable *cursors); // what a click on each kind of thing does
    void FUN_00499330();                // 355
    void FUN_004993d0();                // 356
    void own_change_player(PlayerPart *part, int b);    // 360, ChangePlayer
    void own_add_script_commands(SelectionCommandArray *commands);  // its script's commands added
    int own_carry_out_action();         // a tick of its action
    void own_take_up_action();          // the action asked for taken up
    void own_stop_action();             // stopped
    void FUN_0049b480();                // the actions 0xe and 0xf
    void FUN_0049b4b0();
    int FUN_0049b4e0();                 // whether its state is one of the first's, 0xd to 0x11,
    int FUN_0049b530();                 // or of the second's, 0x12 to 0x18
    int own_set_harvest_building(Building *building);  // a building given it, or none
    Building *own_get_harvest_building();  // it, while it's live
    void own_set_harvest_tile(int x, int y, int layer);  // a tile given it
    void own_clear_harvest_tile();      // and none
    int own_harvest_place_x();          // the building's place's tile
    int own_harvest_place_y();
    int own_harvest_place_layer();
    int own_is_harvester_full();        // whether it has all the loads it can carry
    int own_has_harvest();              // or above 0
    int own_find_harvest_tile();        // the next tile found
    int own_found_harvest_x();          // that tile
    int own_found_harvest_y();
    int own_found_harvest_layer();
    Building *FUN_0049b9d0();           // a building of the kinds 10 and 11 with
    Building *FUN_0049ba10();           // where harvesters can unload

    HarvesterVehicle *construct();      // the constructor
    void FUN_00499cc0();                // the actions 0xe and 0xf taken up
    void give_up_work(int a);           // what it's doing given up
    int FUN_0049a530(Building *building);           // a building given it
    void make_loading_effects();        // two effects, at two places of its mesh
    void end_loading_effects();         // its two effects ended
    int has_source_tile();              // whether it has a tile, and the tile
    void get_source_tile(Position *tile);
    int own_has_command(int command);   // whether its script has a command
    int has_target_tile();              // whether it has a building, and its place's tile
    void get_target_tile(Position *tile);

    // The mesh's third row of frames on to FRAME_LIFTING_END
    __forceinline void lift()
    {
        if (entry_values[FRAME_LIFTING] < entry_values[FRAME_LIFTING_END]) {
            frame_step = 1;
            frames_left = entry_values[FRAME_LIFTING_END] - animation_frames[2];
        } else {
            frame_step = -1;
            frames_left = animation_frames[2] - entry_values[FRAME_LIFTING_END];
        }
    }

    BYTE loads;                         // the loads of resources it has, up to HARVESTER_LOADS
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
