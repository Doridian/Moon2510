// The models by the graphics card (models.h): which nodes it can draw, and what it keeps of them.
#include "models.h"
#include <algorithm>
#include <mutex>
#include <stdlib.h>
#include <unordered_map>
#include <vector>
#include "modeldata.h"
#include "times.h"
#include "../../src/game.h"
#include "../../src/renderer.h"
#include "../../src/globals.h"
#include "../../src/meshflags.h"
#undef min
#undef max

extern "C" int g_image_over_view;        // how deep the snow is
extern "C" float g_mouse_screen_x;
extern "C" float g_mouse_screen_y;
// src/meshproject.cpp's
void moon_model_scene(render::ModelScene *scene);
const render::ModelCell *moon_model_cells();
void moon_model_place(const MeshNode *node, render::ModelPlace *place);

namespace render {
namespace {

// MOON_MODELS_ON_CARD=1, until it does all that the original's way does
bool is_wanted()
{
    static const char *asked = getenv("MOON_MODELS_ON_CARD");
    return asked && atoi(asked);
}

struct Kept {
    uint32_t model;                     // keep_model's, 0: the card has no room for it
    float least[3], most[3];            // the box about its corners
    uint32_t snow;                      // the faces that snow lies on, made as the first falls; 0: none
    bool snow_is_made;
};
std::unordered_map<const MeshNode *, Kept> kept;

std::mutex gone_lock;
std::vector<const MeshNode *> gone;     // nodes that went since the last frame

bool draws_objects;                     // and by the card, as far as it can
ModelScene scene;                       // the last one's, which the models kept for later need too

// A partly clear node, kept until all that's behind it is drawn
struct KeptModel {
    uint32_t model;
    ModelPlace place;
    Texture *texture;
    int image;
    int before_face;                    // it comes before this one of the kept faces
};
std::vector<KeptModel> kept_models;
size_t kept_drawn;                      // how many of them have been

void drop_gone()
{
    std::vector<const MeshNode *> nodes;
    {
        std::lock_guard<std::mutex> held(gone_lock);
        nodes.swap(gone);
    }
    for (const MeshNode *node : nodes) {
        auto found = kept.find(node);
        if (found == kept.end())
            continue;
        for (uint32_t model : {found->second.model, found->second.snow})
            if (model)
                drop_model(model);
        kept.erase(found);
    }
}

std::vector<ModelCorner> corners_of(const MeshNode *node)
{
    std::vector<ModelCorner> corners(node->vertices);
    for (unsigned i = 0; i < node->vertices; i++) {
        const FourVertices &four = node->elements[i >> 2];
        for (int axis = 0; axis < 3; axis++) {
            corners[i].place[axis] = four.positions[axis][i & 3];
            corners[i].normal[axis] = four.normals[axis][i & 3];
        }
        corners[i].in_texture[0] = four.u[i & 3];
        corners[i].in_texture[1] = four.texture_v[i & 3];
    }
    return corners;
}

// Its faces that have the flag, on the card. False: they can't be; a model of 0: it has none
bool keep_faces(const MeshNode *node, const std::vector<ModelCorner> &corners, int flag, uint32_t *model)
{
    std::vector<uint32_t> indices;
    *model = 0;
    for (int i = 0; i < node->faces.count; i++) {
        const MeshFace &face = node->faces.elements[i];
        if (!(face.face_flags & flag))
            continue;
        for (int corner : {0, 2, 1}) {      // (a mesh's have their corners the other way round)
            if (face.vertices[corner] >= node->vertices)
                return false;           // (such a one is left to the original's way)
            indices.push_back(face.vertices[corner]);
        }
    }
    if (indices.empty())
        return true;
    *model = keep_model(corners.data(), (uint32_t)corners.size(), indices.data(), (uint32_t)indices.size());
    return *model != 0;
}

Kept keep(const MeshNode *node)
{
    Kept made = {0, {1e9f, 1e9f, 1e9f}, {-1e9f, -1e9f, -1e9f}, 0, false};
    std::vector<ModelCorner> corners = corners_of(node);
    for (const ModelCorner &corner : corners)
        for (int axis = 0; axis < 3; axis++) {
            made.least[axis] = std::min(made.least[axis], corner.place[axis]);
            made.most[axis] = std::max(made.most[axis], corner.place[axis]);
        }
    keep_faces(node, corners, FACE_DRAWN, &made.model);
    return made;
}

// The faces that snow lies on, by themselves: their corners are the node's, so they come to
// lie exactly on it, but the texture is laid on them from above
bool keep_snow(const MeshNode *node, Kept *of_node)
{
    if (of_node->snow_is_made)
        return true;
    std::vector<ModelCorner> corners = corners_of(node);
    for (ModelCorner &corner : corners)
        for (int axis = 0; axis < 2; axis++)
            corner.in_texture[axis] = corner.place[axis] * g_texture_scale;
    of_node->snow_is_made = keep_faces(node, corners, FACE_LOOKS_UP, &of_node->snow);
    return of_node->snow_is_made;
}

// Now, or with the kept faces if it's partly clear
void draw_or_keep(uint32_t model, const ModelPlace &place, Texture *texture, int image)
{
    if (texture->texture_flags & TEXTURE_HAS_ALPHA) {
        kept_models.push_back({model, place, texture, image, g_kept_face_count});
        return;
    }
    texture->use(image, 0x1000);
    draw_model(model, place);
}

// Whether all of a node is where the original's way would leave no face out
// (src/meshproject.cpp, CLIP), and whether the pointer is near it. By the corners of its box:
// what's between them in the model is between them on the picture. A pixel more for
// what's rounded another way
bool is_plain_to_see(const Kept &node, const ModelPlace &place, bool *near_pointer)
{
    float left = 1e9f, right = -1e9f, bottom = 1e9f, top = -1e9f;
    for (int i = 0; i < 8; i++) {
        float x = i & 1 ? node.most[0] : node.least[0], y = i & 2 ? node.most[1] : node.least[1],
              z = i & 4 ? node.most[2] : node.least[2];
        auto along = [x, y, z](const float *row) { return row[0] * x + row[1] * y + row[2] * z + row[3]; };
        float away = along(place.away);
        if (!(away > 0.0011f && away < 0.9999f))
            return false;
        float scale = scene.tile_pixels / away;
        float across = along(place.across) * scale + scene.middle[0], up = along(place.up) * scale + scene.middle[1];
        left = std::min(left, across);
        right = std::max(right, across);
        bottom = std::min(bottom, up);
        top = std::max(top, up);
    }
    const float ROUNDED = 1, OUTSIDE = 200 - ROUNDED;
    if (!(left > -OUTSIDE && right < g_screen_width_float + OUTSIDE && bottom > -OUTSIDE
          && top < g_screen_height_float + OUTSIDE))
        return false;
    *near_pointer = g_mouse_screen_x >= left - ROUNDED && g_mouse_screen_x <= right + ROUNDED
        && g_mouse_screen_y >= bottom - ROUNDED && g_mouse_screen_y <= top + ROUNDED;
    return true;
}

}
}

