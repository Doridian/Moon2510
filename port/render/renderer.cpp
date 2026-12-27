// The renderer: the game's table of functions (src/renderer.h) filled with ones
// that gather triangles and hand them to a graphics card through device.h. What
// each does is what the original's OpenGL one did (docs/RENDERER.md).
//
// The mesh under the mouse, the transforms and the ground's cells are worked out
// by the original's own code, in src/meshproject.cpp and src/grounddraw.cpp.
#include <algorithm>
#include <cmath>
#include <memory>
#include <mutex>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include "device.h"
#include "larger.h"
#include "models.h"
#include "options.h"
#include "times.h"
#include "underground.h"
#include "water.h"
#include "waves.h"
#include "../platform/clock.h"
#include "../platform/error.h"
#include "../platform/threads.h"
#include "../platform/window.h"
#include "../../src/game.h"
#include "../../src/renderer.h"
#include "../../src/globals.h"
// (windows.h's, which the standard library's functions of those names don't survive)
#undef min
#undef max

// The game's
extern "C" float g_depth_scale;         // z * scale + offset: the part of the depth that's drawn in
extern "C" float g_depth_offset;
extern "C" int show_full_screen();
extern "C" int size_window_called(int width, int height);
extern "C" int set_display_mode(int width, int height, int bits, int cooperation);
extern "C" int show_in_window();
// src/meshproject.cpp's and src/grounddraw.cpp's
extern "C" int keep_clear_faces(Texture *texture, const MeshFaceArray *faces, int mask);
extern "C" int project_node_near_lights(const MeshNode *node);
extern "C" int project_node_one_colour(const MeshNode *node, const Colour *color, float unused);
extern "C" int project_node_sun_alone(const MeshNode *node);
extern "C" int project_node_near_lights_sse(const MeshNode *node);
extern "C" int is_mouse_on_faces(const MeshFaceArray *faces);
extern "C" void map_texture_from_above(const MeshNode *node, float u, float u_scale, float v,
                                       float v_scale);
extern "C" void draw_cells_in_sight(int a, int arrows, int terrains, int resources);
extern "C" void set_depth_part(float near_z, float far_z);
extern "C" void draw_texture_on_cells(int x1, int y1, int x2, int y2, float x, float y, int angle, float left,
                                      float top, float right, float bottom);
extern "C" void draw_rectangle_on_ground(int x1, int y1, int x2, int y2, float x, float y, int angle, float left,
                                         float top, float right, float bottom,
                                         const Colour *color, int fogged);
extern "C" void draw_lit_rectangle_on_ground(int x1, int y1, int x2, int y2, float x, float y, int angle, float left,
                                             float top, float right, float bottom, float alpha,
                                             int fogged);
extern void (*moon_take_corner)(const float *place, const float *colour, int has_alpha, float fog,
                                const float *in_texture);
// port/platform/windows_programs.cpp's
void moon_draw_with(void (*show)());
bool moon_show_frame();
bool moon_draws_here();

