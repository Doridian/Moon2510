// The script natives for the mission (docs/HOOK.md, "The script natives"):
// what a level's script gets as its own object, Class_0073ac24.
// The native SetTimer is the game's name; Windows' SetTimer, which this
// file doesn't call, is declared under another while windows.h is read
#define SetTimer Win32_SetTimer
#include <windows.h>
#undef SetTimer
#include "mission.h"
#include "game.h"
#include "levels.h"
#include "counted.h"
#include "scripterror.h"
#include "looks.h"
#include "script.h"
#include "views.h"

// The natives' names, for their error reports
extern "C" const char DAT_0074a540[];   // GetWorldNum
extern "C" const char DAT_0074a54c[];   // SetTimer
extern "C" const char DAT_0074a558[];   // EndMission
extern "C" const char DAT_0074a564[];   // GetPlayer
extern "C" const char DAT_0074a590[];   // EnableGoal
extern "C" const char DAT_0074a59c[];   // SetGoalState
extern "C" const char DAT_0074a5ac[];   // GetGoalState
extern "C" const char DAT_0074a6dc[];   // PointExist
extern "C" const char DAT_0074a6e8[];   // GetPointX
extern "C" const char DAT_0074a6f4[];   // GetPointY
extern "C" const char DAT_0074a700[];   // GetPointZ
extern "C" const char DAT_0074a65c[];   // EnableEndMissionButton

extern "C" void FUN_005722f0();         // sets DAT_009d08dc and clears DAT_009d08d8
extern "C" void __stdcall FUN_005722c0(int a, int b);

// Its level's index; 0 with no level
extern "C" int __stdcall GetWorldNum(Class_0073ac24 *mission)
{
    if (mission) {
        if (mission->field_4c)
            return level_index(mission->field_4c);
    } else {
        ReportScriptError_V(DAT_0074a540, 0);
    }
    return 0;
}

// Timer 0 to 7; 0 ticks turns it off
extern "C" void __stdcall SetTimer(Class_0073ac24 *mission, int timer, int ticks)
{
    if (mission && timer < 8 && ticks >= 0) {
        if (ticks == 0) {
            mission->field_94[timer] = 0x7fffffff;
            return;
        }
        mission->field_94[timer] = ticks;
        return;
    }
    ReportScriptError_II(DAT_0074a54c, mission, timer, ticks);
}

extern "C" void __stdcall EndMission(Class_0073ac24 *mission, int value)
{
    if (mission) {
        mission->field_78 = value;
        FUN_005722f0();
        return;
    }
    ReportScriptError_I(DAT_0074a558, 0, value);
}

extern "C" Class_00733b90 *__stdcall GetPlayer(Class_0073ac24 *mission, int number)
{
    if (mission)
        return mission->field_8[number];
    ReportScriptError_I(DAT_0074a564, 0, number);
    return 0;
}

// An unnamed native: passes its two words on
extern "C" void __stdcall FUN_00590740(int a, int b)
{
    FUN_005722c0(a, b);
}

extern "C" void __stdcall EnableGoal(Class_0073ac24 *mission, int goal, int enabled)
{
    if (mission && goal >= 0) {
        grow_goals(mission, goal);
        mission->field_50.field_4[goal].field_8 = enabled;
        return;
    }
    ReportScriptError_II(DAT_0074a590, mission, goal, enabled);
}

// State 0 to 2
extern "C" void __stdcall SetGoalState(Class_0073ac24 *mission, int goal, int state)
{
    if (mission && goal >= 0 && state >= 0 && state <= 2) {
        grow_goals(mission, goal);
        mission->field_50.field_4[goal].field_4 = state;
        return;
    }
    ReportScriptError_II(DAT_0074a59c, mission, goal, state);
}

extern "C" int __stdcall GetGoalState(Class_0073ac24 *mission, int goal)
{
    if (mission && goal >= 0) {
        grow_goals(mission, goal);
        return mission->field_50.field_4[goal].field_4;
    }
    ReportScriptError_I(DAT_0074a5ac, mission, goal);
    return 0;
}

extern "C" int __stdcall PointExist(Class_0073ac24 *mission, unsigned point)
{
    if (mission) {
        int x, y;
        unsigned z;
        WORD w;
        return mission->field_4c->FUN_00562890(point, &x, &y, &z, &w);
    }
    ReportScriptError_I(DAT_0074a6dc, 0, point);
    return 0;
}

