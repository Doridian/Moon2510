// The terrain as it's drawn (src/terrain.h): its start and end, its
// settings, the lights put on the cells in sight.
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "player.h"
#include "stream.h"
#include "camera.h"
#include "cellmarks.h"
#include "liquid.h"
#include "terrain.h"
#include "port.h"
#include "../port/render/water.h"

// --- the cells' arrays -------------------------------------------------------

#define ARRAY_DELETE(type, deleting) \
    type *type::deleting(unsigned flags) \
    { \
        array_destruct(this); \
        if (flags & 1) \
            deallocate(this);   \
        return this; \
    }

ARRAY_DELETE(CellLightArray, deleting_destructor)
ARRAY_DELETE(WaterColourArray, deleting_destructor)
ARRAY_DELETE(CellLookArray, deleting_destructor)
ARRAY_DELETE(ShownCornerArray, deleting_destructor)
ARRAY_DELETE(WeatherCellArray, deleting_destructor)

void CellLookArray::set_size_called(int size, int step, int free)
{
    array_set_size_step(this, size, step, free);
}

// --- the lights --------------------------------------------------------------

#define LARGER(a, b) ((a) < (b) ? (b) : (a))
#define SMALLER(a, b) ((a) < (b) ? (a) : (b))

inline int magnitude(int a)
{
    return a < 0 ? -a : a;
}

// Roughly how far a cell is, in 1/256 of a tile; within one tile the same
// 256 is added as at its edge
inline int far_from(int dx, int dy)
{
    if (dx > 0x100) {
        if (dx > dy)
            return dy > 0x100 ? dy / 2 + dx + 0x40 : dy / 4 + dx + 0x80;
        return dx / 2 + dy + 0x40;
    }
    if (dy < 0x100)
        return dy > dx ? dy / 2 + dx / 4 + 0x100 : dy / 4 + dx / 2 + 0x100;
    return dx / 4 + dy + 0x80;
}

inline void light_ground(int x, int y, const LightColour *color, float bright, int before,
                         int after)
{
    int tile_x = x >> 8;
    int tile_y = y >> 8;
    int left = LARGER(tile_x - before, g_drawn_left);
    int top = LARGER(tile_y - before, g_drawn_top);
    tile_x += after;
    int right = SMALLER(tile_x, g_drawn_right);
    tile_y += after;
    int bottom = SMALLER(tile_y, g_drawn_bottom);
    for (int column = left; column < right; column++) {
        for (int row = top; row < bottom; row++) {
            int cell = (row - g_drawn_top) * g_drawn_row_length - g_drawn_left + column;
            int dx = magnitude(x - (column << 8));
            int dy = magnitude(y - (row << 8));
            float distance = far_from(dx, dy) * (1 / 256.0f);
            KeptFloat light = bright / (distance * distance + 1.0f);
            if (light < 0.05f)
                light = 0.0f;
            float blue = color->blue() * light;
            float green = color->green() * light;
            float red = color->red() * light;
            LightColour *at = &g_cell_looks.elements[cell].light;
            at->parts[0] = red > at->parts[0] ? red : at->parts[0];
            at->parts[1] = LARGER(at->parts[1], green);
            at->parts[2] = LARGER(at->parts[2], blue);
        }
    }
}

extern "C" void add_ground_light(int x, int y, const LightColour *color, float bright)
{
    light_ground(x, y, color, bright, 5, 7);
}

extern "C" void add_tunnel_light(int x, int y, const LightColour *color, float bright)
{
    light_ground(x, y, color, bright, 2, 3);
}

// The largest of the three distances, half the next and a quarter of the
// least
inline int far_from(int dx, int dy, int dz)
{
    if (dx > dz) {
        if (dx > dy)
            return dy > dz ? dz / 4 + dx + dy / 2 : dz / 2 + dx + dy / 4;
        return dz / 4 + dy + dx / 2;
    }
    if (dz > dy)
        return dy > dx ? dy / 2 + dz + dx / 4 : dy / 4 + dz + dx / 2;
    return dz / 2 + dy + dx / 4;
}

extern "C" void add_light_from_height(int x, int y, int z, float red, float green, float blue)
{
    int tile_x = x >> 8;
    int tile_y = y >> 8;
    int left = LARGER(tile_x - 5, g_drawn_left);
    int top = LARGER(tile_y - 5, g_drawn_top);
    tile_x += 7;
    int right = SMALLER(tile_x, g_drawn_right);
    tile_y += 7;
    int bottom = SMALLER(tile_y, g_drawn_bottom);
    for (int column = left; column < right; column++) {
        for (int row = top; row < bottom; row++) {
            int cell = (row - g_drawn_top) * g_drawn_row_length - g_drawn_left + column;
            int dx = magnitude(x - (column << 8));
            int dy = magnitude(y - (row << 8));
            int water = g_water_height[row][column] & 0x1fff;
            int ground = g_ground_height[row][column];
            int dz = magnitude(z - LARGER(ground, water));
            float distance = far_from(dx, dy, dz) * (1 / 256.0f);
            KeptFloat light = 1.0f / (distance * distance + 1.0f);
            if (light < 0.05f)
                light = 0.0f;
            float b = light * blue;
            float g = light * green;
            float r = light * red;
            LightColour *at = &g_cell_looks.elements[cell].light;
            at->parts[0] = r > at->parts[0] ? r : at->parts[0];
            at->parts[1] = LARGER(at->parts[1], g);
            at->parts[2] = LARGER(at->parts[2], b);
        }
    }
}

inline void add_light(LightColour *at, KeptFloat part, float red, float green, float blue)
{
    at->parts[0] += part * red;
    at->parts[1] += part * green;
    at->parts[2] += part * blue;
}

// A cell at a time along the longer way, the light shared between the two
// the line passes between
extern "C" void add_light_line(int x1, int y1, int x2, int y2, float red, float green,
                               float blue)
{
    int dy = y2 - y1;
    int dx = x2 - x1;
    if (dy < 0)
        dy = -dy;
    if (dx < 0)
        dx = -dx;
    if (dy > dx) {
        if (y1 > y2) {
            int t = x1;
            x1 = x2;
            x2 = t;
            t = y1;
            y1 = y2;
            y2 = t;
        }
        float slope = (float)(x2 - x1) / (y2 - y1) * (1 / 256.0f);
        int last = SMALLER(y2 >> 8, g_drawn_bottom);
        float start = x1 * (1 / 256.0f);
        int first = LARGER(y1 >> 8, g_drawn_top);
        for (int row = first; row <= last; row++) {
            float x = ((row << 8) - y1) * slope + start;
            int column = (int)x;
            if (column >= g_drawn_left && column <= g_drawn_right) {
                int cell = (row - g_drawn_top) * g_drawn_row_length - g_drawn_left + column;
                KeptFloat part = x - column;
                add_light(&g_cell_looks.elements[cell].light, 1.0f - part, red, green, blue);
                if (column < g_drawn_right)
                    add_light(&g_cell_looks.elements[cell + 1].light, part, red, green, blue);
            }
        }
    } else if (x1 != x2) {
        if (x1 > x2) {
            int t = y1;
            y1 = y2;
            y2 = t;
            t = x1;
            x1 = x2;
            x2 = t;
        }
        float slope = (float)(y2 - y1) / (x2 - x1) * (1 / 256.0f);
        int last = SMALLER(x2 >> 8, g_drawn_right);
        float start = y1 * (1 / 256.0f);
        int first = LARGER(x1 >> 8, g_drawn_left);
        for (int column = first; column <= last; column++) {
            float y = ((column << 8) - x1) * slope + start;
            int row = (int)y;
            if (row >= g_drawn_top && row <= g_drawn_bottom) {
                int cell = (row - g_drawn_top) * g_drawn_row_length - g_drawn_left + column;
                KeptFloat part = y - row;
                add_light(&g_cell_looks.elements[cell].light, 1.0f - part, red, green, blue);
                if (row < g_drawn_bottom)
                    add_light(&g_cell_looks.elements[cell + g_drawn_row_length].light, part, red, green,
                              blue);
            }
        }
    }
}

extern "C" void light_at(int x, int y, LightColour *color)
{
    if (x > g_drawn_right)
        x = g_drawn_right;
    if (y > g_drawn_bottom)
        y = g_drawn_bottom;
    if (x < g_drawn_left)
        x = g_drawn_left;
    if (y < g_drawn_top)
        y = g_drawn_top;
    int cell = (y - g_drawn_top) * g_drawn_row_length - g_drawn_left + x;
    WORD water = g_water_height[y][x] & 0x1fff;
    if (g_ground_height[y][x] < water)
        *color = g_water_colours.elements[cell].colour;
    else
        *color = g_cell_lights.elements[cell];
    color->add(g_cell_looks.elements[cell].light);
}

// --- the start and the end ---------------------------------------------------

extern "C" float g_water_alpha;         // the alpha of the water's colour
extern "C" LightColour g_basic_colours[3];  // red, green, blue at first
extern "C" float DAT_00a41604[3];       // set here and read nowhere
extern "C" WaterColour g_rain_low_colour;  // two colours set_day_light sets and draw_falling_rain reads
extern "C" WaterColour g_rain_high_colour;

inline float color_largest() { return g_colour_scale; }

inline void set_color(LightColour *color, float red, float green, float blue)
{
    color->parts[0] = red;
    color->parts[1] = green;
    color->parts[2] = blue;
}

extern "C" int start_terrain()
{
    g_water_alpha = color_largest();
    g_drawn_bottom = g_drawn_top = g_drawn_right = g_drawn_left = -1;
    set_color(&g_basic_colours[0], 1.0f, 0.0f, 0.0f);
    set_color(&g_basic_colours[1], 0.0f, 1.0f, 0.0f);
    set_color(&g_basic_colours[2], 0.0f, 0.0f, 1.0f);
    DAT_00a41604[0] = 0.025f;
    DAT_00a41604[1] = 0.025f;
    DAT_00a41604[2] = -0.3f;
    set_color(&g_water_colour, 1.0f, 1.0f, 1.0f);
    set_color(&g_tunnel_ambient, 0.3f, 0.3f, 0.3f);
    g_rain_length = 4.0f;
    set_color(&g_rain_low_colour.colour, 0.5f, 0.5f, 0.5f);
    g_rain_low_colour.alpha = 1.0f;
    set_color(&g_rain_high_colour.colour, 0.0f, 0.0f, 0.0f);
    g_rain_high_colour.alpha = 0.0f;
    return 1;
}

extern "C" int end_terrain()
{
    g_drawn_bottom = g_drawn_top = g_drawn_right = g_drawn_left = -1;
    set_texture(g_tile_set_texture, g_null_texture_terrain);
    set_texture(g_water_texture, g_null_texture_terrain);
    set_texture(g_resource_texture, g_null_texture_terrain);
    set_texture(g_lava_texture, g_null_texture_terrain);
    set_texture(g_tunnel_wall_texture, g_null_texture_terrain);
    set_texture(DAT_00a41520, g_null_texture_terrain);
    set_texture(g_tunnel_floor_texture, g_null_texture_terrain);
    set_texture(g_tunnel_forbidden_texture, g_null_texture_terrain);
    set_texture(g_tunnel_allowed_texture, g_null_texture_terrain);
    set_texture(g_symbolic_texture, g_null_texture_terrain);
    set_texture(g_arrows_texture, g_null_texture_terrain);
    set_texture(g_terrains_texture, g_null_texture_terrain);
    return 1;
}

extern "C" void start_finding_tile_under_mouse()
{
    g_nearest_depth = 1000.0f;
    g_tile_under_mouse_layer = g_tile_under_mouse_y = g_tile_under_mouse_x = -1;
    g_finds_cell_under_mouse = 1;
}

extern "C" void stop_finding_tile_under_mouse()
{
    g_finds_cell_under_mouse = 0;
}

// --- the settings ------------------------------------------------------------

inline void unload_textures()
{
    for (int i = 0; i < g_texture_table.count; i++)
        g_texture_table.elements[i]->forget_uploads();
}

extern "C" void switch_graph_on(int setting)
{
    switch (setting) {
    case GRAPH_RAIN:
        g_draws_rain = 1;
        break;
    case GRAPH_SNOW:
        g_draws_snow = 1;
        g_graph_mesh_snow = 1;
        break;
    case GRAPH_TERRAIN:
        g_draws_terrain = 1;
        break;
    case GRAPH_TUNNELS:
        g_draws_tunnels = 1;
        break;
    case GRAPH_CEILING:
        g_draws_tunnel_ceiling = 1;
        break;
    case GRAPH_WALL:
        g_draws_tunnel_walls = 1;
        break;
    case GRAPH_WALL_TRANSPARENT:
        g_tunnel_walls_transparent = 1;
        break;
    case GRAPH_FOG:
        g_draws_fog = 1;
        break;
    case GRAPH_SHADOWS:
        g_draws_shadows = 1;
        break;
    case GRAPH_WEB:
        g_draws_web = 1;
        break;
    case GRAPH_RESOURCES:
        g_draws_resources = 1;
        break;
    case GRAPH_MIPMAP_LEVEL:
        if (g_mip_map_level != 1)
            unload_textures();
        g_mip_map_level = 1;
        break;
    }
}

extern "C" int graph_setting(int setting)
{
    switch (setting) {
    case GRAPH_RAIN:
        return g_draws_rain;
    case GRAPH_SNOW:
        return g_draws_snow;
    case GRAPH_TERRAIN:
        return g_draws_terrain;
    case GRAPH_TUNNELS:
        return g_draws_tunnels;
    case GRAPH_CEILING:
        return g_draws_tunnel_ceiling;
    case GRAPH_WALL:
        return g_draws_tunnel_walls;
    case GRAPH_WALL_TRANSPARENT:
        return g_tunnel_walls_transparent;
    case GRAPH_FOG:
        return g_draws_fog;
    case GRAPH_SHADOWS:
        return g_draws_shadows;
    case GRAPH_WEB:
        return g_draws_web;
    case GRAPH_RESOURCES:
        return g_draws_resources;
    case GRAPH_MIPMAP_LEVEL:
        return g_mip_map_level;
    }
    return 0;
}

extern "C" void switch_graph_off(int setting)
{
    switch (setting) {
    case GRAPH_RAIN:
        g_draws_rain = 0;
        break;
    case GRAPH_SNOW:
        g_draws_snow = 0;
        g_graph_mesh_snow = 0;
        break;
    case GRAPH_TERRAIN:
        g_draws_terrain = 0;
        break;
    case GRAPH_TUNNELS:
        g_draws_tunnels = 0;
        break;
    case GRAPH_CEILING:
        g_draws_tunnel_ceiling = 0;
        break;
    case GRAPH_WALL:
        g_draws_tunnel_walls = 0;
        break;
    case GRAPH_WALL_TRANSPARENT:
        g_tunnel_walls_transparent = 0;
        break;
    case GRAPH_FOG:
        g_draws_fog = 0;
        break;
    case GRAPH_SHADOWS:
        g_draws_shadows = 0;
        break;
    case GRAPH_WEB:
        g_draws_web = 0;
        break;
    case GRAPH_RESOURCES:
        g_draws_resources = 0;
        break;
    case GRAPH_MIPMAP_LEVEL:
        if (g_mip_map_level)
            unload_textures();
        g_mip_map_level = 0;
        break;
    }
}

inline int fog_of_war()
{
    return g_fog_mode == 2 && g_fog_mode_2_as_1 ? 1 : g_fog_mode;
}

extern "C" int shown_fog_mode()
{
    if (fog_of_war() == 2 && view_layer())
        return 1;
    return fog_of_war();
}

