// Pictures that a player puts in place of the game's: larger ones of the
// interface's textures, or any others of any texture (docs/PORT.md, "Pictures of the player's own").
//
// They are PNG files in the user's directory, by the texture's own path
// without its ending and its image's number:
//     Pictures/Interface/dial32UCSs_009.png     for Interface\dial32UCSs.tex, its image 9
// or a directory further down, so that several collections can be there side by side:
//     Pictures/Anything/Interface/dial32UCSs_009.png
// The first by name wins, those that aren't in a collection before all. A
// texture of one image does without the number too. Case is ignored.
//     Pictures/Interface/dial64UCSs_003_32x4.png
// is 32 of the image across and 4 down: what the game lays side by side runs on
// over them, by its place on the screen across and in its window down, and isn't
// the same again every 64 pixels. That goes for a part as wide or as high as its image; others are
// taken from the picture's upper left corner.
//
// The game never knows: its image keeps its size, its pixels and its place, and
// only what the renderer uploads is another. So nothing that's played can change by it.
#ifndef MOON_RENDER_LARGER_H
#define MOON_RENDER_LARGER_H

#include <stdint.h>
#include <vector>

class TextureImageArray;
struct TextureImage;

// What there is for a texture's images, noted in them as its file has been read
extern "C" void moon_find_larger(TextureImageArray *images, const char *name);

// Whether an image's picture has been unpacked since the image was uploaded without it: those of the
// world's textures are unpacked beside the game, as that takes longer than a frame has
extern "C" int moon_larger_has_come(const TextureImage *image);

// How many of a texture's image its picture has across and down: 1 by 1 if there's none
extern "C" void moon_larger_repeats(const TextureImage *image, int *across, int *down);

namespace render {

struct Larger {
    int width, height, levels;          // each level half the one before, at once after it
    std::vector<uint32_t> pixels;
};

// Whether they're used, as it's in force; said before the first texture is read
void use_own_pictures(bool used);
bool own_pictures_are_used();

// What to upload for an image; false: its own pixels, since there's nothing
// for it, or it isn't unpacked yet, or that couldn't be used (the log says why, once), or the game has
// drawn on the image since
bool read_larger(TextureImage *image, Larger *larger);

// Its smaller levels, down to the size of the original's image, or as far as
// those of the original go if it has any: until then no pixel of a level lies
// across two of the original's, so what is beside each other in one image doesn't mix.
void make_levels(Larger *larger, int original_width, int original_levels);

// The size of the original's image that a larger picture was taken for, to draw
// with next, and how often it's in the picture; 0 by 0 when it's the original's own
struct Original { unsigned width, height, across, down; };
extern Original taken_original;
void note_taken(const TextureImage *image);

// The interface's rectangles look half a pixel of the texture further than
// they mean, which gives each of the original's pixels its own middle when they're drawn one
// for one. Drawn larger, the last half of one is of the piece beside it: blended
// in the original, but there to see in a larger picture. So with one, a
// rectangle's part of the texture is moved back to what it means. `size` is the original's
// image's, along this side; `from` and `to` are the edges on the screen.
void mean_part(unsigned size, float from, float to, float *in_texture_from, float *in_texture_to);

// A rectangle's part of the texture that's been taken: what it means, in the
// picture that has the image so many times
void find_part(float left, float right, float top, float bottom,
               float *u_left, float *u_right, float *v_top, float *v_bottom);

}

#endif
