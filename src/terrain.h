// The terrain as it's drawn: the cells in sight and what each holds (its
// light, its shadow, the water's colour), the lights put on them, and the
// settings. 0x5ff000 to 0x618fff, above the renderers.
#ifndef E2150_TERRAIN_H
#define E2150_TERRAIN_H

#include <windows.h>
#include "array.h"
#include "mesh.h"
#include "port.h"
#include "renderer.h"
#include "view.h"

// The sine and the cosine of an angle, 256 to a turn
extern "C" float g_cosines[256];
extern "C" float g_sines[256];

// What a view draws (0x48 bytes)
struct DrawnView {
    // Its place on the screen, and its camera's record, or -1 to leave that
    // (src/camera.cpp)
    void set_place(const RECT *place, int camera);

    float field_0;                      // its height over its width
    float field_4;                      // its middle
    float field_8;
    RECT screen_place;
    float left_float;                   // the same as floats, y as the renderer has it
    float top_float;
    float right_float;
    float bottom_float;
    float field_2c;                     // its share of the screen's width
    int camera_index;                   // its camera's record in g_camera_records
    int is_shown;                       // whether it's shown
    RECT room;
};
extern "C" DrawnView *g_drawn_view_list;    // by the view's index

// Their array (vtable 0x73aed8)
class DrawnViewArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual DrawnViewArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void set_size(int size, int grow, int release);         // MFC's SetSize

    typedef DrawnView Element;

    DrawnView *elements;                // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};
extern "C" DrawnViewArray g_drawn_views;

// A value as a float in memory has it. What isn't given to it stays at the
// 53 bits the FPU computes at: those are doubles here, so that they are the
// same whatever computes them. The bits are copied as an integer because VC6
// goes on with the unrounded value in the FPU after a store, even to a
// volatile float.
union Type_00609d70 {
    float value;
    DWORD bits;
};
#ifdef PORT                             // (a union's copy is only a conversion to gcc, and one from a
                                        // float's expression to double and back is none)
__forceinline float rounded(double value) { return in_memory((float)value); }
#else
__forceinline float rounded(double value)
{
    Type_00609d70 stored, copy;
    stored.value = (float)value;
    copy.bits = stored.bits;
    return copy.value;
}
#endif

// Three added in this order, which the last bit shows: a statement each, or VC6
// adds them in its own
__forceinline double added(double a, double b, double c)
{
    double sum = a;
    sum += b;
    sum += c;
    return sum;
}
__forceinline double added(double a, double b, double c, double d)
{
    double sum = added(a, b, c);
    sum += d;
    return sum;
}

// The same for a product
__forceinline double multiplied(double a, double b, double c)
{
    double product = a;
    product *= b;
    product *= c;
    return product;
}

// The layer the current view looks at: 0 the surface, else the tunnels
__forceinline int view_layer()
{
    return g_camera_records.elements[g_drawn_view_list[g_view_index].camera_index].layer;
}

// The cells in sight: the map's columns and rows they're from and to, -1
// with none
extern "C" int g_drawn_left;            // left
extern "C" int g_drawn_right;           // right
extern "C" int g_drawn_top;             // top
extern "C" int g_drawn_bottom;          // bottom
extern "C" int g_drawn_row_length;      // how many in a row of the arrays below

// A cell in sight (0x1c bytes)
struct CellLook {
    LightColour light;                  // the lights put on it
    float brightness;                   // how bright it is
    int alike_sides;                    // 1: the cells along x look alike; 2: along y; 3: both
    float fog;                          // the fog: 255 none, 0 all fog
    float distance;                     // how far it is from the camera, roughly, in tiles
};

class CellLookArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual CellLookArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef CellLook Element;
    void FUN_00618b90(int size, int step, int free);    // the size, as MatrixArray's

    CellLook *elements;                 // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// The ground's light at each cell
class CellLightArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual CellLightArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_004bd970(int size, int step, int free);    // the size

    typedef LightColour Element;

    LightColour *elements;
    int count;
    int room;
    int grow_by;
};

// The water's colour at a cell
struct WaterColour {
    LightColour colour;
    float alpha;                        // its alpha
};

class WaterColourArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual WaterColourArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_004741c0(int size, int step, int free);    // the size

    typedef WaterColour Element;

    WaterColour *elements;
    int count;
    int room;
    int grow_by;
};

// A cell's shadow, and its point on the screen where the water is drawn
struct Type_0073b0a0 {
    ScreenPoint screen_point;           // 0x612f30 sets it, and 0x615020
    float sunlight;                     // how much of the sun gets there, 0 to 1
};

class ShownCornerArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual ShownCornerArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_004741c0(int size, int step, int free);    // the size

    Type_0073b0a0 *elements;
    int count;
    int room;
    int grow_by;
};

// A flake of snow, or a drop: x, y, z, in tiles
struct WeatherFlake {
    WeatherFlake *construct();              // the constructor: nothing

    float position[3];
};