// Graph.Tunnels.Test: every fourth column of the tunnels' map, from the
// third to the 127th, the rows from 2 to 127, made 0x41
extern "C" BYTE g_tunnel_tile_looks[256][256];
extern "C" int graph_tunnels_test_command()
{
    for (int x = 3; x < 128; x += 4)
        for (int y = 2; y < 128; y++)
            g_tunnel_tile_looks[y][x] = 0x41;
    return 1;
}

// --- the ground --------------------------------------------------------------

// The ground's normals after a change to its heights in a rectangle (its
// edges, and one more each way), as 1 over their length; the level's own
// edges are left dark (0). With skip, nothing. Always 1.
int Level::find_ground_normal_scales(const RECT *edges, int skip)
{
    if (skip)
        return 1;
    int left = edges->left + 1, right = edges->right - 1;
    int top = edges->top + 1, bottom = edges->bottom - 1;
    if (left < this->edges.left + 1)
        left = this->edges.left + 1;
    if (right >= this->edges.right - 1)
        right = this->edges.right - 1;
    if (top < this->edges.top + 1)
        top = this->edges.top + 1;
    if (bottom >= this->edges.bottom - 1)
        bottom = this->edges.bottom - 1;
    int x, y;
    if (this->edges.left + 1 == left) {
        for (y = top; y <= bottom; y++)
            g_ground_normal_scales[y][left] = 0.0f;
        left++;
    }
    if (this->edges.right - 1 == right) {
        for (y = top; y <= bottom; y++)
            g_ground_normal_scales[y][right] = 0.0f;
        right--;
    }
    if (this->edges.top + 1 == top) {
        for (x = left; x <= right; x++)
            g_ground_normal_scales[top][x] = 0.0f;
        top++;
    }
    if (this->edges.bottom - 1 == bottom) {
        for (x = left; x <= right; x++)
            g_ground_normal_scales[bottom][x] = 0.0f;
        bottom--;
    }
    for (x = left; x < right; x++) {
        for (y = top; y < bottom; y++) {
            float east = g_ground_height[y][x + 1], west = g_ground_height[y][x - 1];
            float south = g_ground_height[y + 1][x], north = g_ground_height[y - 1][x];
            float across = east - west;
            float down = south - north;
            g_ground_normal_scales[y][x] = 1.0f / (float)sqrt(across * across + down * down + 65536.0f);
        }
    }
    return 1;
}

inline float turn(const ScreenPosition &a, const ScreenPosition &b)
{
    return a.parts[1] * b.parts[0] - b.parts[1] * a.parts[0];
}

extern "C" int is_in_triangle(const ScreenPosition *a, const ScreenPosition *b,
                              const ScreenPosition *c, const ScreenPosition *point, int front)
{
    ScreenPosition ab = *b;
    ab.take(*a);
    ScreenPosition bc = *c;
    bc.take(*b);
    ScreenPosition ca = *a;
    ca.take(*c);
    float way = turn(bc, ab);
    if (!front) {
        if (way > 0.0f) {
            ScreenPosition from = *a;
            from.take(*point);
            if (turn(ab, from) < 0.0f)
                return 0;
            from = *b;
            from.take(*point);
            if (turn(bc, from) < 0.0f)
                return 0;
            from = *c;
            from.take(*point);
            if (turn(ca, from) < 0.0f)
                return 0;
            return 1;
        }
    } else if (way < 0.0f) {
        ScreenPosition from = *a;
        from.take(*point);
        if (turn(ab, from) > 0.0f)
            return 0;
        from = *b;
        from.take(*point);
        if (turn(bc, from) > 0.0f)
            return 0;
        from = *c;
        from.take(*point);
        if (turn(ca, from) > 0.0f)
            return 0;
        return 1;
    }
    return 0;
}

// --- the tunnels -------------------------------------------------------------

extern "C" const char *g_terrain_line;  // the line read last, from its first character
extern "C" char g_terrain_line_buffer[0x104];  // and all of it

// The next line that isn't a comment, its blanks before and controls after
// left out. Always 1.
extern "C" int read_terrain_line(Stream *stream)
{
    do {
        memset(g_terrain_line_buffer, 0, sizeof g_terrain_line_buffer);
        stream->read_line(g_terrain_line_buffer, sizeof g_terrain_line_buffer, '\n');
        for (g_terrain_line = g_terrain_line_buffer; *g_terrain_line == ' ' || *g_terrain_line == '\t';
             g_terrain_line++)
            ;
        for (int i = strlen(g_terrain_line_buffer); i && g_terrain_line_buffer[i - 1] < ' '
             && g_terrain_line_buffer[i - 1] > 0; i--)
            g_terrain_line_buffer[i - 1] = 0;
    } while (g_terrain_line[0] == '/' && g_terrain_line[1] == '/');
    return 1;
}

// The kinds of tunnel cells: each a Tunnel with its number and, in braces,
// its Points and up to two lights. A point it doesn't give is the one
// before it, the first 0, 0, 0; a kind the file doesn't have, the one before that. 0 if the
// file can't be read.
extern "C" int LoadTunnelsAtd()
{
    IndexedFile file;
    file.construct_called();
    file.open("Terrains\\Tunnels.atd", 1);
    if (!read_terrain_line(&file) || _stricmp(g_terrain_line, "Tunnels"))
        goto failed;
    if (!read_terrain_line(&file) || _stricmp(g_terrain_line, "{"))
        goto failed;
    {
        unsigned __int64 given = 0;
        while (read_terrain_line(&file)) {
            if (!_stricmp(g_terrain_line, "}")) {
                for (int i = 0; i < 64; i++)
                    if (!(((unsigned __int64)1 << i) & given) && i)
                        g_tunnel_looks[i] = g_tunnel_looks[i - 1];
                file.destruct_called();
                return 1;
            }
            if (_strnicmp(g_terrain_line, "Tunnel", 6))
                continue;
            int kind = atoi(g_terrain_line + 6);
            given |= (unsigned __int64)1 << kind;
            if (!read_terrain_line(&file) || _stricmp(g_terrain_line, "{"))
                goto failed;
            int points = 0;
            g_tunnel_looks[kind].lights[0].is_there = 0;
            g_tunnel_looks[kind].lights[1].is_there = 0;
            for (;;) {
                if (!read_terrain_line(&file))
                    goto failed;
                if (!_strnicmp(g_terrain_line, "Point", 5)) {
                    int i;
                    float x, y, z, c, bright;
                    sscanf(g_terrain_line + 5, "%d,%f,%f,%f,%f,%f", &i, &x, &y, &z, &c, &bright);
                    g_tunnel_looks[kind].points[i].position[0] = x;
                    g_tunnel_looks[kind].points[i].position[1] = y;
                    g_tunnel_looks[kind].points[i].position[2] = z;
                    g_tunnel_looks[kind].points[i].brightness = c;
                    g_tunnel_looks[kind].points[i].scaled_brightness = bright * g_colour_scale;
                    points |= 1 << i;
                } else if (!_strnicmp(g_terrain_line, "Light1", 6)) {
                    float x, y, red, green, blue;
                    sscanf(g_terrain_line + 7, "%f,%f,%f,%f,%f", &x, &y, &red, &green,
                           &blue);
                    g_tunnel_looks[kind].lights[0].is_there = 1;
                    g_tunnel_looks[kind].lights[0].place[0] = x;
                    g_tunnel_looks[kind].lights[0].place[1] = y;
                    set_color(&g_tunnel_looks[kind].lights[0].colour, red, green, blue);
                } else if (!_strnicmp(g_terrain_line, "Light2", 6)) {
                    float x, y, red, green, blue;
                    sscanf(g_terrain_line + 7, "%f,%f,%f,%f,%f", &x, &y, &red, &green,
                           &blue);
                    g_tunnel_looks[kind].lights[1].is_there = 1;
                    g_tunnel_looks[kind].lights[1].place[0] = x;
                    g_tunnel_looks[kind].lights[1].place[1] = y;
                    set_color(&g_tunnel_looks[kind].lights[1].colour, red, green, blue);
                } else if (!_stricmp(g_terrain_line, "}")) {
                    break;
                }
            }
            for (int i = 0; i < 6; i++) {
                if (points & 1 << i)
                    continue;
                if (i == 0) {
                    g_tunnel_looks[kind].points[0].position[0] = 0.0f;
                    g_tunnel_looks[kind].points[0].position[1] = 0.0f;
                    g_tunnel_looks[kind].points[0].position[2] = 0.0f;
                    g_tunnel_looks[kind].points[0].brightness = 1.0f;
                    g_tunnel_looks[kind].points[0].scaled_brightness = g_colour_scale * 0.5f;
                } else {
                    g_tunnel_looks[kind].points[i] = g_tunnel_looks[kind].points[i - 1];
                }
            }
        }
    }
failed:
    file.destruct_called();
    return 0;
}

// --- the cells in sight ------------------------------------------------------

extern "C" DrawnView g_current_view;    // the current view's, copied (src/camera.cpp)
extern "C" WORD g_tunnel_cells_to_look_at[0x10000];  // the cells to look at: y << 8 | x
extern "C" WORD g_surface_cells_to_look_at[0x10000];

// Whether a point the camera's put on the screen is there, or a little beyond
// its top and bottom
inline int on_screen(float x, float y)
{
    return x <= 1.0f && x >= -1.0f && (double)g_current_view.height_over_width + 0.05f >= y
        && -(double)g_current_view.height_over_width - 0.05f <= y;
}

// Whether the camera sees a point on the map; the farthest depth is kept
inline int in_sight(double x, double y, float z, float &farthest)
{
    float across = rounded(g_camera_record.screen_x_factors[0] * x + g_camera_record.screen_x_factors[1] * y);
    y = g_camera_record.row_factors[0] * x + g_camera_record.row_factors[1] * y;  // how far ahead
    float nearer = rounded((double)g_camera_record.depth_factors[0] * z + g_camera_record.depth_factors[1]
                           * y);
    double up = (double)g_camera_record.screen_y_factors[0] * z + g_camera_record.screen_y_factors[1] * y;
    float depth = rounded((double)g_camera_record.offset[2] - nearer);
    double scale = (double)g_camera_record.scale / depth;
    float screen_x = rounded(across * scale);
    float screen_y = rounded(up * scale);
    if (depth > farthest)
        farthest = depth;
    return on_screen(screen_x, screen_y);
}

// The same for a cell: only the depth stays unrounded, not how far up it is
inline int cell_in_sight(double x, double y, float z, float &farthest)
{
    float across = rounded(g_camera_record.screen_x_factors[0] * x + g_camera_record.screen_x_factors[1] * y);
    y = g_camera_record.row_factors[0] * x + g_camera_record.row_factors[1] * y;
    double nearer = (double)g_camera_record.depth_factors[0] * z + g_camera_record.depth_factors[1] * y;
    float up = rounded((double)g_camera_record.screen_y_factors[0] * z + g_camera_record.screen_y_factors[1]
                       * y);
    double depth = g_camera_record.offset[2] - nearer;
    double scale = g_camera_record.scale / depth;
    float screen_x = rounded(across * scale);
    float screen_y = rounded(up * scale);
    if (depth > farthest)
        farthest = (float)depth;
    return on_screen(screen_x, screen_y);
}

extern "C" int is_box_in_sight(float x, float y, float z, float around, float height)
{
    const CameraRecord &camera = g_camera_record;
    int beyond = 0xf;                   // the edges that all corners so far are beyond
    for (int corner = 0; corner < 8; corner++) {
        float dx = x + (corner & 1 ? around : -around) + camera.offset[0];
        float dy = y + (corner & 2 ? around : -around) + camera.offset[1];
        float up = z + (corner & 4 ? height : 0.0f);
        float ahead = camera.row_factors[0] * dx + camera.row_factors[1] * dy;
        float depth = camera.offset[2] - (camera.depth_factors[0] * up + camera.depth_factors[1] * ahead);
        float across = (camera.screen_x_factors[0] * dx + camera.screen_x_factors[1] * dy) * camera.scale;
        up = (camera.screen_y_factors[0] * up + camera.screen_y_factors[1] * ahead) * camera.scale;
        float edge = depth * g_current_view.height_over_width;
        beyond &= (across < -depth) | (across > depth) << 1 | (up < -edge) << 2 | (up > edge) << 3;
    }
    return !beyond;
}

inline void widen(int x, int y)
{
    if (x > g_last_seen_column)
        g_last_seen_column = x;
    if (x < g_first_seen_column)
        g_first_seen_column = x;
    if (y > g_last_seen_row)
        g_last_seen_row = y;
    if (y < g_first_seen_row)
        g_first_seen_row = y;
}

// The cells beside one that haven't been looked at. The original marks the
// cell itself each time, not the one beside it, so one can be put down
// twice; the second time it's looked at already.
inline WORD *beside(WORD *next, int x, int y)
{
    if (x > g_level_left && !(g_cell_marks[x - 1][y] & CELL_LOOKED_AT)) {
        *next++ = y << 8 | (x - 1);
        g_cell_marks[x][y] = CELL_LOOKED_AT;
        if (y > g_level_top && !(g_cell_marks[x - 1][y - 1] & CELL_LOOKED_AT)) {
            *next++ = (y - 1) << 8 | (x - 1);
            g_cell_marks[x][y] = CELL_LOOKED_AT;
        }
        if (y < g_level_bottom && !(g_cell_marks[x - 1][y + 1] & CELL_LOOKED_AT)) {
            *next++ = (y + 1) << 8 | (x - 1);
            g_cell_marks[x][y] = CELL_LOOKED_AT;
        }
    }
    if (x < g_level_right && !(g_cell_marks[x + 1][y] & CELL_LOOKED_AT)) {
        *next++ = y << 8 | (x + 1);
        g_cell_marks[x][y] = CELL_LOOKED_AT;
        if (y < g_level_bottom && !(g_cell_marks[x + 1][y + 1] & CELL_LOOKED_AT)) {
            *next++ = (y + 1) << 8 | (x + 1);
            g_cell_marks[x][y] = CELL_LOOKED_AT;
        }
        if (y > g_level_top && !(g_cell_marks[x + 1][y - 1] & CELL_LOOKED_AT)) {
            *next++ = (y - 1) << 8 | (x + 1);
            g_cell_marks[x][y] = CELL_LOOKED_AT;
        }
    }
    if (y > g_level_top && !(g_cell_marks[x][y - 1] & CELL_LOOKED_AT)) {
        g_cell_marks[x][y] = CELL_LOOKED_AT;
        *next++ = (y - 1) << 8 | x;
    }
    if (y < g_level_bottom && !(g_cell_marks[x][y + 1] & CELL_LOOKED_AT)) {
        g_cell_marks[x][y] = CELL_LOOKED_AT;
        *next++ = (y + 1) << 8 | x;
    }
    return next;
}

