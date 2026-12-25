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
    CarrierVehicle *own_deleting_destructor(unsigned flags);  // 3: the deleting destructor
    int own_read(Stream *stream);               // 1 and 2: read, written
    int own_write(Stream *stream);
    void own_release_all();             // 14 and 15: let go of by a level
    void own_leave_level(Level *level);
    void own_leave_map(int a);          // 16
    void FUN_00459a50();                // 8
    void own_set_cursors(CursorTable *cursors);  // 381: what a click on each kind of thing does
    void own_change_player(PlayerPart *part, int b);    // 394, ChangePlayer
    int tick_action();                  // 399: a tick of its action
    void own_take_up_action();          // 400: the action asked for taken up
    void own_stop_action();             // 401: stopped
    void own_take_load();               // 209 to 211: sent to take, to give, and to take
    void own_deliver_load();            // what's on the ground at a tile
    void own_take_load_at_tile(int x, int y, int z);
    int own_is_taking_load();           // 212 and 213: whether it's about the one, or the
    int own_is_delivering_load();       // other
    int own_carries_load();             // 214: whether it has a load
    int own_set_source_building(Building *building);  // 215 to 219: where it takes from set,
    Building *own_get_source_building();  // given, and the tile it does it at
    int own_source_place_x();
    int own_source_place_y();
    int own_source_place_layer();
    int own_set_receiving_building(Building *building);  // 220 to 224: and where it gives
    Building *own_get_receiving_building();
    int own_receiving_place_x();
    int own_receiving_place_y();
    int own_receiving_place_layer();
    int own_load_place_x(int x, int y, int z);  // 225 to 227: where it would take what's on a
    int own_load_place_y(int x, int y, int z);  // tile from: found and x returned, then y and
    int own_load_place_layer(int x, int y, int z);  // the layer
    Building *FUN_0045be10();           // 228 to 230: the nearest building of the kinds 9,
    Building *FUN_0045be50();           // 10 and 11
    Building *FUN_0045be90();
    CountedObject *own_find_nearest_load();  // 231: the nearest thing on the ground it could take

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
    void get_source_tile(Position *out);
    int has_target_tile();              // and one to give to
    void get_target_tile(Position *out);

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

    WorkingMount *carrying_mount;       // the mount it carries with (kind 0x402), held
    BYTE source_kind;                   // 1: it takes from a building, 2: from the ground
    Position source_tile;               // where from the ground, in tiles
    Building *source_building;          // the building it takes from, held,
    Position source_place;              // and where it stands for it
    Building *receiving_building;       // and the one it gives to
    Position receiving_place;
    int has_reserved;                   // whether it has reserved one of them (0x423820),
    Building *reserved_building;        // which, held
    BYTE standing_heading;              // how it's to stand there: the angle
    WORD standing_height;               // and the height
};

#endif
