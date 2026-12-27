// The models by the graphics card (docs/RENDERER.md, "The models on the card"): a
// node's corners lie in its memory once, and each frame says only where the node is
// and what light falls there. For what it can't draw, and for everything with
// MOON_MODELS_ON_CARD=0, the original's own way (src/meshproject.cpp) goes on.
//
// For the thread that draws, but for forget_node.
#ifndef MOON_RENDER_MODELS_H
#define MOON_RENDER_MODELS_H

#include <stdint.h>

class MeshNode;
class Texture;

namespace render {

struct ModelCorner;
struct ModelScene;
struct ModelPlace;
struct ModelCell;

// While the objects in sight are drawn: the camera, the sun and the cells stay as they
// are from here to the scope's end, and are given to the card once
class ObjectsDrawn {
public:
    ObjectsDrawn();
    ~ObjectsDrawn();
    ObjectsDrawn(const ObjectsDrawn &) = delete;
    ObjectsDrawn &operator=(const ObjectsDrawn &) = delete;
};

// A node drawn by the card, where g_node_to_map says. False: nothing was done, and the
// original's way has to do it: a node of which that way leaves out faces at the picture's
// edge. One that's partly clear waits for draw_kept_models, as its faces would.
// near_pointer: the pointer may be on it, which the original's way has to find out
// Snow: the texture that then lies on its faces that look up, or 0
bool draw_on_card(const MeshNode *node, Texture *snow, bool *near_pointer);

// Those that wait, of before so many faces were kept (g_kept_face_count): they're drawn in one
// order with the faces that the original's way keeps
bool draw_kept_models(int before_face);  // false: there were none
void drop_kept_models();                // all have been drawn

// While the game's own code draws vehicles, only their shapes are taken, each in one colour, on
// a part of the picture (in pixels from its upper left corner; underground.cpp). They're laid on
// what's drawn there at the scope's end. It has nothing to do with MOON_MODELS_ON_CARD
class ShapesTaken {
public:
    ShapesTaken(int left, int top, int right, int bottom);
    ~ShapesTaken();
    ShapesTaken(const ShapesTaken &) = delete;
    ShapesTaken &operator=(const ShapesTaken &) = delete;

    void next(const float *colour);     // from here on it's another's, over those before
};

void forget_node(const MeshNode *node); // it's about to go. On any thread

// --- between models.cpp and renderer.cpp ---------------------------------------------------

void forget_models();                   // the card has gone, and all of them with it

// The renderer's: a model kept on the card (0: it can't be), and let go of
uint32_t keep_model(const ModelCorner *corners, uint32_t corner_count, const uint32_t *indices, uint32_t index_count);
void drop_model(uint32_t model);
// What the models drawn from here on have in common. It's read until it's another
void set_scene(const ModelScene *scene, const ModelCell *cells, uint32_t cell_count);
// One drawn with the texture and the states that are set (a place's scene and fog are filled in here)
void draw_model(uint32_t model, const ModelPlace &place);
// One among the shapes of a part of the picture (device.h's Shape, which says what's in its place), after
// that part was begun: left, bottom, width and height in pixels, y up. Then they're laid on, where there are any
void begin_shapes(int left, int bottom, int width, int height);
void draw_shape(uint32_t model, const ModelPlace &place);
void lay_shapes(float left, float bottom, float right, float top, int line, int rim);

}

#endif
