// What's drawn over the objects of a view: the bars of those that are selected,
// under the mouse or hit lately, and the mark of the one that's a platoon's
// first; and the checked pictures that show how a backend puts pixels.
#include <windows.h>
#include "game.h"
#include "globals.h"
#include "array.h"
#include "mesh.h"
#include "player.h"
#include "renderer.h"
#include "scene.h"
#include "terrain.h"
#include "unit.h"
#include "view.h"
#include "objectkind.h"

extern "C" MapObject **DAT_009db434;        // the objects in the view,
extern "C" int DAT_009db438;                // and how many
extern "C" Matrix g_node_to_map;            // the node's to the map
extern "C" int g_node_direction;            // the direction it faces
extern "C" int g_barrel_tilt;               // its barrel's angle
extern "C" Matrix g_map_to_camera;          // from the map to the camera
extern "C" float g_tile_pixels;             // pixels to a tile at a depth of 1
extern "C" float g_screen_middle_x;         // the middle of the screen
extern "C" float g_screen_middle_y;
extern "C" int g_nearer_is_smaller;         // depth is compared by the smaller
extern "C" unsigned g_world_tick;           // the world's tick
extern "C" void __stdcall camera_place(float *x, float *y, float *z);   // where the camera is

// Settings (src/options.cpp): which bars there are
extern "C" int g_shows_hit_points_bar;      // the hit points'
extern "C" int g_shows_shield_bar;          // the shield's
extern "C" int g_shows_electronics_bar;     // the electronics'
extern "C" int g_shows_temperature_bar;     // the temperature's
extern "C" int g_shows_ammunition_bar;      // the ammunition's
extern "C" int g_shows_experience_bar;      // 8 at most (slots 54 and 55)
extern "C" int DAT_009db8e0;                // the mark on others' objects too
extern "C" int DAT_007501c8;                // the bars of what's under the mouse
extern "C" int g_shows_damaged_selection;   // and of what was hit lately,
extern "C" int g_damaged_selection_ticks;   // for so many ticks
extern "C" int g_placement_test;            // which way the checked pictures are put, from 1

extern "C" Texture *g_bars_texture;         // the bars' picture
extern "C" Texture *g_mark_texture;         // the mark's

#define PIXEL (1 / 64.0f)                   // of the bars' picture

// As near as can be, but over what's this near already
static __forceinline float bar_depth()
{
    return g_nearer_is_smaller ? 0.0015f : 0.5005f;
}

static __forceinline void put_corner(ScreenPoint &corner, float x, float y)
{
    corner.parts[2] = bar_depth();
    corner.parts[0] = x;
    corner.parts[1] = y;
}

// A bar around a point: as much of it as part, with a piece of the picture;
// empty: and the rest, with the empty bar's
static __forceinline void draw_bar(float x, float y, float half_width, float half_height, float u_left,
                                   double u_right, float v_top, float v_bottom, double part,
                                   const Colour *color, int empty)
{
    ScreenPoint left_top, left_bottom, right_top, right_bottom, part_top, part_bottom;
    double at = (part + part - 1.0f) * half_width + x;
    put_corner(left_top, x - half_width, y - half_height);
    put_corner(left_bottom, x - half_width, y + half_height);
    put_corner(right_top, x + half_width, y - half_height);
    put_corner(right_bottom, x + half_width, y + half_height);
    put_corner(part_top, (float)at, y - half_height);
    put_corner(part_bottom, (float)at, y + half_height);
    float left = (u_left + PIXEL) * g_texture_scale;
    float right = (float)((u_right - PIXEL) * g_texture_scale);
    float top = (v_top + PIXEL) * g_texture_scale;
    float bottom = (v_bottom - PIXEL) * g_texture_scale;
    g_draw_tinted_triangle(&left_top, color, left, bottom, &part_top, color, right, bottom, &left_bottom,
                           color,
                           left, top);
    g_draw_tinted_triangle(&left_bottom, color, left, top, &part_top, color, right, bottom, &part_bottom,
                           color,
                           right, top);
    if (empty) {
        left = g_texture_scale * (0.5f + PIXEL);
        right = g_texture_scale * (1.0f - PIXEL);
        top = g_texture_scale * (0.875f + PIXEL);
        bottom = g_texture_scale - g_texture_scale * PIXEL;
        g_draw_tinted_triangle(&part_top, color, left, bottom, &right_top, color, right, bottom, &part_bottom,
                               color, left, top);
        g_draw_tinted_triangle(&part_bottom, color, left, top, &right_top, color, right, bottom,
                               &right_bottom,
                               color, right, top);
    }
}

