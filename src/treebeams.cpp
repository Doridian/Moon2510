// The trees that go from one place to another (src/mesh.h): a laser's beam, a
// lightning from the sky, an electrical cannon's and a laser wall; and the
// one that is a mesh growing. A strip of rectangles with a picture of the
// tree's texture, which changes as time goes by.
#include <windows.h>
#include <stdlib.h>
#include "mesh.h"
#include "objects.h"
#include "renderer.h"
#include "scene.h"
#include "terrain.h"

extern "C" unsigned g_world_tick;       // the game's tick
extern "C" int g_takes_no_images;       // 1: no image is taken for what's drawn
extern "C" float g_unlit_brightness;    // how bright textures that aren't lit are
extern "C" __int64 game_clock();        // the clock

enum { ALONG = 31 };                   // along a lightning, on each of its sides
// 1 / 31.0f as the float it is: VC6 would work it out at compile time and keep
// it a double
#define PIECE 0.032258063554763794

// How far through its pictures a tree is, by its effect's ticks or by the
// clock: the picture, and the part done and left
struct Progress {
    int frame;
    float done;
    float rest;
};

// How far through its ticks an effect is, one at least
static __forceinline int ticks_done(const TimedEffect *effect)
{
    int done = effect->all_ticks - effect->ticks_left;
    return done ? done : 1;
}

static __forceinline void take_progress(const TreeMesh *tree, const TimedEffect *effect,
                                        Progress &progress)
{
    if (!tree->ticks_per_frame) {
        int whole = effect->all_ticks;
        int done = whole - effect->ticks_left;
        if (done == 0)
            done = 1;
        progress.done = (float)((double)done / whole);
        progress.frame = tree->frame_count * done / whole + tree->first_frame;
    } else {
        int whole = tree->frame_count;
        int done = g_world_tick / tree->ticks_per_frame % (unsigned)whole;
        progress.frame = tree->first_frame + done;
        progress.done = (float)((double)done / whole);
    }
    progress.rest = 1.0f - progress.done;
}

// Where that picture is in the texture
struct Picture {
    float left;
    float top;
    float right;
    float bottom;
};

static __forceinline void take_picture(const TreeMesh *tree, int frame, Picture &picture)
{
    int row = frame / tree->columns, column = frame % tree->columns;
    double width = (double)g_texture_scale * tree->column_width;
    double height = (double)g_texture_scale * tree->row_height;
    picture.left = (float)(column * width);
    picture.top = (float)(row * height);
    picture.right = (float)(picture.left + width);
    picture.bottom = (float)(picture.top + height);
}

// Its colour, and the alpha between its two: by the same time, or with
// field_3e0 by the effect's ticks in any case
static __forceinline void take_color(const TreeMesh *tree, const TimedEffect *effect,
                                     const Progress &progress, Colour &color)
{
    color.parts[0] = tree->colour[0];
    color.parts[1] = tree->colour[1];
    color.parts[2] = tree->colour[2];
    color.parts[0] *= g_colour_scale;
    color.parts[1] *= g_colour_scale;
    color.parts[2] *= g_colour_scale;
    double alpha = progress.rest * tree->alpha + progress.done * tree->alpha2;
    if (tree->alpha_by_ticks) {
        double done = (double)ticks_done(effect) / effect->all_ticks;
        alpha = done * tree->alpha2 + (1.0f - done) * tree->alpha;
    }
    color.parts[3] = (float)(alpha * g_colour_scale);
}

// How foggy it is where the node is
static __forceinline float node_fog()
{
    int y = (int)g_node_to_map.rows[3][1];
    int x = (int)g_node_to_map.rows[3][0];
    if (x > g_drawn_right)
        x = g_drawn_right;
    if (y > g_drawn_bottom)
        y = g_drawn_bottom;
    if (x < g_drawn_left)
        x = g_drawn_left;
    if (y < g_drawn_top)
        y = g_drawn_top;
    return g_cell_looks.elements[(y - g_drawn_top) * g_drawn_row_length - g_drawn_left + x].fog;
}

static __forceinline void set_point(ScreenPoint &point, double x, double y, double z)
{
    point.parts[0] = rounded(x);
    point.parts[1] = rounded(y);
    point.parts[2] = rounded(z);
}

// The camera's numbers. What's computed of them below is seen to its last bit
// (docs/HOOK.md, "Frames"): so which of three products the original adds last,
// and what it rounds on the way, is said for each point.
#define CAMERA(row, column) (double)g_map_to_camera.rows[row][column]
enum Last { X_LAST, Y_LAST, Z_LAST };

static __forceinline double summed(double x, double y, double z, double rest, Last last)
{
    double sum = last == Z_LAST ? x : z;
    sum += last == Y_LAST ? x : y;
    sum += last == X_LAST ? x : last == Y_LAST ? y : z;
    sum += rest;
    return sum;
}