extern "C" int find_seen_surface(WORD x0, BYTE y0)
{
    float count = g_seen_height_count, sum = g_seen_height_sum, farthest = g_farthest_seen_depth;
    int seen = 0;
    WORD *next = g_surface_cells_to_look_at;
    *next++ = y0 << 8 | x0;
    do {
        next--;
        int x = *next & 0xff;
        int y = *next >> 8;
        if (g_cell_marks[x][y] & CELL_LOOKED_AT)
            continue;
        WORD ground = g_ground_height[y][x];
        float height = ground * (1 / 256.0f);
        count += 1.0f;
        sum += height;
        double map_x = (double)x + g_camera_record.offset[0];
        double map_y = (double)y + g_camera_record.offset[1];
        int visible = in_sight(map_x, map_y, height, farthest);
        WORD water = g_water_height[y][x] & 0x1fff;
        height = water * (1 / 256.0f);
        if (height > 0.0f) {
            count += 1.0f;
            sum += height;
            if (in_sight(rounded(map_x), rounded(map_y), height, farthest))
                visible = 1;
        }
        KeptFloat far_y = g_camera_record.look_at[1] - y;
        if (far_y < 0.0f)
            far_y = -far_y;
        KeptFloat far_x = g_camera_record.look_at[0] - x;
        if (far_x < 0.0f)
            far_x = -far_x;
        float distance = far_x < far_y ? far_x * 0.5f + far_y : far_y * 0.5f + far_x;
        if (distance > g_draw_distance + 3.0f || !visible)
            continue;
        widen(x, y);
        next = beside(next, x, y);
        if (ground < water)
            g_cell_marks[x][y] = ground + 0x100 >= water
                ? CELL_LOOKED_AT | CELL_SEEN | CELL_UNDER_WATER
                : CELL_LOOKED_AT | CELL_SEEN | CELL_UNDER_WATER | CELL_DEEP_UNDER_WATER;
        else
            g_cell_marks[x][y] = CELL_LOOKED_AT | CELL_SEEN;
        seen = 1;
    } while (next != g_surface_cells_to_look_at);
    g_farthest_seen_depth = farthest;
    g_seen_height_sum = sum;
    g_seen_height_count = count;
    return seen;
}

extern "C" int find_seen_tunnels(WORD x0, BYTE y0)
{
    int seen = 0;
    WORD *next = g_tunnel_cells_to_look_at;
    *next++ = y0 << 8 | x0;
    do {
        next--;
        int x = *next & 0xff;
        int y = *next >> 8;
        if (g_cell_marks[x][y] & CELL_LOOKED_AT)
            continue;
        g_seen_height_count += 1.0f;
        g_seen_height_sum += 8.0f;
        double map_x = (double)x + g_camera_record.offset[0];
        double map_y = (double)y + g_camera_record.offset[1];
        if (!cell_in_sight(map_x, map_y, 8.0f, g_farthest_seen_depth))
            continue;
        widen(x, y);
        next = beside(next, x, y);
        g_cell_marks[x][y] = CELL_LOOKED_AT | CELL_SEEN;
        seen = 1;
    } while (next != g_tunnel_cells_to_look_at);
    return seen;
}

extern "C" int g_has_terrain;           // there's a terrain
extern "C" float g_most_draw_distance;  // how far g_draw_distance can go,
extern "C" float g_least_view_distance;  // and what its least comes from (apply_options)
extern "C" int g_fog_is_smooth;         // Graph.Fog.Smooth
extern "C" int g_draws_cloud_shadows;   // Graph.Cloud.Shadows
extern "C" BYTE g_cell_darkness[GRID_WIDTH][GRID_WIDTH];  // the clouds' shadows, 255 half the sun
extern "C" Level *g_current_level;          // the current level
extern "C" float g_camera_point_x;      // the point the camera looks at
extern "C" float g_camera_point_y;

// The lights of the hour, beside the direction to the sun: its colour, the
// ambient light; and, for a ground under water, the colours it goes to
extern "C" LightColour g_sun_colour;
extern "C" LightColour g_ambient_light;
extern "C" LightColour g_underwater_sun_colour;
extern "C" LightColour g_underwater_ambient_colour;

// The cells near a node, for the renderer
extern "C" CellLookArray *g_near_cell_looks;
extern "C" int g_corners_in_row;        // how many in a row
extern "C" int g_shown_corners_left;    // left
extern "C" int g_shown_corners_top;     // top
extern "C" int g_shown_corners_right;   // right
extern "C" int g_shown_corners_bottom;  // bottom

// The fog of war's mode in the current view: 1 for 2 in the tunnels too
inline int view_fog_of_war()
{
    return g_fog_mode == 2 && (g_fog_mode_2_as_1 || view_layer()) ? 1 : g_fog_mode;
}

inline int cell_index(unsigned x, unsigned y)
{
    return (y - g_drawn_top) * g_drawn_row_length - g_drawn_left + x;
}

// How much of the fog of war a cell has for the player, 0 to 8: 4 for each
// of x and y. The fog's squares are 4 cells wide; near a side, a cell is
// darkened by the square beside too, and what's off the level is fogged.
inline int fogged(unsigned x, unsigned y, int layer, const PlayerPart *part)
{
    WORD player = part->player->player_bit;
#define FOGGED(x, y) ((g_unseen_cells[layer][(y) / 4][(x) / 4] & player) != 0)
    int west = x < (unsigned)g_level_left + 3 ? 1 : FOGGED(x - 4, y);
    int east = x > (unsigned)g_level_right - 4 ? 1 : FOGGED(x + 4, y);
    int north = y < (unsigned)g_level_top + 3 ? 1 : FOGGED(x, y - 4);
    int south = y > (unsigned)g_level_bottom - 4 ? 1 : FOGGED(x, y + 4);
    int here = FOGGED(x, y);
#undef FOGGED
    int dark = 0;
    switch (x & 3) {
    case 0:
        dark = here + west * 3;
        break;
    case 1:
    case 2:
        dark = here * 4;
        break;
    case 3:
        dark = here + east * 3;
        break;
    }
    switch (y & 3) {
    case 0:
        dark += here + north * 3;
        break;
    case 1:
    case 2:
        dark += here * 4;
        break;
    case 3:
        dark += here + south * 3;
        break;
    }
    return dark;
}

inline float &brightness(int cell)
{
    return g_cell_looks.elements[cell].brightness;
}

// A cell in shadow, and half of it on the ones beside it
inline void shade(unsigned x, unsigned y, int cell)
{
    g_shown_corners.elements[cell].sunlight = 0.0f;
    if (x > (unsigned)g_drawn_left)
        g_shown_corners.elements[cell - 1].sunlight -= 0.5f;
    if (x < (unsigned)g_drawn_right)
        g_shown_corners.elements[cell + 1].sunlight -= 0.5f;
    if (y > (unsigned)g_drawn_top)
        g_shown_corners.elements[cell - g_drawn_row_length].sunlight -= 0.5f;
    if (y < (unsigned)g_drawn_bottom)
        g_shown_corners.elements[cell + g_drawn_row_length].sunlight -= 0.5f;
}

inline int inside_level(int x, int y)
{
    return x >= g_level_left && x <= g_level_right && y >= g_level_top && y <= g_level_bottom;
}

inline void darken(int cell)
{
    g_cell_lights.elements[cell].parts[0] = 0.0f;
    g_cell_lights.elements[cell].parts[1] = 0.0f;
    g_cell_lights.elements[cell].parts[2] = 0.0f;
    g_cell_looks.elements[cell].brightness = 0.0f;
    g_cell_looks.elements[cell].light.parts[0] = 0.0f;
    g_cell_looks.elements[cell].light.parts[1] = 0.0f;
    g_cell_looks.elements[cell].light.parts[2] = 0.0f;
}

inline float clamp(const float &value, const float &least, const float &most)
{
    if (value < least)
        return least;
    if (value > most)
        return most;
    return value;
}

// Lava glows, on the cells beside it as well
static inline void add_glow(int cell, unsigned x, unsigned y)
{
    int row = cell - x;
    LightColour *&colors = g_cell_lights.elements;
    colors[cell].parts[0] += 0.3f;
    if (y > (unsigned)g_drawn_top)
        colors[row - g_drawn_row_length + x].parts[0] += 0.1f;
    if (y < (unsigned)g_drawn_bottom)
        colors[row + g_drawn_row_length + x].parts[0] += 0.1f;
    if (x > (unsigned)g_drawn_left) {
        colors[cell - 1].parts[0] += 0.1f;
        if (y > (unsigned)g_drawn_top)
            colors[row - g_drawn_row_length + x - 1].parts[0] += 0.1f;
        if (y < (unsigned)g_drawn_bottom)
            colors[row + g_drawn_row_length + x - 1].parts[0] += 0.1f;
    }
    if (x < (unsigned)g_drawn_right) {
        colors[cell + 1].parts[0] += 0.1f;
        if (y > (unsigned)g_drawn_top)
            colors[row - g_drawn_row_length + x + 1].parts[0] += 0.1f;
        if (y < (unsigned)g_drawn_bottom)
            colors[row + g_drawn_row_length + x + 1].parts[0] += 0.1f;
    }
}

extern "C" int prepare_seen_cells()
{
    if (!g_has_terrain)
        return 0;
    float least = g_least_view_distance * g_least_view_distance * g_least_view_distance * (1 / 65536.0f)
        + 5.0f;
    g_draw_distance = clamp(g_draw_distance, least, g_most_draw_distance);
    g_level_left = g_current_level->edges.left + 1;
    g_level_right = g_current_level->edges.right - 1;
    g_level_top = g_current_level->edges.top + 1;
    g_level_bottom = g_current_level->edges.bottom - 1;
    make_camera_matrix();
    g_first_seen_row = g_first_seen_column = 256;
    memset(g_cell_marks, 0, sizeof g_cell_marks);
    g_last_seen_row = g_last_seen_column = 0;
    g_farthest_seen_depth = 0.0f;
    g_seen_height_count = g_seen_height_sum = 0.0f;
    int at_x = (int)g_camera_point_x;
    int at_y = (int)g_camera_point_y;
    int found;
    if (view_layer())
        found = find_seen_tunnels(at_x, at_y) || find_seen_tunnels(at_x + 1, at_y)
        || find_seen_tunnels(at_x, at_y + 1)
            || find_seen_tunnels(at_x + 1, at_y + 1);
    else
        found = find_seen_surface(at_x, at_y) || find_seen_surface(at_x + 1, at_y)
        || find_seen_surface(at_x, at_y + 1)
            || find_seen_surface(at_x + 1, at_y + 1);
    if (found) {
        int left = g_level_left < g_first_seen_column - 1 ? g_first_seen_column - 1 : g_level_left;
        int right = g_last_seen_column + 1 < g_level_right ? g_last_seen_column + 1 : g_level_right;
        int top = g_level_top < g_first_seen_row - 1 ? g_first_seen_row - 1 : g_level_top;
        int bottom = g_last_seen_row + 1 < g_level_bottom ? g_last_seen_row + 1 : g_level_bottom;
        if (left != g_drawn_left || right != g_drawn_right || top != g_drawn_top
            || bottom != g_drawn_bottom) {
            g_drawn_left = left;
            g_drawn_right = right;
            g_drawn_top = top;
            g_drawn_bottom = bottom;
            g_drawn_row_length = right - left + 1;
            g_shown_corner_count = (unsigned)left <= (unsigned)right && (unsigned)top <= (unsigned)bottom
                ? (bottom - top + 1) * g_drawn_row_length : 0;
            g_cell_lights.set_size_called(g_shown_corner_count, -1, 1);
            g_water_colours.set_size_called(g_shown_corner_count, -1, 1);
            g_cell_looks.set_size_called(g_shown_corner_count, -1, 1);
            g_shown_corners.set_size_called(g_shown_corner_count, -1, 1);
            g_camera_record.inverse_far_depth = 1.0f / (g_farthest_seen_depth * 1.2f);
            g_seen_height_sum /= g_seen_height_count;
        }
    }
    make_camera_matrix();
    if (g_shown_corner_count == 0 || (unsigned)g_drawn_left >= (unsigned)g_drawn_right
        || (unsigned)g_drawn_top >= (unsigned)g_drawn_bottom)
        return 0;

    unsigned x, y;
    int i;
    for (i = 0; i < g_shown_corners.count; i++)
        g_shown_corners.elements[i].sunlight = 1.0f;
    if (g_draws_shadows) {
        // From each cell towards the sun, a cell at a time along the longer
        // way, until the ground is higher than the ray
        SunDirection sun = g_sun_vector;
        // At sunrise and sunset the sun's height is 0 and what's divided by it infinite:
        // the original takes the lower half of a conversion to 64 bits, which is 0, no step
        float scale = 32.0f / sun.direction[2];
        int far_x = (int)(__int64)(sun.direction[0] * scale);
        int far_y = (int)(__int64)(sun.direction[1] * scale);
        int rise_x = (int)(__int64)(sun.direction[2] / sun.direction[0] * 256.0f);
        int rise_y = (int)(__int64)(sun.direction[2] / sun.direction[1] * 256.0f);
        int step_x = 1, step_y = 1;
        if (far_x < 0) {
            step_x = -1;
            far_x = -far_x;
            rise_x = -rise_x;
        }
        if (far_y < 0) {
            far_y = -far_y;
            rise_y = -rise_y;
            step_y = -1;
        }
        if (far_x > far_y) {
            for (y = g_drawn_top; y <= (unsigned)g_drawn_bottom; y++) {
                for (x = g_drawn_left; x <= (unsigned)g_drawn_right; x++) {
                    int height = g_ground_height[y][x];
                    int cell = cell_index(x, y);
                    int ray_x = x, ray_y = y, error = 0, left = far_x;
                    while (left--) {
                        ray_x += step_x;
                        error += far_y;
                        if (error >= far_x) {
                            error -= far_x;
                            ray_y += step_y;
                        }
                        height += rise_x;
                        if (!inside_level(ray_x, ray_y))
                            break;
                        if (g_ground_height[ray_y][ray_x] > height) {
                            shade(x, y, cell);
                            break;
                        }
                    }
                }
            }
        } else {
            for (y = g_drawn_top; y <= (unsigned)g_drawn_bottom; y++) {
                for (x = g_drawn_left; x <= (unsigned)g_drawn_right; x++) {
                    int height = g_ground_height[y][x];
                    int cell = cell_index(x, y);
                    int ray_x = x, ray_y = y, error = 0, left = far_y;
                    while (left--) {
                        ray_y += step_y;
                        error += far_x;
                        if (error >= far_y) {
                            error -= far_y;
                            ray_x += step_x;
                        }
                        height += rise_y;
                        if (!inside_level(ray_x, ray_y))
                            break;
                        if (g_ground_height[ray_y][ray_x] > height) {
                            shade(x, y, cell);
                            break;
                        }
                    }
                }
            }
        }
        for (i = 0; i < g_shown_corners.count; i++)
            if (g_shown_corners.elements[i].sunlight < 0.0f)
                g_shown_corners.elements[i].sunlight = 0.0f;
    }

    float largest = g_colour_scale;
    PlayerPart *part = g_interface->get_part();
    unsigned left = g_drawn_left, right = g_drawn_right, top = g_drawn_top, bottom = g_drawn_bottom;
    int cell;
    if (fog_of_war() == 1 || fog_of_war() == 0 || view_layer()) {
        // The level's edge is black
        if (left == (unsigned)g_level_left) {
            cell = cell_index(left, top);
            for (y = top; y <= bottom; y++, cell += g_drawn_row_length)
                darken(cell);
            left++;
        }
        if (right == (unsigned)g_level_right) {
            cell = cell_index(right, top);
            for (y = top; y <= bottom; y++, cell += g_drawn_row_length)
                darken(cell);
            right--;
        }
        if (top == (unsigned)g_level_top) {
            cell = cell_index(left, top);
            for (x = left; x <= right; x++, cell++)
                darken(cell);
            top++;
        }
        if (bottom == (unsigned)g_level_bottom) {
            cell = cell_index(left, bottom);
            for (x = left; x <= right; x++, cell++)
                darken(cell);
            bottom--;
        }
    }

    // The original's own slip, not ours: it takes the sun's colour off the
    // ambient light's difference, and nothing off the sun's under water
    // (0x00615e6e)
    LightColour deep_ambient = g_underwater_ambient_colour, deep_sun = g_underwater_sun_colour;
    deep_ambient.parts[0] -= g_ambient_light.parts[0];
    double green = (double)deep_ambient.parts[1] - g_ambient_light.parts[1];
    deep_ambient.parts[2] -= g_ambient_light.parts[2];
    deep_ambient.parts[0] -= g_sun_colour.parts[0];
    deep_ambient.parts[1] = (float)(green - g_sun_colour.parts[1]);
    deep_ambient.parts[2] -= g_sun_colour.parts[2];
    // Each off its own, as the meshes under water are lit (LIGHT in src/meshproject.cpp)
    if (!original_look()) {
        deep_ambient = g_underwater_ambient_colour;
        for (int i = 0; i < 3; i++) {
            deep_ambient.parts[i] -= g_ambient_light.parts[i];
            deep_sun.parts[i] -= g_sun_colour.parts[i];
        }
    }
    int layer = view_layer() != 0;
    for (y = top; y <= bottom; y++) {
        cell = cell_index(left, y);
        for (x = left; x <= right; x++, cell++) {
            if (view_fog_of_war() == 1) {
                int dark = fogged(x, y, layer, part);
                float far_y = g_camera_point_y - y;
                if (far_y < 0.0f)
                    far_y = -far_y;
                float far_x = g_camera_point_x - x;
                if (far_x < 0.0f)
                    far_x = -far_x;
                float distance = far_x < far_y ? far_x * 0.5f + far_y : far_y * 0.5f + far_x;
                if (distance > g_draw_distance)
                    dark = 8;
                g_cell_looks.elements[cell].brightness = (8 - dark) * largest * 0.125f;
            } else {
                g_cell_looks.elements[cell].brightness = largest;
            }
            if (g_draws_cloud_shadows)
                g_shown_corners.elements[cell].sunlight = (510.0f - g_cell_darkness[(int)y >> 2][(int)x >> 2])
                    * g_shown_corners.elements[cell].sunlight * (float)(1 / 510.0f);
            g_cell_looks.elements[cell].light.parts[0] = 0.0f;
            g_cell_looks.elements[cell].light.parts[1] = 0.0f;
            g_cell_looks.elements[cell].light.parts[2] = 0.0f;
            float west = g_ground_height[y][x - 1], north = g_ground_height[y - 1][x];
            float south = y < (unsigned)g_level_bottom ? g_ground_height[y + 1][x] : north;
            float east = x < (unsigned)g_level_right ? g_ground_height[y][x + 1] : west;
            if (layer) {
                g_cell_lights.elements[cell] = g_ambient_light;
                continue;
            }
            float light = (g_sun_vector.direction[2] * 256.0f - ((east - west) * g_sun_vector.direction[0]
                           + (south - north) * g_sun_vector.direction[1]))
                * g_shown_corners.elements[cell].sunlight * g_ground_normal_scales[y][x];
            if (light > 1.0f)
                light = 1.0f;
            else if (light < 0.0f)
                light = 0.0f;
            WORD water = g_water_height[y][x] & 0x1fff;
            WORD ground = g_ground_height[y][x];
            LightColour *color = &g_cell_lights.elements[cell];
            if (ground < water) {
                float depth = (water - ground) * (1 / 256.0f);
                if (g_current_level->header.liquid == LAVA)
                    depth = 0.0f;
                color->parts[0] = (deep_sun.parts[0] * depth + g_sun_colour.red()) * light
                    + deep_ambient.parts[0] * depth + g_ambient_light.red();
                color->parts[1] = (deep_sun.parts[1] * depth + g_sun_colour.green()) * light
                    + deep_ambient.parts[1] * depth + g_ambient_light.green();
                color->parts[2] = (deep_sun.parts[2] * depth + g_sun_colour.blue()) * light
                    + deep_ambient.parts[2] * depth + g_ambient_light.blue();
                if (g_current_level->header.liquid == LAVA)
                    add_glow(cell, x, y);
            } else {
                color->parts[0] = g_sun_colour.red() * light + g_ambient_light.red();
                color->parts[1] = g_sun_colour.green() * light + g_ambient_light.green();
                color->parts[2] = g_sun_colour.blue() * light + g_ambient_light.blue();
            }
        }
    }

    if (view_fog_of_war() == 1 || view_fog_of_war() == 2) {
        // The fog of war's edges smoothed: a lit cell takes the average of the
        // nine around it
        for (int times = g_fog_is_smooth; times; times--) {
            for (y = top + 1; y < bottom; y++) {
                cell = cell_index(left + 1, y);
                for (x = left + 1; x < right; x++, cell++) {
                    if (brightness(cell) > 0.0f) {
                        float average = brightness(cell + g_drawn_row_length + 1);
                        average += brightness(cell + g_drawn_row_length - 1);
                        average += brightness(cell + g_drawn_row_length);
                        average += brightness(cell - g_drawn_row_length + 1);
                        average += brightness(cell - g_drawn_row_length - 1);
                        average += brightness(cell - g_drawn_row_length);
                        average += brightness(cell + 1);
                        average += brightness(cell - 1);
                        average += brightness(cell);
                        average *= (float)(1 / 9.0f);
                        if (average >= largest)
                            average = largest;
                        brightness(cell) = average;
                    }
                }
            }
        }
    }
    g_shown_corners_right = g_drawn_right;
    g_corners_in_row = g_drawn_right - g_drawn_left + 1;
    g_shown_corners_top = g_drawn_top;
    g_shown_corners_left = g_drawn_left;
    g_shown_corners_bottom = g_drawn_bottom;
    g_near_cell_looks = &g_cell_looks;
    return 1;
}

