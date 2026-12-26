// The screen drawn: what the game shows, by the backend that's running
// (src/renderer.h). Its start and end, with the pictures and the climates' light
// it draws with; a frame, view by view, with the cursor over it; and the
// players' banners.
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "film.h"
#include "game.h"
#include "globals.h"
#include "array.h"
#include "levels.h"
#include "player.h"
#include "scene.h"
#include "screen.h"
#include "string.h"
#include "window.h"
#include "race.h"
#include "gamestate.h"
#include "port.h"
#include "options.h"
#include "state.h"
#ifdef PORT
#include "wide.h"
#endif

extern "C" int __stdcall start_graphics_device(int device, HWND window);  // the backend started,
extern "C" void __stdcall stop_graphics_device(int window);         // and let go of
extern "C" int __stdcall use_view(int view);        // the current one
extern "C" void __stdcall set_distance_follows_slope(int set);  // the view's level is drawn, or not
extern "C" void __stdcall choose_vertex_lighting(int how);  // how the vertices are lit
extern "C" void measure_picture_edges();            // a picture taken, if one was asked for
extern "C" void save_film_picture();                // the frames' times
extern "C" void drop_unused_textures();
extern "C" void count_frame();
extern "C" void draw_interface();                   // the current view, and the windows over it
extern "C" int mouse_over_map();                    // the windows' cursor,
extern "C" int __stdcall cursor_over_map(MapObject *object, int x, int y);      // and the view's
extern "C" int is_paused();                         // whether the game is paused
extern "C" void __stdcall set_game_state(int state);
extern "C" void FUN_004ede90();
extern "C" void draw_falling_rain();
extern "C" void draw_falling_snow();
extern "C" void draw_tunnels();
extern "C" void make_camera_matrix();               // the camera's matrix made again
extern "C" __int64 game_clock();                    // the clock
extern "C" int measure_clock_rate();                // its rate measured

extern "C" HWND g_game_window;          // the game's window
extern "C" int g_frame_count;           // the tick
extern "C" HINSTANCE g_instance;        // the game's module, for its resources
extern "C" ByteText g_shared_empty_text;  // the empty string
extern "C" int g_mouse_position;        // where the mouse is, in eighths of a pixel
extern "C" int g_mouse_position_y;
extern "C" float g_mouse_screen_x;      // the mouse on the screen, y as the backend has it
extern "C" float g_mouse_screen_y;
extern "C" MapObject *g_object_under_mouse;  // the object it's over
extern "C" DrawnView g_current_view;    // the current view's place, copied
extern "C" int g_view_count;            // how many views there are
extern "C" int g_drawn_frame_count;     // the frames drawn
extern "C" int g_drawn_image_pixels;    // the pixels of the images drawn this frame
extern "C" int g_weather_moves;         // whether the time goes on
extern "C" int g_only_interface_drawn;  // only the interface is drawn
extern "C" int g_cursor_drawn;          // the cursor is drawn
extern "C" int g_objects_drawn;         // the objects are
extern "C" int g_drawn_player_colour;   // the player's colour
extern "C" int g_nearer_is_smaller;     // depth is compared by the smaller
extern "C" int g_view_before_button;    // the view, and a second number, changed
extern "C" int g_followed_slope_before_button;

// The console's commands' settings
extern "C" int g_views_are_tinted;      // the views tinted, a colour each
extern "C" int g_cursor_size;           // the cursor's size, in pixels
extern "C" int g_banners_shown;         // the banners shown
extern "C" int g_placement_test;
extern "C" int g_zoom_in;               // the screen under the mouse shown so many times larger
extern "C" int g_textures_a_frame;      // so many textures made each frame
extern "C" ByteText g_shown_texture_name;  // a texture shown
extern "C" int g_forced_cursor;         // the cursor's number, or -1

extern "C" const char g_tile_place_format[];  // where the tile's place goes, on the console

// How long the last frames took, in seconds, for Graph.DrawDistance
extern "C" float g_last_frame_times[4];
extern "C" int g_first_frame_index;     // the index of the oldest,
extern "C" int g_next_frame_index;      // and of the next

