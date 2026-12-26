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

}

#endif
