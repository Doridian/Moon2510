// The RegisterGoal overloads that format their text (docs/GAME.md, "The
// goals"): the format and up to six more arguments, UTF-16 strings as they are and
// integers in decimal (int_to_text), to translate; then the goal's text, or the
// report. Written by a script from the natives' bindings.
#include <windows.h>
#include "mission.h"
#include "scripterror.h"

extern "C" const char g_register_goal_name[];  // RegisterGoal

// UTF-16 text in a report: as bytes, a string of them handed over
static inline void report_text(Mission *mission, int goal, const WCHAR *chars)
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

extern "C" void RegisterGoal_940(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_941(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_942(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_943(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_944(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_945(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_946(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_947(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_948(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_949(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_950(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_951(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_952(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_953(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_954(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_955(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_956(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_957(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_958(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_959(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_960(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_961(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_962(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_963(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_964(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_965(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_966(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_967(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_968(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_969(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_970(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_971(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_972(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_973(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_974(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_975(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_976(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_977(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_978(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_979(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_980(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_981(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_982(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_983(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_984(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_985(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_986(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_987(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_988(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_989(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_990(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_991(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_992(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_993(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_994(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_995(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_996(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_997(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_998(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_999(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1000(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1001(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1002(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1003(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1004(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_1005(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_1006(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_1007(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_1008(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_1009(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_1010(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_1011(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_1012(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_1013(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_1014(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_1015(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_1016(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_1017(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_1018(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_1019(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_1020(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1021(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1022(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1023(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1024(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1025(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1026(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1027(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1028(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1029(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1030(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1031(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1032(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1033(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1034(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1035(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1036(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_1037(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_1038(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_1039(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_1040(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_1041(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_1042(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_1043(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_1044(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1045(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1046(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1047(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1048(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1049(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1050(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1051(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1052(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_1053(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_1054(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_1055(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_1056(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1057(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1058(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1059(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1060(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1, const WCHAR *value2)
{
    if (key) {
        WideText text;
        text.init();
        translate(&text, key, value1, value2, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void RegisterGoal_1061(Mission *mission, int goal, const char *key,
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

extern "C" void RegisterGoal_1062(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1063(Mission *mission, int goal, const char *key, int value1,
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

extern "C" void RegisterGoal_1064(Mission *mission, int goal, const char *key,
                                           const WCHAR *value1)
{
    if (key) {
        WideText text;
        text.init();
        translate(&text, key, value1, LAST_TEXT);
        register_goal(mission, goal, text);
    }
}

extern "C" void RegisterGoal_1065(Mission *mission, int goal, const char *key, int value1)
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
