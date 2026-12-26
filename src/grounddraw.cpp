// The ground of the cells in sight and what lies on it: the original's own code for its
// OpenGL renderer, which the port's (port/render/renderer.cpp) takes as it is. On the
// way it finds the cell under the mouse.
#include <windows.h>
#include <math.h>
#include "array.h"
#include "cellmarks.h"
#include "game.h"
#include "globals.h"
#include "liquid.h"
#include "player.h"
#include "port.h"
#include "projection.h"
#include "renderer.h"
#include "terrain.h"
#include "unitbase.h"
#include "view.h"

// What each corner of the cells in sight has, beside src/terrain.h's
struct ScreenCorner {
    float x() const { return position[0]; }
    float y() const { return position[1]; }
    float z() const { return position[2]; }

    float position[3];                              // on the screen, the depth before the range
    float field_c;
};
extern "C" ScreenCorner *g_screen_corners;
// The map's cells, by row and then column: 0x8000 the cell is cut from its
// other corner
extern "C" DWORD g_cell_tiles[256][256];

// The first 0x28 bytes of a vertex
struct CellVertex {
    ScreenPoint screen_point;
    Colour colour;
    float fog;                          // 255 none, 0 nothing else
    float texture_coordinates[2];
};

// A corner of the terrain's triangles goes out to the renderer (port/render/renderer.cpp),
// which makes a triangle of each three
void (*moon_take_corner)(const float *place, const float *colour, int has_alpha, float fog,
                         const float *in_texture);
static void send_corner(const CellVertex &v, int faded)
{
    moon_take_corner(v.screen_point.parts, v.colour.parts, faded, v.fog, v.texture_coordinates);
}
#define SEND_CORNER(v) send_corner(v, 0)
#define SEND_FADED_CORNER(v) send_corner(v, 1)

// A cell's two triangles: its corners are 0, then 1 along x, 2 along y and
// 3 both, cut from 1 to 2 or from 0 to 3
#define CELL_BY(send, cut, corners) \
    if (cut) { \
        send(corners[0]); \
        send(corners[1]); \
        send(corners[2]); \
        send(corners[1]); \
        send(corners[3]); \
        send(corners[2]); \
    } else { \
        send(corners[0]); \
        send(corners[3]); \
        send(corners[2]); \
        send(corners[1]); \
        send(corners[3]); \
        send(corners[0]); \
    } \
    g_triangles_asked += 2; \
    g_triangles_drawn += 2
#define CELL(cut, corners) CELL_BY(SEND_CORNER, cut, corners)

extern "C" void draw_cell_mark(CellVertex *corners, int x, int y, int cut, int which)
{
    if (which) {
        float high = g_texture_scale * 0.96875f;
        float low = g_texture_scale * 0.03125f;
        int at = (y - g_drawn_top) * g_drawn_row_length - g_drawn_left + x;
        float a = g_cell_looks.elements[at].brightness;
        float b = g_cell_looks.elements[at + 1].brightness;
        float c = g_cell_looks.elements[at + g_drawn_row_length].brightness;
        float d = g_cell_looks.elements[at + g_drawn_row_length + 1].brightness;
        corners[0].colour.set(a, a, a);
        corners[1].colour.set(b, b, b);
        corners[2].colour.set(c, c, c);
        corners[3].colour.set(d, d, d);
        g_symbolic_texture->use(g_mark_pictures[which - 1], 0x1000);
        corners[0].texture_coordinates[0] = low;
        corners[0].texture_coordinates[1] = low;
        corners[1].texture_coordinates[0] = low;
        corners[1].texture_coordinates[1] = high;
        corners[2].texture_coordinates[0] = high;
        corners[2].texture_coordinates[1] = low;
        corners[3].texture_coordinates[0] = high;
        corners[3].texture_coordinates[1] = high;
        CELL(cut, corners);
    }
}

// One of the arrows between two cells: whether the way out of x, y by the
// direction is marked. A way is kept once, in the cell it's from or to
// that's nearer the top (of the two rows' layers, each its four bits).
inline int arrow(int x, int y, int direction, char layer)
{
    int column = x;
    if (direction == 1 || direction == 6)
        column = x + 1;
    if (direction == 7)
        column--;
    int row = y;
    if (direction == 7 || direction == 2 || direction == 6)
        row = y + 1;
    return g_tiles[row][column] & 1 << (direction % 2 + (direction / 4 + layer * 2 + 2) * 2);
}

