// Water with small moving waves, soft shores and the sky in it, in place of the original's
// pictures, of which there are four (docs/PORT.md, "Better water"). Only how it looks: where
// it is, and what's drawn before and after it, is draw_water's in src/terrain.cpp.
// Lava stays the original's.
//
// For the thread that draws.
#ifndef MOON_RENDER_WATER_H
#define MOON_RENDER_WATER_H

class Texture;
struct ScreenPoint;

namespace render {

struct WaterLook;

void show_better_water(bool on);        // the player's setting (use_options)

// A corner of a cell
struct WaterCorner {
    const ScreenPoint *point;
    const float *light;                 // what falls on the water there: red, green, blue
    float brightness;                   // 0 to 1, less in the fog of war
    float fog;                          // 255 none, 0 nothing else
    float height, deep;                 // the water's height on the map, and how far the ground is below it, in tiles:
                                        // less than 0 where it's above
};

// The water of a view begun, whose texture this is in the game: its colour is taken from there.
// False: the original's is wanted
bool begin_water(const Texture *original);
// A cell's: its corners left top, left bottom, right top and right bottom, of which those are wet
// that wet says (1, 4, 2 and 8); across: its two triangles meet from the left bottom to the right top
void draw_water_cell(const WaterCorner (&corners)[4], int wet, bool across);

// --- between water.cpp and renderer.cpp -----------------------------------------------------

// The renderer's: what the water drawn from here on looks like, false: there's no room for the waves;
// and three corners of it
bool set_water(const WaterLook &look);
void draw_water_triangle(const WaterCorner &a, const WaterCorner &b, const WaterCorner &c);

}

#endif
