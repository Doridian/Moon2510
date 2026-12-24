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
struct Registered : public Type_006f0090 {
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
extern "C" int __stdcall FUN_005b5bb0(Type_005f0a20 *color, const char *text);
extern "C" int __stdcall FUN_005b5b60(Type_00617880 *color, const char *text);

// The cameras'
extern "C" void FUN_005f95d0()
{
    DAT_009dc788 = TRUE
            && Command().FUN_006f0090("Graph.Limited.View", DAT_0075109c)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0430("Graph.Friction", DAT_00751090)->FUN_006f1480()
            && Registered().FUN_006f0430("Graph.Force", DAT_0075108c)->FUN_006f1480()
            && Registered().FUN_006f0430("Graph.FrictionH", DAT_00751098)->FUN_006f1480()
            && Registered().FUN_006f0430("Graph.ForceH", DAT_00751094)->FUN_006f1480()
            && Registered().FUN_006f0430("Graph.ViewAngle.Max", DAT_007510a4)->FUN_006f1480()
            && Registered().FUN_006f0430("Graph.ViewAngle.Min", DAT_007510a8)->FUN_006f1480()
            && Registered().FUN_006f0430("Graph.Zoom.Max", DAT_007510ac)->FUN_006f1480()
            && Registered().FUN_006f0430("Graph.Zoom.Min", DAT_007510b0)->FUN_006f1480()
            && Registered().FUN_006f0430("Graph.Zoom.A", DAT_007510b4)->FUN_006f1480()
            && Registered().FUN_006f0430("Graph.ViewAngle.A", DAT_007510b8)->FUN_006f1480()
            && Registered().FUN_006f0090("Graph.ViewAngle.Auto", DAT_009dcd84)->FUN_006f1480()
            && Registered().FUN_006f0430("Graph.Limit", DAT_007510bc)->FUN_006f1480()
            && Registered().FUN_006f0430("Graph.3D", DAT_007510c8)
            ->FUN_006f1410(0.0f, 10.0f)->FUN_006f1480();
}

// The cameras' commands and the ears'
extern "C" void FUN_005f9330()
{
    DAT_009dc78c = TRUE
            && Command().FUN_006f0d00("Follow", FUN_005fbd60)->FUN_006f1480()
            && Command().FUN_006f0d00("FollowAlpha", FUN_005fbf00)->FUN_006f1480()
            && Command().FUN_006f1080("LookAt", FUN_005fc160)->FUN_006f1480()
            && Command().FUN_006f1080("DelayedLookAt", FUN_005fc390)->FUN_006f1480()
            && Registered().FUN_006f0090("Graph.Margin", DAT_007510a0)->FUN_006f1480()
            && Registered().FUN_006f0430("Sound.Ear.Diff", DAT_007510c0)
            ->FUN_006f1410((float)-100.0f, 100.0f)->FUN_006f1480()
            && Registered().FUN_006f0430("Sound.Ear.Mul", DAT_007510c4)
            ->FUN_006f1410(0.0f, 100.0f)->FUN_006f1480();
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
    DAT_009dcdd4 = Command().FUN_006f0090("Graph.Katmai", DAT_009dd08c)->FUN_006f1480()
            && Command().FUN_006f0430("Graph.X1", DAT_009dd0dc[0])->FUN_006f1480()
            && Command().FUN_006f0430("Graph.X2", DAT_009dd0e4[0])->FUN_006f1480()
            && Command().FUN_006f0430("Graph.S1", DAT_009dd0ec[0])->FUN_006f1480()
            && Command().FUN_006f0430("Graph.S2", DAT_009dd0f4[0])->FUN_006f1480()
            && Command().FUN_006f0430("Graph.X1B", DAT_009dd0dc[1])->FUN_006f1480()
            && Command().FUN_006f0430("Graph.X2B", DAT_009dd0e4[1])->FUN_006f1480()
            && Command().FUN_006f0430("Graph.S1B", DAT_009dd0ec[1])->FUN_006f1480()
            && Command().FUN_006f0430("Graph.S2B", DAT_009dd0f4[1])->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Lights", DAT_00751234)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Smooth.Shades", DAT_00751238)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Smooth.Textures", DAT_0075123c)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0d00("Graph.ScreenShot", FUN_005ff7e0)->FUN_006f1480()
            && Command().FUN_006f1080("Graph.Ambient", FUN_005fdc20)->FUN_006f1480()
            && Command().FUN_006f1080("Graph.Diffuse", FUN_005fdc80)->FUN_006f1480()
            && Command().FUN_006f0430("Graph.Mesh.Light", DAT_00751250)
            ->FUN_006f1410(0.0f, 1.0f)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.VSync", DAT_00751254)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0b40("Graph.SetGamma", FUN_005ffa80)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Avi", DAT_009dd0fc)->FUN_006f1480();
}