namespace render {
namespace {

using platform::log_line;

std::unique_ptr<Device> device;         // 0: not started, or it's between two cards
Options options;                        // as the renderer started
bool lost;                              // the card is gone: another is looked for as the next frame starts

// --- textures ----------------------------------------------------------------------------------

// What the original's OpenGL keeps with each texture, and so what the game relies on: its
// filter is set each time it's taken, but whether it repeats stays
struct Picture {
    uint32_t texture;                   // the device's, 0: this place is free
    bool smooth, repeats;
    bool larger;                        // the player's own: always smooth, as it's drawn smaller than it is
    bool see_through;                   // and with alpha where the game's image has none
};
std::vector<Picture> pictures;          // by TextureImage::gl_texture, less 1
std::vector<uint32_t> free_pictures;
uint32_t taken;                         // the one that's drawn with, 0: none

// The ticks' thread lets go of textures too (a font's page, as a text is laid
// out): they wait for the frame's end
std::mutex left_lock;
std::vector<uint32_t> left_pictures;

Picture *taken_picture() { return taken ? &pictures[taken - 1] : nullptr; }

// --- what's next to be drawn ------------------------------------------------------------------

struct State {
    Blend blend;
    bool writes_depth, tests_depth;
    bool textured;
    bool fogged;
    float fog_colour[3];
};
State state;
bool smooth_shading;                    // else a triangle has its last corner's colour

std::vector<Vertex> vertices;           // since the last pass
std::vector<Draw> draws;
std::vector<ModelScene> scenes;         // and for the draws of models among them
std::vector<ModelPlace> places;
std::vector<ModelCell> cells;
const ModelScene *scene_now;            // the one that's drawn, 0: none,
const ModelCell *cells_now;
uint32_t cell_count_now;
std::vector<Shape> shapes;
std::vector<ShapeView> shape_views;
WaterLook water_now;                    // the one that's drawn,
bool water_is_in_pass;                  // and whether it's the last of
std::vector<WaterLook> waters;
uint32_t waves;                         // their texture (waves.h), made as there's the first water
bool scene_is_in_pass;                  // and whether it's the last of scenes
bool frame_clears;                      // the next pass starts by clearing, with this:
float clear_colour[4];

const float NO_FOG = 255;

// What untextured drawing doesn't look at is the same for all of it, so that
// they go together
Look look_now(const Picture *picture)
{
    return {state.blend, state.writes_depth, state.tests_depth, picture && picture->smooth,
            picture && picture->repeats};
}

// The scene that's drawn put into the pass, if it isn't there yet: which one it is of those
uint32_t scene_in_pass()
{
    if (!scene_is_in_pass) {
        scenes.push_back(*scene_now);
        scenes.back().first_cell = (uint32_t)cells.size();
        cells.insert(cells.end(), cells_now, cells_now + cell_count_now);
        scene_is_in_pass = true;
    }
    return (uint32_t)scenes.size() - 1;
}

// A draw begun, as things are now
Draw *next_draw(const Look &look, uint32_t texture, uint32_t first, uint32_t model)
{
    draws.push_back({look, texture, {state.fog_colour[0], state.fog_colour[1], state.fog_colour[2]}, first, 0, model,
                     part_now()});
    if (times_asked)
        count_draw();
    return &draws.back();
}

// Three vertices more, as things are now
Vertex *next_triangle()
{
    const Picture *picture = state.textured ? taken_picture() : nullptr;
    uint32_t texture = picture ? picture->texture : 0;
    Look look = look_now(picture);
    Draw *last = draws.empty() ? nullptr : &draws.back();
    if (!last || last->model || last->lays_shapes || last->water || last->texture != texture || !(last->look == look) || (times_asked && last->part != part_now())
        || memcmp(last->fog_colour, state.fog_colour, sizeof state.fog_colour))
        last = next_draw(look, texture, (uint32_t)vertices.size(), 0);
    last->count += 3;
    if (times_asked)
        count_triangles(1);
    vertices.resize(vertices.size() + 3);
    return &vertices[vertices.size() - 3];
}

void end_triangle(Vertex *corners)
{
    if (!smooth_shading)
        for (int i = 0; i < 2; i++)
            memcpy(corners[i].colour, corners[2].colour, sizeof corners[2].colour);
}

void put(Vertex *corner, float x, float y, float z, const float *colour, float alpha, float u, float v, float fog)
{
    *corner = {{x, y, z}, {colour[0], colour[1], colour[2], alpha}, {u, v}, state.fogged ? fog : NO_FOG};
}

void put(Vertex *corner, const ScreenPoint *at, const float *colour, float alpha, float u, float v, float fog)
{
    put(corner, at->x(), at->y(), at->z() * g_depth_scale + g_depth_offset, colour, alpha, u, v, fog);
}

void put(Vertex *corner, const ScreenVertex &from)
{
    put(corner, from.screen_point.x(), from.screen_point.y(), from.screen_point.z(), from.colour.parts,
        from.colour.alpha(), from.texture_coordinates[0], from.texture_coordinates[1], from.fog);
}

// The ground's come one by one (src/grounddraw.cpp)
void take_corner(const float *place, const float *colour, int has_alpha, float fog, const float *in_texture)
{
    static Vertex corners[3];
    static int have;
    put(&corners[have++], place[0], place[1], place[2], colour, has_alpha ? colour[3] : 1, in_texture[0],
        in_texture[1], fog);
    if (have < 3)
        return;
    have = 0;
    Vertex *triangle = next_triangle();
    memcpy(triangle, corners, sizeof corners);
    end_triangle(triangle);
}

// --- frames --------------------------------------------------------------------------------------

// The game's pixels have their middles at whole numbers, the card's half a
// pixel further. A 128th less than half gives an edge on a middle to the pixel
// right of it or below, as Direct3D does
const float PIXEL_MIDDLE = 63 / 128.0f;

// The next pass is empty again
void forget_pass()
{
    vertices.clear();
    draws.clear();
    scenes.clear();
    places.clear();
    cells.clear();
    shapes.clear();
    shape_views.clear();
    waters.clear();
    water_is_in_pass = false;
    scene_is_in_pass = false;
    frame_clears = false;
}

// What has gathered drawn
void draw_pass()
{
    if (draws.empty() && !frame_clears)
        return;
    Timed timed(Part::Giving);
    float width = g_screen_width_float, height = g_screen_height_float;
    Pass pass = {frame_clears ? clear_colour : nullptr, frame_clears && state.writes_depth,
                 {2 / width, 2 / height}, {2 * PIXEL_MIDDLE / width - 1, -2 * PIXEL_MIDDLE / height - 1},
                 vertices.data(), (uint32_t)vertices.size(), draws.data(), (uint32_t)draws.size(),
                 scenes.data(), (uint32_t)scenes.size(), places.data(), (uint32_t)places.size(),
                 cells.data(), (uint32_t)cells.size(), shapes.data(), shape_views.data(), (uint32_t)shape_views.size(),
                 waters.data(), (uint32_t)waters.size()};
    if (!lost && !device->draw(pass))
        lost = true;
    forget_pass();
}

void show()
{
    Timed timed(Part::Showing);
    platform::WindowSize window = platform::window_inside();
    if (!lost && !device->show({window.width, window.height}))
        lost = true;
}

void drop_picture(uint32_t name)
{
    if (!name || name > pictures.size() || !pictures[name - 1].texture)
        return;
    if (!lost)
        device->let_go_texture(pictures[name - 1].texture);
    pictures[name - 1] = {};
    free_pictures.push_back(name);
    if (taken == name)
        taken = 0;
}

void drop_left_pictures()
{
    std::vector<uint32_t> names;
    {
        std::lock_guard<std::mutex> held(left_lock);
        names.swap(left_pictures);
    }
    for (uint32_t name : names)
        drop_picture(name);
}

// The picture the game draws on, as the options want it
bool make_picture(int width, int height)
{
    Quality wanted = {std::max(options.anti_aliasing, 1), std::max(options.texture_filtering, 1)};
    if (!device->make_picture({width, height}, wanted))
        return false;
    Quality has = device->quality();
    if (wanted.samples > 1 || wanted.anisotropy > 1 || options.full_textures)
        log_line("anti-aliasing %dx, texture filtering %dx, texture detail %s%s", has.samples, has.anisotropy,
                 options.full_textures ? "full" : "standard", has == wanted ? "" : ": the most this card can");
    return true;
}

// The game's textures let go of, to be uploaded again as they're used
void forget_textures()
{
    for (int i = 0; i < g_texture_table.count; i++)
        g_texture_table.elements[i]->forget_uploads();
}

bool draws_nothing;                     // for a test (nothing.cpp)

std::string why_not;                    // why no card could be opened, for the log and the player

bool open_device()
{
    if (draws_nothing || platform::native_window().system == platform::NativeWindow::Unseen) {
        device.reset(open_nothing());
        log_line("nothing is drawn%s", draws_nothing ? ", as asked" : ": there's no window");
        return true;
    }
    device.reset(open_vulkan(&why_not));
    if (device)
        log_line("Vulkan draws%s: %s", device->checked() ? ", checked" : "", device->name().c_str());
    else
        log_line("no Vulkan: %s", why_not.c_str());
    return device != nullptr;
}

// The card was lost, with all that was in it: the game lets go of its
// textures, and uploads each again as it's used
bool start_again()
{
    log_line("the graphics card is started again");
    forget_textures();
    drop_left_pictures();
    pictures.clear();
    free_pictures.clear();
    taken = 0;
    waves = 0;
    forget_models();
    device.reset();
    // A driver that was reset takes a while until it's there again
    for (int tries = 0; tries < 20; tries++) {
        if (open_device() && make_picture((int)g_device_width, (int)g_device_height)) {
            lost = false;
            return true;
        }
        platform::clock_sleep(500);
    }
    platform::fail("The graphics card was lost, and can't be started again.");
}

// MOON_LOSE_DEVICE=N: lost with the Nth frame, for a test
void lose_for_test()
{
    static const char *asked = getenv("MOON_LOSE_DEVICE");
    static int left = asked ? atoi(asked) : 0;
    if (left && !--left)
        lost = true;
}

int begin_frame(const Colour *color, int clear)
{
    times_frame_begins();
    lose_for_test();
    if (lost)
        start_again();
    g_depth_far = 1;
    g_depth_near = 0;
    g_depth_offset = 0;
    g_depth_scale = 1;
    draw_pass();                        // (nothing's left, unless a frame wasn't ended)
    if (clear) {
        frame_clears = true;
        memcpy(clear_colour, color->parts, sizeof clear_colour);
    }
    smooth_shading = g_shade_smoothly != 0;
    state.textured = true;
    return 1;
}

int end_frame(int shown)
{
    draw_pass();
    int good = shown ? moon_show_frame() : 1;
    drop_left_pictures();
    times_frame_ends();
    return good;
}

// The top line first. What's asked for beyond the picture's edge is black: the
// pointer's magnifier goes a column too far there (src/screendraw.cpp)
void read_screen(int left, int top, int right, int bottom, DWORD *pixels)
{
    int width = right - left + 1, height = bottom - top + 1;
    std::fill_n(pixels, (size_t)width * height, 0xff000000);
    int from_x = std::max(left, 0), to_x = std::min(right + 1, (int)g_device_width);
    int from_y = std::max(top, 0), to_y = std::min(bottom + 1, (int)g_device_height);
    draw_pass();
    if (lost || from_x >= to_x || from_y >= to_y)
        return;
    int inside_width = to_x - from_x;
    std::vector<uint32_t> found((size_t)inside_width * (to_y - from_y));
    if (!device->read(from_x, from_y, {inside_width, to_y - from_y}, found.data())) {
        lost = true;
        return;
    }
    const uint32_t *from = found.data();
    for (int y = from_y; y < to_y; y++)
        for (int x = from_x; x < to_x; x++)
            pixels[(y - top) * width + (x - left)] = *from++ | 0xff000000;
}

// --- triangles --------------------------------------------------------------------------------------

// Whether a corner can be drawn: not far off the screen, and in depth
bool inside(const ScreenPoint *at)
{
    return at->x() >= -2000 && at->x() <= farthest_drawn(g_device_width) && at->y() >= -2000
        && at->y() <= farthest_drawn(g_device_height) && at->z() >= 0 && at->z() <= 1;
}

bool inside(const ScreenPoint *a, const ScreenPoint *b, const ScreenPoint *c)
{
    return inside(a) && inside(b) && inside(c);
}

bool faces_us(const ScreenPoint *a, const ScreenPoint *b, const ScreenPoint *c)
{
    return (b->x() - a->x()) * (c->y() - b->y()) >= (c->x() - b->x()) * (b->y() - a->y());
}

// (a mesh's have their corners the other way round)
bool faces_us(const ScreenVertex &a, const ScreenVertex &b, const ScreenVertex &c)
{
    return faces_us(&a.screen_point, &b.screen_point, &c.screen_point);
}

// The table's many triangles differ in these: whether they've alpha (else it's
// full), and whether they're counted among the frame's
#define CORNER(name) const ScreenPoint *name, const Colour *name##_colour, float name##_u, float name##_v
#define FOGGED_CORNER(name) CORNER(name), float name##_fog
#define SEND(a_alpha, b_alpha, c_alpha, a_fog, b_fog, c_fog) \
    Vertex *triangle = next_triangle(); \
    put(&triangle[0], a, a_colour->parts, a_alpha, a_u, a_v, a_fog); \
    put(&triangle[1], b, b_colour->parts, b_alpha, b_u, b_v, b_fog); \
    put(&triangle[2], c, c_colour->parts, c_alpha, c_u, c_v, c_fog); \
    end_triangle(triangle)

void draw_opaque(CORNER(a), CORNER(b), CORNER(c))
{
    g_triangles_asked++;
    if (!inside(a, b, c))
        return;
    g_triangles_drawn++;
    SEND(1, 1, 1, NO_FOG, NO_FOG, NO_FOG);
}

void draw_fogged(FOGGED_CORNER(a), FOGGED_CORNER(b), FOGGED_CORNER(c))
{
    g_triangles_asked++;
    if (!inside(a, b, c))
        return;
    g_triangles_drawn++;
    SEND(1, 1, 1, a_fog, b_fog, c_fog);
}

void draw_facing_fogged(FOGGED_CORNER(a), FOGGED_CORNER(b), FOGGED_CORNER(c))
{
    g_triangles_asked++;
    if (!faces_us(a, b, c) || !inside(a, b, c))
        return;
    g_triangles_drawn++;
    SEND(1, 1, 1, a_fog, b_fog, c_fog);
}

void draw_with_alpha(FOGGED_CORNER(a), FOGGED_CORNER(b), FOGGED_CORNER(c), float alpha)
{
    g_triangles_asked++;
    if (!inside(a, b, c))
        return;
    g_triangles_drawn++;
    SEND(alpha, alpha, alpha, a_fog, b_fog, c_fog);
}

void draw_tinted(CORNER(a), CORNER(b), CORNER(c))
{
    if (!inside(a, b, c))
        return;
    SEND(a_colour->alpha(), b_colour->alpha(), c_colour->alpha(), NO_FOG, NO_FOG, NO_FOG);
}

void draw_coloured(FOGGED_CORNER(a), FOGGED_CORNER(b), FOGGED_CORNER(c))
{
    if (!inside(a, b, c))
        return;
    SEND(a_colour->alpha(), b_colour->alpha(), c_colour->alpha(), a_fog, b_fog, c_fog);
}

void draw_facing_tinted(FOGGED_CORNER(a), FOGGED_CORNER(b), FOGGED_CORNER(c))
{
    if (!inside(a, b, c) || !faces_us(a, b, c))
        return;
    SEND(a_colour->alpha(), b_colour->alpha(), c_colour->alpha(), a_fog, b_fog, c_fog);
}

// An edge between two pixels put on the border of the first that a drawing
// without samples gives to it. Rectangles are the interface's, and stand on whole pixels: with
// several samples a pixel their edges would be half there, and show as lines
float on_border(float place, float middle)
{
    return std::ceil(place + middle - 0.5f) - middle;
}

// (what's in the texture moves with it: each pixel's middle has what it had)
void put_on_borders(float *from, float *to, float middle, float *texture_from, float *texture_to)
{
    if (*from == *to)
        return;
    float a = on_border(*from, middle), b = on_border(*to, middle);
    float step = (*texture_to - *texture_from) / (*to - *from);
    *texture_to += (b - *to) * step;
    *texture_from += (a - *from) * step;
    *from = a;
    *to = b;
}

void draw_rectangle(float left, float right, float top, float bottom, float u_left, float u_right,
                    float v_top, float v_bottom, DWORD color, float z)
{
    g_triangles_asked += 2;
    g_triangles_drawn += 2;
    if (state.textured) {
        find_part(left, right, top, bottom, &u_left, &u_right, &v_top, &v_bottom);
    }
    top = g_half_screen_height * 2 - top;
    bottom = g_half_screen_height * 2 - bottom;
    if (device && device->quality().samples > 1) {
        put_on_borders(&left, &right, PIXEL_MIDDLE, &u_left, &u_right);
        put_on_borders(&bottom, &top, -PIXEL_MIDDLE, &v_bottom, &v_top);
    }
    float colour[3] = {(color & 0xff) * (1 / 256.0f), (color >> 8 & 0xff) * (1 / 256.0f),
                       (color >> 16 & 0xff) * (1 / 256.0f)};
    float alpha = (color >> 24) * (1 / 256.0f);
    // Its corners in the order of the original's fan: the top right one is both triangles'
    Vertex corners[4];
    put(&corners[0], right, top, z, colour, alpha, u_right, v_top, NO_FOG);
    put(&corners[1], left, top, z, colour, alpha, u_left, v_top, NO_FOG);
    put(&corners[2], left, bottom, z, colour, alpha, u_left, v_bottom, NO_FOG);
    put(&corners[3], right, bottom, z, colour, alpha, u_right, v_bottom, NO_FOG);
    for (int i = 1; i < 3; i++) {
        Vertex *triangle = next_triangle();
        triangle[0] = corners[0];
        triangle[1] = corners[i];
        triangle[2] = corners[i + 1];
    }
}

// --- meshes --------------------------------------------------------------------------------------------

void draw_faces(Texture *texture, const MeshFaceArray *faces, int mask)
{
    if (keep_clear_faces(texture, faces, mask))
        return;
    Timed timed(Part::MeshFaces);
    g_triangles_asked += faces->count;
    texture->use(g_texture_image_index, 0x1000);
    const ScreenVertex *all = g_drawn_vertices.elements;
    for (int i = 0; i < faces->count; i++) {
        const MeshFace *face = &faces->elements[i];
        if (!(mask & face->face_flags))
            continue;
        const ScreenVertex &a = all[face->vertices[0]], &b = all[face->vertices[1]], &c = all[face->vertices[2]];
        if (!faces_us(a, b, c) || a.is_off_screen || b.is_off_screen || c.is_off_screen)
            continue;
        g_triangles_drawn++;
        Vertex *triangle = next_triangle();
        put(&triangle[0], a);
        put(&triangle[1], c);
        put(&triangle[2], b);
        end_triangle(triangle);
    }
}

void draw_kept_faces(int)
{
    Timed timed(Part::KeptFaces);
    const KeptLook *last = nullptr;
    for (int i = 0; i < g_kept_face_count; i++) {
        if (draw_kept_models(i))
            last = nullptr;             // (they've taken a texture of their own)
        const ScreenVertex *corners = &g_kept_vertices.elements[i * 3];
        if (corners[0].is_off_screen || corners[1].is_off_screen || corners[2].is_off_screen)
            continue;
        KeptLook *look = &g_kept_looks.elements[i];
        if (!last || look->texture != last->texture || look->image_index != last->image_index)
            look->texture->use(look->image_index, 0x1000);
        last = look;
        g_triangles_drawn++;
        Vertex *triangle = next_triangle();
        put(&triangle[0], corners[0]);
        put(&triangle[1], corners[2]);
        put(&triangle[2], corners[1]);
        end_triangle(triangle);
    }
    draw_kept_models(g_kept_face_count);
    drop_kept_models();
}

// --- the textures' functions ---------------------------------------------------------------------------

bool has_alpha(const TextureImage *image) { return (image->image_flags & 0x70) != 0; }

void set_textured(int on) { state.textured = on != 0; }

void take_texture(const TextureImage *image)
{
    state.textured = true;
    taken = image->gl_texture && image->gl_texture <= pictures.size() ? image->gl_texture : 0;
    note_taken(image);
    Picture *picture = taken_picture();
    if (picture)
        picture->smooth = g_filter_textures != 0 || picture->larger;
    state.blend = has_alpha(image) || (picture && picture->see_through) ? Blend::Alpha : Blend::None;
}

uint32_t name_picture(uint32_t texture, bool larger, bool see_through)
{
    Picture picture = {texture, g_filter_textures != 0 || larger, true, larger, see_through};
    if (free_pictures.empty()) {
        pictures.push_back(picture);
        return (uint32_t)pictures.size();
    }
    uint32_t name = free_pictures.back();
    free_pictures.pop_back();
    pictures[name - 1] = picture;
    return name;
}

// From the level that's asked for on, a texture whose image has no alpha made
// opaque: the game doesn't say what's in it then. A player's picture says it itself
int upload_texture(TextureImage *image)
{
    unsigned width = image->width, height = image->height, levels = image->level_count;
    const DWORD *pixels = image->pixels;
    unsigned detail = options.full_textures ? 0x1000 : image->detail_to_upload;
    for (unsigned skip = 0x1000 - detail; skip && width > 32 && levels > 1; skip--) {
        pixels += width * height;
        width >>= 1;
        height >>= 1;
        levels--;
    }
    // The player's picture in its place, always in full
    static Larger larger;
    bool see_through = false;
    if (image->larger && read_larger(image, &larger)) {
        see_through = !has_alpha(image)
            && std::any_of(larger.pixels.begin(), larger.pixels.begin() + (ptrdiff_t)larger.width * larger.height,
                           [](uint32_t pixel) { return pixel >> 24 != 0xff; });
        pixels = (const DWORD *)larger.pixels.data();
        width = larger.width;
        height = larger.height;
        levels = larger.levels;
        detail = 0x1000;
    }
    // The levels there are: one that isn't square ends at its shorter side's last pixel
    unsigned count = 1;
    while (count < levels && width >> count && height >> count)
        count++;
    image->gl_texture = 0;
    taken = 0;
    state.textured = true;
    uint32_t texture = 0;
    if (!lost) {
        static std::vector<uint32_t> opaque;
        if (!has_alpha(image) && !see_through) {
            size_t size = 0;
            for (unsigned i = 0; i < count; i++)
                size += (size_t)(width >> i) * (height >> i);
            opaque.resize(size);
            for (size_t i = 0; i < size; i++)
                opaque[i] = pixels[i] | 0xff000000;
            pixels = (const DWORD *)opaque.data();
        }
        Size size = {(int)width, (int)height};
        texture = device->make_texture(size, (int)count, (const uint32_t *)pixels);
        if (!texture) {
            // What the game has let go of may still be drawn with, and takes its room till then
            draw_pass();
            drop_left_pictures();
            device->free_textures();
            texture = device->make_texture(size, (int)count, (const uint32_t *)pixels);
        }
        // The game lets go of the oldest and asks again, but not once it has none
        if (!texture && g_held_images.count)
            return 0;
    }
    // (while the card is lost it's a name for nothing, forgotten with the others)
    image->gl_texture = name_picture(texture, image->larger != 0, see_through);
    image->uploaded_detail = detail;
    return 1;
}

void release_texture(TextureImage *image)
{
    if (moon_draws_here()) {
        drop_picture(image->gl_texture);
    } else {
        std::lock_guard<std::mutex> held(left_lock);
        left_pictures.push_back(image->gl_texture);
    }
    image->uploaded_detail = 0;
    image->gl_texture = 0;
}

int put_film_frame(const TextureImage *image, const DWORD *pixels)
{
    const size_t FILM = 256 * 192;
    Picture *picture = taken_picture();
    size_t size = (size_t)image->width * image->height;
    if (!picture || lost || size < FILM)
        return 1;
    std::vector<uint32_t> frame(size);
    for (size_t i = 0; i < FILM; i++)
        frame[i] = (pixels[i] >> 16 & 0xff) | (pixels[i] & 0xff) << 16 | (pixels[i] & 0xff00ff00);
    uint32_t texture = device->make_texture({(int)image->width, (int)image->height}, 1, frame.data());
    if (!texture)
        return 1;                       // the last frame stays
    device->let_go_texture(picture->texture);
    picture->texture = texture;
    return 1;
}

void set_texture_filter(int smooth, int)
{
    if (Picture *picture = taken_picture())
        picture->smooth = smooth != 0 || picture->larger;
}

void set_texture_repeat(int repeat)
{
    if (Picture *picture = taken_picture())
        picture->repeats = repeat != 0;
}

// --- the states --------------------------------------------------------------------------------------------

void blend_adding() { state.blend = Blend::Add; }
void blend_off() { state.blend = Blend::None; }
void blend_alpha() { state.blend = Blend::Alpha; }
void write_depth(int on) { state.writes_depth = on != 0; }
void test_depth(int on) { state.tests_depth = on != 0; }
void dither(int) {}                     // (of 8 bits a colour nothing is to be made more)
void set_fog(int on) { state.fogged = on != 0; }
void set_fog_colour(const Colour *color) { memcpy(state.fog_colour, color->parts, sizeof state.fog_colour); }
// (the original's OpenGL couldn't, which the options' page showed when the recorded games were played)
int can_draw_fog() { return !original_pixels(); }
void set_gamma(float, float, float) {}                  // (never asked for: g_can_set_gamma is 0)

// --- the original's own code, with its time taken ---------------------------------------------------------------

int project_near_lights(const MeshNode *node)
{
    Timed timed(Part::MeshCorners);
    count_corners((int)node->vertices);
    return project_node_near_lights(node);
}

int project_one_colour(const MeshNode *node, const Colour *color, float unused)
{
    Timed timed(Part::MeshCorners);
    count_corners((int)node->vertices);
    return project_node_one_colour(node, color, unused);
}

int project_sun_alone(const MeshNode *node)
{
    Timed timed(Part::MeshCorners);
    count_corners((int)node->vertices);
    return project_node_sun_alone(node);
}

int mouse_on_faces(const MeshFaceArray *faces)
{
    Timed timed(Part::MeshPointer);
    return is_mouse_on_faces(faces);
}

void draw_terrain(int lit, int arrows, int terrains, int resources)
{
    Timed timed(Part::Ground);
    draw_cells_in_sight(lit, arrows, terrains, resources);
}

void lay_texture_on_cells(int x1, int y1, int x2, int y2, float x, float y, int angle, float left, float top,
                          float right, float bottom)
{
    Timed timed(Part::OnGround);
    draw_texture_on_cells(x1, y1, x2, y2, x, y, angle, left, top, right, bottom);
}

void draw_ground_rectangle(int x1, int y1, int x2, int y2, float x, float y, int angle, float left, float top,
                           float right, float bottom, const Colour *color, int fogged)
{
    Timed timed(Part::OnGround);
    draw_rectangle_on_ground(x1, y1, x2, y2, x, y, angle, left, top, right, bottom, color, fogged);
}

void draw_lit_ground_rectangle(int x1, int y1, int x2, int y2, float x, float y, int angle, float left, float top,
                               float right, float bottom, float alpha, int fogged)
{
    Timed timed(Part::OnGround);
    draw_lit_rectangle_on_ground(x1, y1, x2, y2, x, y, angle, left, top, right, bottom, alpha, fogged);
}

// --- the start and the stop -----------------------------------------------------------------------------------

void fill_table()
{
    g_begin_frame = begin_frame;
    g_end_frame = end_frame;
    g_read_screen = read_screen;

    g_draw_faces = draw_faces;
    g_draw_kept_faces = draw_kept_faces;
    g_draw_opaque_fogged_triangle = draw_opaque;
    g_draw_fogged_triangle = draw_fogged;
    g_draw_facing_fogged_triangle = draw_facing_fogged;
    g_draw_alpha_triangle = draw_with_alpha;
    g_draw_tinted_triangle = draw_tinted;
    g_draw_coloured_triangle = draw_coloured;
    g_draw_facing_tinted_triangle = draw_facing_tinted;
    g_draw_rectangle = draw_rectangle;

    g_set_textured = set_textured;
    g_take_texture = take_texture;
    g_upload_texture = upload_texture;
    g_release_texture = release_texture;
    g_put_film_frame = put_film_frame;
    g_set_texture_filter = set_texture_filter;
    g_set_texture_repeat = set_texture_repeat;

    g_blend_adding = blend_adding;
    g_blend_off = blend_off;
    g_blend_alpha = blend_alpha;
    g_write_depth = write_depth;
    g_test_depth = test_depth;
    g_dither = dither;
    g_set_fog = set_fog;
    g_set_fog_colour = set_fog_colour;
    g_can_draw_two_textures = can_draw_fog;
    g_set_gamma = set_gamma;

    // the original's own code
    g_set_depth_part = set_depth_part;
    g_project_near_lights = project_near_lights;
    g_project_near_lights_sse = project_node_near_lights_sse;
    g_project_one_colour = project_one_colour;
    g_project_sun_alone = project_sun_alone;
    g_map_texture_from_above = map_texture_from_above;
    g_mouse_on_faces = mouse_on_faces;
    g_draw_terrain = draw_terrain;
    g_lay_texture_on_cells = lay_texture_on_cells;
    g_draw_ground_rectangle = draw_ground_rectangle;
    g_draw_lit_ground_rectangle = draw_lit_ground_rectangle;
    moon_take_corner = take_corner;
}

// What the game reads of the renderer, as the original's OpenGL start sets it
void tell_sizes(unsigned width, unsigned height)
{
    float half = (float)(width >> 1);
    g_half_screen_width = half;
    g_projection_scale_y = half;
    DAT_009fe1f0 = half;
    g_half_screen_height = (float)(height >> 1);
    g_colour_scale = 1;
    g_texture_scale = 1;
    g_is_glide = 0;
    g_can_set_gamma = 0;
}

void stop()
{
    g_renderer_running = 0;
    moon_draw_with(nullptr);
    moon_take_corner = nullptr;
    forget_pass();
    pictures.clear();
    free_pictures.clear();
    left_pictures.clear();
    taken = 0;
    waves = 0;
    forget_models();
    lost = false;
    device.reset();
}

}
}

