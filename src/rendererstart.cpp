// The renderer started in one of the devices there are, and let go of, and
// the monitors there are.
#include <windows.h>
#include <string.h>
#include "array.h"
#include "globals.h"
#include "mesh.h"
#include "renderer.h"
#include "settings.h"
#include "terrain.h"

// --- the monitors ---------------------------------------------------------------------------

// What GetMonitorInfoA fills (MONITORINFOEX, which VC6's headers don't have)
struct MonitorInfo {
    DWORD size;
    RECT whole;
    RECT work;
    DWORD flags;
    char name[0x20];
};

typedef BOOL (WINAPI *GetInfo)(int monitor, MonitorInfo *info);
typedef BOOL (CALLBACK *EachMonitor)(int monitor, HDC context, RECT *place, LPARAM data);
typedef BOOL (WINAPI *Enumerate)(HDC context, const RECT *clip, EachMonitor each, LPARAM data);

// user32.dll's, which Windows 95 hasn't got
extern "C" GetInfo DAT_009dcdb4;
extern "C" Enumerate DAT_009dcdb0;

extern "C" Class_0073af0c DAT_009dcf98;

// Each added to the array
extern "C" BOOL CALLBACK FUN_005ffae0(int monitor, HDC context, RECT *place, LPARAM data)
{
    MonitorInfo info;
    memset(&info, 0, sizeof(info));
    info.size = sizeof(info);
    DAT_009dcdb4(monitor, &info);
    Type_005ffd30 added;
    added.field_0 = monitor;
    added.field_4 = info.whole;
    added.field_14 = info.work;
    added.field_24 = info.flags;
    strcpy(added.field_28, info.name);
    int index = DAT_009dcf98.count;
    if (index >= DAT_009dcf98.count)
        array_set_size_step(&DAT_009dcf98, index + 1, -1, 1);
    DAT_009dcf98.elements[index] = added;
    return TRUE;
}

extern "C" int __stdcall FUN_005ffd30(int monitor)
{
    for (int i = 0; i < DAT_009dcf98.count; i++)
        if (DAT_009dcf98.elements[i].field_0 == monitor)
            return i;
    return -1;
}

// Found again
extern "C" void FUN_005ffd60()
{
    array_remove_all(&DAT_009dcf98);
    HMODULE library = LoadLibraryA("user32.dll");
    if (library) {
        DAT_009dcdb4 = (GetInfo)GetProcAddress(library, "GetMonitorInfoA");
        if (!DAT_009dcdb4) {
            FreeLibrary(library);
            return;
        }
        DAT_009dcdb0 = (Enumerate)GetProcAddress(library, "EnumDisplayMonitors");
        if (!DAT_009dcdb0) {
            FreeLibrary(library);
            return;
        }
        DAT_009dcdb0(0, 0, FUN_005ffae0, 0);
    }
}

// --- the renderer ---------------------------------------------------------------------------

extern "C" int DAT_009dd0a8;            // the backend that's running: 1 OpenGL, 2 Glide, 3 Direct3D
extern "C" int DAT_009dcf28;            // whether it has the whole screen
extern "C" int DAT_00751254;            // Graph.VSync
extern "C" int DAT_009dd08c;            // Graph.Katmai
extern "C" int DAT_009dd088;
extern "C" float DAT_009dcf38;         // half the width and the height, whichever the backend
extern "C" float LSDAT_009fe104;           // (the first game keeps it in its register)
extern "C" float DAT_009dcf34;          // and 1 over them
extern "C" float DAT_009dcf30;
extern "C" float DAT_009dd078;          // the gamma
extern "C" float DAT_009dd07c;
extern "C" float DAT_009dd080;
extern "C" int DAT_0075124c;            // the pictures' edges aren't the settings'
extern "C" LightColour g_light_everywhere;  // the sun's light,
extern "C" LightColour g_ambient_light;  // the light everywhere,
extern "C" LightColour DAT_009dcfe8;    // and that one as the hour has it, kept while an object changes it