// The pictures and meshes drawn with
extern "C" Texture *g_cursors_texture;      // the cursors
extern "C" Texture *g_first_side_texture;   // the marks in the players' colours, by their
extern "C" Texture *g_second_side_texture;  // two looks (src/options.cpp)
extern "C" Texture *g_mark_texture;
extern "C" Texture *g_bars_texture;
extern "C" Texture *g_shadow_pictures;
extern "C" Texture *g_banner_texture;       // the players' banners, an image each
extern "C" Texture *g_logo_texture_1;       // the logo's three parts
extern "C" Texture *g_logo_texture_2;
extern "C" Texture *g_logo_texture_3;
extern "C" Mesh *g_noise_mesh;
extern "C" Mesh *g_scream_mesh;
extern "C" Mesh *g_disabled_mesh;
extern "C" Mesh *g_disabled_building_mesh;
extern "C" Mesh *g_no_power_mesh;
extern "C" const char g_banner_texture_name[];  // their files
extern "C" const char g_shadow_pictures_texture_name[];
extern "C" const char g_bars_texture_name[];
extern "C" const char g_mark_texture_name[];
extern "C" const char g_second_side_texture_name[];
extern "C" const char g_first_side_texture_name[];
extern "C" const char g_no_power_name[];
extern "C" const char g_disable_building_name[];
extern "C" const char g_disable_name[];
extern "C" const char g_scream_name[];
extern "C" const char g_noise_name[];
extern "C" const char g_cursors_texture_name[];
extern "C" const char g_logo_texture_name_1[];
extern "C" const char g_logo_texture_name_2[];
extern "C" const char g_logo_texture_name_3[];
extern "C" int g_logo_ticks_left;       // how much longer the logo is shown

extern "C" ByteText g_film_to_show;     // the name of a movie to show

extern "C" int g_moving_shadows_on;
extern "C" int g_statistics_asked_time;
extern "C" int DAT_009fca7c;
extern "C" int g_damaged_selection_ticks;

#define CLOSE 0.001f
#define WHITE 0xffffffff

#define COUNT(array) (sizeof(array) / sizeof(*(array)))

__forceinline void set_mesh(Mesh *&slot, Mesh *mesh)
{
    if (slot)
        slot->release_reference();
    slot = mesh;
}

#define BANNER 32                       // a banner's width and height
#define BANNERS 16
#define BANNER_NUMBER(colour) ((colour) << 12)

// --- the start and the end ---------------------------------------------------------------

// The light, the sun, the fog, the rain and the snow in each of the six parts of a day
static __forceinline void set_climates()
{
    static const float light[PARTS][3] = {
        { 0.05f, 0.05f, 0.05f }, { 0.05f, 0.05f, 0.05f }, { 0.25f, 0.25f, 0.25f },
        { 0.35f, 0.35f, 0.35f }, { 0.35f, 0.35f, 0.35f }, { 0.3f, 0.2f, 0.15f },
    };
    static const float sun[PARTS][3] = {
        { 0.25f, 0.25f, 0.25f }, { 0.25f, 0.25f, 0.25f }, { 0.4f, 0.4f, 0.4f },
        { 0.75f, 0.75f, 0.6f }, { 0.75f, 0.75f, 0.6f }, { 0.65f, 0.4f, 0.35f },
    };
    static const float fog[PARTS][3] = {
        { 0, 0, 0 }, { 0, 0, 0 }, { 0.5f, 0.5f, 0.5f },
        { 0.7f, 0.7f, 0.7f }, { 0.7f, 0.7f, 0.7f }, { 0.6f, 0.4f, 0.3f },
    };
    static const float direction[PARTS][3] = {
        { -0.707f, -0.707f, 0 }, { 0.707f, -0.707f, 0 }, { 0.707f, 0, 0.577f },
        { 0.707f, 0.707f, 1.7f }, { -0.707f, 0.707f, 1.7f }, { -0.707f, 0, 0.577f },
    };
    static const float grey[PARTS] = { 0.5f, 0.5f, 0.8f, 1.0f, 1.0f, 0.8f };
    static const float alpha[PARTS] = { 48.0f, 48.0f, 48.0f, 56.0f, 56.0f, 48.0f };
    static const float a[PARTS] = { 2.0f, 2.0f, 4.0f, 4.0f, 4.0f, 2.0f };
    static const float b[PARTS] = { 1.0f, 1.0f, 1.3f, 1.0f, 1.0f, 1.0f };
    static const float c[PARTS] = { 0, 0, 0, -100.0f, -100.0f, 0 };

    for (int i = 0; i < PARTS; i++) {
        for (int j = 0; j < 3; j++) {
            g_underwater_ambient_colours[i][j] = 0;
            g_underwater_sun_colours[i][j] = 0;
            g_ambient_light_colours[i][j] = light[i][j];
            g_sun_light_colours[i][j] = sun[i][j];
            g_fog_colours[i][j] = fog[i][j];
            g_light_sun_directions[i][j] = direction[i][j];
            g_rain_colours[i][j] = grey[i];
            g_rain_end_colours[i][j] = grey[i];
            g_snow_colours[i][j] = grey[i];
            g_snow_end_colours[i][j] = grey[i];
        }
        g_rain_colours[i][3] = alpha[i];
        g_rain_end_colours[i][3] = 0;
        g_snow_colours[i][3] = 255.0f;
        g_snow_end_colours[i][3] = 0;
        g_fog_a[i] = a[i];
        g_fog_b[i] = b[i];
        g_fog_c[i] = c[i];
    }
    g_fog_colour[0] = 0;
    g_fog_colour[1] = 0;
    g_fog_colour[2] = 0;
}