extern "C" void __stdcall draw_bar_picture(float x, float y, float half_width, float half_height, float u_left,
                                   float u_right, float v_top, float v_bottom, float part,
                                   const Colour *color, int empty)
{
    draw_bar(x, y, half_width, half_height, u_left, u_right, v_top, v_bottom, part, color, empty);
}

static __forceinline double positive(double value)
{
    return value < 0.0f ? -value : value;
}

// About how long a way is, by its parts along the axes
static __forceinline double length_of(double a, double b, double c)
{
    if (a > c) {
        if (a > b) {
            if (b > c)
                return b * 0.5f + c * 0.25f + a;
            return b * 0.25f + c * 0.5f + a;
        }
        return a * 0.5f + c * 0.25f + b;
    }
    if (c > b) {
        if (b > a)
            return a * 0.25f + b * 0.5f + c;
        return a * 0.5f + b * 0.25f + c;
    }
    return a * 0.25f + c * 0.5f + b;
}

// An object's bars. selected: they shine; hidden: it's nobody's of ours or our
// friends', and has fewer; marked: with the mark
extern "C" void __stdcall draw_object_bars(MapObject *object, int selected, int hidden, int marked)
{
    g_set_texture_filter(1, 0);
    float alpha;
    if (selected)
        alpha = g_colour_scale;
    else
        alpha = g_colour_scale * 0.5f;
    g_node_to_map.rows[3][3] = 1.0f;
    g_node_to_map.rows[3][0] = object->position.x * (1 / 256.0f);
    g_node_to_map.rows[3][1] = object->position.y * (1 / 256.0f);
    g_node_to_map.rows[3][2] = (object->position.z & 0x1fff) * (1 / 256.0f);
    g_node_direction = object->heading;
    g_barrel_tilt = 0;
    int tilt = -object->tilt & 0xff;
    float sine = g_sines[object->heading], cosine = g_cosines[object->heading];
    float tilt_sine = g_sines[tilt], tilt_cosine = g_cosines[tilt];
    rotation(g_node_to_map, tilt_sine, tilt_cosine, sine, cosine, g_sines[object->roll],
             g_cosines[object->roll], -((double)tilt_sine * cosine), (double)tilt_sine * sine);

    // Where the bars are: the mesh's slot for them, or its middle
    Position place;
    place.x = 0;
    place.y = 0;
    place.z = 0;
    object->mesh->position_of_slot(0x2d, 0, &place);
    double along = 0.0f, across = 0.0f, up = 0.0f;
    if ((short)place.x != -0x8000) {
        along = -(short)place.y * (1 / 256.0f);
        across = (short)place.x * (1 / 256.0f);
        up = (short)place.z * (1 / 256.0f);
    }
    const float (*node)[4] = g_node_to_map.rows;
    float map_x = rounded(node[1][0] * across + node[2][0] * up + node[0][0] * along + node[3][0]);
    double sum = node[0][1] * along + node[1][1] * across;
    sum += node[2][1] * up;
    float map_y = rounded(sum + node[3][1]);
    double map_z = node[0][2] * along + node[1][2] * across;
    map_z += node[2][2] * up;
    map_z += node[3][2];
    const float (*camera)[4] = g_map_to_camera.rows;
    double scale = g_tile_pixels / (camera[1][2] * map_y + camera[0][2] * map_x + camera[2][2] * map_z
                                    + camera[3][2]);
    float x = rounded((camera[1][0] * map_y + camera[0][0] * map_x + camera[3][0]) * scale + g_screen_middle_x);
    float y = rounded((camera[1][1] * map_y + camera[0][1] * map_x + camera[2][1] * map_z + camera[3][1])
                      * scale + g_screen_middle_y);

    // Larger where it's nearer to the camera
    float camera_x, camera_y, camera_z;
    camera_place(&camera_x, &camera_y, &camera_z);
    double away_z = positive(camera_z - g_node_to_map.rows[3][2]);
    double away_y = positive(camera_y - g_node_to_map.rows[3][1]);
    double away_x = positive(camera_x - g_node_to_map.rows[3][0]);
    float away = rounded(length_of(away_x, away_y, away_z) * 0.142857149f);
    g_bars_texture->use(0, 0x1000);
    g_blend_alpha();
    g_set_texture_filter(1, 1);
    double near_by = 1.0f / away;
    Colour color;
    color.parts[3] = alpha;
    float half_width = rounded(near_by * g_half_screen_width * 0.1f);
    float half_height = rounded(g_projection_scale_y * 0.005f);
    float tall = rounded(near_by * g_projection_scale_y * 0.1f);
    color.parts[0] = g_colour_scale;
    color.parts[1] = g_colour_scale;
    color.parts[2] = g_colour_scale;
    double high = near_by * g_projection_scale_y;
    double lower = high * 0.05f + y;
    y = rounded(high * 0.1f + lower);

    int most = g_shows_hit_points_bar ? object->max_hp() : 0;
    int now = object->GetHP();
    double part = (double)now / most;
    float left = rounded(x - half_width);
    draw_bar(x, y, half_width, half_height, 0, part, 0.5f, 0.625f, part, &color, 1);

    most = g_shows_shield_bar ? object->get_max_shield() : 0;
    now = object->GetShield();
    if (most) {
        part = (double)now / most;
        draw_bar(x, rounded(half_height * 1.5f + y), half_width, half_height, 0, part, 0.625f, 0.75f,
                 part, &color, 1);
    }
    float step = rounded(half_height * 1.5f);
    y = rounded(y - step);

    int charged = g_shows_electronics_bar ? (WORD)object->max_electronics() : 0;
    now = charged - object->GetElectronics();
    if (charged) {
        part = (double)now / charged;
        draw_bar(rounded(x - half_width * 0.5f), y, rounded(half_width * 0.45f), half_height, 0.5f,
                 (part + 1.0f) * 0.5f, 0.75f, 0.875f, part, &color, 1);
    }

    most = g_shows_temperature_bar ? (WORD)object->get_max_temperature() : 0;
    now = object->GetTemperature();
    if (most) {
        if (now) {
            float part_now = rounded((double)now / most);
            float half = rounded(half_width * 0.5f);
            draw_bar_picture(half + x, y, half, half_height, 0, part_now * 0.5f, 0.75f, 0.875f, part_now,
                             &color, 0);
        }
        y = rounded(y - step);
    } else if (charged)
        y = rounded(y - step);

    most = g_shows_ammunition_bar && !hidden ? (WORD)object->max_ammo() : 0;
    now = object->GetAmmo();
    if (most) {
        if (most < 24)
            most = 24;
        if (now) {
            draw_bar_picture(x, y, half_width, half_height, 0, now * 0.125f, 0.25f, 0.5f,
                             (float)((double)now / most), &color, 0);
            y = rounded(y - step);
        }
    }

    most = g_shows_experience_bar && !hidden ? (WORD)object->max_rank() : 0;
    now = (WORD)object->get_rank();
    if (most) {
        if (now)
            draw_bar_picture(x, y, half_width, half_height, 0, now * 0.125f, 0, 0.25f,
                             rounded((double)(WORD)object->get_rank() / most), &color, 0);
        y = rounded(y - step);
    }

    if (marked && (!hidden | DAT_009db8e0)) {
        object->get_rank();
        g_mark_texture->use(0, 0x1000);
        float z = 0.0015f;
        if (!g_nearer_is_smaller)
            z = 0.5005f;
        g_draw_rectangle(left, half_width * 0.5f + left, y, y - tall * 0.5f, 0.3125f, 0.6875f, 0.25f, 0.75f,
                         0xffffffff, z);
    }
    g_blend_off();
}

