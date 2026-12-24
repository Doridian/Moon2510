// The views: up to three (DAT_00a3d22c, the current one by DAT_009dc90c),
// each with four cameras, the current one by its index. A camera is a
// counted handle on a record in DAT_009dc7e0, which holds where it looks.
#ifndef E2150_VIEW_H
#define E2150_VIEW_H

#include "player.h"
#include "string.h"

// A camera (0x10 bytes; vtable 0x73c824, one slot; 0x658a79 makes them and
// 0x65af10 sets one up, with a record of its own)
class Class_0073c824 : public Class_0073d168 {
public:
    // Set up, with a record of its own: its level, and its name
    int FUN_0065af10(Class_0073a940 *level, const char *name);
    void FUN_0065aff0(Class_0073a940 *level);       // to a level, and the middle of it
    void FUN_0065b060(int x, int y, int at_once);   // to a place in its level
    Class_0073c824 *FUN_0065adb0(unsigned flags);   // slot 0: the deleting destructor, which
                                                    // takes its record away
    Class_0073a940 *LS_006693b0();      // its record's level

    static const Vftable vftable;

    int field_8;                        // its record's index in DAT_009dc7e0
    Type_006fe590 field_c;              // its name
};

// The cameras (vtable 0x73c748; the array at 0xa3d1a0)
class Class_0073c748 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073c748 *FUN_0065b8f0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Class_0073c824 Element;

    Class_0073c824 **field_4;           // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};
extern "C" Class_0073c748 DAT_00a3d1a0;

// A view (0x30 bytes; vtable 0x73c828, one slot; constructor 0x65b080)
class Class_0073c828 {
public:
    virtual Class_0073c828 *FUN_0065b1a0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    // The constructor: its index, its cameras by their level, the current one's
    // index, whether it's shown, and whether it's the current view
    Class_0073c828 *FUN_0065b080(int index, Class_0073c824 **cameras, int current, int shown,
                                 int chosen);
    void FUN_0065b1f0(Class_0073c824 *camera, int current, int slot);
    void FUN_0065b300(int record);
    Class_0073c824 *FUN_004030c0(int index);    // a camera, or the current one below 0

    int field_4;                        // its index
    int field_8;                        // where it is on the screen: left
    int field_c;                        // top
    int field_10;                       // right
    int field_14;                       // bottom
    int field_18;                       // whether it's shown
    int field_1c;                       // the current camera's index
    Class_0073c824 *field_20[4];        // the cameras, counted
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
    void FUN_005fc400(int steps, float x, float y, float distance, float angle, float slope,
                      int up);

    float field_0[3];                   // what brings the map to where it looks: added to x and
                                        // y; the depth is this z less the turned height and row
    float field_c;                      // the ground's height under it, followed slowly
    float field_10;
    float field_14[2];                  // where it looks, in tiles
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
    int field_88;                       // its level's index in DAT_00767aac
    float field_8c[3];                  // on its way: where to, and how far,
    float field_98;                     // the angle
    float field_9c;                     // and the slope;
    float field_a0[3];                  // what a step adds to each
    float field_ac;
    float field_b0;
    int field_b4;                       // whether it's on its way
    int field_b8;                       // how many steps are left
    float field_bc;                     // how much it shakes
    Class_0073d150 *field_c0;           // counted, or 0: the unit it follows
    int field_c4;                       // whether it turns with the unit
    int field_c8;                       // the ground's height is to be taken at once
};

// The cameras' records (vtable 0x73aec8; the array at DAT_009dc7e0, which
// 0x5fcc20 resizes)
class Class_0073aec8 {
public:
    virtual void FUN_00404110();
    virtual void FUN_00404120();
    virtual void FUN_00404120_s2();
    virtual Class_0073aec8 *FUN_005fd000(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_005fcc20(int size, int grow, int release);     // MFC's SetSize

    // MFC's RemoveAt with a count of one, inline
    __forceinline void remove_at(int index)
    {
        int move = field_8 - (index + 1);
        Type_005fb9b0 *gone = &field_4[index];
        for (int count = 1; count; count--, gone++)
            if (gone->field_c0)
                gone->field_c0->give_up();
        if (move)
            memcpy(&field_4[index], &field_4[index + 1], move * sizeof *field_4);
        field_8--;
    }

    Type_005fb9b0 *field_4;             // the records
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

extern "C" Class_0073c828 *DAT_00a3d22c[3];
extern "C" int DAT_009dc90c;            // the current view's index
extern "C" Class_0073aec8 DAT_009dc7e0;
extern "C" Type_005fb9b0 DAT_009dc840;  // the current camera's record, copied (0x5fba90)

// The current view, or 0
inline Class_0073c828 *current_view()
{
    if (DAT_009dc90c < 0 || DAT_009dc90c > 2)
        return 0;
    return DAT_00a3d22c[DAT_009dc90c];
}

// A view by its index, -1 for the current one (0 if there's none), as
// FUN_00403080 has it, inline
inline Class_0073c828 *view_by_index(int index)
{
    if (index == -1) {
        if (DAT_009dc90c < 0 || DAT_009dc90c > 2)
            return 0;
        return DAT_00a3d22c[DAT_009dc90c];
    }
    if (index >= 0)
        return DAT_00a3d22c[index];
    return DAT_00a3d22c[DAT_009dc90c];
}

// The level the current view's camera looks at, or 0 without a view
inline Class_0073a940 *current_view_level()
{
    Class_0073c828 *view = current_view();
    if (view)
        return DAT_00767aac[DAT_009dc7e0.field_4[view->field_20[view->field_1c]->field_8].field_88];
    return 0;
}

// A view by its index, -1 for the current one; 0 if there's none
extern "C" Class_0073c828 *__stdcall FUN_00403080(int index);

// The view brought to the level (0x654380); 0 if it wasn't
extern "C" int __stdcall FUN_00654380(Class_0073a940 *level, Class_0073c828 *view, int a);
extern "C" int __stdcall FUN_006544c0(int a, Class_0073c828 *view, int b);   // 0x5725c0's

// The camera (0x5fca20, 0x5fc1e0: the current view's record in 0x9dc7e4)
extern "C" void __stdcall FUN_005fca20(int a);
extern "C" void __stdcall FUN_005fc800(int view);     // -1 for the current one
extern "C" void __stdcall FUN_005fc5e0(int view);
extern "C" void __stdcall FUN_005fc1e0(float x, float y, float z, float a, float b, int c);
extern "C" void __stdcall FUN_005fc2c0(int a, float x, float y, float z, float b, float c, int d,
                                       int e);

#endif