// --- the ground drawn ---------------------------------------------------------

extern "C" BYTE g_mouse_buttons;        // the keys and buttons down, as the mouse's messages have
                                        // them: 8 (MK_CONTROL) shows the ground unlit, 0x20 its kinds
extern "C" int g_can_show_terrain_kinds;  // 0: the ground is always lit and its kinds aren't shown;
                                        // nothing of ours sets it
extern "C" int g_shows_terrain_kinds;   // the kinds of terrain shown
extern "C" int are_arrow_keys_down();   // the keys that show the arrows are down
extern "C" Matrix g_map_to_camera;      // from the map to the camera
extern "C" float g_tile_pixels;         // pixels to a tile at a depth of 1
extern "C" float g_screen_middle_x;     // the middle of the screen
extern "C" float g_screen_middle_y;

inline void set_fog_of_war(int mode)
{
    g_fog_mode = g_can_draw_two_textures() || mode != 2 ? mode : 1;
}

extern "C" void set_fog_mode(int mode)
{
    set_fog_of_war(mode);
}

extern "C" int load_terrain_textures(const char *tiles)
{
    set_texture(g_tile_set_texture, find_texture(tiles));
    memset(g_mark_pictures, 0, sizeof g_mark_pictures);
    g_has_terrain = 1;
    set_texture(g_water_texture, find_texture("Terrains\\Water.tex"));
    set_texture(g_lava_texture, find_texture("Terrains\\Lava.tex"));
    set_texture(g_tunnel_wall_texture, find_texture("Textures\\TunnelWall.tex"));
    set_texture(g_tunnel_floor_texture, find_texture("Textures\\TunnelFloor.tex"));
    set_texture(g_tunnel_forbidden_texture, find_texture("Textures\\TunnelForbidden.tex"));
    set_texture(g_tunnel_allowed_texture, find_texture("Textures\\TunnelAllowed.tex"));
    set_texture(g_symbolic_texture, find_texture("Textures\\Symbolic.tex"));
    set_fog_of_war(g_fog_mode);
    return 1;
}

inline int lit_alike(const CellLook *a, const CellLook *b)
{
    if (a->light.parts[0] == b->light.parts[0]
        && a->light.parts[1] == b->light.parts[1]
        && a->light.parts[2] == b->light.parts[2] && a->brightness == b->brightness)
        return 1;
    return 0;
}

extern "C" int are_lit_alike(const CellLook *a, const CellLook *b)
{
    return lit_alike(a, b);
}

extern "C" void project_point(ScreenPoint *point, float x, float y, float z)
{
    double up = (double)g_map_to_camera.rows[0][1] * x + (double)g_map_to_camera.rows[1][1] * y
        + (double)g_map_to_camera.rows[2][1] * z + g_map_to_camera.rows[3][1];
    z = rounded((double)g_map_to_camera.rows[0][2] * x + (double)g_map_to_camera.rows[1][2] * y
                + (double)g_map_to_camera.rows[2][2] * z + g_map_to_camera.rows[3][2]);     // the depth
    double scale = (double)g_tile_pixels / z;
    // The scale is rounded for x, not for y
    up = scale * up + g_screen_middle_y;
    point->parts[0] = (float)(((double)g_map_to_camera.rows[0][0] * x
                               + (double)g_map_to_camera.rows[1][0] * y
                               + g_map_to_camera.rows[3][0]) * rounded(scale) + g_screen_middle_x);
    point->parts[1] = (float)up;
    point->parts[2] = z;
}

// Which cells look like their neighbours
inline void find_alike()
{
    int i;
    for (i = 0; i < g_shown_corner_count - g_drawn_row_length - 1; i++) {
        CellLook *cells = g_cell_looks.elements;
        int below = g_drawn_row_length + i;
        cells[i].alike_sides = 0;
        if (lit_alike(&cells[i], &cells[i + 1])) {
            if (are_lit_alike(&cells[below], &cells[below + 1]))
                cells[i].alike_sides = are_lit_alike(&cells[i + 1], &cells[below]) ? 3 : 1;
        } else if (are_lit_alike(&cells[i], &cells[below])
                   && are_lit_alike(&cells[i + 1], &cells[below + 1])) {
            cells[i].alike_sides = 2;
        }
    }
    for (i = g_shown_corner_count - g_drawn_row_length; i < g_shown_corner_count; i++)
        g_cell_looks.elements[i].alike_sides = 2;
    for (i = g_drawn_row_length - 1; i < g_shown_corner_count; i += g_drawn_row_length)
        g_cell_looks.elements[i].alike_sides = 1;
    g_cell_looks.elements[g_shown_corner_count - 1].alike_sides = 3;
}

extern "C" void draw_ground()
{
    if (!g_has_terrain)
        return;
    if (!g_draws_terrain) {
        // The water, drawn next, goes by them
        find_alike();
        return;
    }
    if (g_drawn_top == -1)
        return;
    int lit = !(g_mouse_buttons & 8);
    int arrows = are_arrow_keys_down() || g_draws_web;
    int kinds = (g_mouse_buttons & 0x20) || g_shows_terrain_kinds;
    if (!g_can_show_terrain_kinds) {
        lit = 1;
        kinds = 0;
    }
    int resources = g_draws_resources;
    if (arrows && !g_arrows_texture)
        set_texture(g_arrows_texture, find_texture("Textures\\Arrows.tex"));
    if (kinds && !g_terrains_texture)
        set_texture(g_terrains_texture, find_texture("Textures\\Terrains.tex"));
    if (resources && !g_resource_texture)
        set_texture(g_resource_texture, find_texture("Textures\\resource.tex"));
    g_draw_terrain(lit, arrows, kinds, resources);
}

// --- the fog -------------------------------------------------------------------

extern "C" float g_fog_factor;          // a cell's fog: this, times its distance to the power of
extern "C" float g_fog_power;           // this, plus
extern "C" float g_fog_offset;          // this (set_day_light)

inline KeptFloat without_sign(KeptFloat a)
{
    return a < 0.0f ? -a : a;
}

// How far a cell is from where the camera looks, along the ground: the
// longer way and half the other
inline KeptFloat far_along(KeptFloat dx, KeptFloat dy)
{
    dy = without_sign(dy);
    dx = without_sign(dx);
    return dx < dy ? dx * 0.5f + dy : dy * 0.5f + dx;
}

// Each cell's fog, 255 for none and 0 for nothing but fog, and its distance
// from the camera. Where the fog of war's mode is 2
// it goes into this fog too, and is smoothed. What's drawn is brought closer
// if no cell is as far.
extern "C" void find_cell_fog()
{
    float camera_x, camera_y, camera_z;
    camera_place(&camera_x, &camera_y, &camera_z);
    float at_x = g_camera_point_x, at_y = g_camera_point_y;
    int fog = g_draws_fog;
    if (view_fog_of_war() == 1)
        fog = 0;
    float farthest = 0.0f;
    unsigned x, y;
    int cell = 0;
    for (y = g_drawn_top; y <= (unsigned)g_drawn_bottom; y++) {
        for (x = g_drawn_left; x <= (unsigned)g_drawn_right; x++, cell++) {
            int height = g_ground_height[y][x], water = g_water_height[y][x] & 0x1fff;
            if (water > height)
                height = water;
            // The longest of the three ways, half the next and a quarter of
            // the last
            KeptFloat dz = without_sign(camera_z - height * (1 / 256.0f));
            KeptFloat dy = without_sign(camera_y - (float)y);
            KeptFloat dx = without_sign(camera_x - (float)x);
            float distance;
            if (dx > dz) {
                if (dx > dy) {
                    if (dy > dz)
                        distance = dz * 0.25f + dy * 0.5f + dx;
                    else
                        distance = dz * 0.5f + dy * 0.25f + dx;
                } else {
                    distance = dz * 0.25f + dx * 0.5f + dy;
                }
            } else if (dz > dy) {
                if (dy > dx)
                    distance = dy * 0.5f + dx * 0.25f + dz;
                else
                    distance = dy * 0.25f + dx * 0.5f + dz;
            } else {
                distance = dz * 0.5f + dx * 0.25f + dy;
            }
            KeptFloat along = far_along(at_x - (float)x, at_y - (float)y);
            g_cell_looks.elements[cell].distance = distance;
            if (along > farthest)
                farthest = along;
            if (!fog) {
                g_cell_looks.elements[cell].fog = 255.0f;
            } else {
                if (distance < 0.0f)
                    distance = 0.0f;
                double thick = pow(distance, g_fog_power) * g_fog_factor + g_fog_offset;
                if (thick > 255.0f)
                    thick = 255.0f;
                else if (thick < 0.0f)
                    thick = 0.0f;
                g_cell_looks.elements[cell].fog = (float)(255.0f - thick);
                if (along > g_draw_distance)
                    g_cell_looks.elements[cell].fog = 0.0f;
            }
        }
    }
    if (view_fog_of_war() == 2) {
        PlayerPart *part = g_interface->get_part();
        for (y = g_drawn_top; y <= (unsigned)g_drawn_bottom; y++) {
            cell = (y - g_drawn_top) * g_drawn_row_length;
            for (x = g_drawn_left; x <= (unsigned)g_drawn_right; x++, cell++) {
                float seen = (8 - fogged(x, y, 0, part)) * 32.0f;
                float &here = g_cell_looks.elements[cell].fog;
                here = here > seen ? seen : here;
            }
        }
        cell = 0;
        for (y = g_drawn_top; y <= (unsigned)g_drawn_bottom; y++)
            for (x = g_drawn_left; x <= (unsigned)g_drawn_right; x++, cell++)
                if (far_along(at_x - (float)x, at_y - (float)y) > g_draw_distance)
                    g_cell_looks.elements[cell].fog = 0.0f;
        // Smoothed as the brightness is in prepare_seen_cells
#define FOG(cell) g_cell_looks.elements[cell].fog
        for (int times = g_fog_is_smooth; times; times--) {
            for (y = g_drawn_top + 1; y < (unsigned)g_drawn_bottom; y++) {
                cell = (y - g_drawn_top) * g_drawn_row_length + 1;
                for (x = g_drawn_left + 1; x < (unsigned)g_drawn_right; x++, cell++) {
                    if (FOG(cell) > 0.0f) {
                        float average = FOG(cell + 1);
                        average += FOG(cell - 1);
                        average += FOG(cell + g_drawn_row_length + 1);
                        average += FOG(cell + g_drawn_row_length);
                        average += FOG(cell + g_drawn_row_length - 1);
                        average += FOG(cell - g_drawn_row_length + 1);
                        average += FOG(cell - g_drawn_row_length);
                        average += FOG(cell - g_drawn_row_length - 1);
                        average += FOG(cell);
                        average *= (float)(1 / 9.0f);
                        FOG(cell) = average;
                    }
                }
            }
        }
#undef FOG
    }
    if (farthest + 3.0f < g_draw_distance)
        g_draw_distance = farthest + 3.0f;
}