// A point's x; the level's middle if there's no such point
extern "C" int __stdcall GetPointX(Class_0073ac24 *mission, unsigned point)
{
    if (mission) {
        int x, y;
        unsigned z;
        WORD w;
        if (mission->field_4c->FUN_00562890(point, &x, &y, &z, &w))
            return x;
        ReportScriptError_I(DAT_0074a6e8, mission, point);
        Class_0073a940 *level = mission->field_4c;
        return (level->field_8.right + level->field_8.left) / 2;
    }
    ReportScriptError_I(DAT_0074a6e8, 0, point);
    return 0;
}

extern "C" int __stdcall GetPointY(Class_0073ac24 *mission, unsigned point)
{
    if (mission) {
        int x, y;
        unsigned z;
        WORD w;
        if (mission->field_4c->FUN_00562890(point, &x, &y, &z, &w))
            return y;
        ReportScriptError_I(DAT_0074a6f4, mission, point);
        Class_0073a940 *level = mission->field_4c;
        return (level->field_8.bottom + level->field_8.top) / 2;
    }
    ReportScriptError_I(DAT_0074a6f4, 0, point);
    return 0;
}

// A point's bit 16
extern "C" unsigned __stdcall GetPointZ(Class_0073ac24 *mission, unsigned point)
{
    if (mission) {
        int x, y;
        unsigned z;
        WORD w;
        if (mission->field_4c->FUN_00562890(point, &x, &y, &z, &w))
            return z;
        ReportScriptError_I(DAT_0074a700, mission, point);
        return 0;
    }
    ReportScriptError_I(DAT_0074a700, 0, point);
    return 0;
}

extern "C" void __stdcall EnableEndMissionButton_873(Class_0073ac24 *mission, int enable)
{
    if (mission) {
        if (enable) {
            mission->field_7c |= 1;
            return;
        }
        mission->field_7c &= ~1;
        return;
    }
    ReportScriptError_I(DAT_0074a65c, 0, enable);
}

// The same, and EndMission's word
extern "C" void __stdcall EnableEndMissionButton_872(Class_0073ac24 *mission, int enable, int value)
{
    if (mission) {
        mission->field_78 = value;
        if (enable) {
            mission->field_7c |= 1;
            return;
        }
        mission->field_7c &= ~1;
        return;
    }
    ReportScriptError_I(DAT_0074a65c, 0, enable);
}

// The methods behind them

Class_00733b90 *Class_00730a1c::FUN_0046ded0(int level)
{
    return field_8[level];
}

extern "C" const char DAT_0074a570[];   // GetMissionTime
extern "C" const char DAT_0074a70c[];   // ResourcesLeftInMoney
extern "C" int DAT_0074119c;            // ResourcesLeftInMoney divides by it; 0x5912e0 sets it
extern "C" int DAT_007411a0;            // ResourcesLeftInMoney multiplies by it
extern "C" int DAT_009d0910;            // 0x572a00 returns it
extern "C" int DAT_009d092c;            // 0x572a30 sets it, 0 to 255

extern "C" int __stdcall GetMissionTime(Class_0073ac24 *mission)
{
    if (mission)
        return mission->field_4c->field_40;
    ReportScriptError_V(DAT_0074a570, 0);
    return 0;
}

extern "C" int __stdcall ResourcesLeftInMoney(Class_0073ac24 *mission)
{
    if (mission)
        return mission->field_4c->field_48.field_18 * DAT_007411a0 / DAT_0074119c;
    ReportScriptError_V(DAT_0074a70c, 0);
    return 0;
}

// These three are registered without the script's object (flag 1)

extern "C" int __stdcall FUN_00572a00()
{
    return DAT_009d0910;
}

extern "C" void __stdcall FUN_00572a30(int a)
{
    if (a >= 0 && a < 256)
        DAT_009d092c = a;
}

extern "C" void __stdcall FUN_005912e0(int a)
{
    DAT_0074119c = a;
}

extern "C" const char DAT_0074a5c4[];   // Snow

extern "C" void __stdcall Snow(Class_0073ac24 *mission, int a, int b, int c, int d, int e, int f, int g)
{
    if (mission) {
        mission->field_4c->FUN_00567f10(a, b, c, d, e, f, g);
        return;
    }
    ReportScriptError_IIIIIII(DAT_0074a5c4, 0, a, b, c, d, e, f, g);
}

extern "C" const char DAT_0074a724[];   // CreateArtefact
extern "C" void __stdcall FUN_004165d0(const char *name, int a, int b, int layer, int c, int d, int e);