#define IN_PLATOON 0xc00101                 // the kind of what can be in one

// Whether it's the first of its platoon
static __forceinline int is_first(MapObject *object)
{
    if ((object->class_bits() & IN_PLATOON) != IN_PLATOON)
        return 0;
    UnitList *platoon = static_cast<CActive *>(object)->get_leader();
    return platoon && (platoon->units.count ? platoon->units.elements[0].listed_unit : 0) == object;
}

// The bars of the view's objects; under_mouse: the one under it
extern "C" void __stdcall draw_bars(MapObject *under_mouse)
{
    for (int i = 0; i < DAT_009db438; i++) {
        CActive *object = static_cast<CActive *>(DAT_009db434[i]);
        int hidden = 1;
        if (object->player_part()) {
            GameInterface *game = g_interface;
            PlayerPart *player = object->player_part();
            PlayerPart *own = game->get_part();
            if (player && (bit_of(player) & own->friends))
                hidden = 0;
        }
        if (object->is_selected())
            draw_object_bars(object, 1, hidden, is_first(object));
        else if (object == under_mouse && object->FUN_00546c50() && DAT_007501c8)
            draw_object_bars(object, 0, hidden, is_first(under_mouse));
        else if (g_shows_damaged_selection && IS_A(object, OBJECT_ACTIVE)
            && object->FUN_00546c50()
            && (unsigned)(object->LS_0040e020() + g_damaged_selection_ticks) > g_world_tick)
            draw_object_bars(object, 0, hidden, is_first(object));
    }
}