void render::use_options(const Options &wanted)
{
    bool other_detail = wanted.full_textures != options.full_textures;
    options = wanted;
    use_own_pictures(wanted.own_pictures);
    show_underground(wanted.shows_underground);
    show_better_water(wanted.better_water);
    if (!device || lost || !g_renderer_running)
        return;                         // (its start takes them)
    if (other_detail)
        forget_textures();
    if (!make_picture((int)g_device_width, (int)g_device_height))
        lost = true;                    // started again with the next frame
}

uint32_t render::keep_model(const ModelCorner *corners, uint32_t corner_count, const uint32_t *indices,
                            uint32_t index_count)
{
    return lost ? 0 : device->make_model(corners, corner_count, indices, index_count);
}

void render::drop_model(uint32_t model)
{
    if (device && !lost)
        device->let_go_model(model);
}

void render::set_scene(const ModelScene *scene, const ModelCell *all, uint32_t count)
{
    scene_now = scene;
    cells_now = all;
    cell_count_now = count;
    scene_is_in_pass = false;
}

void render::draw_model(uint32_t model, const ModelPlace &place)
{
    uint32_t scene = scene_in_pass();
    const Picture *picture = state.textured ? taken_picture() : nullptr;
    next_draw(look_now(picture), picture ? picture->texture : 0, (uint32_t)places.size(), model)->count = 1;
    places.push_back(place);
    places.back().scene = scene;
    places.back().is_fogged = state.fogged;
}

