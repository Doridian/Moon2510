// The console's variables and commands of the scene (src/scene.h),
// registered as the program starts: the day's light in its six parts, what's
// shown over the units, the film on a texture, the frames' statistics and the
// tests. Each is registered only if those before it were.
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "console.h"
#include "film.h"
#include "scene.h"

// How the console takes a function that's given an object with the text
typedef int (__stdcall *ObjectHandler)(ConsoleValue);

extern "C" int __stdcall parse_colour(LightColour *color, const char *text);
extern "C" int __stdcall read_colour(LightColour *color, const char *text);
extern "C" void __stdcall set_movie(const char *name);      // a movie's name (src/screendraw.cpp)
extern "C" void free_level_meshes();    // the meshes nobody holds let go of (src/meshes.cpp)
extern "C" __int64 game_clock();        // the clock

extern "C" int g_moving_shadows_on;
extern "C" int g_clock_is_speedy;
extern "C" int g_shows_hit_points_bar;
extern "C" int g_shows_shield_bar;
extern "C" int g_shows_electronics_bar;
extern "C" int g_shows_ammunition_bar;
extern "C" int g_shows_experience_bar;
extern "C" int g_shows_temperature_bar;
extern "C" int g_shows_damaged_selection;
extern "C" int g_damaged_selection_ticks;
extern "C" int DAT_007501ac;            // Graph.OldMap: nothing of ours reads it, nor the next three
extern "C" int g_textures_a_frame;
extern "C" int DAT_009db8e8;            // Graph.Extra.Kajtek
extern "C" int DAT_009db8ac;            // Stats.mem
extern "C" int DAT_009db8a8;            // Stats.Auto
extern "C" int g_marks_other_leaders;
extern "C" int g_objects_drawn;
extern "C" int g_bed_is_bright;
extern "C" int g_cursor_drawn;
extern "C" float g_button_camera_scale;
extern "C" int g_zoom_in;
extern "C" float g_ship_shadow_height;
extern "C" int g_draws_lamp_spots;
extern "C" int g_forced_cursor;
extern "C" int g_views_are_tinted;
extern "C" int g_forced_mesh_direction;
extern "C" int g_only_interface_drawn;
extern "C" int g_banners_shown;
extern "C" int g_placement_test;
extern "C" int g_shows_side_colours;
extern "C" int g_cursor_size;
// The marks over the units and buildings (src/screendraw.cpp)
extern "C" Mesh *g_noise_mesh;
extern "C" Mesh *g_scream_mesh;
extern "C" Mesh *g_disabled_mesh;
extern "C" Mesh *g_disabled_building_mesh;
extern "C" Mesh *g_no_power_mesh;

extern "C" ByteText g_shown_texture_name;  // a texture shown
extern "C" int g_logo_ticks_left;       // how much longer the logo is shown
extern "C" __int64 g_statistics_asked_time;  // when the statistics were asked for, 0 when they aren't
extern "C" const char g_float_format[];  // the text of a whole number,
extern "C" const char g_number_format[];  // of the volume,
extern "C" const char LSDAT_0076961c[]; // and of four numbers

// --- the commands ------------------------------------------------------------------------

extern "C" int __stdcall graph_logo_command()
{
    g_logo_ticks_left = 0xff;
    return 1;
}

// The film: shown,
extern "C" int __stdcall graph_video_show_command(const char *file)
{
    return g_film_player.open(file);
}

// put somewhere on the screen,
extern "C" int __stdcall graph_video_set_rect_command(const char *text)
{
    float place[4];
    if (sscanf(text, LSDAT_0076961c, &place[0], &place[1], &place[2], &place[3]) != 4)
        return 0;
    g_film_player.shown_part[0] = place[0];
    g_film_player.shown_part[1] = place[1];
    g_film_player.shown_part[2] = place[2];
    g_film_player.shown_part[3] = place[3];
    return 1;
}

// going on or held still,
extern "C" int __stdcall graph_video_play_command(const char *text)
{
    if (!g_film_player.is_shown())
        return 0;
    int on;
    if (sscanf(text, g_number_format, &on) != 1)
        return 0;
    return g_film_player.set_running(on);
}

// and at a part of it
extern "C" int __stdcall graph_video_seek_command(const char *text)
{
    if (!g_film_player.is_shown())
        return 0;
    float part;
    if (sscanf(text, g_float_format, &part) != 1)
        return 0;
    return g_film_player.set_place(part);
}