extern "C" void draw_cell_arrows(CellVertex *corners, int x, int y, int cut, char layer)
{
    float high = g_texture_scale * 0.96875f;
    float low = g_texture_scale * 0.03125f;
    // The image's corners as it's turned, 45 degrees a step
    static float u0[8] = {low, low, high, high, low, high, high, low};
    static float u1[8] = {low, high, high, low, low, low, high, high};
    static float u2[8] = {high, low, low, high, high, high, low, low};
    static float u3[8] = {high, high, low, low, high, low, low, high};
    static float v0[8] = {low, high, high, low, high, high, low, low};
    static float v1[8] = {high, high, low, low, low, high, high, low};
    static float v2[8] = {low, low, high, high, high, low, low, high};
    static float v3[8] = {high, low, low, high, low, low, high, high};
    int at = (y - g_drawn_top) * g_drawn_row_length - g_drawn_left + x;
    float a = g_cell_looks.elements[at].brightness;
    float b = g_cell_looks.elements[at + 1].brightness;
    float c = g_cell_looks.elements[at + g_drawn_row_length].brightness;
    float d = g_cell_looks.elements[at + g_drawn_row_length + 1].brightness;
    corners[0].colour.set(a, a, a);
    corners[1].colour.set(b, b, b);
    corners[2].colour.set(c, c, c);
    corners[3].colour.set(d, d, d);
    for (int i = 0; i < 4; i += 2) {
        int image = 0;
        if (arrow(x, y, i, layer))
            image = 1;
        if (arrow(x, y, 3 - i, layer))
            image |= 2;
        if (arrow(x, y, i + 4, layer))
            image |= 4;
        if (arrow(x, y, i + 5, layer))
            image |= 8;
        if (image) {
            g_arrows_texture->use(image, 0x1000);
            corners[0].texture_coordinates[0] = u0[i];
            corners[0].texture_coordinates[1] = v0[i];
            corners[1].texture_coordinates[0] = u1[i];
            corners[1].texture_coordinates[1] = v1[i];
            corners[2].texture_coordinates[0] = u2[i];
            corners[2].texture_coordinates[1] = v2[i];
            corners[3].texture_coordinates[0] = u3[i];
            corners[3].texture_coordinates[1] = v3[i];
            CELL(cut, corners);
        }
    }
}

// Whether a point is in a cell of the terrain on the screen and nearer than
// what was found, which it sets: the corners' x, y and depth
extern "C" int is_nearer_cell_at(float x, float y, float *nearest, float x0, float y0, float z0,
                                 float x1, float y1, float z1, float x2, float y2, float z2,
                                 float x3, float y3, float z3, int glide);
// The image of Terrains.tex for a cell
extern "C" int tile_debug_image(int x, int y, int layer);
extern "C" const float g_mip_map_factor;  // 15: what a cell's distance is divided by for its detail
extern "C" Level *g_current_level;          // the current level

// The least and the most of four
#define LEAST(a, b) ((a) < (b) ? (a) : (b))
#define MOST(a, b) ((a) > (b) ? (a) : (b))

// How high a corner is drawn: the ground, or 2 tiles under the water
inline int height_at(int x, int y)
{
    int height = g_ground_height[y][x];
    int water = g_water_height[y][x] & 0x1fff;
    if (height + 0x200 < water)
        height = water - 0x200;
    return height;
}

inline float in_range(float depth)
{
    if (depth < 0.0001f)
        return 0.0001f;
    if (depth > 0.9999f)
        return 0.9999f;
    return depth;
}

// A corner's place on the screen: kept from the cell before it, or worked
// out and kept. (x, y, away) is the corner on the ground's plane before the
// camera; the last depth worked out is what's tested against the mouse.
#define PLACED(v, at) \
    v.screen_point.parts[0] = g_screen_corners[at].position[0]; \
    v.screen_point.parts[1] = g_screen_corners[at].position[1]; \
    v.screen_point.parts[2] = g_screen_corners[at].position[2] * g_depth_scale + g_depth_offset

