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
extern "C" BYTE g_ended_object_under_mouse_static;
extern "C" BYTE g_ended_vertex_statics;
extern "C" BYTE g_ended_kept_looks_static;
extern "C" BYTE g_ended_terrain_statics;
extern "C" BYTE g_ended_tunnel_statics;
extern "C" BYTE g_ended_weather_statics;
extern "C" BYTE g_ended_screen_texture_statics;
extern "C" BYTE g_ended_held_images_static;

extern "C" CameraRecordArray g_kept_camera_records;  // the cameras' records put away
extern "C" DrawnView g_current_view;        // the current view's, copied
extern "C" MapObject *g_object_under_mouse;  // the object the mouse is over
extern "C" WordArray g_weather_cell_indices[3];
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

FULL(construct_kept_camera_records, destruct_kept_camera_records, g_kept_camera_records, CameraRecordArray,
     g_ended_camera_statics, 1)
FULL(construct_camera_records, destruct_camera_records, g_camera_records, CameraRecordArray,
     g_ended_camera_statics, 2)
PLAIN(construct_drawn_views, destruct_drawn_views, g_drawn_views, DrawnViewArray, g_ended_camera_statics, 4)

extern "C" void destruct_camera_record()
{
    if (!(g_ended_camera_statics & 8)) {
        g_ended_camera_statics |= 8;
        let_go(g_camera_record.followed);
    }
}

extern "C" void construct_camera_record()
{
    g_camera_record.empty();
    atexit(destruct_camera_record);
}

// The current view's, its two places empty
extern "C" void construct_current_view()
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

extern "C" void destruct_object_under_mouse()
{
    if (!(g_ended_object_under_mouse_static & 1)) {
        g_ended_object_under_mouse_static |= 1;
        let_go(g_object_under_mouse);
    }
}

extern "C" void construct_object_under_mouse()
{
    g_object_under_mouse = 0;
    atexit(destruct_object_under_mouse);
}

PLAIN_DELETED(DrawnViewArray, deleting_destructor)

// --- the renderer's ---------------------------------------------------------

PLAIN(construct_monitors, destruct_monitors, g_monitors, MonitorArray, g_ended_vertex_statics, 1)
PLAIN(construct_drawn_vertices, destruct_drawn_vertices, g_drawn_vertices, ScreenVertexArray,
      g_ended_vertex_statics, 2)
PLAIN(construct_kept_vertices, destruct_kept_vertices, g_kept_vertices, ScreenVertexArray,
      g_ended_vertex_statics, 4)
FULL(construct_graphics_devices, destruct_graphics_devices, g_graphics_devices, GraphicsDeviceArray,
     g_ended_vertex_statics, 8)
FULL(construct_kept_looks, destruct_kept_looks, g_kept_looks, KeptLookArray, g_ended_kept_looks_static, 1)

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

PLAIN(construct_cell_lights, destruct_cell_lights, g_cell_lights, CellLightArray, g_ended_terrain_statics, 1)
PLAIN(construct_water_colours, destruct_water_colours, g_water_colours, WaterColourArray,
      g_ended_terrain_statics, 2)
PLAIN(construct_cell_looks, destruct_cell_looks, g_cell_looks, CellLookArray, g_ended_terrain_statics, 4)

TEXTURE(construct_tile_set_texture, destruct_tile_set_texture, g_tile_set_texture, g_ended_terrain_statics, 8)
TEXTURE(construct_water_texture, destruct_water_texture, g_water_texture, g_ended_terrain_statics, 0x10)
TEXTURE(construct_lava_texture, destruct_lava_texture, g_lava_texture, g_ended_terrain_statics, 0x20)
TEXTURE(construct_arrows_texture, destruct_arrows_texture, g_arrows_texture, g_ended_terrain_statics, 0x40)
TEXTURE(construct_terrains_texture, destruct_terrains_texture, g_terrains_texture, g_ended_terrain_statics,
        0x80)
TEXTURE(construct_resource_texture, destruct_resource_texture, g_resource_texture, g_ended_tunnel_statics, 1)
TEXTURE(construct_tunnel_wall_texture, destruct_tunnel_wall_texture, g_tunnel_wall_texture,
        g_ended_tunnel_statics, 2)
TEXTURE(construct_unused_terrain_texture, destruct_unused_terrain_texture, DAT_00a41520,
        g_ended_tunnel_statics, 4)
TEXTURE(construct_tunnel_floor_texture, destruct_tunnel_floor_texture, g_tunnel_floor_texture,
        g_ended_tunnel_statics, 8)
TEXTURE(construct_tunnel_forbidden_texture, destruct_tunnel_forbidden_texture, g_tunnel_forbidden_texture,
        g_ended_tunnel_statics, 0x10)
TEXTURE(construct_tunnel_allowed_texture, destruct_tunnel_allowed_texture, g_tunnel_allowed_texture,
        g_ended_tunnel_statics, 0x20)
TEXTURE(construct_symbolic_texture, destruct_symbolic_texture, g_symbolic_texture, g_ended_tunnel_statics,
        0x40)

// Something with nothing to make
extern "C" void FUN_00614720() {}       // empty in the original too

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

THREE(construct_weather_cell_indices, destruct_weather_cell_indices, g_weather_cell_indices, WordArray,
      g_ended_tunnel_statics, 0x80)
THREE(construct_weather_flakes, destruct_weather_flakes, g_weather_flakes, WeatherCellArray,
      g_ended_weather_statics, 1)

PLAIN(construct_shown_corners, destruct_shown_corners, g_shown_corners, ShownCornerArray,
      g_ended_weather_statics, 2)
PLAIN(construct_lava_lights, destruct_lava_lights, g_lava_lights, CellLightArray, g_ended_weather_statics, 4)

// --- the screens' and the images' -------------------------------------------

TEXTURE(construct_screen_texture_1, destruct_screen_texture_1, g_screen_texture_1,
        g_ended_screen_texture_statics, 1)
TEXTURE(construct_screen_texture_2, destruct_screen_texture_2, g_screen_texture_2,
        g_ended_screen_texture_statics, 2)
PLAIN(construct_held_images, destruct_held_images, g_held_images, HeldImageArray, g_ended_held_images_static,
      1)

PLAIN_DELETED(HeldImageArray, deleting_destructor)
