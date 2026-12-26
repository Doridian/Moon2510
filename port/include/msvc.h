// What VC6's dialect has and clang and gcc don't, for src/ built natively
// (docs/PORT.md). Included before every file of src/ (-include). Ours,
// written from what src/ uses.
#ifndef MOON_MSVC_H
#define MOON_MSVC_H

// The standard headers first: what's defined below isn't meant for them
#include <ctype.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <wchar.h>
#include <new>

#ifdef _WIN32
#include "windows_names.h"
#endif

// Before the name of a C function that a class's table has among its members: it takes
// the object as they do. For tools/port.py, which reads it from the source
#define OBJECT_FIRST

#define __int64 long long

// VC6's goes up a word at a time, and MFC's arrays move their elements down
// with it over themselves
#define memcpy memmove
#define __assume(what) ((what) ? (void)0 : __builtin_unreachable())

// Structured exceptions: nothing in the port catches a fault. The handler's
// block is compiled and never run (docs/PORT.md, "Faults caught")
#undef __try                            // libstdc++ has one of its own
#define __try if (true)
#define __except(filter) else

// A name of the C library's that src/ has for its own
#define random moon_random

#ifdef _WIN32                           // whose C library has these three as well: ours all the same
#define _memicmp moon_memicmp
#define _snprintf moon_snprintf
#define _vsnprintf moon_vsnprintf
#endif

// VC6's C runtime by its own names
#define _stricmp strcasecmp
#define _strnicmp strncasecmp
extern "C" int _memicmp(const void *a, const void *b, size_t size);

// Its formatting returns -1 where the text doesn't fit and leaves it without
// an end, so these aren't snprintf
extern "C" int _snprintf(char *text, size_t size, const char *format, ...);
extern "C" int _vsnprintf(char *text, size_t size, const char *format, va_list arguments);

// VC6 copies upwards, word by word, and the arrays that lose an element rely
// on it: a copy down over itself is right. memcpy here may go any way
#include <string.h>
#define memcpy memmove

// A text goes down over itself, too: a line whose leading spaces are taken off.
// glibc's strcpy mixes up one of 32 characters and more. (MinGW's intrin.h, which SDL
// includes, declares strcpy once more, as C's)
extern "C" inline char *moon_strcpy(char *to, const char *from)
{
    return (char *)memmove(to, from, strlen(from) + 1);
}
#define strcpy moon_strcpy

// The simulation relies on what these two give (port/runtime/crt.cpp)
extern "C" int moon_rand();
extern "C" void moon_srand(unsigned seed);
extern "C" void moon_qsort(void *base, size_t count, size_t size,
                           int (*compare)(const void *, const void *));
#include <cstdlib>              // (it undoes such names)
namespace std { using ::moon_rand; }    // the library's templates mean this one by it
#define rand moon_rand
#undef RAND_MAX
#define RAND_MAX 0x7fff
#define srand moon_srand
#define qsort moon_qsort

// The x87's fistp to 32 bits, which the original has inline: the nearest whole
// number, and 0x80000000 for what doesn't fit and for no number. (lrintf's long
// has 64 bits on 64-bit Linux, and its lower half would be another number.)
inline int moon_fistp(float value)
{
    return value >= -2147483648.0f && value < 2147483648.0f ? (int)lrintf(value) : INT_MIN;
}

// Its functions over 16-bit characters. The C library's take 32-bit ones,
// so they get names of our own (port/runtime/wide.cpp)
extern "C" {
size_t moon_wcslen(const wchar_t *text);
int moon_wcscmp(const wchar_t *a, const wchar_t *b);
int moon_wcsncmp(const wchar_t *a, const wchar_t *b, size_t count);
int moon_wcsicmp(const wchar_t *a, const wchar_t *b);
int moon_wcsnicmp(const wchar_t *a, const wchar_t *b, size_t count);
wchar_t *moon_wcscpy(wchar_t *to, const wchar_t *from);
wchar_t *moon_wcsncpy(wchar_t *to, const wchar_t *from, size_t count);
wchar_t *moon_wcscat(wchar_t *to, const wchar_t *from);
wchar_t *moon_wcsnset(wchar_t *text, wchar_t value, size_t count);
int32_t moon_wcstol(const wchar_t *text, wchar_t **end, int base);
int moon_wtoi(const wchar_t *text);
wchar_t moon_towlower(wchar_t c);
int moon_iswspace(wchar_t c);
int moon_swscanf(const wchar_t *text, const wchar_t *format, ...);
int moon_vsnwprintf(wchar_t *text, size_t size, const wchar_t *format, va_list arguments);
}
const wchar_t *moon_wcschr(const wchar_t *text, wchar_t wanted);
wchar_t *moon_wcschr(wchar_t *text, wchar_t wanted);
const wchar_t *moon_wcsstr(const wchar_t *text, const wchar_t *wanted);
wchar_t *moon_wcsstr(wchar_t *text, const wchar_t *wanted);
#define wcslen moon_wcslen
#define wcscmp moon_wcscmp
#define wcsncmp moon_wcsncmp
#define _wcsicmp moon_wcsicmp
#define _wcsnicmp moon_wcsnicmp
#define wcscpy moon_wcscpy
#define wcsncpy moon_wcsncpy
#define wcscat moon_wcscat
#define _wcsnset moon_wcsnset
#define wcschr moon_wcschr
#define wcsstr moon_wcsstr
#define wcstol moon_wcstol
#define _wtoi moon_wtoi
#define towlower moon_towlower
#define iswspace moon_iswspace
#define swscanf moon_swscanf
#define _vsnwprintf moon_vsnwprintf

#endif
