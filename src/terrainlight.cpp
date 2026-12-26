// The day's light of a terrain's tiles (src/scenelight.cpp): what it is at
// each part of the day, and what the .lgh file beside the tiles' texture
// changes. It's a text of a block of settings, one to a line, some of them a
// name with how many follow and a block of those.
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "port.h"
#include "scene.h"
#include "stream.h"
#include "string.h"
#include "terrain.h"

#define LINE_SIZE 260

// The line without what's before and after its text
static __forceinline void trim(char *line)
{
    while (*line) {
        if (line[strlen(line) - 1] > ' ')
            break;
        line[strlen(line) - 1] = 0;
    }
    while (*line) {
        if (*line > ' ')
            break;
        char *c = line;
        do
            c[0] = c[1];
        while (*c++);
    }
}

static __forceinline void read_line(IndexedFile *file, char *line)
{
    file->read_source_line(line, LINE_SIZE, 4, 0);
    trim(line);
}

// How many of them each block has to have, and how much of a line's name is
// looked at
#define NAME_LENGTH 7

extern "C" int __stdcall read_colour_table(IndexedFile *file, char *line, const char *all,
                                           const char *one, float table[PARTS][3])
{
    int part = 0;
    if (atoi(line + strlen(all) + 1) == PARTS) {
        read_line(file, line);
        if (strcmp(line, "{") == 0) {
            for (part = 0; part < PARTS; part++) {
                read_line(file, line);
                if (_strnicmp(line, one, NAME_LENGTH) == 0) {
                    float red, green, blue;
                    if (sscanf(line + strlen(one) + 1, "%f,%f,%f", &red, &green, &blue) != 3)
                        break;
                    table[part][0] = red;
                    table[part][1] = green;
                    table[part][2] = blue;
                }
            }
            if (part == PARTS) {
                read_line(file, line);
                if (strcmp(line, "}") != 0)
                    part = 0;
            }
        }
    }
    return part == PARTS;
}

extern "C" int __stdcall read_fog_table(IndexedFile *file, char *line, const char *all,
                                        const char *one, float *first, float *second, float *third)
{
    int part = 0;
    if (atoi(line + strlen(all) + 1) == PARTS) {
        read_line(file, line);
        if (strcmp(line, "{") == 0) {
            for (part = 0; part < PARTS; part++) {
                read_line(file, line);
                if (_strnicmp(line, one, NAME_LENGTH) == 0) {
                    float a, b, c;
                    if (sscanf(line + strlen(one) + 1, "%f,%f,%f", &a, &b, &c) != 3)
                        break;
                    first[part] = a;
                    second[part] = b;
                    third[part] = c;
                }
            }
            if (part == PARTS) {
                read_line(file, line);
                if (strcmp(line, "}") != 0)
                    part = 0;
            }
        }
    }
    return part == PARTS;
}

// The original's own slip, not ours: it reads three numbers and asks for four, so
// that these tables always stay as they are. And it gives up inside the first of them,
// whose end load_terrain_look then takes for the file's: nothing after it counts. The
// port reads all four numbers, unless it's to look as the original does.
extern "C" int __stdcall read_light_table(IndexedFile *file, char *line, const char *all,
                                          const char *one, float table[PARTS][4])
{
    int part = 0;
    if (atoi(line + strlen(all) + 1) == PARTS) {
        read_line(file, line);
        if (strcmp(line, "{") == 0) {
            for (part = 0; part < PARTS; part++) {
                read_line(file, line);
                if (_strnicmp(line, one, NAME_LENGTH) == 0) {
                    float red, green, blue, alpha;
                    // Not in the call itself, which compilers warn of
                    const char *format = "%f,%f,%f";
#ifdef PORT
                    if (!original_look())
                        format = "%f,%f,%f,%f";
#endif
                    if (sscanf(line + strlen(one) + 1, format, &red, &green, &blue, &alpha) != 4)
                        break;
                    table[part][0] = red;
                    table[part][1] = green;
                    table[part][2] = blue;
                    table[part][3] = alpha * 255.0f;
                }
            }
            if (part == PARTS) {
                read_line(file, line);
                if (strcmp(line, "}") != 0)
                    part = 0;
            }
        }
    }
    return part == PARTS;
}