// The renderer started on a device, over the window. 0 if it can't be
extern "C" int __stdcall start_renderer(int device, HWND window)
{
    if (!start_graphics_device(device, window))
        return 0;
    array_set_size_step(&g_seen_objects, 200, -1, 1);
    array_set_size_step(&g_seen_effects, 200, -1, 1);
    array_set_size_step(&g_seen_first_effects, 200, -1, 1);
    set_texture(g_cursors_texture, find_texture(g_cursors_texture_name));
    g_statistics_asked_time = 0;
    DAT_009fca7c = 0;
    set_mesh(g_noise_mesh, load_mesh(g_noise_name));
    set_mesh(g_scream_mesh, load_mesh(g_scream_name));
    set_mesh(g_disabled_mesh, load_mesh(g_disable_name));
    set_mesh(g_disabled_building_mesh, load_mesh(g_disable_building_name));
    set_mesh(g_no_power_mesh, load_mesh(g_no_power_name));
    set_texture(g_first_side_texture, find_texture(g_first_side_texture_name));
    set_texture(g_second_side_texture, find_texture(g_second_side_texture_name));
    set_texture(g_mark_texture, find_texture(g_mark_texture_name));
    set_texture(g_bars_texture, find_texture(g_bars_texture_name));
    set_texture(g_shadow_pictures, find_texture(g_shadow_pictures_texture_name));
    set_texture(g_banner_texture, make_texture(BANNER, BANNER, BANNERS, 0, g_banner_texture_name));
    g_banner_texture->set_image_counts(1, BANNERS, 1);
    for (int i = 0; i < BANNERS; i++) {
        HeldImage banner(g_banner_texture, BANNER_NUMBER(i));
        memset(banner.pixels, 0, BANNER * BANNER * sizeof(DWORD));
    }
    g_logo_ticks_left = 0;
    g_sun_light_angle = 35;
    g_shows_shield_bar = 1;
    g_shows_hit_points_bar = 1;
    g_shows_electronics_bar = 0;
    g_shows_experience_bar = 1;
    g_shows_ammunition_bar = 1;
    g_shows_temperature_bar = 0;
    g_shows_damaged_selection = 1;
    g_damaged_selection_ticks = 60;
    g_looks_under_mouse = 1;
    g_moving_shadows_on = 1;
    set_climates();
    return 1;
}

// Let go of, the window too if asked
extern "C" void __stdcall stop_renderer(int window)
{
    set_texture(g_cursors_texture, 0);
    stop_graphics_device(window);
    set_texture(g_bars_texture, 0);
    set_texture(g_shadow_pictures, 0);
    set_texture(g_banner_texture, 0);
    set_texture(g_logo_texture_1, 0);
    set_texture(g_logo_texture_2, 0);
    set_texture(g_logo_texture_3, 0);
    set_mesh(g_noise_mesh, 0);
    set_mesh(g_scream_mesh, 0);
    set_mesh(g_disabled_mesh, 0);
    set_mesh(g_disabled_building_mesh, 0);
    set_mesh(g_no_power_mesh, 0);
    set_texture(g_first_side_texture, 0);
    set_texture(g_second_side_texture, 0);
    set_texture(g_mark_texture, 0);
    g_film_player.close();
}

template <class T>
__forceinline void release(T *&slot)
{
    if (slot)
        slot->Release();
    slot = 0;
}

void ShownFilm::close()
{
    release(picture_surface);
    release(picture_sample);
    release(field_8);
    release(field_4);
    release(field_0);
    set_texture(texture, 0);
    set_texture(second_texture, 0);
}

// The cursors' file; 0 if there's none
extern "C" int __stdcall load_cursors(const char *file)
{
    Texture *texture = find_texture(file);
    set_texture(g_cursors_texture, texture);
    return texture != 0;
}

// The name of a movie to show, set, and given
extern "C" void __stdcall set_movie(const char *name)
{
    g_film_to_show.assign(name);
}

