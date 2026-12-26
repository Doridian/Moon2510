// What a player may choose about the picture that the original doesn't have.
// The port's own renderer has them (renderer.cpp), OpenGL doesn't. All are off
// at first but the pictures of the player's own, of which there are none then: the picture is the original's.
//
// They're kept in moon2510.ini, with the port's other settings
// (port/runtime/display.cpp)
#ifndef MOON_RENDER_OPTIONS_H
#define MOON_RENDER_OPTIONS_H

namespace render {

struct Options {
    int anti_aliasing;                  // samples a pixel: 0 off, 2, 4 or 8
    int texture_filtering;              // 0 standard, else anisotropic, up to so much: 16
    bool own_pictures;                  // the player's pictures in place of the game's (larger.h)
    bool full_textures;                 // each texture in its full detail, not as the game asks by the distance
};

Options read_options();                 // the file's: what can't be is as at first
void write_options(const Options &now, const Options &before);  // those that aren't the same
// In force from now on, also while the renderer runs: on its thread, between two
// frames (renderer.cpp)
void use_options(const Options &options);
// Vulkan only on a graphics card, not one that a program plays: OpenGL draws then
void need_card(bool needed);
// Nothing is drawn at all, for a test whose pictures nobody asks for: before the renderer starts
void draw_nothing();
// How many samples a pixel the picture has, if that's fewer than it was to have: 1 for
// none at all. 0: as many, or Vulkan doesn't draw
int most_samples();
// By a line's words, "anti-aliasing" "4": false if it's none of them
bool set_option(Options *options, const char *name, const char *value);

}

#endif
