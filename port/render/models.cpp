// The models by the graphics card (models.h): which nodes it can draw, and what it keeps of them.
#include "models.h"
#include <algorithm>
#include <cmath>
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

// MOON_MODELS_ON_CARD=0 leaves them all to the original's way, to compare the two
bool is_wanted()
{
    static const char *asked = getenv("MOON_MODELS_ON_CARD");
    return !asked || atoi(asked);
}

// A face that's drawn, and its longest side in the model's own size
struct KeptFace {
    float length;
    WORD corners[3];
};

struct Kept {
    uint32_t model;                     // keep_model's, 0: the card has no room for it
    float least[3], most[3];            // the box about its corners
    std::vector<KeptFace> faces;        // the longest first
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
    Kept made = {0, {1e9f, 1e9f, 1e9f}, {-1e9f, -1e9f, -1e9f}, {}, 0, false};
    std::vector<ModelCorner> corners = corners_of(node);
    for (const ModelCorner &corner : corners)
        for (int axis = 0; axis < 3; axis++) {
            made.least[axis] = std::min(made.least[axis], corner.place[axis]);
            made.most[axis] = std::max(made.most[axis], corner.place[axis]);
        }
    if (!keep_faces(node, corners, FACE_DRAWN, &made.model))
        return made;
    for (int i = 0; i < node->faces.count; i++) {
        const MeshFace &face = node->faces.elements[i];
        if (!(face.face_flags & (FACE_DRAWN | FACE_LOOKS_UP)))
            continue;
        KeptFace one = {0, {face.vertices[0], face.vertices[1], face.vertices[2]}};
        if (*std::max_element(one.corners, one.corners + 3) >= corners.size())
            continue;                   // (keep_snow won't take it either)
        for (int side = 0; side < 3; side++) {
            const float *from = corners[one.corners[side]].place, *to = corners[one.corners[(side + 1) % 3]].place;
            one.length = std::max<float>(one.length, std::hypot(from[0] - to[0], from[1] - to[1], from[2] - to[2]));
        }
        made.faces.push_back(one);
    }
    std::sort(made.faces.begin(), made.faces.end(),
              [](const KeptFace &a, const KeptFace &b) { return a.length > b.length; });
    return made;
}