static __forceinline double depth_of(double x, double y, double z, Last last)
{
    return summed(CAMERA(0, 2) * x, CAMERA(1, 2) * y, CAMERA(2, 2) * z, CAMERA(3, 2), last);
}

static __forceinline double across_of(double x, double y)
{
    // The camera never leans to a side
    return CAMERA(1, 0) * y + CAMERA(0, 0) * x + CAMERA(3, 0);
}

static __forceinline double down_of(double x, double y, double z, Last last)
{
    return summed(CAMERA(0, 1) * x, CAMERA(1, 1) * y, CAMERA(2, 1) * z, CAMERA(3, 1), last);
}

// A place on the screen: its depth as stored, and as it's divided by
static __forceinline void put_on_screen(ScreenPoint &point, double across, double down,
                                        float depth, double divisor)
{
    double scale = g_tile_pixels / divisor;
    point.parts[0] = rounded(scale * across + g_screen_middle_x);
    point.parts[1] = rounded(scale * down + g_screen_middle_y);
    point.parts[2] = depth;
}

// A point of the map on the screen
static __forceinline void project(ScreenPoint &point, Last last)
{
    double x = point.parts[0], y = point.parts[1], z = point.parts[2];
    float depth = rounded(depth_of(x, y, z, last));
    put_on_screen(point, across_of(x, y), down_of(x, y, z, last), depth, depth);
}

// The same, divided by the depth before it's rounded
static __forceinline void project_kept(ScreenPoint &point, Last last)
{
    double x = point.parts[0], y = point.parts[1], z = point.parts[2];
    double depth = depth_of(x, y, z, last);
    put_on_screen(point, across_of(x, y), down_of(x, y, z, last), rounded(depth), depth);
}

// A place in 1/256ths of a tile, in tiles
struct Place {
    float x;
    float y;
    float z;
};
static __forceinline void take_place(Place &place, const Position &position)
{
    place.x = position.x * (1 / 256.0f);
    place.y = position.y * (1 / 256.0f);
    place.z = (position.z & 0x1fff) * (1 / 256.0f);
}

// The picture between the two sides at a point and at the next
static __forceinline void draw_piece(const ScreenPoint *right, const ScreenPoint *left,
                                     const Colour &color, const Picture &picture, float fog)
{
    g_draw_coloured_triangle(&right[0], &color, picture.left, picture.bottom, fog, &right[1], &color,
                             picture.left, picture.top, fog, &left[0], &color, picture.right, picture.bottom, fog);
    g_draw_coloured_triangle(&left[0], &color, picture.right, picture.bottom, fog, &right[1], &color,
                             picture.left, picture.top, fog, &left[1], &color, picture.right, picture.top, fog);
}

// How wide it is to its right, as it faces: across and down
static __forceinline void take_width(const TreeMesh *tree, int direction, float &across, float &down)
{
    across = rounded((double)g_cosines[direction] * tree->half_width);
    down = rounded(-((double)g_sines[direction] * tree->half_width));
}

// The four corners between two places, on the screen
static __forceinline void put_corners(ScreenPoint *right, ScreenPoint *left, const Place &from,
                                      const Place &to, float across, float down)
{
    // The first isn't rounded before it's on the screen
    double x = (double)from.x + across, y = (double)from.y - down;
    float depth = rounded(depth_of(x, y, from.z, X_LAST));
    put_on_screen(right[0], rounded(across_of(x, y)), rounded(down_of(x, y, from.z, X_LAST)), depth,
                  depth);
    set_point(left[0], (double)from.x - across, (double)from.y + down, from.z);
    set_point(right[1], (double)to.x + across, (double)to.y - down, to.z);
    set_point(left[1], (double)to.x - across, (double)to.y + down, to.z);
    project(left[0], X_LAST);
    project(right[1], X_LAST);
    project(left[1], X_LAST);
}

// 6: a laser, from the effect to where it goes
int TreeMesh::draw_laser(const TimedEffect *effect)
{
    if (!effect)
        return 0;
    g_unlit_brightness = 1.0f;
    Progress progress;
    take_progress(this, effect, progress);
    Picture picture;
    take_picture(this, progress.frame, picture);
    texture->use(0, 0x1000);
    Colour color;
    take_color(this, effect, progress, color);
    float fog = node_fog();
    if (additive) {
        g_blend_adding();
        fog = 255.0f;
    }

    Position end(0, 0, 0);
    ((TimedEffect *)effect)->get_far_end(&end);
    float across, down;
    take_width(this, effect->heading, across, down);
    Place from, to;
    take_place(from, effect->position);
    take_place(to, end);
    ScreenPoint right[2], left[2];
    put_corners(right, left, from, to, across, down);
    g_write_depth(0);
    draw_piece(right, left, color, picture, fog);
    if (additive)
        g_blend_off();
    g_write_depth(1);
    return 0;
}

