// What the port's renderer (renderer.cpp) needs of a graphics card, all of it.
// Behind it is Vulkan (vulkan/). WebGPU could be: nothing here asks for more
// than it has. No wide lines, no triangle fans, no formats of 3 bytes, no
// constants outside of buffers, textures that never change once they're made.
//
// A device draws triangles on one picture, of the game's size, and keeps it: it
// can be read back, drawn on further, and laid on the window in any size.
// Buffers and pipelines are the device's own affair, as nobody above needs one
// by itself: a pass brings its vertices, and a draw's look names its pipeline.
//
// All of it is for the thread that draws.
#ifndef MOON_RENDER_DEVICE_H
#define MOON_RENDER_DEVICE_H

#include <stdint.h>
#include <string>
#include "modeldata.h"
#include "times.h"

namespace render {

// 40 bytes, all floats: the colours are what the game's arithmetic gives, not
// rounded to bytes, which would show in what's between two corners
struct Vertex {
    float place[3];                     // on the picture in pixels, y up from its bottom; the depth, 0 to 1
    float colour[4];                    // red, green, blue, alpha: the device holds each to 0 to 1
    float in_texture[2];                // u, v: 1 is the whole texture
    float not_fog;                      // 255 no fog, 0 nothing else
};

enum class Blend : uint8_t {
    None,
    Alpha,                              // by the source's alpha
    Add                                 // source + picture
};

// How triangles are drawn: what a pipeline and a sampler are made for
struct Look {
    Blend blend;
    bool writes_depth;
    bool tests_depth;                   // drawn where they're as near as what's there or nearer; else always
    bool smooth;                        // the texture's pixels blended, not the nearest; between levels always
    bool repeats;                       // the texture; else its edge goes on

    bool operator==(const Look &other) const
    {
        return blend == other.blend && writes_depth == other.writes_depth && tests_depth == other.tests_depth
            && smooth == other.smooth && repeats == other.repeats;
    }
};

// Triangles that are drawn alike, one after the other
struct Draw {
    Look look;
    uint32_t texture;                   // make_texture's; 0: none, only their colours
    float fog_colour[3];
    uint32_t first, count;              // of the pass's vertices, three a triangle
    uint32_t model;                     // or make_model's, count times, from the pass's places at first on. 0: none
    Part part;                          // whose time it is on the card (times.h)
    bool lays_shapes = false;           // of vertices: the pass's shapes are laid on the picture there (Shape)
    uint32_t water = 0;                 // of vertices: water, which looks like that one of the pass's, from 1 on (WaterLook)
};

// What water looks like in a view (shaders/water.frag), as the shader has it. Its corners say otherwise than
// others what the light on it is by their colour, how bright it may be by their alpha, and how deep and
// how high the water is by u and v, in tiles
struct WaterLook {
    float camera[4];                    // its place on the map; and how far the waves' round is, 0 to 1
    float across[4], up[4], ahead[4];   // a pixel's way over the map: its x times the first, its y times the second, and the third
    float sun[4], sun_colour[4];        // the direction to it; how much it glints is its colour's fourth
    float sky_above[4], sky_beside[4];
    float own_colour[4];                // the water's, and how much of what's below it covers
    float level_light[4];               // the hour's on it, without lamps
};

// A model as a flat shape, seen through what's before it. Shapes are drawn on a picture of their
// own before the pass, the later over the earlier. A draw then lays them on (shaders/shape.frag), with a
// line along each one's edge and a dark rim around that. Its corners say how, all of them the same: how much is
// seen of the inside, the line and the rim by their red, green and blue, how wide the line and the rim are
// by u and v, in pixels, and by not_fog whether edges are smoothed, 255, or not, 0
struct Shape {
    uint32_t model;                     // make_model's
    uint32_t place;                     // of the pass's places. Its ambient is the shape's colour here, and
                                        // u_moved its number, 1 to 255 of 255: where that changes there's an edge
};

// The shapes of a part of the picture, which are nowhere else. In pixels, y up
struct ShapeView {
    int left, bottom, width, height;
    uint32_t first, count;              // of the pass's shapes
};

// Draws in their order, which decides what's seen: a device may not change it
struct Pass {
    const float *clear_colour;          // the picture made this first (4 of them), or 0: it stays
    bool clears_depth;                  // and its depth made 1
    // Where a pixel is on the picture: place * scale + offset, from -1 to 1, y up
    float scale[2], offset[2];
    const Vertex *vertices;
    uint32_t vertex_count;
    const Draw *draws;
    uint32_t draw_count;
    const ModelScene *scenes;           // for the draws of models
    uint32_t scene_count;
    const ModelPlace *places;
    uint32_t place_count;
    const ModelCell *cells;
    uint32_t cell_count;
    const Shape *shapes;
    const ShapeView *shape_views;
    uint32_t shape_view_count;
    const WaterLook *waters;
    uint32_t water_count;
};

struct Size { int width, height; };

// What costs more than the original's picture and looks better. A card may have
// less than is asked for (WebGPU has 4 samples at the most): it takes what it has
struct Quality {
    int samples;                        // of each pixel, for smooth edges: 1, 2, 4 or 8
    int anisotropy;                     // of textures seen at a slant, for those drawn smooth: 1 to 16

    bool operator==(const Quality &other) const
    {
        return samples == other.samples && anisotropy == other.anisotropy;
    }
};

class Device {
public:
    virtual ~Device() {}

    virtual std::string name() = 0;     // the card's and its driver's, for the log
    virtual bool checked() = 0;         // the system's own checks look on, and tell the log of mistakes
    // The picture, made new and empty. False: there can't be one
    virtual bool make_picture(Size size, Quality quality) = 0;
    virtual Quality quality() = 0;      // the picture's, as it was made

    // A texture of 32 bits a pixel, red in the low byte, its levels one after the
    // other from the largest, each half of the one before. 0: there's no room
    virtual uint32_t make_texture(Size size, int levels, const uint32_t *pixels) = 0;
    // The caller is done with it. What was drawn with it, the next pass too, still is
    virtual void let_go_texture(uint32_t texture) = 0;
    // Those let go of are gone at once, for the room they take, not once the card
    // has got there by itself. Nothing may be left to draw with them
    virtual void free_textures() = 0;

    // A model's corners and its triangles, three indices each, clockwise as they face us
    // (y up). 0: there's no room
    virtual uint32_t make_model(const ModelCorner *corners, uint32_t corner_count, const uint32_t *indices,
                                uint32_t index_count) = 0;
    virtual void let_go_model(uint32_t model) = 0;      // as let_go_texture

    // These three are false once the card is lost: then all that it had is
    // gone, and only another device helps
    virtual bool draw(const Pass &pass) = 0;
    // A part of the picture, red in the low byte, its top line first
    virtual bool read(int left, int top, Size size, uint32_t *pixels) = 0;
    // The picture on the window, as large as fits in its own shape, black
    // around it. A window that can't be drawn on just now is no failure
    virtual bool show(Size window) = 0;

    virtual void wait() = 0;            // until the card has done all it was given
};

// By Vulkan, on the platform's window. 0: it can't be, and why
Device *open_vulkan(std::string *why);
// One that draws nothing (nothing.cpp)
Device *open_nothing();

}

#endif
