// The RegisterGoal overloads that format their text (docs/HOOK.md, "The
// goals"): the format and up to six more arguments, strings as they are and
// integers in decimal (0x729dab), to 0x6fead0; then the goal's text, or the
// report. Written by a script from the natives' bindings.
#include <windows.h>
#include "mission.h"
#include "scripterror.h"

extern "C" const char DAT_0074a580[];   // RegisterGoal
extern "C" char *__cdecl FUN_00729dab(int value, char *text, int radix);

// The text, from the formatted string, and the string let go
static inline void register_goal(Class_0073ac24 *mission, int goal, Type_006fe590 &text)
{
    const char *chars = text.field_0->field_c;
    if (mission && goal >= 0) {
        grow_goals(mission, goal);
        mission->field_50.field_4[goal].field_0.assign(chars);
    } else {
        ReportScriptError_IS(DAT_0074a580, mission, goal, chars);
    }
    text.release();
}

extern "C" void __stdcall RegisterGoal_734(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, const char *d,
                                           const char *e, const char *f, const char *g)
{
    if (a) {
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e, f, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_735(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, const char *d,
                                           const char *e, const char *f, int g)
{
    if (a) {
        char g_text[12];
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e, f, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_736(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, const char *d,
                                           const char *e, int f, const char *g)
{
    if (a) {
        char f_text[12];
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e, f_text, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_737(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, const char *d,
                                           const char *e, int f, int g)
{
    if (a) {
        char f_text[12];
        char g_text[12];
        FUN_00729dab(f, f_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e, f_text, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_738(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, const char *d, int e,
                                           const char *f, const char *g)
{
    if (a) {
        char e_text[12];
        FUN_00729dab(e, e_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e_text, f, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_739(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, const char *d, int e,
                                           const char *f, int g)
{
    if (a) {
        char e_text[12];
        char g_text[12];
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e_text, f, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_740(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, const char *d, int e,
                                           int f, const char *g)
{
    if (a) {
        char e_text[12];
        char f_text[12];
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e_text, f_text, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_741(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, const char *d, int e,
                                           int f, int g)
{
    if (a) {
        char e_text[12];
        char f_text[12];
        char g_text[12];
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(f, f_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e_text, f_text, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_742(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, int d, const char *e,
                                           const char *f, const char *g)
{
    if (a) {
        char d_text[12];
        FUN_00729dab(d, d_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e, f, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_743(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, int d, const char *e,
                                           const char *f, int g)
{
    if (a) {
        char d_text[12];
        char g_text[12];
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e, f, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_744(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, int d, const char *e,
                                           int f, const char *g)
{
    if (a) {
        char d_text[12];
        char f_text[12];
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e, f_text, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_745(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, int d, const char *e,
                                           int f, int g)
{
    if (a) {
        char d_text[12];
        char f_text[12];
        char g_text[12];
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(f, f_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e, f_text, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_746(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, int d, int e,
                                           const char *f, const char *g)
{
    if (a) {
        char d_text[12];
        char e_text[12];
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(e, e_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e_text, f, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_747(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, int d, int e,
                                           const char *f, int g)
{
    if (a) {
        char d_text[12];
        char e_text[12];
        char g_text[12];
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e_text, f, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_748(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, int d, int e, int f,
                                           const char *g)
{
    if (a) {
        char d_text[12];
        char e_text[12];
        char f_text[12];
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e_text, f_text, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_749(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, int d, int e, int f,
                                           int g)
{
    if (a) {
        char d_text[12];
        char e_text[12];
        char f_text[12];
        char g_text[12];
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(f, f_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e_text, f_text, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_750(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, const char *d, const char *e,
                                           const char *f, const char *g)
{
    if (a) {
        char c_text[12];
        FUN_00729dab(c, c_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e, f, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_751(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, const char *d, const char *e,
                                           const char *f, int g)
{
    if (a) {
        char c_text[12];
        char g_text[12];
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e, f, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_752(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, const char *d, const char *e,
                                           int f, const char *g)
{
    if (a) {
        char c_text[12];
        char f_text[12];
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e, f_text, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_753(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, const char *d, const char *e,
                                           int f, int g)
{
    if (a) {
        char c_text[12];
        char f_text[12];
        char g_text[12];
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(f, f_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e, f_text, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_754(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, const char *d, int e,
                                           const char *f, const char *g)
{
    if (a) {
        char c_text[12];
        char e_text[12];
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(e, e_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e_text, f, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_755(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, const char *d, int e,
                                           const char *f, int g)
{
    if (a) {
        char c_text[12];
        char e_text[12];
        char g_text[12];
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e_text, f, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_756(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, const char *d, int e, int f,
                                           const char *g)
{
    if (a) {
        char c_text[12];
        char e_text[12];
        char f_text[12];
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e_text, f_text, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_757(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, const char *d, int e, int f,
                                           int g)
{
    if (a) {
        char c_text[12];
        char e_text[12];
        char f_text[12];
        char g_text[12];
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(f, f_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e_text, f_text, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_758(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, int d, const char *e,
                                           const char *f, const char *g)
{
    if (a) {
        char c_text[12];
        char d_text[12];
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e, f, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_759(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, int d, const char *e,
                                           const char *f, int g)
{
    if (a) {
        char c_text[12];
        char d_text[12];
        char g_text[12];
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e, f, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_760(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, int d, const char *e, int f,
                                           const char *g)
{
    if (a) {
        char c_text[12];
        char d_text[12];
        char f_text[12];
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e, f_text, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_761(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, int d, const char *e, int f,
                                           int g)
{
    if (a) {
        char c_text[12];
        char d_text[12];
        char f_text[12];
        char g_text[12];
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(f, f_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e, f_text, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_762(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, int d, int e, const char *f,
                                           const char *g)
{
    if (a) {
        char c_text[12];
        char d_text[12];
        char e_text[12];
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(e, e_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e_text, f, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_763(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, int d, int e, const char *f,
                                           int g)
{
    if (a) {
        char c_text[12];
        char d_text[12];
        char e_text[12];
        char g_text[12];
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e_text, f, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_764(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, int d, int e, int f,
                                           const char *g)
{
    if (a) {
        char c_text[12];
        char d_text[12];
        char e_text[12];
        char f_text[12];
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e_text, f_text, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_765(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, int d, int e, int f, int g)
{
    if (a) {
        char c_text[12];
        char d_text[12];
        char e_text[12];
        char f_text[12];
        char g_text[12];
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(f, f_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e_text, f_text, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_766(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, const char *d, const char *e,
                                           const char *f, const char *g)
{
    if (a) {
        char b_text[12];
        FUN_00729dab(b, b_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e, f, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_767(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, const char *d, const char *e,
                                           const char *f, int g)
{
    if (a) {
        char b_text[12];
        char g_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e, f, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_768(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, const char *d, const char *e, int f,
                                           const char *g)
{
    if (a) {
        char b_text[12];
        char f_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e, f_text, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_769(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, const char *d, const char *e, int f,
                                           int g)
{
    if (a) {
        char b_text[12];
        char f_text[12];
        char g_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(f, f_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e, f_text, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_770(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, const char *d, int e, const char *f,
                                           const char *g)
{
    if (a) {
        char b_text[12];
        char e_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(e, e_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e_text, f, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_771(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, const char *d, int e, const char *f,
                                           int g)
{
    if (a) {
        char b_text[12];
        char e_text[12];
        char g_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e_text, f, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_772(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, const char *d, int e, int f,
                                           const char *g)
{
    if (a) {
        char b_text[12];
        char e_text[12];
        char f_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e_text, f_text, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_773(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, const char *d, int e, int f, int g)
{
    if (a) {
        char b_text[12];
        char e_text[12];
        char f_text[12];
        char g_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(f, f_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e_text, f_text, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_774(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, int d, const char *e, const char *f,
                                           const char *g)
{
    if (a) {
        char b_text[12];
        char d_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(d, d_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e, f, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_775(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, int d, const char *e, const char *f,
                                           int g)
{
    if (a) {
        char b_text[12];
        char d_text[12];
        char g_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e, f, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_776(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, int d, const char *e, int f,
                                           const char *g)
{
    if (a) {
        char b_text[12];
        char d_text[12];
        char f_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e, f_text, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_777(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, int d, const char *e, int f, int g)
{
    if (a) {
        char b_text[12];
        char d_text[12];
        char f_text[12];
        char g_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(f, f_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e, f_text, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_778(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, int d, int e, const char *f,
                                           const char *g)
{
    if (a) {
        char b_text[12];
        char d_text[12];
        char e_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(e, e_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e_text, f, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_779(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, int d, int e, const char *f, int g)
{
    if (a) {
        char b_text[12];
        char d_text[12];
        char e_text[12];
        char g_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e_text, f, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_780(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, int d, int e, int f, const char *g)
{
    if (a) {
        char b_text[12];
        char d_text[12];
        char e_text[12];
        char f_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e_text, f_text, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_781(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, int d, int e, int f, int g)
{
    if (a) {
        char b_text[12];
        char d_text[12];
        char e_text[12];
        char f_text[12];
        char g_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(f, f_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e_text, f_text, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_782(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, const char *d, const char *e, const char *f,
                                           const char *g)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e, f, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_783(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, const char *d, const char *e, const char *f,
                                           int g)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        char g_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e, f, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_784(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, const char *d, const char *e, int f,
                                           const char *g)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        char f_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e, f_text, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_785(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, const char *d, const char *e, int f, int g)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        char f_text[12];
        char g_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(f, f_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e, f_text, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_786(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, const char *d, int e, const char *f,
                                           const char *g)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        char e_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(e, e_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e_text, f, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_787(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, const char *d, int e, const char *f, int g)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        char e_text[12];
        char g_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e_text, f, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_788(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, const char *d, int e, int f, const char *g)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        char e_text[12];
        char f_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e_text, f_text, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_789(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, const char *d, int e, int f, int g)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        char e_text[12];
        char f_text[12];
        char g_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(f, f_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e_text, f_text, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_790(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, int d, const char *e, const char *f,
                                           const char *g)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        char d_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e, f, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_791(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, int d, const char *e, const char *f, int g)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        char d_text[12];
        char g_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e, f, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_792(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, int d, const char *e, int f, const char *g)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        char d_text[12];
        char f_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e, f_text, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_793(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, int d, const char *e, int f, int g)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        char d_text[12];
        char f_text[12];
        char g_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(f, f_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e, f_text, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_794(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, int d, int e, const char *f, const char *g)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        char d_text[12];
        char e_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(e, e_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e_text, f, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_795(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, int d, int e, const char *f, int g)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        char d_text[12];
        char e_text[12];
        char g_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e_text, f, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_796(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, int d, int e, int f, const char *g)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        char d_text[12];
        char e_text[12];
        char f_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e_text, f_text, g, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_797(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, int d, int e, int f, int g)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        char d_text[12];
        char e_text[12];
        char f_text[12];
        char g_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(f, f_text, 10);
        FUN_00729dab(g, g_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e_text, f_text, g_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_798(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, const char *d,
                                           const char *e, const char *f)
{
    if (a) {
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e, f, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_799(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, const char *d,
                                           const char *e, int f)
{
    if (a) {
        char f_text[12];
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e, f_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_800(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, const char *d, int e,
                                           const char *f)
{
    if (a) {
        char e_text[12];
        FUN_00729dab(e, e_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e_text, f, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_801(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, const char *d, int e,
                                           int f)
{
    if (a) {
        char e_text[12];
        char f_text[12];
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e_text, f_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_802(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, int d, const char *e,
                                           const char *f)
{
    if (a) {
        char d_text[12];
        FUN_00729dab(d, d_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e, f, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_803(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, int d, const char *e,
                                           int f)
{
    if (a) {
        char d_text[12];
        char f_text[12];
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e, f_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_804(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, int d, int e,
                                           const char *f)
{
    if (a) {
        char d_text[12];
        char e_text[12];
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(e, e_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e_text, f, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_805(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, int d, int e, int f)
{
    if (a) {
        char d_text[12];
        char e_text[12];
        char f_text[12];
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e_text, f_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_806(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, const char *d, const char *e,
                                           const char *f)
{
    if (a) {
        char c_text[12];
        FUN_00729dab(c, c_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e, f, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_807(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, const char *d, const char *e,
                                           int f)
{
    if (a) {
        char c_text[12];
        char f_text[12];
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e, f_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_808(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, const char *d, int e,
                                           const char *f)
{
    if (a) {
        char c_text[12];
        char e_text[12];
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(e, e_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e_text, f, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_809(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, const char *d, int e, int f)
{
    if (a) {
        char c_text[12];
        char e_text[12];
        char f_text[12];
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e_text, f_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_810(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, int d, const char *e,
                                           const char *f)
{
    if (a) {
        char c_text[12];
        char d_text[12];
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e, f, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_811(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, int d, const char *e, int f)
{
    if (a) {
        char c_text[12];
        char d_text[12];
        char f_text[12];
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e, f_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_812(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, int d, int e, const char *f)
{
    if (a) {
        char c_text[12];
        char d_text[12];
        char e_text[12];
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(e, e_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e_text, f, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_813(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, int d, int e, int f)
{
    if (a) {
        char c_text[12];
        char d_text[12];
        char e_text[12];
        char f_text[12];
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e_text, f_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_814(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, const char *d, const char *e,
                                           const char *f)
{
    if (a) {
        char b_text[12];
        FUN_00729dab(b, b_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e, f, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_815(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, const char *d, const char *e, int f)
{
    if (a) {
        char b_text[12];
        char f_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e, f_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_816(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, const char *d, int e, const char *f)
{
    if (a) {
        char b_text[12];
        char e_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(e, e_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e_text, f, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_817(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, const char *d, int e, int f)
{
    if (a) {
        char b_text[12];
        char e_text[12];
        char f_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e_text, f_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_818(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, int d, const char *e, const char *f)
{
    if (a) {
        char b_text[12];
        char d_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(d, d_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e, f, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_819(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, int d, const char *e, int f)
{
    if (a) {
        char b_text[12];
        char d_text[12];
        char f_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e, f_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_820(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, int d, int e, const char *f)
{
    if (a) {
        char b_text[12];
        char d_text[12];
        char e_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(e, e_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e_text, f, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_821(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, int d, int e, int f)
{
    if (a) {
        char b_text[12];
        char d_text[12];
        char e_text[12];
        char f_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e_text, f_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_822(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, const char *d, const char *e, const char *f)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e, f, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_823(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, const char *d, const char *e, int f)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        char f_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e, f_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_824(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, const char *d, int e, const char *f)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        char e_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(e, e_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e_text, f, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_825(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, const char *d, int e, int f)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        char e_text[12];
        char f_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e_text, f_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_826(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, int d, const char *e, const char *f)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        char d_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e, f, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_827(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, int d, const char *e, int f)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        char d_text[12];
        char f_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e, f_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_828(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, int d, int e, const char *f)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        char d_text[12];
        char e_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(e, e_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e_text, f, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_829(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, int d, int e, int f)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        char d_text[12];
        char e_text[12];
        char f_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(e, e_text, 10);
        FUN_00729dab(f, f_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e_text, f_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_830(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, const char *d,
                                           const char *e)
{
    if (a) {
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_831(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, const char *d, int e)
{
    if (a) {
        char e_text[12];
        FUN_00729dab(e, e_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_832(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, int d, const char *e)
{
    if (a) {
        char d_text[12];
        FUN_00729dab(d, d_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_833(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, int d, int e)
{
    if (a) {
        char d_text[12];
        char e_text[12];
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(e, e_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_834(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, const char *d, const char *e)
{
    if (a) {
        char c_text[12];
        FUN_00729dab(c, c_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_835(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, const char *d, int e)
{
    if (a) {
        char c_text[12];
        char e_text[12];
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(e, e_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_836(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, int d, const char *e)
{
    if (a) {
        char c_text[12];
        char d_text[12];
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_837(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, int d, int e)
{
    if (a) {
        char c_text[12];
        char d_text[12];
        char e_text[12];
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(e, e_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_838(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, const char *d, const char *e)
{
    if (a) {
        char b_text[12];
        FUN_00729dab(b, b_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_839(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, const char *d, int e)
{
    if (a) {
        char b_text[12];
        char e_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(e, e_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_840(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, int d, const char *e)
{
    if (a) {
        char b_text[12];
        char d_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(d, d_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_841(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, int d, int e)
{
    if (a) {
        char b_text[12];
        char d_text[12];
        char e_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(e, e_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_842(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, const char *d, const char *e)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_843(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, const char *d, int e)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        char e_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(e, e_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_844(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, int d, const char *e)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        char d_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_845(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, int d, int e)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        char d_text[12];
        char e_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        FUN_00729dab(e, e_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_846(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, const char *d)
{
    if (a) {
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_847(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c, int d)
{
    if (a) {
        char d_text[12];
        FUN_00729dab(d, d_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_848(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, const char *d)
{
    if (a) {
        char c_text[12];
        FUN_00729dab(c, c_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_849(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c, int d)
{
    if (a) {
        char c_text[12];
        char d_text[12];
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_850(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, const char *d)
{
    if (a) {
        char b_text[12];
        FUN_00729dab(b, b_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_851(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c, int d)
{
    if (a) {
        char b_text[12];
        char d_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(d, d_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_852(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, const char *d)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_853(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c, int d)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        char d_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        FUN_00729dab(d, d_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_854(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, const char *c)
{
    if (a) {
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_855(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b, int c)
{
    if (a) {
        char c_text[12];
        FUN_00729dab(c, c_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_856(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           const char *c)
{
    if (a) {
        char b_text[12];
        FUN_00729dab(b, b_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_857(Class_0073ac24 *mission, int goal, const char *a, int b,
                                           int c)
{
    if (a) {
        char b_text[12];
        char c_text[12];
        FUN_00729dab(b, b_text, 10);
        FUN_00729dab(c, c_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_858(Class_0073ac24 *mission, int goal, const char *a,
                                           const char *b)
{
    if (a) {
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b, 0);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_859(Class_0073ac24 *mission, int goal, const char *a, int b)
{
    if (a) {
        char b_text[12];
        FUN_00729dab(b, b_text, 10);
        Type_006fe590 text;
        text.init();
        FUN_006fead0(&text, a, b_text, 0);
        register_goal(mission, goal, text);
    }
}