void render::begin_shapes(int left, int bottom, int width, int height)
{
    shape_views.push_back({left, bottom, width, height, (uint32_t)shapes.size(), 0});
}

void render::draw_shape(uint32_t model, const ModelPlace &place)
{
    shapes.push_back({model, (uint32_t)places.size()});
    shape_views.back().count++;
    places.push_back(place);
    places.back().scene = scene_in_pass();
}

void render::lay_shapes(float left, float bottom, float right, float top, int line, int rim)
{
    const ShapeView &part = shape_views.back();
    if (!part.count) {
        shape_views.pop_back();
        return;
    }
    const float beside = (float)rim + 1, width = (float)line, rim_width = (float)rim;
    left = std::max<float>(std::floor(left - beside), (float)part.left);
    right = std::min<float>(std::ceil(right + beside), (float)(part.left + part.width));
    bottom = std::max<float>(std::floor(bottom - beside), (float)part.bottom);
    top = std::min<float>(std::ceil(top + beside), (float)(part.bottom + part.height));
    if (left >= right || bottom >= top) {
        shape_views.pop_back();
        return;
    }
    const float INSIDE = 0.34f, LINE = 0.94f, RIM = 0.56f;      // how much of each is seen
    const bool is_smooth = device && device->quality().samples > 1;
    const float corners[6][2] = {{left, bottom}, {left, top}, {right, top}, {left, bottom}, {right, top}, {right, bottom}};
    Draw *draw = next_draw({Blend::Alpha, false, false, false, false}, 0, (uint32_t)vertices.size(), 0);
    draw->lays_shapes = true;
    draw->count = 6;
    for (const float *corner : corners)
        vertices.push_back({{corner[0], corner[1], 0}, {INSIDE, LINE, RIM, 1}, {width, rim_width}, is_smooth ? NO_FOG : 0});
}