extern "C" ByteText *next_movie()
{
    return &g_film_to_show;
}

// --- the players' banners ----------------------------------------------------------------

// A player's banner made black
extern "C" void __stdcall clear_banner(Player *player)
{
    int colour = player->colour;
    if (g_banner_texture) {
        HeldImage banner(g_banner_texture, BANNER_NUMBER(colour));
        memset(banner.pixels, 0, BANNER * BANNER * sizeof(DWORD));
    }
}

// A colour's banner from a texture's file
extern "C" void __stdcall load_banner(ByteText *name, int colour)
{
    Texture *texture = find_texture(name->chars());
    if (texture) {
        {
            HeldImage banner(g_banner_texture, BANNER_NUMBER(colour));
            HeldImage from(texture, 0);
            for (int i = 0; i < BANNER * BANNER; i++)
                banner.pixels[i] = from.pixels[i];
        }
        texture->release_reference();
    }
}

// The texts of the resources with the banners' directory and files
#define TEXT_BANNERS 0x1000

static __forceinline void load_text(ByteText &out, unsigned id)
{
    char text[256];
    unsigned length = LoadStringA(g_instance, id, text, 255);
    out.make(text, length);
}

static __forceinline void banner_file(ByteText &file, unsigned id)
{
    ByteText directory, name, path;
    load_text(directory, TEXT_BANNERS);
    load_text(name, id);
    join_path_called(&path, directory.chars(), name.chars());
    name.destroy();
    directory.destroy();
    file.ref(&path);
    path.destroy();
}

// A player's banner its race's
extern "C" void __stdcall set_race_banner(Player *player)
{
    int colour = player->colour;
    ByteText file;
    file.init();
    switch (player->race) {
    case RACE_UCS:
        banner_file(file, 0x1003);
        break;
    case RACE_ED:
        banner_file(file, 0x1002);
        break;
    case RACE_LC:
        banner_file(file, 0x1004);
        break;
    default:
        file.release();
        return;
    }
    load_banner(&file, colour);
    file.release();
}

// --- the cursor --------------------------------------------------------------------------

#define ZOOMED 32                       // pixels of the screen, across and down

// The screen under the mouse shown large, at the top; right, below: of which
// pixels, from the mouse; at: where. Its texture is the caller's to let go of
static __forceinline Texture *draw_zoomed(int below, int lines, float at)
{
    int x = (int)g_mouse_screen_x;
    int y = (int)g_mouse_screen_y + below;
    int last_x = g_device_width - (ZOOMED - 1);
    int last_y = g_device_height - lines;
    x = x < 0 ? 0 : x > last_x ? last_x : x;
    y = y < 0 ? 0 : y > last_y ? last_y : y;
    Texture *texture = make_texture(ZOOMED, ZOOMED, 1, 0, 0);
    {
        HeldImage image(texture, 0);
        g_read_screen(x, y, x + ZOOMED - 1, y + ZOOMED - 1, image.pixels);
    }
    texture->use(0, 0x1000);
    g_set_texture_filter(0, 0);
    int size = g_zoom_in * ZOOMED;
    double part = 1.0f / g_zoom_in;
    float to = part * g_texture_far_edge_offset[0] + 1.0f;
    float from = (double)rounded(part) * g_texture_edge_offset[0];
    g_draw_rectangle(g_picture_edge_offset[0] + at, (float)(size + (int)at) + g_picture_far_edge_offset[0],
                     g_picture_edge_offset[0] + 100.0f, (float)(size + 100) + g_picture_edge_offset[0],
                     from, to, from, to, WHITE, NEAREST);
    g_set_texture_filter(1, 0);
    return texture;
}