// --- the heights to stand on ---------------------------------------------------

extern "C" int g_shows_reached_heights;  // they're shown
extern "C" WORD g_heights_reached[2][256][256];  // by layer: where they aren't the ground's, something
                                            // stands there
extern "C" float g_mouse_screen_x;      // the mouse, on the screen
extern "C" float g_mouse_screen_y;

inline float least(float a, float b)
{
    return a < b ? a : b;
}

inline float most(float a, float b)
{
    return a < b ? b : a;
}

// As project_point, but the terms are added from z to x: a statement each, or VC6
// adds them in its own order, and the last bit differs. The height on the
// screen, the depth and the scale are rounded too, or only the first (exact).
inline void project(ScreenPoint &point, float x, float y, float z, int exact = 0)
{
    double sum = (double)g_map_to_camera.rows[2][1] * z;
    sum += (double)g_map_to_camera.rows[1][1] * y;
    sum += (double)g_map_to_camera.rows[0][1] * x;
    sum += g_map_to_camera.rows[3][1];
    float up = rounded(sum);
    sum = (double)g_map_to_camera.rows[2][2] * z;
    sum += (double)g_map_to_camera.rows[1][2] * y;
    sum += (double)g_map_to_camera.rows[0][2] * x;
    sum += g_map_to_camera.rows[3][2];
    double depth = exact ? sum : rounded(sum);
    double scale = exact ? g_tile_pixels / depth : rounded(g_tile_pixels / depth);
    sum = (double)g_map_to_camera.rows[1][0] * y;
    sum += (double)g_map_to_camera.rows[0][0] * x;
    sum += g_map_to_camera.rows[3][0];
    point.parts[0] = (float)(sum * scale + g_screen_middle_x);
    point.parts[1] = (float)(scale * up + g_screen_middle_y);
    point.parts[2] = (float)depth;
}

// Where the water is above the ground, its point there goes where this one is
inline void put_water(int cell, unsigned x, unsigned y, const ScreenPoint &point)
{
    if (g_ground_height[y][x] < (g_water_height[y][x] & 0x1fff)) {
        g_shown_corners.elements[cell].screen_point = point;
    }
}

// The cell under the mouse, if it's the nearest so far
inline void look(const ScreenPoint &a, const ScreenPoint &b, const ScreenPoint &c,
                 const ScreenPoint &d, unsigned x, unsigned y, int layer = 0)
{
    if (!g_finds_cell_under_mouse)
        return;
    const ScreenPosition mouse = { { g_mouse_screen_x, g_mouse_screen_y } };
    const ScreenPosition left_top = { { a.parts[0], a.parts[1] } };
    const ScreenPosition left_bottom = { { b.parts[0], b.parts[1] } };
    const ScreenPosition right_top = { { c.parts[0], c.parts[1] } };
    const ScreenPosition right_bottom = { { d.parts[0], d.parts[1] } };
    float depth;
    if (is_in_triangle(&left_top, &left_bottom, &right_bottom, &mouse, g_is_glide)) {
        depth = a.parts[2];
        depth += b.parts[2];
        depth += d.parts[2];
    } else if (is_in_triangle(&left_top, &right_bottom, &right_top, &mouse, g_is_glide)) {
        depth = a.parts[2];
        depth += c.parts[2];
        depth += d.parts[2];
    } else {
        return;
    }
    if (g_nearest_depth < 0.0f || g_nearest_depth > depth) {
        g_nearest_depth = depth;
        g_tile_under_mouse_layer = layer;
        g_tile_under_mouse_x = x;
        g_tile_under_mouse_y = y;
    }
}

// The cells whose height to stand on isn't the ground's, each a flat square
// that high, half see-through: blue, or red two tiles above the ground where
// it's lower
extern "C" void draw_reached_heights()
{
    if (!g_has_terrain || !g_shows_reached_heights || g_drawn_top == -1)
        return;
    g_set_textured(0);
    g_blend_alpha();
    int layer = view_layer() != 0;
#define GROUND(x, y) (layer ? 0x800 : g_ground_height[y][x])
    for (unsigned y = g_drawn_top; y < (unsigned)g_drawn_bottom; y++) {
        for (unsigned x = g_drawn_left; x < (unsigned)g_drawn_right; x++) {
            if (!((g_cell_marks[x + 1][y + 1] | g_cell_marks[x][y + 1] | g_cell_marks[x + 1][y]
                   | g_cell_marks[x][y]) & (CELL_SEEN | CELL_UNDER_WATER)))
                continue;
            int height = g_heights_reached[layer][y][x];
            if (height == GROUND(x, y))
                continue;
            Colour color = { { 0.0f, 0.0f, g_colour_scale, 128.0f } };
            if (height < GROUND(x, y)) {
                color.set(g_colour_scale, 0.0f, 0.0f);
                height = GROUND(x, y) + 0x200;
            }
            float z = height * (1 / 256.0f);
            int at = cell_index(x, y);
            int below = cell_index(x, y + 1);
            ScreenPoint a, b, c, d;
            project(a, (float)x, (float)y, z);
            put_water(at, x, y, a);
            project(b, (float)x, (float)(y + 1), z, 1);
            put_water(below, x, y + 1, b);
            project(c, (float)(x + 1), (float)y, z);
            put_water(at + 1, x + 1, y, c);
            project(d, (float)(x + 1), (float)(y + 1), z);
            put_water(below + 1, x + 1, y + 1, d);
            float right = most(most(a.parts[0], b.parts[0]), most(c.parts[0], d.parts[0]));
            float left = least(least(a.parts[0], b.parts[0]), least(c.parts[0], d.parts[0]));
            float bottom = most(most(a.parts[1], b.parts[1]), most(c.parts[1], d.parts[1]));
            float top = least(least(a.parts[1], b.parts[1]), least(c.parts[1], d.parts[1]));
            if (left < g_mouse_screen_x && g_mouse_screen_x < right && top < g_mouse_screen_y
                && g_mouse_screen_y < bottom)
                look(a, b, c, d, x, y);
            const CellLook *cells = g_cell_looks.elements;
            g_draw_coloured_triangle(&b, &color, 0.0f, 0.0f, cells[below].fog, &d, &color, 0.0f, 0.0f,
                                     cells[below + 1].fog, &c, &color, 0.0f, 0.0f, cells[at + 1].fog);
            cells = g_cell_looks.elements;
            g_draw_coloured_triangle(&b, &color, 0.0f, 0.0f, cells[below].fog, &c, &color, 0.0f, 0.0f,
                                     cells[at + 1].fog, &a, &color, 0.0f, 0.0f, cells[at].fog);
        }
    }
#undef GROUND
    g_blend_off();
}

// --- the water and the lava -----------------------------------------------------------------

extern "C" CellLightArray g_lava_lights;    // the lava's colour at each cell
extern "C" BYTE g_random_bytes[256];        // random numbers
extern "C" unsigned g_world_tick;           // the tick

// Whether a unit gets from a cell one of the ways, by the bits the cells
// keep: up, right, down, left, then up left, up right, down right, down
// left. A way back is the other cell's. In the tunnels, four bits on.
inline int way_open(int x, int y, int way, int layer)
{
    int at_x = x;
    if (way == 1 || way == 6)
        at_x++;
    if (way == 7)
        at_x--;
    if (way == 7 || way == 2 || way == 6)
        y++;
    return (g_tiles[y][at_x] & 1 << (way % 2 + 4 + layer * 4 + way / 4 * 2)) != 0;
}

// Where in a square texture a corner is, as the texture's turned eighths of
// a turn on: a few dots from its edge
struct TurnedTextureCorners {
    inline TurnedTextureCorners(float low, float high)
    {
#define PUT(at, a, b, c, d, e, f, g, h)                                         \
    at[0] = a, at[1] = b, at[2] = c, at[3] = d, at[4] = e, at[5] = f, at[6] = g, at[7] = h
        PUT(left_top_u, low, low, high, high, low, high, high, low);
        PUT(left_bottom_u, low, high, high, low, low, low, high, high);
        PUT(left_bottom_v, high, high, low, low, low, high, high, low);
        PUT(right_top_u, high, low, low, high, high, high, low, low);
        PUT(right_top_v, low, low, high, high, high, low, low, high);
        PUT(right_bottom_u, high, high, low, low, high, low, low, high);
        PUT(right_bottom_v, high, low, low, high, low, low, high, high);
        PUT(left_top_v, low, high, high, low, high, high, low, low);
#undef PUT
    }

    float left_top_u[8];
    float right_bottom_u[8];
    float left_top_v[8];
    float right_bottom_v[8];
    float left_bottom_u[8];
    float right_top_u[8];
    float right_top_v[8];
    float left_bottom_v[8];
};

// A cell's brightness as a colour
inline void take_bright(LightColour &color, float bright)
{
    color.parts[0] = bright;
    color.parts[1] = bright;
    color.parts[2] = bright;
}

#define AS_COLOR(color) ((const Colour *)&(color))
#define CELL(at) g_cell_looks.elements[at]

// What's shown over a cell: the ways off it if they are to be seen, and the
// editor's picture. across: whether its triangles meet from its lower left to
// its upper right. The corners at the sides have each other's colour.
// fog_at, fog_below: the cells whose fog they take, its own and the one below.
inline void draw_marks(int arrows, int x, int y, const ScreenPoint *left_top,
                       const ScreenPoint *left_bottom, const ScreenPoint *right_top,
                       const ScreenPoint *right_bottom, int across, int fog_at,
                       int fog_below, int layer = 0)
{
    int at = cell_index(x, y);
    int below = cell_index(x, y + 1);
    LightColour left_top_color, left_bottom_color, right_top_color, right_bottom_color;
    if (arrows) {
        // Four in a picture, and then the four between
        float right_bottom_fog = CELL(fog_below + 1).fog;
        float right_top_fog = CELL(fog_at + 1).fog;
        float left_bottom_fog = CELL(fog_below).fog;
        float left_top_fog = CELL(fog_at).fog;
        TurnedTextureCorners turned(g_texture_scale * 0.03125f, g_texture_scale * 0.96875f);
        take_bright(left_top_color, CELL(at).brightness);
        take_bright(left_bottom_color, CELL(at + 1).brightness);
        take_bright(right_top_color, CELL(below).brightness);
        take_bright(right_bottom_color, CELL(below + 1).brightness);
        for (int i = 0; i < 2; i++) {
            int ways = 0;
            if (way_open(x, y, i * 2, layer))
                ways = 1;
            if (way_open(x, y, 3 - i * 2, layer))
                ways |= 2;
            if (way_open(x, y, 4 + i * 2, layer))
                ways |= 4;
            if (way_open(x, y, 5 + i * 2, layer))
                ways |= 8;
            if (!ways)
                continue;
            g_arrows_texture->use(ways, 0x1000 - g_mip_map_level);
            int turn = i * 2;
#define LEFT_TOP                                                                \
    left_top, AS_COLOR(left_top_color), turned.left_top_u[turn], turned.left_top_v[turn], left_top_fog
#define LEFT_BOTTOM                                                             \
    left_bottom, AS_COLOR(left_bottom_color), turned.left_bottom_u[turn],       \
        turned.left_bottom_v[turn], left_bottom_fog
#define RIGHT_TOP                                                               \
    right_top, AS_COLOR(right_top_color), turned.right_top_u[turn], turned.right_top_v[turn], \
        right_top_fog
#define RIGHT_BOTTOM                                                            \
    right_bottom, AS_COLOR(right_bottom_color), turned.right_bottom_u[turn],    \
        turned.right_bottom_v[turn], right_bottom_fog
            if (!across) {
                g_draw_fogged_triangle(LEFT_BOTTOM, RIGHT_BOTTOM, LEFT_TOP);
                g_draw_fogged_triangle(LEFT_TOP, RIGHT_BOTTOM, RIGHT_TOP);
            } else {
                g_draw_fogged_triangle(LEFT_BOTTOM, RIGHT_BOTTOM, RIGHT_TOP);
                g_draw_fogged_triangle(LEFT_BOTTOM, RIGHT_TOP, LEFT_TOP);
            }
#undef LEFT_TOP
#undef LEFT_BOTTOM
#undef RIGHT_TOP
#undef RIGHT_BOTTOM
        }
    }

    float right_bottom_fog = CELL(fog_below + 1).fog;
    float right_top_fog = CELL(fog_at + 1).fog;
    float left_bottom_fog = CELL(fog_below).fog;
    float left_top_fog = CELL(fog_at).fog;
    unsigned picture = layer ? g_tiles[y][x] >> 27 : g_tiles[y][x] >> 22 & 31;
    if (!picture)
        return;
    float far_edge = g_texture_scale * 0.96875f, near_edge = g_texture_scale * 0.03125f;
    take_bright(left_top_color, CELL(at).brightness);
    take_bright(left_bottom_color, CELL(at + 1).brightness);
    take_bright(right_top_color, CELL(below).brightness);
    take_bright(right_bottom_color, CELL(below + 1).brightness);
    g_symbolic_texture->use(g_mark_pictures[picture - 1], 0x1000 - g_mip_map_level);
#define LEFT_TOP left_top, AS_COLOR(left_top_color), near_edge, near_edge, left_top_fog
#define LEFT_BOTTOM left_bottom, AS_COLOR(left_bottom_color), near_edge, far_edge, left_bottom_fog
#define RIGHT_TOP right_top, AS_COLOR(right_top_color), far_edge, near_edge, right_top_fog
#define RIGHT_BOTTOM right_bottom, AS_COLOR(right_bottom_color), far_edge, far_edge, right_bottom_fog
    if (!across) {
        g_draw_fogged_triangle(LEFT_BOTTOM, RIGHT_BOTTOM, LEFT_TOP);
        g_draw_fogged_triangle(LEFT_TOP, RIGHT_BOTTOM, RIGHT_TOP);
    } else {
        g_draw_fogged_triangle(LEFT_BOTTOM, RIGHT_BOTTOM, RIGHT_TOP);
        g_draw_fogged_triangle(LEFT_BOTTOM, RIGHT_TOP, LEFT_TOP);
    }
#undef LEFT_TOP
#undef LEFT_BOTTOM
#undef RIGHT_TOP
#undef RIGHT_BOTTOM
}

// The light on level ground, from 0 to 1; its blue as it is before it's rounded
inline double light_level_ground(LightColour &color)
{
    double sun = (g_sun_vector.direction[1] + g_sun_vector.direction[0]) * 0.0f + g_sun_vector.direction[2];
    if (sun < 0.0f)
        sun = 0.0f;
    color.parts[0] = (float)(sun * g_sun_colour.parts[0] + g_ambient_light.parts[0]);
    color.parts[1] = (float)(sun * g_sun_colour.parts[1] + g_ambient_light.parts[1]);
    double blue = sun * g_sun_colour.parts[2] + g_ambient_light.parts[2];
    if (color.parts[0] > 1.0f)
        color.parts[0] = 1.0f;
    if (color.parts[1] > 1.0f)
        color.parts[1] = 1.0f;
    if (blue > 1.0f)
        blue = 1.0f;
    if (color.parts[0] < 0.0f)
        color.parts[0] = 0.0f;
    if (color.parts[1] < 0.0f)
        color.parts[1] = 0.0f;
    if (blue < 0.0f)
        blue = 0.0f;
    color.parts[2] = (float)blue;
    return blue;
}

