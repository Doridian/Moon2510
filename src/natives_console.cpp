// The SetConsoleText2 and SetConsoleTextCol2 overloads (docs/HOOK.md, "The
// formatted texts"): the format and up to six more arguments, strings as
// they are and integers in decimal (0x736e3c), to 0x6fead0; then the text,
// and SetConsoleTextCol2's colour, to the console in the mission's level.
// Written by a script from the natives' bindings.
#include <windows.h>
#include "mission.h"
#include "game.h"
#include "scripterror.h"

extern "C" const char DAT_0074a6b8[];   // SetConsoleText2
extern "C" const char DAT_0074a6c8[];   // SetConsoleTextCol2

extern "C" void __stdcall SetConsoleText2_481(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, const WCHAR *d,
                                              const WCHAR *e, const WCHAR *f, const WCHAR *g)
{
    if (a) {
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_482(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, const WCHAR *d,
                                              const WCHAR *e, const WCHAR *f, int g)
{
    if (a) {
        WCHAR g_text[12];
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_483(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, const WCHAR *d,
                                              const WCHAR *e, int f, const WCHAR *g)
{
    if (a) {
        WCHAR f_text[12];
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_484(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, const WCHAR *d,
                                              const WCHAR *e, int f, int g)
{
    if (a) {
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_485(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, const WCHAR *d, int e,
                                              const WCHAR *f, const WCHAR *g)
{
    if (a) {
        WCHAR e_text[12];
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e_text, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_486(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, const WCHAR *d, int e,
                                              const WCHAR *f, int g)
{
    if (a) {
        WCHAR e_text[12];
        WCHAR g_text[12];
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e_text, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_487(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, const WCHAR *d, int e,
                                              int f, const WCHAR *g)
{
    if (a) {
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e_text, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_488(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, const WCHAR *d, int e,
                                              int f, int g)
{
    if (a) {
        WCHAR e_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e_text, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_489(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, int d, const WCHAR *e,
                                              const WCHAR *f, const WCHAR *g)
{
    if (a) {
        WCHAR d_text[12];
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_490(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, int d, const WCHAR *e,
                                              const WCHAR *f, int g)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR g_text[12];
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_491(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, int d, const WCHAR *e,
                                              int f, const WCHAR *g)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR f_text[12];
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_492(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, int d, const WCHAR *e,
                                              int f, int g)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_493(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, int d, int e,
                                              const WCHAR *f, const WCHAR *g)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR e_text[12];
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e_text, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_494(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, int d, int e,
                                              const WCHAR *f, int g)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR g_text[12];
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e_text, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_495(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, int d, int e, int f,
                                              const WCHAR *g)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e_text, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_496(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, int d, int e, int f,
                                              int g)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e_text, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_497(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, const WCHAR *d, const WCHAR *e,
                                              const WCHAR *f, const WCHAR *g)
{
    if (a) {
        WCHAR c_text[12];
        LS_00736e3c(c, c_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_498(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, const WCHAR *d, const WCHAR *e,
                                              const WCHAR *f, int g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR g_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_499(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, const WCHAR *d, const WCHAR *e,
                                              int f, const WCHAR *g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR f_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_500(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, const WCHAR *d, const WCHAR *e,
                                              int f, int g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_501(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, const WCHAR *d, int e,
                                              const WCHAR *f, const WCHAR *g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR e_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e_text, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_502(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, const WCHAR *d, int e,
                                              const WCHAR *f, int g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR e_text[12];
        WCHAR g_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e_text, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_503(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, const WCHAR *d, int e, int f,
                                              const WCHAR *g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e_text, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_504(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, const WCHAR *d, int e, int f,
                                              int g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e_text, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_505(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, int d, const WCHAR *e,
                                              const WCHAR *f, const WCHAR *g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_506(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, int d, const WCHAR *e,
                                              const WCHAR *f, int g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR g_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_507(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, int d, const WCHAR *e, int f,
                                              const WCHAR *g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR f_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_508(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, int d, const WCHAR *e, int f,
                                              int g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_509(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, int d, int e, const WCHAR *f,
                                              const WCHAR *g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e_text, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_510(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, int d, int e, const WCHAR *f,
                                              int g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR g_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e_text, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_511(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, int d, int e, int f,
                                              const WCHAR *g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e_text, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_512(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, int d, int e, int f, int g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e_text, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_513(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, const WCHAR *d, const WCHAR *e,
                                              const WCHAR *f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        LS_00736e3c(b, b_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_514(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, const WCHAR *d, const WCHAR *e,
                                              const WCHAR *f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_515(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, const WCHAR *d, const WCHAR *e, int f,
                                              const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_516(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, const WCHAR *d, const WCHAR *e, int f,
                                              int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_517(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, const WCHAR *d, int e, const WCHAR *f,
                                              const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR e_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e_text, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_518(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, const WCHAR *d, int e, const WCHAR *f,
                                              int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR e_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e_text, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_519(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, const WCHAR *d, int e, int f,
                                              const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e_text, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_520(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, const WCHAR *d, int e, int f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e_text, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_521(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, int d, const WCHAR *e, const WCHAR *f,
                                              const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_522(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, int d, const WCHAR *e, const WCHAR *f,
                                              int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_523(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, int d, const WCHAR *e, int f,
                                              const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_524(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, int d, const WCHAR *e, int f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_525(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, int d, int e, const WCHAR *f,
                                              const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e_text, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_526(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, int d, int e, const WCHAR *f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e_text, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_527(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, int d, int e, int f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e_text, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_528(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, int d, int e, int f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e_text, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_529(Class_0073ac24 *mission, const char *a, int b, int c,
                                              const WCHAR *d, const WCHAR *e, const WCHAR *f,
                                              const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_530(Class_0073ac24 *mission, const char *a, int b, int c,
                                              const WCHAR *d, const WCHAR *e, const WCHAR *f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_531(Class_0073ac24 *mission, const char *a, int b, int c,
                                              const WCHAR *d, const WCHAR *e, int f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_532(Class_0073ac24 *mission, const char *a, int b, int c,
                                              const WCHAR *d, const WCHAR *e, int f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_533(Class_0073ac24 *mission, const char *a, int b, int c,
                                              const WCHAR *d, int e, const WCHAR *f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR e_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e_text, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_534(Class_0073ac24 *mission, const char *a, int b, int c,
                                              const WCHAR *d, int e, const WCHAR *f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR e_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e_text, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_535(Class_0073ac24 *mission, const char *a, int b, int c,
                                              const WCHAR *d, int e, int f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e_text, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_536(Class_0073ac24 *mission, const char *a, int b, int c,
                                              const WCHAR *d, int e, int f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e_text, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_537(Class_0073ac24 *mission, const char *a, int b, int c,
                                              int d, const WCHAR *e, const WCHAR *f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_538(Class_0073ac24 *mission, const char *a, int b, int c,
                                              int d, const WCHAR *e, const WCHAR *f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_539(Class_0073ac24 *mission, const char *a, int b, int c,
                                              int d, const WCHAR *e, int f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_540(Class_0073ac24 *mission, const char *a, int b, int c,
                                              int d, const WCHAR *e, int f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_541(Class_0073ac24 *mission, const char *a, int b, int c,
                                              int d, int e, const WCHAR *f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e_text, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_542(Class_0073ac24 *mission, const char *a, int b, int c,
                                              int d, int e, const WCHAR *f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e_text, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_543(Class_0073ac24 *mission, const char *a, int b, int c,
                                              int d, int e, int f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e_text, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_544(Class_0073ac24 *mission, const char *a, int b, int c,
                                              int d, int e, int f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e_text, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_545(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, const WCHAR *d,
                                              const WCHAR *e, const WCHAR *f)
{
    if (a) {
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_546(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, const WCHAR *d,
                                              const WCHAR *e, int f)
{
    if (a) {
        WCHAR f_text[12];
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_547(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, const WCHAR *d, int e,
                                              const WCHAR *f)
{
    if (a) {
        WCHAR e_text[12];
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e_text, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_548(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, const WCHAR *d, int e,
                                              int f)
{
    if (a) {
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e_text, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_549(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, int d, const WCHAR *e,
                                              const WCHAR *f)
{
    if (a) {
        WCHAR d_text[12];
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_550(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, int d, const WCHAR *e,
                                              int f)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR f_text[12];
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_551(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, int d, int e,
                                              const WCHAR *f)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR e_text[12];
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e_text, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_552(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, int d, int e, int f)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e_text, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_553(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, const WCHAR *d, const WCHAR *e,
                                              const WCHAR *f)
{
    if (a) {
        WCHAR c_text[12];
        LS_00736e3c(c, c_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_554(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, const WCHAR *d, const WCHAR *e,
                                              int f)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR f_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_555(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, const WCHAR *d, int e,
                                              const WCHAR *f)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR e_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e_text, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_556(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, const WCHAR *d, int e, int f)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e_text, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_557(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, int d, const WCHAR *e,
                                              const WCHAR *f)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_558(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, int d, const WCHAR *e, int f)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR f_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_559(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, int d, int e, const WCHAR *f)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e_text, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_560(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, int d, int e, int f)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e_text, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_561(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, const WCHAR *d, const WCHAR *e,
                                              const WCHAR *f)
{
    if (a) {
        WCHAR b_text[12];
        LS_00736e3c(b, b_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_562(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, const WCHAR *d, const WCHAR *e, int f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_563(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, const WCHAR *d, int e, const WCHAR *f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR e_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e_text, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_564(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, const WCHAR *d, int e, int f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e_text, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_565(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, int d, const WCHAR *e, const WCHAR *f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_566(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, int d, const WCHAR *e, int f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_567(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, int d, int e, const WCHAR *f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e_text, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_568(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, int d, int e, int f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e_text, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_569(Class_0073ac24 *mission, const char *a, int b, int c,
                                              const WCHAR *d, const WCHAR *e, const WCHAR *f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_570(Class_0073ac24 *mission, const char *a, int b, int c,
                                              const WCHAR *d, const WCHAR *e, int f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_571(Class_0073ac24 *mission, const char *a, int b, int c,
                                              const WCHAR *d, int e, const WCHAR *f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR e_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e_text, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_572(Class_0073ac24 *mission, const char *a, int b, int c,
                                              const WCHAR *d, int e, int f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e_text, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_573(Class_0073ac24 *mission, const char *a, int b, int c,
                                              int d, const WCHAR *e, const WCHAR *f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_574(Class_0073ac24 *mission, const char *a, int b, int c,
                                              int d, const WCHAR *e, int f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_575(Class_0073ac24 *mission, const char *a, int b, int c,
                                              int d, int e, const WCHAR *f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e_text, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_576(Class_0073ac24 *mission, const char *a, int b, int c,
                                              int d, int e, int f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e_text, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_577(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, const WCHAR *d,
                                              const WCHAR *e)
{
    if (a) {
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_578(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, const WCHAR *d, int e)
{
    if (a) {
        WCHAR e_text[12];
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_579(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, int d, const WCHAR *e)
{
    if (a) {
        WCHAR d_text[12];
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_580(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, int d, int e)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR e_text[12];
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_581(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, const WCHAR *d, const WCHAR *e)
{
    if (a) {
        WCHAR c_text[12];
        LS_00736e3c(c, c_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_582(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, const WCHAR *d, int e)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR e_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_583(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, int d, const WCHAR *e)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_584(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, int d, int e)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_585(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, const WCHAR *d, const WCHAR *e)
{
    if (a) {
        WCHAR b_text[12];
        LS_00736e3c(b, b_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_586(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, const WCHAR *d, int e)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR e_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_587(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, int d, const WCHAR *e)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_588(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, int d, int e)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_589(Class_0073ac24 *mission, const char *a, int b, int c,
                                              const WCHAR *d, const WCHAR *e)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_590(Class_0073ac24 *mission, const char *a, int b, int c,
                                              const WCHAR *d, int e)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR e_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_591(Class_0073ac24 *mission, const char *a, int b, int c,
                                              int d, const WCHAR *e)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_592(Class_0073ac24 *mission, const char *a, int b, int c,
                                              int d, int e)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_593(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, const WCHAR *d)
{
    if (a) {
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_594(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c, int d)
{
    if (a) {
        WCHAR d_text[12];
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_595(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, const WCHAR *d)
{
    if (a) {
        WCHAR c_text[12];
        LS_00736e3c(c, c_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_596(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c, int d)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_597(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, const WCHAR *d)
{
    if (a) {
        WCHAR b_text[12];
        LS_00736e3c(b, b_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_598(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c, int d)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_599(Class_0073ac24 *mission, const char *a, int b, int c,
                                              const WCHAR *d)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_600(Class_0073ac24 *mission, const char *a, int b, int c,
                                              int d)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_601(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, const WCHAR *c)
{
    if (a) {
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_602(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b, int c)
{
    if (a) {
        WCHAR c_text[12];
        LS_00736e3c(c, c_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_603(Class_0073ac24 *mission, const char *a, int b,
                                              const WCHAR *c)
{
    if (a) {
        WCHAR b_text[12];
        LS_00736e3c(b, b_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_604(Class_0073ac24 *mission, const char *a, int b, int c)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_605(Class_0073ac24 *mission, const char *a,
                                              const WCHAR *b)
{
    if (a) {
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_606(Class_0073ac24 *mission, const char *a, int b)
{
    if (a) {
        WCHAR b_text[12];
        LS_00736e3c(b, b_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e460(mission->field_4c, chars);
        else
            ReportScriptError_V(DAT_0074a6b8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1009(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  const WCHAR *d, const WCHAR *e, const WCHAR *f,
                                                  const WCHAR *g)
{
    if (a) {
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1010(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  const WCHAR *d, const WCHAR *e, const WCHAR *f,
                                                  int g)
{
    if (a) {
        WCHAR g_text[12];
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1011(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  const WCHAR *d, const WCHAR *e, int f,
                                                  const WCHAR *g)
{
    if (a) {
        WCHAR f_text[12];
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1012(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  const WCHAR *d, const WCHAR *e, int f, int g)
{
    if (a) {
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1013(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  const WCHAR *d, int e, const WCHAR *f,
                                                  const WCHAR *g)
{
    if (a) {
        WCHAR e_text[12];
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e_text, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1014(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  const WCHAR *d, int e, const WCHAR *f, int g)
{
    if (a) {
        WCHAR e_text[12];
        WCHAR g_text[12];
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e_text, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1015(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  const WCHAR *d, int e, int f, const WCHAR *g)
{
    if (a) {
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e_text, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1016(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  const WCHAR *d, int e, int f, int g)
{
    if (a) {
        WCHAR e_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e_text, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1017(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  int d, const WCHAR *e, const WCHAR *f,
                                                  const WCHAR *g)
{
    if (a) {
        WCHAR d_text[12];
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1018(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  int d, const WCHAR *e, const WCHAR *f, int g)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR g_text[12];
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1019(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  int d, const WCHAR *e, int f, const WCHAR *g)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR f_text[12];
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1020(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  int d, const WCHAR *e, int f, int g)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1021(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  int d, int e, const WCHAR *f, const WCHAR *g)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR e_text[12];
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e_text, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1022(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  int d, int e, const WCHAR *f, int g)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR g_text[12];
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e_text, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1023(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  int d, int e, int f, const WCHAR *g)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e_text, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1024(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  int d, int e, int f, int g)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e_text, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1025(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c,
                                                  const WCHAR *d, const WCHAR *e, const WCHAR *f,
                                                  const WCHAR *g)
{
    if (a) {
        WCHAR c_text[12];
        LS_00736e3c(c, c_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1026(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c,
                                                  const WCHAR *d, const WCHAR *e, const WCHAR *f,
                                                  int g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR g_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1027(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c,
                                                  const WCHAR *d, const WCHAR *e, int f,
                                                  const WCHAR *g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR f_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1028(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c,
                                                  const WCHAR *d, const WCHAR *e, int f, int g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1029(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c,
                                                  const WCHAR *d, int e, const WCHAR *f,
                                                  const WCHAR *g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR e_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e_text, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1030(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c,
                                                  const WCHAR *d, int e, const WCHAR *f, int g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR e_text[12];
        WCHAR g_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e_text, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1031(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c,
                                                  const WCHAR *d, int e, int f, const WCHAR *g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e_text, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1032(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c,
                                                  const WCHAR *d, int e, int f, int g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e_text, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1033(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c, int d,
                                                  const WCHAR *e, const WCHAR *f, const WCHAR *g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1034(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c, int d,
                                                  const WCHAR *e, const WCHAR *f, int g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR g_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1035(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c, int d,
                                                  const WCHAR *e, int f, const WCHAR *g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR f_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1036(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c, int d,
                                                  const WCHAR *e, int f, int g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1037(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c, int d,
                                                  int e, const WCHAR *f, const WCHAR *g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e_text, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1038(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c, int d,
                                                  int e, const WCHAR *f, int g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR g_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e_text, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1039(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c, int d,
                                                  int e, int f, const WCHAR *g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e_text, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1040(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c, int d,
                                                  int e, int f, int g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e_text, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1041(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c,
                                                  const WCHAR *d, const WCHAR *e, const WCHAR *f,
                                                  const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        LS_00736e3c(b, b_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1042(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c,
                                                  const WCHAR *d, const WCHAR *e, const WCHAR *f,
                                                  int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1043(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c,
                                                  const WCHAR *d, const WCHAR *e, int f,
                                                  const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1044(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c,
                                                  const WCHAR *d, const WCHAR *e, int f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1045(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c,
                                                  const WCHAR *d, int e, const WCHAR *f,
                                                  const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR e_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e_text, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1046(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c,
                                                  const WCHAR *d, int e, const WCHAR *f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR e_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e_text, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1047(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c,
                                                  const WCHAR *d, int e, int f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e_text, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1048(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c,
                                                  const WCHAR *d, int e, int f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e_text, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1049(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c, int d,
                                                  const WCHAR *e, const WCHAR *f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1050(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c, int d,
                                                  const WCHAR *e, const WCHAR *f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1051(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c, int d,
                                                  const WCHAR *e, int f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1052(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c, int d,
                                                  const WCHAR *e, int f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1053(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c, int d,
                                                  int e, const WCHAR *f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e_text, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1054(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c, int d,
                                                  int e, const WCHAR *f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e_text, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1055(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c, int d,
                                                  int e, int f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e_text, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1056(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c, int d,
                                                  int e, int f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e_text, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1057(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, const WCHAR *d,
                                                  const WCHAR *e, const WCHAR *f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1058(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, const WCHAR *d,
                                                  const WCHAR *e, const WCHAR *f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1059(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, const WCHAR *d,
                                                  const WCHAR *e, int f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1060(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, const WCHAR *d,
                                                  const WCHAR *e, int f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1061(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, const WCHAR *d,
                                                  int e, const WCHAR *f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR e_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e_text, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1062(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, const WCHAR *d,
                                                  int e, const WCHAR *f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR e_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e_text, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1063(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, const WCHAR *d,
                                                  int e, int f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e_text, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1064(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, const WCHAR *d,
                                                  int e, int f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e_text, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1065(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, int d,
                                                  const WCHAR *e, const WCHAR *f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1066(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, int d,
                                                  const WCHAR *e, const WCHAR *f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1067(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, int d,
                                                  const WCHAR *e, int f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1068(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, int d,
                                                  const WCHAR *e, int f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1069(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, int d, int e,
                                                  const WCHAR *f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e_text, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1070(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, int d, int e,
                                                  const WCHAR *f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e_text, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1071(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, int d, int e, int f,
                                                  const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e_text, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1072(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, int d, int e, int f,
                                                  int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e_text, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1073(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  const WCHAR *d, const WCHAR *e, const WCHAR *f)
{
    if (a) {
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1074(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  const WCHAR *d, const WCHAR *e, int f)
{
    if (a) {
        WCHAR f_text[12];
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1075(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  const WCHAR *d, int e, const WCHAR *f)
{
    if (a) {
        WCHAR e_text[12];
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e_text, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1076(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  const WCHAR *d, int e, int f)
{
    if (a) {
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e_text, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1077(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  int d, const WCHAR *e, const WCHAR *f)
{
    if (a) {
        WCHAR d_text[12];
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1078(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  int d, const WCHAR *e, int f)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR f_text[12];
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1079(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  int d, int e, const WCHAR *f)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR e_text[12];
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e_text, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1080(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  int d, int e, int f)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e_text, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1081(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c,
                                                  const WCHAR *d, const WCHAR *e, const WCHAR *f)
{
    if (a) {
        WCHAR c_text[12];
        LS_00736e3c(c, c_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1082(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c,
                                                  const WCHAR *d, const WCHAR *e, int f)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR f_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1083(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c,
                                                  const WCHAR *d, int e, const WCHAR *f)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR e_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e_text, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1084(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c,
                                                  const WCHAR *d, int e, int f)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e_text, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1085(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c, int d,
                                                  const WCHAR *e, const WCHAR *f)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1086(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c, int d,
                                                  const WCHAR *e, int f)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR f_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1087(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c, int d,
                                                  int e, const WCHAR *f)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e_text, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1088(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c, int d,
                                                  int e, int f)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e_text, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1089(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c,
                                                  const WCHAR *d, const WCHAR *e, const WCHAR *f)
{
    if (a) {
        WCHAR b_text[12];
        LS_00736e3c(b, b_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1090(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c,
                                                  const WCHAR *d, const WCHAR *e, int f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1091(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c,
                                                  const WCHAR *d, int e, const WCHAR *f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR e_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e_text, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1092(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c,
                                                  const WCHAR *d, int e, int f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e_text, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1093(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c, int d,
                                                  const WCHAR *e, const WCHAR *f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1094(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c, int d,
                                                  const WCHAR *e, int f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1095(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c, int d,
                                                  int e, const WCHAR *f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e_text, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1096(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c, int d,
                                                  int e, int f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e_text, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1097(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, const WCHAR *d,
                                                  const WCHAR *e, const WCHAR *f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1098(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, const WCHAR *d,
                                                  const WCHAR *e, int f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1099(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, const WCHAR *d,
                                                  int e, const WCHAR *f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR e_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e_text, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1100(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, const WCHAR *d,
                                                  int e, int f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e_text, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1101(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, int d,
                                                  const WCHAR *e, const WCHAR *f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1102(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, int d,
                                                  const WCHAR *e, int f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1103(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, int d, int e,
                                                  const WCHAR *f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e_text, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1104(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, int d, int e, int f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e_text, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1105(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  const WCHAR *d, const WCHAR *e)
{
    if (a) {
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1106(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  const WCHAR *d, int e)
{
    if (a) {
        WCHAR e_text[12];
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1107(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  int d, const WCHAR *e)
{
    if (a) {
        WCHAR d_text[12];
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1108(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  int d, int e)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR e_text[12];
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1109(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c,
                                                  const WCHAR *d, const WCHAR *e)
{
    if (a) {
        WCHAR c_text[12];
        LS_00736e3c(c, c_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1110(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c,
                                                  const WCHAR *d, int e)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR e_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1111(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c, int d,
                                                  const WCHAR *e)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1112(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c, int d,
                                                  int e)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, e_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1113(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c,
                                                  const WCHAR *d, const WCHAR *e)
{
    if (a) {
        WCHAR b_text[12];
        LS_00736e3c(b, b_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1114(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c,
                                                  const WCHAR *d, int e)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR e_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1115(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c, int d,
                                                  const WCHAR *e)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1116(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c, int d,
                                                  int e)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, e_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1117(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, const WCHAR *d,
                                                  const WCHAR *e)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1118(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, const WCHAR *d,
                                                  int e)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR e_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, e_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1119(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, int d,
                                                  const WCHAR *e)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1120(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, int d, int e)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, e_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1121(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  const WCHAR *d)
{
    if (a) {
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1122(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c,
                                                  int d)
{
    if (a) {
        WCHAR d_text[12];
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1123(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c,
                                                  const WCHAR *d)
{
    if (a) {
        WCHAR c_text[12];
        LS_00736e3c(c, c_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1124(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c, int d)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1125(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c,
                                                  const WCHAR *d)
{
    if (a) {
        WCHAR b_text[12];
        LS_00736e3c(b, b_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1126(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c, int d)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1127(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, const WCHAR *d)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1128(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c, int d)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, d_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1129(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, const WCHAR *c)
{
    if (a) {
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1130(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b, int c)
{
    if (a) {
        WCHAR c_text[12];
        LS_00736e3c(c, c_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1131(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, const WCHAR *c)
{
    if (a) {
        WCHAR b_text[12];
        LS_00736e3c(b, b_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1132(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b, int c)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        LS_00736e3c(b, b_text, 10);
        LS_00736e3c(c, c_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1133(Class_0073ac24 *mission, int colour,
                                                  const char *a, const WCHAR *b)
{
    if (a) {
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1134(Class_0073ac24 *mission, int colour,
                                                  const char *a, int b)
{
    if (a) {
        WCHAR b_text[12];
        LS_00736e3c(b, b_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission)
            DAT_00767a68->FUN_0048e840(mission->field_4c, colour, chars);
        else
            ReportScriptError_V(DAT_0074a6c8, 0);
        text.release();
    }
}
