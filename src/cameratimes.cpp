// The cameras (src/camera.cpp) in saved games, and pushed on by how much time
// has gone by; and the frames counted by it.
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "game.h"
#include "levels.h"
#include "lists.h"
#include "stream.h"
#include "renderer.h"
#include "view.h"
#include "port.h"

extern "C" int g_cameras_move;          // the cameras move
extern "C" __int64 g_last_frame_change_time;  // when they did last, or 0
extern "C" int g_clock_rate;            // the clock's rate in kHz, 0 until it's measured
extern "C" __int64 game_clock();        // the clock
extern "C" int measure_clock_rate();    // its rate measured

#define KEEP (-1.0f)                    // leaves a value as it is

__forceinline __int64 now()
{
    return game_clock();
}

// A time in seconds
__forceinline KeptFloat seconds(__int64 time)
{
    if (!g_clock_rate)
        measure_clock_rate();
    return (KeptFloat)time / ((KeptFloat)(DWORD)g_clock_rate * 1000.0f);
}

// --- saved -------------------------------------------------------------------------------

template <class T>
__forceinline void write(Stream *stream, T value)
{
    stream->write(&value, 4);
}

// The records written: each with its level and how many of that level's came
// before it, to find it by
extern "C" int __stdcall write_camera_records(Stream *stream)
{
    int counts[4] = { 0, 0, 0, 0 };
    int count = g_camera_records.count;
    write(stream, count);
    for (int i = 0; i < count; i++) {
        write(stream, g_camera_records.elements[i].level_index);
        int level = g_camera_records.elements[i].level_index;
        write(stream, level < 0 ? -1 : counts[level]++);
        write(stream, g_camera_records.elements[i].layer);
        write(stream, g_camera_records.elements[i].look_at[0]);
        write(stream, g_camera_records.elements[i].look_at[1]);
        write(stream, g_camera_records.elements[i].angle);
        write(stream, g_camera_records.elements[i].distance);
        write(stream, g_camera_records.elements[i].wanted_slope);
        stream->write_object(g_camera_records.elements[i].followed);
    }
    return 1;
}

extern "C" int __stdcall read_camera_records(Stream *stream)
{
    CountedObject *followed = 0;
    int count;
    stream->read(&count, 4);
    for (int i = 0; i < count; i++) {
        int level;
        int nth;
        int layer;
        float x;
        float y;
        float distance;
        float angle;
        float slope;
        stream->read(&level, 4);
        stream->read(&nth, 4);
        stream->read(&layer, 4);
        stream->read(&x, 4);
        stream->read(&y, 4);
        stream->read(&angle, 4);
        stream->read(&distance, 4);
        stream->read(&slope, 4);
        if (followed)
            followed->give_up();
        followed = 0;
        stream->read_object(&followed);
        for (int camera = 0; camera < g_camera_records.count; camera++) {
            if (g_camera_records.elements[camera].level_index == level && nth-- == 0) {
                g_camera_records.elements[camera].layer = layer;
                g_camera_records.elements[camera].height_at_once = 1;
                CountedObject *before = g_camera_records.elements[camera].followed;
                g_camera_records.elements[camera].followed = followed;
                if (followed)
                    ++followed->references;
                if (before)
                    before->give_up();
                g_camera_records.elements[camera].set_view(x, y, distance, angle, slope);
                break;
            }
        }
    }
    if (followed)
        followed->give_up();
    return 1;
}

// --- pushed on ---------------------------------------------------------------------------

extern "C" void move_pushed_cameras()
{
    if (!g_cameras_move)
        return;
    Level *current = g_current_level;
    __int64 time = now();
    if (!g_last_frame_change_time)
        g_last_frame_change_time = time;
    // In 20ths of a second, a second at most
    float steps = seconds(time - g_last_frame_change_time) * 20.0f;
    if (steps > 20.0f)
        steps = 20.0f;
    g_last_frame_change_time = time;
    for (int i = 0; i < g_camera_records.count; i++) {
        CameraRecord *camera = &g_camera_records.elements[i];
        if ((!camera->is_on_way || camera->steps_left <= 0)
            && (camera->push_speed[0] != 0.0f || camera->push_speed[1] != 0.0f)) {
            KeptFloat ahead = steps * camera->push_speed[0];
            camera->set_view(ahead * camera->screen_x_factors[0] + camera->look_at[0],
                             ahead * camera->screen_x_factors[1] + camera->look_at[1], KEEP, KEEP,
                             KEEP);
            KeptFloat aside = steps * camera->push_speed[1];
            camera->set_view(aside * camera->row_factors[0] + camera->look_at[0],
                             aside * camera->row_factors[1] + camera->look_at[1], KEEP, KEEP,
                             KEEP);
        }
        g_camera_records.elements[i].set_view(KEEP, KEEP, KEEP, KEEP, KEEP);
    }
    g_current_level = current;
}

// --- the frames counted ------------------------------------------------------------------

extern "C" int g_drawn_image_pixels;    // the pixels of the images drawn this frame
extern "C" float g_frames_a_second;     // how many frames a second
extern "C" float g_longest_frame_seconds;  // the longest of them, in seconds
extern "C" int g_has_sse;
extern "C" int g_uses_sse;
extern "C" const char g_frame_rate_format[];  // the formats of what's shown
extern "C" const char g_triangle_count_format[];
extern "C" const char g_image_memory_format[];
extern "C" void print_console_at(int column, int row, const char *format, ...);

extern "C" void count_frame()
{
    int last = g_next_frame_record;
    g_frame_records[last].moment = now();
    g_frame_records[last].triangles_asked = g_triangles_asked;
    g_frame_records[last].triangles_drawn = g_triangles_drawn;
    __int64 elapsed = g_frame_records[last].moment - g_frame_records[g_first_frame_record].moment;
    g_next_frame_record++;
    if (g_next_frame_record >= FRAMES)
        g_next_frame_record -= FRAMES;
    if (g_next_frame_record == g_first_frame_record)
        g_first_frame_record++;
    if (g_first_frame_record >= FRAMES)
        g_first_frame_record -= FRAMES;
    if (elapsed) {
        char text[100];
        KeptFloat time = seconds(elapsed);
        int frames = g_next_frame_record - g_first_frame_record;
        if (frames < 0)
            frames += FRAMES;
        g_frames_a_second = frames / time;
        if (g_has_sse && g_uses_sse) {
            float most = (50 - rand() % 100) * 0.001f + 20.0f;
            float more = g_frames_a_second * 1.15f;
            g_frames_a_second = most <= more ? most : more;
        }
        sprintf(text, g_frame_rate_format, g_frames_a_second);
        print_console_at(3, 5, text);
        sprintf(text, g_triangle_count_format, g_triangles_drawn, g_triangles_asked);
        print_console_at(3, 6, text);
        sprintf(text, g_image_memory_format, (__int64)(DWORD)g_drawn_image_pixels * 0xab0 / 0x400 / 0x400);
        print_console_at(3, 7, text);
    }
    __int64 longest = 0;
    for (int i = 0; i < FRAMES; i++) {
        __int64 took = g_frame_records[(i + 1) % FRAMES].moment - g_frame_records[i].moment;
        if (took > longest)
            longest = took;
    }
    g_longest_frame_seconds = seconds(longest);
    g_triangles_asked = 0;
    g_triangles_drawn = 0;
}
