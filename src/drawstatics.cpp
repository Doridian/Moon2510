// The drawing's objects that are there from the program's start to its end:
// the views' and the cameras' arrays, the renderer's, the terrain's and its
// textures. Each is made by a function the C runtime calls first, which has
// it call the one that ends it (as src/levelstatics.cpp and
// src/pagestatics.cpp). The deleting destructors of the arrays' classes are
// beside theirs.
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "view.h"
#include "terrain.h"
#include "renderer.h"
#include "mesh.h"
#include "screen.h"
#include "script.h"
#include "arrays.h"

// The graphics devices' array
class GraphicsDeviceArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual GraphicsDeviceArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Counted **elements;
    int count;
    int room;
    int grow_by;
};

// Those already ended, by bit
extern "C" BYTE g_ended_camera_statics;
extern "C" BYTE DAT_009dc784;
extern "C" BYTE g_ended_vertex_statics;
extern "C" BYTE DAT_009dcdbc;
extern "C" BYTE g_ended_terrain_statics;
extern "C" BYTE g_ended_tunnel_statics;
extern "C" BYTE g_ended_weather_statics;
extern "C" BYTE DAT_00a308c8;
extern "C" BYTE DAT_00a3c8d8;

extern "C" CameraRecordArray g_kept_camera_records;  // the cameras' records put away
extern "C" DrawnView g_current_view;        // the current view's, copied
extern "C" MapObject *g_object_under_mouse;  // the object the mouse is over
extern "C" WordArray DAT_00a20318[3];
extern "C" WeatherCellArray g_weather_flakes[3];
extern "C" CellLightArray g_lava_lights;

template <class A>
static __forceinline void make_empty(A *array, const Vftable *table)
{
    set_vftable(array, table);
    array->elements = 0;
    array->grow_by = 0;
    array->room = 0;
    array->count = 0;
}

static __forceinline void destruct_elements(CameraRecord *elements, int count)
{
    for (; count; count--, elements++)
        let_go(elements->followed);
}

static __forceinline void destruct_elements(Counted **elements, int count)
{
    for (; count; count--, elements++)
        if (*elements)
            (*elements)->less();
}

static __forceinline void destruct_elements(KeptLook *elements, int count)
{
    for (; count; count--, elements++)
        if (elements->texture)
            elements->texture->release_reference();
}

// An array whose elements have nothing to let go of
template <class A>
static __forceinline void end_plain(A *array, const Vftable *table)
{
    set_vftable(array, table);
    if (array->elements) {
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

#define ENDED(guard, bit)                                                      \
    if (guard & bit)                                                           \
        return;                                                                \
    guard |= bit

// An array made and ended
#define ARRAY(make, end, array, name, guard, bit, how)                         \
    extern "C" void end()                                                      \
    {                                                                          \
        ENDED(guard, bit);                                                     \
        how;                                                                   \
    }                                                                          \
                                                                               \
    extern "C" void make()                                                     \
    {                                                                          \
        make_empty(&array, &name::vftable);                                    \
        atexit(end);                                                           \
    }

#define PLAIN(make, end, array, name, guard, bit)                              \
    ARRAY(make, end, array, name, guard, bit, end_plain(&array, &name::vftable))

#define FULL(make, end, array, name, guard, bit)                               \
    ARRAY(make, end, array, name, guard, bit,                                  \
          destruct_array(&array, &name::vftable, array.elements))

// A texture held, made and ended
#define TEXTURE(make, end, texture, guard, bit)                                \
    extern "C" void end()                                                      \
    {                                                                          \
        ENDED(guard, bit);                                                     \
        if (texture)                                                           \
            texture->release_reference();                                      \
    }                                                                          \
                                                                               \
    extern "C" void make()                                                     \
    {                                                                          \
        texture = 0;                                                           \
        atexit(end);                                                           \
    }

// The deleting destructor of an array whose elements have none
#define PLAIN_DELETED(name, destructor)                                        \
    name *name::destructor(unsigned flags)                                     \
    {                                                                          \
        end_plain(this, &name::vftable);                                       \
        if (flags & 1)                                                         \
            deallocate(this);                                                  \
        return this;                                                           \
    }

// --- the views' and the cameras' --------------------------------------------

FULL(FUN_005f9030, FUN_005f9060, g_kept_camera_records, CameraRecordArray, g_ended_camera_statics, 1)
FULL(FUN_005f9100, FUN_005f9130, g_camera_records, CameraRecordArray, g_ended_camera_statics, 2)
PLAIN(FUN_005f91d0, FUN_005f9200, g_drawn_views, DrawnViewArray, g_ended_camera_statics, 4)

extern "C" void FUN_005f92b0()
{
    if (!(g_ended_camera_statics & 8)) {
        g_ended_camera_statics |= 8;
        let_go(g_camera_record.followed);
    }
}

extern "C" void FUN_005f9250()
{
    g_camera_record.empty();
    atexit(FUN_005f92b0);
}

// The current view's, its two places empty
extern "C" void FUN_005f9300()
{
    g_current_view.screen_place.left = 0;
    g_current_view.screen_place.top = 0;
    g_current_view.screen_place.right = 0;
    g_current_view.screen_place.bottom = 0;
    g_current_view.room.left = 0;
    g_current_view.room.top = 0;
    g_current_view.room.right = 0;
    g_current_view.room.bottom = 0;
}

extern "C" void FUN_005f9980()
{
    if (!(DAT_009dc784 & 1)) {
        DAT_009dc784 |= 1;
        let_go(g_object_under_mouse);
    }
}

extern "C" void FUN_005f9960()
{
    g_object_under_mouse = 0;
    atexit(FUN_005f9980);
}

PLAIN_DELETED(DrawnViewArray, deleting_destructor)

// --- the renderer's ---------------------------------------------------------

PLAIN(FUN_005fd0e0, FUN_005fd110, g_monitors, MonitorArray, g_ended_vertex_statics, 1)
PLAIN(FUN_005fd160, FUN_005fd190, g_drawn_vertices, ScreenVertexArray, g_ended_vertex_statics, 2)
PLAIN(FUN_005fd1e0, FUN_005fd210, g_kept_vertices, ScreenVertexArray, g_ended_vertex_statics, 4)
FULL(FUN_005fd260, FUN_005fd290, g_graphics_devices, GraphicsDeviceArray, g_ended_vertex_statics, 8)
FULL(FUN_005feea0, FUN_005feed0, g_kept_looks, KeptLookArray, DAT_009dcdbc, 1)

PLAIN_DELETED(MonitorArray, deleting_destructor)
PLAIN_DELETED(ScreenVertexArray, deleting_destructor)

GraphicsDeviceArray *GraphicsDeviceArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &vftable, elements, flags);
}