// The statistics, from now on or not
extern "C" int __stdcall switch_statistics()
{
    g_statistics_asked_time = game_clock();
    return 1;
}

extern "C" int __stdcall stats_off_command()
{
    g_statistics_asked_time = 0;
    return 1;
}

// The meshes read again from their files, the marks' too
extern "C" void __stdcall graph_mesh_cache_clear_command()
{
    Mesh **marks[5] = {
        &g_noise_mesh, &g_scream_mesh, &g_disabled_mesh, &g_disabled_building_mesh, &g_no_power_mesh,
    };
    ByteText names[5], unused;
    int i;
    for (i = 0; i < 5; i++)
        names[i].init();
    unused.init();
    for (i = 0; i < 5; i++) {
        names[i].assign((*marks[i])->name.chars());
    }
    for (i = 0; i < 5; i++) {
        if (*marks[i])
            (*marks[i])->release_reference();
        *marks[i] = 0;
    }
    free_level_meshes();
    for (i = 0; i < 5; i++) {
        Mesh *mesh = load_mesh(names[i].chars());
        if (*marks[i])
            (*marks[i])->release_reference();
        *marks[i] = mesh;
    }
    names[4].release();
    names[3].release();
    names[2].release();
    unused.release();
    names[1].release();
    names[0].release();
}

// A texture to show
extern "C" void __stdcall graph_texture_show_command(const char *name)
{
    g_shown_texture_name.assign(name);
}

// --- registered --------------------------------------------------------------------------