extern "C" void draw_lava()
{
    if (!g_has_terrain || g_current_level->header.liquid != LAVA || g_drawn_top == -1)
        return;
    srand(g_drawn_bottom * g_drawn_right * g_drawn_left * g_drawn_top);
    int arrows = are_arrow_keys_down() || g_draws_web;
    float high = g_texture_scale * (63 / 64.0f);
    float low = g_texture_scale * (1 / 64.0f);
    g_set_textured(0);
    int tick = g_world_tick;

    LightColour color;
    light_level_ground(color);
    array_set_size(&g_lava_lights, g_shown_corner_count);
    int cell = 0;
    unsigned x, y;
    for (y = g_drawn_top; y <= (unsigned)g_drawn_bottom; y++)
        for (x = g_drawn_left; x <= (unsigned)g_drawn_right; x++, cell++) {
            g_lava_lights.elements[cell] = color;
            if (g_ground_height[y][x] < (g_water_height[y][x] & 0x1fff)) {
                // It glows red
                g_cell_looks.elements[cell].light.parts[0] += 1.0f;
                g_lava_lights.elements[cell].add(g_cell_looks.elements[cell].light);
            }
            // Up to 1, and then from 1: all are 1
            LightColour *own = &g_lava_lights.elements[cell];
            if (own->parts[0] > 1.0f)
                own->parts[0] = 1.0f;
            if (own->parts[1] > 1.0f)
                own->parts[1] = 1.0f;
            if (own->parts[2] > 1.0f)
                own->parts[2] = 1.0f;
            own = &g_lava_lights.elements[cell];
            if (own->parts[0] < 1.0f)
                own->parts[0] = 1.0f;
            if (own->parts[1] < 1.0f)
                own->parts[1] = 1.0f;
            if (own->parts[2] < 1.0f)
                own->parts[2] = 1.0f;
            float bright = g_cell_looks.elements[cell].brightness;
            own = &g_lava_lights.elements[cell];
            own->parts[0] *= bright;
            own->parts[1] *= bright;
            own->parts[2] *= bright;
        }

    for (y = g_drawn_top; y < (unsigned)g_drawn_bottom; y++) {
        int first = 1;
        ScreenPoint left_top, left_bottom, right_top, right_bottom;
        for (x = g_drawn_left; x < (unsigned)g_drawn_right; x++) {
            if (!((g_cell_marks[x + 1][y + 1] | g_cell_marks[x][y + 1] | g_cell_marks[x + 1][y]
                   | g_cell_marks[x][y]) & CELL_UNDER_WATER)) {
                first = 1;
                continue;
            }
#define HEIGHT(x, y) ((g_water_height[y][x] & 0x1fff) * (1 / 256.0f))
            if (first) {
                project(left_top, (float)x, (float)y, HEIGHT(x, y));
                project(left_bottom, (float)x, (float)(y + 1), HEIGHT(x, y + 1));
            } else {
                left_top = right_top;
                left_bottom = right_bottom;
            }
            project(right_top, (float)(x + 1), (float)y, HEIGHT(x + 1, y));
            project(right_bottom, (float)(x + 1), (float)(y + 1), HEIGHT(x + 1, y + 1));
#undef HEIGHT
            first = 0;
            int at = cell_index(x, y);
            int below = cell_index(x, y + 1);
            float right = most(most(left_top.parts[0], left_bottom.parts[0]),
                               most(right_top.parts[0], right_bottom.parts[0]));
            float left = least(least(left_top.parts[0], left_bottom.parts[0]),
                               least(right_top.parts[0], right_bottom.parts[0]));
            float bottom = most(most(left_top.parts[1], left_bottom.parts[1]),
                                most(right_top.parts[1], right_bottom.parts[1]));
            float top = least(least(left_top.parts[1], left_bottom.parts[1]),
                              least(right_top.parts[1], right_bottom.parts[1]));
            if (left < g_mouse_screen_x && g_mouse_screen_x < right && top < g_mouse_screen_y
                && g_mouse_screen_y < bottom)
                look(left_top, left_bottom, right_top, right_bottom, x, y);

            // Its picture: one of the texture's four rows, and in it the
            // frame, not the same as its neighbours'
            int random = g_random_bytes[(int)((y + 1) * x + y) % 256];
            g_lava_texture->use((tick / 8 + random) % 4 + random % 4 * 4,
                                0x1000 - g_mip_map_level);
#define LAVA(at) AS_COLOR(g_lava_lights.elements[at])
            g_draw_fogged_triangle(&left_bottom, LAVA(below), low, high, CELL(below).fog, &right_bottom,
                                   LAVA(below + 1), high, high, CELL(below + 1).fog, &left_top, LAVA(at),
                                   low, low, CELL(at).fog);
            g_draw_fogged_triangle(&left_top, LAVA(at), low, low, CELL(at).fog, &right_bottom,
                                   LAVA(below + 1), high, high, CELL(below + 1).fog, &right_top,
                                   LAVA(at + 1), high, low, CELL(at + 1).fog);

            draw_marks(arrows, x, y, &left_top, &left_bottom, &right_top, &right_bottom, 1, at, below);
#undef LAVA
        }
    }
}

// --- the tunnels' walls ---------------------------------------------------------

const DWORD TUNNEL = 0x80000;       // of g_tiles: a cell of a tunnel

extern "C" float g_mip_map_factor;  // Graph.MipMap.Factor

// A point as the camera sees it, with the last of the sums' terms chosen: the
// inlined copies of project_point differ in it, and so in the last bit
#define LAST_X(axis, x, y, z)                                                   \
    ((double)g_map_to_camera.rows[2][axis] * z + (double)g_map_to_camera.rows[1][axis] * y \
     + (double)g_map_to_camera.rows[0][axis] * x)
#define LAST_Z(axis, x, y, z)                                                   \
    ((double)g_map_to_camera.rows[0][axis] * x + (double)g_map_to_camera.rows[1][axis] * y \
     + (double)g_map_to_camera.rows[2][axis] * z)
#define PUT_POINT(point, x, y, z, UP, DEPTH)                                    \
    {                                                                           \
        float up = rounded(UP(1, x, y, z) + g_map_to_camera.rows[3][1]);        \
        float depth = rounded(DEPTH(2, x, y, z) + g_map_to_camera.rows[3][2]);  \
        float scale = rounded((double)g_tile_pixels / depth);                   \
        point.parts[0] = (float)(((double)g_map_to_camera.rows[1][0] * y        \
                                  + (double)g_map_to_camera.rows[0][0] * x      \
                                  + g_map_to_camera.rows[3][0]) * scale + g_screen_middle_x); \
        point.parts[1] = (float)((double)scale * up + g_screen_middle_y);       \
        point.parts[2] = depth;                                                 \
    }

// A side of a tunnel's cell, from its edge at the floor up: six points at
// each end, what a corner's profile has, halfway between the cell's own and
// that of the cell around the corner
struct TransparentTunnelWall {
    ScreenPoint a[6];
    ScreenPoint b[6];
    float a_v[6];
    float b_v[6];
    Colour a_color[6];
    Colour b_color[6];
};

// A corner's colour: the ground's light there, as bright and as solid as the
// two profiles say
inline void take_wall(Colour &color, int cell, const TunnelCellLook &one,
                      const TunnelCellLook &other, int i)
{
    const LightColour &light = g_cell_lights.elements[cell];
    color.parts[0] = light.parts[0];
    color.parts[1] = light.parts[1];
    color.parts[2] = light.parts[2];
    double bright = ((double)one.points[i].brightness + other.points[i].brightness) * 0.5f;
    color.parts[0] = (float)(bright * color.parts[0]);
    color.parts[1] = (float)(bright * color.parts[1]);
    color.parts[2] = (float)(bright * color.parts[2]);
    color.parts[3] = (float)(((double)one.points[i].scaled_brightness + other.points[i].scaled_brightness)
                             * 0.5f);
}

inline void draw_wall(const TransparentTunnelWall &wall, int kind, float low, float high)
{
    g_tunnel_wall_texture->use(kind, 0x1000 - g_mip_map_level);
    g_blend_alpha();
    for (int i = 0; i < 5; i++) {
        g_draw_facing_tinted_triangle(&wall.b[i + 1], &wall.b_color[i + 1], high, wall.b_v[i + 1], 255.0f,
                                      &wall.b[i], &wall.b_color[i], high, wall.b_v[i], 255.0f, &wall.a[i],
                                      &wall.a_color[i], low, wall.a_v[i], 255.0f);
        g_draw_facing_tinted_triangle(&wall.b[i + 1], &wall.b_color[i + 1], high, wall.b_v[i + 1], 255.0f,
                                      &wall.a[i], &wall.a_color[i], low, wall.a_v[i], 255.0f, &wall.a[i + 1],
                                      &wall.a_color[i + 1], low, wall.a_v[i + 1], 255.0f);
    }
}

// The tunnels' walls seen from above, see-through: a cell's sides where the
// next one isn't a tunnel's
extern "C" void draw_transparent_tunnel_walls()
{
    if (!g_has_terrain)
        return;
    if (!g_draws_tunnels) {
        find_alike();
        return;
    }
    if (g_drawn_top == -1 || !g_draws_tunnel_ceiling && !g_tunnel_walls_transparent)
        return;
    find_alike();
    for (int y = g_drawn_top; (unsigned)y < (unsigned)g_drawn_bottom; y++) {
        for (int x = g_drawn_left; (unsigned)x < (unsigned)g_drawn_right; x++) {
            if (!((g_cell_marks[x + 1][y + 1] | g_cell_marks[x][y + 1] | g_cell_marks[x + 1][y]
                   | g_cell_marks[x][y]) & CELL_SEEN))
                continue;
            if (!(g_tiles[y][x] & TUNNEL))
                continue;
            int away = (int)(__int64)(g_cell_looks.elements[cell_index(x, y)].distance / g_mip_map_factor
                             * (1 / 256.0f));
            g_tile_set_texture->use(g_tunnel_tile_looks[y][x], 0x1000 - away - g_mip_map_level);
            g_blend_alpha();
            if (!g_tunnel_walls_transparent)
                continue;
            int kind = g_tunnel_tile_looks[y][x];
            const TunnelCellLook *own = &g_tunnel_looks[kind];
            TransparentTunnelWall wall;
            int a_way, b_way, a_kind, b_kind, i;
#define IS_TUNNEL(across, down) (g_tiles[y + (down)][x + (across)] & TUNNEL)
#define KIND(across, down) g_tunnel_tile_looks[y + (down)][x + (across)]
            // Around a corner: outwards along the next cell's side, straight on
            // beside this one's, or inwards along its own
#define CORNER(way, around, outer, next, outwards, inwards)                     \
    if (IS_TUNNEL outer) {                                                      \
        way = outwards;                                                         \
        around = KIND outer;                                                    \
    } else if (IS_TUNNEL next) {                                                \
        way = 0;                                                                \
        around = KIND next;                                                     \
    } else {                                                                    \
        way = inwards;                                                          \
        around = kind;                                                          \
    }
#define HALF(profile, part)                                                     \
    (((double)(profile).points[i].part + own->points[i].part) * 0.5f)
#define SUM(profile) ((double)(profile).points[i].position[0] + own->points[i].position[0])
#define HEIGHT(profile) (HALF(profile, position[1]) + 8.0f)
#define ENDS(a_x, a_y, b_x, b_y)                                                \
    {                                                                           \
        const TunnelCellLook &a = g_tunnel_looks[a_kind], &b = g_tunnel_looks[b_kind]; \
        wall.a_v[i] = (float)(both - ((double)a.points[i].position[2] + own->points[i].position[2]) \
                              * g_texture_scale * 0.5f);                        \
        wall.b_v[i] = (float)(both - ((double)b.points[i].position[2] + own->points[i].position[2]) \
                              * g_texture_scale * 0.5f);                        \
        take_wall(wall.a_color[i], cell_index(a_x, a_y), a, *own, i);           \
        take_wall(wall.b_color[i], cell_index(b_x, b_y), b, *own, i);           \
    }
            if (!IS_TUNNEL(1, 0)) {
                CORNER(a_way, a_kind, (1, -1), (0, -1), 1, -1);
                CORNER(b_way, b_kind, (1, 1), (0, 1), -1, 1);
                float high = g_texture_scale * (63 / 64.0f), low = g_texture_scale * (1 / 64.0f);
                float both = low + high;
                for (i = 0; i < 6; i++) {
                    const TunnelCellLook &a = g_tunnel_looks[a_kind], &b = g_tunnel_looks[b_kind];
                    project_point(&wall.a[i], (float)(SUM(a) * 0.5f + (float)(x + 1)),
                                  (float)((float)a_way * SUM(a) * 0.5f + (float)y), (float)HEIGHT(a));
                    project_point(&wall.b[i], (float)(SUM(b) * 0.5f + (float)(x + 1)),
                                  (float)((float)b_way * SUM(b) * 0.5f + (float)(y + 1)),
                                  (float)HEIGHT(b));
                    ENDS(x + 1, y, x + 1, y + 1);
                }
                draw_wall(wall, kind, low, high);
            }
            if (!IS_TUNNEL(-1, 0)) {
                CORNER(b_way, b_kind, (-1, -1), (0, -1), 1, -1);
                CORNER(a_way, a_kind, (-1, 1), (0, 1), -1, 1);
                float high = g_texture_scale * (63 / 64.0f), low = g_texture_scale * (1 / 64.0f);
                float both = low + high;
                for (i = 0; i < 6; i++) {
                    const TunnelCellLook &a = g_tunnel_looks[a_kind], &b = g_tunnel_looks[b_kind];
                    float at_y = rounded((float)a_way * SUM(a) * 0.5f + (float)(y + 1));
                    double at_x = (float)x - SUM(a) * 0.5f, height = HEIGHT(a);
                    PUT_POINT(wall.a[i], at_x, at_y, height, LAST_X, LAST_Z);
                    at_y = rounded((float)b_way * SUM(b) * 0.5f + (float)y);
                    at_x = (float)x - SUM(b) * 0.5f;
                    height = HEIGHT(b);
                    PUT_POINT(wall.b[i], at_x, at_y, height, LAST_Z, LAST_Z);
                    ENDS(x, y + 1, x, y);
                }
                draw_wall(wall, kind, low, high);
            }
            if (!IS_TUNNEL(0, 1)) {
                CORNER(b_way, b_kind, (-1, 1), (-1, 0), 1, -1);
                CORNER(a_way, a_kind, (1, 1), (1, 0), -1, 1);
                float high = g_texture_scale * (63 / 64.0f), low = g_texture_scale * (1 / 64.0f);
                float both = low + high;
                for (i = 0; i < 6; i++) {
                    const TunnelCellLook &a = g_tunnel_looks[a_kind], &b = g_tunnel_looks[b_kind];
                    float at_y = rounded(SUM(a) * 0.5f + (float)(y + 1));
                    double at_x = (float)a_way * SUM(a) * 0.5f + (float)(x + 1), height = HEIGHT(a);
                    PUT_POINT(wall.a[i], at_x, at_y, height, LAST_Z, LAST_Z);
                    at_y = rounded(SUM(b) * 0.5f + (float)(y + 1));
                    at_x = (float)b_way * SUM(b) * 0.5f + (float)x;
                    height = HEIGHT(b);
                    PUT_POINT(wall.b[i], at_x, at_y, height, LAST_Z, LAST_X);
                    ENDS(x + 1, y + 1, x, y + 1);
                }
                draw_wall(wall, kind, low, high);
            }
            if (!IS_TUNNEL(0, -1)) {
                CORNER(a_way, a_kind, (-1, -1), (-1, 0), 1, -1);
                CORNER(b_way, b_kind, (1, -1), (1, 0), -1, 1);
                float high = g_texture_scale * (63 / 64.0f), low = g_texture_scale * (1 / 64.0f);
                float both = low + high;
                for (i = 0; i < 6; i++) {
                    const TunnelCellLook &a = g_tunnel_looks[a_kind], &b = g_tunnel_looks[b_kind];
                    float at_y = rounded((float)y - SUM(a) * 0.5f);
                    double at_x = (float)a_way * SUM(a) * 0.5f + (float)x, height = HEIGHT(a);
                    PUT_POINT(wall.a[i], at_x, at_y, height, LAST_Z, LAST_X);
                    at_y = rounded((float)y - SUM(b) * 0.5f);
                    at_x = (float)b_way * SUM(b) * 0.5f + (float)(x + 1);
                    height = HEIGHT(b);
                    PUT_POINT(wall.b[i], at_x, at_y, height, LAST_Z, LAST_X);
                    ENDS(x, y, x + 1, y);
                }
                draw_wall(wall, kind, low, high);
            }
#undef ENDS
#undef HEIGHT
#undef SUM
#undef HALF
#undef CORNER
#undef KIND
#undef IS_TUNNEL
        }
    }
}

