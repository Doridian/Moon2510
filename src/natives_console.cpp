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

extern "C" void __stdcall SetConsoleText2_688(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_689(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_690(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_691(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_692(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_693(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_694(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_695(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_696(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_697(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_698(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_699(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_700(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_701(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_702(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_703(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_704(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_705(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_706(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_707(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_708(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_709(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_710(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_711(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_712(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_713(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_714(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_715(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_716(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_717(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_718(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_719(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_720(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_721(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_722(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_723(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_724(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_725(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_726(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_727(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_728(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_729(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_730(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_731(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_732(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_733(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_734(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_735(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_736(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_737(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_738(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_739(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_740(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_741(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_742(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_743(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_744(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_745(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_746(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_747(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_748(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_749(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_750(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_751(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_752(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_753(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_754(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_755(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_756(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_757(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_758(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_759(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_760(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_761(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_762(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_763(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_764(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_765(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_766(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_767(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_768(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_769(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_770(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_771(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_772(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_773(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_774(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_775(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_776(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_777(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_778(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_779(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_780(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_781(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_782(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_783(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_784(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_785(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_786(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_787(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_788(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_789(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_790(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_791(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_792(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_793(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_794(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_795(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_796(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_797(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_798(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_799(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_800(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_801(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_802(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_803(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_804(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_805(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_806(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_807(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_808(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_809(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_810(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_811(Mission *mission, const char *key, int value1,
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

extern "C" void __stdcall SetConsoleText2_812(Mission *mission, const char *key,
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

extern "C" void __stdcall SetConsoleText2_813(Mission *mission, const char *key, int value1)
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

extern "C" void __stdcall SetConsoleTextCol2_562(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_563(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_564(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_565(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_566(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_567(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_568(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_569(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_570(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_571(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_572(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_573(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_574(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_575(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_576(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_577(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_578(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_579(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_580(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_581(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_582(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_583(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_584(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_585(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_586(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_587(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_588(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_589(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_590(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_591(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_592(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_593(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_594(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_595(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_596(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_597(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_598(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_599(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_600(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_601(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_602(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_603(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_604(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_605(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_606(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_607(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_608(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_609(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_610(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_611(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_612(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_613(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_614(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_615(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_616(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_617(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_618(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_619(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_620(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_621(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_622(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_623(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_624(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_625(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_626(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_627(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_628(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_629(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_630(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_631(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_632(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_633(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_634(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_635(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_636(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_637(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_638(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_639(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_640(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_641(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_642(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_643(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_644(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_645(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_646(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_647(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_648(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_649(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_650(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_651(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_652(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_653(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_654(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_655(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_656(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_657(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_658(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_659(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_660(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_661(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_662(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_663(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_664(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_665(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_666(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_667(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_668(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_669(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_670(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_671(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_672(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_673(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_674(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_675(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_676(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_677(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_678(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_679(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_680(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_681(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_682(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_683(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_684(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_685(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_686(Mission *mission, int colour, const char *key,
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

extern "C" void __stdcall SetConsoleTextCol2_687(Mission *mission, int colour, const char *key,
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