bool render::set_water(const WaterLook &look)
{
    if (!waves && !lost) {
        static const Waves made = make_waves();
        waves = device->make_texture({made.size, made.size}, made.levels, made.pixels.data());
    }
    water_now = look;
    water_is_in_pass = false;
    return waves != 0;
}

void render::draw_water_triangle(const WaterCorner &a, const WaterCorner &b, const WaterCorner &c)
{
    if (!inside(a.point, b.point, c.point))
        return;
    if (!water_is_in_pass)
        waters.push_back(water_now);
    water_is_in_pass = true;
    const Look look = {Blend::Alpha, state.writes_depth, true, true, true};
    const uint32_t water = (uint32_t)waters.size();
    Draw *last = draws.empty() ? nullptr : &draws.back();
    if (!last || last->water != water || !(last->look == look)) {
        last = next_draw(look, waves, (uint32_t)vertices.size(), 0);
        last->water = water;
    }
    last->count += 3;
    if (times_asked)
        count_triangles(1);
    for (const WaterCorner *corner : {&a, &b, &c}) {
        vertices.emplace_back();
        put(&vertices.back(), corner->point, corner->light, corner->brightness, corner->deep, corner->height, corner->fog);
    }
}

void render::draw_nothing() { draws_nothing = true; }

int render::most_samples()
{
    return device && g_renderer_running && device->quality().samples < options.anti_aliasing
        ? device->quality().samples : 0;
}

