// The RegisterGoal overloads that format their text (docs/HOOK.md, "The
// goals"): the format and up to six more arguments, UTF-16 strings as they are and
// integers in decimal (int_to_text), to translate; then the goal's text, or the
// report. Written by a script from the natives' bindings.
#include <windows.h>
#include "mission.h"
#include "scripterror.h"

extern "C" const char g_register_goal_name[];  // RegisterGoal

// UTF-16 text in a report: as bytes, a string of them handed over
static __forceinline void report_text(Mission *mission, int goal, const WCHAR *chars)
{
    WideText wide;
    wide.make(chars);
    ByteText bytes;
    wide.to_bytes(&bytes);
    ByteText shown;
    shown.copy(&bytes);
    ReportScriptError_IS(g_register_goal_name, mission, goal, shown.chars());
    shown.buffer->less();
    if (shown.buffer->unused())
        deallocate(shown.buffer);
    bytes.destroy();
    wide.release();
}

// The text, from the formatted string, and the string let go
static inline void register_goal(Mission *mission, int goal, WideText &text)
{
    const WCHAR *chars = text.buffer->text;
    if (mission && goal >= 0) {
        grow_goals(mission, goal);
        mission->goals.elements[goal].goal_text.assign(chars);
    } else {
        report_text(mission, goal, chars);
    }
    text.release();
}

