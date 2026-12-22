// The cameras (src/camera.cpp) in saved games, and pushed on by how much time
// has gone by; and the frames counted by it.
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "game.h"
#include "levels.h"
#include "lists.h"
#include "stream.h"
#include "view.h"

extern "C" int DAT_009dcd60;            // the cameras move
extern "C" __int64 DAT_009dcda8;        // when they did last, or 0
extern "C" int DAT_00a66d74;            // the clock's rate in kHz, 0 until it's measured
extern "C" __int64 FUN_006f3060();      // the clock
extern "C" int FUN_006f3070();          // its rate measured

#define KEEP (-1.0f)                    // leaves a value as it is

__forceinline __int64 now()
{
    return FUN_006f3060();
}

// A time in seconds
__forceinline float seconds(__int64 time)
{
    if (!DAT_00a66d74)
        FUN_006f3070();
    return (float)time / ((float)(DWORD)DAT_00a66d74 * 1000.0f);
}

// --- saved -------------------------------------------------------------------------------

template <class T>
__forceinline void write(Class_0073d078 *stream, T value)
{
    stream->FUN_006f4990(&value, 4);
}

// The records written: each with its level and how many of that level's came
// before it, to find it by
extern "C" int __stdcall FUN_005f9a30(Class_0073d078 *stream)
{
    int counts[4] = { 0, 0, 0, 0 };
    write(stream, DAT_009dc7e0.field_8);
    int count = DAT_009dc7e0.field_8;
    for (int i = 0; i < count; i++) {
        write(stream, DAT_009dc7e0.field_4[i].field_88);
        int level = DAT_009dc7e0.field_4[i].field_88;
        write(stream, level < 0 ? -1 : counts[level]++);
        write(stream, DAT_009dc7e0.field_4[i].field_84);
        write(stream, DAT_009dc7e0.field_4[i].field_14[0]);
        write(stream, DAT_009dc7e0.field_4[i].field_14[1]);
        write(stream, DAT_009dc7e0.field_4[i].field_3c);
        write(stream, DAT_009dc7e0.field_4[i].field_1c);
        write(stream, DAT_009dc7e0.field_4[i].field_54);
        stream->FUN_006ef0b0(DAT_009dc7e0.field_4[i].field_c0);
    }
    return 1;
}

extern "C" int __stdcall FUN_005f9bc0(Class_0073d078 *stream)
{
    Class_0073d150 *followed = 0;
    int count;
    stream->FUN_006f4590(&count, 4);
    for (int i = 0; i < count; i++) {
        int level;
        int nth;
        int layer;
        float x;
        float y;
        float distance;
        float angle;
        float slope;
        stream->FUN_006f4590(&level, 4);
        stream->FUN_006f4590(&nth, 4);
        stream->FUN_006f4590(&layer, 4);
        stream->FUN_006f4590(&x, 4);
        stream->FUN_006f4590(&y, 4);
        stream->FUN_006f4590(&angle, 4);
        stream->FUN_006f4590(&distance, 4);
        stream->FUN_006f4590(&slope, 4);
        if (followed)
            followed->give_up();
        followed = 0;
        stream->FUN_006ef240(&followed);
        for (int camera = 0; camera < DAT_009dc7e0.field_8; camera++) {
            if (DAT_009dc7e0.field_4[camera].field_88 == level && nth-- == 0) {
                DAT_009dc7e0.field_4[camera].field_84 = layer;
                DAT_009dc7e0.field_4[camera].field_c8 = 1;
                Class_0073d150 *before = DAT_009dc7e0.field_4[camera].field_c0;
                DAT_009dc7e0.field_4[camera].field_c0 = followed;
                if (followed)
                    ++followed->field_8;
                if (before)
                    before->give_up();
                DAT_009dc7e0.field_4[camera].FUN_005fa7b0(x, y, distance, angle, slope);
                break;
            }
        }
    }
    if (followed)
        followed->give_up();
    return 1;
}

// --- pushed on ---------------------------------------------------------------------------