// Its arguments, and -1, to 0x4165d0; the layer is 0 or 1
extern "C" void __stdcall CreateArtefact(Class_0073ac24 *mission, const char *name, int a, int b,
                                         int layer, int c, int d)
{
    if (mission && (layer == 0 || layer == 1)) {
        FUN_004165d0(name, a, b, layer, c, d, -1);
        return;
    }
    ReportScriptError_SIIIII(DAT_0074a724, mission, name, a, b, layer, c, d);
}

// Registered without the script's object (flag 1): 0x5718c0 and 0x469510
// with some of their arguments fixed

extern "C" void __stdcall FUN_005718c0(int a, const char *b, const char *c, const char *d, int e,
                                       int f, int g, int h, int i, int j, int k, int l, int m,
                                       int n);

extern "C" void __stdcall FUN_00571b20(int a, const char *b, const char *c, const char *d, int e,
                                       int f, int g, int h, int i, int j)
{
    FUN_005718c0(a, b, c, d, e, f, g, h, i, j, -1, -1, -1, -1);
}

extern "C" void __stdcall FUN_00571ae0(int a, const char *b, const char *c, const char *d, int e,
                                       int f, int g, int h, int i, int j, int k)
{
    FUN_005718c0(a, b, c, d, e, f, g, h, i, j, k, -1, -1, -1);
}

// a 0 to 14, b 1 to 3; the string isn't used
extern "C" void __stdcall FUN_005723a0(int a, int b, int c, const char *)
{
    if ((b == 1 || b == 2 || b == 3) && a >= 0 && a < 15)
        FUN_00469510(a, a, b, c ? 0x10 : 0, c == 0, 1, 0);
}

extern "C" void __stdcall FUN_00571f70(int a, int b, int c);

extern "C" void __stdcall FUN_00572280(int a, int b, int c)
{
    if (a >= 0 && a < 4) {
        if (a == 0)
            DAT_009d0900 = b;
        if (b < DAT_009d0920 && b >= 0)
            FUN_00571f70(a, b, c);
    }
}

extern "C" const char DAT_0074a580[];   // RegisterGoal

extern "C" void __stdcall RegisterGoal_862(Class_0073ac24 *mission, int goal, const char *key)
{
    if (!mission || goal < 0) {
        ReportScriptError_IS(DAT_0074a580, mission, goal, key);
        return;
    }
    grow_goals(mission, goal);
    LSType_00715ff0 &text = mission->field_50.field_4[goal].field_0;
    text.assign(FUN_006eda90(key));
}

extern "C" const char DAT_0074a62c[];   // GetUnit

// The object at the point, or 0. Its reference is given back before it's
// returned. There's no test of the mission.
extern "C" Class_0073d150 *__stdcall GetUnit_878(Class_0073ac24 *mission, int x, int y, int layer)
{
    if (layer == 0 || layer == 1) {
        POINT pt = {x, y};
        Class_0073a940 *level = mission->field_4c;
        if (PtInRect(&level->field_8, pt)) {
            Class_0073d150 *object = 0;
            FUN_005488c0(x, y, layer, &object);
            Class_0073d150 *found = object;
            if (object)
                object->give_up();
            return found;
        }
    }
    ReportScriptError_III(DAT_0074a62c, mission, x, y, layer);
    return 0;
}


// The object at a point of the level, in layer 0, or 0: as GetUnit_878
extern "C" Class_0073d150 *__stdcall GetUnit_879(Class_0073ac24 *mission, int x, int y)
{
    if (mission) {
        POINT pt = {x, y};
        Class_0073a940 *level = mission->field_4c;
        if (PtInRect(&level->field_8, pt)) {
            Class_0073d150 *object = 0;
            FUN_005488c0(x, y, 0, &object);
            Class_0073d150 *found = object;
            if (object)
                object->give_up();
            return found;
        }
    }
    ReportScriptError_II(DAT_0074a62c, mission, x, y);
    return 0;
}

extern "C" const char DAT_0074a614[];   // ShowArea
extern "C" const char DAT_0074a5fc[];   // KillArea
extern "C" void __stdcall LS_004d1d10(Class_0073a940 *level, int a, int x, int y, int layer, int b,
                                      int c);
extern "C" void __stdcall FUN_004d0920(Class_0073a940 *level, int a, int x, int y, int layer, int b);

