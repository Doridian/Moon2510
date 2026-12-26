// The harvester (HarvesterVehicle, kind 0x4c00101): it goes to a tile with resources, loads
// there, and brings them to a building that takes them. What its script
// asks of it comes from src/natives_unit.cpp.
#ifndef E2150_VEHICLE731B44_H
#define E2150_VEHICLE731B44_H

#include "vehicle.h"
#include "effects.h"
#include "building.h"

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
    void own_leave_map(int how);
    void own_set_cursors(class CursorTable *cursors); // what a click on each kind of thing does
    void own_disable();
    void own_end_disabling();
    void own_change_player(PlayerPart *part, int given);  // ChangePlayer
    void own_add_script_commands(SelectionCommandArray *commands);  // its script's commands added
    int own_carry_out_action();         // a tick of its action
    void own_take_up_action();          // the action asked for taken up
    void own_stop_action();             // stopped
    void own_start_loading();           // the actions 0xe and 0xf
    void own_start_unloading();
    int own_is_loading();               // whether its state is one of the first's, 0xd to 0x11,
    int own_is_unloading();             // or of the second's, 0x12 to 0x18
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
    Building *own_nearest_unloading_refinery();  // a building of the kinds 10 and 11 with
    Building *own_nearest_unloading_base();  // where harvesters can unload

    HarvesterVehicle *construct();      // the constructor
    void take_up_harvesting();          // the actions 0xe and 0xf taken up
    void give_up_work(int a);           // what it's doing given up
    int set_unloading_building(Building *building);  // a building given it
    void make_loading_effects();        // two effects, at two places of its mesh
    void end_loading_effects();         // its two effects ended
    int has_source_tile();              // whether it has a tile, and the tile
    void get_source_tile(Position *tile);
    int own_has_command(int command);   // whether its script has a command
    int has_target_tile();              // whether it has a building, and its place's tile
    void get_target_tile(Position *tile);

    // The mesh's third row of frames on from FRAME_LIFTING (56) to
    // FRAME_LIFTING_END (57; src/unitvalues.h)
    __forceinline void lift()
    {
        if (entry_values[56] < entry_values[57]) {
            frame_step = 1;
            frames_left = entry_values[57] - animation_frames[2];
        } else {
            frame_step = -1;
            frames_left = animation_frames[2] - entry_values[57];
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