#define KEPT(v, at, mark) \
    depth = in_range(depth); \
    v.screen_point.parts[2] = depth * g_depth_scale + g_depth_offset; \
    g_screen_corners[at].position[0] = v.screen_point.parts[0]; \
    g_screen_corners[at].position[1] = v.screen_point.parts[1]; \
    g_screen_corners[at].position[2] = depth; \
    mark |= 0x10

// The corner itself, and the one below it
#define PLACE(v, height) \
    depth = STORED(camera.rows[2][2] * height * 0.00390625f + across.parts[2]);      \
    v.screen_point.parts[0] = g_tile_pixels / depth * across.parts[0] + g_screen_middle_x; \
    v.screen_point.parts[1] = (camera.rows[2][1] * height * 0.00390625f + across.parts[1])   \
        * (g_tile_pixels / depth) + g_screen_middle_y

#define PLACE_BELOW(v, height) \
    depth = STORED(added(across.parts[2], camera.rows[1][2],      \
                         camera.rows[2][2] * height * 0.00390625f));    \
    v.screen_point.parts[0] = (across.parts[0] + camera.rows[1][0]) * (g_tile_pixels / depth)  \
        + g_screen_middle_x; \
    v.screen_point.parts[1] = added(camera.rows[2][1] * height * 0.00390625f, camera.rows[1][1],    \
                                    across.parts[1]) \
        * (g_tile_pixels / depth) + g_screen_middle_y

#define NEXT_CELL \
    across.parts[0] = STORED(across.parts[0] + camera.rows[0][0]);        \
    across.parts[1] = STORED(across.parts[1] + camera.rows[0][1]);        \
    across.parts[2] = STORED(across.parts[2] + camera.rows[0][2])

// A corner sent in one colour
#define SEND_IN(v, red, green, blue) \
    v.colour.set(red, green, blue);  \
    SEND_CORNER(v)