// One of the cursors' images drawn, its point at x and y: the .tex says
// where that is in it, how many ticks each of its four quarters is shown for,
// and whether they go back and forth. once: only once, by the game's own count
extern "C" void __stdcall draw_cursor_image(float x, float y, float width, float height, int cursor, int once)
{
    g_cursors_texture->use(cursor, 0x1000);
    const TextureImage *image = &g_cursors_texture->texture_images.elements[cursor];
    int ticks = image->extra_numbers[3];
    int back = image->extra_numbers[2];
    if (!ticks)
        ticks = 1;
    double left = (double)image->extra_numbers[0] * width * (1 / 32.0f);
    float right = rounded(width - left);
    float below = rounded((double)(32 - image->extra_numbers[1]) * height * (1 / 32.0f));
    float above = rounded((double)height - below);

    ScreenPoint a, b, c, d;
    a.parts[0] = c.parts[0] = (float)(int)(x - left);
    a.parts[1] = b.parts[1] = (float)(int)((double)below + y);
    b.parts[0] = d.parts[0] = (float)(int)((double)right + x);
    c.parts[1] = d.parts[1] = (float)(int)((double)y - above);
    a.parts[2] = b.parts[2] = c.parts[2] = d.parts[2] = NEAREST;
    Colour white;
    white.set(g_colour_scale, g_colour_scale, g_colour_scale);

    int step;
    if (once) {
        step = g_interface->ticks_since_click() / ticks;
        if (step > (back ? 6 : 3))
            return;
    } else
        step = (unsigned)g_frame_count / (unsigned)ticks;
    if (back) {
        step %= 6;
        if (step == 4)
            step = 2;
        else if (step == 5)
            step = 1;
    } else
        step &= 3;

    float half = g_texture_scale * 0.5f;
    double u = (step & 1) * half;
    float v = rounded((step >> 1 & 1) * half);
    double far_side = (double)g_texture_far_edge_offset[1] - 1 / 64.0f;
    float u_left = g_texture_edge_offset[1] + u + 1 / 64.0f;
    float u_right = ((step & 1) + 1.0f) * half + far_side;
    float v_top = g_texture_edge_offset[1] + v + 1 / 64.0f;
    float v_bottom = ((step >> 1 & 1) + 1.0f) * half + far_side;
    g_draw_fogged_triangle(&a, &white, u_left, v_bottom, 255.0f, &b, &white, u_right, v_bottom, 255.0f,
                           &c, &white, u_left, v_top, 255.0f);
    g_draw_fogged_triangle(&b, &white, u_right, v_bottom, 255.0f, &d, &white, u_right, v_top, 255.0f,
                           &c, &white, u_left, v_top, 255.0f);
}

#define VIEW_CURSORS 0x24               // the numbers from here on: the view's to choose

// The cursor drawn: up to four images over each other, a byte each
extern "C" void __stdcall draw_cursor(MapObject *object)
{
    int x = g_tile_under_mouse_x;
    int y = g_tile_under_mouse_y;
    unsigned cursor = mouse_over_map();
    if ((int)cursor >= VIEW_CURSORS)
        cursor = cursor_over_map(object, x, y);
    else if (g_game_state < GAME_NONE && g_interface)
        g_interface->close_building_tip();
    float width = g_half_screen_width * 0.1f;
    float height = g_projection_scale_y * -0.1f;
#ifdef PORT
    // A tenth of half the screen's width: on a wide one as on 4:3 of its height
    float most = interface_width((float)g_screen_width_float, (float)g_screen_height_float) * 0.05f;
    width = most;
    height = height < 0 ? -most : most;
#endif
    if (g_cursor_size)
        width = height = (float)g_cursor_size;
    g_mouse_screen_x = (float)(g_mouse_position / 8);
    double down = g_mouse_position_y / 8;
    if (g_projection_scale_y > 0)
        down = g_screen_height_float - down;
    g_mouse_screen_y = (float)down;
    if (g_zoom_in > 0 && g_zoom_in < 5) {
        Texture *first = draw_zoomed(0, 0, 200.0f);
        Texture *second = draw_zoomed(1, ZOOMED - 1, 400.0f);
        second->release_reference();
        first->release_reference();
    }
    if (g_forced_cursor >= 0)
        cursor = g_forced_cursor;
    draw_cursor_image(g_mouse_screen_x, g_mouse_screen_y, width, height, cursor & 0xff, 0);
    if (cursor >> 8 & 0xff)
        draw_cursor_image(g_mouse_screen_x, g_mouse_screen_y, width, height, cursor >> 8 & 0xff, 0);
    if (cursor >> 16 & 0xff)
        draw_cursor_image(g_mouse_screen_x, g_mouse_screen_y, width, height, cursor >> 16 & 0xff, 0);
    if (cursor >> 24)
        draw_cursor_image(g_mouse_screen_x, g_mouse_screen_y, width, height, cursor >> 24, 1);
}

// --- a frame -----------------------------------------------------------------------------

#define LOGO_PART 192                   // the logo: three of these across, one down

__forceinline void load_texture(Texture *&slot, const char *file)
{
    if (!slot)
        set_texture(slot, find_texture(file));
}

