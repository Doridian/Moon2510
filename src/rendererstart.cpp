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
extern "C" GetInfo g_get_monitor_info;
extern "C" Enumerate g_enumerate_monitors;

// Each added to the array
extern "C" BOOL CALLBACK add_monitor(int monitor, HDC context, RECT *place, LPARAM data)
{
    MonitorInfo info;
    memset(&info, 0, sizeof(info));
    info.size = sizeof(info);
    g_get_monitor_info(monitor, &info);
    ScreenMonitor added;
    added.handle = monitor;
    added.place = info.whole;
    added.work_area = info.work;
    added.monitor_flags = info.flags;
    strcpy(added.name, info.name);
    int index = g_monitors.count;
    if (index >= g_monitors.count)
        array_set_size_step(&g_monitors, index + 1, -1, 1);
    g_monitors.elements[index] = added;
    return TRUE;
}

extern "C" int __stdcall monitor_index(int monitor)
{
    for (int i = 0; i < g_monitors.count; i++)
        if (g_monitors.elements[i].handle == monitor)
            return i;
    return -1;
}

// Found again
extern "C" void find_monitors()
{
    array_remove_all(&g_monitors);
    HMODULE library = LoadLibraryA("user32.dll");
    if (library) {
        g_get_monitor_info = (GetInfo)GetProcAddress(library, "GetMonitorInfoA");
        if (!g_get_monitor_info) {
            FreeLibrary(library);
            return;
        }
        g_enumerate_monitors = (Enumerate)GetProcAddress(library, "EnumDisplayMonitors");
        if (!g_enumerate_monitors) {
            FreeLibrary(library);
            return;
        }
        g_enumerate_monitors(0, 0, add_monitor, 0);
    }
}

// --- the renderer ---------------------------------------------------------------------------

extern "C" int g_renderer_backend;      // the backend that's running: 1 OpenGL, 2 Glide, 3 Direct3D
extern "C" int g_has_whole_screen;      // whether it has the whole screen
extern "C" int g_vertical_sync;         // Graph.VSync
extern "C" int g_uses_sse;              // Graph.Katmai
extern "C" int g_can_colour_corners;
extern "C" float g_half_device_width;  // half the width and the height, whichever the backend
extern "C" float g_half_device_height;     // (the first game keeps it in its register)
extern "C" float g_inverse_half_device_width;  // and 1 over them
extern "C" float g_inverse_half_device_height;
extern "C" float g_gamma_blue;          // the gamma
extern "C" float g_gamma_green;
extern "C" float g_gamma_red;
extern "C" int g_picture_edges_unmeasured;  // the pictures' edges aren't the settings'
extern "C" LightColour g_sun_colour;        // the sun's light,
extern "C" LightColour g_ambient_light;  // the light everywhere,
extern "C" LightColour g_scene_ambient_light;  // and that one as the hour has it, kept while an object
                                               // changes it

extern "C" void __stdcall stop_opengl(int window);
extern "C" void __stdcall stop_glide(int window);
extern "C" void __stdcall stop_direct3d(int window);
extern "C" int __stdcall start_opengl_device(const GraphicsDevice *device, HWND window);
extern "C" int __stdcall start_glide_device(const GraphicsDevice *device, HWND window);
extern "C" int __stdcall start_direct3d_device(const GraphicsDevice *device, HWND window);

extern "C" void forget_texture_uploads();

static __forceinline void construct_elements(KeptLook *elements, int count)
{
    memset((void *)elements, 0, count * sizeof(*elements));
    for (; count; count--, elements++)
        if (elements)
            elements->construct();
}

