// What a graphics card is given of the models (device.h), as shaders/model.vert reads it.
// src/meshproject.cpp fills the two that change with the frame.
#ifndef MOON_RENDER_MODELDATA_H
#define MOON_RENDER_MODELDATA_H

#include <stdint.h>

namespace render {

// A model's corner as the card keeps it, in the model's own axes (shaders/model.vert)
struct ModelCorner {
    float place[3];
    float normal[3];
    float in_texture[2];
};

// What the models of a view have in common. The shaders read it and the two below as they
// lie here: only numbers of 32 bits, and a multiple of 16 bytes
struct ModelScene {
    float tile_pixels, middle[2];       // pixels at depth 1, and the middle of the picture
    float light_share;                  // how much of the map's lights a model takes
    float depth_scale, depth_offset;    // from the depth in the view to the picture's
    float unlit_brightness;             // of textures that aren't lit
    uint32_t first_cell;                // of the pass's cells
    float sun[4];                       // red, green, blue; one unused
    float sun_in_water[4];              // the same a tile deep, and the light everywhere there
    float ambient_in_water[4];
    int32_t cell_offset;                // row * cells_in_row + column - this: a cell's place
    int32_t cells_in_row, cell_count;
    int32_t unused;
};

// Where a model is, and what's its own of the light
struct ModelPlace {
    float across[4], up[4], away[4];    // from the model's axes to the camera's: x, y, z and what's added
    float map_x[4], map_y[4];           // and to the map's
    float sun_direction[3];             // in the model's axes, as long as the model is stretched
    float water;                        // how high the water is above its middle, in its own height
    float ambient[3];                   // the light everywhere
    float u_moved;                      // how far its texture has moved
    uint32_t scene;                     // of the pass's
    uint32_t is_unlit, is_fogged;
    float away_rest;                    // what away[3] lost as it was rounded to 32 bits
};

// How the map looks at a cell's middle: src/terrain.h's CellLook
struct ModelCell {
    float light[3];
    float brightness;
    int32_t alike_sides;                // 1: no difference along x, 2: along y, 3: neither
    float fog;                          // 255 none
    float distance;                     // (not read)
};

}

#endif
