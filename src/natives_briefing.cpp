// The AddBriefing overloads that format their text (docs/HOOK.md, "The
// views"): the format and up to six more arguments, UTF-16 strings as they are and
// integers in decimal (0x736e3c), to 0x6fead0; then the text added to the
// mission's briefings, as AddBriefing_733 adds one. Written by a script from
// the natives' bindings.
#include <windows.h>
#include "mission.h"
#include "view.h"
#include "scripterror.h"

extern "C" const char DAT_0074a6ac[];   // AddBriefing
extern "C" void __stdcall FUN_006242c0(const char *text);

// The level the current view's camera looks at, or 0 without a view, by the
// functions out of line
static __forceinline Class_0073a940 *viewed_level()
{
    if (FUN_00403080(-1))
        return DAT_00767aac[DAT_009dc7e0.field_4[FUN_00403080(-1)->FUN_004030c0(-1)->field_8]
                                .field_88];
    return 0;
}

// UTF-16 text in a report: as bytes, a string of them handed over
static __forceinline void report_text(Class_0073ac24 *mission, const WCHAR *chars)
{
    LSType_00715ff0 wide;
    wide.make(chars);
    Type_006fe590 bytes;
    wide.LS_00717cd0(&bytes);
    Type_006fe590 shown;
    shown.copy(&bytes);
    ReportScriptError_S(DAT_0074a6ac, mission, shown.chars());
    shown.field_0->less();
    if (shown.field_0->unused())
        FUN_0071e2bc(shown.field_0);
    bytes.destroy();
    wide.release();
}