KeptLookArray *KeptLookArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &vftable, elements, flags);
}

// A texture let go of by its slot
HeldMeshTexture *HeldMeshTexture::deleting_destructor(unsigned flags)
{
    destroy();
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- the terrain's ----------------------------------------------------------

PLAIN(FUN_00609480, FUN_006094b0, g_cell_lights, CellLightArray, g_ended_terrain_statics, 1)
PLAIN(FUN_00609500, FUN_00609530, g_water_colours, WaterColourArray, g_ended_terrain_statics, 2)
PLAIN(FUN_00609580, FUN_006095b0, g_cell_looks, CellLookArray, g_ended_terrain_statics, 4)

TEXTURE(FUN_00609600, FUN_00609620, g_tile_set_texture, g_ended_terrain_statics, 8)
TEXTURE(FUN_00609650, FUN_00609670, g_water_texture, g_ended_terrain_statics, 0x10)
TEXTURE(FUN_006096a0, FUN_006096c0, g_lava_texture, g_ended_terrain_statics, 0x20)
TEXTURE(FUN_006096f0, FUN_00609710, g_arrows_texture, g_ended_terrain_statics, 0x40)
TEXTURE(FUN_00609740, FUN_00609760, g_terrains_texture, g_ended_terrain_statics, 0x80)
TEXTURE(FUN_00609790, FUN_006097b0, g_resource_texture, g_ended_tunnel_statics, 1)
TEXTURE(FUN_006097e0, FUN_00609800, g_tunnel_wall_texture, g_ended_tunnel_statics, 2)
TEXTURE(FUN_00609830, FUN_00609850, DAT_00a20378, g_ended_tunnel_statics, 4)
TEXTURE(FUN_00609880, FUN_006098a0, g_tunnel_floor_texture, g_ended_tunnel_statics, 8)
TEXTURE(FUN_006098d0, FUN_006098f0, g_tunnel_forbidden_texture, g_ended_tunnel_statics, 0x10)
TEXTURE(FUN_00609920, FUN_00609940, g_tunnel_allowed_texture, g_ended_tunnel_statics, 0x20)
TEXTURE(FUN_00609970, FUN_00609990, g_symbolic_texture, g_ended_tunnel_statics, 0x40)

// Something with nothing to make
extern "C" void FUN_006099c0() {}       // empty in the original too

// Three of them, ended from the last
#define THREE(make, end, arrays, name, guard, bit)                             \
    extern "C" void end()                                                      \
    {                                                                          \
        ENDED(guard, bit);                                                     \
        name *array = &arrays[3];                                              \
        for (int i = 3; --i >= 0;)                                             \
            end_plain(--array, &name::vftable);                                \
    }                                                                          \
                                                                               \
    extern "C" void make()                                                     \
    {                                                                          \
        name *array = arrays;                                                  \
        for (int i = 3; --i >= 0; array++)                                     \
            make_empty(array, &name::vftable);                                 \
        atexit(end);                                                           \
    }

THREE(FUN_006099d0, FUN_00609a10, DAT_00a20318, WordArray, g_ended_tunnel_statics, 0x80)
THREE(FUN_00609a70, FUN_00609ab0, g_weather_flakes, WeatherCellArray, g_ended_weather_statics, 1)

PLAIN(FUN_00609b10, FUN_00609b40, g_shown_corners, ShownCornerArray, g_ended_weather_statics, 2)
PLAIN(FUN_00609b90, FUN_00609bc0, g_lava_lights, CellLightArray, g_ended_weather_statics, 4)

// --- the screens' and the images' -------------------------------------------

TEXTURE(FUN_00618e60, FUN_00618e80, g_screen_texture_1, DAT_00a308c8, 1)
TEXTURE(FUN_00618eb0, FUN_00618ed0, g_screen_texture_2, DAT_00a308c8, 2)
PLAIN(FUN_006199e0, FUN_00619a10, g_held_images, HeldImageArray, DAT_00a3c8d8, 1)

PLAIN_DELETED(HeldImageArray, deleting_destructor)