// The shadows'
extern "C" void FUN_00605660()
{
    int added = Command().FUN_006f0430("Graph.ShadowIntensity", DAT_0075168c)
            
            ->FUN_006f1410(0.0f, 1.0f)->FUN_006f1480();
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
            && Command().FUN_006f0090("Graph.Quake", DAT_007518b4)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Rain", DAT_007518d0)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Snow", DAT_007518d4)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Terrain", DAT_007518d8)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Tunnels", DAT_007518dc)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Tunnels.Wall", DAT_007518e4)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Tunnels.Wall.Transparent", DAT_007518e8)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Tunnels.Ceiling", DAT_00a30894)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Tunnels.Forbidden", DAT_007518ec)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f1240("Graph.WaterColor",
                                      (ObjectHandler)FUN_005b5bb0, &DAT_00a203e0)->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Tunnels.Ambient",
                                      (ObjectHandler)FUN_005b5b60, &DAT_00a30868)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Shadows", DAT_00a30888)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Resources", DAT_007518e0)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0430("Graph.Rain.Length", DAT_00a20460)
            ->FUN_006f1410(0.0f, 10.0f)->FUN_006f1480()
            && Command().FUN_006f0430("Graph.Fog.a", DAT_00a30874)->FUN_006f1480()
            && Command().FUN_006f0430("Graph.Fog.b", DAT_00a30878)->FUN_006f1480()
            && Command().FUN_006f0430("Graph.Fog.c", DAT_00a3087c)->FUN_006f1480()
            && Command().FUN_006f0260("Graph.MipMap.Level", (unsigned &)DAT_00a30880)
            ->FUN_006f1410(0, 2)->FUN_006f1480()
            && Command().FUN_006f0430("Graph.MipMap.Factor", DAT_00751908)
            ->FUN_006f1410(0.0f, 1000.0f)->FUN_006f1480()
            && Command().FUN_006f0d00("Graph.Tunnels.Test", FUN_006187a0)->FUN_006f1480()
            && Command().FUN_006f0d00("Graph.Tunnels.Reload",
                                      (int (__stdcall *)())LoadTunnelsAtd)->FUN_006f1480()
            && Command().FUN_006f0430("Graph.DrawDistance", DAT_007518bc)
            ->FUN_006f1410(0.0f, 1000.0f)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Fog.Smooth", DAT_007518c8)
            ->FUN_006f1410(0, 10)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Web", DAT_00a3088c)->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Cloud.Shadows", DAT_007518b8)
            ->FUN_006f1410(0, 1)->FUN_006f1480();
}

// The display's texts
extern "C" void FUN_00618f00()
{
    DAT_00a308bc = Command().FUN_006f0090("Display.Show", DAT_00a308c0)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0600("Display.Clear", FUN_006198a0)->FUN_006f1480();
}

// The textures'
extern "C" void FUN_006198c0()
{
    DAT_00a3c8f4 = TRUE
            && Command().FUN_006f0090("Graph.ShowReloading", DAT_00a3c8fc)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Textures", DAT_00751c48)
            ->FUN_006f1410(0, 1)->FUN_006f1480();
}

extern "C" void FUN_00608770()
{
    FUN_00608780();
}

// --- colours given as text ---------------------------------------------------------------

// Red, green and blue; and an alpha with them, 1 if there's none: whether it
// was such a text
extern "C" int __stdcall FUN_005b5b60(Type_00617880 *color, const char *text)
{
    float red, green, blue;
    if (sscanf(text, "%f,%f,%f", &red, &green, &blue) != 3)
        return 0;
    color->field_0[0] = red;
    color->field_0[1] = green;
    color->field_0[2] = blue;
    return 1;
}

extern "C" int __stdcall FUN_005b5bb0(Type_005f0a20 *color, const char *text)
{
    float red, green, blue, alpha;
    int count = sscanf(text, "%f,%f,%f,%f", &red, &green, &blue, &alpha);
    if (count != 4 && count != 3)
        return 0;
    color->field_0[0] = red;
    color->field_0[1] = green;
    color->field_0[2] = blue;
    color->field_0[3] = count == 4 ? alpha : 1.0f;
    return 1;
}
