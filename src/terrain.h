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
struct Type_009dcd6c {
    // Its place on the screen, and its camera's record, or -1 to leave that
    // (src/camera.cpp)
    void FUN_005fb820(const RECT *place, int camera);

    float field_0;                      // its height over its width
    float field_4;                      // its middle
    float field_8;
    RECT field_c;
    float field_1c;                     // the same as floats, y as the renderer has it
    float field_20;
    float field_24;
    float field_28;
    float field_2c;                     // its share of the screen's width
    int field_30;                       // its camera's record in g_camera_records
    int field_34;                       // whether it's shown
    RECT field_38;
};
extern "C" Type_009dcd6c *DAT_009dcd6c;     // by the view's index

// Their array (vtable 0x73aed8)
class Class_0073aed8 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073aed8 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_0065b380(int size, int grow, int release);     // MFC's SetSize

    typedef Type_009dcd6c Element;

    Type_009dcd6c *elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};
extern "C" Class_0073aed8 DAT_009dcd68;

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
    return g_camera_records.elements[DAT_009dcd6c[g_view_index].field_30].field_84;
}

// The cells in sight: the map's columns and rows they're from and to, -1
// with none
extern "C" int g_drawn_left;            // left
extern "C" int g_drawn_right;           // right
extern "C" int g_drawn_top;             // top
extern "C" int g_drawn_bottom;          // bottom
extern "C" int g_corner_row;            // how many in a row of the arrays below

// A cell in sight (0x1c bytes)
struct CellLook {
    LightColour light;                  // the lights put on it
    float brightness;                   // how bright it is
    int field_10;                       // 1: the cells along x look alike; 2: along y; 3: both
    float fog;                          // the fog: 255 none, 0 all fog
    float distance;                     // how far it is from the camera, roughly, in tiles
};

class CellLookArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual CellLookArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef CellLook Element;
    void FUN_00618b90(int size, int step, int free);    // the size, as Class_0073af94's

    CellLook *elements;                 // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// The ground's light at each cell
class CellLightArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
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
struct Type_0073b070 {
    LightColour field_0;
    float field_c;                      // its alpha
};

class Class_0073b070 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073b070 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_004741c0(int size, int step, int free);    // the size

    typedef Type_0073b070 Element;

    Type_0073b070 *elements;
    int count;
    int room;
    int grow_by;
};

// A cell's shadow, and its point on the screen where the water is drawn
struct Type_0073b0a0 {
    ScreenPoint field_0;                // 0x612f30 sets it, and 0x615020
    float field_c;                      // how much of the sun gets there, 0 to 1
};

class Class_0073b0a0 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073b0a0 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_004741c0(int size, int step, int free);    // the size

    Type_0073b0a0 *elements;
    int count;
    int room;
    int grow_by;
};

// A flake of snow, or a drop: x, y, z, in tiles
struct Type_0073b090_flake {
    Type_0073b090_flake *construct();       // the constructor: nothing

    float field_0[3];
};

// The snow or the rain in a cell: up to 40 flakes (0x1e8 bytes)
struct Type_0073b090 {
    Type_0073b090_flake field_0[40];
    WORD field_1e0;                     // the cell: x, y
    WORD field_1e2;
    unsigned field_1e4;                 // how many
};

class Class_0073b090 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073b090 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Type_0073b090 Element;

    Type_0073b090 *elements;
    int count;
    int room;
    int grow_by;
};

extern "C" CellLookArray g_cell_looks;
extern "C" CellLightArray g_cell_lights;
extern "C" Class_0073b070 DAT_00a203b0;
extern "C" Class_0073b0a0 DAT_00a202c0;
extern "C" int DAT_00a203f4;            // how many corners are in sight, all the rows: what each of those
                                        // arrays has

// The map by row and column: the ground's heights; the water's (the low 13
// bits); and 1 over the length of the ground's normal, whose third part is
// 256
extern "C" WORD g_ground_height[256][256];
extern "C" WORD g_water_height[256][256];
extern "C" float DAT_008380a0[256][256];

// The tile the mouse is on: its column and row, and its layer, -1 with none
// yet; found while the terrain is drawn, the nearest to the camera, when
// it's looked for
extern "C" int DAT_009dcd8c;
extern "C" int DAT_009dcd90;
extern "C" int DAT_009dcd94;
extern "C" float DAT_00a308b8;          // how near it is
extern "C" int DAT_00a308a8;            // it's looked for

// The settings, by the names their console variables have
extern "C" int DAT_007518d0;            // Graph.Rain
extern "C" int DAT_007518d4;            // Graph.Snow
extern "C" int DAT_007518d8;            // Graph.Terrain
extern "C" int DAT_007518dc;            // Graph.Tunnels
extern "C" int DAT_007518e0;            // Graph.Resources
extern "C" int DAT_007518e4;            // Graph.Tunnels.Wall
extern "C" int DAT_007518e8;            // Graph.Tunnels.Wall.Transparent
extern "C" int DAT_007518f4;            // the fog
extern "C" int DAT_00a30880;            // Graph.MipMap.Level
extern "C" int DAT_00a30888;            // Graph.Shadows
extern "C" int DAT_00a3088c;            // Graph.Web
extern "C" int DAT_00a30894;            // Graph.Tunnels.Ceiling
extern "C" float DAT_00a20460;          // Graph.Rain.Length
extern "C" LightColour DAT_00a203e0;    // Graph.WaterColor
extern "C" LightColour DAT_00a30868;    // Graph.Tunnels.Ambient
extern "C" int DAT_00750e44;            // set with the snow: 0x604410 reads it
// The fog of war's mode: 0 none, 1 black, 2 fog ("environmental"). 2 only where
// the renderer can draw a vertex's fog: without that 0x618840 makes it 1
extern "C" int DAT_007518cc;
extern "C" int DAT_00a308a0;            // makes mode 2 count as 1 too
extern "C" void __stdcall FUN_00618840(int mode);   // the mode it's to have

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
extern "C" void __stdcall FUN_00618870(int setting);
extern "C" void __stdcall FUN_00618a60(int setting);
extern "C" int __stdcall FUN_006189a0(int setting);
// The fog of war's mode as the current view has it: in the tunnels, or with
// DAT_00a308a0 set, 1 for 2
extern "C" int FUN_006187d0();

