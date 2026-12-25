// The console's variables and commands of what's drawn and heard: the
// cameras', the renderer's, the shadows', the terrain's and the textures',
// registered as the program starts. Each is registered only if those before
// it were.
#include <windows.h>
#include <stdio.h>
#include "console.h"
#include "renderer.h"
#include "terrain.h"

// The one that's let go of by the destructor out of line
struct Registered : public ConsoleEntry {
    __forceinline ~Registered() { destruct_called(); }
};

// How the console takes a function that's given an object with the text
typedef int (__stdcall *ObjectHandler)(ConsoleValue);

// Whether each function's were registered. Those that start with TRUE let go
// of the first as of the others, before the next; without it it's kept to the end
extern "C" int g_camera_settings_added;
extern "C" int g_view_commands_added;
extern "C" int g_renderer_commands_added;
extern "C" int g_shadow_setting_added;
extern "C" int g_terrain_commands_added;
extern "C" int g_display_commands_added;
extern "C" int g_texture_settings_added;

extern "C" int g_limits_camera_slope;
extern "C" float g_camera_push_friction;
extern "C" float g_camera_push_force;
extern "C" float g_camera_height_friction;
extern "C" float g_camera_height_force;
extern "C" float g_greatest_camera_slope;
extern "C" float g_least_camera_slope;
extern "C" float g_greatest_camera_distance;
extern "C" float g_least_camera_distance;
extern "C" float g_distance_share;
extern "C" float g_slope_share;
extern "C" int g_distance_follows_slope;
extern "C" float g_distance_slope_limit;
extern "C" float g_stereo_depth;
extern "C" int g_keeps_camera_in_border;
extern "C" float g_ear_distance;
extern "C" float g_full_volume_distance;
extern "C" int g_uses_sse;
extern "C" int g_draws_lights;
extern "C" float g_node_light_share;
extern "C" int g_vertical_sync;
extern "C" int g_saves_every_frame;
extern "C" float g_shadow_intensity;
extern "C" int g_draws_quake;
extern "C" int g_shows_forbidden_tunnels;
extern "C" float g_fog_factor;
extern "C" float g_fog_power;
extern "C" float g_fog_offset;
extern "C" float g_mip_map_factor;
extern "C" int g_fog_is_smooth;
extern "C" int g_draws_cloud_shadows;
extern "C" int g_console_shown;
extern "C" int g_shows_reloading;
extern "C" int g_textures_on;

extern "C" int __stdcall follow_command();
extern "C" int __stdcall follow_alpha_command();
extern "C" int __stdcall look_at_command(const char *text);
extern "C" int __stdcall delayed_look_at_command(const char *text);
extern "C" int __stdcall save_screen_picture();
extern "C" int __stdcall graph_ambient_command(const char *text);
extern "C" int __stdcall graph_diffuse_command(const char *text);
extern "C" void __stdcall graph_set_gamma_command(const char *text);
extern "C" int __stdcall graph_tunnels_test_command();
extern "C" void __stdcall clear_console();
extern "C" int __stdcall read_colour(Colour *color, const char *text);
extern "C" int __stdcall parse_colour(LightColour *color, const char *text);

// The cameras'
extern "C" void add_camera_settings()
{
    g_camera_settings_added = TRUE
            && Command().add_int("Graph.Limited.View", g_limits_camera_slope)
            ->limits(0, 1)->add()
            && Command().add_float("Graph.Friction", g_camera_push_friction)->add()
            && Registered().add_float("Graph.Force", g_camera_push_force)->add()
            && Registered().add_float("Graph.FrictionH", g_camera_height_friction)->add()
            && Registered().add_float("Graph.ForceH", g_camera_height_force)->add()
            && Registered().add_float("Graph.ViewAngle.Max", g_greatest_camera_slope)->add()
            && Registered().add_float("Graph.ViewAngle.Min", g_least_camera_slope)->add()
            && Registered().add_float("Graph.Zoom.Max", g_greatest_camera_distance)->add()
            && Registered().add_float("Graph.Zoom.Min", g_least_camera_distance)->add()
            && Registered().add_float("Graph.Zoom.A", g_distance_share)->add()
            && Registered().add_float("Graph.ViewAngle.A", g_slope_share)->add()
            && Registered().add_int("Graph.ViewAngle.Auto", g_distance_follows_slope)->add()
            && Registered().add_float("Graph.Limit", g_distance_slope_limit)->add()
            && Registered().add_float("Graph.3D", g_stereo_depth)
            ->limits(0.0f, 10.0f)->add();
}

// The cameras' commands and the ears'
extern "C" void add_view_commands()
{
    g_view_commands_added = TRUE
            && Command().add_int_function("Follow", follow_command)->add()
            && Command().add_int_function("FollowAlpha", follow_alpha_command)->add()
            && Command().set_int_text_function("LookAt", look_at_command)->add()
            && Command().set_int_text_function("DelayedLookAt", delayed_look_at_command)->add()
            && Registered().add_int("Graph.Margin", g_keeps_camera_in_border)->add()
            && Registered().add_float("Sound.Ear.Diff", g_ear_distance)
            ->limits((float)-100.0f, 100.0f)->add()
            && Registered().add_float("Sound.Ear.Mul", g_full_volume_distance)
            ->limits(0.0f, 100.0f)->add();
}

// For objects that need nothing made
extern "C" void FUN_005f9000()
{
}

extern "C" void FUN_005f9010()
{
}

extern "C" void FUN_005f9020()
{
}

extern "C" void FUN_005fd310()
{
}

