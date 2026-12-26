// What a player chooses about the picture and the window: kept in moon2510.ini,
// asked for on the command's line for one run (main.cpp), or changed in the game
// (displaypage.cpp), at once and without a new start.
#ifndef MOON_DISPLAY_H
#define MOON_DISPLAY_H

#include "../platform/window.h"
#include "../render/options.h"

enum { LEAST_FRAMES = 20, MOST_FRAMES = 240 };

struct DisplaySettings {
    platform::WindowSize size;          // the picture's; 0 by 0: by the monitor's
    bool whole_screen;
    int frames;                         // so many a second at most; 0: by the monitor's
    bool vulkan;                        // it draws, not OpenGL,
    bool only_with_card;                // but only on a graphics card: nobody has chosen it
    render::Options picture;
};

bool operator==(const DisplaySettings &a, const DisplaySettings &b);

// "1920x1080", or "fit" for one by the monitor's. False: it's none that can be
bool moon_read_size(const char *text, platform::WindowSize *size);
// The size a picture has with these settings
platform::WindowSize moon_picture_size(const DisplaySettings &settings);

// What the file has. What isn't there or can't be is as without a file
DisplaySettings moon_saved_display();
// The game's start with these: they're what is in force
void moon_start_display(const DisplaySettings &settings);
// What is in force, also where Alt+Enter has changed it
DisplaySettings moon_display();
// Between the original's frames, for the display to have so many a second. Not
// done by moon_start_display: the harness has the original's frames only
void moon_limit_frames(int frames);
// How many a second those are, by the monitor too
int moon_frame_limit(int frames);
// Chosen in the game: in force before the next frame, and saved. Another size,
// renderer, or window or whole screen only once the player says so: else they go back
void moon_choose_display(const DisplaySettings &settings);
// Each frame, on the main thread, before anything of it is drawn
void moon_display_frame();

#endif