render::ObjectsDrawn::ObjectsDrawn()
{
    if (!is_wanted())
        return;
    drop_gone();
    draws_objects = g_project_vertices == g_project_near_lights && g_shade_smoothly;
    if (!draws_objects)
        return;
    drop_kept_models();                 // (there are none, unless a view's weren't drawn)
    moon_model_scene(&scene);
    draws_objects = scene.cell_count > 0;
    set_scene(&scene, moon_model_cells(), (uint32_t)scene.cell_count);
}

render::ObjectsDrawn::~ObjectsDrawn()
{
    draws_objects = false;              // (the scene stays for the kept ones, which are drawn in the same view)
}

bool render::draw_on_card(const MeshNode *node, Texture *snow, bool *near_pointer)
{
    if (!draws_objects || !node->vertices || !node->faces.count)
        return false;
    DWORD flags = node->texture->texture_flags;
    if (flags & TEXTURE_IS_UNLIT && !g_draws_unlit_faces)
        return false;
    Timed timed(Part::ModelsOnCard);
    auto found = kept.find(node);
    if (found == kept.end())
        found = kept.emplace(node, keep(node)).first;
    if (!found->second.model)
        return false;
    ModelPlace place;
    moon_model_place(node, &place);
    if (snow && !keep_snow(node, &found->second))
        return false;
    if (!is_plain_to_see(found->second, place, near_pointer))
        return false;
    g_triangles_asked += node->faces.count;
    g_triangles_drawn += node->faces.count;     // (which of them face away only the card knows)
    draw_or_keep(found->second.model, place, node->texture, g_texture_image_index);
    if (snow && found->second.snow)
        draw_or_keep(found->second.snow, place, snow, g_image_over_view);
    return true;
}

bool render::draw_kept_models(int before_face)
{
    if (kept_drawn == kept_models.size() || kept_models[kept_drawn].before_face > before_face)
        return false;
    for (; kept_drawn < kept_models.size() && kept_models[kept_drawn].before_face <= before_face; kept_drawn++) {
        const KeptModel &next = kept_models[kept_drawn];
        next.texture->use(next.image, 0x1000);
        draw_model(next.model, next.place);
    }
    return true;
}

void render::drop_kept_models()
{
    kept_models.clear();
    kept_drawn = 0;
}

void render::forget_node(const MeshNode *node)
{
    if (!is_wanted())
        return;
    std::lock_guard<std::mutex> held(gone_lock);
    gone.push_back(node);
}

void render::forget_models()
{
    kept.clear();
    drop_kept_models();
}
