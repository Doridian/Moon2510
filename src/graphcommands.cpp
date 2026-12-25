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
extern "C" int DAT_009dc788;
extern "C" int DAT_009dc78c;
extern "C" int DAT_009dcdd4;
extern "C" int DAT_009dd198;
extern "C" int DAT_00a203f0;
extern "C" int DAT_00a308bc;
extern "C" int DAT_00a3c8f4;

extern "C" int DAT_0075109c;
extern "C" float DAT_00751090;
extern "C" float DAT_0075108c;
extern "C" float DAT_00751098;
extern "C" float DAT_00751094;
extern "C" float g_greatest_camera_slope;
extern "C" float g_least_camera_slope;
extern "C" float g_greatest_camera_distance;
extern "C" float g_least_camera_distance;
extern "C" float g_distance_share;
extern "C" float g_slope_share;
extern "C" int g_distance_follows_slope;
extern "C" float g_distance_slope_limit;
extern "C" float DAT_007510c8;
extern "C" int DAT_007510a0;
extern "C" float g_ear_distance;
extern "C" float DAT_007510c4;
extern "C" int DAT_009dd08c;
extern "C" int DAT_00751234;
extern "C" float g_node_light_share;
extern "C" int DAT_00751254;
extern "C" int DAT_009dd0fc;
extern "C" float DAT_0075168c;
extern "C" int DAT_007518b4;
extern "C" int DAT_007518ec;
extern "C" float g_fog_factor;
extern "C" float g_fog_power;
extern "C" float g_fog_offset;
extern "C" float g_mip_map_factor;
extern "C" int g_fog_is_smooth;
extern "C" int DAT_007518b8;
extern "C" int DAT_00a308c0;
extern "C" int DAT_00a3c8fc;
extern "C" int DAT_00751c48;

extern "C" int __stdcall FUN_005fbd60();
extern "C" int __stdcall FUN_005fbf00();
extern "C" int __stdcall FUN_005fc160(const char *text);
extern "C" int __stdcall FUN_005fc390(const char *text);
extern "C" int __stdcall save_screen_picture();
extern "C" int __stdcall FUN_005fdc20(const char *text);
extern "C" int __stdcall FUN_005fdc80(const char *text);
extern "C" void __stdcall FUN_005ffa80(const char *text);
extern "C" int __stdcall FUN_006187a0();
extern "C" void __stdcall FUN_006198a0();
extern "C" int __stdcall read_colour(Colour *color, const char *text);
extern "C" int __stdcall parse_colour(LightColour *color, const char *text);

// The cameras'
extern "C" void FUN_005f95d0()
{
    DAT_009dc788 = TRUE
            && Command().add_int("Graph.Limited.View", DAT_0075109c)
            ->limits(0, 1)->add()
            && Command().add_float("Graph.Friction", DAT_00751090)->add()
            && Registered().add_float("Graph.Force", DAT_0075108c)->add()
            && Registered().add_float("Graph.FrictionH", DAT_00751098)->add()
            && Registered().add_float("Graph.ForceH", DAT_00751094)->add()
            && Registered().add_float("Graph.ViewAngle.Max", g_greatest_camera_slope)->add()
            && Registered().add_float("Graph.ViewAngle.Min", g_least_camera_slope)->add()
            && Registered().add_float("Graph.Zoom.Max", g_greatest_camera_distance)->add()
            && Registered().add_float("Graph.Zoom.Min", g_least_camera_distance)->add()
            && Registered().add_float("Graph.Zoom.A", g_distance_share)->add()
            && Registered().add_float("Graph.ViewAngle.A", g_slope_share)->add()
            && Registered().add_int("Graph.ViewAngle.Auto", g_distance_follows_slope)->add()
            && Registered().add_float("Graph.Limit", g_distance_slope_limit)->add()
            && Registered().add_float("Graph.3D", DAT_007510c8)
            ->limits(0.0f, 10.0f)->add();
}