Kept &kept_of(const MeshNode *node)
{
    auto found = kept.find(node);
    return (found == kept.end() ? kept.emplace(node, keep(node)).first : found)->second;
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

// Places on the picture, and the rectangle about them
struct Rectangle {
    float left = 1e9f, right = -1e9f, bottom = 1e9f, top = -1e9f;
    float nearest = 1e9f, farthest = -1e9f;     // in depth

    void take(const ModelPlace &place, float x, float y, float z)
    {
        auto along = [x, y, z](const float *row) { return row[0] * x + row[1] * y + row[2] * z + row[3]; };
        float away = along(place.away), scale = scene.tile_pixels / away;
        float across = along(place.across) * scale + scene.middle[0], up = along(place.up) * scale + scene.middle[1];
        left = std::min(left, across);
        right = std::max(right, across);
        bottom = std::min(bottom, up);
        top = std::max(top, up);
        nearest = std::min(nearest, away);
        farthest = std::max(farthest, away);
    }
    void take(const Rectangle &other)
    {
        left = std::min(left, other.left);
        right = std::max(right, other.right);
        bottom = std::min(bottom, other.bottom);
        top = std::max(top, other.top);
    }
    // Whether it's nowhere farther than that outside the picture
    bool is_within(float outside) const
    {
        return left > -outside && right < g_screen_width_float + outside && bottom > -outside
            && top < g_screen_height_float + outside;
    }
    bool touches_picture() const
    {
        return right >= -ROUNDED && left <= g_screen_width_float + ROUNDED && top >= -ROUNDED
            && bottom <= g_screen_height_float + ROUNDED;
    }

    static constexpr float ROUNDED = 1;         // a pixel for what's rounded another way
};

// The one about a node, by the corners of its box: what's between them in the model is between
// them on the picture
Rectangle rectangle_of(const Kept &node, const ModelPlace &place)
{
    Rectangle box;
    for (int i = 0; i < 8; i++)
        box.take(place, i & 1 ? node.most[0] : node.least[0], i & 2 ? node.most[1] : node.least[1],
                 i & 4 ? node.most[2] : node.least[2]);
    return box;
}

// How near and how far a node may be: outside of it the original leaves faces out
bool is_in_depth(const Rectangle &box) { return box.nearest > 0.0011f && box.farthest < 0.9999f; }

// The original leaves out each face with a corner so far outside the picture (src/meshproject.cpp, CLIP)
const float LEFT_OUT = 200 - Rectangle::ROUNDED;

// Whether that would be seen of a node: a face left out that reaches into the picture. It has to
// be long for that, at least as LEFT_OUT is on the picture where the node is nearest
bool misses_a_face(const MeshNode *node, const Kept &kept_node, const ModelPlace &place, float nearest)
{
    auto stretched = [](const float *row) { return std::hypot(row[0], row[1], row[2]); };
    // From a place in the picture to one with another depth, both ways change where it is
    float half = std::max(g_screen_width_float, g_screen_height_float);
    float longest = (scene.tile_pixels * std::max(stretched(place.across), stretched(place.up))
                     + half * stretched(place.away)) / nearest;
    for (const KeptFace &face : kept_node.faces) {
        if (face.length * longest < LEFT_OUT)
            return false;
        Rectangle on_picture;
        for (WORD corner : face.corners) {
            const FourVertices &four = node->elements[corner >> 2];
            int i = corner & 3;
            on_picture.take(place, four.positions[0][i], four.positions[1][i], four.positions[2][i]);
        }
        if (!on_picture.is_within(LEFT_OUT) && on_picture.touches_picture())
            return true;
    }
    return false;
}

// Whether the card draws of a node what the original's way does, and whether the pointer is near
// it
bool is_plain_to_see(const MeshNode *node, const Kept &kept_node, const ModelPlace &place, bool *near_pointer)
{
    const Rectangle box = rectangle_of(kept_node, place);
    if (!is_in_depth(box))
        return false;
    if (!box.is_within(LEFT_OUT) && misses_a_face(node, kept_node, place, box.nearest))
        return false;
    const float ROUNDED = Rectangle::ROUNDED;
    *near_pointer = g_mouse_screen_x >= box.left - ROUNDED && g_mouse_screen_x <= box.right + ROUNDED
        && g_mouse_screen_y >= box.bottom - ROUNDED && g_mouse_screen_y <= box.top + ROUNDED;
    return true;
}

// --- vehicles as shapes ------------------------------------------------------------------------

struct Shapes {
    bool are_taken;                     // of what's drawn, and nothing else
    float colour[3];                    // the vehicle's,
    int number;                         // and which one it is
    Rectangle about;                    // all of them
};
Shapes shapes;

void take_shape(const MeshNode *node)
{
    // Flames and lights' glow have none
    if (!node->vertices || !node->faces.count || node->texture->texture_flags & (TEXTURE_HAS_ALPHA | TEXTURE_IS_UNLIT))
        return;
    Timed timed(Part::Underground);
    const Kept &of_node = kept_of(node);
    ModelPlace place;
    moon_model_place(node, &place);
    const Rectangle box = rectangle_of(of_node, place);
    if (!of_node.model || !is_in_depth(box) || !box.touches_picture())
        return;
    shapes.about.take(box);
    std::copy_n(shapes.colour, 3, place.ambient);
    place.u_moved = (float)shapes.number / 255;
    draw_shape(of_node.model, place);
}

}
}

render::ShapesTaken::ShapesTaken(int left, int top, int right, int bottom)
{
    drop_gone();
    moon_model_scene(&scene);
    set_scene(&scene, nullptr, 0);
    shapes = {};
    shapes.are_taken = true;
    begin_shapes(left, (int)g_screen_height_float - bottom, right - left, bottom - top);
}

render::ShapesTaken::~ShapesTaken()
{
    shapes.are_taken = false;
    // As thick on a large picture as on a small one
    int line = std::max((int)std::lround(g_screen_height_float / 600), 1);
    lay_shapes(shapes.about.left, shapes.about.bottom, shapes.about.right, shapes.about.top, line, std::max(line / 2, 1));
}

void render::ShapesTaken::next(const float *colour)
{
    std::copy_n(colour, 3, shapes.colour);
    shapes.number = shapes.number % 255 + 1;
}

render::ObjectsDrawn::ObjectsDrawn()
{
    drop_gone();
    if (!is_wanted())
        return;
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
    if (shapes.are_taken) {
        take_shape(node);
        *near_pointer = false;          // a click finds what's on the ground
        return true;
    }
    if (!draws_objects || !node->vertices || !node->faces.count)
        return false;
    DWORD flags = node->texture->texture_flags;
    if (flags & TEXTURE_IS_UNLIT && !g_draws_unlit_faces)
        return false;
    Timed timed(Part::ModelsOnCard);
    Kept &of_node = kept_of(node);
    if (!of_node.model)
        return false;
    ModelPlace place;
    moon_model_place(node, &place);
    if (snow && !keep_snow(node, &of_node))
        return false;
    if (!is_plain_to_see(node, of_node, place, near_pointer))
        return false;
    g_triangles_asked += node->faces.count;
    g_triangles_drawn += node->faces.count;     // (which of them face away only the card knows)
    draw_or_keep(of_node.model, place, node->texture, g_texture_image_index);
    if (snow && of_node.snow)
        draw_or_keep(of_node.snow, place, snow, g_image_over_view);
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
    std::lock_guard<std::mutex> held(gone_lock);
    gone.push_back(node);
}

void render::forget_models()
{
    kept.clear();
    drop_kept_models();
}