// 7: a laser wall, the same
int TreeMesh::draw_laser_wall(const TimedEffect *effect)
{
    g_unlit_brightness = 1.0f;
    Position end(0, 0, 0);
    if (!effect)
        return 0;
    ((TimedEffect *)effect)->get_far_end(&end);
    float across, down;
    take_width(this, effect->heading, across, down);
    Place from, to;
    take_place(from, effect->position);
    take_place(to, end);
    ScreenPoint right[2], left[2];
    put_corners(right, left, from, to, across, down);

    Progress progress;
    take_progress(this, effect, progress);
    Picture picture;
    take_picture(this, progress.frame, picture);
    texture->use(0, 0x1000);
    Colour color;
    take_color(this, effect, progress, color);
    float fog = node_fog();
    if (additive) {
        g_blend_adding();
        fog = 255.0f;
    }
    g_write_depth(0);
    draw_piece(right, left, color, picture, fog);
    if (additive)
        g_blend_off();
    g_write_depth(1);
    return 0;
}

// How far aside a flash goes at each point of its first half, by chance: a
// step more to one side than to the other, across it. Its second half goes
// back over the same
struct Aside {
    float x[ALONG / 2 + 1];
    float y[ALONG / 2 + 1];
};
static __forceinline void go_aside(Aside &aside, int i, float along_x, float along_y, double &x,
                                   float &y)
{
    double step = ((rand() & 0x3f) - 0x10) * 0.0625;
    x = along_x * step + aside.x[i - 1];
    y = rounded(aside.y[i - 1] - step * along_y);
    aside.x[i] = (float)x;
    aside.y[i] = y;
}

// The flash's two sides about a point of its first half
static __forceinline void put_sides(ScreenPoint &right, ScreenPoint &left, double x, double y,
                                    float z, double aside_x, float aside_y, float across, float down)
{
    set_point(right, added(x, aside_x, across), added(y, -down, aside_y), z);
    set_point(left, added(x, -across, aside_x), added(aside_y, y, down), z);
}

// 12: a lightning, from 12 tiles above where the effect goes
int TreeMesh::draw_lightning(const TimedEffect *effect)
{
    put_node(effect->position.x * (1 / 256.0f), effect->position.y * (1 / 256.0f),
             height_of(effect) * (1 / 256.0f));
    turn_node(g_camera_direction & 0xff, -effect->tilt & 0xff, effect->roll);
    g_unlit_brightness = 1.0f;
    Position end(0, 0, 0);
    ((TimedEffect *)effect)->get_far_end(&end);
    Progress progress;
    take_progress(this, effect, progress);
    Picture picture;
    take_picture(this, progress.frame, picture);

    float across, down;
    take_width(this, g_camera_direction & 0xff, across, down);
    Place at;
    take_place(at, end);
    float sky = at.z + 12.0f;
    ScreenPoint right[ALONG], left[ALONG];
    set_point(right[0], (double)at.x + across, (double)at.y - down, sky);
    set_point(left[0], (double)at.x - across, (double)at.y + down, sky);
    set_point(right[ALONG - 1], (double)at.x + across, (double)at.y - down, at.z);
    set_point(left[ALONG - 1], (double)at.x - across, (double)at.y + down, at.z);
    srand((unsigned)game_clock());
    float fall = at.z - sky;
    Aside aside;
    aside.x[0] = 0.0f;
    aside.y[0] = 0.0f;
    int i;
    for (i = 1; i <= ALONG / 2; i++) {
        float z = rounded((double)fall * i * PIECE + sky);
        double aside_x;
        float aside_y;
        go_aside(aside, i, across, down, aside_x, aside_y);
        put_sides(right[i], left[i], at.x, at.y, z, aside_x, aside_y, across, down);
        project_kept(right[i], X_LAST);
        project_kept(left[i], Y_LAST);
    }
    for (; i < ALONG - 1; i++) {
        float z = rounded((double)fall * i * PIECE + sky);
        put_sides(right[i], left[i], at.x, at.y, z, aside.x[ALONG - 1 - i], aside.y[ALONG - 1 - i],
                  across, down);
        project_kept(right[i], X_LAST);
        project_kept(left[i], Y_LAST);
    }
    project(right[0], Y_LAST);
    project(left[0], Y_LAST);
    project(right[ALONG - 1], X_LAST);
    project(left[ALONG - 1], X_LAST);

    texture->use(0, 0x1000);
    Colour color;
    take_color(this, effect, progress, color);
    float fog = node_fog();
    if (additive) {
        fog = 255.0f;
        g_blend_adding();
    }
    g_write_depth(0);
    for (i = 0; i < ALONG - 1; i++)
        draw_piece(&right[i], &left[i], color, picture, fog);
    if (additive)
        g_blend_off();
    g_write_depth(1);
    return 0;
}