// The logo over a black screen that goes away
extern "C" void draw_logo()
{
    if (g_logo_ticks_left <= 0) {
        g_logo_ticks_left = 0;
        return;
    }
    load_texture(g_logo_texture_1, g_logo_texture_name_1);
    load_texture(g_logo_texture_2, g_logo_texture_name_2);
    load_texture(g_logo_texture_3, g_logo_texture_name_3);
    float x = (float)((g_device_width - 3 * LOGO_PART) >> 1);
    float y = (float)((g_device_height - LOGO_PART) >> 1);
    int gone = abs((g_logo_ticks_left & 0xff) - 0x80);
    if (gone < 0x40)
        gone = 0x40;
    int alpha = (int)((1.0f - (gone - 0x40) * (1 / 64.0f)) * 255.0f);
    DWORD colour = alpha << 24 | 0xffffff;
    g_logo_texture_1->use(0, 0x1000);
    g_blend_alpha();
    g_draw_rectangle(0, x, 0, (float)g_device_height, 0, 0, 0, 0, colour, CLOSE);
    g_draw_rectangle(x + 3 * LOGO_PART, (float)g_device_width, 0, (float)g_device_height, 0, 0, 0, 0, colour,
                     CLOSE);
    g_draw_rectangle(x, x + 3 * LOGO_PART, 0, y, 0, 0, 0, 0, colour, CLOSE);
    g_draw_rectangle(x, x + 3 * LOGO_PART, y + LOGO_PART, (float)g_device_height, 0, 0, 0, 0, colour, CLOSE);
    Texture *parts[3] = { g_logo_texture_1, g_logo_texture_2, g_logo_texture_3 };
    for (int i = 0; i < 3; i++) {
        parts[i]->use(0, 0x1000);
        g_blend_alpha();
        g_draw_rectangle(x, x + LOGO_PART, y, y + LOGO_PART, 0, 1.0f, 0, 1.0f, colour, CLOSE);
        x += LOGO_PART;
    }
    g_logo_ticks_left -= 4;
}

// A colour the fog has now, or black, as the backend takes it
static __forceinline void fog_colour(Colour &colour, int fog)
{
    colour.set(0, 0, 0);
    if (fog)
        colour.set(g_fog_colour[0], g_fog_colour[1], g_fog_colour[2]);
}

static __forceinline void fill(const RECT &place, DWORD colour, float z)
{
    g_draw_rectangle((float)(unsigned)place.left, (float)(unsigned)place.right,
                     (float)(unsigned)place.top, (float)(unsigned)place.bottom, 0, 0, 0, 0, colour, z);
}

static __forceinline float shaken(float place, float by)
{
    return (0x80 - rand() % 0x100) * by * (1 / 2304.0f) + place;
}

#ifdef PORT
// port/render/underground.cpp: the vehicles in the tunnels, through the ground
extern "C" void moon_draw_underground();
#endif

