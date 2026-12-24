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
    __forceinline ~Registered() { FUN_004630c0(); }
};

// How the console takes a function that's given an object with the text
typedef int (__stdcall *ObjectHandler)(Type_006f1910);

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
extern "C" float DAT_007510a4;
extern "C" float DAT_007510a8;
extern "C" float DAT_007510ac;
extern "C" float DAT_007510b0;
extern "C" float DAT_007510b4;
extern "C" float DAT_007510b8;
extern "C" int DAT_009dcd84;
extern "C" float DAT_007510bc;
extern "C" float DAT_007510c8;
extern "C" int DAT_007510a0;
extern "C" float DAT_007510c0;
extern "C" float DAT_007510c4;
extern "C" int DAT_009dd08c;
extern "C" int DAT_00751234;
extern "C" float DAT_00751250;
extern "C" int DAT_00751254;
extern "C" int DAT_009dd0fc;
extern "C" float DAT_0075168c;
extern "C" int DAT_007518b4;
extern "C" int DAT_007518ec;
extern "C" float DAT_00a30874;
extern "C" float DAT_00a30878;
extern "C" float DAT_00a3087c;
extern "C" float DAT_00751908;
extern "C" int DAT_007518c8;
extern "C" int DAT_007518b8;
extern "C" int DAT_00a308c0;
extern "C" int DAT_00a3c8fc;
extern "C" int DAT_00751c48;

extern "C" int __stdcall FUN_005fbd60();
extern "C" int __stdcall FUN_005fbf00();
extern "C" int __stdcall FUN_005fc160(const char *text);
extern "C" int __stdcall FUN_005fc390(const char *text);
extern "C" int __stdcall FUN_005ff7e0();
extern "C" int __stdcall FUN_005fdc20(const char *text);
extern "C" int __stdcall FUN_005fdc80(const char *text);
extern "C" void __stdcall FUN_005ffa80(const char *text);
extern "C" int __stdcall FUN_006187a0();
extern "C" void __stdcall FUN_006198a0();
extern "C" int __stdcall FUN_005b5bb0(Colour *color, const char *text);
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
            && Registered().add_float("Graph.ViewAngle.Max", DAT_007510a4)->add()
            && Registered().add_float("Graph.ViewAngle.Min", DAT_007510a8)->add()
            && Registered().add_float("Graph.Zoom.Max", DAT_007510ac)->add()
            && Registered().add_float("Graph.Zoom.Min", DAT_007510b0)->add()
            && Registered().add_float("Graph.Zoom.A", DAT_007510b4)->add()
            && Registered().add_float("Graph.ViewAngle.A", DAT_007510b8)->add()
            && Registered().add_int("Graph.ViewAngle.Auto", DAT_009dcd84)->add()
            && Registered().add_float("Graph.Limit", DAT_007510bc)->add()
            && Registered().add_float("Graph.3D", DAT_007510c8)
            ->limits(0.0f, 10.0f)->add();
}

// The cameras' commands and the ears'
extern "C" void FUN_005f9330()
{
    DAT_009dc78c = TRUE
            && Command().add_int_function("Follow", FUN_005fbd60)->add()
            && Command().add_int_function("FollowAlpha", FUN_005fbf00)->add()
            && Command().FUN_006f1080("LookAt", FUN_005fc160)->add()
            && Command().FUN_006f1080("DelayedLookAt", FUN_005fc390)->add()
            && Registered().add_int("Graph.Margin", DAT_007510a0)->add()
            && Registered().add_float("Sound.Ear.Diff", DAT_007510c0)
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
            && Command().add_float("Graph.X1", DAT_009dd0dc[0])->add()
            && Command().add_float("Graph.X2", DAT_009dd0e4[0])->add()
            && Command().add_float("Graph.S1", DAT_009dd0ec[0])->add()
            && Command().add_float("Graph.S2", DAT_009dd0f4[0])->add()
            && Command().add_float("Graph.X1B", DAT_009dd0dc[1])->add()
            && Command().add_float("Graph.X2B", DAT_009dd0e4[1])->add()
            && Command().add_float("Graph.S1B", DAT_009dd0ec[1])->add()
            && Command().add_float("Graph.S2B", DAT_009dd0f4[1])->add()
            && Command().add_int("Graph.Lights", DAT_00751234)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Smooth.Shades", DAT_00751238)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Smooth.Textures", DAT_0075123c)
            ->limits(0, 1)->add()
            && Command().add_int_function("Graph.ScreenShot", FUN_005ff7e0)->add()
            && Command().FUN_006f1080("Graph.Ambient", FUN_005fdc20)->add()
            && Command().FUN_006f1080("Graph.Diffuse", FUN_005fdc80)->add()
            && Command().add_float("Graph.Mesh.Light", DAT_00751250)
            ->limits(0.0f, 1.0f)->add()
            && Command().add_int("Graph.VSync", DAT_00751254)
            ->limits(0, 1)->add()
            && Command().FUN_006f0b40("Graph.SetGamma", FUN_005ffa80)->add()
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
            && Command().add_int("Graph.Rain", DAT_007518d0)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Snow", DAT_007518d4)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Terrain", DAT_007518d8)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Tunnels", DAT_007518dc)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Tunnels.Wall", DAT_007518e4)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Tunnels.Wall.Transparent", DAT_007518e8)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Tunnels.Ceiling", DAT_00a30894)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Tunnels.Forbidden", DAT_007518ec)
            ->limits(0, 1)->add()
            && Command().add_text_function("Graph.WaterColor",
                                           (ObjectHandler)FUN_005b5bb0, &DAT_00a203e0)->add()
            && Command().add_text_function("Graph.Tunnels.Ambient",
                                           (ObjectHandler)parse_colour, &DAT_00a30868)->add()
            && Command().add_int("Graph.Shadows", DAT_00a30888)
            ->limits(0, 1)->add()
            && Command().add_int("Graph.Resources", DAT_007518e0)
            ->limits(0, 1)->add()
            && Command().add_float("Graph.Rain.Length", DAT_00a20460)
            ->limits(0.0f, 10.0f)->add()
            && Command().add_float("Graph.Fog.a", DAT_00a30874)->add()
            && Command().add_float("Graph.Fog.b", DAT_00a30878)->add()
            && Command().add_float("Graph.Fog.c", DAT_00a3087c)->add()
            && Command().FUN_006f0260("Graph.MipMap.Level", (unsigned &)DAT_00a30880)
            ->limits(0, 2)->add()
            && Command().add_float("Graph.MipMap.Factor", DAT_00751908)
            ->limits(0.0f, 1000.0f)->add()
            && Command().add_int_function("Graph.Tunnels.Test", FUN_006187a0)->add()
            && Command().add_int_function("Graph.Tunnels.Reload",
                                          (int (__stdcall *)())LoadTunnelsAtd)->add()
            && Command().add_float("Graph.DrawDistance", DAT_007518bc)
            ->limits(0.0f, 1000.0f)->add()
            && Command().add_int("Graph.Fog.Smooth", DAT_007518c8)
            ->limits(0, 10)->add()
            && Command().add_int("Graph.Web", DAT_00a3088c)->limits(0, 1)->add()
            && Command().add_int("Graph.Cloud.Shadows", DAT_007518b8)
            ->limits(0, 1)->add();
}

// The display's texts
extern "C" void FUN_00618f00()
{
    DAT_00a308bc = Command().add_int("Display.Show", DAT_00a308c0)
            ->limits(0, 1)->add()
            && Command().FUN_006f0600("Display.Clear", FUN_006198a0)->add();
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

extern "C" int __stdcall FUN_005b5bb0(Colour *color, const char *text)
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