// A picture of white dots, every other one across and down, drawn between these
// pixels; part, rest: how much of it, and beyond its edges
static __forceinline void draw_dots(int size, float left, float right, float top, float bottom,
                                     float part, float rest)
{
    Texture *texture = make_texture(size, size, 1, 0, 0);
    {
        HeldImage image(texture, 0);
        int at = 0;
        for (int y = 0; y < size; y++)
            for (int x = 0; x < size; x++)
                image.pixels[at++] = x & y & 1 ? 0xffffffff : 0xff000000;
    }
    texture->use(0, 0x1000);
    int way = g_placement_test - 1;
    g_draw_rectangle(g_picture_edge_offset[way] + left, g_picture_far_edge_offset[way] + right,
                     g_picture_edge_offset[way] + top,
                     g_picture_far_edge_offset[way] + bottom, g_texture_edge_offset[way] * part,
                     g_texture_far_edge_offset[way] * part + rest,
                     g_texture_edge_offset[way] * part, g_texture_far_edge_offset[way] * part + rest,
                     0xffffffff, NEAREST);
    texture->release_reference();
}

// The checked pictures: as large as they are, a part of one, twice over, and
// a quarter of one
extern "C" void draw_test_pictures()
{
    g_set_textured(0);
    g_draw_rectangle(0, g_picture_far_edge_offset[g_placement_test] + 100.0f, 0, 100.0f, 0, 1.0f, 0, 1.0f,
                     0xffffff00, NEAREST);
    draw_dots(32, 0, 32.0f, 0, 32.0f, 1.0f, 1.0f);
    draw_dots(32, 100.0f, 132.0f, 100.0f, 132.0f, 1.0f, 1.0f);
    draw_dots(64, 200.0f, 264.0f, 200.0f, 264.0f, 0.5f, 1.0f);
    draw_dots(64, 400.0f, 528.0f, 200.0f, 328.0f, 0.5f, 2.0f);
    draw_dots(128, 300.0f, 428.0f, 300.0f, 428.0f, 0.25f, 1.0f);
}