// The direction to the sun at this hour (0x5cff70)
struct SunDirection {
    float direction[3];
};
extern "C" SunDirection g_sun_vector;

// The terrain's textures
extern "C" Texture *DAT_00a20398;           // the level's tile set
extern "C" Texture *DAT_00a20394;           // Terrains\Water.tex
extern "C" Texture *DAT_00a20390;           // Terrains\Lava.tex
extern "C" Texture *DAT_00a2038c;           // Textures\Arrows.tex
extern "C" Texture *DAT_00a20388;           // Terrains.tex
extern "C" Texture *DAT_00a20384;           // resource.tex
extern "C" Texture *DAT_00a2037c;           // Textures\TunnelWall.tex
extern "C" Texture *DAT_00a20378;           // none yet
extern "C" Texture *DAT_00a20374;           // Textures\TunnelFloor.tex
extern "C" Texture *DAT_00a20370;           // Textures\TunnelForbidden.tex
extern "C" Texture *DAT_00a2036c;           // Textures\TunnelAllowed.tex
extern "C" Texture *DAT_00a20368;           // Textures\Symbolic.tex
static Texture *const DAT_0073b05c = 0;         // no texture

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
extern "C" int __stdcall FUN_005be4d0(const CellLook *a, const CellLook *b);
// A point of the map (in tiles) as the camera sees it: x and y on the
// screen, in pixels, and how deep it is
extern "C" void __stdcall FUN_00612be0(ScreenPoint *point, float x, float y, float z);

// The terrain's start and its end; the search for the cell under the mouse
extern "C" int FUN_00617070();
extern "C" int FUN_006171b0();
extern "C" void FUN_0060a5f0();
extern "C" void FUN_0060a620();

// A point on the screen
struct Type_00610ff0 {
    __forceinline void take(const Type_00610ff0 &other)
    {
        field_0[0] -= other.field_0[0];
        field_0[1] -= other.field_0[1];
    }

    float field_0[2];                   // x, y
};
// Whether a point is in a triangle. One that goes the other way round than
// front asks for has none.
extern "C" int __stdcall FUN_00610ff0(const Type_00610ff0 *a, const Type_00610ff0 *b,
                                      const Type_00610ff0 *c, const Type_00610ff0 *point, int front);

// A light of a tunnel's cell (0x18 bytes)
struct Type_0060d380_light {
    int field_0;                    // it has this one
    float field_4[2];                   // where: x, y
    LightColour field_c;                // its colour
};

// How a cell of a tunnel is lit and shaped, by its kind (0xc0 bytes;
// LoadTunnelsAtd reads them from Terrains\Tunnels.atd)
struct TunnelCellLook {
    struct Point {                      // its points
        float field_0[3];               // x, y, z
        float field_c;
        BYTE unknown_10[4];
        float field_14;                 // the last value, times a colour's largest
    } field_0[6];
    Type_0060d380_light field_90[2];    // its lights
};
extern "C" TunnelCellLook DAT_009dd1a0[64];
extern "C" int LoadTunnelsAtd();

// Which cells the camera sees. A cell's marks, by column and row: 1 looked
// at, 2 seen, 4 under water, 8 the water more than a tile deep
extern "C" BYTE g_cell_marks[256][256];
extern "C" int DAT_00a203a8;            // the first column seen
extern "C" int DAT_00a203a4;            // and the last
extern "C" int DAT_00a203a0;            // the first row
extern "C" int DAT_00a2039c;            // and the last
extern "C" int DAT_00a20364;            // the level's columns and rows, inside its edges:
extern "C" int DAT_00a20360;            // left, right,
extern "C" int DAT_00a2035c;            // top, bottom
extern "C" int DAT_00a20358;
extern "C" float DAT_00a20354;          // the depth of the farthest cell looked at
extern "C" float DAT_00a308b0;          // how many heights were looked at
extern "C" float DAT_00a308ac;          // and their sum, in tiles
extern "C" float DAT_007518bc;          // Graph.DrawDistance, in tiles
// The cells seen from one on, each looked at from a seen one beside it: the
// surface's, the ground and the water; and the tunnels', all at 8 tiles. 0
// if the first isn't seen, else 1.
extern "C" int __stdcall FUN_00609d70(WORD x, BYTE y);
extern "C" int __stdcall FUN_0060a2b0(WORD x, BYTE y);
// The frame's cells: the ones in sight found, the arrays made as large, and
// each cell's fog of war, shadow and ground light. 0 with none.
extern "C" int FUN_0060a630();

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