static __forceinline void set3(float table[PARTS][3], int part, float red, float green, float blue)
{
    table[part][0] = red;
    table[part][1] = green;
    table[part][2] = blue;
}

static __forceinline void set4(float table[PARTS][4], int part, float grey, float alpha)
{
    table[part][0] = grey;
    table[part][1] = grey;
    table[part][2] = grey;
    table[part][3] = alpha;
}

static __forceinline void set_fog(int part, float first, float second, float third)
{
    g_fog_a[part] = first;
    g_fog_b[part] = second;
    g_fog_c[part] = third;
}

#define IS(line, name) (_strnicmp(line, name, sizeof(name) - 1) == 0)

// What follows a setting's name, moved to the line's start
static __forceinline void take_name(char *line, int length)
{
    char *c = line + length;
    do
        c[-length] = *c;
    while (*c++);
    while (*line) {
        if (*line > ' ')
            break;
        char *c = line;
        do
            c[0] = c[1];
        while (*c++);
    }
}

extern "C" int __stdcall load_terrain_look(const char *tiles)
{
    if (!load_terrain_textures(tiles))
        return 0;
    g_fog_mode_2_as_1 = 0;
    set3(g_ambient_light_colours, 0, 0.05f, 0.05f, 0.05f);
    set3(g_ambient_light_colours, 1, 0.05f, 0.05f, 0.05f);
    set3(g_ambient_light_colours, 2, 0.25f, 0.25f, 0.25f);
    set3(g_ambient_light_colours, 3, 0.35f, 0.35f, 0.35f);
    set3(g_ambient_light_colours, 4, 0.35f, 0.35f, 0.35f);
    set3(g_ambient_light_colours, 5, 0.3f, 0.2f, 0.15f);
    set3(g_sun_light_colours, 0, 0.25f, 0.25f, 0.25f);
    set3(g_sun_light_colours, 1, 0.25f, 0.25f, 0.25f);
    set3(g_sun_light_colours, 2, 0.4f, 0.4f, 0.4f);
    set3(g_sun_light_colours, 3, 0.75f, 0.75f, 0.6f);
    set3(g_sun_light_colours, 4, 0.75f, 0.75f, 0.6f);
    set3(g_sun_light_colours, 5, 0.65f, 0.4f, 0.35f);
    g_sun_light_angle = 35;
    set4(g_rain_colours, 0, 0.5f, 48.0f);
    set4(g_rain_colours, 1, 0.5f, 48.0f);
    set4(g_rain_colours, 2, 0.8f, 48.0f);
    set4(g_rain_colours, 3, 1.0f, 56.0f);
    set4(g_rain_colours, 4, 1.0f, 56.0f);
    set4(g_rain_colours, 5, 0.8f, 48.0f);
    set4(g_rain_end_colours, 0, 0.5f, 0.0f);
    set4(g_rain_end_colours, 1, 0.5f, 0.0f);
    set4(g_rain_end_colours, 2, 0.8f, 0.0f);
    set4(g_rain_end_colours, 3, 1.0f, 0.0f);
    set4(g_rain_end_colours, 4, 1.0f, 0.0f);
    set4(g_rain_end_colours, 5, 0.8f, 0.0f);
    set4(g_snow_colours, 0, 0.5f, 255.0f);
    set4(g_snow_colours, 1, 0.5f, 255.0f);
    set4(g_snow_colours, 2, 0.8f, 255.0f);
    set4(g_snow_colours, 3, 1.0f, 255.0f);
    set4(g_snow_colours, 4, 1.0f, 255.0f);
    set4(g_snow_colours, 5, 0.8f, 255.0f);
    set4(g_snow_end_colours, 0, 0.5f, 0.0f);
    set4(g_snow_end_colours, 1, 0.5f, 0.0f);
    set4(g_snow_end_colours, 2, 0.8f, 0.0f);
    set4(g_snow_end_colours, 3, 1.0f, 0.0f);
    set4(g_snow_end_colours, 4, 1.0f, 0.0f);
    set4(g_snow_end_colours, 5, 0.8f, 0.0f);
    set3(g_fog_colours, 0, 0.0f, 0.0f, 0.0f);
    set3(g_fog_colours, 1, 0.0f, 0.0f, 0.0f);
    set3(g_fog_colours, 2, 0.5f, 0.5f, 0.5f);
    set3(g_fog_colours, 3, 0.7f, 0.7f, 0.7f);
    set3(g_fog_colours, 4, 0.7f, 0.7f, 0.7f);
    set3(g_fog_colours, 5, 0.6f, 0.4f, 0.3f);
    set_fog(0, 2.0f, 1.0f, 0.0f);
    set_fog(1, 2.0f, 1.0f, 0.0f);
    set_fog(2, 4.0f, 1.3f, 0.0f);
    set_fog(3, 4.0f, 1.0f, -100.0f);
    set_fog(4, 4.0f, 1.0f, -100.0f);
    set_fog(5, 2.0f, 1.0f, 0.0f);
    g_fog_colour[0] = 0.0f;
    g_fog_colour[1] = 0.0f;
    g_fog_colour[2] = 0.0f;

    ByteText name;
    name.make(tiles);
    {
        ByteText part;
        name.ref(name.left(&part, name.buffer->length - 3));
        part.release();
    }
    name.append("lgh");
    IndexedFile file;
    file.construct_called();
    if (file.open(name.buffer->text, MODE_READ)) {
        char line[LINE_SIZE];
        read_line(&file, line);
        if (_stricmp(line, "terrain") == 0) {
            read_line(&file, line);
            if (_stricmp(line, "{") == 0) {
                do {
                    read_line(&file, line);
                    if (IS(line, "FogType") && strlen(line) > sizeof("FogType")) {
                        take_name(line, sizeof("FogType"));
                        if (_stricmp(line, "black") == 0 || _stricmp(line, "any") == 0)
                            g_fog_mode_2_as_1 = _stricmp(line, "black") == 0;
                    } else if (IS(line, "SunLightAngle") && strlen(line) > sizeof("SunLightAngle")) {
                        take_name(line, sizeof("SunLightAngle") - 1);
                        g_sun_light_angle = atoi(line);
                    } else if (IS(line, "ambients")) {
                        read_colour_table(&file, line, "ambients", "ambient", g_sun_light_colours);
                    } else if (IS(line, "diffuses")) {
                        read_colour_table(&file, line, "diffuses", "diffuse", g_ambient_light_colours);
                    } else if (IS(line, "FogColors")) {
                        read_colour_table(&file, line, "FogColors", "FogColor", g_fog_colours);
                    } else if (IS(line, "RainDropColors")) {
                        read_light_table(&file, line, "RainDropColors", "RainDropColor", g_rain_colours);
                    } else if (IS(line, "RainDropEndColors")) {
                        read_light_table(&file, line, "RainDropEndColors", "RainDropEndColor",
                                         g_rain_end_colours);
                    } else if (IS(line, "SnowflakeColors")) {
                        read_light_table(&file, line, "SnowflakeColors", "SnowflakeColor", g_snow_colours);
                    } else if (IS(line, "SnowflakeEndColors")) {
                        read_light_table(&file, line, "SnowflakeEndColors", "SnowflakeEndColor",
                                         g_snow_end_colours);
                    } else if (IS(line, "FogParameters")) {
                        read_fog_table(&file, line, "FogParameters", "FogParameter", g_fog_a,
                                       g_fog_b, g_fog_c);
                    } else if (strcmp(line, "}") == 0)
                        break;
                } while (1);
            }
        }
    }
    file.destruct_called();
    name.release();
    return 1;
}
