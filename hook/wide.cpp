// The interface fitted to a wide screen, when E2150_WIDE is set: the looks read
// with the width src/wide.h gives. What the original does otherwise is there.
#include <windows.h>
#include "wide.h"
#include "../src/wide.h"

extern "C" float g_screen_width_float;  // the screen's width and height
extern "C" float g_screen_height_float;
extern "C" int __stdcall read_looks_file(const char *file);

static bool g_wide;

const char *wide_install()
{
    char text[8];
    g_wide = GetEnvironmentVariableA("E2150_WIDE", text, sizeof text) != 0;
    return g_wide ? "hook: the interface fitted to a wide screen\r\n" : NULL;
}

bool wide_probe(const char *name)
{
    return g_wide && lstrcmpA(name, "probe_looks") == 0;
}

// The looks' file read. Only its two scales come from the screen's size
extern "C" int __stdcall probe_looks(const char *file)
{
    if (!g_wide)
        return read_looks_file(file);
    float width = g_screen_width_float;
    g_screen_width_float = interface_width(width, g_screen_height_float);
    int good = read_looks_file(file);
    g_screen_width_float = width;
    return good;
}
