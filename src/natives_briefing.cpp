// The AddBriefing overloads that format their text (docs/HOOK.md, "The
// views"): the format and up to six more arguments, UTF-16 strings as they are and
// integers in decimal (int_to_text), to 0x6fead0; then the text added to the
// mission's briefings, as AddBriefing_733 adds one. Written by a script from
// the natives' bindings.
#include <windows.h>
#include "mission.h"
#include "view.h"
#include "scripterror.h"

extern "C" const char g_add_briefing_name[];  // AddBriefing
extern "C" void __stdcall open_briefing(const char *text);

// The level the current view's camera looks at, or 0 without a view, by the
// functions out of line
static __forceinline Level *viewed_level()
{
    if (get_view(-1))
        return g_levels[g_camera_records.elements[get_view(-1)->get_camera(-1)->record_index]
                                .level_index];
    return 0;
}

// UTF-16 text in a report: as bytes, a string of them handed over
static __forceinline void report_text(Mission *mission, const WCHAR *chars)
{
    WideText wide;
    wide.make(chars);
    ByteText bytes;
    wide.to_bytes(&bytes);
    ByteText shown;
    shown.copy(&bytes);
    ReportScriptError_S(g_add_briefing_name, mission, shown.chars());
    shown.buffer->less();
    if (shown.buffer->unused())
        deallocate(shown.buffer);
    bytes.destroy();
    wide.release();
}