// A view of the game drawn; object: what's under the mouse
static __forceinline void draw_view(int view, int first, int current, MapObject **object)
{
    g_kept_face_count = 0;
    g_frame_number++;
    set_day_light();
    FUN_004ede90();
    RECT place = g_current_view.screen_place;
    POINT mouse;
    mouse.y = (int)(g_projection_scale_y > 0 ? g_screen_height_float - g_mouse_screen_y : g_mouse_screen_y);
    mouse.x = (int)g_mouse_screen_x;
    if (PtInRect(&place, mouse)) {
        start_finding_tile_under_mouse();
        g_mouse_in_drawn_view = 1;
    } else {
        g_mouse_in_drawn_view = 0;
        stop_finding_tile_under_mouse();
    }
    shown_fog_mode();
    Colour fog;
    fog.parts[0] = g_fog_colour[0] * g_colour_scale;
    fog.parts[1] = g_fog_colour[1] * g_colour_scale;
    fog.parts[2] = g_fog_colour[2] * g_colour_scale;
    fog.parts[3] = 1.0f;
    g_set_fog_colour(&fog);
    g_drawn_right = -2;
    g_drawn_bottom = -2;
    g_drawn_left = -1;
    g_drawn_top = -1;
    if (view_camera().shaking > 0 && !is_paused() && !view_camera().is_on_way) {
        take_ground_height_at_once(g_view_index);
        float by = view_camera().shaking;
        float y = shaken(g_camera_record.look_at[1], by);
        float x = shaken(g_camera_record.look_at[0], by);
        put_camera(x, y, -1.0f, -1.0f, -1.0f, -1);
    }
    make_camera_matrix();
    if (!first) {
        // The first is cleared with the screen
        Colour clear;
        fog_colour(clear, shown_fog_mode() == 2);
        g_set_textured(0);
        g_test_depth(0);
        DWORD colour = ((int)(clear.blue() * g_colour_scale) * 0x100
                        + (int)(clear.green() * g_colour_scale)) * 0x100
                       + (int)(clear.red() * g_colour_scale);
        fill(g_current_view.screen_place, colour | 0xff000000, g_depth_far - 0.001f);
        g_test_depth(1);
    }
    FUN_004ede90();
    if (prepare_seen_cells()) {
        find_cell_fog();
        if (view_camera().layer) {
            gather_objects(g_game_state == GAME_EDITOR, 1);
            draw_tunnels();
        } else {
            gather_objects(g_game_state == GAME_EDITOR, 0);
            draw_ground();
        }
        draw_lava();
#ifdef PORT
        if (!view_camera().layer)
            moon_draw_underground();
#endif
        if (g_objects_drawn)
            draw_objects(object);
        if (!view_camera().layer)
            draw_water();
        draw_shadows();
        g_set_fog(0);
        draw_lamp_beams();
        g_set_fog(1);
        g_write_depth(0);
        g_draw_kept_faces(0);
        g_write_depth(1);
        g_kept_face_count = 0;
        if (g_objects_drawn)
            draw_effects();
        g_write_depth(0);
        g_draw_kept_faces(0);
        g_write_depth(1);
        g_kept_face_count = 0;
        draw_reached_heights();
        if (view_camera().layer)
            draw_transparent_tunnel_walls();
        else {
            draw_falling_rain();
            draw_falling_snow();
        }
        draw_bars(*object);
    }
    if (view != g_view_count) {
        // The place's depth cleared for the one in it
        g_set_textured(0);
        g_blend_alpha();
        g_test_depth(0);
        g_write_depth(1);
        fill(g_current_view.screen_place, 0, CLOSE);
        g_test_depth(1);
        g_blend_off();
    }
    if (g_views_are_tinted) {
        g_set_textured(0);
        g_blend_alpha();
        switch (view) {
        case 0:
            fill(place, 0x400000ff, NEAREST);
            break;
        case 1:
            fill(place, 0x4000ff00, NEAREST);
            break;
        case 2:
            fill(place, 0x40ff0000, NEAREST);
            break;
        case 3:
            fill(place, 0x40404040, NEAREST);
            break;
        }
    }
}

// A frame's time kept, and how far the land is drawn made less or more by
// the last three
static __forceinline void keep_time(__int64 time)
{
    if (!g_clock_rate)
        measure_clock_rate();
    int now = g_next_frame_index;
    g_next_frame_index = (now + 1) % 4;
    g_last_frame_times[now] = (KeptFloat)time / ((KeptFloat)(DWORD)g_clock_rate * 1000.0f);
    if ((g_next_frame_index - g_first_frame_index + 4) % 4 == 3) {
        float longest = 0;
        for (int i = 0; i < 3; i++)
            if (g_last_frame_times[(g_first_frame_index + i) % 4] >= longest)
                longest = g_last_frame_times[(g_first_frame_index + i) % 4];
        g_first_frame_index = (g_first_frame_index + 1) % 4;
        if (longest > 1 / 12.0f) {
            g_draw_distance -= 0.25f;
            return;
        }
        if (longest >= 1 / 18.0f)
            return;
    }
    g_draw_distance += 0.25f;
}

// The screen drawn. still: the time doesn't go on in it
#ifdef PORT
// port/platform/: whether OpenGL is this thread's. The ticks' draws too, for the
// progress of a level a script loads, and nothing is seen of it in the original
bool moon_draws_here();
void moon_draw_minimap();               // the map view, for this frame (port/runtime/minimap.cpp)
#endif

