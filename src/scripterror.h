// The script natives' error reports (src/scripterror.cpp)
#ifndef E2150_SCRIPTERROR_H
#define E2150_SCRIPTERROR_H

extern "C" void __stdcall ReportScriptError_IS(const char *name, const void *object, int number, const char *text);
extern "C" void __stdcall ReportScriptError_S(const char *name, const void *object, const char *text);
extern "C" void __stdcall ReportScriptError_I(const char *name, const void *object, int number);
extern "C" void __stdcall ReportScriptError_V(const char *name, const void *object);
extern "C" void __stdcall ReportScriptError_II(const char *name, const void *object, int a, int b);
extern "C" void __stdcall ReportScriptError_III(const char *name, const void *object, int a, int b, int c);
extern "C" void __stdcall ReportScriptError_IIIII(const char *name, const void *object, int a, int b, int c, int d, int e);
extern "C" void __stdcall ReportScriptError_IIIIII(const char *name, const void *object, int a, int b, int c, int d, int e, int f);
extern "C" void __stdcall ReportScriptError_IIIIIII(const char *name, const void *object, int a, int b, int c, int d, int e, int f, int g);
extern "C" void __stdcall ReportScriptError_IIIIIIII(const char *name, const void *object, int a, int b, int c, int d, int e, int f, int g, int h);
extern "C" void __stdcall ReportScriptError_IIIIIIIII(const char *name, const void *object, int a, int b, int c, int d, int e, int f, int g, int h, int i);
extern "C" void __stdcall ReportScriptError_X(const char *name, const void *object, unsigned value);
extern "C" void __stdcall ReportScriptError_X2(const char *name, const void *object, unsigned value, int extra1, int extra2, int extra3);
extern "C" void __stdcall ReportScriptError_XX(const char *name, const void *object, unsigned a, unsigned b);
extern "C" void __stdcall ReportScriptError_SI(const char *name, const void *object, const char *text, int number);
extern "C" void __stdcall ReportScriptError_SIIIII(const char *name, const void *object, const char *text, int a, int b, int c, int d, int e);

#endif