extern "C" int g_scene_commands_added;
extern "C" void add_scene_commands()
{
    g_scene_commands_added = TRUE
            && Command().add_int_function("Graph.Logo", graph_logo_command)->add()
            && Command().add_int("Graph.SpeedyClock", g_clock_is_speedy)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.ObjectShadows", g_moving_shadows_on)
            ->limits(0, 1)->add()
            && Command().add_text_function("Graph.Diffuse0", (ObjectHandler)parse_colour,
                                           g_ambient_light_colours[0])->add()
            && Command().add_text_function("Graph.Diffuse1", (ObjectHandler)parse_colour,
                                           g_ambient_light_colours[1])->add()
            && Command().add_text_function("Graph.Diffuse2", (ObjectHandler)parse_colour,
                                           g_ambient_light_colours[2])->add()
            && Command().add_text_function("Graph.Diffuse3", (ObjectHandler)parse_colour,
                                           g_ambient_light_colours[3])->add()
            && Command().add_text_function("Graph.Diffuse4", (ObjectHandler)parse_colour,
                                           g_ambient_light_colours[4])->add()
            && Command().add_text_function("Graph.Diffuse5", (ObjectHandler)parse_colour,
                                           g_ambient_light_colours[5])->add()
            && Command().add_text_function("Graph.Ambient0", (ObjectHandler)parse_colour,
                                           g_sun_light_colours[0])->add()
            && Command().add_text_function("Graph.Ambient1", (ObjectHandler)parse_colour,
                                           g_sun_light_colours[1])->add()
            && Command().add_text_function("Graph.Ambient2", (ObjectHandler)parse_colour,
                                           g_sun_light_colours[2])->add()
            && Command().add_text_function("Graph.Ambient3", (ObjectHandler)parse_colour,
                                           g_sun_light_colours[3])->add()
            && Command().add_text_function("Graph.Ambient4", (ObjectHandler)parse_colour,
                                           g_sun_light_colours[4])->add()
            && Command().add_text_function("Graph.Ambient5", (ObjectHandler)parse_colour,
                                           g_sun_light_colours[5])->add()
            && Command().add_text_function("Graph.RainDrop.Color0", (ObjectHandler)read_colour,
                                           g_rain_colours[0])->add()
            && Command().add_text_function("Graph.RainDrop.Color1", (ObjectHandler)read_colour,
                                           g_rain_colours[1])->add()
            && Command().add_text_function("Graph.RainDrop.Color2", (ObjectHandler)read_colour,
                                           g_rain_colours[2])->add()
            && Command().add_text_function("Graph.RainDrop.Color3", (ObjectHandler)read_colour,
                                           g_rain_colours[3])->add()
            && Command().add_text_function("Graph.RainDrop.Color4", (ObjectHandler)read_colour,
                                           g_rain_colours[4])->add()
            && Command().add_text_function("Graph.RainDrop.Color5", (ObjectHandler)read_colour,
                                           g_rain_colours[5])->add()
            && Command().add_text_function("Graph.RainDrop.EndColor0", (ObjectHandler)read_colour,
                                           g_rain_end_colours[0])->add()
            && Command().add_text_function("Graph.RainDrop.EndColor1", (ObjectHandler)read_colour,
                                           g_rain_end_colours[1])->add()
            && Command().add_text_function("Graph.RainDrop.EndColor2", (ObjectHandler)read_colour,
                                           g_rain_end_colours[2])->add()
            && Command().add_text_function("Graph.RainDrop.EndColor3", (ObjectHandler)read_colour,
                                           g_rain_end_colours[3])->add()
            && Command().add_text_function("Graph.RainDrop.EndColor4", (ObjectHandler)read_colour,
                                           g_rain_end_colours[4])->add()
            && Command().add_text_function("Graph.RainDrop.EndColor5", (ObjectHandler)read_colour,
                                           g_rain_end_colours[5])->add()
            && Command().add_text_function("Graph.Snowflake.Color0", (ObjectHandler)read_colour,
                                           g_snow_colours[0])->add()
            && Command().add_text_function("Graph.Snowflake.Color1", (ObjectHandler)read_colour,
                                           g_snow_colours[1])->add()
            && Command().add_text_function("Graph.Snowflake.Color2", (ObjectHandler)read_colour,
                                           g_snow_colours[2])->add()
            && Command().add_text_function("Graph.Snowflake.Color3", (ObjectHandler)read_colour,
                                           g_snow_colours[3])->add()
            && Command().add_text_function("Graph.Snowflake.Color4", (ObjectHandler)read_colour,
                                           g_snow_colours[4])->add()
            && Command().add_text_function("Graph.Snowflake.Color5", (ObjectHandler)read_colour,
                                           g_snow_colours[5])->add()
            && Command().add_text_function("Graph.Snowflake.EndColor0", (ObjectHandler)read_colour,
                                           g_snow_end_colours[0])->add()
            && Command().add_text_function("Graph.Snowflake.EndColor1", (ObjectHandler)read_colour,
                                           g_snow_end_colours[1])->add()
            && Command().add_text_function("Graph.Snowflake.EndColor2", (ObjectHandler)read_colour,
                                           g_snow_end_colours[2])->add()
            && Command().add_text_function("Graph.Snowflake.EndColor3", (ObjectHandler)read_colour,
                                           g_snow_end_colours[3])->add()
            && Command().add_text_function("Graph.Snowflake.EndColor4", (ObjectHandler)read_colour,
                                           g_snow_end_colours[4])->add()
            && Command().add_text_function("Graph.Snowflake.EndColor5", (ObjectHandler)read_colour,
                                           g_snow_end_colours[5])->add()
            && Command().add_int("Graph.SunLightAngle", g_sun_light_angle)
            ->limits(0, 64)->add()
            && Command().add_int("Graph.Selection.Show.HP", g_shows_hit_points_bar)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Selection.Show.Shield", g_shows_shield_bar)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Selection.Show.Electronics", g_shows_electronics_bar)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Selection.Show.Ammo", g_shows_ammunition_bar)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Selection.Show.Experience", g_shows_experience_bar)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Selection.Show.Temperature", g_shows_temperature_bar)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Selection.Show.DamagedSelection", g_shows_damaged_selection)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Selection.DamagedSelectionTicks", g_damaged_selection_ticks)
            ->limits(-1, 1000)->add()
            && Command().add_int("Graph.Selection", g_looks_under_mouse)
            ->limits(0, 1)->add()
            && Command().set_int_text_function("Graph.Video.Show", graph_video_show_command)->add()
            && Command().set_int_text_function("Graph.Video.SetRect", graph_video_set_rect_command)->add()
            && Command().set_int_text_function("Graph.Video.Play", graph_video_play_command)->add()
            && Command().set_int_text_function("Graph.Video.Seek", graph_video_seek_command)->add()
            && Command().add_int("Graph.OldMap", DAT_007501ac)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Extra.Reload", g_textures_a_frame)
            ->limits(0, 100)->add()
            && Command().add_int("Graph.Extra.Kajtek", DAT_009db8e8)
            ->limits(0, 1)->add()
            && Command().add_text_function("Graph.Fog.Color0", (ObjectHandler)parse_colour,
                                           g_fog_colours[0])->add()
            && Command().add_text_function("Graph.Fog.Color1", (ObjectHandler)parse_colour,
                                           g_fog_colours[1])->add()
            && Command().add_text_function("Graph.Fog.Color2", (ObjectHandler)parse_colour,
                                           g_fog_colours[2])->add()
            && Command().add_text_function("Graph.Fog.Color3", (ObjectHandler)parse_colour,
                                           g_fog_colours[3])->add()
            && Command().add_text_function("Graph.Fog.Color4", (ObjectHandler)parse_colour,
                                           g_fog_colours[4])->add()
            && Command().add_text_function("Graph.Fog.Color5", (ObjectHandler)parse_colour,
                                           g_fog_colours[5])->add()
            && Command().add_float("Graph.Fog.A0", g_fog_a[0])->add()
            && Command().add_float("Graph.Fog.A1", g_fog_a[1])->add()
            && Command().add_float("Graph.Fog.A2", g_fog_a[2])->add()
            && Command().add_float("Graph.Fog.A3", g_fog_a[3])->add()
            && Command().add_float("Graph.Fog.A4", g_fog_a[4])->add()
            && Command().add_float("Graph.Fog.A5", g_fog_a[5])->add()
            && Command().add_float("Graph.Fog.B0", g_fog_b[0])->add()
            && Command().add_float("Graph.Fog.B1", g_fog_b[1])->add()
            && Command().add_float("Graph.Fog.B2", g_fog_b[2])->add()
            && Command().add_float("Graph.Fog.B3", g_fog_b[3])->add()
            && Command().add_float("Graph.Fog.B4", g_fog_b[4])->add()
            && Command().add_float("Graph.Fog.B5", g_fog_b[5])->add()
            && Command().add_float("Graph.Fog.C0", g_fog_c[0])->add()
            && Command().add_float("Graph.Fog.C1", g_fog_c[1])->add()
            && Command().add_float("Graph.Fog.C2", g_fog_c[2])->add()
            && Command().add_float("Graph.Fog.C3", g_fog_c[3])->add()
            && Command().add_float("Graph.Fog.C4", g_fog_c[4])->add()
            && Command().add_float("Graph.Fog.C5", g_fog_c[5])->add()
            && Command().add_int_function("Stats.Clear", switch_statistics)->add()
            && Command().add_int_function("Stats.On", switch_statistics)->add()
            && Command().add_int_function("Stats.Off", stats_off_command)->add()
            && Command().add_int("Stats.mem", DAT_009db8ac)->add()
            && Command().add_int("Stats.Auto", DAT_009db8a8)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Selection.Leader", g_marks_other_leaders)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Mesh", g_objects_drawn)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Bed.Bright", g_bed_is_bright)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Mouse.Pointer", g_cursor_drawn)
            ->limits(0, 1)->add()
            && Command().add_float("Graph.Mesh.Perspective", g_button_camera_scale)
            ->limits(0.01f, 20.0f)->add()
            && Command().add_int("Graph.Zoomin", g_zoom_in)
            ->limits(0, 4)->add()
            && Command().add_float("Graph.Shadow.Ship", g_ship_shadow_height)
            ->limits(0.0f, 1.0f)->add()
            && Command().add_int("Graph.Mesh.Spots", g_draws_lamp_spots)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Cursor.Force", g_forced_cursor)
            ->limits(-1, 100)->add()
            && Command().add_int("Graph.View.Covers", g_views_are_tinted)
            ->limits(0, 1)->add()
            && Command().set_function("Graph.Mesh.Cache.Clear", graph_mesh_cache_clear_command)->add()
            && Command().add_int("Graph.Angle", g_forced_mesh_direction)
            ->limits(-1, 255)->add()
            && Command().set_text_function("Graph.Outro", set_movie)->add()
            && Command().add_int("Graph.Freeze", g_only_interface_drawn)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.StrangeShadow", g_tests_shadows)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Banners", g_banners_shown)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.PlacementTest", g_placement_test)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.ShowSidecolor", g_shows_side_colours)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Cursor.Size", g_cursor_size)
            ->limits(0, 256)->add()
            && Command().set_text_function("Graph.Texture.Show", graph_texture_show_command)->add();
}

extern "C" void add_scene_commands_at_start()
{
    add_scene_commands();
}
