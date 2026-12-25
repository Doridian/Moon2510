// The SetConsoleText2 and SetConsoleTextCol2 overloads (docs/HOOK.md, "The
// formatted texts"): the format and up to six more arguments, strings as
// they are and integers in decimal (int_to_text), to translate; then the text,
// and SetConsoleTextCol2's colour, to the console in the mission's level.
// Written by a script from the natives' bindings.
#include <windows.h>
#include "mission.h"
#include "game.h"
#include "scripterror.h"

extern "C" const char g_set_console_text2_name[];  // SetConsoleText2
extern "C" const char g_set_console_text_col2_name[];  // SetConsoleTextCol2

extern "C" void __stdcall SetConsoleText2_481(Mission *mission, const char *key,
                                              const WCHAR *value1, const WCHAR *value2,
                                              const WCHAR *value3, const WCHAR *value4,
                                              const WCHAR *value5, const WCHAR *value6)
{
    if (key) {
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4, value5, value6, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_482(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_483(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_484(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_485(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_486(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_487(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_488(Mission *mission, const char *key,
                                              const WCHAR *value1, const WCHAR *value2,
                                              const WCHAR *value3, int value4, int value5,
                                              int value6)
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_489(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_490(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_491(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_492(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_493(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_494(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_495(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_496(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_497(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_498(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_499(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_500(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_501(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_502(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_503(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_504(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_505(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_506(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_507(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_508(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_509(Mission *mission, const char *key,
                                              const WCHAR *value1, int value2, int value3,
                                              int value4, const WCHAR *value5, const WCHAR *value6)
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_510(Mission *mission, const char *key,
                                              const WCHAR *value1, int value2, int value3,
                                              int value4, const WCHAR *value5, int value6)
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_511(Mission *mission, const char *key,
                                              const WCHAR *value1, int value2, int value3,
                                              int value4, int value5, const WCHAR *value6)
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_512(Mission *mission, const char *key,
                                              const WCHAR *value1, int value2, int value3,
                                              int value4, int value5, int value6)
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_513(Mission *mission, const char *key, int value1,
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_514(Mission *mission, const char *key, int value1,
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_515(Mission *mission, const char *key, int value1,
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_516(Mission *mission, const char *key, int value1,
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_517(Mission *mission, const char *key, int value1,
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_518(Mission *mission, const char *key, int value1,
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_519(Mission *mission, const char *key, int value1,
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_520(Mission *mission, const char *key, int value1,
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_521(Mission *mission, const char *key, int value1,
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_522(Mission *mission, const char *key, int value1,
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_523(Mission *mission, const char *key, int value1,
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_524(Mission *mission, const char *key, int value1,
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_525(Mission *mission, const char *key, int value1,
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_526(Mission *mission, const char *key, int value1,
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_527(Mission *mission, const char *key, int value1,
                                              const WCHAR *value2, int value3, int value4,
                                              int value5, const WCHAR *value6)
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_528(Mission *mission, const char *key, int value1,
                                              const WCHAR *value2, int value3, int value4,
                                              int value5, int value6)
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_529(Mission *mission, const char *key, int value1,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_530(Mission *mission, const char *key, int value1,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_531(Mission *mission, const char *key, int value1,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_532(Mission *mission, const char *key, int value1,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_533(Mission *mission, const char *key, int value1,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_534(Mission *mission, const char *key, int value1,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_535(Mission *mission, const char *key, int value1,
                                              int value2, const WCHAR *value3, int value4,
                                              int value5, const WCHAR *value6)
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_536(Mission *mission, const char *key, int value1,
                                              int value2, const WCHAR *value3, int value4,
                                              int value5, int value6)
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_537(Mission *mission, const char *key, int value1,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_538(Mission *mission, const char *key, int value1,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_539(Mission *mission, const char *key, int value1,
                                              int value2, int value3, const WCHAR *value4,
                                              int value5, const WCHAR *value6)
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_540(Mission *mission, const char *key, int value1,
                                              int value2, int value3, const WCHAR *value4,
                                              int value5, int value6)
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_541(Mission *mission, const char *key, int value1,
                                              int value2, int value3, int value4,
                                              const WCHAR *value5, const WCHAR *value6)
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_542(Mission *mission, const char *key, int value1,
                                              int value2, int value3, int value4,
                                              const WCHAR *value5, int value6)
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_543(Mission *mission, const char *key, int value1,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_544(Mission *mission, const char *key, int value1,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_545(Mission *mission, const char *key,
                                              const WCHAR *value1, const WCHAR *value2,
                                              const WCHAR *value3, const WCHAR *value4,
                                              const WCHAR *value5)
{
    if (key) {
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4, value5, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_546(Mission *mission, const char *key,
                                              const WCHAR *value1, const WCHAR *value2,
                                              const WCHAR *value3, const WCHAR *value4, int value5)
{
    if (key) {
        WCHAR value5_text[12];
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4, value5_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_547(Mission *mission, const char *key,
                                              const WCHAR *value1, const WCHAR *value2,
                                              const WCHAR *value3, int value4, const WCHAR *value5)
{
    if (key) {
        WCHAR value4_text[12];
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4_text, value5, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_548(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_549(Mission *mission, const char *key,
                                              const WCHAR *value1, const WCHAR *value2, int value3,
                                              const WCHAR *value4, const WCHAR *value5)
{
    if (key) {
        WCHAR value3_text[12];
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, value4, value5, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_550(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_551(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_552(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_553(Mission *mission, const char *key,
                                              const WCHAR *value1, int value2, const WCHAR *value3,
                                              const WCHAR *value4, const WCHAR *value5)
{
    if (key) {
        WCHAR value2_text[12];
        int_to_text(value2, value2_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, value4, value5, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_554(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_555(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_556(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_557(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_558(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_559(Mission *mission, const char *key,
                                              const WCHAR *value1, int value2, int value3,
                                              int value4, const WCHAR *value5)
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_560(Mission *mission, const char *key,
                                              const WCHAR *value1, int value2, int value3,
                                              int value4, int value5)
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_561(Mission *mission, const char *key, int value1,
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_562(Mission *mission, const char *key, int value1,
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_563(Mission *mission, const char *key, int value1,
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_564(Mission *mission, const char *key, int value1,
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_565(Mission *mission, const char *key, int value1,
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_566(Mission *mission, const char *key, int value1,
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_567(Mission *mission, const char *key, int value1,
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_568(Mission *mission, const char *key, int value1,
                                              const WCHAR *value2, int value3, int value4,
                                              int value5)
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_569(Mission *mission, const char *key, int value1,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_570(Mission *mission, const char *key, int value1,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_571(Mission *mission, const char *key, int value1,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_572(Mission *mission, const char *key, int value1,
                                              int value2, const WCHAR *value3, int value4,
                                              int value5)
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_573(Mission *mission, const char *key, int value1,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_574(Mission *mission, const char *key, int value1,
                                              int value2, int value3, const WCHAR *value4,
                                              int value5)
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_575(Mission *mission, const char *key, int value1,
                                              int value2, int value3, int value4,
                                              const WCHAR *value5)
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_576(Mission *mission, const char *key, int value1,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_577(Mission *mission, const char *key,
                                              const WCHAR *value1, const WCHAR *value2,
                                              const WCHAR *value3, const WCHAR *value4)
{
    if (key) {
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_578(Mission *mission, const char *key,
                                              const WCHAR *value1, const WCHAR *value2,
                                              const WCHAR *value3, int value4)
{
    if (key) {
        WCHAR value4_text[12];
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_579(Mission *mission, const char *key,
                                              const WCHAR *value1, const WCHAR *value2, int value3,
                                              const WCHAR *value4)
{
    if (key) {
        WCHAR value3_text[12];
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, value4, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_580(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_581(Mission *mission, const char *key,
                                              const WCHAR *value1, int value2, const WCHAR *value3,
                                              const WCHAR *value4)
{
    if (key) {
        WCHAR value2_text[12];
        int_to_text(value2, value2_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, value4, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_582(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_583(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_584(Mission *mission, const char *key,
                                              const WCHAR *value1, int value2, int value3,
                                              int value4)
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_585(Mission *mission, const char *key, int value1,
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_586(Mission *mission, const char *key, int value1,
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_587(Mission *mission, const char *key, int value1,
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_588(Mission *mission, const char *key, int value1,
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_589(Mission *mission, const char *key, int value1,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_590(Mission *mission, const char *key, int value1,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_591(Mission *mission, const char *key, int value1,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_592(Mission *mission, const char *key, int value1,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_593(Mission *mission, const char *key,
                                              const WCHAR *value1, const WCHAR *value2,
                                              const WCHAR *value3)
{
    if (key) {
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_594(Mission *mission, const char *key,
                                              const WCHAR *value1, const WCHAR *value2, int value3)
{
    if (key) {
        WCHAR value3_text[12];
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_595(Mission *mission, const char *key,
                                              const WCHAR *value1, int value2, const WCHAR *value3)
{
    if (key) {
        WCHAR value2_text[12];
        int_to_text(value2, value2_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_596(Mission *mission, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_597(Mission *mission, const char *key, int value1,
                                              const WCHAR *value2, const WCHAR *value3)
{
    if (key) {
        WCHAR value1_text[12];
        int_to_text(value1, value1_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_598(Mission *mission, const char *key, int value1,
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
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_599(Mission *mission, const char *key, int value1,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_600(Mission *mission, const char *key, int value1,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_601(Mission *mission, const char *key,
                                              const WCHAR *value1, const WCHAR *value2)
{
    if (key) {
        WideText text;
        text.init();
        translate(&text, key, value1, value2, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_602(Mission *mission, const char *key,
                                              const WCHAR *value1, int value2)
{
    if (key) {
        WCHAR value2_text[12];
        int_to_text(value2, value2_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_603(Mission *mission, const char *key, int value1,
                                              const WCHAR *value2)
{
    if (key) {
        WCHAR value1_text[12];
        int_to_text(value1, value1_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_604(Mission *mission, const char *key, int value1,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_605(Mission *mission, const char *key,
                                              const WCHAR *value1)
{
    if (key) {
        WideText text;
        text.init();
        translate(&text, key, value1, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleText2_606(Mission *mission, const char *key, int value1)
{
    if (key) {
        WCHAR value1_text[12];
        int_to_text(value1, value1_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_console_text(mission->level, chars);
        else
            ReportScriptError_V(g_set_console_text2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1009(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, const WCHAR *value2,
                                                  const WCHAR *value3, const WCHAR *value4,
                                                  const WCHAR *value5, const WCHAR *value6)
{
    if (key) {
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4, value5, value6, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1010(Mission *mission, int colour, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1011(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, const WCHAR *value2,
                                                  const WCHAR *value3, const WCHAR *value4,
                                                  int value5, const WCHAR *value6)
{
    if (key) {
        WCHAR value5_text[12];
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4, value5_text, value6, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1012(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, const WCHAR *value2,
                                                  const WCHAR *value3, const WCHAR *value4,
                                                  int value5, int value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1013(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, const WCHAR *value2,
                                                  const WCHAR *value3, int value4,
                                                  const WCHAR *value5, const WCHAR *value6)
{
    if (key) {
        WCHAR value4_text[12];
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4_text, value5, value6, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1014(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, const WCHAR *value2,
                                                  const WCHAR *value3, int value4,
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1015(Mission *mission, int colour, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1016(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, const WCHAR *value2,
                                                  const WCHAR *value3, int value4, int value5,
                                                  int value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1017(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, const WCHAR *value2,
                                                  int value3, const WCHAR *value4,
                                                  const WCHAR *value5, const WCHAR *value6)
{
    if (key) {
        WCHAR value3_text[12];
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, value4, value5, value6, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1018(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, const WCHAR *value2,
                                                  int value3, const WCHAR *value4,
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1019(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, const WCHAR *value2,
                                                  int value3, const WCHAR *value4, int value5,
                                                  const WCHAR *value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1020(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, const WCHAR *value2,
                                                  int value3, const WCHAR *value4, int value5,
                                                  int value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1021(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, const WCHAR *value2,
                                                  int value3, int value4, const WCHAR *value5,
                                                  const WCHAR *value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1022(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, const WCHAR *value2,
                                                  int value3, int value4, const WCHAR *value5,
                                                  int value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1023(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, const WCHAR *value2,
                                                  int value3, int value4, int value5,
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1024(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, const WCHAR *value2,
                                                  int value3, int value4, int value5, int value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1025(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, int value2,
                                                  const WCHAR *value3, const WCHAR *value4,
                                                  const WCHAR *value5, const WCHAR *value6)
{
    if (key) {
        WCHAR value2_text[12];
        int_to_text(value2, value2_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, value4, value5, value6, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1026(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, int value2,
                                                  const WCHAR *value3, const WCHAR *value4,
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1027(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, int value2,
                                                  const WCHAR *value3, const WCHAR *value4,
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1028(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, int value2,
                                                  const WCHAR *value3, const WCHAR *value4,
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1029(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, int value2,
                                                  const WCHAR *value3, int value4,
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1030(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, int value2,
                                                  const WCHAR *value3, int value4,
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1031(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, int value2,
                                                  const WCHAR *value3, int value4, int value5,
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1032(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, int value2,
                                                  const WCHAR *value3, int value4, int value5,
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1033(Mission *mission, int colour, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1034(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, int value2, int value3,
                                                  const WCHAR *value4, const WCHAR *value5,
                                                  int value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1035(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, int value2, int value3,
                                                  const WCHAR *value4, int value5,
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1036(Mission *mission, int colour, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1037(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, int value2, int value3,
                                                  int value4, const WCHAR *value5,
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1038(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, int value2, int value3,
                                                  int value4, const WCHAR *value5, int value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1039(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, int value2, int value3,
                                                  int value4, int value5, const WCHAR *value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1040(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, int value2, int value3,
                                                  int value4, int value5, int value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1041(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2,
                                                  const WCHAR *value3, const WCHAR *value4,
                                                  const WCHAR *value5, const WCHAR *value6)
{
    if (key) {
        WCHAR value1_text[12];
        int_to_text(value1, value1_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3, value4, value5, value6, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1042(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2,
                                                  const WCHAR *value3, const WCHAR *value4,
                                                  const WCHAR *value5, int value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1043(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2,
                                                  const WCHAR *value3, const WCHAR *value4,
                                                  int value5, const WCHAR *value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1044(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2,
                                                  const WCHAR *value3, const WCHAR *value4,
                                                  int value5, int value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1045(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2,
                                                  const WCHAR *value3, int value4,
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1046(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2,
                                                  const WCHAR *value3, int value4,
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1047(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2,
                                                  const WCHAR *value3, int value4, int value5,
                                                  const WCHAR *value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1048(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2,
                                                  const WCHAR *value3, int value4, int value5,
                                                  int value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1049(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2, int value3,
                                                  const WCHAR *value4, const WCHAR *value5,
                                                  const WCHAR *value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1050(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2, int value3,
                                                  const WCHAR *value4, const WCHAR *value5,
                                                  int value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1051(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2, int value3,
                                                  const WCHAR *value4, int value5,
                                                  const WCHAR *value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1052(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2, int value3,
                                                  const WCHAR *value4, int value5, int value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1053(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2, int value3,
                                                  int value4, const WCHAR *value5,
                                                  const WCHAR *value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1054(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2, int value3,
                                                  int value4, const WCHAR *value5, int value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1055(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2, int value3,
                                                  int value4, int value5, const WCHAR *value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1056(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2, int value3,
                                                  int value4, int value5, int value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1057(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, const WCHAR *value3,
                                                  const WCHAR *value4, const WCHAR *value5,
                                                  const WCHAR *value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1058(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, const WCHAR *value3,
                                                  const WCHAR *value4, const WCHAR *value5,
                                                  int value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1059(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, const WCHAR *value3,
                                                  const WCHAR *value4, int value5,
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1060(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, const WCHAR *value3,
                                                  const WCHAR *value4, int value5, int value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1061(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, const WCHAR *value3,
                                                  int value4, const WCHAR *value5,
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1062(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, const WCHAR *value3,
                                                  int value4, const WCHAR *value5, int value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1063(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, const WCHAR *value3,
                                                  int value4, int value5, const WCHAR *value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1064(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, const WCHAR *value3,
                                                  int value4, int value5, int value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1065(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, int value3,
                                                  const WCHAR *value4, const WCHAR *value5,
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1066(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, int value3,
                                                  const WCHAR *value4, const WCHAR *value5,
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1067(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, int value3,
                                                  const WCHAR *value4, int value5,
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1068(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, int value3,
                                                  const WCHAR *value4, int value5, int value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1069(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, int value3, int value4,
                                                  const WCHAR *value5, const WCHAR *value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1070(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, int value3, int value4,
                                                  const WCHAR *value5, int value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1071(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, int value3, int value4,
                                                  int value5, const WCHAR *value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1072(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, int value3, int value4,
                                                  int value5, int value6)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1073(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, const WCHAR *value2,
                                                  const WCHAR *value3, const WCHAR *value4,
                                                  const WCHAR *value5)
{
    if (key) {
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4, value5, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1074(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, const WCHAR *value2,
                                                  const WCHAR *value3, const WCHAR *value4,
                                                  int value5)
{
    if (key) {
        WCHAR value5_text[12];
        int_to_text(value5, value5_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4, value5_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1075(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, const WCHAR *value2,
                                                  const WCHAR *value3, int value4,
                                                  const WCHAR *value5)
{
    if (key) {
        WCHAR value4_text[12];
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4_text, value5, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1076(Mission *mission, int colour, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1077(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, const WCHAR *value2,
                                                  int value3, const WCHAR *value4,
                                                  const WCHAR *value5)
{
    if (key) {
        WCHAR value3_text[12];
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, value4, value5, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1078(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, const WCHAR *value2,
                                                  int value3, const WCHAR *value4, int value5)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1079(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, const WCHAR *value2,
                                                  int value3, int value4, const WCHAR *value5)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1080(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, const WCHAR *value2,
                                                  int value3, int value4, int value5)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1081(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, int value2,
                                                  const WCHAR *value3, const WCHAR *value4,
                                                  const WCHAR *value5)
{
    if (key) {
        WCHAR value2_text[12];
        int_to_text(value2, value2_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, value4, value5, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1082(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, int value2,
                                                  const WCHAR *value3, const WCHAR *value4,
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1083(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, int value2,
                                                  const WCHAR *value3, int value4,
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1084(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, int value2,
                                                  const WCHAR *value3, int value4, int value5)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1085(Mission *mission, int colour, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1086(Mission *mission, int colour, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1087(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, int value2, int value3,
                                                  int value4, const WCHAR *value5)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1088(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, int value2, int value3,
                                                  int value4, int value5)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1089(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2,
                                                  const WCHAR *value3, const WCHAR *value4,
                                                  const WCHAR *value5)
{
    if (key) {
        WCHAR value1_text[12];
        int_to_text(value1, value1_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3, value4, value5, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1090(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2,
                                                  const WCHAR *value3, const WCHAR *value4,
                                                  int value5)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1091(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2,
                                                  const WCHAR *value3, int value4,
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1092(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2,
                                                  const WCHAR *value3, int value4, int value5)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1093(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2, int value3,
                                                  const WCHAR *value4, const WCHAR *value5)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1094(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2, int value3,
                                                  const WCHAR *value4, int value5)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1095(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2, int value3,
                                                  int value4, const WCHAR *value5)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1096(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2, int value3,
                                                  int value4, int value5)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1097(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, const WCHAR *value3,
                                                  const WCHAR *value4, const WCHAR *value5)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1098(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, const WCHAR *value3,
                                                  const WCHAR *value4, int value5)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1099(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, const WCHAR *value3,
                                                  int value4, const WCHAR *value5)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1100(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, const WCHAR *value3,
                                                  int value4, int value5)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1101(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, int value3,
                                                  const WCHAR *value4, const WCHAR *value5)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1102(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, int value3,
                                                  const WCHAR *value4, int value5)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1103(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, int value3, int value4,
                                                  const WCHAR *value5)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1104(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, int value3, int value4,
                                                  int value5)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1105(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, const WCHAR *value2,
                                                  const WCHAR *value3, const WCHAR *value4)
{
    if (key) {
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1106(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, const WCHAR *value2,
                                                  const WCHAR *value3, int value4)
{
    if (key) {
        WCHAR value4_text[12];
        int_to_text(value4, value4_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, value4_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1107(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, const WCHAR *value2,
                                                  int value3, const WCHAR *value4)
{
    if (key) {
        WCHAR value3_text[12];
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, value4, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1108(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, const WCHAR *value2,
                                                  int value3, int value4)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1109(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, int value2,
                                                  const WCHAR *value3, const WCHAR *value4)
{
    if (key) {
        WCHAR value2_text[12];
        int_to_text(value2, value2_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, value4, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1110(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, int value2,
                                                  const WCHAR *value3, int value4)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1111(Mission *mission, int colour, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1112(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, int value2, int value3,
                                                  int value4)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1113(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2,
                                                  const WCHAR *value3, const WCHAR *value4)
{
    if (key) {
        WCHAR value1_text[12];
        int_to_text(value1, value1_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3, value4, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1114(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2,
                                                  const WCHAR *value3, int value4)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1115(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2, int value3,
                                                  const WCHAR *value4)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1116(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2, int value3,
                                                  int value4)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1117(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, const WCHAR *value3,
                                                  const WCHAR *value4)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1118(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, const WCHAR *value3,
                                                  int value4)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1119(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, int value3,
                                                  const WCHAR *value4)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1120(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, int value3, int value4)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1121(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, const WCHAR *value2,
                                                  const WCHAR *value3)
{
    if (key) {
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1122(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, const WCHAR *value2,
                                                  int value3)
{
    if (key) {
        WCHAR value3_text[12];
        int_to_text(value3, value3_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2, value3_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1123(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, int value2,
                                                  const WCHAR *value3)
{
    if (key) {
        WCHAR value2_text[12];
        int_to_text(value2, value2_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, value3, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1124(Mission *mission, int colour, const char *key,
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
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1125(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2,
                                                  const WCHAR *value3)
{
    if (key) {
        WCHAR value1_text[12];
        int_to_text(value1, value1_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, value3, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1126(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2, int value3)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1127(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, const WCHAR *value3)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1128(Mission *mission, int colour, const char *key,
                                                  int value1, int value2, int value3)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1129(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, const WCHAR *value2)
{
    if (key) {
        WideText text;
        text.init();
        translate(&text, key, value1, value2, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1130(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1, int value2)
{
    if (key) {
        WCHAR value2_text[12];
        int_to_text(value2, value2_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1, value2_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1131(Mission *mission, int colour, const char *key,
                                                  int value1, const WCHAR *value2)
{
    if (key) {
        WCHAR value1_text[12];
        int_to_text(value1, value1_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, value2, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1132(Mission *mission, int colour, const char *key,
                                                  int value1, int value2)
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
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1133(Mission *mission, int colour, const char *key,
                                                  const WCHAR *value1)
{
    if (key) {
        WideText text;
        text.init();
        translate(&text, key, value1, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}

extern "C" void __stdcall SetConsoleTextCol2_1134(Mission *mission, int colour, const char *key,
                                                  int value1)
{
    if (key) {
        WCHAR value1_text[12];
        int_to_text(value1, value1_text, 10);
        WideText text;
        text.init();
        translate(&text, key, value1_text, LAST_TEXT);
        const WCHAR *chars = text.buffer->text;
        if (mission)
            g_interface->set_coloured_console_text(mission->level, colour, chars);
        else
            ReportScriptError_V(g_set_console_text_col2_name, 0);
        text.release();
    }
}