// The snow or the rain in a cell: up to 40 flakes (0x1e8 bytes)
struct WeatherCell {
    WeatherFlake flakes[40];
    WORD cell_x;                        // the cell: x, y
    WORD cell_y;
    unsigned flake_count;               // how many
};

class WeatherCellArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual WeatherCellArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef WeatherCell Element;

    WeatherCell *elements;
    int count;
    int room;
    int grow_by;
};

extern "C" CellLookArray g_cell_looks;
extern "C" CellLightArray g_cell_lights;
extern "C" WaterColourArray g_water_colours;
extern "C" ShownCornerArray g_shown_corners;
extern "C" int g_shown_corner_count;    // how many corners are in sight, all the rows: what each of those
                                        // arrays has

// The map by row and column: the ground's heights; the water's (the low 13
// bits); and 1 over the length of the ground's normal, whose third part is
// 256
extern "C" WORD g_ground_height[256][256];
extern "C" WORD g_water_height[256][256];
extern "C" float g_ground_normal_scales[256][256];

// The tile the mouse is on: its column and row, and its layer, -1 with none
// yet; found while the terrain is drawn, the nearest to the camera, when
// it's looked for
extern "C" int g_tile_under_mouse_x;
extern "C" int g_tile_under_mouse_y;
extern "C" int g_tile_under_mouse_layer;
extern "C" float g_nearest_depth;       // how near it is
extern "C" int g_finds_cell_under_mouse;  // it's looked for

// The settings, by the names their console variables have
extern "C" int g_draws_rain;            // Graph.Rain
extern "C" int g_draws_snow;            // Graph.Snow
extern "C" int g_draws_terrain;         // Graph.Terrain
extern "C" int g_draws_tunnels;         // Graph.Tunnels
extern "C" int g_draws_resources;       // Graph.Resources
extern "C" int g_draws_tunnel_walls;    // Graph.Tunnels.Wall
extern "C" int g_tunnel_walls_transparent;  // Graph.Tunnels.Wall.Transparent
extern "C" int g_draws_fog;             // the fog
extern "C" int g_mip_map_level;         // Graph.MipMap.Level
extern "C" int g_draws_shadows;         // Graph.Shadows
extern "C" int g_draws_web;             // Graph.Web
extern "C" int g_draws_tunnel_ceiling;  // Graph.Tunnels.Ceiling
extern "C" float g_rain_length;         // Graph.Rain.Length
extern "C" LightColour g_water_colour;  // Graph.WaterColor
extern "C" LightColour g_tunnel_ambient;  // Graph.Tunnels.Ambient
extern "C" int g_graph_mesh_snow;       // set with the snow: draw reads it
// The fog of war's mode: 0 none, 1 black, 2 fog ("environmental"). 2 only where
// the renderer can draw a vertex's fog: without that set_fog_mode makes it 1
extern "C" int g_fog_mode;
extern "C" int g_fog_mode_2_as_1;       // makes mode 2 count as 1 too
extern "C" void __stdcall set_fog_mode(int mode);   // the mode it's to have

// A setting on, off, and as it is, by its number:
enum {
    GRAPH_RAIN = 0,
    GRAPH_SNOW = 1,
    GRAPH_TERRAIN = 2,
    GRAPH_TUNNELS = 5,
    GRAPH_CEILING = 6,
    GRAPH_WALL = 7,
    GRAPH_WALL_TRANSPARENT = 8,
    GRAPH_FOG = 9,
    GRAPH_SHADOWS = 10,
    GRAPH_WEB = 11,
    GRAPH_RESOURCES = 12,
    GRAPH_MIPMAP_LEVEL = 13             // the textures are uploaded again
};
extern "C" void __stdcall switch_graph_on(int setting);
extern "C" void __stdcall switch_graph_off(int setting);
extern "C" int __stdcall graph_setting(int setting);
// The fog of war's mode as the current view has it: in the tunnels, or with
// g_fog_mode_2_as_1 set, 1 for 2
extern "C" int shown_fog_mode();

// The direction to the sun at this hour (set_day_light)
struct SunDirection {
    float direction[3];
};
extern "C" SunDirection g_sun_vector;

// The terrain's textures
extern "C" Texture *g_tile_set_texture;     // the level's tile set
extern "C" Texture *g_water_texture;        // Terrains\Water.tex
extern "C" Texture *g_lava_texture;         // Terrains\Lava.tex
extern "C" Texture *g_arrows_texture;       // Textures\Arrows.tex
extern "C" Texture *g_terrains_texture;     // Terrains.tex
extern "C" Texture *g_resource_texture;     // resource.tex
extern "C" Texture *g_tunnel_wall_texture;  // Textures\TunnelWall.tex
extern "C" Texture *DAT_00a20378;           // none yet
extern "C" Texture *g_tunnel_floor_texture;  // Textures\TunnelFloor.tex
extern "C" Texture *g_tunnel_forbidden_texture;  // Textures\TunnelForbidden.tex
extern "C" Texture *g_tunnel_allowed_texture;  // Textures\TunnelAllowed.tex
extern "C" Texture *g_symbolic_texture;     // Textures\Symbolic.tex
static Texture *const g_null_texture_terrain = 0;  // no texture