// 11: an electrical cannon's flash, in more pieces the farther it goes
int TreeMesh::draw_electrical_cannon(const TimedEffect *effect)
{
    g_unlit_brightness = 1.0f;
    Position end(0, 0, 0);
    if (!effect)
        return 0;
    ((TimedEffect *)effect)->get_far_end(&end);
    Progress progress;
    take_progress(this, effect, progress);
    Picture picture;
    take_picture(this, progress.frame, picture);

    float across, down;
    take_width(this, effect->heading, across, down);
    Place from, to;
    take_place(from, effect->position);
    take_place(to, end);
    int count = abs(effect->position.y - end.y) / 64
        + abs(effect->position.x - end.x) / 64;
    count = count < 5 ? 5 : count > ALONG / 2 ? ALONG / 2 : count;
    count = count * 2 + 1;
    ScreenPoint right[ALONG], left[ALONG];
    set_point(right[0], (double)from.x + across, (double)from.y - down, from.z);
    set_point(left[0], (double)from.x - across, (double)from.y + down, from.z);
    set_point(right[count - 1], (double)to.x + across, (double)to.y - down, to.z);
    set_point(left[count - 1], (double)to.x - across, (double)to.y + down, to.z);
    srand((unsigned)game_clock());
    float way_x = to.x - from.x, way_y = to.y - from.y, way_z = to.z - from.z;
    float pieces = (float)count;
    float step_x = rounded((double)way_x * 0.5f / pieces);
    float step_y = rounded((double)way_y * 0.5f / pieces);
    Aside aside;
    aside.x[0] = 0.0f;
    aside.y[0] = 0.0f;
    int i;
    for (i = 1; i <= count / 2; i++) {
        float x = rounded((double)way_x * i / pieces + from.x);
        float y = rounded((double)way_y * i / pieces + from.y);
        float z = rounded((double)way_z * i / pieces + from.z);
        double aside_x;
        float aside_y;
        go_aside(aside, i, step_y, step_x, aside_x, aside_y);
        put_sides(right[i], left[i], x, y, z, aside_x, aside_y, across, down);
        project_kept(right[i], Y_LAST);
        project_kept(left[i], X_LAST);
    }
    for (; i < count - 1; i++) {
        float x = rounded((double)way_x * i / pieces + from.x);
        float y = rounded((double)way_y * i / pieces + from.y);
        float z = rounded((double)way_z * i / pieces + from.z);
        double aside_x = aside.x[count - 1 - i], aside_y = aside.y[count - 1 - i];
        set_point(right[i], added(x, across, aside_x), added(y, -down, aside_y), z);
        set_point(left[i], added(x, -across, aside_x), added(y, down, aside_y), z);
        project_kept(right[i], X_LAST);
        project_kept(left[i], Z_LAST);
    }
    project(right[0], X_LAST);
    project(left[0], X_LAST);
    project_kept(right[count - 1], X_LAST);
    project_kept(left[count - 1], X_LAST);

    texture->use(0, 0x1000);
    Colour color;
    take_color(this, effect, progress, color);
    float fog = node_fog();
    if (additive) {
        fog = 255.0f;
        g_blend_adding();
    }
    g_write_depth(0);
    for (i = 0; i < count - 1; i++)
        draw_piece(&right[i], &left[i], color, picture, fog);
    if (additive)
        g_blend_off();
    g_write_depth(1);
    return 0;
}

// 3: its mesh, from one scale to another, all in its colour
void TreeMesh::draw_scaleable_object(const TimedEffect *effect)
{
    if (!mesh) {
        Mesh *mesh = load_mesh(mesh_name.chars());
        if (this->mesh)
            this->mesh->release_reference();
        this->mesh = mesh;
    }
    float alone = -1.0f;
    Progress progress;
    take_progress(this, effect, progress);
    g_texture_image_index = progress.frame;
    texture->use(progress.frame, 0x1000);
    float scale = rounded((double)progress.done * scale2 + (double)progress.rest * this->scale);
    Colour color;
    take_color(this, effect, progress, color);
    for (int row = 0; row < 3; row++) {
        g_node_to_map.rows[row][0] *= scale;
        g_node_to_map.rows[row][1] *= scale;
        g_node_to_map.rows[row][2] *= scale;
    }
    g_set_texture_repeat(0);
    g_write_depth(0);
    if (additive) {
        g_blend_adding();
        alone = 255.0f;
    }
    g_takes_no_images = 1;
    g_project_one_colour(&((GeometryMesh *)mesh)->first_node, &color, alone);
    g_draw_faces(texture, &((GeometryMesh *)mesh)->first_node.faces, 1);
    if (additive)
        g_blend_off();
    g_write_depth(1);
    g_set_texture_repeat(1);
    g_takes_no_images = 0;
}
