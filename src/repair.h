// The vehicles that repair, capture and paint (RepairVehicle), and the part
// they do it with
#ifndef E2150_REPAIR_H
#define E2150_REPAIR_H

#include "objects.h"
#include "vehicle.h"

// The part, held by the vehicle (0x78 bytes, kind 0x202). The bits of its
// value 19 are what it can do.
class RepairPart : public Mount {
public:
    static const Vftable vftable;

    RepairPart *construct();            // the constructor
    // Its own of what the base has
    RepairPart *own_deleting_destructor(unsigned flags);  // the deleting destructor
    int own_read(Stream *stream);               // read
    int own_write(Stream *stream);              // written
    int own_tick(int bits);             // its turn back carried on
    int own_can_repair_units();         // bits 0 to 4 of those values
    int own_can_repair_buildings();
    int own_can_capture_disabled_vehicles();
    int own_can_capture_disabled_buildings();
    int own_can_capture_vehicles();     // bits 6 and 7
    int own_can_capture_buildings();
    int own_can_paint();

    // The third animation's frames, run from one of its values to the next
    void show_reaching_out();           // 0x78 to 0x7c
    void show_repairing();              // 0x80 to 0x84
    void start_animation();             // 0x88 to 0x8c, either way
    void show_reaching_to_capture();    // 0x90 to 0x94
    void show_capturing();              // 0x98 to 0x9c
    void show_drawing_in_from_capture();  // 0xa0 to 0xa4, either way
    void show_reaching_to_paint();      // 0xa8 to 0xac
    void show_painting();               // 0xb0 to 0xb4
    void show_drawing_in_from_paint();  // 0xb8 to 0xbc, either way
    int show_next_frame();              // the next one: 0 at the end
    int can_turn_to(int heading);       // whether it can turn to a heading
    int turn_to(int heading);           // turned to one: 1 once it's there
    void turn_back();                   // it turns back to its middle

    int animation_frames_left;          // how many frames are left
    signed char animation_step;         // 1 or -1: which way they go
    BYTE part_flags;                    // bit 0: it turns back
};

// A vehicle with one (0x1c0 bytes): the actions 19 to
// the states 42 to 53
class RepairVehicle : public Vehicle {
public:
    static const Vftable vftable;

    RepairVehicle *construct();         // the constructor
    // Its own of what the base has
    RepairVehicle *own_deleting_destructor(unsigned flags);  // the deleting destructor
    int own_read(Stream *stream);               // read
    int own_write(Stream *stream);              // written
    void own_after_set_up();            // its part found, its colour its player's
    void own_release_all();             // let go of by a level
    void own_leave_level(Level *level);
    void own_repair_object(CountedObject *object);  // the actions 19 to 22
    void own_capture_object(CountedObject *object);
    void own_paint_object(CountedObject *object, WORD color);
    void own_improve_object(CountedObject *object);
    int own_is_repairing();             // whether it does it
    int own_is_capturing();
    int own_is_painting();
    int own_is_improving();
    int own_can_repair_units();         // what its part can do
    int own_can_repair_buildings();
    int own_can_capture_disabled_vehicles();
    int own_can_capture_disabled_buildings();
    int own_can_paint();
    int own_can_improve();
    int own_can_repair_object(CActive *object);  // whether it can do it to an
    int own_can_capture_object(CActive *object);  // object: repair a friend's, capture a
    int own_can_paint_object(CActive *object);  // disabled one, paint, and better a
    int own_can_improve_object(CActive *object);  // friend's
    int own_reaches_object(CActive *object);    // whether it can from where it
    int own_reaches_object_from(CActive *object, int x, int y, int z);  // is, and from a tile
    int own_repair_place_x(CActive *object);    // the tile to do it from
    int own_repair_place_y(CActive *object);
    int own_repair_place_layer(CActive *object);
    int own_set_paint_number(int color);  // the player's number to paint with
    void own_set_improves_weapons(int off);  // which of the three it leaves alone
    void own_set_improves_chassis(int off);
    void own_set_improves_shield(int off);
    int own_can_capture_vehicles();     // what its part can do
    int own_can_capture_buildings();
    void own_add_script_commands(SelectionCommandArray *commands);  // its script's commands added, those
                                        // its part can do
    int own_has_command(int command);   // whether it has one of them
    void own_set_cursors(CursorTable *cursors);    // what a click on each kind of thing does
    void own_change_player(PlayerPart *part, int given);  // ChangePlayer
    void own_take_up_action();          // the action asked for taken up
    void own_stop_action();             // stopped, as its script is

    // Its other functions
    void find_repair_part();            // its part found: on it, or on one of its weapons
    void take_up_work();                // the actions 19 to 22 taken up
    int advance_repairer();             // a tick of its action
    void end_work(int done);            // what it does ended

    // Whether it's in a state all four are in
    __forceinline int is_working()
    {
        return action_state == 42 || action_state == 43 || action_state == 44 || action_state == 45
            || action_state == 46;
    }
    __forceinline int is_ending() { return action_state == 51 || action_state == 52; }
    // Whether its part is out: the states 46 to 52
    __forceinline int is_out()
    {
        return action_state == 46 || action_state == 47 || action_state == 48 || action_state == 49
            || action_state == 50 || action_state == 51 || action_state == 52;
    }
    int reaches(CActive *object);
    int captures(CActive *object);
    void draw_in();
    void better(CActive *object);
    void take_up(CountedObject *object, BYTE what);
    void refuse();

    RepairPart *repair_part;            // its part, held
    BYTE abilities;                     // what it betters: bit 0 weapons, 1 the chassis, 2
                                        // the shield
    CountedObject *work_object;         // the object it works on, held
    BYTE current_work;                  // which of the four it does, 1 to 4, 0 none
    short work_ticks;
    BYTE repaint_number;                // the player's number to paint with
    Position work_tile;
    BYTE work_angle;
    BYTE work_paint_number;
    int is_in_reach;
    int every_other_repair;
    BYTE unknown_1bc[4];
};

#endif
