// The day's light of a terrain's tiles (src/scenelight.cpp): what it is at
// each part of the day, and what the .lgh file beside the tiles' texture
// changes. It's a text of a block of settings, one to a line, some of them a
// name with how many follow and a block of those.
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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

static __forceinline void read_line(Class_0073d0b4 *file, char *line)
{
    file->FUN_006f4370(line, LINE_SIZE, 4, 0);
    trim(line);
}

// How many of them each block has to have, and how much of a line's name is
// looked at
#define NAME_LENGTH 7

extern "C" int __stdcall FUN_005cda70(Class_0073d0b4 *file, char *line, const char *all,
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

extern "C" int __stdcall FUN_005cdd10(Class_0073d0b4 *file, char *line, const char *all,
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

// The original reads three numbers and asks for four, so that these tables
// always stay as they are
extern "C" int __stdcall FUN_005cdfc0(Class_0073d0b4 *file, char *line, const char *all,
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
    DAT_009db7c0[part] = first;
    DAT_009db7a8[part] = second;
    DAT_009db790[part] = third;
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

extern "C" int __stdcall FUN_005ce270(const char *tiles)
{
    if (!FUN_00609c10(tiles))
        return 0;
    DAT_00a308a0 = 0;
    set3(DAT_009db740, 0, 0.05f, 0.05f, 0.05f);
    set3(DAT_009db740, 1, 0.05f, 0.05f, 0.05f);
    set3(DAT_009db740, 2, 0.25f, 0.25f, 0.25f);
    set3(DAT_009db740, 3, 0.35f, 0.35f, 0.35f);
    set3(DAT_009db740, 4, 0.35f, 0.35f, 0.35f);
    set3(DAT_009db740, 5, 0.3f, 0.2f, 0.15f);
    set3(DAT_009db6f8, 0, 0.25f, 0.25f, 0.25f);
    set3(DAT_009db6f8, 1, 0.25f, 0.25f, 0.25f);
    set3(DAT_009db6f8, 2, 0.4f, 0.4f, 0.4f);
    set3(DAT_009db6f8, 3, 0.75f, 0.75f, 0.6f);
    set3(DAT_009db6f8, 4, 0.75f, 0.75f, 0.6f);
    set3(DAT_009db6f8, 5, 0.65f, 0.4f, 0.35f);
    DAT_007501a8 = 35;
    set4(DAT_009db698, 0, 0.5f, 48.0f);
    set4(DAT_009db698, 1, 0.5f, 48.0f);
    set4(DAT_009db698, 2, 0.8f, 48.0f);
    set4(DAT_009db698, 3, 1.0f, 56.0f);
    set4(DAT_009db698, 4, 1.0f, 56.0f);
    set4(DAT_009db698, 5, 0.8f, 48.0f);
    set4(DAT_009db638, 0, 0.5f, 0.0f);
    set4(DAT_009db638, 1, 0.5f, 0.0f);
    set4(DAT_009db638, 2, 0.8f, 0.0f);
    set4(DAT_009db638, 3, 1.0f, 0.0f);
    set4(DAT_009db638, 4, 1.0f, 0.0f);
    set4(DAT_009db638, 5, 0.8f, 0.0f);
    set4(DAT_009db5d8, 0, 0.5f, 255.0f);
    set4(DAT_009db5d8, 1, 0.5f, 255.0f);
    set4(DAT_009db5d8, 2, 0.8f, 255.0f);
    set4(DAT_009db5d8, 3, 1.0f, 255.0f);
    set4(DAT_009db5d8, 4, 1.0f, 255.0f);
    set4(DAT_009db5d8, 5, 0.8f, 255.0f);
    set4(DAT_009db578, 0, 0.5f, 0.0f);
    set4(DAT_009db578, 1, 0.5f, 0.0f);
    set4(DAT_009db578, 2, 0.8f, 0.0f);
    set4(DAT_009db578, 3, 1.0f, 0.0f);
    set4(DAT_009db578, 4, 1.0f, 0.0f);
    set4(DAT_009db578, 5, 0.8f, 0.0f);
    set3(DAT_009db528, 0, 0.0f, 0.0f, 0.0f);
    set3(DAT_009db528, 1, 0.0f, 0.0f, 0.0f);
    set3(DAT_009db528, 2, 0.5f, 0.5f, 0.5f);
    set3(DAT_009db528, 3, 0.7f, 0.7f, 0.7f);
    set3(DAT_009db528, 4, 0.7f, 0.7f, 0.7f);
    set3(DAT_009db528, 5, 0.6f, 0.4f, 0.3f);
    set_fog(0, 2.0f, 1.0f, 0.0f);
    set_fog(1, 2.0f, 1.0f, 0.0f);
    set_fog(2, 4.0f, 1.3f, 0.0f);
    set_fog(3, 4.0f, 1.0f, -100.0f);
    set_fog(4, 4.0f, 1.0f, -100.0f);
    set_fog(5, 2.0f, 1.0f, 0.0f);
    DAT_009db7f0[0] = 0.0f;
    DAT_009db7f0[1] = 0.0f;
    DAT_009db7f0[2] = 0.0f;

    Type_006fe590 name;
    name.make(tiles);
    {
        Type_006fe590 part;
        name.ref(name.FUN_006ff440(&part, name.field_0->field_8 - 3));
        part.release();
    }
    name.append("lgh");
    Class_0073d0b4 file;
    file.FUN_006f54f0();
    if (file.FUN_006f59d0(name.field_0->field_c, MODE_READ)) {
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
                            DAT_00a308a0 = _stricmp(line, "black") == 0;
                    } else if (IS(line, "SunLightAngle") && strlen(line) > sizeof("SunLightAngle")) {
                        take_name(line, sizeof("SunLightAngle") - 1);
                        DAT_007501a8 = atoi(line);
                    } else if (IS(line, "ambients")) {
                        FUN_005cda70(&file, line, "ambients", "ambient", DAT_009db6f8);
                    } else if (IS(line, "diffuses")) {
                        FUN_005cda70(&file, line, "diffuses", "diffuse", DAT_009db740);
                    } else if (IS(line, "FogColors")) {
                        FUN_005cda70(&file, line, "FogColors", "FogColor", DAT_009db528);
                    } else if (IS(line, "RainDropColors")) {
                        FUN_005cdfc0(&file, line, "RainDropColors", "RainDropColor", DAT_009db698);
                    } else if (IS(line, "RainDropEndColors")) {
                        FUN_005cdfc0(&file, line, "RainDropEndColors", "RainDropEndColor",
                                     DAT_009db638);
                    } else if (IS(line, "SnowflakeColors")) {
                        FUN_005cdfc0(&file, line, "SnowflakeColors", "SnowflakeColor", DAT_009db5d8);
                    } else if (IS(line, "SnowflakeEndColors")) {
                        FUN_005cdfc0(&file, line, "SnowflakeEndColors", "SnowflakeEndColor",
                                     DAT_009db578);
                    } else if (IS(line, "FogParameters")) {
                        FUN_005cdd10(&file, line, "FogParameters", "FogParameter", DAT_009db7c0,
                                     DAT_009db7a8, DAT_009db790);
                    } else if (strcmp(line, "}") == 0)
                        break;
                } while (1);
            }
        }
    }
    file.FUN_006f5910();
    name.release();
    return 1;
}