// The brighter of each colour
inline void take_brighter(LightColour &color, const LightColour &light)
{
    color.parts[0] = most(light.parts[0], color.parts[0]);
    color.parts[1] = most(light.parts[1], color.parts[1]);
    color.parts[2] = most(light.parts[2], color.parts[2]);
}

// A cell's corner as the camera sees it, 8 up: the tunnels' floor. EXACT: the
// scale and how far up it is stay as they are (double), or are rounded
#define PUT_CORNER(point, at, x, y, EXACT)                                      \
    {                                                                           \
        double up = EXACT(LAST_Z(1, x, y, 8.0f) + g_map_to_camera.rows[3][1]); \
        float depth = rounded(LAST_Z(2, x, y, 8.0f) + g_map_to_camera.rows[3][2]); \
        double scale = EXACT((double)g_tile_pixels / depth);                    \
        point.parts[0] = (float)(((double)g_map_to_camera.rows[1][0] * y        \
                                  + (double)g_map_to_camera.rows[0][0] * x      \
                                  + g_map_to_camera.rows[3][0]) * scale + g_screen_middle_x); \
        point.parts[1] = (float)(scale * up + g_screen_middle_y);               \
        point.parts[2] = depth;                                                 \
        g_shown_corners.elements[at].screen_point = point;                      \
    }

// A side of a tunnel's cell, from the floor's corners (the first point of
// each end) up
struct TunnelWall {
    ScreenPoint a[6];
    ScreenPoint b[6];
    float a_v[6];
    float b_v[6];
    LightColour a_color[6];
    LightColour b_color[6];
};

inline void take_wall(LightColour &color, const LightColour &light, const TunnelCellLook &one,
                      const TunnelCellLook &other, int i)
{
    color = light;
    double bright = ((double)one.points[i].brightness + other.points[i].brightness) * 0.5f;
    color.parts[0] = (float)(bright * color.parts[0]);
    color.parts[1] = (float)(bright * color.parts[1]);
    color.parts[2] = (float)(bright * color.parts[2]);
}

inline void draw_wall(const TunnelWall &wall, int kind, float low, float high)
{
    g_tunnel_wall_texture->use(kind, 0x1000 - g_mip_map_level);
    for (int i = 0; i < 5; i++) {
        g_draw_facing_fogged_triangle(&wall.b[i], AS_COLOR(wall.b_color[i]), high, wall.b_v[i], 255.0f,
                                      &wall.b[i + 1],
                                      AS_COLOR(wall.b_color[i + 1]), high, wall.b_v[i + 1], 255.0f,
                                      &wall.a[i],
                                      AS_COLOR(wall.a_color[i]), low, wall.a_v[i], 255.0f);
        g_draw_facing_fogged_triangle(&wall.a[i], AS_COLOR(wall.a_color[i]), low, wall.a_v[i], 255.0f,
                                      &wall.b[i + 1],
                                      AS_COLOR(wall.b_color[i + 1]), high, wall.b_v[i + 1], 255.0f,
                                      &wall.a[i + 1],
                                      AS_COLOR(wall.a_color[i + 1]), low, wall.a_v[i + 1], 255.0f);
    }
}

extern "C" int g_tunnel_looks_loaded;   // the tunnels' shapes have been read
extern "C" int g_shows_forbidden_tunnels;  // Graph.Tunnels.Forbidden
extern "C" unsigned tile_debug_image(int x, int y, int layer);

const int ROCK = 'A';                   // of g_tunnel_tile_looks: no tunnel can be dug

// The tunnels seen from inside: their light, floors and walls
extern "C" void draw_tunnels()
{
    g_nearest_depth = 10000.0f;
    if (!g_tunnel_looks_loaded) {
        g_tunnel_looks_loaded = 1;
        LoadTunnelsAtd();
    }
    if (!g_has_terrain)
        return;
    if (!g_draws_tunnels) {
        find_alike();
        return;
    }
    if (g_drawn_top == -1)
        return;
    int cell;
    unsigned x, y;
    for (cell = 0; cell < g_shown_corner_count; cell++)
        g_cell_lights.elements[cell] = g_tunnel_ambient;
#define IS_TUNNEL(across, down) (g_tiles[y + (down)][x + (across)] & TUNNEL)
#define KIND(across, down) g_tunnel_tile_looks[y + (down)][x + (across)]
#define LIGHT(i, at)                                                            \
    if (g_tunnel_looks[KIND(0, 0)].lights[i].is_there)                          \
        take_brighter(g_cell_looks.elements[at].light, g_tunnel_looks[KIND(0, 0)].lights[i].colour)
    cell = 0;
    for (y = g_drawn_top; y <= (unsigned)g_drawn_bottom; y++)
        for (x = g_drawn_left; x <= (unsigned)g_drawn_right; x++) {
            g_cell_lights.elements[cell] = g_tunnel_ambient;
            if (IS_TUNNEL(0, 0)) {
                // The lamps along its walls, at two corners each
                if (!IS_TUNNEL(0, -1)) {
                    LIGHT(0, cell);
                    if (x < (unsigned)g_drawn_right)
                        LIGHT(1, cell + 1);
                }
                if (!IS_TUNNEL(-1, 0)) {
                    if (y < (unsigned)g_drawn_bottom)
                        LIGHT(0, cell + g_drawn_row_length);
                    LIGHT(1, cell);
                }
                if (y < (unsigned)g_drawn_bottom && !IS_TUNNEL(0, 1)) {
                    if (x < (unsigned)g_drawn_right)
                        LIGHT(0, cell + g_drawn_row_length + 1);
                    LIGHT(1, cell + g_drawn_row_length);
                }
                if (x < (unsigned)g_drawn_right && !IS_TUNNEL(1, 0)) {
                    LIGHT(0, cell + 1);
                    if (y < (unsigned)g_drawn_bottom)
                        LIGHT(1, cell + g_drawn_row_length + 1);
                }
            }
            g_cell_lights.elements[cell].add(g_cell_looks.elements[cell].light);
            LightColour *own = &g_cell_lights.elements[cell];
            if (own->parts[0] > 1.0f)
                own->parts[0] = 1.0f;
            if (own->parts[1] > 1.0f)
                own->parts[1] = 1.0f;
            if (own->parts[2] > 1.0f)
                own->parts[2] = 1.0f;
            own = &g_cell_lights.elements[cell];
            if (own->parts[0] < 0.0f)
                own->parts[0] = 0.0f;
            if (own->parts[1] < 0.0f)
                own->parts[1] = 0.0f;
            if (own->parts[2] < 0.0f)
                own->parts[2] = 0.0f;
            float bright = g_cell_looks.elements[cell].brightness;
            own = &g_cell_lights.elements[cell];
            own->parts[0] *= bright;
            own->parts[1] *= bright;
            own->parts[2] *= bright;
            cell++;
        }
#undef LIGHT
    find_alike();

    int width = g_drawn_right - g_drawn_left + 1;
    int lit = !(g_mouse_buttons & 8);
    int arrows = are_arrow_keys_down() || g_draws_web;
    int kinds = (g_mouse_buttons & 0x20) || g_shows_terrain_kinds;
    if (!g_can_show_terrain_kinds) {
        lit = 1;
        kinds = 0;
    }
    if (arrows && !g_arrows_texture)
        set_texture(g_arrows_texture, find_texture("Textures\\Arrows.tex"));
    if (kinds && !g_terrains_texture)
        set_texture(g_terrains_texture, find_texture("Textures\\Terrains.tex"));
    float far_edge = g_texture_scale * (63 / 64.0f), near_edge = g_texture_scale * (1 / 64.0f);
    float full = g_colour_scale;

    for (y = g_drawn_top; y < (unsigned)g_drawn_bottom; y++) {
        for (x = g_drawn_left; x < (unsigned)g_drawn_right; x++) {
            if (!((g_cell_marks[x + 1][y + 1] | g_cell_marks[x][y + 1] | g_cell_marks[x + 1][y]
                   | g_cell_marks[x][y]) & CELL_SEEN))
                continue;
            int at = (y - g_drawn_top) * width - g_drawn_left + x;
            int below = at + width;
            ScreenPoint left_top, left_bottom, right_top, right_bottom;
            {
                float left = (float)x, top = (float)y, right = (float)(x + 1), bottom = (float)(y + 1);
                PUT_CORNER(left_top, at, left, top, double);
                PUT_CORNER(left_bottom, below, left, bottom, rounded);
                PUT_CORNER(right_top, at + 1, right, top, double);
                PUT_CORNER(right_bottom, below + 1, right, bottom, rounded);
            }
            int kind = KIND(0, 0);
            if (least(least(left_top.parts[0], left_bottom.parts[0]),
                      least(right_top.parts[0], right_bottom.parts[0])) < g_mouse_screen_x
                && most(most(left_top.parts[0], left_bottom.parts[0]),
                        most(right_top.parts[0], right_bottom.parts[0])) > g_mouse_screen_x
                && least(least(left_top.parts[1], left_bottom.parts[1]),
                         least(right_top.parts[1], right_bottom.parts[1])) < g_mouse_screen_y
                && most(most(left_top.parts[1], left_bottom.parts[1]),
                        most(right_top.parts[1], right_bottom.parts[1])) > g_mouse_screen_y)
                look(left_top, left_bottom, right_top, right_bottom, x, y, 1);
            int tunnel = IS_TUNNEL(0, 0) != 0;
            if (!tunnel && !(g_tiles[y][x] & 0xf8000000) && !arrows
                && !(g_shows_forbidden_tunnels && KIND(0, 0) == ROCK))
                continue;
            int away = 0x1000 - (int)(__int64)((double)(1 / 256.0f) / g_mip_map_factor * g_cell_looks.elements[at].distance);
            if (kinds) {
                Texture *looks = g_terrains_texture;
                looks->use(tile_debug_image(x, y, 1), away - g_mip_map_level);
            }
            else if (tunnel)
                g_tunnel_floor_texture->use(kind, away - g_mip_map_level);
            else if (KIND(0, 0) == ROCK)
                g_tunnel_forbidden_texture->use(0, away - g_mip_map_level);
            else
                g_tunnel_allowed_texture->use(0, away - g_mip_map_level);
            if (!lit) {
                // Without light: a triangle in blue and one in green
                LightColour color;
                set_color(&color, 0.0f, 0.0f, full);
                g_draw_opaque_fogged_triangle(&left_bottom, AS_COLOR(color), near_edge, far_edge,
                                              &right_bottom,
                                              AS_COLOR(color), far_edge, far_edge, &left_top, AS_COLOR(color),
                                              near_edge,
                                              near_edge);
                set_color(&color, 0.0f, full, 0.0f);
                g_draw_opaque_fogged_triangle(&left_top, AS_COLOR(color), near_edge, near_edge, &right_bottom,
                                              AS_COLOR(color), far_edge, far_edge, &right_top,
                                              AS_COLOR(color), far_edge,
                                              near_edge);
            } else {
#define LEFT_TOP &left_top, AS_COLOR(g_cell_lights.elements[at]), near_edge, near_edge, CELL(at).fog
#define LEFT_BOTTOM                                                             \
    &left_bottom, AS_COLOR(g_cell_lights.elements[below]), near_edge, far_edge, CELL(below).fog
#define RIGHT_TOP                                                               \
    &right_top, AS_COLOR(g_cell_lights.elements[at + 1]), far_edge, near_edge, CELL(at + 1).fog
#define RIGHT_BOTTOM                                                            \
    &right_bottom, AS_COLOR(g_cell_lights.elements[below + 1]), far_edge, far_edge, \
        CELL(below + 1).fog
                g_draw_fogged_triangle(LEFT_BOTTOM, RIGHT_BOTTOM, LEFT_TOP);
                g_draw_fogged_triangle(LEFT_TOP, RIGHT_BOTTOM, RIGHT_TOP);
#undef LEFT_TOP
#undef LEFT_BOTTOM
#undef RIGHT_TOP
#undef RIGHT_BOTTOM
            }
            draw_marks(arrows, x, y, &left_top, &left_bottom, &right_top, &right_bottom, 0, at, below, 1);
            if (!IS_TUNNEL(0, 0) || !g_draws_tunnel_walls)
                continue;

            kind = KIND(0, 0);
            const TunnelCellLook *own = &g_tunnel_looks[kind];
            TunnelWall wall;
            int a_way, b_way, a_kind, b_kind, i;
            // Around a corner: outwards along the next cell's side, straight on
            // beside this one's, or inwards along its own
#define CORNER(way, around, outer, next, outwards, inwards)                     \
    if (IS_TUNNEL outer) {                                                      \
        way = outwards;                                                         \
        around = KIND outer;                                                    \
    } else if (IS_TUNNEL next) {                                                \
        way = 0;                                                                \
        around = KIND next;                                                     \
    } else {                                                                    \
        way = inwards;                                                          \
        around = kind;                                                          \
    }
#define HALF(profile, part)                                                     \
    (((double)(profile).points[i].part + own->points[i].part) * 0.5f)
#define SUM(profile) ((double)(profile).points[i].position[0] + own->points[i].position[0])
#define HEIGHT(profile) (HALF(profile, position[1]) + 8.0f)
#define ENDS                                                                    \
    {                                                                           \
        const TunnelCellLook &a = g_tunnel_looks[a_kind], &b = g_tunnel_looks[b_kind]; \
        wall.a_v[i] = (float)(both - ((double)a.points[i].position[2] + own->points[i].position[2]) \
                              * g_texture_scale * 0.5f);                        \
        wall.b_v[i] = (float)(both - ((double)b.points[i].position[2] + own->points[i].position[2]) \
                              * g_texture_scale * 0.5f);                        \
        take_wall(wall.a_color[i], a_light, a, *own, i);                        \
        take_wall(wall.b_color[i], b_light, b, *own, i);                        \
    }
#define WALL(a_corner, a_x, a_y, b_corner, b_x, b_y)                            \
    float high = g_texture_scale * (63 / 64.0f), low = g_texture_scale * (1 / 64.0f); \
    double both = low + high;                                                   \
    const LightColour &a_light = g_cell_lights.elements[cell_index(a_x, a_y)];  \
    const LightColour &b_light = g_cell_lights.elements[cell_index(b_x, b_y)];  \
    wall.a[0] = a_corner;                                                       \
    wall.b[0] = b_corner;                                                       \
    i = 0;                                                                      \
    ENDS;                                                                       \
    for (i = 1; i < 6; i++) {                                                   \
        const TunnelCellLook &a = g_tunnel_looks[a_kind], &b = g_tunnel_looks[b_kind];
            if (!IS_TUNNEL(1, 0)) {
                CORNER(a_way, a_kind, (1, -1), (0, -1), 1, -1);
                CORNER(b_way, b_kind, (1, 1), (0, 1), -1, 1);
                WALL(right_top, x + 1, y, right_bottom, x + 1, y + 1)
                    float at_y = rounded((float)a_way * SUM(a) * 0.5f + (float)(int)y);
                    double at_x = SUM(a) * 0.5f + (float)(int)(x + 1), height = HEIGHT(a);
                    PUT_POINT(wall.a[i], at_x, at_y, height, LAST_Z, LAST_Z);
                    at_y = rounded((float)b_way * SUM(b) * 0.5f + (float)(int)(y + 1));
                    at_x = SUM(b) * 0.5f + (float)(int)(x + 1);
                    height = HEIGHT(b);
                    PUT_POINT(wall.b[i], at_x, at_y, height, LAST_X, LAST_X);
                    ENDS;
                }
                draw_wall(wall, kind, low, high);
            }
            if (!IS_TUNNEL(-1, 0)) {
                CORNER(b_way, b_kind, (-1, -1), (0, -1), 1, -1);
                CORNER(a_way, a_kind, (-1, 1), (0, 1), -1, 1);
                WALL(left_bottom, x, y + 1, left_top, x, y)
                    float at_y = rounded((float)a_way * SUM(a) * 0.5f + (float)(int)(y + 1));
                    double at_x = (float)(int)x - SUM(a) * 0.5f, height = HEIGHT(a);
                    PUT_POINT(wall.a[i], at_x, at_y, height, LAST_Z, LAST_Z);
                    at_y = rounded((float)b_way * SUM(b) * 0.5f + (float)(int)y);
                    at_x = (float)(int)x - SUM(b) * 0.5f;
                    height = HEIGHT(b);
                    PUT_POINT(wall.b[i], at_x, at_y, height, LAST_Z, LAST_Z);
                    ENDS;
                }
                draw_wall(wall, kind, low, high);
            }
            if (!IS_TUNNEL(0, 1)) {
                CORNER(b_way, b_kind, (-1, 1), (-1, 0), 1, -1);
                CORNER(a_way, a_kind, (1, 1), (1, 0), -1, 1);
                WALL(right_bottom, x + 1, y + 1, left_bottom, x, y + 1)
                    float at_y = rounded(SUM(a) * 0.5f + (float)(int)(y + 1));
                    double at_x = (float)a_way * SUM(a) * 0.5f + (float)(int)(x + 1), height = HEIGHT(a);
                    PUT_POINT(wall.a[i], at_x, at_y, height, LAST_Z, LAST_Z);
                    at_y = rounded(SUM(b) * 0.5f + (float)(int)(y + 1));
                    at_x = (float)b_way * SUM(b) * 0.5f + (float)(int)x;
                    height = HEIGHT(b);
                    PUT_POINT(wall.b[i], at_x, at_y, height, LAST_Z, LAST_Z);
                    ENDS;
                }
                draw_wall(wall, kind, low, high);
            }
            if (!IS_TUNNEL(0, -1)) {
                CORNER(a_way, a_kind, (-1, -1), (-1, 0), 1, -1);
                CORNER(b_way, b_kind, (1, -1), (1, 0), -1, 1);
                WALL(left_top, x, y, right_top, x + 1, y)
                    float at_y = rounded((float)(int)y - SUM(a) * 0.5f);
                    double at_x = (float)a_way * SUM(a) * 0.5f + (float)(int)x, height = HEIGHT(a);
                    PUT_POINT(wall.a[i], at_x, at_y, height, LAST_X, LAST_X);
                    at_y = rounded((float)(int)y - SUM(b) * 0.5f);
                    at_x = (float)b_way * SUM(b) * 0.5f + (float)(int)(x + 1);
                    height = HEIGHT(b);
                    PUT_POINT(wall.b[i], at_x, at_y, height, LAST_X, LAST_X);
                    ENDS;
                }
                draw_wall(wall, kind, low, high);
            }
