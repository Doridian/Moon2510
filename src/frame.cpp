// What belongs to every frame, whichever renderer draws it: how the meshes'
// vertices are lit, the light's colours set by the console, the gamma, and
// the frame written to a .bmp file.
#include <windows.h>
#include <stdio.h>
#include "globals.h"
#include "index.h"
#include "mesh.h"
#include "renderer.h"
#include "stream.h"

extern "C" int g_has_sse;               // the processor has SSE
extern "C" int g_uses_sse;              // Graph.Katmai: and it's to be used
extern "C" int g_saves_every_frame;     // Graph.Avi: every frame is written to a file
extern "C" LightColour g_sun_colour;        // the sun's light,
extern "C" LightColour g_ambient_light;  // the light everywhere,
extern "C" LightColour g_scene_ambient_light;  // and that one as the hour has it, kept while an object
                                               // changes it
extern "C" float g_gamma_blue;          // the gamma: blue,
extern "C" float g_gamma_green;         // green,
extern "C" float g_gamma_red;           // red

extern "C" void __stdcall set_frame_limit_off(int a);

// All the textures' images let go of by the renderer
extern "C" void forget_texture_uploads()
{
    for (int i = 0; i < g_texture_table.count; i++)
        g_texture_table.elements[i]->forget_uploads();
}

// How the nodes' vertices are lit from now on: with SSE if there's any, never,
// always, or by the sun alone
extern "C" void __stdcall choose_vertex_lighting(int how)
{
    switch (how) {
    case 0:
        if (g_has_sse && g_uses_sse) {
            g_project_vertices = g_project_near_lights_sse;
            break;
        }
    case 1:
        g_project_vertices = g_project_near_lights;
        break;
    case 2:
        g_project_vertices = g_project_near_lights_sse;
        break;
    case 3:
        g_project_vertices = g_project_sun_alone;
        break;
    }
}

// Graph.Ambient, Graph.Diffuse
extern "C" int __stdcall graph_ambient_command(const char *text)
{
    float red, green, blue;
    if (sscanf(text, "%f,%f,%f", &red, &green, &blue) == 3) {
        g_sun_colour.parts[0] = red;
        g_sun_colour.parts[1] = green;
        g_sun_colour.parts[2] = blue;
        return 1;
    }
    return 0;
}

extern "C" int __stdcall graph_diffuse_command(const char *text)
{
    float red, green, blue;
    if (sscanf(text, "%f,%f,%f", &red, &green, &blue) == 3) {
        g_scene_ambient_light.parts[2] = g_ambient_light.parts[2] = blue;
        g_ambient_light.parts[0] = red;
        g_ambient_light.parts[1] = green;
        g_scene_ambient_light.parts[0] = red;
        g_scene_ambient_light.parts[1] = green;
        return 1;
    }
    return 0;
}

// Graph.SetGamma
extern "C" void __stdcall graph_set_gamma_command(const char *text)
{
    float red, green, blue;
    sscanf(text, "%f,%f,%f", &red, &green, &blue);
    g_gamma_blue = blue;
    g_gamma_green = green;
    g_gamma_red = red;
    if (g_can_set_gamma)
        g_set_gamma(red, green, blue);
}

// --- pictures ---------------------------------------------------------------------------

// The screen into a .bmp file, 24 bits a pixel. 0 if it can't be made
extern "C" int __stdcall save_screen_as(const char *name)
{
    IndexedFile file;
    file.construct_opened(name, 2);
    if (!(file.mode & 3) || file.status) {
        file.destruct_called();
        return 0;
    }
    DWORD *pixels = (DWORD *)allocate_cleared(g_device_height * g_device_width * 4);
    g_read_screen(0, 0, g_device_width - 1, g_device_height - 1, pixels);
    BYTE *picture = (BYTE *)allocate_cleared(g_device_height * g_device_width * 3);
    for (unsigned x = 0; x < g_device_width; x++) {
        for (unsigned y = 0; y < g_device_height; y++) {
            DWORD pixel = pixels[g_device_width * y + x];
            picture[((g_device_height - y - 1) * g_device_width + x) * 3 + 2] = (BYTE)pixel;
            picture[((g_device_height - y - 1) * g_device_width + x) * 3 + 1] = (BYTE)(pixel >> 8);
            picture[((g_device_height - y - 1) * g_device_width + x) * 3] = (BYTE)(pixel >> 16);
        }
    }
    // The size counts the header three times, as the original does
    BITMAPFILEHEADER header;
    BITMAPINFOHEADER info;
    info.biWidth = g_device_width;
    info.biHeight = g_device_height;
    header.bfReserved1 = 0;
    header.bfReserved2 = 0;
    info.biCompression = 0;
    header.bfSize = (g_device_height * g_device_width + 18) * 3;
    info.biXPelsPerMeter = 100;
    info.biYPelsPerMeter = 100;
    info.biSizeImage = 0;
    info.biClrUsed = 0;
    info.biClrImportant = 0;
    header.bfType = 0x4d42;
    header.bfOffBits = sizeof header + sizeof info;
    info.biSize = sizeof info;
    info.biPlanes = 1;
    info.biBitCount = 24;
    file.Stream::write(&header, sizeof header);
    file.Stream::write(&info, sizeof info);
    file.Stream::write(picture, g_device_height * g_device_width * 3);
    deallocate(pixels);
    deallocate(picture);
    file.destruct_called();
    return 1;
}

// Graph.ScreenShot: into the first file of SShot000.bmp to SShot999.bmp that
// isn't there yet
extern "C" void save_screen_picture()
{
    char name[MAX_PATH] = "SShot000.bmp";
    for (int i = 0; i < 1000; i++) {
        name[5] = i / 100 + '0';
        name[6] = i / 10 % 10 + '0';
        name[7] = i % 10 + '0';
        if (!g_index.stamp_of(name))
            break;
    }
    save_screen_as(name);
}

// The same with Graph.Avi on, into Avi000.bmp and on
extern "C" void save_film_picture()
{
    if (!g_saves_every_frame)
        return;
    set_frame_limit_off(1);
    char name[MAX_PATH] = "Avi000.bmp";
    for (int i = 0; i < 1000; i++) {
        name[3] = i / 100 + '0';
        name[4] = i / 10 % 10 + '0';
        name[5] = i % 10 + '0';
        if (!g_index.stamp_of(name))
            break;
    }
    save_screen_as(name);
}