using namespace render;

// It has Glide's place among the game's renderers, and these three are Glide's

// Without a card that can draw the player is told what's missing, and that's the end
[[noreturn]] static void tell_no_vulkan()
{
    platform::fail(("Moon2510 needs a graphics card and a driver with Vulkan 1.3.\n\n"
                    "On this computer, " + why_not + ".\n\n"
                    "Installing or updating the driver of your graphics card may help.").c_str());
}

// Its device found. Whether there's one shows only by opening it
extern "C" void find_glide_devices()
{
    if (!open_device())
        tell_no_vulkan();
    GraphicsDevice *found = (GraphicsDevice *)allocate_cleared(sizeof(GraphicsDevice));
    found->construct();
    found->name.append("Vulkan");
    found->backend = 2;
    int at = g_graphics_devices.count;
    g_graphics_devices.set_size_called(at + 1, -1, 1);
    found->more();
    g_graphics_devices.elements[at] = found;
}

// Its start, on the window: 0 if it can't be
extern "C" int start_glide_device(const GraphicsDevice *found, HWND window)
{
    unsigned width = found->mode->width, height = found->mode->height;
    if (!device && !open_device())
        return 0;
    if (found->is_whole_screen) {
        set_display_mode((int)width, (int)height, found->mode->pixel_bits, 8);
        show_full_screen();
    } else {
        ShowWindow(window, SW_SHOWNORMAL);
        size_window_called((int)width, (int)height);
    }
    if (!make_picture((int)width, (int)height)) {
        log_line("no Vulkan: the card can't draw a picture of %u by %u", width, height);
        stop();
        return 0;
    }
    tell_sizes(width, height);
    state = {Blend::None, true, true, true, false, {0, 0, 0}};
    fill_table();
    moon_draw_with(show);
    g_renderer_running = 1;
    return 1;
}

// Its stop, and the window back in its place if asked
extern "C" void stop_glide(int window)
{
    stop();
    if (window)
        show_in_window();
}