#undef WALL
#undef ENDS
#undef HEIGHT
#undef SUM
#undef HALF
#undef CORNER
#undef KIND
#undef IS_TUNNEL
        }
    }
}

// --- the water -----------------------------------------------------------------

extern "C" int g_frame_count;               // the tick
extern "C" WaterColour g_ground_light;      // the water's colour, lit
extern "C" DWORD g_cell_tiles[256][256];    // bit 15: a cell's triangles meet the other way

// Whether a cell has water
#define WET(x, y) (g_ground_height[y][x] < (g_water_height[y][x] & 0x1fff))

// Which of the water's pictures a cell with a shore has, and how it's turned,
// by which of its corners are under water: 1 the left top, 2 the right top, 4
// the left bottom, 8 the right bottom. 0 for one without
static inline void choose_water_picture(int wet, int across, int &turn, int &picture)
{
    switch (wet) {
    case 1:
        turn = 1;
        picture = 12;
        break;
    case 2:
        turn = 2;
        picture = 12;
        break;
    case 3:
        turn = 0;
        picture = 4;
        break;
    case 4:
        turn = 0;
        picture = 12;
        break;
    case 5:
        turn = 3;
        picture = 4;
        break;
    case 6:
        if (across) {
            turn = 1;
            picture = 20;
        } else {
            turn = 0;
            picture = 16;
        }
        break;
    case 7:
        turn = 3;
        picture = 8;
        break;
    case 8:
        turn = 3;
        picture = 12;
        break;
    case 9:
        if (!across) {
            turn = 0;
            picture = 20;
        } else {
            turn = 1;
            picture = 16;
        }
        break;
    case 10:
        turn = 1;
        picture = 4;
        break;
    case 11:
        turn = 0;
        picture = 8;
        break;
    case 12:
        turn = 2;
        picture = 4;
        break;
    case 13:
        turn = 2;
        picture = 8;
        break;
    case 14:
        turn = 1;
        picture = 8;
        break;
    }
}

// A cell of the water as the original has it: pictures of the texture's rows, four
// frames each: 0 all water, then the shores, by which of the corners are wet, turned
// as the shore goes. The corners: left top, left bottom, right top, right bottom
static void draw_water_pictures(int at, int below, unsigned x, unsigned y,
                                const ScreenPoint *const (&corners)[4], int wet, int across)
{
    static const TurnedTextureCorners turned(g_texture_scale * (1 / 64.0f), g_texture_scale * (63 / 64.0f));
    int tick = g_frame_count;
    int turn = 0, picture = 0;
    choose_water_picture(wet, across, turn, picture);
    if (picture)
        picture += tick / 4 % 4;
    else
        picture = (g_random_bytes[(int)((y + 1) * x + y) % 256] + tick / 4) % 4;
    g_water_texture->use(picture, 0x1000 - g_mip_map_level);
#define WATER(at) AS_COLOR(g_water_colours.elements[at])
#define LEFT_TOP                                                                \
    corners[0], WATER(at), turned.left_top_u[turn], turned.left_top_v[turn], CELL(at).fog
#define LEFT_BOTTOM                                                             \
    corners[1], WATER(below), turned.left_bottom_u[turn], turned.left_bottom_v[turn], CELL(below).fog
#define RIGHT_TOP                                                               \
    corners[2], WATER(at + 1), turned.right_top_u[turn], turned.right_top_v[turn], CELL(at + 1).fog
#define RIGHT_BOTTOM                                                            \
    corners[3], WATER(below + 1), turned.right_bottom_u[turn], turned.right_bottom_v[turn], CELL(below + 1).fog
    if (!across) {
        if (WET(x, y + 1) || WET(x + 1, y + 1) || WET(x, y))
            g_draw_coloured_triangle(LEFT_BOTTOM, RIGHT_BOTTOM, LEFT_TOP);
        if (WET(x, y) || WET(x + 1, y + 1) || WET(x + 1, y))
            g_draw_coloured_triangle(LEFT_TOP, RIGHT_BOTTOM, RIGHT_TOP);
    } else {
        if (WET(x, y + 1) || WET(x + 1, y + 1) || WET(x + 1, y))
            g_draw_coloured_triangle(LEFT_BOTTOM, RIGHT_BOTTOM, RIGHT_TOP);
        if (WET(x, y + 1) || WET(x + 1, y) || WET(x, y))
            g_draw_coloured_triangle(LEFT_BOTTOM, RIGHT_TOP, LEFT_TOP);
    }
#undef LEFT_TOP
#undef LEFT_BOTTOM
#undef RIGHT_TOP
#undef RIGHT_BOTTOM
#undef WATER
}

// The same by the port, with waves and soft shores (port/render/water.h)
static void draw_better_water(int at, int below, unsigned x, unsigned y,
                              const ScreenPoint *const (&corners)[4], int wet, int across)
{
    auto corner = [&](int which, int cell, unsigned column, unsigned row) {
        const float height = (g_water_height[row][column] & 0x1fff) * (1 / 256.0f);
        return render::WaterCorner{corners[which], g_water_colours.elements[cell].colour.parts,
                                   CELL(cell).brightness, CELL(cell).fog, height,
                                   height - g_ground_height[row][column] * (1 / 256.0f)};
    };
    render::draw_water_cell({corner(0, at, x, y), corner(1, below, x, y + 1), corner(2, at + 1, x + 1, y),
                             corner(3, below + 1, x + 1, y + 1)}, wet, across != 0);
}

// The water, or ice, drawn: the cells with a corner under it
extern "C" void draw_water()
{
    if (!g_has_terrain
        || g_current_level->header.liquid != 1 && g_current_level->header.liquid != 0
        || g_drawn_top == -1)
        return;
    srand(g_drawn_bottom * g_drawn_right * g_drawn_left * g_drawn_top);
    int arrows = are_arrow_keys_down() || g_draws_web;
    g_set_textured(0);
    WaterColour color;
    color.alpha = g_water_alpha;
    double blue = light_level_ground(color.colour);
    color.colour.parts[0] *= g_water_colour.parts[0];
    color.colour.parts[1] *= g_water_colour.parts[1];
    color.colour.parts[2] = (float)(blue * g_water_colour.parts[2]);
    g_ground_light.colour.parts[0] = color.colour.parts[0] * g_colour_scale;
    g_ground_light.colour.parts[1] = color.colour.parts[1] * g_colour_scale;
    g_ground_light.colour.parts[2] = color.colour.parts[2] * g_colour_scale;
    g_ground_light.alpha = g_water_alpha;

    array_set_size(&g_water_colours, g_shown_corner_count);
    int cell = 0;
    unsigned x, y;
    for (y = g_drawn_top; y <= (unsigned)g_drawn_bottom; y++)
        for (x = g_drawn_left; x <= (unsigned)g_drawn_right; x++, cell++) {
            g_water_colours.elements[cell] = color;
            if (WET(x, y))
                g_water_colours.elements[cell].colour.add(g_cell_looks.elements[cell].light);
            LightColour *own = &g_water_colours.elements[cell].colour;
            if (own->parts[0] < 0.0f)
                own->parts[0] = 0.0f;
            if (own->parts[1] < 0.0f)
                own->parts[1] = 0.0f;
            if (own->parts[2] < 0.0f)
                own->parts[2] = 0.0f;
            own = &g_water_colours.elements[cell].colour;
            if (own->parts[0] > 1.0f)
                own->parts[0] = 1.0f;
            if (own->parts[1] > 1.0f)
                own->parts[1] = 1.0f;
            if (own->parts[2] > 1.0f)
                own->parts[2] = 1.0f;
            float bright = g_cell_looks.elements[cell].brightness;
            own = &g_water_colours.elements[cell].colour;
            own->parts[0] *= bright;
            own->parts[1] *= bright;
            own->parts[2] *= bright;
            g_water_colours.elements[cell].alpha = g_colour_scale;
        }

    const bool is_better = render::begin_water(g_water_texture);
    for (y = g_drawn_top; y < (unsigned)g_drawn_bottom; y++) {
        int first = 1;
        ScreenPoint left_top, left_bottom, right_top, right_bottom;
        for (x = g_drawn_left; x < (unsigned)g_drawn_right; x++) {
            if (!((g_cell_marks[x + 1][y + 1] | g_cell_marks[x][y + 1] | g_cell_marks[x + 1][y]
                   | g_cell_marks[x][y]) & CELL_UNDER_WATER)) {
                first = 1;
                continue;
            }
            int at = cell_index(x, y);
            int below = cell_index(x, y + 1);
#define HEIGHT(x, y) ((g_water_height[y][x] & 0x1fff) * (1 / 256.0f))
            if (first) {
                project(left_top, (float)x, (float)y, HEIGHT(x, y));
                put_water(at, x, y, left_top);
                project(left_bottom, (float)x, (float)(y + 1), HEIGHT(x, y + 1));
                put_water(below, x, y + 1, left_bottom);
            } else {
                left_top = right_top;
                left_bottom = right_bottom;
            }
            project(right_top, (float)(x + 1), (float)y, HEIGHT(x + 1, y));
            put_water(at + 1, x + 1, y, right_top);
            project(right_bottom, (float)(x + 1), (float)(y + 1), HEIGHT(x + 1, y + 1));
            put_water(below + 1, x + 1, y + 1, right_bottom);
#undef HEIGHT
            first = 0;
            float right = most(most(left_top.parts[0], left_bottom.parts[0]),
                               most(right_top.parts[0], right_bottom.parts[0]));
            float left = least(least(left_top.parts[0], left_bottom.parts[0]),
                               least(right_top.parts[0], right_bottom.parts[0]));
            float bottom = most(most(left_top.parts[1], left_bottom.parts[1]),
                                most(right_top.parts[1], right_bottom.parts[1]));
            float top = least(least(left_top.parts[1], left_bottom.parts[1]),
                              least(right_top.parts[1], right_bottom.parts[1]));
            if (left < g_mouse_screen_x && g_mouse_screen_x < right && top < g_mouse_screen_y
                && g_mouse_screen_y < bottom)
                look(left_top, left_bottom, right_top, right_bottom, x, y);

            const ScreenPoint *const corners[4] = {&left_top, &left_bottom, &right_top, &right_bottom};
            int wet = WET(x, y);
            if (WET(x + 1, y))
                wet |= 2;
            if (WET(x, y + 1))
                wet |= 4;
            if (WET(x + 1, y + 1))
                wet |= 8;
            int across = g_cell_tiles[y][x] & 0x8000;
            if (is_better)
                draw_better_water(at, below, x, y, corners, wet, across);
            else
                draw_water_pictures(at, below, x, y, corners, wet, across);
            // On whichever is above, the ground or the water
            draw_marks(arrows, x, y, &g_shown_corners.elements[at].screen_point,
                       &g_shown_corners.elements[below].screen_point,
                       &g_shown_corners.elements[at + 1].screen_point,
                       &g_shown_corners.elements[below + 1].screen_point, across, at, below);
        }
    }
    g_blend_off();
}