extern "C" void __stdcall AddBriefing_607(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d, const WCHAR *e,
                                          const WCHAR *f, const WCHAR *g)
{
    if (a) {
        WideText text;
        text.init();
        translate(&text, a, b, c, d, e, f, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_608(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d, const WCHAR *e,
                                          const WCHAR *f, int g)
{
    if (a) {
        WCHAR g_text[12];
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c, d, e, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_609(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d, const WCHAR *e, int f,
                                          const WCHAR *g)
{
    if (a) {
        WCHAR f_text[12];
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c, d, e, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_610(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d, const WCHAR *e, int f,
                                          int g)
{
    if (a) {
        WCHAR f_text[12];
        WCHAR g_text[12];
        int_to_text(f, f_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c, d, e, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_611(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d, int e, const WCHAR *f,
                                          const WCHAR *g)
{
    if (a) {
        WCHAR e_text[12];
        int_to_text(e, e_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c, d, e_text, f, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_612(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d, int e, const WCHAR *f,
                                          int g)
{
    if (a) {
        WCHAR e_text[12];
        WCHAR g_text[12];
        int_to_text(e, e_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c, d, e_text, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_613(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d, int e, int f,
                                          const WCHAR *g)
{
    if (a) {
        WCHAR e_text[12];
        WCHAR f_text[12];
        int_to_text(e, e_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c, d, e_text, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_614(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d, int e, int f, int g)
{
    if (a) {
        WCHAR e_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        int_to_text(e, e_text, 10);
        int_to_text(f, f_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c, d, e_text, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_615(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d, const WCHAR *e, const WCHAR *f,
                                          const WCHAR *g)
{
    if (a) {
        WCHAR d_text[12];
        int_to_text(d, d_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c, d_text, e, f, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_616(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d, const WCHAR *e, const WCHAR *f,
                                          int g)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR g_text[12];
        int_to_text(d, d_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c, d_text, e, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_617(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d, const WCHAR *e, int f,
                                          const WCHAR *g)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR f_text[12];
        int_to_text(d, d_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c, d_text, e, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_618(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d, const WCHAR *e, int f, int g)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        int_to_text(d, d_text, 10);
        int_to_text(f, f_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c, d_text, e, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_619(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d, int e, const WCHAR *f,
                                          const WCHAR *g)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR e_text[12];
        int_to_text(d, d_text, 10);
        int_to_text(e, e_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c, d_text, e_text, f, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_620(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d, int e, const WCHAR *f, int g)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR g_text[12];
        int_to_text(d, d_text, 10);
        int_to_text(e, e_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c, d_text, e_text, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_621(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d, int e, int f, const WCHAR *g)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        int_to_text(d, d_text, 10);
        int_to_text(e, e_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c, d_text, e_text, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_622(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d, int e, int f, int g)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        int_to_text(d, d_text, 10);
        int_to_text(e, e_text, 10);
        int_to_text(f, f_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c, d_text, e_text, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_623(Mission *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d, const WCHAR *e, const WCHAR *f,
                                          const WCHAR *g)
{
    if (a) {
        WCHAR c_text[12];
        int_to_text(c, c_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d, e, f, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_624(Mission *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d, const WCHAR *e, const WCHAR *f,
                                          int g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR g_text[12];
        int_to_text(c, c_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d, e, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_625(Mission *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d, const WCHAR *e, int f,
                                          const WCHAR *g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR f_text[12];
        int_to_text(c, c_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d, e, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_626(Mission *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d, const WCHAR *e, int f, int g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        int_to_text(c, c_text, 10);
        int_to_text(f, f_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d, e, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_627(Mission *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d, int e, const WCHAR *f,
                                          const WCHAR *g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR e_text[12];
        int_to_text(c, c_text, 10);
        int_to_text(e, e_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d, e_text, f, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_628(Mission *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d, int e, const WCHAR *f, int g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR e_text[12];
        WCHAR g_text[12];
        int_to_text(c, c_text, 10);
        int_to_text(e, e_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d, e_text, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_629(Mission *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d, int e, int f, const WCHAR *g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        int_to_text(c, c_text, 10);
        int_to_text(e, e_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d, e_text, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_630(Mission *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d, int e, int f, int g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        int_to_text(c, c_text, 10);
        int_to_text(e, e_text, 10);
        int_to_text(f, f_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d, e_text, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_631(Mission *mission, const char *a, const WCHAR *b,
                                          int c, int d, const WCHAR *e, const WCHAR *f,
                                          const WCHAR *g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d_text, e, f, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_632(Mission *mission, const char *a, const WCHAR *b,
                                          int c, int d, const WCHAR *e, const WCHAR *f, int g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR g_text[12];
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d_text, e, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_633(Mission *mission, const char *a, const WCHAR *b,
                                          int c, int d, const WCHAR *e, int f, const WCHAR *g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR f_text[12];
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d_text, e, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_634(Mission *mission, const char *a, const WCHAR *b,
                                          int c, int d, const WCHAR *e, int f, int g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(f, f_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d_text, e, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_635(Mission *mission, const char *a, const WCHAR *b,
                                          int c, int d, int e, const WCHAR *f, const WCHAR *g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(e, e_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d_text, e_text, f, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_636(Mission *mission, const char *a, const WCHAR *b,
                                          int c, int d, int e, const WCHAR *f, int g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR g_text[12];
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(e, e_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d_text, e_text, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_637(Mission *mission, const char *a, const WCHAR *b,
                                          int c, int d, int e, int f, const WCHAR *g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(e, e_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d_text, e_text, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_638(Mission *mission, const char *a, const WCHAR *b,
                                          int c, int d, int e, int f, int g)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(e, e_text, 10);
        int_to_text(f, f_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d_text, e_text, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_639(Mission *mission, const char *a, int b,
                                          const WCHAR *c, const WCHAR *d, const WCHAR *e,
                                          const WCHAR *f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        int_to_text(b, b_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d, e, f, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_640(Mission *mission, const char *a, int b,
                                          const WCHAR *c, const WCHAR *d, const WCHAR *e,
                                          const WCHAR *f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR g_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d, e, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_641(Mission *mission, const char *a, int b,
                                          const WCHAR *c, const WCHAR *d, const WCHAR *e, int f,
                                          const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR f_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d, e, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_642(Mission *mission, const char *a, int b,
                                          const WCHAR *c, const WCHAR *d, const WCHAR *e, int f,
                                          int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(f, f_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d, e, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_643(Mission *mission, const char *a, int b,
                                          const WCHAR *c, const WCHAR *d, int e, const WCHAR *f,
                                          const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR e_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(e, e_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d, e_text, f, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_644(Mission *mission, const char *a, int b,
                                          const WCHAR *c, const WCHAR *d, int e, const WCHAR *f,
                                          int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR e_text[12];
        WCHAR g_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(e, e_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d, e_text, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_645(Mission *mission, const char *a, int b,
                                          const WCHAR *c, const WCHAR *d, int e, int f,
                                          const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(e, e_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d, e_text, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_646(Mission *mission, const char *a, int b,
                                          const WCHAR *c, const WCHAR *d, int e, int f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(e, e_text, 10);
        int_to_text(f, f_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d, e_text, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_647(Mission *mission, const char *a, int b,
                                          const WCHAR *c, int d, const WCHAR *e, const WCHAR *f,
                                          const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(d, d_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d_text, e, f, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_648(Mission *mission, const char *a, int b,
                                          const WCHAR *c, int d, const WCHAR *e, const WCHAR *f,
                                          int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR g_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d_text, e, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_649(Mission *mission, const char *a, int b,
                                          const WCHAR *c, int d, const WCHAR *e, int f,
                                          const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR f_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d_text, e, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_650(Mission *mission, const char *a, int b,
                                          const WCHAR *c, int d, const WCHAR *e, int f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(f, f_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d_text, e, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_651(Mission *mission, const char *a, int b,
                                          const WCHAR *c, int d, int e, const WCHAR *f,
                                          const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(e, e_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d_text, e_text, f, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_652(Mission *mission, const char *a, int b,
                                          const WCHAR *c, int d, int e, const WCHAR *f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR g_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(e, e_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d_text, e_text, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_653(Mission *mission, const char *a, int b,
                                          const WCHAR *c, int d, int e, int f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(e, e_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d_text, e_text, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_654(Mission *mission, const char *a, int b,
                                          const WCHAR *c, int d, int e, int f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(e, e_text, 10);
        int_to_text(f, f_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d_text, e_text, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_655(Mission *mission, const char *a, int b, int c,
                                          const WCHAR *d, const WCHAR *e, const WCHAR *f,
                                          const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d, e, f, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_656(Mission *mission, const char *a, int b, int c,
                                          const WCHAR *d, const WCHAR *e, const WCHAR *f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR g_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d, e, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_657(Mission *mission, const char *a, int b, int c,
                                          const WCHAR *d, const WCHAR *e, int f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR f_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d, e, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_658(Mission *mission, const char *a, int b, int c,
                                          const WCHAR *d, const WCHAR *e, int f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        int_to_text(f, f_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d, e, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_659(Mission *mission, const char *a, int b, int c,
                                          const WCHAR *d, int e, const WCHAR *f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR e_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        int_to_text(e, e_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d, e_text, f, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_660(Mission *mission, const char *a, int b, int c,
                                          const WCHAR *d, int e, const WCHAR *f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR e_text[12];
        WCHAR g_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        int_to_text(e, e_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d, e_text, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_661(Mission *mission, const char *a, int b, int c,
                                          const WCHAR *d, int e, int f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        int_to_text(e, e_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d, e_text, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_662(Mission *mission, const char *a, int b, int c,
                                          const WCHAR *d, int e, int f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        int_to_text(e, e_text, 10);
        int_to_text(f, f_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d, e_text, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_663(Mission *mission, const char *a, int b, int c,
                                          int d, const WCHAR *e, const WCHAR *f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d_text, e, f, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_664(Mission *mission, const char *a, int b, int c,
                                          int d, const WCHAR *e, const WCHAR *f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR g_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d_text, e, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_665(Mission *mission, const char *a, int b, int c,
                                          int d, const WCHAR *e, int f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR f_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d_text, e, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_666(Mission *mission, const char *a, int b, int c,
                                          int d, const WCHAR *e, int f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(f, f_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d_text, e, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_667(Mission *mission, const char *a, int b, int c,
                                          int d, int e, const WCHAR *f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(e, e_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d_text, e_text, f, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_668(Mission *mission, const char *a, int b, int c,
                                          int d, int e, const WCHAR *f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR g_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(e, e_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d_text, e_text, f, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_669(Mission *mission, const char *a, int b, int c,
                                          int d, int e, int f, const WCHAR *g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(e, e_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d_text, e_text, f_text, g, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_670(Mission *mission, const char *a, int b, int c,
                                          int d, int e, int f, int g)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        WCHAR g_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(e, e_text, 10);
        int_to_text(f, f_text, 10);
        int_to_text(g, g_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d_text, e_text, f_text, g_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_671(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d, const WCHAR *e,
                                          const WCHAR *f)
{
    if (a) {
        WideText text;
        text.init();
        translate(&text, a, b, c, d, e, f, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_672(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d, const WCHAR *e, int f)
{
    if (a) {
        WCHAR f_text[12];
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c, d, e, f_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_673(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d, int e, const WCHAR *f)
{
    if (a) {
        WCHAR e_text[12];
        int_to_text(e, e_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c, d, e_text, f, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_674(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d, int e, int f)
{
    if (a) {
        WCHAR e_text[12];
        WCHAR f_text[12];
        int_to_text(e, e_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c, d, e_text, f_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_675(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d, const WCHAR *e, const WCHAR *f)
{
    if (a) {
        WCHAR d_text[12];
        int_to_text(d, d_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c, d_text, e, f, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_676(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d, const WCHAR *e, int f)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR f_text[12];
        int_to_text(d, d_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c, d_text, e, f_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_677(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d, int e, const WCHAR *f)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR e_text[12];
        int_to_text(d, d_text, 10);
        int_to_text(e, e_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c, d_text, e_text, f, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_678(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d, int e, int f)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        int_to_text(d, d_text, 10);
        int_to_text(e, e_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c, d_text, e_text, f_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_679(Mission *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d, const WCHAR *e, const WCHAR *f)
{
    if (a) {
        WCHAR c_text[12];
        int_to_text(c, c_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d, e, f, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_680(Mission *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d, const WCHAR *e, int f)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR f_text[12];
        int_to_text(c, c_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d, e, f_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_681(Mission *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d, int e, const WCHAR *f)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR e_text[12];
        int_to_text(c, c_text, 10);
        int_to_text(e, e_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d, e_text, f, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_682(Mission *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d, int e, int f)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        int_to_text(c, c_text, 10);
        int_to_text(e, e_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d, e_text, f_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_683(Mission *mission, const char *a, const WCHAR *b,
                                          int c, int d, const WCHAR *e, const WCHAR *f)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d_text, e, f, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_684(Mission *mission, const char *a, const WCHAR *b,
                                          int c, int d, const WCHAR *e, int f)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR f_text[12];
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d_text, e, f_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_685(Mission *mission, const char *a, const WCHAR *b,
                                          int c, int d, int e, const WCHAR *f)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(e, e_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d_text, e_text, f, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_686(Mission *mission, const char *a, const WCHAR *b,
                                          int c, int d, int e, int f)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(e, e_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d_text, e_text, f_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_687(Mission *mission, const char *a, int b,
                                          const WCHAR *c, const WCHAR *d, const WCHAR *e,
                                          const WCHAR *f)
{
    if (a) {
        WCHAR b_text[12];
        int_to_text(b, b_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d, e, f, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_688(Mission *mission, const char *a, int b,
                                          const WCHAR *c, const WCHAR *d, const WCHAR *e, int f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR f_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d, e, f_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_689(Mission *mission, const char *a, int b,
                                          const WCHAR *c, const WCHAR *d, int e, const WCHAR *f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR e_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(e, e_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d, e_text, f, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_690(Mission *mission, const char *a, int b,
                                          const WCHAR *c, const WCHAR *d, int e, int f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(e, e_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d, e_text, f_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_691(Mission *mission, const char *a, int b,
                                          const WCHAR *c, int d, const WCHAR *e, const WCHAR *f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(d, d_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d_text, e, f, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_692(Mission *mission, const char *a, int b,
                                          const WCHAR *c, int d, const WCHAR *e, int f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR f_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d_text, e, f_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_693(Mission *mission, const char *a, int b,
                                          const WCHAR *c, int d, int e, const WCHAR *f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(e, e_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d_text, e_text, f, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_694(Mission *mission, const char *a, int b,
                                          const WCHAR *c, int d, int e, int f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(e, e_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d_text, e_text, f_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_695(Mission *mission, const char *a, int b, int c,
                                          const WCHAR *d, const WCHAR *e, const WCHAR *f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d, e, f, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_696(Mission *mission, const char *a, int b, int c,
                                          const WCHAR *d, const WCHAR *e, int f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR f_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d, e, f_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_697(Mission *mission, const char *a, int b, int c,
                                          const WCHAR *d, int e, const WCHAR *f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR e_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        int_to_text(e, e_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d, e_text, f, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_698(Mission *mission, const char *a, int b, int c,
                                          const WCHAR *d, int e, int f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        int_to_text(e, e_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d, e_text, f_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_699(Mission *mission, const char *a, int b, int c,
                                          int d, const WCHAR *e, const WCHAR *f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d_text, e, f, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_700(Mission *mission, const char *a, int b, int c,
                                          int d, const WCHAR *e, int f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR f_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d_text, e, f_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_701(Mission *mission, const char *a, int b, int c,
                                          int d, int e, const WCHAR *f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(e, e_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d_text, e_text, f, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_702(Mission *mission, const char *a, int b, int c,
                                          int d, int e, int f)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        WCHAR f_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(e, e_text, 10);
        int_to_text(f, f_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d_text, e_text, f_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_703(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d, const WCHAR *e)
{
    if (a) {
        WideText text;
        text.init();
        translate(&text, a, b, c, d, e, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_704(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d, int e)
{
    if (a) {
        WCHAR e_text[12];
        int_to_text(e, e_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c, d, e_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_705(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d, const WCHAR *e)
{
    if (a) {
        WCHAR d_text[12];
        int_to_text(d, d_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c, d_text, e, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_706(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d, int e)
{
    if (a) {
        WCHAR d_text[12];
        WCHAR e_text[12];
        int_to_text(d, d_text, 10);
        int_to_text(e, e_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c, d_text, e_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_707(Mission *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d, const WCHAR *e)
{
    if (a) {
        WCHAR c_text[12];
        int_to_text(c, c_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d, e, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_708(Mission *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d, int e)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR e_text[12];
        int_to_text(c, c_text, 10);
        int_to_text(e, e_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d, e_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_709(Mission *mission, const char *a, const WCHAR *b,
                                          int c, int d, const WCHAR *e)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d_text, e, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_710(Mission *mission, const char *a, const WCHAR *b,
                                          int c, int d, int e)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(e, e_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d_text, e_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_711(Mission *mission, const char *a, int b,
                                          const WCHAR *c, const WCHAR *d, const WCHAR *e)
{
    if (a) {
        WCHAR b_text[12];
        int_to_text(b, b_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d, e, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_712(Mission *mission, const char *a, int b,
                                          const WCHAR *c, const WCHAR *d, int e)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR e_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(e, e_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d, e_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_713(Mission *mission, const char *a, int b,
                                          const WCHAR *c, int d, const WCHAR *e)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(d, d_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d_text, e, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_714(Mission *mission, const char *a, int b,
                                          const WCHAR *c, int d, int e)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(e, e_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d_text, e_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_715(Mission *mission, const char *a, int b, int c,
                                          const WCHAR *d, const WCHAR *e)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d, e, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_716(Mission *mission, const char *a, int b, int c,
                                          const WCHAR *d, int e)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR e_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        int_to_text(e, e_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d, e_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_717(Mission *mission, const char *a, int b, int c,
                                          int d, const WCHAR *e)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d_text, e, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_718(Mission *mission, const char *a, int b, int c,
                                          int d, int e)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        WCHAR e_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        int_to_text(e, e_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d_text, e_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_719(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, const WCHAR *d)
{
    if (a) {
        WideText text;
        text.init();
        translate(&text, a, b, c, d, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_720(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c, int d)
{
    if (a) {
        WCHAR d_text[12];
        int_to_text(d, d_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c, d_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_721(Mission *mission, const char *a, const WCHAR *b,
                                          int c, const WCHAR *d)
{
    if (a) {
        WCHAR c_text[12];
        int_to_text(c, c_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_722(Mission *mission, const char *a, const WCHAR *b,
                                          int c, int d)
{
    if (a) {
        WCHAR c_text[12];
        WCHAR d_text[12];
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, d_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_723(Mission *mission, const char *a, int b,
                                          const WCHAR *c, const WCHAR *d)
{
    if (a) {
        WCHAR b_text[12];
        int_to_text(b, b_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_724(Mission *mission, const char *a, int b,
                                          const WCHAR *c, int d)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR d_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(d, d_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, d_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_725(Mission *mission, const char *a, int b, int c,
                                          const WCHAR *d)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_726(Mission *mission, const char *a, int b, int c,
                                          int d)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        WCHAR d_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        int_to_text(d, d_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, d_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_727(Mission *mission, const char *a, const WCHAR *b,
                                          const WCHAR *c)
{
    if (a) {
        WideText text;
        text.init();
        translate(&text, a, b, c, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_728(Mission *mission, const char *a, const WCHAR *b,
                                          int c)
{
    if (a) {
        WCHAR c_text[12];
        int_to_text(c, c_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b, c_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_729(Mission *mission, const char *a, int b,
                                          const WCHAR *c)
{
    if (a) {
        WCHAR b_text[12];
        int_to_text(b, b_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_730(Mission *mission, const char *a, int b, int c)
{
    if (a) {
        WCHAR b_text[12];
        WCHAR c_text[12];
        int_to_text(b, b_text, 10);
        int_to_text(c, c_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, c_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_731(Mission *mission, const char *a, const WCHAR *b)
{
    if (a) {
        WideText text;
        text.init();
        translate(&text, a, b, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}

extern "C" void __stdcall AddBriefing_732(Mission *mission, const char *a, int b)
{
    if (a) {
        WCHAR b_text[12];
        int_to_text(b, b_text, 10);
        WideText text;
        text.init();
        translate(&text, a, b_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission && chars) {
            WideTextArray *briefings = &mission->briefings;
            int count = briefings->count;
            briefings->set_size(count + 1, -1, 1);
            briefings->elements[count].assign(chars);
            Level *viewed = viewed_level();
            Level *level = mission->level;
            if (viewed != level && get_view(-1))
                bring_view_to(level, get_view(-1), 0);
            open_briefing(0);
        } else
            report_text(mission, chars);
        text.release();
    }
}