extern "C" void __stdcall RegisterGoal_734(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2,
                                           const WCHAR *value3, const WCHAR *value4,
                                           const WCHAR *value5, const WCHAR *value6)
{
    if (key) {
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4, value5, value6, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_735(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2,
                                           const WCHAR *value3, const WCHAR *value4,
                                           const WCHAR *value5, int value6)
{
    if (key) {
        WCHAR value6_text[12];
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4, value5, value6_text, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_736(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2,
                                           const WCHAR *value3, const WCHAR *value4, int value5,
                                           const WCHAR *value6)
{
    if (key) {
        WCHAR value5_text[12];
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4, value5_text, value6, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_737(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2,
                                           const WCHAR *value3, const WCHAR *value4, int value5,
                                           int value6)
{
    if (key) {
        WCHAR value5_text[12];
        WCHAR value6_text[12];
        int_to_text(value5, value5_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4, value5_text, value6_text, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_738(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2,
                                           const WCHAR *value3, int value4, const WCHAR *value5,
                                           const WCHAR *value6)
{
    if (key) {
        WCHAR value4_text[12];
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4_text, value5, value6, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_739(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2,
                                           const WCHAR *value3, int value4, const WCHAR *value5,
                                           int value6)
{
    if (key) {
        WCHAR value4_text[12];
        WCHAR value6_text[12];
        int_to_text(value4, value4_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4_text, value5, value6_text, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_740(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2,
                                           const WCHAR *value3, int value4, int value5,
                                           const WCHAR *value6)
{
    if (key) {
        WCHAR value4_text[12];
        WCHAR value5_text[12];
        int_to_text(value4, value4_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4_text, value5_text, value6, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_741(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2,
                                           const WCHAR *value3, int value4, int value5, int value6)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_742(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2, int value3,
                                           const WCHAR *value4, const WCHAR *value5,
                                           const WCHAR *value6)
{
    if (key) {
        WCHAR value3_text[12];
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, value4, value5, value6, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_743(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2, int value3,
                                           const WCHAR *value4, const WCHAR *value5, int value6)
{
    if (key) {
        WCHAR value3_text[12];
        WCHAR value6_text[12];
        int_to_text(value3, value3_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, value4, value5, value6_text, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_744(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2, int value3,
                                           const WCHAR *value4, int value5, const WCHAR *value6)
{
    if (key) {
        WCHAR value3_text[12];
        WCHAR value5_text[12];
        int_to_text(value3, value3_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, value4, value5_text, value6, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_745(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2, int value3,
                                           const WCHAR *value4, int value5, int value6)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_746(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2, int value3,
                                           int value4, const WCHAR *value5, const WCHAR *value6)
{
    if (key) {
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, value4_text, value5, value6, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_747(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2, int value3,
                                           int value4, const WCHAR *value5, int value6)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_748(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2, int value3,
                                           int value4, int value5, const WCHAR *value6)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_749(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2, int value3,
                                           int value4, int value5, int value6)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_750(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, const WCHAR *value3,
                                           const WCHAR *value4, const WCHAR *value5,
                                           const WCHAR *value6)
{
    if (key) {
        WCHAR value2_text[12];
        int_to_text(value2, value2_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, value4, value5, value6, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_751(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, const WCHAR *value3,
                                           const WCHAR *value4, const WCHAR *value5, int value6)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value6_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value6, value6_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, value4, value5, value6_text, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_752(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, const WCHAR *value3,
                                           const WCHAR *value4, int value5, const WCHAR *value6)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value5_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, value4, value5_text, value6, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_753(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, const WCHAR *value3,
                                           const WCHAR *value4, int value5, int value6)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_754(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, const WCHAR *value3,
                                           int value4, const WCHAR *value5, const WCHAR *value6)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value4_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, value4_text, value5, value6, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_755(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, const WCHAR *value3,
                                           int value4, const WCHAR *value5, int value6)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_756(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, const WCHAR *value3,
                                           int value4, int value5, const WCHAR *value6)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_757(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, const WCHAR *value3,
                                           int value4, int value5, int value6)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_758(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, int value3,
                                           const WCHAR *value4, const WCHAR *value5,
                                           const WCHAR *value6)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3_text, value4, value5, value6, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_759(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, int value3,
                                           const WCHAR *value4, const WCHAR *value5, int value6)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_760(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, int value3,
                                           const WCHAR *value4, int value5, const WCHAR *value6)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_761(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, int value3,
                                           const WCHAR *value4, int value5, int value6)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_762(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, int value3, int value4,
                                           const WCHAR *value5, const WCHAR *value6)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_763(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, int value3, int value4,
                                           const WCHAR *value5, int value6)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_764(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, int value3, int value4,
                                           int value5, const WCHAR *value6)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_765(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, int value3, int value4,
                                           int value5, int value6)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_766(Mission *mission, int goal, const char *key, int value1,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_767(Mission *mission, int goal, const char *key, int value1,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_768(Mission *mission, int goal, const char *key, int value1,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_769(Mission *mission, int goal, const char *key, int value1,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_770(Mission *mission, int goal, const char *key, int value1,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_771(Mission *mission, int goal, const char *key, int value1,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_772(Mission *mission, int goal, const char *key, int value1,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_773(Mission *mission, int goal, const char *key, int value1,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_774(Mission *mission, int goal, const char *key, int value1,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_775(Mission *mission, int goal, const char *key, int value1,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_776(Mission *mission, int goal, const char *key, int value1,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_777(Mission *mission, int goal, const char *key, int value1,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_778(Mission *mission, int goal, const char *key, int value1,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_779(Mission *mission, int goal, const char *key, int value1,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_780(Mission *mission, int goal, const char *key, int value1,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_781(Mission *mission, int goal, const char *key, int value1,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_782(Mission *mission, int goal, const char *key, int value1,
                                           int value2, const WCHAR *value3, const WCHAR *value4,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_783(Mission *mission, int goal, const char *key, int value1,
                                           int value2, const WCHAR *value3, const WCHAR *value4,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_784(Mission *mission, int goal, const char *key, int value1,
                                           int value2, const WCHAR *value3, const WCHAR *value4,
                                           int value5, const WCHAR *value6)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_785(Mission *mission, int goal, const char *key, int value1,
                                           int value2, const WCHAR *value3, const WCHAR *value4,
                                           int value5, int value6)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_786(Mission *mission, int goal, const char *key, int value1,
                                           int value2, const WCHAR *value3, int value4,
                                           const WCHAR *value5, const WCHAR *value6)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_787(Mission *mission, int goal, const char *key, int value1,
                                           int value2, const WCHAR *value3, int value4,
                                           const WCHAR *value5, int value6)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_788(Mission *mission, int goal, const char *key, int value1,
                                           int value2, const WCHAR *value3, int value4, int value5,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_789(Mission *mission, int goal, const char *key, int value1,
                                           int value2, const WCHAR *value3, int value4, int value5,
                                           int value6)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_790(Mission *mission, int goal, const char *key, int value1,
                                           int value2, int value3, const WCHAR *value4,
                                           const WCHAR *value5, const WCHAR *value6)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_791(Mission *mission, int goal, const char *key, int value1,
                                           int value2, int value3, const WCHAR *value4,
                                           const WCHAR *value5, int value6)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_792(Mission *mission, int goal, const char *key, int value1,
                                           int value2, int value3, const WCHAR *value4, int value5,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_793(Mission *mission, int goal, const char *key, int value1,
                                           int value2, int value3, const WCHAR *value4, int value5,
                                           int value6)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_794(Mission *mission, int goal, const char *key, int value1,
                                           int value2, int value3, int value4, const WCHAR *value5,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_795(Mission *mission, int goal, const char *key, int value1,
                                           int value2, int value3, int value4, const WCHAR *value5,
                                           int value6)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_796(Mission *mission, int goal, const char *key, int value1,
                                           int value2, int value3, int value4, int value5,
                                           const WCHAR *value6)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_797(Mission *mission, int goal, const char *key, int value1,
                                           int value2, int value3, int value4, int value5,
                                           int value6)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_798(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2,
                                           const WCHAR *value3, const WCHAR *value4,
                                           const WCHAR *value5)
{
    if (key) {
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4, value5, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_799(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2,
                                           const WCHAR *value3, const WCHAR *value4, int value5)
{
    if (key) {
        WCHAR value5_text[12];
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4, value5_text, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_800(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2,
                                           const WCHAR *value3, int value4, const WCHAR *value5)
{
    if (key) {
        WCHAR value4_text[12];
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4_text, value5, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_801(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2,
                                           const WCHAR *value3, int value4, int value5)
{
    if (key) {
        WCHAR value4_text[12];
        WCHAR value5_text[12];
        int_to_text(value4, value4_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4_text, value5_text, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_802(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2, int value3,
                                           const WCHAR *value4, const WCHAR *value5)
{
    if (key) {
        WCHAR value3_text[12];
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, value4, value5, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_803(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2, int value3,
                                           const WCHAR *value4, int value5)
{
    if (key) {
        WCHAR value3_text[12];
        WCHAR value5_text[12];
        int_to_text(value3, value3_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, value4, value5_text, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_804(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2, int value3,
                                           int value4, const WCHAR *value5)
{
    if (key) {
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, value4_text, value5, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_805(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2, int value3,
                                           int value4, int value5)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_806(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, const WCHAR *value3,
                                           const WCHAR *value4, const WCHAR *value5)
{
    if (key) {
        WCHAR value2_text[12];
        int_to_text(value2, value2_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, value4, value5, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_807(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, const WCHAR *value3,
                                           const WCHAR *value4, int value5)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value5_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, value4, value5_text, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_808(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, const WCHAR *value3,
                                           int value4, const WCHAR *value5)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value4_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, value4_text, value5, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_809(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, const WCHAR *value3,
                                           int value4, int value5)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_810(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, int value3,
                                           const WCHAR *value4, const WCHAR *value5)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3_text, value4, value5, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_811(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, int value3,
                                           const WCHAR *value4, int value5)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_812(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, int value3, int value4,
                                           const WCHAR *value5)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_813(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, int value3, int value4,
                                           int value5)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_814(Mission *mission, int goal, const char *key, int value1,
                                           const WCHAR *value2, const WCHAR *value3,
                                           const WCHAR *value4, const WCHAR *value5)
{
    if (key) {
        WCHAR value1_text[12];
        int_to_text(value1, value1_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3, value4, value5, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_815(Mission *mission, int goal, const char *key, int value1,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_816(Mission *mission, int goal, const char *key, int value1,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_817(Mission *mission, int goal, const char *key, int value1,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_818(Mission *mission, int goal, const char *key, int value1,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_819(Mission *mission, int goal, const char *key, int value1,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_820(Mission *mission, int goal, const char *key, int value1,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_821(Mission *mission, int goal, const char *key, int value1,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_822(Mission *mission, int goal, const char *key, int value1,
                                           int value2, const WCHAR *value3, const WCHAR *value4,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_823(Mission *mission, int goal, const char *key, int value1,
                                           int value2, const WCHAR *value3, const WCHAR *value4,
                                           int value5)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_824(Mission *mission, int goal, const char *key, int value1,
                                           int value2, const WCHAR *value3, int value4,
                                           const WCHAR *value5)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_825(Mission *mission, int goal, const char *key, int value1,
                                           int value2, const WCHAR *value3, int value4, int value5)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_826(Mission *mission, int goal, const char *key, int value1,
                                           int value2, int value3, const WCHAR *value4,
                                           const WCHAR *value5)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_827(Mission *mission, int goal, const char *key, int value1,
                                           int value2, int value3, const WCHAR *value4, int value5)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_828(Mission *mission, int goal, const char *key, int value1,
                                           int value2, int value3, int value4, const WCHAR *value5)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_829(Mission *mission, int goal, const char *key, int value1,
                                           int value2, int value3, int value4, int value5)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_830(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2,
                                           const WCHAR *value3, const WCHAR *value4)
{
    if (key) {
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_831(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2,
                                           const WCHAR *value3, int value4)
{
    if (key) {
        WCHAR value4_text[12];
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4_text, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_832(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2, int value3,
                                           const WCHAR *value4)
{
    if (key) {
        WCHAR value3_text[12];
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, value4, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_833(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2, int value3,
                                           int value4)
{
    if (key) {
        WCHAR value3_text[12];
        WCHAR value4_text[12];
        int_to_text(value3, value3_text, 10);
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, value4_text, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_834(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, const WCHAR *value3,
                                           const WCHAR *value4)
{
    if (key) {
        WCHAR value2_text[12];
        int_to_text(value2, value2_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, value4, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_835(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, const WCHAR *value3,
                                           int value4)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value4_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, value4_text, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_836(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, int value3,
                                           const WCHAR *value4)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3_text, value4, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_837(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, int value3, int value4)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_838(Mission *mission, int goal, const char *key, int value1,
                                           const WCHAR *value2, const WCHAR *value3,
                                           const WCHAR *value4)
{
    if (key) {
        WCHAR value1_text[12];
        int_to_text(value1, value1_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3, value4, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_839(Mission *mission, int goal, const char *key, int value1,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_840(Mission *mission, int goal, const char *key, int value1,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_841(Mission *mission, int goal, const char *key, int value1,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_842(Mission *mission, int goal, const char *key, int value1,
                                           int value2, const WCHAR *value3, const WCHAR *value4)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3, value4, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_843(Mission *mission, int goal, const char *key, int value1,
                                           int value2, const WCHAR *value3, int value4)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_844(Mission *mission, int goal, const char *key, int value1,
                                           int value2, int value3, const WCHAR *value4)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_845(Mission *mission, int goal, const char *key, int value1,
                                           int value2, int value3, int value4)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_846(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2,
                                           const WCHAR *value3)
{
    if (key) {
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_847(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2, int value3)
{
    if (key) {
        WCHAR value3_text[12];
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_848(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, const WCHAR *value3)
{
    if (key) {
        WCHAR value2_text[12];
        int_to_text(value2, value2_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_849(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2, int value3)
{
    if (key) {
        WCHAR value2_text[12];
        WCHAR value3_text[12];
        int_to_text(value2, value2_text, 10);
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3_text, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_850(Mission *mission, int goal, const char *key, int value1,
                                           const WCHAR *value2, const WCHAR *value3)
{
    if (key) {
        WCHAR value1_text[12];
        int_to_text(value1, value1_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_851(Mission *mission, int goal, const char *key, int value1,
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_852(Mission *mission, int goal, const char *key, int value1,
                                           int value2, const WCHAR *value3)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, value3, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_853(Mission *mission, int goal, const char *key, int value1,
                                           int value2, int value3)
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
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_854(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2)
{
    if (key) {
        WideText text;
        text.init();
        translate(&text, key, value1, value2, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_855(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, int value2)
{
    if (key) {
        WCHAR value2_text[12];
        int_to_text(value2, value2_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_856(Mission *mission, int goal, const char *key, int value1,
                                           const WCHAR *value2)
{
    if (key) {
        WCHAR value1_text[12];
        int_to_text(value1, value1_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_857(Mission *mission, int goal, const char *key, int value1,
                                           int value2)
{
    if (key) {
        WCHAR value1_text[12];
        WCHAR value2_text[12];
        int_to_text(value1, value1_text, 10);
        int_to_text(value2, value2_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2_text, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_858(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1)
{
    if (key) {
        WideText text;
        text.init();
        translate(&text, key, value1, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void __stdcall RegisterGoal_859(Mission *mission, int goal, const char *key, int value1)
{
    if (key) {
        WCHAR value1_text[12];
        int_to_text(value1, value1_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}