extern "C" void FUN_005f9de0()
{
    if (!DAT_009dcd60)
        return;
    Class_0073a940 *current = DAT_00767abc;
    __int64 time = now();
    if (!DAT_009dcda8)
        DAT_009dcda8 = time;
    // In 20ths of a second, a second at most
    float steps = seconds(time - DAT_009dcda8) * 20.0f;
    if (steps > 20.0f)
        steps = 20.0f;
    DAT_009dcda8 = time;
    for (int i = 0; i < DAT_009dc7e0.field_8; i++) {
        Type_005fb9b0 *camera = &DAT_009dc7e0.field_4[i];
        if ((!camera->field_b4 || camera->field_b8 <= 0)
            && (camera->field_20[0] != 0.0f || camera->field_20[1] != 0.0f)) {
            float ahead = steps * camera->field_20[0];
            camera->FUN_005fa7b0(ahead * camera->field_5c[0] + camera->field_14[0],
                                 ahead * camera->field_5c[1] + camera->field_14[1], KEEP, KEEP,
                                 KEEP);
            float aside = steps * camera->field_20[1];
            camera->FUN_005fa7b0(aside * camera->field_64[0] + camera->field_14[0],
                                 aside * camera->field_64[1] + camera->field_14[1], KEEP, KEEP,
                                 KEEP);
        }
        DAT_009dc7e0.field_4[i].FUN_005fa7b0(KEEP, KEEP, KEEP, KEEP, KEEP);
    }
    DAT_00767abc = current;
}

// --- the frames counted ------------------------------------------------------------------

// The last twenty frames: when each was, and what it drew
struct Type_009dcde8 {
    __int64 field_0;
    int field_8;
    int field_c;
};
enum { FRAMES = 20 };
extern "C" Type_009dcde8 DAT_009dcde8[FRAMES];
extern "C" int DAT_009dcddc;            // where the next goes,
extern "C" int DAT_009dcde0;            // and the first
extern "C" int DAT_009dd0ac;            // the triangles asked for,
extern "C" int DAT_009dd0b0;            // and drawn
extern "C" int DAT_009dcfc0;            // the pixels of the images drawn this frame
extern "C" float DAT_00751240;          // how many frames a second
extern "C" float DAT_009dd090;          // the longest of them, in seconds
extern "C" int DAT_00a66da4;
extern "C" int DAT_009dd08c;
extern "C" const char DAT_00751470[];   // the formats of what's shown
extern "C" const char DAT_00751464[];
extern "C" const char DAT_00751458[];
extern "C" void FUN_00619810(int column, int row, const char *format, ...);

extern "C" void FUN_005feb80()
{
    int last = DAT_009dcddc;
    DAT_009dcde8[last].field_0 = now();
    DAT_009dcde8[last].field_8 = DAT_009dd0ac;
    DAT_009dcde8[last].field_c = DAT_009dd0b0;
    int first = DAT_009dcde0;
    DAT_009dcddc = last + 1 >= FRAMES ? last + 1 - FRAMES : last + 1;
    if (DAT_009dcddc == DAT_009dcde0)
        DAT_009dcde0++;
    if (DAT_009dcde0 >= FRAMES)
        DAT_009dcde0 -= FRAMES;
    __int64 elapsed = DAT_009dcde8[last].field_0 - DAT_009dcde8[first].field_0;
    if (elapsed) {
        char text[100];
        float time = seconds(elapsed);
        int frames = DAT_009dcddc - DAT_009dcde0;
        if (frames < 0)
            frames += FRAMES;
        DAT_00751240 = frames / time;
        if (DAT_00a66da4 && DAT_009dd08c) {
            float most = (50 - rand() % 100) * 0.001f + 20.0f;
            float more = DAT_00751240 * 1.15f;
            DAT_00751240 = most <= more ? most : more;
        }
        sprintf(text, DAT_00751470, DAT_00751240);
        FUN_00619810(3, 5, text);
        sprintf(text, DAT_00751464, DAT_009dd0b0, DAT_009dd0ac);
        FUN_00619810(3, 6, text);
        sprintf(text, DAT_00751458, (__int64)(DWORD)DAT_009dcfc0 * 0xab0 / 0x400 / 0x400);
        FUN_00619810(3, 7, text);
    }
    __int64 longest = 0;
    for (int i = 0; i < FRAMES; i++) {
        __int64 took = DAT_009dcde8[(i + 1) % FRAMES].field_0 - DAT_009dcde8[i].field_0;
        if (took > longest)
            longest = took;
    }
    DAT_009dd090 = seconds(longest);
    DAT_009dd0ac = 0;
    DAT_009dd0b0 = 0;
}