// The renderer's
extern "C" void add_renderer_commands()
{
    g_renderer_commands_added = Command().add_int("Graph.Katmai", g_uses_sse)->add()
            && Command().add_float("Graph.X1", g_picture_edge_offset[0])->add()
            && Command().add_float("Graph.X2", g_picture_far_edge_offset[0])->add()
            && Command().add_float("Graph.S1", g_texture_edge_offset[0])->add()
            && Command().add_float("Graph.S2", g_texture_far_edge_offset[0])->add()
            && Command().add_float("Graph.X1B", g_picture_edge_offset[1])->add()
            && Command().add_float("Graph.X2B", g_picture_far_edge_offset[1])->add()
            && Command().add_float("Graph.S1B", g_texture_edge_offset[1])->add()
            && Command().add_float("Graph.S2B", g_texture_far_edge_offset[1])->add()
            && Command().add_int("Graph.Lights", g_draws_lights)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Smooth.Shades", g_shade_smoothly)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Smooth.Textures", g_filter_textures)
            ->limits(0, 1)->add()
            && Command().add_int_function("Graph.ScreenShot", save_screen_picture)->add()
            && Command().set_int_text_function("Graph.Ambient", graph_ambient_command)->add()
            && Command().set_int_text_function("Graph.Diffuse", graph_diffuse_command)->add()
            && Command().add_float("Graph.Mesh.Light", g_node_light_share)
            ->limits(0.0f, 1.0f)->add()
            && Command().add_int("Graph.VSync", g_vertical_sync)
            ->limits(0, 1)->add()
            && Command().set_text_function("Graph.SetGamma", graph_set_gamma_command)->add()
            && Command().add_int("Graph.Avi", g_saves_every_frame)->add();
}

// The shadows'
extern "C" void add_shadow_setting()
{
    int added = Command().add_float("Graph.ShadowIntensity", g_shadow_intensity)
            
            ->limits(0.0f, 1.0f)->add();
    g_shadow_setting_added = added != 0;
}

extern "C" void start_renderer_commands()
{
    add_renderer_commands();
}

// The terrain's
extern "C" void add_terrain_commands()
{
    g_terrain_commands_added = TRUE
            && Command().add_int("Graph.Quake", g_draws_quake)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Rain", g_draws_rain)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Snow", g_draws_snow)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Terrain", g_draws_terrain)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Tunnels", g_draws_tunnels)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Tunnels.Wall", g_draws_tunnel_walls)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Tunnels.Wall.Transparent", g_tunnel_walls_transparent)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Tunnels.Ceiling", g_draws_tunnel_ceiling)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Tunnels.Forbidden", g_shows_forbidden_tunnels)
            ->limits(0, 1)->add()
            && Command().add_text_function("Graph.WaterColor",
                                           (ObjectHandler)read_colour, &g_water_colour)->add()
            && Command().add_text_function("Graph.Tunnels.Ambient",
                                           (ObjectHandler)parse_colour, &g_tunnel_ambient)->add()
            && Command().add_int("Graph.Shadows", g_draws_shadows)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Resources", g_draws_resources)
            ->limits(0, 1)->add()
            && Command().add_float("Graph.Rain.Length", g_rain_length)
            ->limits(0.0f, 10.0f)->add()
            && Command().add_float("Graph.Fog.a", g_fog_factor)->add()
            && Command().add_float("Graph.Fog.b", g_fog_power)->add()
            && Command().add_float("Graph.Fog.c", g_fog_offset)->add()
            && Command().set_variable("Graph.MipMap.Level", (unsigned &)g_mip_map_level)
            ->limits(0, 2)->add()
            && Command().add_float("Graph.MipMap.Factor", g_mip_map_factor)
            ->limits(0.0f, 1000.0f)->add()
            && Command().add_int_function("Graph.Tunnels.Test", graph_tunnels_test_command)->add()
            && Command().add_int_function("Graph.Tunnels.Reload",
                                          (int (__stdcall *)())LoadTunnelsAtd)->add()
            && Command().add_float("Graph.DrawDistance", g_draw_distance)
            ->limits(0.0f, 1000.0f)->add()
            && Command().add_int("Graph.Fog.Smooth", g_fog_is_smooth)
            ->limits(0, 10)->add()
            && Command().add_int("Graph.Web", g_draws_web)->limits(0, 1)->add()
            && Command().add_int("Graph.Cloud.Shadows", g_draws_cloud_shadows)
            ->limits(0, 1)->add();
}

// The display's texts
extern "C" void add_display_commands()
{
    g_display_commands_added = Command().add_int("Display.Show", g_console_shown)
            ->limits(0, 1)->add()
            && Command().set_function("Display.Clear", clear_console)->add();
}

// The textures'
extern "C" void add_texture_settings()
{
    g_texture_settings_added = TRUE
            && Command().add_int("Graph.ShowReloading", g_shows_reloading)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Textures", g_textures_on)
            ->limits(0, 1)->add();
}

extern "C" void start_terrain_commands()
{
    add_terrain_commands();
}

// --- colours given as text ---------------------------------------------------------------

// Red, green and blue; and an alpha with them, 1 if there's none: whether it
// was such a text
extern "C" int __stdcall parse_colour(LightColour *color, const char *text)
{
    float red, green, blue;
    if (sscanf(text, "%f,%f,%f", &red, &green, &blue) != 3)
        return 0;
    color->parts[0] = red;
    color->parts[1] = green;
    color->parts[2] = blue;
    return 1;
}

extern "C" int __stdcall read_colour(Colour *color, const char *text)
{
    float red, green, blue, alpha;
    int count = sscanf(text, "%f,%f,%f,%f", &red, &green, &blue, &alpha);
    if (count != 4 && count != 3)
        return 0;
    color->parts[0] = red;
    color->parts[1] = green;
    color->parts[2] = blue;
    color->parts[3] = count == 4 ? alpha : 1.0f;
    return 1;
}