// a below 0x10000; the point (in tiles) in the level, in layer 0 or 1
#define AREA_NATIVE(name, report, function)                                 \
    extern "C" void __stdcall name(Class_0073ac24 *mission, unsigned a, int x, int y,   \
                                   int layer, int b)                         \
    {                                                                        \
        if (mission && !(a & 0xffff0000)) {                                  \
            POINT pt = {x, y};                                               \
            Class_0073a940 *level = mission->field_4c;                       \
            if (PtInRect(&level->field_8, pt) && (layer == 0 || layer == 1)) { \
                function(mission->field_4c, a, x, y, layer, b);              \
                return;                                                      \
            }                                                                \
        }                                                                    \
        ReportScriptError_IIIII(report, mission, a, x, y, layer, b);         \
    }

#define SHOW_AREA(level, a, x, y, layer, b) LS_004d1d10(level, a, x, y, layer, b, 0)
AREA_NATIVE(ShowArea, DAT_0074a614, SHOW_AREA)
AREA_NATIVE(KillArea, DAT_0074a5fc, FUN_004d0920)

extern "C" const char DAT_0074a620[];   // HideArea
extern "C" void __stdcall FUN_004d1800(Class_0073a940 *level, int a, int x, int y, int layer, int b);

AREA_NATIVE(HideArea, DAT_0074a620, FUN_004d1800)

extern "C" const char DAT_0074a608[];   // DamageArea
extern "C" void __stdcall FUN_004d0ef0(Class_0073a940 *level, int a, int x, int y, int layer,
                                       int b, int c);

// As the area natives, with an amount from 0 to 100
extern "C" void __stdcall DamageArea(Class_0073ac24 *mission, unsigned a, int x, int y,
                                     int layer, int b, int c)
{
    if (mission && !(a & 0xffff0000)) {
        POINT pt = {x, y};
        Class_0073a940 *level = mission->field_4c;
        if (PtInRect(&level->field_8, pt) && (layer == 0 || layer == 1)
            && c >= 0 && c <= 100) {
            FUN_004d0ef0(mission->field_4c, a, x, y, layer, b, c);
            return;
        }
    }
    ReportScriptError_IIIIII(DAT_0074a608, mission, a, x, y, layer, b, c);
}

extern "C" int DAT_009d0908;            // 0x572550 sets it

extern "C" void __stdcall FUN_00572550(int a)
{
    DAT_009d0908 = a;
}

extern "C" void __stdcall FUN_00571aa0(int a, const char *b, const char *c, const char *d, int e,
                                       int f, int g, int h, int i, int j, int k, int l)
{
    FUN_005718c0(a, b, c, d, e, f, g, h, i, j, k, l, -1, -1);
}

// The text, as a string of the game's, to the game object (0x489990)
extern "C" void __stdcall FUN_005723f0(const char *text)
{
    if (text && DAT_00767a68) {
        Type_006fe590 string;
        string.make(text);
        DAT_00767a68->FUN_00489990(string);
        string.release();
    }
}

extern "C" int DAT_009d0914;            // 0x572540 sets it

extern "C" void __stdcall FUN_00572540(int a)
{
    DAT_009d0914 = a;
}

extern "C" const char DAT_0074a690[];   // IsGoalEnabled

extern "C" int __stdcall IsGoalEnabled(Class_0073ac24 *mission, int goal)
{
    if (!mission || goal < 0) {
        ReportScriptError_I(DAT_0074a690, mission, goal);
        return 0;
    }
    grow_goals(mission, goal);
    return mission->field_50.field_4[goal].field_8;
}

// The table at 0x9d0918 (src/mission.h): flag 1 natives

extern "C" void __stdcall FUN_005715d0(int index);  // the table grown to the index

extern "C" void __stdcall FUN_005718c0(int a, const char *b, const char *c, const char *d, int e,
                                       int f, int g, int h, int i, int j, int k, int l, int m,
                                       int n)
{
    FUN_005715d0(a);
    DAT_009d091c[a].field_c = 0;
    DAT_009d091c[a].field_0.assign(c);
    DAT_009d091c[a].field_4.assign(b);
    DAT_00757544(&DAT_009d091c[a].field_8, d);
    DAT_009d091c[a].field_10 = e;
    DAT_009d091c[a].field_14 = f;
    DAT_009d091c[a].field_18 = g;
    DAT_009d091c[a].field_20[0] = h;
    DAT_009d091c[a].field_20[1] = i;
    DAT_009d091c[a].field_20[2] = j;
    DAT_009d091c[a].field_20[3] = k;
    DAT_009d091c[a].field_20[4] = l;
    DAT_009d091c[a].field_20[5] = m;
    DAT_009d091c[a].field_20[6] = n;
}

