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
typedef int (__stdcall *ObjectHandler)(Type_006f1910);

extern "C" int __stdcall FUN_005b5b60(Type_00617880 *color, const char *text);
extern "C" int __stdcall FUN_005b5bb0(Type_00617880 *color, const char *text);
extern "C" void __stdcall FUN_005d9c30(const char *name);   // a movie's name (src/screendraw.cpp)
extern "C" void FUN_005f01c0();         // the meshes nobody holds let go of (src/meshes.cpp)
extern "C" __int64 FUN_006f3060();      // the clock

extern "C" int DAT_009db788;
extern "C" int DAT_009db8c0;
extern "C" int DAT_009db890;
extern "C" int DAT_009db88c;
extern "C" int DAT_009db888;
extern "C" int DAT_009db884;
extern "C" int DAT_009db880;
extern "C" int DAT_009db87c;
extern "C" int LSDAT_009fca4c;
extern "C" int LSDAT_009fc73c;
extern "C" int DAT_007501ac;
extern "C" int DAT_009db8e4;
extern "C" int DAT_009db8e8;
extern "C" int DAT_009db8ac;
extern "C" int DAT_009db8a8;
extern "C" int DAT_009db8e0;
extern "C" int DAT_007501b0;
extern "C" int DAT_009db8c8;
extern "C" int DAT_007501b4;
extern "C" float DAT_007501b8;
extern "C" int DAT_009db8d8;
extern "C" float DAT_007501bc;
extern "C" int DAT_007501c0;
extern "C" int DAT_007501cc;
extern "C" int DAT_009db8b0;
extern "C" int DAT_007501d0;
extern "C" int DAT_009db8f0;
extern "C" int DAT_009db8cc;
extern "C" int DAT_009db8d4;
extern "C" int DAT_009db878;
extern "C" int DAT_009db8b8;
// The marks over the units and buildings (src/screendraw.cpp)
extern "C" Class_0073ae94 *DAT_009db86c;
extern "C" Class_0073ae94 *DAT_009db868;
extern "C" Class_0073ae94 *DAT_009db864;
extern "C" Class_0073ae94 *LSDAT_009fca30;
extern "C" Class_0073ae94 *LSDAT_009fca2c;

extern "C" Type_006fe590 DAT_009db874;  // a texture shown
extern "C" int DAT_009db904;            // how much longer the logo is shown
extern "C" __int64 DAT_009db8a0;        // when the statistics were asked for, 0 when they aren't
extern "C" const char DAT_0074f668[];   // the text of a whole number,
extern "C" const char DAT_00740cb0[];   // of the volume,
extern "C" const char LSDAT_0076961c[]; // and of four numbers

// --- the commands ------------------------------------------------------------------------

extern "C" int __stdcall FUN_005d8e20()
{
    DAT_009db904 = 0xff;
    return 1;
}

// The film: shown,
extern "C" int __stdcall FUN_005d8e30(const char *file)
{
    return DAT_009db808.FUN_00678890(file);
}

// put somewhere on the screen,
extern "C" int __stdcall FUN_005d8e50(const char *text)
{
    float place[4];
    if (sscanf(text, LSDAT_0076961c, &place[0], &place[1], &place[2], &place[3]) != 4)
        return 0;
    DAT_009db808.field_2c[0] = place[0];
    DAT_009db808.field_2c[1] = place[1];
    DAT_009db808.field_2c[2] = place[2];
    DAT_009db808.field_2c[3] = place[3];
    return 1;
}

// going on or held still,
extern "C" int __stdcall FUN_005d8ec0(const char *text)
{
    if (!DAT_009db808.FUN_00678880())
        return 0;
    int on;
    if (sscanf(text, DAT_00740cb0, &on) != 1)
        return 0;
    return DAT_009db808.FUN_00678e40(on);
}

// and at a part of it
extern "C" int __stdcall FUN_005d8f10(const char *text)
{
    if (!DAT_009db808.FUN_00678880())
        return 0;
    float part;
    if (sscanf(text, DAT_0074f668, &part) != 1)
        return 0;
    return DAT_009db808.FUN_00678df0(part);
}

