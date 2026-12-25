// Settings that the options' window changes (src/options.cpp) and the drawing
// asks for.
#ifndef E2150_OPTIONS_H
#define E2150_OPTIONS_H

// Which bars are drawn at a unit that's selected
extern "C" int g_shows_hit_points_bar;
extern "C" int g_shows_shield_bar;
extern "C" int g_shows_electronics_bar;
extern "C" int g_shows_temperature_bar;
extern "C" int g_shows_ammunition_bar;
extern "C" int g_shows_experience_bar;
extern "C" int g_shows_damaged_selection;   // Lost Souls' own: those of what was hit lately

extern "C" int g_command_tips_shown;        // the commands' tips are shown

#endif
