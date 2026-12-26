// The AddBriefing overloads that format their text (docs/HOOK.md, "The
// views"): the format and up to six more arguments, UTF-16 strings as they are and
// integers in decimal (int_to_text), to translate; then the text added to the
// mission's briefings, as AddBriefing_1071 adds one. Written by a script from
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

extern "C" void __stdcall AddBriefing_814(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, const WCHAR *value3,
                                          const WCHAR *value4, const WCHAR *value5,
                                          const WCHAR *value6)
{
    if (key) {
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4, value5, value6, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_815(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, const WCHAR *value3,
                                          const WCHAR *value4, const WCHAR *value5, int value6)
{
    if (key) {
        WCHAR value6_text[12];
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4, value5, value6_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_816(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, const WCHAR *value3,
                                          const WCHAR *value4, int value5, const WCHAR *value6)
{
    if (key) {
        WCHAR value5_text[12];
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4, value5_text, value6, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_817(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, const WCHAR *value3,
                                          const WCHAR *value4, int value5, int value6)
{
    if (key) {
        WCHAR value5_text[12];
        WCHAR value6_text[12];
        int_to_text(value5, value5_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4, value5_text, value6_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_818(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, const WCHAR *value3, int value4,
                                          const WCHAR *value5, const WCHAR *value6)
{
    if (key) {
        WCHAR value4_text[12];
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4_text, value5, value6, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_819(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, const WCHAR *value3, int value4,
                                          const WCHAR *value5, int value6)
{
    if (key) {
        WCHAR value4_text[12];
        WCHAR value6_text[12];
        int_to_text(value4, value4_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4_text, value5, value6_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_820(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, const WCHAR *value3, int value4,
                                          int value5, const WCHAR *value6)
{
    if (key) {
        WCHAR value4_text[12];
        WCHAR value5_text[12];
        int_to_text(value4, value4_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4_text, value5_text, value6, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_821(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, const WCHAR *value3, int value4,
                                          int value5, int value6)
{
    if (key) {
        WCHAR value4_text[12];
        WCHAR value5_text[12];
        WCHAR value6_text[12];
        int_to_text(value4, value4_text, 10);
        int_to_text(value5, value5_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4_text, value5_text, value6_text,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_822(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, int value3, const WCHAR *value4,
                                          const WCHAR *value5, const WCHAR *value6)
{
    if (key) {
        WCHAR value3_text[12];
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, value4, value5, value6, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_823(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, int value3, const WCHAR *value4,
                                          const WCHAR *value5, int value6)
{
    if (key) {
        WCHAR value3_text[12];
        WCHAR value6_text[12];
        int_to_text(value3, value3_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, value4, value5, value6_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_824(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, int value3, const WCHAR *value4,
                                          int value5, const WCHAR *value6)
{
    if (key) {
        WCHAR value3_text[12];
        WCHAR value5_text[12];
        int_to_text(value3, value3_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, value4, value5_text, value6, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_825(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, int value3, const WCHAR *value4,
                                          int value5, int value6)
{
    if (key) {
        WCHAR value3_text[12];
        WCHAR value5_text[12];
        WCHAR value6_text[12];
        int_to_text(value3, value3_text, 10);
        int_to_text(value5, value5_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, value4, value5_text, value6_text,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_826(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, int value3, int value4,
                                          const WCHAR *value5, const WCHAR *value6)
{
    if (key) {
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, value4_text, value5, value6, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_827(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, int value3, int value4,
                                          const WCHAR *value5, int value6)
{
    if (key) {
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        WCHAR value6_text[12];
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, value4_text, value5, value6_text,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_828(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, int value3, int value4, int value5,
                                          const WCHAR *value6)
{
    if (key) {
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        WCHAR value5_text[12];
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, value4_text, value5_text, value6,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_829(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, int value3, int value4, int value5,
                                          int value6)
{
    if (key) {
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        WCHAR value5_text[12];
        WCHAR value6_text[12];
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        int_to_text(value5, value5_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, value4_text, value5_text, value6_text,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_830(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, const WCHAR *value3, const WCHAR *value4,
                                          const WCHAR *value5, const WCHAR *value6)
{
    if (key) {
        WCHAR value2_text[12];
        int_to_text(value2, value2_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, value4, value5, value6, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_831(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, const WCHAR *value3, const WCHAR *value4,
                                          const WCHAR *value5, int value6)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value6_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, value4, value5, value6_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_832(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, const WCHAR *value3, const WCHAR *value4,
                                          int value5, const WCHAR *value6)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value5_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, value4, value5_text, value6, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_833(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, const WCHAR *value3, const WCHAR *value4,
                                          int value5, int value6)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value5_text[12];
        WCHAR value6_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value5, value5_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, value4, value5_text, value6_text,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_834(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, const WCHAR *value3, int value4,
                                          const WCHAR *value5, const WCHAR *value6)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value4_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, value4_text, value5, value6, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_835(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, const WCHAR *value3, int value4,
                                          const WCHAR *value5, int value6)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value4_text[12];
        WCHAR value6_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value4, value4_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, value4_text, value5, value6_text,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_836(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, const WCHAR *value3, int value4, int value5,
                                          const WCHAR *value6)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value4_text[12];
        WCHAR value5_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value4, value4_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, value4_text, value5_text, value6,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_837(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, const WCHAR *value3, int value4, int value5,
                                          int value6)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value4_text[12];
        WCHAR value5_text[12];
        WCHAR value6_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value4, value4_text, 10);
        int_to_text(value5, value5_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, value4_text, value5_text, value6_text,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_838(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, int value3, const WCHAR *value4,
                                          const WCHAR *value5, const WCHAR *value6)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3_text, value4, value5, value6, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_839(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, int value3, const WCHAR *value4,
                                          const WCHAR *value5, int value6)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        WCHAR value6_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3_text, value4, value5, value6_text,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_840(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, int value3, const WCHAR *value4, int value5,
                                          const WCHAR *value6)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        WCHAR value5_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3_text, value4, value5_text, value6,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_841(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, int value3, const WCHAR *value4, int value5,
                                          int value6)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        WCHAR value5_text[12];
        WCHAR value6_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value5, value5_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3_text, value4, value5_text, value6_text,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_842(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, int value3, int value4, const WCHAR *value5,
                                          const WCHAR *value6)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3_text, value4_text, value5, value6,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_843(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, int value3, int value4, const WCHAR *value5,
                                          int value6)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        WCHAR value6_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3_text, value4_text, value5, value6_text,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_844(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, int value3, int value4, int value5,
                                          const WCHAR *value6)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        WCHAR value5_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3_text, value4_text, value5_text, value6,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_845(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, int value3, int value4, int value5,
                                          int value6)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        WCHAR value5_text[12];
        WCHAR value6_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        int_to_text(value5, value5_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3_text, value4_text, value5_text,
                  value6_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_846(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, const WCHAR *value3,
                                          const WCHAR *value4, const WCHAR *value5,
                                          const WCHAR *value6)
{
    if (key) {
        WCHAR value1_text[12];
        int_to_text(value1, value1_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3, value4, value5, value6, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_847(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, const WCHAR *value3,
                                          const WCHAR *value4, const WCHAR *value5, int value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value6_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3, value4, value5, value6_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_848(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, const WCHAR *value3,
                                          const WCHAR *value4, int value5, const WCHAR *value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value5_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3, value4, value5_text, value6, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_849(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, const WCHAR *value3,
                                          const WCHAR *value4, int value5, int value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value5_text[12];
        WCHAR value6_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value5, value5_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3, value4, value5_text, value6_text,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_850(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, const WCHAR *value3, int value4,
                                          const WCHAR *value5, const WCHAR *value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value4_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3, value4_text, value5, value6, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_851(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, const WCHAR *value3, int value4,
                                          const WCHAR *value5, int value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value4_text[12];
        WCHAR value6_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value4, value4_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3, value4_text, value5, value6_text,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_852(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, const WCHAR *value3, int value4,
                                          int value5, const WCHAR *value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value4_text[12];
        WCHAR value5_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value4, value4_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3, value4_text, value5_text, value6,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_853(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, const WCHAR *value3, int value4,
                                          int value5, int value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value4_text[12];
        WCHAR value5_text[12];
        WCHAR value6_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value4, value4_text, 10);
        int_to_text(value5, value5_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3, value4_text, value5_text, value6_text,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_854(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, int value3, const WCHAR *value4,
                                          const WCHAR *value5, const WCHAR *value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value3_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3_text, value4, value5, value6, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_855(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, int value3, const WCHAR *value4,
                                          const WCHAR *value5, int value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value3_text[12];
        WCHAR value6_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3_text, value4, value5, value6_text,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_856(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, int value3, const WCHAR *value4,
                                          int value5, const WCHAR *value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value3_text[12];
        WCHAR value5_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3_text, value4, value5_text, value6,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_857(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, int value3, const WCHAR *value4,
                                          int value5, int value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value3_text[12];
        WCHAR value5_text[12];
        WCHAR value6_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value5, value5_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3_text, value4, value5_text, value6_text,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_858(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, int value3, int value4,
                                          const WCHAR *value5, const WCHAR *value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3_text, value4_text, value5, value6,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_859(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, int value3, int value4,
                                          const WCHAR *value5, int value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        WCHAR value6_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3_text, value4_text, value5, value6_text,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_860(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, int value3, int value4, int value5,
                                          const WCHAR *value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        WCHAR value5_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3_text, value4_text, value5_text, value6,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_861(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, int value3, int value4, int value5,
                                          int value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        WCHAR value5_text[12];
        WCHAR value6_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        int_to_text(value5, value5_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3_text, value4_text, value5_text,
                  value6_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_862(Mission *mission, const char *key, int value1, int value2,
                                          const WCHAR *value3, const WCHAR *value4,
                                          const WCHAR *value5, const WCHAR *value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3, value4, value5, value6, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_863(Mission *mission, const char *key, int value1, int value2,
                                          const WCHAR *value3, const WCHAR *value4,
                                          const WCHAR *value5, int value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        WCHAR value6_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3, value4, value5, value6_text,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_864(Mission *mission, const char *key, int value1, int value2,
                                          const WCHAR *value3, const WCHAR *value4, int value5,
                                          const WCHAR *value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        WCHAR value5_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3, value4, value5_text, value6,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_865(Mission *mission, const char *key, int value1, int value2,
                                          const WCHAR *value3, const WCHAR *value4, int value5,
                                          int value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        WCHAR value5_text[12];
        WCHAR value6_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        int_to_text(value5, value5_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3, value4, value5_text, value6_text,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_866(Mission *mission, const char *key, int value1, int value2,
                                          const WCHAR *value3, int value4, const WCHAR *value5,
                                          const WCHAR *value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        WCHAR value4_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3, value4_text, value5, value6,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_867(Mission *mission, const char *key, int value1, int value2,
                                          const WCHAR *value3, int value4, const WCHAR *value5,
                                          int value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        WCHAR value4_text[12];
        WCHAR value6_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        int_to_text(value4, value4_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3, value4_text, value5, value6_text,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_868(Mission *mission, const char *key, int value1, int value2,
                                          const WCHAR *value3, int value4, int value5,
                                          const WCHAR *value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        WCHAR value4_text[12];
        WCHAR value5_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        int_to_text(value4, value4_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3, value4_text, value5_text, value6,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_869(Mission *mission, const char *key, int value1, int value2,
                                          const WCHAR *value3, int value4, int value5, int value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        WCHAR value4_text[12];
        WCHAR value5_text[12];
        WCHAR value6_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        int_to_text(value4, value4_text, 10);
        int_to_text(value5, value5_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3, value4_text, value5_text,
                  value6_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_870(Mission *mission, const char *key, int value1, int value2,
                                          int value3, const WCHAR *value4, const WCHAR *value5,
                                          const WCHAR *value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3_text, value4, value5, value6,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_871(Mission *mission, const char *key, int value1, int value2,
                                          int value3, const WCHAR *value4, const WCHAR *value5,
                                          int value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        WCHAR value6_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3_text, value4, value5, value6_text,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_872(Mission *mission, const char *key, int value1, int value2,
                                          int value3, const WCHAR *value4, int value5,
                                          const WCHAR *value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        WCHAR value5_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3_text, value4, value5_text, value6,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_873(Mission *mission, const char *key, int value1, int value2,
                                          int value3, const WCHAR *value4, int value5, int value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        WCHAR value5_text[12];
        WCHAR value6_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value5, value5_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3_text, value4, value5_text,
                  value6_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_874(Mission *mission, const char *key, int value1, int value2,
                                          int value3, int value4, const WCHAR *value5,
                                          const WCHAR *value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3_text, value4_text, value5, value6,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_875(Mission *mission, const char *key, int value1, int value2,
                                          int value3, int value4, const WCHAR *value5, int value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        WCHAR value6_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3_text, value4_text, value5,
                  value6_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_876(Mission *mission, const char *key, int value1, int value2,
                                          int value3, int value4, int value5, const WCHAR *value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        WCHAR value5_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3_text, value4_text, value5_text,
                  value6, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_877(Mission *mission, const char *key, int value1, int value2,
                                          int value3, int value4, int value5, int value6)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        WCHAR value5_text[12];
        WCHAR value6_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        int_to_text(value5, value5_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3_text, value4_text, value5_text,
                  value6_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_878(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, const WCHAR *value3,
                                          const WCHAR *value4, const WCHAR *value5)
{
    if (key) {
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4, value5, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_879(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, const WCHAR *value3,
                                          const WCHAR *value4, int value5)
{
    if (key) {
        WCHAR value5_text[12];
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4, value5_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_880(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, const WCHAR *value3, int value4,
                                          const WCHAR *value5)
{
    if (key) {
        WCHAR value4_text[12];
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4_text, value5, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_881(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, const WCHAR *value3, int value4,
                                          int value5)
{
    if (key) {
        WCHAR value4_text[12];
        WCHAR value5_text[12];
        int_to_text(value4, value4_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4_text, value5_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_882(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, int value3, const WCHAR *value4,
                                          const WCHAR *value5)
{
    if (key) {
        WCHAR value3_text[12];
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, value4, value5, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_883(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, int value3, const WCHAR *value4,
                                          int value5)
{
    if (key) {
        WCHAR value3_text[12];
        WCHAR value5_text[12];
        int_to_text(value3, value3_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, value4, value5_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_884(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, int value3, int value4,
                                          const WCHAR *value5)
{
    if (key) {
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, value4_text, value5, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_885(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, int value3, int value4, int value5)
{
    if (key) {
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        WCHAR value5_text[12];
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, value4_text, value5_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_886(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, const WCHAR *value3, const WCHAR *value4,
                                          const WCHAR *value5)
{
    if (key) {
        WCHAR value2_text[12];
        int_to_text(value2, value2_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, value4, value5, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_887(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, const WCHAR *value3, const WCHAR *value4,
                                          int value5)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value5_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, value4, value5_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_888(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, const WCHAR *value3, int value4,
                                          const WCHAR *value5)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value4_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, value4_text, value5, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_889(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, const WCHAR *value3, int value4, int value5)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value4_text[12];
        WCHAR value5_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value4, value4_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, value4_text, value5_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_890(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, int value3, const WCHAR *value4,
                                          const WCHAR *value5)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3_text, value4, value5, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_891(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, int value3, const WCHAR *value4, int value5)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        WCHAR value5_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3_text, value4, value5_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_892(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, int value3, int value4, const WCHAR *value5)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3_text, value4_text, value5, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_893(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, int value3, int value4, int value5)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        WCHAR value5_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3_text, value4_text, value5_text,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_894(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, const WCHAR *value3,
                                          const WCHAR *value4, const WCHAR *value5)
{
    if (key) {
        WCHAR value1_text[12];
        int_to_text(value1, value1_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3, value4, value5, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_895(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, const WCHAR *value3,
                                          const WCHAR *value4, int value5)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value5_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3, value4, value5_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_896(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, const WCHAR *value3, int value4,
                                          const WCHAR *value5)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value4_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3, value4_text, value5, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_897(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, const WCHAR *value3, int value4,
                                          int value5)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value4_text[12];
        WCHAR value5_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value4, value4_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3, value4_text, value5_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_898(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, int value3, const WCHAR *value4,
                                          const WCHAR *value5)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value3_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3_text, value4, value5, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_899(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, int value3, const WCHAR *value4,
                                          int value5)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value3_text[12];
        WCHAR value5_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3_text, value4, value5_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_900(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, int value3, int value4,
                                          const WCHAR *value5)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3_text, value4_text, value5, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_901(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, int value3, int value4, int value5)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        WCHAR value5_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3_text, value4_text, value5_text,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_902(Mission *mission, const char *key, int value1, int value2,
                                          const WCHAR *value3, const WCHAR *value4,
                                          const WCHAR *value5)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3, value4, value5, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_903(Mission *mission, const char *key, int value1, int value2,
                                          const WCHAR *value3, const WCHAR *value4, int value5)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        WCHAR value5_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3, value4, value5_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_904(Mission *mission, const char *key, int value1, int value2,
                                          const WCHAR *value3, int value4, const WCHAR *value5)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        WCHAR value4_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3, value4_text, value5, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_905(Mission *mission, const char *key, int value1, int value2,
                                          const WCHAR *value3, int value4, int value5)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        WCHAR value4_text[12];
        WCHAR value5_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        int_to_text(value4, value4_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3, value4_text, value5_text,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_906(Mission *mission, const char *key, int value1, int value2,
                                          int value3, const WCHAR *value4, const WCHAR *value5)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3_text, value4, value5, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_907(Mission *mission, const char *key, int value1, int value2,
                                          int value3, const WCHAR *value4, int value5)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        WCHAR value5_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3_text, value4, value5_text,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_908(Mission *mission, const char *key, int value1, int value2,
                                          int value3, int value4, const WCHAR *value5)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3_text, value4_text, value5,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_909(Mission *mission, const char *key, int value1, int value2,
                                          int value3, int value4, int value5)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        WCHAR value5_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3_text, value4_text, value5_text,
                  LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_910(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, const WCHAR *value3,
                                          const WCHAR *value4)
{
    if (key) {
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_911(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, const WCHAR *value3, int value4)
{
    if (key) {
        WCHAR value4_text[12];
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_912(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, int value3, const WCHAR *value4)
{
    if (key) {
        WCHAR value3_text[12];
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, value4, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_913(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, int value3, int value4)
{
    if (key) {
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, value4_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_914(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, const WCHAR *value3, const WCHAR *value4)
{
    if (key) {
        WCHAR value2_text[12];
        int_to_text(value2, value2_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, value4, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_915(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, const WCHAR *value3, int value4)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value4_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, value4_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_916(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, int value3, const WCHAR *value4)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3_text, value4, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_917(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, int value3, int value4)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3_text, value4_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_918(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, const WCHAR *value3,
                                          const WCHAR *value4)
{
    if (key) {
        WCHAR value1_text[12];
        int_to_text(value1, value1_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3, value4, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_919(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, const WCHAR *value3, int value4)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value4_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3, value4_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_920(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, int value3, const WCHAR *value4)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value3_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3_text, value4, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_921(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, int value3, int value4)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3_text, value4_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_922(Mission *mission, const char *key, int value1, int value2,
                                          const WCHAR *value3, const WCHAR *value4)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3, value4, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_923(Mission *mission, const char *key, int value1, int value2,
                                          const WCHAR *value3, int value4)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        WCHAR value4_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3, value4_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_924(Mission *mission, const char *key, int value1, int value2,
                                          int value3, const WCHAR *value4)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3_text, value4, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_925(Mission *mission, const char *key, int value1, int value2,
                                          int value3, int value4)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3_text, value4_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_926(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, const WCHAR *value3)
{
    if (key) {
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_927(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2, int value3)
{
    if (key) {
        WCHAR value3_text[12];
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_928(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, const WCHAR *value3)
{
    if (key) {
        WCHAR value2_text[12];
        int_to_text(value2, value2_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_929(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2, int value3)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_930(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, const WCHAR *value3)
{
    if (key) {
        WCHAR value1_text[12];
        int_to_text(value1, value1_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_931(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2, int value3)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value3_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_932(Mission *mission, const char *key, int value1, int value2,
                                          const WCHAR *value3)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_933(Mission *mission, const char *key, int value1, int value2,
                                          int value3)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_934(Mission *mission, const char *key, const WCHAR *value1,
                                          const WCHAR *value2)
{
    if (key) {
        WideText text;
        text.init();
        translate(&text, key, value1, value2, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_935(Mission *mission, const char *key, const WCHAR *value1,
                                          int value2)
{
    if (key) {
        WCHAR value2_text[12];
        int_to_text(value2, value2_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_936(Mission *mission, const char *key, int value1,
                                          const WCHAR *value2)
{
    if (key) {
        WCHAR value1_text[12];
        int_to_text(value1, value1_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_937(Mission *mission, const char *key, int value1, int value2)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_938(Mission *mission, const char *key, const WCHAR *value1)
{
    if (key) {
        WideText text;
        text.init();
        translate(&text, key, value1, LAST_TEXT);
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

extern "C" void __stdcall AddBriefing_939(Mission *mission, const char *key, int value1)
{
    if (key) {
        WCHAR value1_text[12];
        int_to_text(value1, value1_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, LAST_TEXT);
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