// A frame: each view, the current one last, the interface over them, and the cursor; the object
// under the mouse is found on the way. still: the weather is left as it is
extern "C" void __stdcall draw_screen(int still)
{
    HWND window = g_game_window;
    if (!g_renderer_running || GetForegroundWindow() != window)
        return;
#ifdef PORT
    if (!moon_draws_here())
        return;
#endif
    __int64 time = game_clock();
    if (g_only_interface_drawn) {
        g_frame_number++;
        Colour none = { { 0, 0, 0, 0 } };
        if (g_begin_frame(&none, 0)) {
            draw_interface();
            time = game_clock() - time;
            g_end_frame(1);
            save_film_picture();
        }
        keep_time(time);
        return;
    }
    if (!still)
        g_weather_moves = !is_paused();

    int current = g_view_index;
    Colour clear;
    fog_colour(clear, 0);
    if (current >= 0) {
        for (int i = 0; i <= g_view_count; i++) {
            if (i != current && use_view(i == g_view_count ? current : i)) {
                set_day_light();
                fog_colour(clear, g_game_state < GAME_NONE && g_view_index >= 0
                    && shown_fog_mode() == 2);
                use_view(current);
                break;
            }
        }
    }
    measure_picture_edges();
    g_frame_number++;
    clear.parts[0] *= g_colour_scale;
    clear.parts[1] *= g_colour_scale;
    clear.parts[2] *= g_colour_scale;
    clear.parts[3] = 1.0f;
    if (g_begin_frame(&clear, 1)) {
        choose_vertex_lighting(0);
        if (g_game_state == GAME_NOT_YET)
            set_game_state(4);
        drop_unused_textures();
        count_frame();
        g_drawn_image_pixels = 0;
        g_drawn_frame_count++;
        MapObject *object = 0;
        g_mouse_screen_x = (float)(g_mouse_position / 8);
        g_mouse_screen_y = (float)(g_mouse_position_y / 8);
        if (g_projection_scale_y > 0)
            g_mouse_screen_y = g_screen_height_float - g_mouse_screen_y;
        if (g_game_state < GAME_NONE && g_view_index >= 0) {
            g_drawn_player_colour = g_interface->get_part()->player->colour;
            int first = 1;
            current = g_view_index;
            for (int i = 0; i <= g_view_count; i++) {
                if (i != current && use_view(i == g_view_count ? current : i)) {
                    draw_view(i, first, current, &object);
                    first = 0;
                }
            }
            g_test_depth(1);
            g_blend_off();
            use_view(current);
        }
        for (int i = 0; i < g_textures_a_frame; i++) {
            Texture *texture = make_texture(64, 64, 1, 0, 0);
            texture->use(0, 0x1000);
            if (texture)
                texture->release_reference();
        }
        g_kept_face_count = 0;
#ifdef PORT
        moon_draw_minimap();
#endif
        draw_interface();
        if (g_film_player.is_shown())
            g_film_player.show_frame();
        char text[256];
        sprintf(text, g_tile_place_format, g_tile_under_mouse_x, g_tile_under_mouse_y);
        print_console_at(3, 8, text);
        draw_console();
        if (g_cursor_drawn)
            draw_cursor(object);
        MapObject *old = g_object_under_mouse;
        g_object_under_mouse = object;
        if (object)
            object->references++;
        if (old)
            old->give_up();
        draw_logo();
        if (g_shown_texture_name.buffer && g_shown_texture_name.buffer->length) {
            Texture *texture = find_texture(g_shown_texture_name.chars());
            texture->use(0, 0x1000);
            g_set_texture_filter(0, 0);
            g_draw_rectangle(0, 256.0f, 0, 256.0f, 0, 1.0f, 0, 1.0f, WHITE, CLOSE);
            g_set_texture_filter(1, 0);
            if (texture)
                texture->release_reference();
        }
        if (g_placement_test)
            draw_test_pictures();
        if (g_banners_shown) {
            for (int i = 0; i < BANNERS; i++) {
                g_banner_texture->use(BANNER_NUMBER(i), 0x1000);
                int x = i % 4 * 64 + 100;
                int y = i / 4 * 64 + 100;
                g_draw_rectangle((float)x + g_picture_edge_offset[1], (float)(x + BANNER)
                                 + g_picture_far_edge_offset[1],
                                 (float)y + g_picture_edge_offset[1], (float)(y + BANNER)
                                 + g_picture_far_edge_offset[1],
                                 g_texture_edge_offset[1], g_texture_far_edge_offset[1] + 1.0f,
                                 g_texture_edge_offset[1], g_texture_far_edge_offset[1] + 1.0f,
                                 WHITE, g_nearer_is_smaller ? CLOSE : 0.5f);
            }
        }
        time = game_clock() - time;
        g_end_frame(1);
        save_film_picture();
        if (object)
            object->give_up();
    }
    keep_time(time);
}

// Only the interface drawn from now on, as a game is loaded, over a last
// picture of it; progress: its window, drawn with it. Or the game again
extern "C" void __stdcall show_only_interface(int shown, Dialog *progress)
{
    if (!shown) {
        g_cursor_drawn = 1;
        g_only_interface_drawn = 0;
        return;
    }
    g_cursor_drawn = 0;
    if (!g_only_interface_drawn) {
        g_weather_moves = 0;
        draw_screen(1);
        draw_screen(1);
        draw_screen(1);
    }
    g_only_interface_drawn = 1;
    if (progress)
        progress->set_procedure(0, 0, 1, 0);
    draw_screen(0);
}

void ClearedRect::clear()
{
    left = 0;
    top = 0;
    right = 0;
    bottom = 0;
}