// The cameras' commands and the ears'
extern "C" void FUN_005f9330()
{
    DAT_009dc78c = TRUE
            && Command().add_int_function("Follow", FUN_005fbd60)->add()
            && Command().add_int_function("FollowAlpha", FUN_005fbf00)->add()
            && Command().set_int_text_function("LookAt", FUN_005fc160)->add()
            && Command().set_int_text_function("DelayedLookAt", FUN_005fc390)->add()
            && Registered().add_int("Graph.Margin", DAT_007510a0)->add()
            && Registered().add_float("Sound.Ear.Diff", g_ear_distance)
            ->limits((float)-100.0f, 100.0f)->add()
            && Registered().add_float("Sound.Ear.Mul", DAT_007510c4)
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
extern "C" void FUN_005fd330()
{
    DAT_009dcdd4 = Command().add_int("Graph.Katmai", DAT_009dd08c)->add()
            && Command().add_float("Graph.X1", g_picture_edge_offset[0])->add()
            && Command().add_float("Graph.X2", g_picture_far_edge_offset[0])->add()
            && Command().add_float("Graph.S1", g_texture_edge_offset[0])->add()
            && Command().add_float("Graph.S2", g_texture_far_edge_offset[0])->add()
            && Command().add_float("Graph.X1B", g_picture_edge_offset[1])->add()
            && Command().add_float("Graph.X2B", g_picture_far_edge_offset[1])->add()
            && Command().add_float("Graph.S1B", g_texture_edge_offset[1])->add()
            && Command().add_float("Graph.S2B", g_texture_far_edge_offset[1])->add()
            && Command().add_int("Graph.Lights", DAT_00751234)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Smooth.Shades", g_shade_smoothly)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Smooth.Textures", g_filter_textures)
            ->limits(0, 1)->add()
            && Command().add_int_function("Graph.ScreenShot", save_screen_picture)->add()
            && Command().set_int_text_function("Graph.Ambient", FUN_005fdc20)->add()
            && Command().set_int_text_function("Graph.Diffuse", FUN_005fdc80)->add()
            && Command().add_float("Graph.Mesh.Light", g_node_light_share)
            ->limits(0.0f, 1.0f)->add()
            && Command().add_int("Graph.VSync", DAT_00751254)
            ->limits(0, 1)->add()
            && Command().set_text_function("Graph.SetGamma", FUN_005ffa80)->add()
            && Command().add_int("Graph.Avi", DAT_009dd0fc)->add();
}

// The shadows'
extern "C" void FUN_00605660()
{
    int added = Command().add_float("Graph.ShadowIntensity", DAT_0075168c)
            
            ->limits(0.0f, 1.0f)->add();
    DAT_009dd198 = added != 0;
}

extern "C" void FUN_005fd320()
{
    FUN_005fd330();
}

// The terrain's
extern "C" void FUN_00608780()
{
    DAT_00a203f0 = TRUE
            && Command().add_int("Graph.Quake", DAT_007518b4)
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
            && Command().add_int("Graph.Tunnels.Forbidden", DAT_007518ec)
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
            && Command().add_int_function("Graph.Tunnels.Test", FUN_006187a0)->add()
            && Command().add_int_function("Graph.Tunnels.Reload",
                                          (int (__stdcall *)())LoadTunnelsAtd)->add()
            && Command().add_float("Graph.DrawDistance", g_draw_distance)
            ->limits(0.0f, 1000.0f)->add()
            && Command().add_int("Graph.Fog.Smooth", g_fog_is_smooth)
            ->limits(0, 10)->add()
            && Command().add_int("Graph.Web", g_draws_web)->limits(0, 1)->add()
            && Command().add_int("Graph.Cloud.Shadows", DAT_007518b8)
            ->limits(0, 1)->add();
}

// The display's texts
extern "C" void FUN_00618f00()
{
    DAT_00a308bc = Command().add_int("Display.Show", DAT_00a308c0)
            ->limits(0, 1)->add()
            && Command().set_function("Display.Clear", FUN_006198a0)->add();
}

// The textures'
extern "C" void FUN_006198c0()
{
    DAT_00a3c8f4 = TRUE
            && Command().add_int("Graph.ShowReloading", DAT_00a3c8fc)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Textures", DAT_00751c48)
            ->limits(0, 1)->add();
}

extern "C" void FUN_00608770()
{
    FUN_00608780();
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