extern "C" void __stdcall FUN_005f0960(int window);
extern "C" void __stdcall FUN_005daba0(int window);
extern "C" void __stdcall FUN_005bbac0(int window);
extern "C" int __stdcall FUN_005f4d50(const Class_0073acdc *device, HWND window);
extern "C" int __stdcall FUN_005e4a20(const Class_0073acdc *device, HWND window);
extern "C" int __stdcall FUN_005b6790(const Class_0073acdc *device, HWND window);

extern "C" void FUN_005fead0();

static __forceinline void construct_elements(Type_005fff60 *elements, int count)
{
    memset((void *)elements, 0, count * sizeof(*elements));
    for (; count; count--, elements++)
        if (elements)
            elements->construct();
}

static __forceinline void destruct_elements(Type_005fff60 *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

// The backend stopped
static __forceinline void stop_backend(int window)
{
    switch (DAT_009dd0a8) {
    case 1:
        FUN_005f0960(window);
        break;
    case 2:
        FUN_005daba0(window);
        break;
    case 3:
        FUN_005bbac0(window);
        break;
    default:
        return;
    }
    DAT_009dd0a8 = 0;
}

// The renderer let go of, the window too if asked
extern "C" void __stdcall FUN_005feb00(int window)
{
    for (int i = 0; i < g_texture_table.count; i++)
        g_texture_table.elements[i]->FUN_005ed3a0();
    stop_backend(window);
}

static __forceinline void set_gamma(float red, float green, float blue)
{
    DAT_009dd080 = red;
    DAT_009dd07c = green;
    DAT_009dd078 = blue;
    if (DAT_009dd0d8)
        DAT_009dd074(red, green, blue);
}

// A device of DAT_009dcfd0 started, in its mode. 0 if it can't be
extern "C" int __stdcall FUN_005fdcf0(int index, HWND window)
{
    if (DAT_009dd0a8) {
        FUN_005fead0();
        stop_backend(1);
    }
    for (int i = 0; i < FRAMES; i++)
        DAT_009dcde8[i].field_0 = 0;
    DAT_009dcde0 = 0;
    DAT_009dcddc = 0;
    DAT_00751254 = 1;
    Type_005f4bf0 processor("Processor");
    DAT_009dd08c = processor.read_or("Katmai", 1);
    DAT_009dd088 = 1;
    DAT_009dcf28 = ((Class_0073acdc *)DAT_009dcfd0.elements[index])->field_18;
    DAT_009dcf40 = ((Class_0073acdc *)DAT_009dcfd0.elements[index])->field_14->field_c;
    DAT_009dcfc8 = (float)DAT_009dcf40;
    DAT_009dcf3c = ((Class_0073acdc *)DAT_009dcfd0.elements[index])->field_14->field_10;
    DAT_009dcfc4 = (float)DAT_009dcf3c;
    DAT_009dcf38 = (float)(DAT_009dcf40 >> 1);
    LSDAT_009fe104 = (float)(DAT_009dcf3c >> 1);
    DAT_009dcf34 = 1.0f / DAT_009dcf38;
    DAT_009dcf30 = 1.0f / LSDAT_009fe104;
    array_set_size_step(&DAT_009dcf68, 50000, -1, 1);
    array_set_size_step(&DAT_009dcf50, 150000, -1, 1);
    array_set_size_step(&DAT_009dcdc0, 50000, -1, 1);

    int started;
    switch (((Class_0073acdc *)DAT_009dcfd0.elements[index])->field_c) {
    case 1:
        started = FUN_005f4d50((Class_0073acdc *)DAT_009dcfd0.elements[index], window);
        break;
    case 2:
        started = FUN_005e4a20((Class_0073acdc *)DAT_009dcfd0.elements[index], window);
        break;
    case 3:
        started = FUN_005b6790((Class_0073acdc *)DAT_009dcfd0.elements[index], window);
        break;
    default:
        return 0;
    }
    if (started) {
        DAT_009dd0a8 = ((Class_0073acdc *)DAT_009dcfd0.elements[index])->field_c;
        Type_005f4bf0 graphics("Graphics");
        if (graphics.read_or("GammaCorrection", 1))
            set_gamma(1.0f, 1.0f, 1.0f);
        else {
            DAT_009dd078 = 1.0f;
            DAT_009dd07c = 1.0f;
            DAT_009dd080 = 1.0f;
        }
        Type_005f4bf0 textures("Graphics\\Textures");
        if (textures.read_or("ManualAdjust", 0)) {
            DAT_009dd0dc[0] = (float)(textures.read_or("AdjustXYLeft", 0) / 256);
            DAT_009dd0e4[0] = (float)(textures.read_or("AdjustXYRight", 0) / 256);
            DAT_009dd0ec[0] = (float)(textures.read_or("AdjustUVLeft", 0) / 256);
            DAT_009dd0f4[0] = (float)(textures.read_or("AdjustUVRight", 0) / 256);
            DAT_009dd0dc[1] = (float)(textures.read_or("AdjustBluredXYLeft", 0) / 256);
            DAT_009dd0e4[1] = (float)(textures.read_or("AdjustBluredXYRight", 0) / 256);
            DAT_009dd0ec[1] = (float)(textures.read_or("AdjustBluredUVLeft", 0) / 256);
            DAT_009dd0f4[1] = (float)(textures.read_or("AdjustBluredUVRight", 0) / 256);
            DAT_0075124c = 0;
        }
    }
    g_drawn_top = g_drawn_left = -1;
    g_drawn_bottom = g_drawn_right = -2;
    DAT_009dd178 = DAT_009dd180;
    g_ambient_light.parts[0] = 0.25f;
    g_ambient_light.parts[1] = 0.25f;
    g_ambient_light.parts[2] = 0.25f;
    DAT_009dcfe8.parts[0] = 0.25f;
    DAT_009dcfe8.parts[1] = 0.25f;
    DAT_009dcfe8.parts[2] = 0.25f;
    g_light_everywhere.parts[0] = 0.5f;
    g_light_everywhere.parts[1] = 0.5f;
    g_light_everywhere.parts[2] = 0.5f;
    g_sun_vector.direction[0] = 0.707f;
    g_sun_vector.direction[1] = 0.707f;
    g_sun_vector.direction[2] = 1.7f;
    return started;
}

// --- what was chosen ------------------------------------------------------------------------

// The names of the settings of the key Default
extern "C" const char *DAT_007514c8;    // the device's name,
extern "C" const char *DAT_007514cc;    // its mode's width,
extern "C" const char *DAT_007514d0;    // height
extern "C" const char *DAT_007514d4;    // and depth,
extern "C" const char *DAT_007514d8;    // and whether it has the whole screen

// The device the settings name, made to have the mode they give: its index
// in DAT_009dcfd0, or -1 without them all, or without that device and mode
extern "C" int FUN_005fff70()
{
    Type_005f4bf0 graphics("Graphics");
    Type_005f4bf0 chosen(graphics, "Default");
    if (chosen.has(DAT_007514c8) && chosen.has(DAT_007514cc) && chosen.has(DAT_007514d0)
        && chosen.has(DAT_007514d4)) {
        char name[0x104] = "";
        chosen.read(DAT_007514c8, name, sizeof(name));
        for (int i = 0; i < DAT_009dcfd0.count; i++) {
            Class_0073acdc *device = (Class_0073acdc *)DAT_009dcfd0.elements[i];
            if (!device)
                break;
            if (_stricmp(name, device->field_8.buffer->text))
                continue;
            int width = chosen.read_or(DAT_007514cc, 640);
            int height = chosen.read_or(DAT_007514d0, 480);
            int depth = chosen.read_or(DAT_007514d4, 16);
            for (Class_0073ac88 *mode = device->field_10; mode; mode = mode->field_24)
                if (mode->field_c == width && mode->field_10 == height
                    && mode->field_14 == depth) {
                    Class_0073ac88 *old = device->field_14;
                    device->field_14 = mode;
                    mode->more();
                    if (old)
                        old->release_reference();
                    device->field_18 = chosen.read_or(DAT_007514d8, 0);
                    return i;
                }
        }
    }
#ifdef PORT
    // There's no setup program that chooses, and a window can have any size,
    // not only the four a device is given: the first device, in a mode of the
    // settings' size
    if (DAT_009dcfd0.count > 0) {
        Class_0073acdc *device = (Class_0073acdc *)DAT_009dcfd0.elements[0];
        Class_0073ac88 *mode = (Class_0073ac88 *)allocate_cleared(sizeof(Class_0073ac88));
        mode->construct();
        mode->field_c = chosen.read_or(DAT_007514cc, 1024);
        mode->field_10 = chosen.read_or(DAT_007514d0, 768);
        mode->field_14 = 32;
        mode->more();
        if (device->field_14)
            device->field_14->release_reference();
        device->field_14 = mode;
        device->field_18 = chosen.read_or(DAT_007514d8, 0);
        return 0;
    }
#endif
    return -1;
}

// The same names again
extern "C" const char *DAT_007514dc;
extern "C" const char *DAT_007514e0;
extern "C" const char *DAT_007514e4;
extern "C" const char *DAT_007514e8;
extern "C" const char *DAT_007514ec;    // the kind of renderer

// The kind of renderer the settings name, or -1
extern "C" int FUN_00600560()
{
    Type_005f4bf0 graphics("Graphics");
    Type_005f4bf0 chosen(graphics, "Default");
    if (chosen.has(DAT_007514dc) && chosen.has(DAT_007514e0) && chosen.has(DAT_007514e4)
        && chosen.has(DAT_007514e8) && chosen.has(DAT_007514ec))
        return chosen.read_or(DAT_007514ec, -1);
#ifdef PORT
    return 1;                               // OpenGL, the only one there is
#else
    return -1;
#endif
}

// --- the edges of the pictures --------------------------------------------------------------

// The numbers a trial has: which of the offsets its place on the screen and
// in the image have, three bits each. Only the first three offsets of each
// are tried.
static __forceinline int trial(int number, int which)
{
    return number >> which * 3 & 7;
}

static __forceinline int to_try(int number)
{
    return trial(number, 0) < 3 && trial(number, 1) < 3 && trial(number, 2) < 3
        && trial(number, 3) < 3;
}

// What to add to a picture's edges for its pixels to be the screen's, found
// out, unless the settings gave it: a picture is drawn with each of the
// offsets there may be, filtered and not, and the screen read back. For each,
// the offsets that gave what's nearest to the picture.
extern "C" void FUN_005fef40()
{
    if (!DAT_0075124c)
        return;
#ifdef PORT
    // Direct3D's answer, for either filter: the edges where they are, and the
    // image half of one of its 32 pixels further. OpenGL's was half a pixel
    // before both, by how the driver settled the edges on pixels' middles, and
    // the picture tried can't show that it's wrong. The port draws as Direct3D
    // does (src/opengl.cpp), and doesn't ask the driver
    if (!original_pixels()) {
        for (int linear = 0; linear < 2; linear++) {
            DAT_009dd0dc[linear] = DAT_009dd0e4[linear] = 0.0f;
            DAT_009dd0ec[linear] = DAT_009dd0f4[linear] = 1.0f / 64 + 1.0f / 65536;
        }
        DAT_009dd150(1, 0);
        DAT_0075124c = 0;
        return;
    }
#endif
    Colour black = {0.0f, 0.0f, 0.0f, 1.0f};
    float in_image[8] = {1.0f / 64 + 1.0f / 65536, -1.0f / 64 + 1.0f / 65536, 0.0f, 1.0f / 64};
    float on_screen[8] = {0.5f, -0.5f, 0.0f, 1.0f};
    Texture *drawn = FUN_005ecb00(32, 32, 1, 0, 0);
    Texture *wanted = FUN_005ecb00(32, 32, 1, 0, 0);
    {
        // Let go of in the order they were taken in
        drawn->field_8++;
        DWORD *one = image(drawn, 0, 0, 0)->field_2c;
        wanted->field_8++;
        DWORD *other = image(wanted, 0, 0, 0)->field_2c;
        for (int y = 0; y < 32; y++)
            for (int x = 0; x < 32; x++) {
                DWORD color;
                if (((y & 3) == 0 || (x & 3) == 0 || (x & 3) + (y & 3) > 3) && (y > 7 || x > 7))
                    color = 0xff000000;
                else
                    color = 0xffffffff;
                one[y * 32 + x] = color;
                other[y * 32 + x] = color;
            }
        for (int row = 0; row < 32; row++) {
            one[row * 32] = 0xffffffff;
            other[row * 32] = 0xffffffff;
        }
        if (--drawn->field_8 == 0)
            image(drawn, 0, 0, 0)->FUN_0061aaf0();
        if (--wanted->field_8 == 0)
            image(wanted, 0, 0, 0)->FUN_0061aaf0();
    }
    for (int frame = 0; frame < 2; frame++) {
        int place = 0;
        g_frame_number++;
        if (!DAT_009dd120(&black, 1)) {
            wanted->release_reference();
            drawn->release_reference();
            return;
        }
        DAT_009dd130(0);
        DAT_009dd064(0, (float)DAT_009dcf40, 0, (float)DAT_009dcf3c, 0, 0, 0, 0, 0xff000000,
                     0.001f);
        for (int linear = 0; linear <= 1; linear++) {
            DAT_009dd150(linear, 0);
            for (int i = 0; i < 0xfff; i++)
                if (to_try(i)) {
                    float u = in_image[trial(i, 2)];
                    float v = in_image[trial(i, 3)] + 1.0f;
                    int x = place % 16 * 40 + 2;
                    int y = place / 16 * 40 + 2;
                    place++;
                    drawn->use(0, 0x1000);
                    DAT_009dd064(x + on_screen[trial(i, 0)], x + (on_screen[trial(i, 1)] + 32.0f),
                                 y + on_screen[trial(i, 0)], y + (on_screen[trial(i, 1)] + 32.0f),
                                 u, v, u, v, 0xffffffff, 0.001f);
                }
        }
        DAT_009dd124(0);
        Sleep(1000);
    }

    DWORD *screen = (DWORD *)allocate_cleared(DAT_009dcf40 * DAT_009dcf3c * 4);
    DAT_009dd084(0, 0, DAT_009dcf40 - 1, DAT_009dcf3c - 1, screen);
    int place = 0;
    for (int linear = 0; linear < 2; linear++) {
        unsigned __int64 least = 0xffffffffffffff;
        int best = 0;
        for (int i = 0; i < 0xfff; i++)
            if (to_try(i)) {
                int x = place % 16 * 40 + 2;
                int y = place / 16 * 40 + 2;
                place++;
                unsigned __int64 sum = 0;
                HeldPixels picture(wanted);
                for (int column = 0; column < 32; column++)
                    for (int row = 0; row < 32; row++) {
                        DWORD got = screen[(y + row) * DAT_009dcf40 + x + column];
                        DWORD asked = picture.pixels[row * 32 + column];
                        int red = (got & 0xf8) - (asked & 0xf8);
                        int green = (got >> 8 & 0xf8) - (asked >> 8 & 0xf8);
                        int blue = (got >> 16 & 0xf8) - (asked >> 16 & 0xf8);
                        sum += (unsigned)(red * red + green * green + blue * blue);
                    }
                // Nothing of it beside its place
                for (int edge = 0; edge < 32 && sum != (unsigned __int64)-1; edge++) {
                    if (screen[(y + edge) * DAT_009dcf40 + x - 1] & 0xf0f0f0)
                        sum = (unsigned __int64)-1;
                    if (screen[(y + edge) * DAT_009dcf40 + x + 32] & 0xf0f0f0)
                        sum = (unsigned __int64)-1;
                    if (screen[(y - 1) * DAT_009dcf40 + x + edge] & 0xf0f0f0)
                        sum = (unsigned __int64)-1;
                    if (screen[(y + 32) * DAT_009dcf40 + x + edge] & 0xf0f0f0)
                        sum = (unsigned __int64)-1;
                }
                if (sum < least) {
                    least = sum;
                    best = i;
                }
            }
        DAT_009dd0dc[linear] = on_screen[trial(best, 0)];
        DAT_009dd0e4[linear] = on_screen[trial(best, 1)];
        DAT_009dd0ec[linear] = in_image[trial(best, 2)];
        DAT_009dd0f4[linear] = in_image[trial(best, 3)];
    }
    deallocate(screen);
    DAT_009dd150(1, 0);
    DAT_0075124c = 0;
    wanted->release_reference();
    drawn->release_reference();
}
