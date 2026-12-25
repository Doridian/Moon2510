// The vehicles that carry another (Transporter, kind 0x40c00101) with
// what they hold it by (TransporterMount, kind 0x2002): only in Lost Souls,
// where the scripts' CommandTransporter... natives tell them what to do
// (src/transporter.cpp).
#ifndef E2150_TRANSPORTER_H
#define E2150_TRANSPORTER_H

#include "vehicle.h"
#include "objects.h"

// The mount (0x6c bytes; constructor 0x550020). Its first place holds the
// vehicle carried
class TransporterMount : public WorkingMount {
public:
    static const Vftable vftable;

    TransporterMount *construct();      // the constructor
    TransporterMount *own_deleting_destructor(unsigned flags);  // slot 3, the deleting destructor
    int own_is_on_flier();              // slot 37: what it's on's
    Position LS_005500c0();             // where it holds it, by what it's on
    int LS_005501a0();                  // how many ticks it takes to let it down

    // The vehicle carried, or 0
    __forceinline Vehicle *carried() { return (Vehicle *)mounted_object(0); }
};

class Transporter : public Vehicle {
public:
    static const Vftable vftable;

    Transporter *construct();           // the constructor
    // Its own functions in the bases' slots
    Transporter *own_deleting_destructor(unsigned flags);  // 3: the deleting destructor
    int own_make_from_entry(int entry);  // 6: made from a parameter entry
    int own_read(Stream *stream);               // 1: read
    int own_write(Stream *stream);              // 2: written
    void own_put_from_save();           // 322: put on the map from a saved game
    int own_tick_fall();                // 398
    void LS_005505a0();                 // 387: seen by its players, and by the carried's
    void own_release_all();             // 14 and 15: let go of by a level
    void own_leave_level(Level *level);
    void own_leave_map(int a);           // 16
    void LS_00550850();                 // 8
    int LS_00550860();                  // 47: whether it flies
    void own_set_cursors(CursorTable *cursors);  // 381: what a click on each kind of thing does
    void own_change_player(PlayerPart *part, int b);  // 394, ChangePlayer
    int own_carry_out_action();         // 399: a tick of its action
    void own_take_up_action();          // 400: the action asked for taken up
    void own_stop_action();             // 401: stopped, as its script is
    void own_add_script_commands(SelectionCommandArray *commands); // 395: its script's commands added
    int own_has_command(int slot);      // 396: whether it can be given a command
    // What the scripts ask (slots 304 to 320)
    void own_take_unit_at(int x, int y, int layer);  // 304 to 306: told to take one from a tile, to
    void own_put_unit_at(int x, int y, int layer);  // put it on one, and to let it fall
    void own_drop_unit_at(int x, int y, int layer);
    int own_is_taking_unit();           // 307 to 309: whether it's at each of them
    int own_is_putting_unit();
    int own_is_dropping_unit();
    int own_carries_unit();             // 310: whether it carries one
    int own_can_put_unit_at(int x, int y, int layer);  // 311: whether it can put it on a tile,
    int own_can_take_unit_at(int x, int y, int layer);  // 312: and take one from there
    int own_find_tile_to_put(int x, int y, int layer, int distance); // 313: the tile nearest where it
                                        // can put it,
    int own_found_put_tile_x();         // 314 to 316: and that one
    int own_found_put_tile_y();
    int own_found_put_tile_layer();
    void own_set_taking_tile(int x, int y, int layer);  // 317 and 318: the tile to take from set, and none
    void own_clear_taking_tile();
    void own_set_putting_tile(int x, int y, int layer);  // 319 and 320: and the one to put on
    void own_clear_putting_tile();
    void own_land_at_point(int x, int y, int layer);  // 105: a flying one with something sent low
    void own_land();                    // 113
    void own_move_to_object(CountedObject *object);  // 111

    // Its other functions
    void LS_00550890();                 // its mount found
    void own_be_destroyed();            // what it carries let fall
    void start_transporter_order();     // actions 0x1b to 0x1d taken up
    void LS_00551fb0(int done);         // its state led back to none
    void LS_00552090(int all);          // what it's about to take told to wait for it
    void LS_00552190(int x, int y, int layer, int on);   // a tile kept free for what it
                                        // carries, or no longer
    int has_source_tile();              // whether it has a tile to take from on its own
    void get_source_tile(Position *point);
    int has_target_tile();              // and to put on
    void get_target_tile(Position *point);
    __forceinline void give_tile_back();
    __forceinline int give_up();        // back to nothing to do; 1
    __forceinline int near_tile();      // whether it's where it can reach field_1a0
    __forceinline BYTE way_to_tile(Vehicle *unit);         // the angle to turn to
    __forceinline int beside(int x, int y);
    __forceinline Position above(Vehicle *unit);

    TransporterMount *transport_mount;  // its mount, held
    int work;                           // what it does: 1 takes one, 2 puts it down, 3 lets
                                        // it fall
    Position target_position;           // on this tile
    Position taking_tile;               // the tile it takes from on its own; layer 0xffff none
    Position putting_tile;              // and the one it puts on
    int keeps_tile_free;                // whether it keeps a tile free
    Position kept_tile;                 // which
};

#endif