extern "C" void __stdcall FUN_00571a50(int a, const char *b, const char *c, const char *d, int e,
                                       int f, int g, int h, int i, int j, int k, int l, int m)
{
    FUN_005718c0(a, b, c, d, e, f, g, h, i, j, k, l, m, -1);
}

extern "C" void __stdcall FUN_00571b60(int index, int set)
{
    set_entry_bits(index, 0x20, set);
}

extern "C" void __stdcall FUN_00571bb0(int index, int set)
{
    set_entry_bits(index, 0x10, set);
}

// Bit 5 of every entry whose bits under the mask are these
extern "C" void __stdcall FUN_00571c00(unsigned mask, unsigned bits, int set)
{
    for (int i = 0; i < DAT_009d0920; i++)
        if ((DAT_009d091c[i].field_10 & mask) == bits)
            set_entry_bits(i, 0x20, set);
}

// Bit 5 of every entry with any bit of the mask
extern "C" void __stdcall FUN_00571c70(unsigned mask, int set)
{
    for (int i = 0; i < DAT_009d0920; i++)
        if (DAT_009d091c[i].field_10 & mask)
            set_entry_bits(i, 0x20, set);
}

extern "C" void __stdcall FUN_00571cd0(unsigned mask, unsigned bits, int set)
{
    for (int i = 0; i < DAT_009d0920; i++)
        if ((DAT_009d091c[i].field_10 & mask) == bits)
            set_entry_bits(i, 0x10, set);
}

extern "C" void __stdcall FUN_00571d40(unsigned mask, int set)
{
    for (int i = 0; i < DAT_009d0920; i++)
        if (DAT_009d091c[i].field_10 & mask)
            set_entry_bits(i, 0x10, set);
}

// Whether an entry with any bit of the mask has bit 4
extern "C" int __stdcall FUN_00571da0(unsigned mask)
{
    for (int i = 0; i < DAT_009d0920; i++)
        if ((DAT_009d091c[i].field_10 & mask) && (DAT_009d091c[i].field_c & 0x10))
            return 1;
    return 0;
}

extern "C" int __stdcall FUN_00571de0(unsigned mask)
{
    for (int i = 0; i < DAT_009d0920; i++)
        if ((DAT_009d091c[i].field_10 & mask) && (DAT_009d091c[i].field_c & 0x20))
            return 1;
    return 0;
}

extern "C" int __stdcall FUN_00571e20(unsigned mask, unsigned bits)
{
    for (int i = 0; i < DAT_009d0920; i++)
        if ((DAT_009d091c[i].field_10 & mask) == bits && (DAT_009d091c[i].field_c & 0x10))
            return 1;
    return 0;
}

extern "C" int __stdcall FUN_00571e70(unsigned mask, unsigned bits)
{
    for (int i = 0; i < DAT_009d0920; i++)
        if ((DAT_009d091c[i].field_10 & mask) == bits && (DAT_009d091c[i].field_c & 0x20))
            return 1;
    return 0;
}

extern "C" int __stdcall FUN_00571ec0(int index, int which)
{
    if (index < DAT_009d0920 && which < 4)
        return DAT_009d091c[index].field_20[3 + which];
    return -1;
}

// No check of the index
extern "C" int __stdcall FUN_00571f20(int index)
{
    return DAT_009d091c[index].field_c & 0x10;
}

extern "C" int __stdcall FUN_00571f40(int index)
{
    return DAT_009d091c[index].field_c & 0x20;
}

extern "C" int __stdcall FUN_00571f60()
{
    return DAT_009d0900;
}

// Bits 0 to 3
extern "C" void __stdcall FUN_00572a90(int index, unsigned value)
{
    if (index < DAT_009d0920 && !(value & ~0xf)) {
        DAT_009d091c[index].field_c &= ~0xf;
        DAT_009d091c[index].field_c |= value;
    }
}

extern "C" int __stdcall FUN_00572ae0(int index)
{
    if (index < DAT_009d0920)
        return DAT_009d091c[index].field_c & 0xf;
    return 0;
}

// As 0x572280, with -1
extern "C" int DAT_009d08d4;

extern "C" void __stdcall FUN_00572240(int a, int b)
{
    if (a >= 0 && a < 4) {
        if (a == 0)
            DAT_009d0900 = b;
        if (b < DAT_009d0920 && b >= 0) {
            FUN_00571f70(a, b, -1);
            DAT_009d08d4 = 1;
        }
    }
}

