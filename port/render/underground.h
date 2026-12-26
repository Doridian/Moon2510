// Vehicles in the tunnels, shown through the ground while the view is on the
// surface: their shapes, flat, in their player's colour (underground.cpp).
// Whichever renderer draws.
#ifndef MOON_RENDER_UNDERGROUND_H
#define MOON_RENDER_UNDERGROUND_H

namespace render {

// Whether they're shown: the player's setting, on without one, or what was
// said last. Never in pictures that are to be the original's own (src/port.h)
bool shows_underground();
// From the next frame on, and kept for the next time
void show_underground(bool on);

}

// For src/screendraw.cpp: drawn over the ground, before all that stands on it
extern "C" void moon_draw_underground();

#endif