// The ground of the cells in sight. First what light each corner gets, and
// which cells have the same at more corners; then the cells.
extern "C" void opengl_draw_terrain(int a, int arrows, int terrains, int resources)
{
    PlayerPart *part = g_interface->get_part();
    if (!part)
        return;
    if (!g_current_level)
        return;
    g_set_texture_repeat(0);
    int i = 0;
    unsigned x, y;
    for (y = g_drawn_top; y <= (unsigned)g_drawn_bottom; y++) {
        for (x = g_drawn_left; x <= (unsigned)g_drawn_right; x++, i++) {
            if (g_ground_height[y][x] < (g_water_height[y][x] & 0x1fff)) {
                // Lava lights the ground under it and beside it
                if (g_current_level->header.liquid == LAVA) {
                    g_cell_lights.elements[i].parts[0] += 0.3f;
                    if (y > (unsigned)g_drawn_top)
                        g_cell_lights.elements[i - g_drawn_row_length].parts[0] += 0.1f;
                    if (y < (unsigned)g_drawn_bottom)
                        g_cell_lights.elements[i + g_drawn_row_length].parts[0] += 0.1f;
                    if (x > (unsigned)g_drawn_left) {
                        g_cell_lights.elements[i - 1].parts[0] += 0.1f;
                        if (y > (unsigned)g_drawn_top)
                            g_cell_lights.elements[i - g_drawn_row_length - 1].parts[0] += 0.1f;
                        if (y < (unsigned)g_drawn_bottom)
                            g_cell_lights.elements[i + g_drawn_row_length - 1].parts[0] += 0.1f;
                    }
                    if (x < (unsigned)g_drawn_right) {
                        g_cell_lights.elements[i + 1].parts[0] += 0.1f;
                        if (y > (unsigned)g_drawn_top)
                            g_cell_lights.elements[i - g_drawn_row_length + 1].parts[0] += 0.1f;
                        if (y < (unsigned)g_drawn_bottom)
                            g_cell_lights.elements[i + g_drawn_row_length + 1].parts[0] += 0.1f;
                    }
                }
            } else
                g_cell_lights.elements[i].add(g_cell_looks.elements[i].light);
            LightColour *color = &g_cell_lights.elements[i];
            clamp(&color->parts[0], &color->parts[1], &color->parts[2]);
            float bright = g_cell_looks.elements[i].brightness;
            color->parts[0] *= bright;
            color->parts[1] *= bright;
            color->parts[2] *= bright;
        }
    }
    for (i = 0; i < g_shown_corner_count - g_drawn_row_length - 1; i++) {
        CellLook *cell = &g_cell_looks.elements[i];
        cell->alike_sides = 0;
        CellLook *beside = cell + 1;
        CellLook *below = &g_cell_looks.elements[i + g_drawn_row_length];
        CellLook *across = &g_cell_looks.elements[i + g_drawn_row_length + 1];
        if (are_lit_alike(cell, beside)) {
            if (are_lit_alike(below, across))
                cell->alike_sides = are_lit_alike(beside, below) ? 3 : 1;
        } else if (are_lit_alike(cell, below) && are_lit_alike(beside, across))
            cell->alike_sides = 2;
    }
    for (i = g_shown_corner_count - g_drawn_row_length; i < g_shown_corner_count; i++)
        g_cell_looks.elements[i].alike_sides = 2;
    for (i = g_drawn_row_length - 1; i < g_shown_corner_count; i += g_drawn_row_length)
        g_cell_looks.elements[i].alike_sides = 1;
    g_cell_looks.elements[g_shown_corner_count - 1].alike_sides = 3;

    float high = g_texture_scale * 0.984375f;
    float low = g_texture_scale * 0.015625f;
    // The image's corners, by how the cell has it turned (4 to 7: mirrored)
    float u0[8] = {low, low, high, high, low, high, high, low};
    float u1[8] = {low, high, high, low, low, low, high, high};
    float u2[8] = {high, low, low, high, high, high, low, low};
    float u3[8] = {high, high, low, low, high, low, low, high};
    float v0[8] = {low, high, high, low, high, high, low, low};
    float v1[8] = {high, high, low, low, low, high, high, low};
    float v2[8] = {low, low, high, high, high, low, low, high};
    float v3[8] = {high, low, low, high, low, low, high, high};
    float full = g_colour_scale;
    AxisMatrix camera = g_map_to_camera;
    int width = g_drawn_right - g_drawn_left + 1;
    for (y = g_drawn_top; y < (unsigned)g_drawn_bottom; y++) {
        ScreenPoint across;
        across.parts[0] = STORED(camera.rows[1][0] * y + camera.rows[0][0] * (unsigned)g_drawn_left
                                 + camera.rows[3][0]);
        across.parts[1] = STORED(camera.rows[1][1] * y + camera.rows[0][1] * (unsigned)g_drawn_left
                                 + camera.rows[3][1]);
        across.parts[2] = STORED(camera.rows[1][2] * y + camera.rows[0][2] * (unsigned)g_drawn_left
                                 + camera.rows[3][2]);
        for (x = g_drawn_left; x < (unsigned)g_drawn_right; x++) {
            int at = (y - g_drawn_top) * width - g_drawn_left + x;
            BYTE &mark = g_cell_marks[x][y];
            BYTE &mark_below = g_cell_marks[x][y + 1];
            BYTE &mark_beside = g_cell_marks[x + 1][y];
            BYTE &mark_across = g_cell_marks[x + 1][y + 1];
            if (!((mark | mark_below | mark_across | mark_beside) & CELL_SEEN)) {
                NEXT_CELL;
                continue;
            }
            int beside = at + 1;
            int below = at + width;
            int opposite = at + 1 + width;
            CellVertex corners[4];
            float depth;
            if (!(mark & CELL_PLACED)) {
                int height = height_at(x, y);
                PLACE(corners[0], height);
                KEPT(corners[0], at, mark);
            } else {
                PLACED(corners[0], at);
                depth = g_screen_corners[at].position[2];
            }
            if (!(mark_below & CELL_PLACED)) {
                int height = height_at(x, y + 1);
                PLACE_BELOW(corners[1], height);
                KEPT(corners[1], below, mark_below);
            } else {
                PLACED(corners[1], below);
            }
            NEXT_CELL;
            if (!(mark_beside & CELL_PLACED)) {
                int height = height_at(x + 1, y);
                PLACE(corners[2], height);
                KEPT(corners[2], beside, mark_beside);
            } else {
                PLACED(corners[2], beside);
            }
            if (!(mark_across & CELL_PLACED)) {
                int height = height_at(x + 1, y + 1);
                PLACE_BELOW(corners[3], height);
                KEPT(corners[3], opposite, mark_across);
            } else {
                PLACED(corners[3], opposite);
            }
            int cell = g_cell_tiles[y][x];
            int image = cell & 0x1ff;
            int turned = cell >> 9 & 7;
            int cut = cell & 0x8000;
            corners[0].texture_coordinates[0] = u0[turned];
            corners[0].texture_coordinates[1] = v0[turned];
            corners[1].texture_coordinates[0] = u1[turned];
            corners[1].texture_coordinates[1] = v1[turned];
            corners[2].texture_coordinates[0] = u2[turned];
            corners[2].texture_coordinates[1] = v2[turned];
            corners[3].texture_coordinates[0] = u3[turned];
            corners[3].texture_coordinates[1] = v3[turned];
            float right = MOST(MOST(corners[0].screen_point.parts[0], corners[1].screen_point.parts[0]),
                               MOST(corners[2].screen_point.parts[0], corners[3].screen_point.parts[0]));
            float left = LEAST(LEAST(corners[0].screen_point.parts[0], corners[1].screen_point.parts[0]),
                               LEAST(corners[2].screen_point.parts[0], corners[3].screen_point.parts[0]));
            float bottom = MOST(MOST(corners[0].screen_point.parts[1], corners[1].screen_point.parts[1]),
                                MOST(corners[2].screen_point.parts[1], corners[3].screen_point.parts[1]));
            float top = LEAST(LEAST(corners[0].screen_point.parts[1], corners[1].screen_point.parts[1]),
                              LEAST(corners[2].screen_point.parts[1], corners[3].screen_point.parts[1]));
            if (left < g_mouse_screen_x && right > g_mouse_screen_x && top < g_mouse_screen_y
                && bottom > g_mouse_screen_y
                && is_nearer_cell_at(g_mouse_screen_x, g_mouse_screen_y, &g_nearest_depth,
                                     corners[0].screen_point.parts[0],
                                     corners[0].screen_point.parts[1], depth,
                                     corners[1].screen_point.parts[0],
                                     corners[1].screen_point.parts[1], depth,
                                     corners[2].screen_point.parts[0],
                                     corners[2].screen_point.parts[1], depth,
                                     corners[3].screen_point.parts[0],
                                     corners[3].screen_point.parts[1], depth, g_is_glide)) {
                g_tile_under_mouse_x = x;
                g_tile_under_mouse_y = y;
                g_tile_under_mouse_layer = 0;
            }
            int less = (int)(__int64)(g_cell_looks.elements[at].distance / g_mip_map_factor);
            if (terrains) {
                Texture *looks = g_terrains_texture;
                looks->use(tile_debug_image(x, y, 0), 0x1000 - less - g_mip_map_level);
            }
            else
                g_tile_set_texture->use(image, 0x1000 - less - g_mip_map_level);
            SET_FOG(&corners[0], g_cell_looks.elements[at].fog);
            SET_FOG(&corners[1], g_cell_looks.elements[below].fog);
            SET_FOG(&corners[2], g_cell_looks.elements[beside].fog);
            SET_FOG(&corners[3], g_cell_looks.elements[opposite].fog);
            if (a) {
                corners[0].colour.set(g_cell_lights.elements[at].red(), g_cell_lights.elements[at].green(),
                                      g_cell_lights.elements[at].blue());
                corners[1].colour.set(g_cell_lights.elements[below].red(),
                                      g_cell_lights.elements[below].green(),
                                      g_cell_lights.elements[below].blue());
                corners[2].colour.set(g_cell_lights.elements[beside].red(),
                                      g_cell_lights.elements[beside].green(),
                                      g_cell_lights.elements[beside].blue());
                corners[3].colour.set(g_cell_lights.elements[opposite].red(),
                                      g_cell_lights.elements[opposite].green(),
                                      g_cell_lights.elements[opposite].blue());
                CELL(cut, corners);
            } else if (!cut) {
                // Without light: a triangle in blue and one in green
                SEND_IN(corners[0], 0.0f, 0.0f, full);
                SEND_IN(corners[1], 0.0f, 0.0f, full);
                SEND_IN(corners[3], 0.0f, 0.0f, full);
                SEND_IN(corners[0], 0.0f, full, 0.0f);
                SEND_IN(corners[2], 0.0f, full, 0.0f);
                SEND_IN(corners[3], 0.0f, full, 0.0f);
            } else {
                SEND_IN(corners[1], 0.0f, 0.0f, full);
                SEND_IN(corners[2], 0.0f, 0.0f, full);
                SEND_IN(corners[3], 0.0f, 0.0f, full);
                SEND_IN(corners[0], 0.0f, full, 0.0f);
                SEND_IN(corners[1], 0.0f, full, 0.0f);
                SEND_IN(corners[2], 0.0f, full, 0.0f);
            }
            if ((g_water_height[y + 1][x + 1] & 0x1fff) <= g_ground_height[y + 1][x + 1]
                && (g_water_height[y + 1][x] & 0x1fff) <= g_ground_height[y + 1][x]
                && (g_water_height[y][x + 1] & 0x1fff) <= g_ground_height[y][x + 1]
                && (g_water_height[y][x] & 0x1fff) <= g_ground_height[y][x]) {
                if (arrows)
                    draw_cell_arrows(corners, x, y, cut, 0);
                draw_cell_mark(corners, x, y, cut, g_tiles[y][x] >> 22 & 0x1f);
            }
            if (resources) {
                g_set_texture_repeat(0);
                g_resource_texture->use(0, 0x1000);
                int amount = g_resources[y][x];
                if (amount && !(part->player->player_bit & g_unseen_cells[0][y >> 2][x >> 2])) {
                    float reach = 32.0f / (amount + 16);
                    float from = (0.5f - reach) * g_texture_scale;
                    float to = (reach + 0.5f) * g_texture_scale;
                    corners[0].colour.set(full, full, full);
                    corners[1].colour.set(full, full, full);
                    corners[2].colour.set(full, full, full);
                    corners[3].colour.set(full, full, full);
                    corners[0].texture_coordinates[0] = from;
                    corners[0].texture_coordinates[1] = from;
                    corners[1].texture_coordinates[0] = from;
                    corners[1].texture_coordinates[1] = to;
                    corners[2].texture_coordinates[0] = to;
                    corners[2].texture_coordinates[1] = from;
                    corners[3].texture_coordinates[0] = to;
                    corners[3].texture_coordinates[1] = to;
                    CELL(cut, corners);
                }
                g_set_texture_repeat(1);
            }
        }
    }
    g_set_texture_repeat(1);
}

