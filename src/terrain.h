// The terrain as it's drawn: the cells in sight and what each holds (its
// light, its shadow, the water's colour), the lights put on them, and the
// settings. 0x5ff000 to 0x618fff, above the renderers.
#ifndef E2150_TERRAIN_H
#define E2150_TERRAIN_H

#include <windows.h>
#include "array.h"
#include "mesh.h"
#include "view.h"

// The state the backends share: src/renderer.h's, once it's in
extern "C" float DAT_009dcfc4;          // the screen's height
extern "C" float DAT_009dd0bc;          // a colour's largest value: 1, or 255 under Glide

// What a view draws (0x48 bytes)
struct Type_009dcd6c {
    BYTE unknown_0[0x30];
    int field_30;                       // its camera's record in DAT_009dc7e0
    BYTE unknown_34[0x48 - 0x34];
};
extern "C" Type_009dcd6c *DAT_009dcd6c;     // by the view's index

// The layer the current view looks at: 0 the surface, else the tunnels
__forceinline int view_layer()
{
    return DAT_009dc7e0.field_4[DAT_009dcd6c[DAT_009dc90c].field_30].field_84;
}

// The cells in sight: the map's columns and rows they're from and to, -1
// with none
extern "C" int DAT_007518f8;            // left
extern "C" int DAT_007518fc;            // right
extern "C" int DAT_00751900;            // top
extern "C" int DAT_00751904;            // bottom
extern "C" int DAT_00a2041c;            // how many in a row of the arrays below

// A cell in sight (0x1c bytes)
struct Type_00612c80 {
    Type_00617880 field_0;              // the lights put on it
    float field_c;                      // how bright it is
    int field_10;                       // 1: the cells along x look alike; 2: along y; 3: both
    float field_14;                     // the fog: 0 to 255
    float field_18;
};

class Class_0073b080 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073b080 *FUN_00618da0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Type_00612c80 Element;
    void FUN_00618b90(int size, int step, int free);    // the size, as Class_0073af94's

    Type_00612c80 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// The ground's light at each cell
class Class_0073b060 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073b060 *FUN_00618d20(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Type_00617880 *field_4;
    int field_8;
    int field_c;
    int field_10;
};

// The water's colour at a cell
struct Type_0073b070 {
    Type_00617880 field_0;
    float field_c;                      // its alpha
};

class Class_0073b070 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073b070 *FUN_00618d60(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Type_0073b070 *field_4;
    int field_8;
    int field_c;
    int field_10;
};

// The shadow at a cell (0x10 bytes)
class Class_0073b0a0 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073b0a0 *FUN_00618de0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Type_0073b070 *field_4;
    int field_8;
    int field_c;
    int field_10;
};

// The snow in a cell: up to 40 flakes (0x1e8 bytes)
struct Type_0073b090 {
    float field_0[40][3];
    WORD field_1e0;                     // the cell: x, y
    WORD field_1e2;
    int field_1e4;                      // how many
};

class Class_0073b090 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073b090 *FUN_00618e20(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Type_0073b090 *field_4;
    int field_8;
    int field_c;
    int field_10;
};

extern "C" Class_0073b080 DAT_00a20408;
extern "C" Class_0073b060 DAT_00a203c8;
extern "C" Class_0073b070 DAT_00a203b0;

// The map by row and column: the ground's heights; the water's (the low 13
// bits); and 1 over the length of the ground's normal, whose third part is
// 256
extern "C" WORD DAT_0099c8b8[256][256];
extern "C" WORD DAT_008180a0[256][256];
extern "C" float DAT_008380a0[256][256];

// The cell the mouse is on: its column and row, and its layer, -1 with none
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
extern "C" Type_00617880 DAT_00a203e0;  // Graph.WaterColor
extern "C" Type_00617880 DAT_00a30868;  // Graph.Tunnels.Ambient
extern "C" int DAT_00750e44;            // set with the snow: 0x604410 reads it
// The fog of war's mode: 0 none, 1 or 2. 2 only where the renderer can draw
// two textures at once: without that 0x618840 makes it 1
extern "C" int DAT_007518cc;
extern "C" int DAT_00a308a0;            // makes mode 2 count as 1 too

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

// The terrain's textures
extern "C" Class_0073ae70 *DAT_00a20398;    // the level's tile set
extern "C" Class_0073ae70 *DAT_00a20394;    // Terrains\Water.tex
extern "C" Class_0073ae70 *DAT_00a20390;    // Terrains\Lava.tex
extern "C" Class_0073ae70 *DAT_00a2038c;    // Textures\Arrows.tex
extern "C" Class_0073ae70 *DAT_00a20388;    // Terrains.tex
extern "C" Class_0073ae70 *DAT_00a20384;    // resource.tex
extern "C" Class_0073ae70 *DAT_00a2037c;    // Textures\TunnelWall.tex
extern "C" Class_0073ae70 *DAT_00a20378;    // none yet
extern "C" Class_0073ae70 *DAT_00a20374;    // Textures\TunnelFloor.tex
extern "C" Class_0073ae70 *DAT_00a20370;    // Textures\TunnelForbidden.tex
extern "C" Class_0073ae70 *DAT_00a2036c;    // Textures\TunnelAllowed.tex
extern "C" Class_0073ae70 *DAT_00a20368;    // Textures\Symbolic.tex
extern "C" Class_0073ae70 *const DAT_0073b05c;  // no texture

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
    Type_00617880 field_c;              // its colour
};

// How a cell of a tunnel is lit and shaped, by its kind (0xc0 bytes;
// LoadTunnelsAtd reads them from Terrains\Tunnels.atd)
struct Type_0060d380 {
    struct {                            // its points
        float field_0[3];               // x, y, z
        float field_c;
        BYTE unknown_10[4];
        float field_14;                 // the last value, times a colour's largest
    } field_0[6];
    Type_0060d380_light field_90[2];    // its lights
};
extern "C" Type_0060d380 DAT_009dd1a0[64];
extern "C" int LoadTunnelsAtd();

// Which cells the camera sees. A cell's marks, by column and row: 1 looked
// at, 2 seen, 4 under water, 8 the water more than a tile deep
extern "C" BYTE DAT_00a20474[256][256];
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

// The lights put on the cells in sight, places in 1/256 of a tile. Around a
// place on the map, as bright as given there, out to 5 cells, or 2 in the
// tunnels:
extern "C" void __stdcall FUN_00617880(int x, int y, const Type_00617880 *color, float bright);
extern "C" void __stdcall FUN_00617aa0(int x, int y, const Type_00617880 *color, float bright);
// Around a point in the air:
extern "C" void __stdcall FUN_00617610(int x, int y, int z, float red, float green, float blue);
// Along a line, added to what's there:
extern "C" void __stdcall FUN_00617320(int x1, int y1, int x2, int y2, float red, float green,
                                       float blue);
// The light at a cell: the water's or the ground's, whichever is above,
// and the lights put on it
extern "C" void __stdcall FUN_006186d0(int x, int y, Type_00617880 *color);

#endif
