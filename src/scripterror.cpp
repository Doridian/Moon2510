// The script natives' error reports. Each prints one of the original's
// messages on the game's console (FUN_00619740), naming the object the
// native was given and the native, then the native's own arguments; the
// suffix says their kinds (I: %d, S: %s, X: %08X). __stdcall: they return
// with ret N. ReportScriptError_X2 is given three more arguments than its
// message prints, and passes them on.

#include "scripterror.h"

// The console: prints a printf-style message
extern "C" void FUN_00619740(const char *format, ...);

// The messages' formats, the original's (config/symbols.tsv)
extern "C" const char DAT_0075488c[];
extern "C" const char DAT_007548b4[];
extern "C" const char DAT_007548dc[];
extern "C" const char DAT_00754900[];
extern "C" const char DAT_00754924[];
extern "C" const char DAT_0075494c[];
extern "C" const char DAT_00754978[];
extern "C" const char DAT_007549a8[];
extern "C" const char DAT_007549dc[];
extern "C" const char DAT_00754a14[];
extern "C" const char DAT_00754a4c[];
extern "C" const char DAT_00754a88[];
extern "C" const char DAT_00754ab0[];
extern "C" const char DAT_00754adc[];
extern "C" const char DAT_00754b04[];

extern "C" void __stdcall ReportScriptError_IS(const char *name, const void *object, int number, const char *text)
{
    FUN_00619740(DAT_0075488c, object, name, number, text);
}

extern "C" void __stdcall ReportScriptError_S(const char *name, const void *object, const char *text)
{
    FUN_00619740(DAT_007548b4, object, name, text);
}

extern "C" void __stdcall ReportScriptError_I(const char *name, const void *object, int number)
{
    FUN_00619740(DAT_007548dc, object, name, number);
}

extern "C" void __stdcall ReportScriptError_V(const char *name, const void *object)
{
    FUN_00619740(DAT_00754900, object, name);
}

extern "C" void __stdcall ReportScriptError_II(const char *name, const void *object, int a, int b)
{
    FUN_00619740(DAT_00754924, object, name, a, b);
}

extern "C" void __stdcall ReportScriptError_III(const char *name, const void *object, int a, int b, int c)
{
    FUN_00619740(DAT_0075494c, object, name, a, b, c);
}

extern "C" void __stdcall ReportScriptError_IIIII(const char *name, const void *object, int a, int b, int c, int d, int e)
{
    FUN_00619740(DAT_00754978, object, name, a, b, c, d, e);
}

extern "C" void __stdcall ReportScriptError_IIIIII(const char *name, const void *object, int a, int b, int c, int d, int e, int f)
{
    FUN_00619740(DAT_007549a8, object, name, a, b, c, d, e, f);
}

extern "C" void __stdcall ReportScriptError_IIIIIII(const char *name, const void *object, int a, int b, int c, int d, int e, int f, int g)
{
    FUN_00619740(DAT_007549dc, object, name, a, b, c, d, e, f, g);
}

extern "C" void __stdcall ReportScriptError_IIIIIIII(const char *name, const void *object, int a, int b, int c, int d, int e, int f, int g, int h)
{
    FUN_00619740(DAT_00754a14, object, name, a, b, c, d, e, f, g, h);
}

extern "C" void __stdcall ReportScriptError_IIIIIIIII(const char *name, const void *object, int a, int b, int c, int d, int e, int f, int g, int h, int i)
{
    FUN_00619740(DAT_00754a4c, object, name, a, b, c, d, e, f, g, h, i);
}

extern "C" void __stdcall ReportScriptError_X(const char *name, const void *object, unsigned value)
{
    FUN_00619740(DAT_00754a88, object, name, value);
}

extern "C" void __stdcall ReportScriptError_X2(const char *name, const void *object, unsigned value, int extra1, int extra2, int extra3)
{
    FUN_00619740(DAT_00754a88, object, name, value, extra1, extra2, extra3);
}

extern "C" void __stdcall ReportScriptError_XX(const char *name, const void *object, unsigned a, unsigned b)
{
    FUN_00619740(DAT_00754ab0, object, name, a, b);
}

extern "C" void __stdcall ReportScriptError_SI(const char *name, const void *object, const char *text, int number)
{
    FUN_00619740(DAT_00754adc, object, name, text, number);
}

extern "C" void __stdcall ReportScriptError_SIIIII(const char *name, const void *object, const char *text, int a, int b, int c, int d, int e)
{
    FUN_00619740(DAT_00754b04, object, name, text, a, b, c, d, e);
}
