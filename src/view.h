// The views: up to three (g_views, the current one by g_view_index),
// each with four cameras, the current one by its index. A camera is a
// counted handle on a record in g_camera_records, which holds where it looks.
#ifndef E2150_VIEW_H
#define E2150_VIEW_H

#include "player.h"
#include "string.h"
#include "port.h"

// A camera (0x10 bytes; vtable 0x73c824, one slot; 0x658a79 makes them and
// set_up sets one up, with a record of its own)
class Camera : public Counted {
public:
    // Set up, with a record of its own: its level, and its name
    int set_up(Level *level, const char *name);
    void look_at_level_middle(Level *level);        // to a level, and the middle of it
    void look_at(int x, int y, int at_once);        // to a place in its level
    Camera *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor, which
                                                    // takes its record away
    Level *get_level();                 // its record's level

    static const Vftable vftable;

    int record_index;                   // its record's index in g_camera_records
    ByteText name;                      // its name
};

// The cameras (vtable 0x73c748; the array at g_cameras)
class CameraArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual CameraArray *deleting_destructor(unsigned flags);     // the deleting destructor

    static const Vftable vftable;

    typedef Camera Element;

    Camera **elements;                  // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};
extern "C" CameraArray g_cameras;

// A view (0x30 bytes; vtable 0x73c828, one slot; constructor 0x65b080)
class View {
public:
    virtual View *deleting_destructor(unsigned flags);     // the deleting destructor

    static const Vftable vftable;

    // The constructor: its index, its cameras by their level, the current one's
    // index, whether it's shown, and whether it's the current view
    View *construct(int index, Camera **cameras, int current, int shown,
                    int chosen);
    void set_camera(Camera *camera, int current, int slot);
    void FUN_0065b300(int record);
    Camera *get_camera(int index);              // a camera, or the current one below 0

    int view_number;                    // its index
    int left;                           // where it is on the screen: left
    int top;                            // top
    int right;                          // right
    int bottom;                         // bottom
    int is_shown;                       // whether it's shown
    int camera_index;                   // the current camera's index
    Camera *cameras[4];                 // the cameras, counted
};

// A camera's record (0xcc bytes; move_camera fills one: the level, where it looks)
struct CameraRecord {
    __forceinline CameraRecord() { empty(); }

    // As it's made
    __forceinline void empty()
    {
        followed = 0;
        shaking = 0;
        distance = 10;
        offset[2] = 0;
        ground_height = 8;
        ground_height_speed = 0;
        push_speed[0] = 0;
        push_speed[1] = 0;
        field_28 = 0;
        wanted_slope = 0;
        slope = 0;
        angle = 0;
        is_on_way = 0;
        turns_with_followed = 0;
    }

    // Another's, its object held too (src/camera.cpp)
    void copy(const CameraRecord &other);
    CameraRecord &assign_called(const CameraRecord &other);     // the same, out of line

    // src/camera.cpp: moved, turned, brought nearer: a value below 0 leaves
    // what it was. Kept within its level, and above the ground
    void set_view(float x, float y, float distance, float angle, float slope);
    void step_on_way();                 // a step of its way
    // Sent on its way: how many steps, where to, and whether it turns up or down
    void send_on_way(int steps, float x, float y, float distance, KeptFloat angle, float slope,
                     int up);

    float offset[3];                    // what brings the map to where it looks: added to x and
                                        // y; the depth is this z less the turned height and row
    float ground_height;                // the ground's height under it, followed slowly
    float field_10;                     // (this and the other field_s: only cleared or copied)
    float look_at[2];                   // where it looks, in tiles
    float distance;                     // how far it is from there
    float push_speed[2];                // how fast it's pushed ahead and aside
    float field_28;
    float ground_height_speed;          // how fast ground_height moves
    float field_30;
    float turn_speed;                   // how fast it's turned,
    float tilt_speed;                   // and tilted
    float angle;                        // its angle round, 0 to 2 pi,
    int angle_256;                      // and the same with 256 to a turn
    float field_44;
    float field_48;
    int slope_256;                      // its slope with 256 to a turn
    float slope;                        // the slope: 0 from straight above
    float wanted_slope;                 // the slope asked for, before the ground is in the way
    float scale;                        // the scale at depth 1
    float screen_x_factors[2];          // how x and y make the screen's x,
    float row_factors[2];               // the row's distance ahead,
    float depth_factors[2];             // the height and that distance the depth,
    float screen_y_factors[2];          // and the screen's y
    float inverse_far_depth;            // 1 over the farthest depth drawn
    float field_80;
    int layer;                          // the layer it looks at: 0 the surface, else the tunnels
    int level_index;                    // its level's index in g_levels
    float way_place[3];                 // on its way: where to, and how far,
    float way_angle;                    // the angle
    float way_slope;                    // and the slope;
    float step_place[3];                // what a step adds to each
    float step_angle;
    float step_slope;
    int is_on_way;                      // whether it's on its way
    int steps_left;                     // how many steps are left
    float shaking;                      // how much it shakes
    CountedObject *followed;            // counted, or 0: the unit it follows
    int turns_with_followed;            // whether it turns with the unit
    int height_at_once;                 // the ground's height is to be taken at once
};

// The cameras' records (vtable 0x73aec8; the array at g_camera_records, which
// set_size resizes)
class CameraRecordArray {
public:
    virtual void class_bits();
    virtual void read();
    virtual void write();
    virtual CameraRecordArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void set_size(int size, int grow, int release);         // MFC's SetSize

    // MFC's RemoveAt with a count of one, inline
    __forceinline void remove_at(int index)
    {
        int move = count - (index + 1);
        CameraRecord *gone = &elements[index];
        for (int count = 1; count; count--, gone++)
            if (gone->followed)
                gone->followed->give_up();
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        this->count--;
    }

    CameraRecord *elements;             // the records
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

extern "C" View *g_views[3];
extern "C" int g_view_index;            // the current view's index
extern "C" CameraRecordArray g_camera_records;
extern "C" CameraRecord g_camera_record;   // the current camera's record, copied (use_view)

// The current view, or 0
inline View *current_view()
{
    if (g_view_index < 0 || g_view_index > 2)
        return 0;
    return g_views[g_view_index];
}

// A view by its index, -1 for the current one (0 if there's none), as
// get_view has it, inline
inline View *view_by_index(int index)
{
    if (index == -1) {
        if (g_view_index < 0 || g_view_index > 2)
            return 0;
        return g_views[g_view_index];
    }
    if (index >= 0)
        return g_views[index];
    return g_views[g_view_index];
}

// The level the current view's camera looks at, or 0 without a view
inline Level *current_view_level()
{
    View *view = current_view();
    if (view)
        return g_levels[g_camera_records.elements[view->cameras[view->camera_index]->record_index].level_index];
    return 0;
}

// A view by its index, -1 for the current one; 0 if there's none
extern "C" View *__stdcall get_view(int index);

// The view brought to the level (bring_view_to); 0 if it wasn't
extern "C" int __stdcall bring_view_to(Level *level, View *view, int a);
extern "C" int __stdcall show_surface_or_tunnels(int a, View *view, int b);  // 0x5725c0's

// The camera (take_ground_height_at_once, put_camera: the current view's record)
extern "C" void __stdcall take_ground_height_at_once(int view);
extern "C" void __stdcall restore_camera(int view);   // -1 for the current one
extern "C" void __stdcall keep_camera(int view);
extern "C" void __stdcall put_camera(float x, float y, float distance, float angle, float slope,
                                     int view);
extern "C" void __stdcall send_camera(int steps, float x, float y, float distance, float angle,
                                      float slope, int up, int view);

#endif