// A corner of the cells in sight, where it's on the screen
inline void corner(CellVertex *v, int at)
{
    v->screen_point.parts[0] = g_screen_corners[at].x();
    v->screen_point.parts[1] = g_screen_corners[at].y();
    v->screen_point.parts[2] = g_screen_corners[at].z() * g_depth_scale + g_depth_offset;
    SET_FOG(v, g_cell_looks.elements[at].fog);
}

// A cell's corners without the terrain's fog, if they aren't to have it
#define CLEAR_FOG(corners, fogged) \
    for (int k = 0; k < 4 && !(fogged); k++) \
        corners[k].fog = NO_FOG

// The part of the cells asked for that's in sight
#define IN_SIGHT(x1, y1, x2, y2) \
    if (x1 < g_drawn_left) \
        x1 = g_drawn_left; \
    if (x2 >= g_drawn_right) \
        x2 = g_drawn_right; \
    if (y1 < g_drawn_top)  \
        y1 = g_drawn_top;  \
    if (y2 >= g_drawn_bottom) \
        y2 = g_drawn_bottom

#define SEEN(x, y) \
    ((g_cell_marks[x][y] | g_cell_marks[x + 1][y + 1] | g_cell_marks[x + 1][y] | g_cell_marks[x][y + 1]) \
     & (CELL_SEEN | CELL_UNDER_WATER))