extern "C" void __stdcall AddBriefing_607(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d, const WCHAR *e,
                                          const WCHAR *f, const WCHAR *g)
{
    if (a) {
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_608(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d, const WCHAR *e,
                                          const WCHAR *f, int g)
{
    if (a) {
        WCHAR g_text[12];
        LS_00736e3c(g, g_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_609(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d, const WCHAR *e, int f,
                                          const WCHAR *g)
{
    if (a) {
        WCHAR f_text[12];
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_610(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d, const WCHAR *e, int f,
                                          int g)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_611(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d, int e, const WCHAR *f,
                                          const WCHAR *g)
{
    if (a) {
        WCHAR e_text[12];
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e_text, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_612(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d, int e, const WCHAR *f,
                                          int g)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_613(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d, int e, int f,
                                          const WCHAR *g)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_614(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d, int e, int f, int g)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_615(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d, const WCHAR *e, const WCHAR *f,
                                          const WCHAR *g)
{
    if (a) {
        WCHAR d_text[12];
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_616(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d, const WCHAR *e, const WCHAR *f,
                                          int g)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_617(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d, const WCHAR *e, int f,
                                          const WCHAR *g)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_618(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d, const WCHAR *e, int f, int g)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_619(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d, int e, const WCHAR *f,
                                          const WCHAR *g)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_620(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d, int e, const WCHAR *f, int g)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_621(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d, int e, int f, const WCHAR *g)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_622(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d, int e, int f, int g)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_623(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d, const WCHAR *e, const WCHAR *f,
                                          const WCHAR *g)
{
    if (a) {
        WCHAR c_text[12];
        LS_00736e3c(c, c_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e, f, g, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_624(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d, const WCHAR *e, const WCHAR *f,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_625(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d, const WCHAR *e, int f,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_626(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d, const WCHAR *e, int f, int g)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_627(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d, int e, const WCHAR *f,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_628(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d, int e, const WCHAR *f, int g)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_629(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d, int e, int f, const WCHAR *g)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_630(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d, int e, int f, int g)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_631(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, int d, const WCHAR *e, const WCHAR *f,
                                          const WCHAR *g)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_632(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, int d, const WCHAR *e, const WCHAR *f, int g)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_633(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, int d, const WCHAR *e, int f, const WCHAR *g)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_634(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, int d, const WCHAR *e, int f, int g)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_635(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, int d, int e, const WCHAR *f, const WCHAR *g)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_636(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, int d, int e, const WCHAR *f, int g)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_637(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, int d, int e, int f, const WCHAR *g)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_638(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, int d, int e, int f, int g)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_639(Class_0073ac24 *mission, const char *a, int b,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_640(Class_0073ac24 *mission, const char *a, int b,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_641(Class_0073ac24 *mission, const char *a, int b,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_642(Class_0073ac24 *mission, const char *a, int b,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_643(Class_0073ac24 *mission, const char *a, int b,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_644(Class_0073ac24 *mission, const char *a, int b,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_645(Class_0073ac24 *mission, const char *a, int b,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_646(Class_0073ac24 *mission, const char *a, int b,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_647(Class_0073ac24 *mission, const char *a, int b,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_648(Class_0073ac24 *mission, const char *a, int b,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_649(Class_0073ac24 *mission, const char *a, int b,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_650(Class_0073ac24 *mission, const char *a, int b,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_651(Class_0073ac24 *mission, const char *a, int b,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_652(Class_0073ac24 *mission, const char *a, int b,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_653(Class_0073ac24 *mission, const char *a, int b,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_654(Class_0073ac24 *mission, const char *a, int b,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_655(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_656(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_657(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_658(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_659(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_660(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_661(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_662(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_663(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_664(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_665(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_666(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_667(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_668(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_669(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_670(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_671(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d, const WCHAR *e,
                                          const WCHAR *f)
{
    if (a) {
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_672(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d, const WCHAR *e, int f)
{
    if (a) {
        WCHAR f_text[12];
        LS_00736e3c(f, f_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e, f_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_673(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d, int e, const WCHAR *f)
{
    if (a) {
        WCHAR e_text[12];
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e_text, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_674(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d, int e, int f)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_675(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d, const WCHAR *e, const WCHAR *f)
{
    if (a) {
        WCHAR d_text[12];
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_676(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d, const WCHAR *e, int f)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_677(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d, int e, const WCHAR *f)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_678(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d, int e, int f)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_679(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d, const WCHAR *e, const WCHAR *f)
{
    if (a) {
        WCHAR c_text[12];
        LS_00736e3c(c, c_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e, f, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_680(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d, const WCHAR *e, int f)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_681(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d, int e, const WCHAR *f)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_682(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d, int e, int f)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_683(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, int d, const WCHAR *e, const WCHAR *f)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_684(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, int d, const WCHAR *e, int f)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_685(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, int d, int e, const WCHAR *f)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_686(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, int d, int e, int f)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_687(Class_0073ac24 *mission, const char *a, int b,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_688(Class_0073ac24 *mission, const char *a, int b,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_689(Class_0073ac24 *mission, const char *a, int b,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_690(Class_0073ac24 *mission, const char *a, int b,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_691(Class_0073ac24 *mission, const char *a, int b,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_692(Class_0073ac24 *mission, const char *a, int b,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_693(Class_0073ac24 *mission, const char *a, int b,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_694(Class_0073ac24 *mission, const char *a, int b,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_695(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_696(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_697(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_698(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_699(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_700(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_701(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_702(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_703(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d, const WCHAR *e)
{
    if (a) {
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_704(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d, int e)
{
    if (a) {
        WCHAR e_text[12];
        LS_00736e3c(e, e_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, e_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_705(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d, const WCHAR *e)
{
    if (a) {
        WCHAR d_text[12];
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, e, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_706(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d, int e)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_707(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d, const WCHAR *e)
{
    if (a) {
        WCHAR c_text[12];
        LS_00736e3c(c, c_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, e, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_708(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d, int e)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_709(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, int d, const WCHAR *e)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_710(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, int d, int e)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_711(Class_0073ac24 *mission, const char *a, int b,
                                          const WCHAR *c, const WCHAR *d, const WCHAR *e)
{
    if (a) {
        WCHAR b_text[12];
        LS_00736e3c(b, b_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, e, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_712(Class_0073ac24 *mission, const char *a, int b,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_713(Class_0073ac24 *mission, const char *a, int b,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_714(Class_0073ac24 *mission, const char *a, int b,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_715(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_716(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_717(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_718(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_719(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d)
{
    if (a) {
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_720(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d)
{
    if (a) {
        WCHAR d_text[12];
        LS_00736e3c(d, d_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, d_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_721(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d)
{
    if (a) {
        WCHAR c_text[12];
        LS_00736e3c(c, c_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, d, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_722(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c, int d)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_723(Class_0073ac24 *mission, const char *a, int b,
                                          const WCHAR *c, const WCHAR *d)
{
    if (a) {
        WCHAR b_text[12];
        LS_00736e3c(b, b_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, d, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_724(Class_0073ac24 *mission, const char *a, int b,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_725(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_726(Class_0073ac24 *mission, const char *a, int b, int c,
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_727(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c)
{
    if (a) {
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_728(Class_0073ac24 *mission, const char *a, const WCHAR *b,
                                          int c)
{
    if (a) {
        WCHAR c_text[12];
        LS_00736e3c(c, c_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, c_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_729(Class_0073ac24 *mission, const char *a, int b,
                                          const WCHAR *c)
{
    if (a) {
        WCHAR b_text[12];
        LS_00736e3c(b, b_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, c, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_730(Class_0073ac24 *mission, const char *a, int b, int c)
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
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_731(Class_0073ac24 *mission, const char *a, const WCHAR *b)
{
    if (a) {
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_732(Class_0073ac24 *mission, const char *a, int b)
{
    if (a) {
        WCHAR b_text[12];
        LS_00736e3c(b, b_text, 10);
        LSType_00715ff0 text;
        text.init();
        FUN_006fead0(&text, a, b_text, LAST_TEXT);
        const WCHAR *chars = text.field_0->field_c;
        if (mission && chars) {
            LSClass_00751158 *briefings = &mission->field_64;
            int count = briefings->field_8;
            briefings->FUN_004095a0(count + 1, -1, 1);
            briefings->field_4[count].assign(chars);
            Class_0073a940 *viewed = viewed_level();
            Class_0073a940 *level = mission->field_4c;
            if (viewed != level && FUN_00403080(-1))
                FUN_00654380(level, FUN_00403080(-1), 0);
            FUN_006242c0(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}