extern "C" int __stdcall FUN_005729d0()
{
    return DAT_009d0908;
}

extern "C" const char DAT_0074a634[];   // GetLeft
extern "C" const char DAT_0074a648[];   // GetTop
extern "C" const char DAT_0074a63c[];   // GetRight
extern "C" const char DAT_0074a650[];   // GetBottom

// The edges of the mission's level, in tiles
extern "C" int __stdcall GetLeft(Class_0073ac24 *mission)
{
    if (mission)
        return mission->field_4c->field_8.left;
    ReportScriptError_V(DAT_0074a634, 0);
    return 0;
}

extern "C" int __stdcall GetTop(Class_0073ac24 *mission)
{
    if (mission)
        return mission->field_4c->field_8.top;
    ReportScriptError_V(DAT_0074a648, 0);
    return 0;
}

extern "C" int __stdcall GetRight(Class_0073ac24 *mission)
{
    if (mission)
        return mission->field_4c->field_8.right;
    ReportScriptError_V(DAT_0074a63c, 0);
    return 0;
}

extern "C" int __stdcall GetBottom(Class_0073ac24 *mission)
{
    if (mission)
        return mission->field_4c->field_8.bottom;
    ReportScriptError_V(DAT_0074a650, 0);
    return 0;
}

extern "C" unsigned __stdcall FUN_005715c0()
{
    return DAT_00767a50;
}

extern "C" void __stdcall FUN_00572a10(int a)
{
    if (a >= 0 && a <= 0x3fff)
        FUN_00469930(a);
}

extern "C" const char DAT_0074a744[];   // SetConsoleText

// A text by its key to the console of the mission's level
extern "C" void __stdcall SetConsoleText(Class_0073ac24 *mission, const char *key)
{
    if (mission) {
        LSType_00715ff0 text;
        text.init();
        look_up_text(&text, key);
        DAT_00767a68->FUN_0048e690(mission->field_4c, text);
        text.release();
    } else
        ReportScriptError_V(DAT_0074a744, 0);
}

extern "C" const char DAT_0074a5bc[];   // Rain

extern "C" void __stdcall Rain(Class_0073ac24 *mission, int a, int b, int c, int d, int e, int f, int g)
{
    if (mission) {
        mission->field_4c->FUN_00567ee0(a, b, c, d, e, f, g);
        return;
    }
    ReportScriptError_IIIIIII(DAT_0074a5bc, 0, a, b, c, d, e, f, g);
}

extern "C" const char DAT_0074a734[];   // CreateArtefact2

// As CreateArtefact, with its own last argument; the mission is only tested
extern "C" void __stdcall CreateArtefact2(Class_0073ac24 *mission, const char *name, int a, int b,
                                          int layer, int c, int d, int e)
{
    if (mission && (layer == 0 || layer == 1)) {
        FUN_004165d0(name, a, b, layer, c, d, e);
        return;
    }
    ReportScriptError_SIIIII(DAT_0074a734, mission, name, a, b, layer, c, d);
}

extern "C" int DAT_00748e98;            // 0x591310 sets it, above 0 only

extern "C" void __stdcall FUN_00591310(int a)
{
    if (a > 0)
        DAT_00748e98 = a;
}

// A file looked up by its name: its path, or the empty string (out
// returned; __stdcall)
extern "C" Type_006fe590 *__stdcall FUN_006f5fb0(Type_006fe590 *out, const char *name);
extern "C" void __stdcall FUN_005d9c30(const char *name);
extern "C" void __stdcall FUN_00657bf0(int a);
extern "C" void __stdcall FUN_00657b80(const char *text);

// The file to 0x5d9c30 if it's found; 0x657b80 either way
extern "C" void __stdcall FUN_005724d0(const char *name)
{
    if (name) {
        Type_006fe590 path;
        bool found = !FUN_006f5fb0(&path, name)->is_empty();
        path.release();
        if (found) {
            FUN_005d9c30(name);
            FUN_00657bf0(0);
        }
    }
    FUN_00657b80(0);
}

// Event n (0 to 8) to the scripts: function 11 + n of the copy at 0x9d0944,
// and 14 + n of each level's mission's script
extern "C" void __stdcall FUN_00572b10(int n, int a, int b, int c, int d)
{
    if (n >= 0 && n <= 8) {
        if (DAT_009d0944)
            FUN_006ce430(DAT_009d0944, n + 12, a, b, c, d);
        for (int i = 0; i < 4; i++)
            if (DAT_00767aac[i] && DAT_00767aac[i]->field_20->field_48)
                FUN_006ce430(DAT_00767aac[i]->field_20->field_48, n + 14, a, b, c, d);
    }
}