// The texture's size in cells and its angle, as what a cell takes of it
// each way
#define TURN(angle, left, top, right, bottom) \
    KeptFloat wide = -1.0f / (right - left); \
    KeptFloat u_x_all = g_cosines[angle] * wide; \
    float u_x = u_x_all * g_texture_scale; \
    KeptFloat tall = -1.0f / (bottom - top); \
    KeptFloat v_y_all = g_cosines[angle] * tall; \
    float v_y = v_y_all * g_texture_scale; \
    KeptFloat v_x_all = g_sines[angle] * tall; \
    float v_x = v_x_all * g_texture_scale; \
    KeptFloat u_y_all = g_sines[angle] * wide; \
    float u_y = u_y_all * g_texture_scale

// What a texture lying on the terrain shows at a cell's corners, x and y cells
// from its middle: SIDE takes its u as it is or from the far side. (What's a
// float and what's a double is what the original stores and what it keeps in
// the FPU.)
#define TURNED_UV(SIDE, NEAR, FAR) \
    float x_far = rounded((float)i + 1.0f - x); \
    double y_near = (float)j - y; \
    double u_part = y_near * u_y; \
    corners[2].texture_coordinates[0] = SIDE(x_far * u_x - u_part); \
    double x_near = (float)i - x; \
    double u_near = NEAR(x_near) * u_x; \
    float x_kept = rounded(x_near); \
    corners[0].texture_coordinates[0] = SIDE(u_near - u_part); \
    float x_past = rounded((float)i + 1.0f - x); \
    float y_past = rounded((float)j + 1.0f - y); \
    corners[3].texture_coordinates[0] = SIDE(x_past * u_x - y_past * u_y); \
    float y_far = rounded((float)j + 1.0f - y); \
    corners[1].texture_coordinates[0] = SIDE(u_near - FAR((float)j + 1.0f - y) * u_y); \
    corners[3].texture_coordinates[1] = y_past * v_y + x_past * v_x; \
    double v_part = y_near * v_y; \
    corners[2].texture_coordinates[1] = x_far * v_x + v_part; \
    double v_near = x_kept * v_x; \
    corners[1].texture_coordinates[1] = y_far * v_y + v_near; \
    corners[0].texture_coordinates[1] = v_part + v_near;