static __forceinline void destruct_elements(KeptLook *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

// The backend stopped
static __forceinline void stop_backend(int window)
{
    switch (g_renderer_backend) {
    case 1:
        stop_opengl(window);
        break;
    case 2:
        stop_glide(window);
        break;
    case 3:
        stop_direct3d(window);
        break;
    default:
        return;
    }
    g_renderer_backend = 0;
}

// The renderer let go of, the window too if asked
extern "C" void __stdcall stop_graphics_device(int window)
{
    for (int i = 0; i < g_texture_table.count; i++)
        g_texture_table.elements[i]->forget_uploads();
    stop_backend(window);
}

static __forceinline void set_gamma(float red, float green, float blue)
{
    g_gamma_red = red;
    g_gamma_green = green;
    g_gamma_blue = blue;
    if (g_can_set_gamma)
        g_set_gamma(red, green, blue);
}

// A device of g_graphics_devices started, in its mode. 0 if it can't be
extern "C" int __stdcall start_graphics_device(int index, HWND window)
{
    if (g_renderer_backend) {
        forget_texture_uploads();
        stop_backend(1);
    }
    for (int i = 0; i < FRAMES; i++)
        g_frame_records[i].moment = 0;
    g_first_frame_record = 0;
    g_next_frame_record = 0;
    g_vertical_sync = 1;
    SettingsKey processor("Processor");
    g_uses_sse = processor.read_or("Katmai", 1);
    g_can_colour_corners = 1;
    g_has_whole_screen = ((GraphicsDevice *)g_graphics_devices.elements[index])->is_whole_screen;
    g_device_width = ((GraphicsDevice *)g_graphics_devices.elements[index])->mode->width;
    g_screen_width_float = (float)g_device_width;
    g_device_height = ((GraphicsDevice *)g_graphics_devices.elements[index])->mode->height;
    g_screen_height_float = (float)g_device_height;
    g_half_device_width = (float)(g_device_width >> 1);
    g_half_device_height = (float)(g_device_height >> 1);
    g_inverse_half_device_width = 1.0f / g_half_device_width;
    g_inverse_half_device_height = 1.0f / g_half_device_height;
    array_set_size_step(&g_drawn_vertices, 50000, -1, 1);
    array_set_size_step(&g_kept_vertices, 150000, -1, 1);
    array_set_size_step(&g_kept_looks, 50000, -1, 1);

    int started;
    switch (((GraphicsDevice *)g_graphics_devices.elements[index])->backend) {
    case 1:
        started = start_opengl_device((GraphicsDevice *)g_graphics_devices.elements[index], window);
        break;
    case 2:
        started = start_glide_device((GraphicsDevice *)g_graphics_devices.elements[index], window);
        break;
    case 3:
        started = start_direct3d_device((GraphicsDevice *)g_graphics_devices.elements[index], window);
        break;
    default:
        return 0;
    }
    if (started) {
        g_renderer_backend = ((GraphicsDevice *)g_graphics_devices.elements[index])->backend;
        SettingsKey graphics("Graphics");
        if (graphics.read_or("GammaCorrection", 1))
            set_gamma(1.0f, 1.0f, 1.0f);
        else {
            g_gamma_blue = 1.0f;
            g_gamma_green = 1.0f;
            g_gamma_red = 1.0f;
        }
        SettingsKey textures("Graphics\\Textures");
        if (textures.read_or("ManualAdjust", 0)) {
            g_picture_edge_offset[0] = (float)(textures.read_or("AdjustXYLeft", 0) / 256);
            g_picture_far_edge_offset[0] = (float)(textures.read_or("AdjustXYRight", 0) / 256);
            g_texture_edge_offset[0] = (float)(textures.read_or("AdjustUVLeft", 0) / 256);
            g_texture_far_edge_offset[0] = (float)(textures.read_or("AdjustUVRight", 0) / 256);
            g_picture_edge_offset[1] = (float)(textures.read_or("AdjustBluredXYLeft", 0) / 256);
            g_picture_far_edge_offset[1] = (float)(textures.read_or("AdjustBluredXYRight", 0) / 256);
            g_texture_edge_offset[1] = (float)(textures.read_or("AdjustBluredUVLeft", 0) / 256);
            g_texture_far_edge_offset[1] = (float)(textures.read_or("AdjustBluredUVRight", 0) / 256);
            g_picture_edges_unmeasured = 0;
        }
    }
    g_drawn_top = g_drawn_left = -1;
    g_drawn_bottom = g_drawn_right = -2;
    g_project_vertices = g_project_near_lights;
    g_ambient_light.parts[0] = 0.25f;
    g_ambient_light.parts[1] = 0.25f;
    g_ambient_light.parts[2] = 0.25f;
    g_scene_ambient_light.parts[0] = 0.25f;
    g_scene_ambient_light.parts[1] = 0.25f;
    g_scene_ambient_light.parts[2] = 0.25f;
    g_sun_colour.parts[0] = 0.5f;
    g_sun_colour.parts[1] = 0.5f;
    g_sun_colour.parts[2] = 0.5f;
    g_sun_vector.direction[0] = 0.707f;
    g_sun_vector.direction[1] = 0.707f;
    g_sun_vector.direction[2] = 1.7f;
    return started;
}

// --- what was chosen ------------------------------------------------------------------------

// The names of the settings of the key Default
extern "C" const char *g_device_setting_name;  // the device's name,
extern "C" const char *g_width_setting_name;  // its mode's width,
extern "C" const char *g_height_setting_name;  // height
extern "C" const char *g_depth_setting_name;  // and depth,
extern "C" const char *g_whole_screen_setting_name;  // and whether it has the whole screen

// The device the settings name, made to have the mode they give: its index
// in g_graphics_devices, or -1 without them all, or without that device and mode
extern "C" int device_in_settings()
{
    SettingsKey graphics("Graphics");
    SettingsKey chosen(graphics, "Default");
    if (chosen.has(g_device_setting_name) && chosen.has(g_width_setting_name)
        && chosen.has(g_height_setting_name)
        && chosen.has(g_depth_setting_name)) {
        char name[0x104] = "";
        chosen.read(g_device_setting_name, name, sizeof(name));
        for (int i = 0; i < g_graphics_devices.count; i++) {
            GraphicsDevice *device = (GraphicsDevice *)g_graphics_devices.elements[i];
            if (!device)
                break;
            if (_stricmp(name, device->name.buffer->text))
                continue;
            int width = chosen.read_or(g_width_setting_name, 640);
            int height = chosen.read_or(g_height_setting_name, 480);
            int depth = chosen.read_or(g_depth_setting_name, 16);
            for (GraphicsMode *mode = device->modes; mode; mode = mode->next)
                if (mode->width == width && mode->height == height
                    && mode->pixel_bits == depth) {
                    GraphicsMode *old = device->mode;
                    device->mode = mode;
                    mode->more();
                    if (old)
                        old->release_reference();
                    device->is_whole_screen = chosen.read_or(g_whole_screen_setting_name, 0);
                    return i;
                }
        }
    }
#ifdef PORT
    // There's no setup program that chooses, and a window can have any size,
    // not only the four a device is given: the first device, in a mode of the
    // settings' size
    if (g_graphics_devices.count > 0) {
        GraphicsDevice *device = (GraphicsDevice *)g_graphics_devices.elements[0];
        GraphicsMode *mode = (GraphicsMode *)allocate_cleared(sizeof(GraphicsMode));
        mode->construct();
        mode->width = chosen.read_or(g_width_setting_name, 1024);
        mode->height = chosen.read_or(g_height_setting_name, 768);
        mode->pixel_bits = 32;
        mode->more();
        if (device->mode)
            device->mode->release_reference();
        device->mode = mode;
        device->is_whole_screen = chosen.read_or(g_whole_screen_setting_name, 0);
        return 0;
    }
#endif
    return -1;
}

// The same names again
extern "C" const char *g_kind_device_setting_name;
extern "C" const char *g_kind_width_setting_name;
extern "C" const char *g_kind_height_setting_name;
extern "C" const char *g_kind_depth_setting_name;
extern "C" const char *g_renderer_type_setting_name;  // the kind of renderer

// The kind of renderer the settings name, or -1
extern "C" int renderer_kind_in_settings()
{
    SettingsKey graphics("Graphics");
    SettingsKey chosen(graphics, "Default");
    if (chosen.has(g_kind_device_setting_name) && chosen.has(g_kind_width_setting_name)
        && chosen.has(g_kind_height_setting_name)
        && chosen.has(g_kind_depth_setting_name) && chosen.has(g_renderer_type_setting_name))
        return chosen.read_or(g_renderer_type_setting_name, -1);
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
extern "C" void measure_picture_edges()
{
    if (!g_picture_edges_unmeasured)
        return;
#ifdef PORT
    // Direct3D's answer, for either filter: the edges where they are, and the
    // image half of one of its 32 pixels further. OpenGL's was half a pixel
    // before both, by how the driver settled the edges on pixels' middles, and
    // the picture tried can't show that it's wrong. The port draws as Direct3D
    // does (src/opengl.cpp), and doesn't ask the driver
    if (!original_pixels()) {
        for (int linear = 0; linear < 2; linear++) {
            g_picture_edge_offset[linear] = g_picture_far_edge_offset[linear] = 0.0f;
            g_texture_edge_offset[linear] = g_texture_far_edge_offset[linear] = 1.0f / 64 + 1.0f / 65536;
        }
        g_set_texture_filter(1, 0);
        g_picture_edges_unmeasured = 0;
        return;
    }
#endif
    Colour black = {0.0f, 0.0f, 0.0f, 1.0f};
    float in_image[8] = {1.0f / 64 + 1.0f / 65536, -1.0f / 64 + 1.0f / 65536, 0.0f, 1.0f / 64};
    float on_screen[8] = {0.5f, -0.5f, 0.0f, 1.0f};
    Texture *drawn = make_texture(32, 32, 1, 0, 0);
    Texture *wanted = make_texture(32, 32, 1, 0, 0);
    {
        // Let go of in the order they were taken in
        drawn->writers++;
        DWORD *one = image(drawn, 0, 0, 0)->pixels;
        wanted->writers++;
        DWORD *other = image(wanted, 0, 0, 0)->pixels;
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
        if (--drawn->writers == 0)
            image(drawn, 0, 0, 0)->forget_upload();
        if (--wanted->writers == 0)
            image(wanted, 0, 0, 0)->forget_upload();
    }
    for (int frame = 0; frame < 2; frame++) {
        int place = 0;
        g_frame_number++;
        if (!g_begin_frame(&black, 1)) {
            wanted->release_reference();
            drawn->release_reference();
            return;
        }
        g_set_textured(0);
        g_draw_rectangle(0, (float)g_device_width, 0, (float)g_device_height, 0, 0, 0, 0, 0xff000000,
                         0.001f);
        for (int linear = 0; linear <= 1; linear++) {
            g_set_texture_filter(linear, 0);
            for (int i = 0; i < 0xfff; i++)
                if (to_try(i)) {
                    float u = in_image[trial(i, 2)];
                    float v = in_image[trial(i, 3)] + 1.0f;
                    int x = place % 16 * 40 + 2;
                    int y = place / 16 * 40 + 2;
                    place++;
                    drawn->use(0, 0x1000);
                    g_draw_rectangle(x + on_screen[trial(i, 0)], x + (on_screen[trial(i, 1)] + 32.0f),
                                     y + on_screen[trial(i, 0)], y + (on_screen[trial(i, 1)] + 32.0f),
                                     u, v, u, v, 0xffffffff, 0.001f);
                }
        }
        g_end_frame(0);
        Sleep(1000);
    }

    DWORD *screen = (DWORD *)allocate_cleared(g_device_width * g_device_height * 4);
    g_read_screen(0, 0, g_device_width - 1, g_device_height - 1, screen);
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
                        DWORD got = screen[(y + row) * g_device_width + x + column];
                        DWORD asked = picture.pixels[row * 32 + column];
                        int red = (got & 0xf8) - (asked & 0xf8);
                        int green = (got >> 8 & 0xf8) - (asked >> 8 & 0xf8);
                        int blue = (got >> 16 & 0xf8) - (asked >> 16 & 0xf8);
                        sum += (unsigned)(red * red + green * green + blue * blue);
                    }
                // Nothing of it beside its place
                for (int edge = 0; edge < 32 && sum != (unsigned __int64)-1; edge++) {
                    if (screen[(y + edge) * g_device_width + x - 1] & 0xf0f0f0)
                        sum = (unsigned __int64)-1;
                    if (screen[(y + edge) * g_device_width + x + 32] & 0xf0f0f0)
                        sum = (unsigned __int64)-1;
                    if (screen[(y - 1) * g_device_width + x + edge] & 0xf0f0f0)
                        sum = (unsigned __int64)-1;
                    if (screen[(y + 32) * g_device_width + x + edge] & 0xf0f0f0)
                        sum = (unsigned __int64)-1;
                }
                if (sum < least) {
                    least = sum;
                    best = i;
                }
            }
        g_picture_edge_offset[linear] = on_screen[trial(best, 0)];
        g_picture_far_edge_offset[linear] = on_screen[trial(best, 1)];
        g_texture_edge_offset[linear] = in_image[trial(best, 2)];
        g_texture_far_edge_offset[linear] = in_image[trial(best, 3)];
    }
    deallocate(screen);
    g_set_texture_filter(1, 0);
    g_picture_edges_unmeasured = 0;
    wanted->release_reference();
    drawn->release_reference();
}
