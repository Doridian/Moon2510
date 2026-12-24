// The views: up to three (g_views, the current one by g_view_index),
// each with four cameras, the current one by its index. A camera is a
// counted handle on a record in g_camera_records, which holds where it looks.
#ifndef E2150_VIEW_H
#define E2150_VIEW_H

#include "player.h"
#include "string.h"
#include "port.h"

// A camera (0x10 bytes; vtable 0x73c824, one slot; 0x658a79 makes them and
// 0x65af10 sets one up, with a record of its own)
class Camera : public Counted {
public:
    // Set up, with a record of its own: its level, and its name
    int FUN_0065af10(Level *level, const char *name);
    void FUN_0065aff0(Level *level);                // to a level, and the middle of it
    void FUN_0065b060(int x, int y, int at_once);   // to a place in its level
    Camera *FUN_0065adb0(unsigned flags);           // slot 0: the deleting destructor, which
                                                    // takes its record away
    Level *LS_006693b0();               // its record's level

    static const Vftable vftable;

    int record_index;                   // its record's index in g_camera_records
    ByteText field_c;                   // its name
};

// The cameras (vtable 0x73c748; the array at 0xa3d1a0)
class Class_0073c748 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073c748 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Camera Element;

    Camera **elements;                  // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};
extern "C" Class_0073c748 DAT_00a3d1a0;

// A view (0x30 bytes; vtable 0x73c828, one slot; constructor 0x65b080)
class View {
public:
    virtual View *deleting_destructor(unsigned flags);     // the deleting destructor

    static const Vftable vftable;

    // The constructor: its index, its cameras by their level, the current one's
    // index, whether it's shown, and whether it's the current view
    View *construct(int index, Camera **cameras, int current, int shown,
                    int chosen);
    void FUN_0065b1f0(Camera *camera, int current, int slot);
    void FUN_0065b300(int record);
    Camera *FUN_004030c0(int index);            // a camera, or the current one below 0

    int field_4;                        // its index
    int field_8;                        // where it is on the screen: left
    int field_c;                        // top
    int field_10;                       // right
    int field_14;                       // bottom
    int field_18;                       // whether it's shown
    int camera_index;                   // the current camera's index
    Camera *cameras[4];                 // the cameras, counted
};

// A camera's record (0xcc bytes; 0x5fb9b0 fills one: the level, where it looks)
struct Type_005fb9b0 {
    __forceinline Type_005fb9b0() { empty(); }

    // As it's made
    __forceinline void empty()
    {
        field_c0 = 0;
        field_bc = 0;
        field_1c = 10;
        field_0[2] = 0;
        field_c = 8;
        field_2c = 0;
        field_20[0] = 0;
        field_20[1] = 0;
        field_28 = 0;
        field_54 = 0;
        field_50 = 0;
        field_3c = 0;
        field_b4 = 0;
        field_c4 = 0;
    }

    // Another's, its object held too (src/camera.cpp)
    void copy(const Type_005fb9b0 &other);
    Type_005fb9b0 &FUN_005d6b70(const Type_005fb9b0 &other);    // the same, out of line

    // src/camera.cpp: moved, turned, brought nearer: a value below 0 leaves
    // what it was. Kept within its level, and above the ground
    void FUN_005fa7b0(float x, float y, float distance, float angle, float slope);
    void FUN_005f9f00();                // a step of its way
    // Sent on its way: how many steps, where to, and whether it turns up or down
    void FUN_005fc400(int steps, float x, float y, float distance, KeptFloat angle, float slope,
                      int up);

    float field_0[3];                   // what brings the map to where it looks: added to x and
                                        // y; the depth is this z less the turned height and row
    float field_c;                      // the ground's height under it, followed slowly
    float field_10;
    float look_at[2];                   // where it looks, in tiles
    float field_1c;                     // how far it is from there
    float field_20[2];                  // how fast it's pushed ahead and aside
    float field_28;
    float field_2c;                     // how fast field_c moves
    float field_30;
    float field_34;                     // how fast it's turned,
    float field_38;                     // and tilted
    float field_3c;                     // its angle round, 0 to 2 pi,
    int field_40;                       // and the same with 256 to a turn
    float field_44;
    float field_48;
    int field_4c;                       // its slope with 256 to a turn
    float field_50;                     // the slope: 0 from straight above
    float field_54;                     // the slope asked for, before the ground is in the way
    float field_58;                     // the scale at depth 1
    float field_5c[2];                  // how x and y make the screen's x,
    float field_64[2];                  // the row's distance ahead,
    float field_6c[2];                  // the height and that distance the depth,
    float field_74[2];                  // and the screen's y
    float field_7c;                     // 1 over the farthest depth drawn
    float field_80;
    int field_84;                       // the layer it looks at: 0 the surface, else the tunnels
    int field_88;                       // its level's index in g_levels
    float field_8c[3];                  // on its way: where to, and how far,
    float field_98;                     // the angle
    float field_9c;                     // and the slope;
    float field_a0[3];                  // what a step adds to each
    float field_ac;
    float field_b0;
    int field_b4;                       // whether it's on its way
    int field_b8;                       // how many steps are left
    float field_bc;                     // how much it shakes
    CountedObject *field_c0;            // counted, or 0: the unit it follows
    int field_c4;                       // whether it turns with the unit
    int field_c8;                       // the ground's height is to be taken at once
};

// The cameras' records (vtable 0x73aec8; the array at g_camera_records, which
// 0x5fcc20 resizes)
class Class_0073aec8 {
public:
    virtual void class_bits();
    virtual void FUN_00404120();
    virtual void FUN_00404120_s2();
    virtual Class_0073aec8 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_005fcc20(int size, int grow, int release);     // MFC's SetSize

    // MFC's RemoveAt with a count of one, inline
    __forceinline void remove_at(int index)
    {
        int move = count - (index + 1);
        Type_005fb9b0 *gone = &elements[index];
        for (int count = 1; count; count--, gone++)
            if (gone->field_c0)
                gone->field_c0->give_up();
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        this->count--;
    }

    Type_005fb9b0 *elements;            // the records
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

extern "C" View *g_views[3];
extern "C" int g_view_index;            // the current view's index
extern "C" Class_0073aec8 g_camera_records;
extern "C" Type_005fb9b0 g_camera_record;  // the current camera's record, copied (0x5fba90)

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
        return g_levels[g_camera_records.elements[view->cameras[view->camera_index]->record_index].field_88];
    return 0;
}

// A view by its index, -1 for the current one; 0 if there's none
extern "C" View *__stdcall get_view(int index);

// The view brought to the level (0x654380); 0 if it wasn't
extern "C" int __stdcall bring_view_to(Level *level, View *view, int a);
extern "C" int __stdcall FUN_006544c0(int a, View *view, int b);             // 0x5725c0's

// The camera (0x5fca20, 0x5fc1e0: the current view's record in 0x9dc7e4)
extern "C" void __stdcall FUN_005fca20(int a);
extern "C" void __stdcall FUN_005fc800(int view);     // -1 for the current one
extern "C" void __stdcall FUN_005fc5e0(int view);
extern "C" void __stdcall FUN_005fc1e0(float x, float y, float z, float a, float b, int c);
extern "C" void __stdcall FUN_005fc2c0(int a, float x, float y, float z, float b, float c, int d,
                                       int e);

#endif
