// What a player may choose about the picture that the original doesn't have.
// The port's own renderer has them (renderer.cpp), OpenGL doesn't. All are off
// at first but the pictures of the player's own, of which there are none then: the picture is the original's.
//
// They're kept in moon2510.ini, with the port's other settings
#ifndef MOON_RENDER_OPTIONS_H
#define MOON_RENDER_OPTIONS_H

namespace render {

struct Options {
    int anti_aliasing;                  // samples a pixel: 0 off, 4 or 8
    int texture_filtering;              // 0 standard, else anisotropic, up to so much: 16
    bool own_pictures;                  // the player's pictures in place of the game's (larger.h)
    bool full_textures;                 // each texture in its full detail, not as the game asks by the distance
};

Options read_options();
void write_options(const Options &options);
// By a line's words, "anti-aliasing" "4": false if it's none of them
bool set_option(Options *options, const char *name, const char *value);

}

#endif
