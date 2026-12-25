// The vehicles that repair, capture and paint (RepairVehicle), and the part
// they do it with
#ifndef E2150_REPAIR_H
#define E2150_REPAIR_H

#include "objects.h"
#include "vehicle.h"

// The part, held at a vehicle's +0x198 (0x78 bytes; constructor 0x52e2e0):
// the kind 0x202. The bits of its values' +0x4c are what it can do.
class RepairPart : public Mount {
public:
    static const Vftable vftable;

    RepairPart *construct();            // the constructor
    // Its own functions in the base's slots
    RepairPart *own_deleting_destructor(unsigned flags);  // 3: the deleting destructor
    int own_read(Stream *stream);               // 1: read
    int own_write(Stream *stream);              // 2: written
    int own_tick(int a);                // 40: its turn back carried on
    int own_can_repair_units();         // 228 to 232: bits 0 to 4 of those values
    int own_can_repair_buildings();
    int own_can_capture_disabled_vehicles();
    int own_can_capture_disabled_buildings();
    int own_can_capture_vehicles();     // LS 244 and 245: bits 6 and 7
    int own_can_capture_buildings();
    int own_can_paint();

    // The third animation's frames, run from one of its values to the next
    void FUN_0052e490();                // 0x78 to 0x7c
    void FUN_0052e4d0();                // 0x80 to 0x84
    void start_animation();             // 0x88 to 0x8c, either way
    void FUN_0052e560();                // 0x90 to 0x94
    void FUN_0052e5b0();                // 0x98 to 0x9c
    void FUN_0052e600();                // 0xa0 to 0xa4, either way
    void FUN_0052e660();                // 0xa8 to 0xac
    void FUN_0052e6b0();                // 0xb0 to 0xb4
    void FUN_0052e700();                // 0xb8 to 0xbc, either way
    int show_next_frame();              // the next one: 0 at the end
    int FUN_0052e7b0(int heading);      // whether it can turn to a heading
    int FUN_0052e800(int heading);      // turned to one: 1 once it's there
    void turn_back();                   // it turns back to its middle

    int animation_frames_left;          // how many frames are left
    signed char animation_step;         // 1 or -1: which way they go
    BYTE part_flags;                    // bit 0: it turns back
};

// A vehicle with one (0x1c0 bytes; constructor 0x52e880): the actions 19 to
// 22, the states 42 to 53
class RepairVehicle : public Vehicle {
public:
    static const Vftable vftable;

    RepairVehicle *construct();         // the constructor
    // Its own functions in the base's slots
    RepairVehicle *own_deleting_destructor(unsigned flags);  // 3: the deleting destructor
    int own_read(Stream *stream);               // 1: read
    int own_write(Stream *stream);              // 2: written
    void FUN_0052ece0();                // 8: its part found, its colour its player's
    void own_release_all();             // 14 and 15: let go of by a level
    void own_leave_level(Level *level);
    void own_repair_object(CountedObject *object);  // 197 to 200: the actions 19 to 22
    void own_capture_object(CountedObject *object);
    void own_paint_object(CountedObject *object, WORD color);
    void own_improve_object(CountedObject *object);
    int own_is_repairing();             // 201 to 204: whether it does it
    int own_is_capturing();
    int own_is_painting();
    int own_is_improving();
    int own_can_repair_units();         // 205 to 210: what its part can do
    int own_can_repair_buildings();
    int own_can_capture_disabled_vehicles();
    int own_can_capture_disabled_buildings();
    int own_can_paint();
    int own_can_improve();
    int own_can_repair_object(CActive *object);  // 211 to 214: whether it can do it to an
    int own_can_capture_object(CActive *object);  // object: repair a friend's, capture a
    int own_can_paint_object(CActive *object);  // disabled one, paint, and better a
    int own_can_improve_object(CActive *object);  // friend's
    int own_reaches_object(CActive *object);    // 215 and 216: whether it can from where it
    int own_reaches_object_from(CActive *object, int x, int y, int z);  // is, and from a tile
    int own_repair_place_x(CActive *object);    // 217 to 219: the tile to do it from
    int own_repair_place_y(CActive *object);
    int own_repair_place_layer(CActive *object);
    int own_set_paint_number(int color);  // 220: the player's number to paint with
    void own_set_improves_weapons(int off);  // 221 to 223: bits 0 to 2 of +0x19c
    void own_set_improves_chassis(int off);
    void own_set_improves_shield(int off);
    int own_can_capture_vehicles();     // LS 244 and 245: what its part can do
    int own_can_capture_buildings();
    void own_add_script_commands(SelectionCommandArray *commands);  // 361: its script's commands added, those
                                        // its part can do
    int own_has_command(int command);   // LS 396: whether it has one of them
    void own_set_cursors(CursorTable *cursors);    // 350: what a click on each kind of thing does
    void own_change_player(PlayerPart *part, int b);    // 360, ChangePlayer
    void own_take_up_action();          // 365: the action asked for taken up
    void own_stop_action();             // 366: stopped, as its script is

    // Its other functions
    void FUN_0052ed10();                // its part found: on it, or on one of its weapons
    void FUN_0052fef0();                // the actions 19 to 22 taken up
    int advance_repairer();             // 364: a tick of its action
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
    BYTE field_1b1;
    int is_in_reach;
    int field_1b8;
    BYTE unknown_1bc[4];
};

#endif