// The statistics, from now on or not
extern "C" int __stdcall FUN_005d8f90()
{
    DAT_009db8a0 = FUN_006f3060();
    return 1;
}

extern "C" int __stdcall FUN_005d8fb0()
{
    DAT_009db8a0 = 0;
    return 1;
}

// The meshes read again from their files, the marks' too
extern "C" void __stdcall FUN_005d9990()
{
    Class_0073ae94 **marks[5] = {
        &DAT_009db86c, &DAT_009db868, &DAT_009db864, &LSDAT_009fca30, &LSDAT_009fca2c,
    };
    Type_006fe590 names[5], unused;
    int i;
    for (i = 0; i < 5; i++)
        names[i].init();
    unused.init();
    for (i = 0; i < 5; i++) {
        names[i].assign((*marks[i])->field_8.chars());
    }
    for (i = 0; i < 5; i++) {
        if (*marks[i])
            (*marks[i])->FUN_005efa20();
        *marks[i] = 0;
    }
    FUN_005f01c0();
    for (i = 0; i < 5; i++) {
        Class_0073ae94 *mesh = FUN_005ef7a0(names[i].chars());
        if (*marks[i])
            (*marks[i])->FUN_005efa20();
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
extern "C" void __stdcall FUN_005d9cb0(const char *name)
{
    DAT_009db874.assign(name);
}

// --- registered --------------------------------------------------------------------------

extern "C" int DAT_009db78c;
extern "C" void FUN_005ca6c0()
{
    DAT_009db78c = TRUE
            && Command().FUN_006f0d00("Graph.Logo", FUN_005d8e20)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.SpeedyClock", DAT_009db8c0)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.ObjectShadows", DAT_009db788)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Diffuse0", (ObjectHandler)FUN_005b5b60,
                                      DAT_009db740[0])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Diffuse1", (ObjectHandler)FUN_005b5b60,
                                      DAT_009db740[1])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Diffuse2", (ObjectHandler)FUN_005b5b60,
                                      DAT_009db740[2])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Diffuse3", (ObjectHandler)FUN_005b5b60,
                                      DAT_009db740[3])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Diffuse4", (ObjectHandler)FUN_005b5b60,
                                      DAT_009db740[4])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Diffuse5", (ObjectHandler)FUN_005b5b60,
                                      DAT_009db740[5])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Ambient0", (ObjectHandler)FUN_005b5b60,
                                      DAT_009db6f8[0])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Ambient1", (ObjectHandler)FUN_005b5b60,
                                      DAT_009db6f8[1])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Ambient2", (ObjectHandler)FUN_005b5b60,
                                      DAT_009db6f8[2])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Ambient3", (ObjectHandler)FUN_005b5b60,
                                      DAT_009db6f8[3])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Ambient4", (ObjectHandler)FUN_005b5b60,
                                      DAT_009db6f8[4])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Ambient5", (ObjectHandler)FUN_005b5b60,
                                      DAT_009db6f8[5])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.RainDrop.Color0", (ObjectHandler)FUN_005b5bb0,
                                      DAT_009db698[0])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.RainDrop.Color1", (ObjectHandler)FUN_005b5bb0,
                                      DAT_009db698[1])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.RainDrop.Color2", (ObjectHandler)FUN_005b5bb0,
                                      DAT_009db698[2])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.RainDrop.Color3", (ObjectHandler)FUN_005b5bb0,
                                      DAT_009db698[3])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.RainDrop.Color4", (ObjectHandler)FUN_005b5bb0,
                                      DAT_009db698[4])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.RainDrop.Color5", (ObjectHandler)FUN_005b5bb0,
                                      DAT_009db698[5])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.RainDrop.EndColor0", (ObjectHandler)FUN_005b5bb0,
                                      DAT_009db638[0])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.RainDrop.EndColor1", (ObjectHandler)FUN_005b5bb0,
                                      DAT_009db638[1])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.RainDrop.EndColor2", (ObjectHandler)FUN_005b5bb0,
                                      DAT_009db638[2])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.RainDrop.EndColor3", (ObjectHandler)FUN_005b5bb0,
                                      DAT_009db638[3])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.RainDrop.EndColor4", (ObjectHandler)FUN_005b5bb0,
                                      DAT_009db638[4])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.RainDrop.EndColor5", (ObjectHandler)FUN_005b5bb0,
                                      DAT_009db638[5])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Snowflake.Color0", (ObjectHandler)FUN_005b5bb0,
                                      DAT_009db5d8[0])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Snowflake.Color1", (ObjectHandler)FUN_005b5bb0,
                                      DAT_009db5d8[1])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Snowflake.Color2", (ObjectHandler)FUN_005b5bb0,
                                      DAT_009db5d8[2])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Snowflake.Color3", (ObjectHandler)FUN_005b5bb0,
                                      DAT_009db5d8[3])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Snowflake.Color4", (ObjectHandler)FUN_005b5bb0,
                                      DAT_009db5d8[4])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Snowflake.Color5", (ObjectHandler)FUN_005b5bb0,
                                      DAT_009db5d8[5])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Snowflake.EndColor0", (ObjectHandler)FUN_005b5bb0,
                                      DAT_009db578[0])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Snowflake.EndColor1", (ObjectHandler)FUN_005b5bb0,
                                      DAT_009db578[1])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Snowflake.EndColor2", (ObjectHandler)FUN_005b5bb0,
                                      DAT_009db578[2])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Snowflake.EndColor3", (ObjectHandler)FUN_005b5bb0,
                                      DAT_009db578[3])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Snowflake.EndColor4", (ObjectHandler)FUN_005b5bb0,
                                      DAT_009db578[4])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Snowflake.EndColor5", (ObjectHandler)FUN_005b5bb0,
                                      DAT_009db578[5])->FUN_006f1480()
            && Command().FUN_006f0090("Graph.SunLightAngle", DAT_007501a8)
            ->FUN_006f1410(0, 64)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Selection.Show.HP", DAT_009db890)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Selection.Show.Shield", DAT_009db88c)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Selection.Show.Electronics", DAT_009db888)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Selection.Show.Ammo", DAT_009db884)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Selection.Show.Experience", DAT_009db880)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Selection.Show.Temperature", DAT_009db87c)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Selection.Show.DamagedSelection", LSDAT_009fca4c)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Selection.DamagedSelectionTicks", LSDAT_009fc73c)
            ->FUN_006f1410(-1, 1000)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Selection", DAT_009db570)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f1080("Graph.Video.Show", FUN_005d8e30)->FUN_006f1480()
            && Command().FUN_006f1080("Graph.Video.SetRect", FUN_005d8e50)->FUN_006f1480()
            && Command().FUN_006f1080("Graph.Video.Play", FUN_005d8ec0)->FUN_006f1480()
            && Command().FUN_006f1080("Graph.Video.Seek", FUN_005d8f10)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.OldMap", DAT_007501ac)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Extra.Reload", DAT_009db8e4)
            ->FUN_006f1410(0, 100)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Extra.Kajtek", DAT_009db8e8)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Fog.Color0", (ObjectHandler)FUN_005b5b60,
                                      DAT_009db528[0])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Fog.Color1", (ObjectHandler)FUN_005b5b60,
                                      DAT_009db528[1])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Fog.Color2", (ObjectHandler)FUN_005b5b60,
                                      DAT_009db528[2])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Fog.Color3", (ObjectHandler)FUN_005b5b60,
                                      DAT_009db528[3])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Fog.Color4", (ObjectHandler)FUN_005b5b60,
                                      DAT_009db528[4])->FUN_006f1480()
            && Command().FUN_006f1240("Graph.Fog.Color5", (ObjectHandler)FUN_005b5b60,
                                      DAT_009db528[5])->FUN_006f1480()
            && Command().FUN_006f0430("Graph.Fog.A0", DAT_009db7c0[0])->FUN_006f1480()
            && Command().FUN_006f0430("Graph.Fog.A1", DAT_009db7c0[1])->FUN_006f1480()
            && Command().FUN_006f0430("Graph.Fog.A2", DAT_009db7c0[2])->FUN_006f1480()
            && Command().FUN_006f0430("Graph.Fog.A3", DAT_009db7c0[3])->FUN_006f1480()
            && Command().FUN_006f0430("Graph.Fog.A4", DAT_009db7c0[4])->FUN_006f1480()
            && Command().FUN_006f0430("Graph.Fog.A5", DAT_009db7c0[5])->FUN_006f1480()
            && Command().FUN_006f0430("Graph.Fog.B0", DAT_009db7a8[0])->FUN_006f1480()
            && Command().FUN_006f0430("Graph.Fog.B1", DAT_009db7a8[1])->FUN_006f1480()
            && Command().FUN_006f0430("Graph.Fog.B2", DAT_009db7a8[2])->FUN_006f1480()
            && Command().FUN_006f0430("Graph.Fog.B3", DAT_009db7a8[3])->FUN_006f1480()
            && Command().FUN_006f0430("Graph.Fog.B4", DAT_009db7a8[4])->FUN_006f1480()
            && Command().FUN_006f0430("Graph.Fog.B5", DAT_009db7a8[5])->FUN_006f1480()
            && Command().FUN_006f0430("Graph.Fog.C0", DAT_009db790[0])->FUN_006f1480()
            && Command().FUN_006f0430("Graph.Fog.C1", DAT_009db790[1])->FUN_006f1480()
            && Command().FUN_006f0430("Graph.Fog.C2", DAT_009db790[2])->FUN_006f1480()
            && Command().FUN_006f0430("Graph.Fog.C3", DAT_009db790[3])->FUN_006f1480()
            && Command().FUN_006f0430("Graph.Fog.C4", DAT_009db790[4])->FUN_006f1480()
            && Command().FUN_006f0430("Graph.Fog.C5", DAT_009db790[5])->FUN_006f1480()
            && Command().FUN_006f0d00("Stats.Clear", FUN_005d8f90)->FUN_006f1480()
            && Command().FUN_006f0d00("Stats.On", FUN_005d8f90)->FUN_006f1480()
            && Command().FUN_006f0d00("Stats.Off", FUN_005d8fb0)->FUN_006f1480()
            && Command().FUN_006f0090("Stats.mem", DAT_009db8ac)->FUN_006f1480()
            && Command().FUN_006f0090("Stats.Auto", DAT_009db8a8)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Selection.Leader", DAT_009db8e0)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Mesh", DAT_007501b0)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Bed.Bright", DAT_009db8c8)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Mouse.Pointer", DAT_007501b4)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0430("Graph.Mesh.Perspective", DAT_007501b8)
            ->FUN_006f1410(0.01f, 20.0f)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Zoomin", DAT_009db8d8)
            ->FUN_006f1410(0, 4)->FUN_006f1480()
            && Command().FUN_006f0430("Graph.Shadow.Ship", DAT_007501bc)
            ->FUN_006f1410(0.0f, 1.0f)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Mesh.Spots", DAT_007501c0)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Cursor.Force", DAT_007501cc)
            ->FUN_006f1410(-1, 100)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.View.Covers", DAT_009db8b0)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0600("Graph.Mesh.Cache.Clear", FUN_005d9990)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Angle", DAT_007501d0)
            ->FUN_006f1410(-1, 255)->FUN_006f1480()
            && Command().FUN_006f0b40("Graph.Outro", FUN_005d9c30)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Freeze", DAT_009db8f0)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.StrangeShadow", DAT_009db8ec)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Banners", DAT_009db8cc)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.PlacementTest", DAT_009db8d4)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.ShowSidecolor", DAT_009db878)
            ->FUN_006f1410(0, 1)->FUN_006f1480()
            && Command().FUN_006f0090("Graph.Cursor.Size", DAT_009db8b8)
            ->FUN_006f1410(0, 256)->FUN_006f1480()
            && Command().FUN_006f0b40("Graph.Texture.Show", FUN_005d9cb0)->FUN_006f1480();
}

extern "C" void FUN_005ca6b0()
{
    FUN_005ca6c0();
}
