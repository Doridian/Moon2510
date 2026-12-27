// The vehicles in the tunnels, through the ground (docs/PORT.md, "Units underground").
// The player's setting for it is among the picture's options (options.h).
//
// For the thread that draws.
#ifndef MOON_RENDER_UNDERGROUND_H
#define MOON_RENDER_UNDERGROUND_H

class MapObject;

namespace render {

// With the view on the surface: once its ground is drawn, before what stands on it
void draw_underground();
void show_underground(bool on);         // the setting (use_options)

// For a test: called each time that's done, with those that are shown
extern void (*underground_drawn)(const MapObject *const *shown, int count);

}

#endif
