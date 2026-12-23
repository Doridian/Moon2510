// What the window's two makers and events.cpp share: the platform layer's
// own, not for the game.
#ifndef MOON_PLATFORM_EVENTS_H
#define MOON_PLATFORM_EVENTS_H

#include "window.h"

namespace platform {

// Given by sdl/ or headless/: what has come from the system, by push_event
void pump_events();

}

#endif