extern "C" int __stdcall FUN_00572a50()
{
    return DAT_009d092c;
}

extern "C" int DAT_00748e9c;            // 0x5912f0 sets it, above 0 only

extern "C" void __stdcall FUN_005912f0(int a)
{
    if (a > 0)
        DAT_00748e9c = a;
}

extern "C" void __stdcall FUN_00571f00(int index, int a)
{
    if (index < 8)
        DAT_009d08e0[index] = a;
}

extern "C" const char DAT_0074a674[];   // EnableMissionGoalsButton

// The mission's +0x7c bit 1
extern "C" void __stdcall EnableMissionGoalsButton(Class_0073ac24 *mission, int enable)
{
    if (mission) {
        if (enable)
            mission->field_7c |= 2;
        else
            mission->field_7c &= ~2;
        return;
    }
    ReportScriptError_I(DAT_0074a674, 0, enable);
}

extern "C" const char DAT_0074a5e8[];   // Lighting
extern "C" const char DAT_0074a5f4[];   // Meteor

extern "C" void __stdcall Lighting(Class_0073ac24 *mission, int x, int y, int z)
{
    if (mission) {
        mission->field_4c->FUN_00568050(x, y, z);
        return;
    }
    ReportScriptError_III(DAT_0074a5e8, 0, x, y, z);
}

extern "C" void __stdcall Meteor(Class_0073ac24 *mission, int x, int y, int z)
{
    if (mission) {
        mission->field_4c->FUN_00568070(x, y, z);
        return;
    }
    ReportScriptError_III(DAT_0074a5f4, 0, x, y, z);
}

// A random number below n (0 for none), from the simulation's first
// generator: the C runtime's rand(), inline on the game's own state
extern "C" int __stdcall Random(int n)
{
    if (n > 0) {
        DAT_00757134 = DAT_00757134 * 214013 + 2531011;
        return ((DAT_00757134 >> 16) & 0x7fff) % n;
    }
    return 0;
}

extern "C" const char DAT_0074a5e0[];   // Wind

extern "C" void __stdcall Wind(Class_0073ac24 *mission, int a, int b, int c, int d, int e)
{
    if (mission) {
        mission->field_4c->FUN_00568000(a, b, c, d, e);
        return;
    }
    ReportScriptError_IIIII(DAT_0074a5e0, 0, a, b, c, d, e);
}


// A text by its key to 0x6279d0
extern "C" void __stdcall FUN_00572470(const char *key)
{
    LSType_00715ff0 text;
    text.init();
    look_up_text(&text, key);
    FUN_006279d0((const char *)text.field_0->field_c, 0, 0, 0, 0, 0, 0);
    text.release();
}

extern "C" const char DAT_0074a5d4[];   // MeteorRain
extern "C" const char DAT_0074a5cc[];   // Storm

extern "C" void __stdcall MeteorRain(Class_0073ac24 *mission, int a, int b, int c, int d, int e,
                                     int f, int g, int h)
{
    if (mission) {
        mission->field_4c->FUN_00567fc0(a, b, c, d, e, f, g, h, -1, -1);
        return;
    }
    ReportScriptError_IIIIIIII(DAT_0074a5d4, 0, a, b, c, d, e, f, g, h);
}

extern "C" void __stdcall Storm(Class_0073ac24 *mission, int a, int b, int c, int d, int e,
                                int f, int g, int h, int i)
{
    if (mission) {
        mission->field_4c->FUN_00567f80(a, b, c, d, e, f, g, h, i);
        return;
    }
    ReportScriptError_IIIIIIIII(DAT_0074a5cc, 0, a, b, c, d, e, f, g, h, i);
}

extern "C" const char DAT_0074a754[];   // SetConsoleTextCol

// As SetConsoleText, in a colour
extern "C" void __stdcall SetConsoleTextCol(Class_0073ac24 *mission, int colour, const char *key)
{
    if (mission) {
        LSType_00715ff0 text;
        text.init();
        look_up_text(&text, key);
        DAT_00767a68->FUN_0048e990(mission->field_4c, colour, text);
        text.release();
    } else
        ReportScriptError_V(DAT_0074a754, 0);
}

// --- Lost Souls' own --------------------------------------------------------