#define AS_IS(u) (u)
#define MIRRORED(u) (full - (u))

extern "C" void opengl_lay_texture_on_cells(int x1, int y1, int x2, int y2, float x, float y,
                                            int angle,
                                            float left, float top, float right, float bottom)
{
    g_set_texture_repeat(0);
    double wide = -1.0f / (right - left);
    double tall = -1.0f / (bottom - top);
    KeptFloat u_x_all = g_cosines[angle] * wide;
    float u_x = u_x_all * g_texture_scale;
    KeptFloat v_y_all = g_cosines[angle] * tall;
    float v_y = v_y_all * g_texture_scale;
    KeptFloat v_x_all = g_sines[angle] * wide;
    float v_x = v_x_all * g_texture_scale;
    KeptFloat u_y_all = g_sines[angle] * tall;
    float u_y = u_y_all * g_texture_scale;
    IN_SIGHT(x1, y1, x2, y2);
    CellVertex corners[4];
    corners[0].colour.set(g_colour_scale, g_colour_scale, g_colour_scale);
    corners[1].colour.set(g_colour_scale, g_colour_scale, g_colour_scale);
    corners[2].colour.set(g_colour_scale, g_colour_scale, g_colour_scale);
    corners[3].colour.set(g_colour_scale, g_colour_scale, g_colour_scale);
    for (int i = x1; i < x2; i++) {
        for (int j = y1; j < y2; j++) {
            if (SEEN(i, j)) {
                int at = (j - g_drawn_top) * g_drawn_row_length - g_drawn_left + i;
                corner(&corners[0], at);
                corner(&corners[1], at + g_drawn_row_length);
                corner(&corners[2], at + 1);
                corner(&corners[3], at + g_drawn_row_length + 1);
                TURNED_UV(AS_IS, (double), (double));
                CELL(g_cell_tiles[j][i] & 0x8000, corners);
            }
        }
    }
    g_set_texture_repeat(1);
}

// The colour of a corner of the cells in sight, and an alpha
#define LIT(v, at) \
    v.colour.set(g_cell_lights.elements[at].red(), g_cell_lights.elements[at].green(), g_cell_lights.elements[at].blue());  \
    v.colour.parts[3] = alpha

