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

extern "C" int monitor_index(int monitor)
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

extern "C" int g_renderer_backend;      // the backend that's running: 2 the port's own, in Glide's place; 0 none
extern "C" int g_has_whole_screen;      // whether it has the whole screen
extern "C" int g_vertical_sync;         // Graph.VSync
extern "C" int g_uses_sse;              // Graph.Katmai
extern "C" int g_can_colour_corners;
extern "C" float g_half_device_width;  // half the width and the height, whichever the backend
extern "C" float g_half_device_height;     // and the height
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

// The original had three renderers, OpenGL, Glide and Direct3D. The port has its own in Glide's
// place (port/render/renderer.cpp)
extern "C" void stop_glide(int window);
extern "C" int start_glide_device(const GraphicsDevice *device, HWND window);

extern "C" void forget_texture_uploads();

static inline void construct_elements(KeptLook *elements, int count)
{
    memset((void *)elements, 0, count * sizeof(*elements));
    for (; count; count--, elements++)
        if (elements)
            elements->construct();
}

static inline void destruct_elements(KeptLook *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

// The backend stopped
static inline void stop_backend(int window)
{
    if (!g_renderer_backend)
        return;
    stop_glide(window);
    g_renderer_backend = 0;
}

// The renderer let go of, the window too if asked
extern "C" void stop_graphics_device(int window)
{
    for (int i = 0; i < g_texture_table.count; i++)
        g_texture_table.elements[i]->forget_uploads();
    stop_backend(window);
}

static inline void set_gamma(float red, float green, float blue)
{
    g_gamma_red = red;
    g_gamma_green = green;
    g_gamma_blue = blue;
    if (g_can_set_gamma)
        g_set_gamma(red, green, blue);
}

// A device of g_graphics_devices started, in its mode. 0 if it can't be
extern "C" int start_graphics_device(int index, HWND window)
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
    array_set_size_step(&g_drawn_vertices, MOST_VERTICES, -1, 1);
    array_set_size_step(&g_kept_vertices, 3 * MOST_KEPT_FACES, -1, 1);
    array_set_size_step(&g_kept_looks, MOST_KEPT_FACES, -1, 1);

    GraphicsDevice *device = (GraphicsDevice *)g_graphics_devices.elements[index];
    int started = start_glide_device(device, window);
    if (started) {
        g_renderer_backend = device->backend;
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
    return -1;
}

// --- the edges of the pictures --------------------------------------------------------------

// What to add to a picture's edges for its pixels to be the screen's, unless the settings
// gave it. The original finds it out by drawing a picture with each of the offsets there may
// be, and reading the screen back; its OpenGL's answer was half a pixel less, by how the
// driver settled the edges on pixels' middles. The port draws as Direct3D does
// (port/render/renderer.cpp), and this is Direct3D's answer, for either filter: the edges
// where they are, and the image half of one of its 32 pixels further
extern "C" void measure_picture_edges()
{
    if (!g_picture_edges_unmeasured)
        return;
    for (int linear = 0; linear < 2; linear++) {
        g_picture_edge_offset[linear] = g_picture_far_edge_offset[linear] = 0.0f;
        g_texture_edge_offset[linear] = g_texture_far_edge_offset[linear] = 1.0f / 64 + 1.0f / 65536;
    }
    g_set_texture_filter(1, 0);
    g_picture_edges_unmeasured = 0;
}