extern "C" void __stdcall LS_0046b500(int a);
extern "C" void __stdcall LS_0046b520();
extern "C" void __stdcall LS_0046b530();

extern "C" void __stdcall LS_00574210(int a)
{
    LS_0046b500(a);
}

extern "C" void __stdcall LS_00574220()
{
    LS_0046b520();
}

extern "C" void __stdcall LS_00574230()
{
    LS_0046b530();
}

// A player's colour, by its number
extern "C" int __stdcall LS_00574370(int number)
{
    if (DAT_00767a6c[number])
        return DAT_00767a6c[number]->field_38;
    return 0;
}

extern "C" void __stdcall LS_00574390(int number, int color)
{
    if (DAT_00767a6c[number] && color >= 0 && color < 16)
        DAT_00767a6c[number]->field_38 = color;
}

extern "C" unsigned DAT_00752078;       // bits: the interface's, the panels shown

// Bits 24 and 23 of the interface's (0x752078), set to turn off what they're for
extern "C" void __stdcall LS_00574520(int on)
{
    if (on)
        DAT_00752078 &= ~0x1000000;
    else
        DAT_00752078 |= 0x1000000;
}

extern "C" void __stdcall LS_00574550(int on)
{
    if (on)
        DAT_00752078 &= ~0x800000;
    else
        DAT_00752078 |= 0x800000;
}

extern "C" int __stdcall FUN_00674740(const char *file);    // a track played (src/music.cpp)
extern "C" Sound *__stdcall FUN_006762a0(const char *name); // a sound, a reference held
extern "C" void __stdcall LS_00689fb0(Sound *sound, int volume);    // at one of six volumes

extern "C" void __stdcall LS_00574bc0(const char *file)
{
    if (file)
        FUN_00674740(file);
}

extern "C" void __stdcall LS_00574be0(const char *name)
{
    if (name) {
        Sound *sound = FUN_006762a0(name);
        FUN_006756a0((Type_006756a0 *)sound);
        if (sound)
            sound->slot_4();
    }
}

extern "C" void __stdcall LS_00574c10(const char *name, int volume)
{
    if (name && volume >= 0 && volume <= 5) {
        Sound *sound = FUN_006762a0(name);
        LS_00689fb0(sound, volume);
        if (sound)
            sound->slot_4();
    }
}

extern "C" unsigned LSDAT_009f1b1c;     // bits 0 to 2 are the natives'

extern "C" void __stdcall LS_00574c50(unsigned bits, int on)
{
    if (on)
        LSDAT_009f1b1c |= bits & 7;
    else
        LSDAT_009f1b1c &= ~(bits & 7);
}

// ShowArea with the last argument given
extern "C" void __stdcall LS_00593d70(Class_0073ac24 *mission, unsigned a, int x, int y, int layer,
                                      int b, int c)
{
    if (mission && !(a & 0xffff0000)) {
        POINT pt = {x, y};
        Class_0073a940 *level = mission->field_4c;
        if (PtInRect(&level->field_8, pt) && (layer == 0 || layer == 1)) {
            LS_004d1d10(mission->field_4c, a, x, y, layer, b, c);
            return;
        }
    }
    ReportScriptError_IIIII(DAT_0074a614, mission, a, x, y, layer, b);
}

extern "C" const char LSDAT_007695d4[]; // EnableUnitSounds
extern "C" const char LSDAT_007695e8[]; // EnableBuildingSounds
extern "C" const char LSDAT_00769600[]; // GetTerrainType

// The mission's +0x7c, bits 2 and 3: set for no sounds
extern "C" void __stdcall EnableUnitSounds(Class_0073ac24 *mission, int enable)
{
    if (mission) {
        if (enable)
            mission->field_7c &= ~4;
        else
            mission->field_7c |= 4;
        return;
    }
    ReportScriptError_I(LSDAT_007695d4, 0, enable);
}

extern "C" void __stdcall EnableBuildingSounds(Class_0073ac24 *mission, int enable)
{
    if (mission) {
        if (enable)
            mission->field_7c &= ~8;
        else
            mission->field_7c |= 8;
        return;
    }
    ReportScriptError_I(LSDAT_007695e8, 0, enable);
}

extern "C" DWORD DAT_0078b098;          // the terrain's type, its low byte (src/level.cpp)

extern "C" int __stdcall GetTerrainType(Class_0073ac24 *mission)
{
    if (mission)
        return (BYTE)DAT_0078b098;
    ReportScriptError_V(LSDAT_00769600, 0);
    return 0;
}