// They're loaded, all but the arrows', the kinds' and the resources', for a
// level with this tile set. Always 1.
extern "C" int __stdcall FUN_00609c10(const char *tiles);
// The ground drawn, if it's to be. Those three are loaded the first time
// they're shown.
extern "C" void FUN_00612c80();
// The fog of each cell in sight, and how far it is
extern "C" void FUN_00617cc0();
// Shows where the height to stand on isn't the ground's
extern "C" void FUN_00615020();
// The tunnels' walls drawn, when they're to be see-through
extern "C" void FUN_006111e0();
// The water drawn, in a level that has water or ice
extern "C" void FUN_00612f30();
// The lava drawn, in a level that has it for water
extern "C" void FUN_00615a90();
// Whether two cells are lit the same
extern "C" int __stdcall are_lit_alike(const CellLook *a, const CellLook *b);
// A point of the map (in tiles) as the camera sees it: x and y on the
// screen, in pixels, and how deep it is
extern "C" void __stdcall project_point(ScreenPoint *point, float x, float y, float z);

// The terrain's start and its end; the search for the cell under the mouse
extern "C" int FUN_00617070();
extern "C" int FUN_006171b0();
extern "C" void FUN_0060a5f0();
extern "C" void FUN_0060a620();

// A point on the screen
struct ScreenPosition {
    __forceinline void take(const ScreenPosition &other)
    {
        parts[0] -= other.parts[0];
        parts[1] -= other.parts[1];
    }

    float parts[2];                     // x, y
};
// Whether a point is in a triangle. One that goes the other way round than
// front asks for has none.
extern "C" int __stdcall is_in_triangle(const ScreenPosition *a, const ScreenPosition *b,
                                        const ScreenPosition *c, const ScreenPosition *point, int front);

// A light of a tunnel's cell (0x18 bytes)
struct Type_0060d380_light {
    int is_there;                   // it has this one
    float place[2];                     // where: x, y
    LightColour colour;                 // its colour
};

// How a cell of a tunnel is lit and shaped, by its kind (0xc0 bytes;
// LoadTunnelsAtd reads them from Terrains\Tunnels.atd)
struct TunnelCellLook {
    struct Point {                      // its points
        float position[3];              // x, y, z
        float brightness;
        BYTE unknown_10[4];
        float scaled_brightness;        // the last value, times a colour's largest
    } points[6];
    Type_0060d380_light lights[2];      // its lights
};
extern "C" TunnelCellLook g_tunnel_looks[64];
extern "C" int LoadTunnelsAtd();

// Which cells the camera sees. A cell's marks, by column and row: 1 looked
// at, 2 seen, 4 under water, 8 the water more than a tile deep
extern "C" BYTE g_cell_marks[256][256];
extern "C" int g_first_seen_column;     // the first column seen
extern "C" int g_last_seen_column;      // and the last
extern "C" int g_first_seen_row;        // the first row
extern "C" int g_last_seen_row;         // and the last
extern "C" int g_level_left;            // the level's columns and rows, inside its edges:
extern "C" int g_level_right;           // left, right,
extern "C" int g_level_top;             // top, bottom
extern "C" int g_level_bottom;
extern "C" float g_farthest_seen_depth;  // the depth of the farthest cell looked at
extern "C" float g_seen_height_count;   // how many heights were looked at
extern "C" float g_seen_height_sum;     // and their sum, in tiles
extern "C" float g_draw_distance;       // Graph.DrawDistance, in tiles
// The cells seen from one on, each looked at from a seen one beside it: the
// surface's, the ground and the water; and the tunnels', all at 8 tiles. 0
// if the first isn't seen, else 1.
extern "C" int __stdcall find_seen_surface(WORD x, BYTE y);
extern "C" int __stdcall find_seen_tunnels(WORD x, BYTE y);
// The frame's cells: the ones in sight found, the arrays made as large, and
// each cell's fog of war, shadow and ground light. 0 with none.
extern "C" int prepare_seen_cells();

// The lights put on the cells in sight, places in 1/256 of a tile. Around a
// place on the map, as bright as given there, out to 5 cells, or 2 in the
// tunnels:
extern "C" void __stdcall add_ground_light(int x, int y, const LightColour *color, float bright);
extern "C" void __stdcall add_tunnel_light(int x, int y, const LightColour *color, float bright);
// Around a point in the air:
extern "C" void __stdcall FUN_00617610(int x, int y, int z, float red, float green, float blue);
// Along a line, added to what's there:
extern "C" void __stdcall add_light_line(int x1, int y1, int x2, int y2, float red, float green,
                                         float blue);
// The light at a cell: the water's or the ground's, whichever is above,
// and the lights put on it
extern "C" void __stdcall light_at(int x, int y, LightColour *color);

#endif
