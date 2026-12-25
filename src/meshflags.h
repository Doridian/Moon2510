// The flags of a mesh's nodes and faces and of the textures on them
// (src/mesh.h, src/renderer.h), for the files that look at them.
#ifndef E2150_MESHFLAGS_H
#define E2150_MESHFLAGS_H

// MeshNode::node_flags. A mesh's text source has a word for most of them
// (src/meshtext.cpp).
enum {
    NODE_LEVELS_CLOSED = 0xff,          // how many levels end before it
    NODE_FACES_CAMERA = 0x100,          // "ViewerFaced"
    NODE_IS_BARREL = 0x200,             // "Barrel": tilted by g_barrel_tilt
    NODE_IS_ROTOR = 0x400,              // "Rotor": turned by turn_part
    NODE_OPENS_LEVEL = 0x800,           // it has a place of its own, which those after it go by
    NODE_FIRST_SPOT = 0x1000,           // what's on the object's first spot goes with it; the
                                        // three bits above are for the other three
    NODE_SPOTS = 0xf000
};

// MeshFace::face_flags, asked for by g_draw_faces' mask
enum {
    FACE_DRAWN = 1,                     // every face has it
    FACE_LOOKS_UP = 2                   // what snow lies on
};

// Texture::texture_flags, which Texture::find_flags makes from its first
// image's
enum {
    TEXTURE_HAS_IMAGES = 1,
    TEXTURE_IS_EMPTY = 2,
    TEXTURE_MOVES_BY_QUARTERS = 8,      // its u moves with g_texture_clock, a quarter at a time
    TEXTURE_MOVES = 0x20,               // the same, a 64th at a time
    TEXTURE_IS_UNLIT = 0x40,
    TEXTURE_HAS_ALPHA = 0x80            // its faces are kept, and drawn last
};

// TextureImage::image_flags, as a .tex has them
enum {
    IMAGE_HAS_ONE_BIT_ALPHA = 0x10,
    IMAGE_HAS_FULL_ALPHA = 0x60,        // either bit
    IMAGE_HAS_ALPHA = IMAGE_HAS_ONE_BIT_ALPHA | IMAGE_HAS_FULL_ALPHA
};

#endif
