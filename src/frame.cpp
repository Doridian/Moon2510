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

extern "C" int DAT_00a66da4;            // the processor has SSE
extern "C" int DAT_009dd08c;            // Graph.Katmai: and it's to be used
extern "C" int DAT_009dd0fc;            // Graph.Avi: every frame is written to a file
extern "C" LightColour g_light_everywhere;  // the sun's light,
extern "C" LightColour g_ambient_light;  // the light everywhere,
extern "C" LightColour DAT_009dcfe8;    // and that one as the hour has it, kept while an object changes it
extern "C" float DAT_009dd078;          // the gamma: blue,
extern "C" float DAT_009dd07c;          // green,
extern "C" float DAT_009dd080;          // red

extern "C" void __stdcall FUN_0040b340(int a);

// All the textures' images let go of by the renderer
extern "C" void FUN_005fead0()
{
    for (int i = 0; i < g_texture_table.count; i++)
        g_texture_table.elements[i]->FUN_005ed3a0();
}

// How the nodes' vertices are lit from now on: with SSE if there's any, never,
// always, or by the sun alone
extern "C" void __stdcall FUN_005fee20(int how)
{
    switch (how) {
    case 0:
        if (DAT_00a66da4 && DAT_009dd08c) {
            DAT_009dd178 = DAT_009dd184;
            break;
        }
    case 1:
        DAT_009dd178 = DAT_009dd180;
        break;
    case 2:
        DAT_009dd178 = DAT_009dd184;
        break;
    case 3:
        DAT_009dd178 = DAT_009dd188;
        break;
    }
}

// Graph.Ambient, Graph.Diffuse
extern "C" int __stdcall FUN_005fdc20(const char *text)
{
    float red, green, blue;
    if (sscanf(text, "%f,%f,%f", &red, &green, &blue) == 3) {
        g_light_everywhere.parts[0] = red;
        g_light_everywhere.parts[1] = green;
        g_light_everywhere.parts[2] = blue;
        return 1;
    }
    return 0;
}

extern "C" int __stdcall FUN_005fdc80(const char *text)
{
    float red, green, blue;
    if (sscanf(text, "%f,%f,%f", &red, &green, &blue) == 3) {
        DAT_009dcfe8.parts[2] = g_ambient_light.parts[2] = blue;
        g_ambient_light.parts[0] = red;
        g_ambient_light.parts[1] = green;
        DAT_009dcfe8.parts[0] = red;
        DAT_009dcfe8.parts[1] = green;
        return 1;
    }
    return 0;
}

// Graph.SetGamma
extern "C" void __stdcall FUN_005ffa80(const char *text)
{
    float red, green, blue;
    sscanf(text, "%f,%f,%f", &red, &green, &blue);
    DAT_009dd078 = blue;
    DAT_009dd07c = green;
    DAT_009dd080 = red;
    if (DAT_009dd0d8)
        DAT_009dd074(red, green, blue);
}

// --- pictures ---------------------------------------------------------------------------

// The screen into a .bmp file, 24 bits a pixel. 0 if it can't be made
extern "C" int __stdcall FUN_005ff8b0(const char *name)
{
    IndexedFile file;
    file.FUN_006f5730(name, 2);
    if (!(file.mode & 3) || file.status) {
        file.FUN_006f5910();
        return 0;
    }
    DWORD *pixels = (DWORD *)allocate_cleared(DAT_009dcf3c * DAT_009dcf40 * 4);
    DAT_009dd084(0, 0, DAT_009dcf40 - 1, DAT_009dcf3c - 1, pixels);
    BYTE *picture = (BYTE *)allocate_cleared(DAT_009dcf3c * DAT_009dcf40 * 3);
    for (unsigned x = 0; x < DAT_009dcf40; x++) {
        for (unsigned y = 0; y < DAT_009dcf3c; y++) {
            DWORD pixel = pixels[DAT_009dcf40 * y + x];
            picture[((DAT_009dcf3c - y - 1) * DAT_009dcf40 + x) * 3 + 2] = (BYTE)pixel;
            picture[((DAT_009dcf3c - y - 1) * DAT_009dcf40 + x) * 3 + 1] = (BYTE)(pixel >> 8);
            picture[((DAT_009dcf3c - y - 1) * DAT_009dcf40 + x) * 3] = (BYTE)(pixel >> 16);
        }
    }
    // The size counts the header three times, as the original does
    BITMAPFILEHEADER header;
    BITMAPINFOHEADER info;
    info.biWidth = DAT_009dcf40;
    info.biHeight = DAT_009dcf3c;
    header.bfReserved1 = 0;
    header.bfReserved2 = 0;
    info.biCompression = 0;
    header.bfSize = (DAT_009dcf3c * DAT_009dcf40 + 18) * 3;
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
    file.Stream::write(picture, DAT_009dcf3c * DAT_009dcf40 * 3);
    deallocate(pixels);
    deallocate(picture);
    file.FUN_006f5910();
    return 1;
}

// Graph.ScreenShot: into the first file of SShot000.bmp to SShot999.bmp that
// isn't there yet
extern "C" void FUN_005ff7e0()
{
    char name[MAX_PATH] = "SShot000.bmp";
    for (int i = 0; i < 1000; i++) {
        name[5] = i / 100 + '0';
        name[6] = i / 10 % 10 + '0';
        name[7] = i % 10 + '0';
        if (!g_index.stamp_of(name))
            break;
    }
    FUN_005ff8b0(name);
}

// The same with Graph.Avi on, into Avi000.bmp and on
extern "C" void FUN_005ff700()
{
    if (!DAT_009dd0fc)
        return;
    FUN_0040b340(1);
    char name[MAX_PATH] = "Avi000.bmp";
    for (int i = 0; i < 1000; i++) {
        name[3] = i / 100 + '0';
        name[4] = i / 10 % 10 + '0';
        name[5] = i % 10 + '0';
        if (!g_index.stamp_of(name))
            break;
    }
    FUN_005ff8b0(name);
}
