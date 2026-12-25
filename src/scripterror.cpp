// The script natives' error reports. Each prints one of the original's
// messages on the game's console (print_console), naming the object the
// native was given and the native, then the native's own arguments; the
// suffix says their kinds (I: %d, S: %s, X: %08X). __stdcall: they return
// with ret N. ReportScriptError_X2 is given three more arguments than its
// message prints, and passes them on.

#include "scripterror.h"

// The console: prints a printf-style message
extern "C" void print_console(const char *format, ...);

// The messages' formats, the original's (config/symbols.tsv)
extern "C" const char g_script_error_is_format[];
extern "C" const char g_script_error_s_format[];
extern "C" const char g_script_error_i_format[];
extern "C" const char g_script_error_v_format[];
extern "C" const char g_script_error_ii_format[];
extern "C" const char g_script_error_iii_format[];
extern "C" const char g_script_error_iiiii_format[];
extern "C" const char g_script_error_iiiiii_format[];
extern "C" const char g_script_error_iiiiiii_format[];
extern "C" const char g_script_error_iiiiiiii_format[];
extern "C" const char g_script_error_iiiiiiiii_format[];
extern "C" const char g_script_error_x_format[];
extern "C" const char g_script_error_xx_format[];
extern "C" const char g_script_error_si_format[];
extern "C" const char g_script_error_siiiii_format[];

extern "C" void __stdcall ReportScriptError_IS(const char *name, const void *object, int number, const char *text)
{
    print_console(g_script_error_is_format, object, name, number, text);
}

extern "C" void __stdcall ReportScriptError_S(const char *name, const void *object, const char *text)
{
    print_console(g_script_error_s_format, object, name, text);
}

extern "C" void __stdcall ReportScriptError_I(const char *name, const void *object, int number)
{
    print_console(g_script_error_i_format, object, name, number);
}

extern "C" void __stdcall ReportScriptError_V(const char *name, const void *object)
{
    print_console(g_script_error_v_format, object, name);
}

extern "C" void __stdcall ReportScriptError_II(const char *name, const void *object, int a, int b)
{
    print_console(g_script_error_ii_format, object, name, a, b);
}

extern "C" void __stdcall ReportScriptError_III(const char *name, const void *object, int a, int b, int c)
{
    print_console(g_script_error_iii_format, object, name, a, b, c);
}

extern "C" void __stdcall ReportScriptError_IIIII(const char *name, const void *object, int a, int b, int c, int d, int e)
{
    print_console(g_script_error_iiiii_format, object, name, a, b, c, d, e);
}

extern "C" void __stdcall ReportScriptError_IIIIII(const char *name, const void *object, int a, int b, int c, int d, int e, int f)
{
    print_console(g_script_error_iiiiii_format, object, name, a, b, c, d, e, f);
}

extern "C" void __stdcall ReportScriptError_IIIIIII(const char *name, const void *object, int a, int b, int c, int d, int e, int f, int g)
{
    print_console(g_script_error_iiiiiii_format, object, name, a, b, c, d, e, f, g);
}

extern "C" void __stdcall ReportScriptError_IIIIIIII(const char *name, const void *object, int a, int b, int c, int d, int e, int f, int g, int h)
{
    print_console(g_script_error_iiiiiiii_format, object, name, a, b, c, d, e, f, g, h);
}

extern "C" void __stdcall ReportScriptError_IIIIIIIII(const char *name, const void *object, int a, int b, int c, int d, int e, int f, int g, int h, int i)
{
    print_console(g_script_error_iiiiiiiii_format, object, name, a, b, c, d, e, f, g, h, i);
}

extern "C" void __stdcall ReportScriptError_X(const char *name, const void *object, unsigned value)
{
    print_console(g_script_error_x_format, object, name, value);
}

extern "C" void __stdcall ReportScriptError_X2(const char *name, const void *object, unsigned value, int extra1, int extra2, int extra3)
{
    print_console(g_script_error_x_format, object, name, value, extra1, extra2, extra3);
}

extern "C" void __stdcall ReportScriptError_XX(const char *name, const void *object, unsigned a, unsigned b)
{
    print_console(g_script_error_xx_format, object, name, a, b);
}

extern "C" void __stdcall ReportScriptError_SI(const char *name, const void *object, const char *text, int number)
{
    print_console(g_script_error_si_format, object, name, text, number);
}

extern "C" void __stdcall ReportScriptError_SIIIII(const char *name, const void *object, const char *text, int a, int b, int c, int d, int e)
{
    print_console(g_script_error_siiiii_format, object, name, text, a, b, c, d, e);
}