extern "C" void opengl_draw_ground_rectangle(int x1, int y1, int x2, int y2, float x, float y,
                                             int angle,
                                             float left, float top, float right, float bottom,
                                             const Colour *color, int fogged)
{
    g_set_texture_repeat(0);
    float full = g_texture_scale;
    TURN(angle, left, top, right, bottom);
    IN_SIGHT(x1, y1, x2, y2);
    CellVertex corners[4];
    corners[0].colour = *color;
    corners[1].colour = *color;
    corners[2].colour = *color;
    corners[3].colour = *color;
    for (int i = x1; i < x2; i++) {
        for (int j = y1; j < y2; j++) {
            if (SEEN(i, j)) {
                int at = (j - g_drawn_top) * g_drawn_row_length - g_drawn_left + i;
                corner(&corners[0], at);
                corner(&corners[1], at + g_drawn_row_length);
                corner(&corners[2], at + 1);
                corner(&corners[3], at + g_drawn_row_length + 1);
                CLEAR_FOG(corners, fogged);
                TURNED_UV(MIRRORED, rounded, rounded);
                CELL_BY(SEND_FADED_CORNER, g_cell_tiles[j][i] & 0x8000, corners);
            }
        }
    }
    g_set_texture_repeat(1);
}

extern "C" void opengl_draw_lit_ground_rectangle(int x1, int y1, int x2, int y2, float x, float y,
                                                 int angle,
                                                 float left, float top, float right, float bottom,
                                                 float alpha, int fogged)
{
    g_set_texture_repeat(0);
    float full = g_texture_scale;
    TURN(angle, left, top, right, bottom);
    IN_SIGHT(x1, y1, x2, y2);
    for (int i = x1; i < x2; i++) {
        for (int j = y1; j < y2; j++) {
            if (SEEN(i, j)) {
                int at = (j - g_drawn_top) * g_drawn_row_length - g_drawn_left + i;
                CellVertex corners[4];
                corner(&corners[0], at);
                corner(&corners[1], at + g_drawn_row_length);
                corner(&corners[2], at + 1);
                corner(&corners[3], at + g_drawn_row_length + 1);
                CLEAR_FOG(corners, fogged);
                TURNED_UV(MIRRORED, (double), rounded);
                LIT(corners[0], at);
                LIT(corners[1], at + g_drawn_row_length);
                LIT(corners[2], at + 1);
                LIT(corners[3], at + g_drawn_row_length + 1);
                CELL_BY(SEND_FADED_CORNER, g_cell_tiles[j][i] & 0x8000, corners);
            }
        }
    }
    g_set_texture_repeat(1);
}

// Whether a point is in a triangle, its corners in the order that faces the
// viewer: under Glide, whose y goes the other way, the other order
static inline int is_in(float x, float y, float ax, float ay, float bx, float by, float cx,
                        float cy, int glide)
{
    float ab_x = rounded(bx - ax), ab_y = rounded(by - ay);
    float bc_x = rounded(cx - bx), bc_y = rounded(cy - by);
    float ca_x = rounded(ax - cx), ca_y = rounded(ay - cy);
    if (!glide)
        return bc_y * ab_x - ab_y * bc_x > 0.0f
            && ab_y * (ax - x) - (ay - y) * ab_x >= 0.0f
            && bc_y * (bx - x) - (by - y) * bc_x >= 0.0f
            && ca_y * (cx - x) - (cy - y) * ca_x >= 0.0f;
    return bc_y * ab_x - ab_y * bc_x < 0.0f
        && ab_y * (ax - x) - (ay - y) * ab_x <= 0.0f
        && bc_y * (bx - x) - (by - y) * bc_x <= 0.0f
        && ca_y * (cx - x) - (cy - y) * ca_x <= 0.0f;
}

extern "C" int is_nearer_cell_at(float x, float y, float *nearest, float x0, float y0, float z0,
                                 float x1, float y1, float z1, float x2, float y2, float z2,
                                 float x3, float y3, float z3, int glide)
{
    if (!g_finds_cell_under_mouse)
        return 0;
    double depth;
    if (is_in(x, y, x0, y0, x1, y1, x3, y3, glide))
        depth = z0 + z1;
    else if (is_in(x, y, x0, y0, x3, y3, x2, y2, glide))
        depth = z0 + z2;
    else
        return 0;
    depth += z3;
    if (*nearest >= 0.0f && *nearest <= depth)
        return 0;
    *nearest = (float)depth;
    return 1;
}
