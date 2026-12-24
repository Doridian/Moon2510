// The renderer's interface. It isn't a class: it's a table of function
// pointers, globals from 0x9dcfac to 0x9dd18c, which each backend's start
// fills with its own functions (Direct3D 0x5b67e0, Glide 0x5da010, OpenGL
// 0x5f0530) and the rest of the game calls. All are __stdcall. What each
// does is told by the three backends' versions of it and its callers.
#ifndef E2150_RENDERER_H
#define E2150_RENDERER_H

#include <windows.h>
#include <gl/gl.h>
#include "mesh.h"

// What of Direct3D's an image holds, let go of with it
struct Type_0061b340 {
    void destruct();                    // the destructor
    __forceinline void let_go()
    {
        if (field_0)
            field_0->Release();
    }

    IUnknown *field_0;
};

// A texture's image as the renderer gets it (0x88 bytes, an element of
// Texture's array; 0x61a2b0 reads one from a .tex). The game keeps
// the ones a backend holds in 0xa3c8e4's array, and lets go of the oldest
// when an upload fails (0x61a670).
struct TextureImage {
    // src/texture.cpp
    TextureImage *construct();          // the constructor: no pixels, nothing uploaded
    void destruct();                    // the destructor
    TextureImage *deleting_destructor(unsigned flags);  // the deleting destructor
    void FUN_0061a5b0(unsigned detail); // taken for what's drawn next, uploaded first at this
                                        // detail if it's there at less
    void FUN_0061a670(unsigned detail); // uploaded so
    void FUN_0061aaf0();                // let go of by the renderer: it's uploaded anew when used
    void FUN_0061ac90(DWORD color);     // all its pixels made this, and that
    // src/textureread.cpp
    int FUN_0061a2b0(DWORD flags, class Stream *stream);            // read, after its flags
    int FUN_0061ae50(BYTE *data, int size);     // its pixels taken from a JPEG file's

    int field_0;                        // the frame it was last drawn in (g_frame_number)
    DWORD field_4;                      // the .tex's flags: 0x70 it has alpha (0x10 one bit of it,
                                        // to Direct3D)
    int field_8;                        // the pixels' format in the .tex: 0x8888, 8 or 0x20000888
    unsigned field_c;                   // the width
    unsigned field_10;                  // the height
    unsigned field_14;                  // the levels
    int field_18[4];                    // four numbers a .tex can have (its flags 0x10000 to
                                        // 0x80000)
    int field_28;                       // the pixels, all levels
    DWORD *field_2c;                    // the pixels: red in the low byte, alpha in the high; each
                                        // level after the one twice its size
    GLuint field_30;                    // OpenGL's name for it, or 0
    BYTE unknown_34[0x50 - 0x34];       // Glide's from +0x38 and +0x4c
    unsigned field_50;                  // the most detail asked for in that frame
    unsigned field_54;                  // the detail to upload: 0x1000 all, one less for each level
                                        // left out
    unsigned field_58;                  // the detail uploaded, 0 when it isn't
    Type_0061b340 field_5c;             // Direct3D's surface
    Type_0061b340 field_60;                // and texture
    BYTE unknown_64[0x84 - 0x64];
    int field_84;                       // one of Glide's small ones, kept together
};

// The image of a texture: a side, of 16 a turn, and two numbers more
__forceinline TextureImage *image(const Texture *texture, unsigned side, int b, int c)
{
    return &texture->texture_images.elements[texture->image(side, b, c)];
}

// A texture no longer held, its image let go of with the last hold
static __forceinline void let_go_pixels(Texture *texture)
{
    if (--texture->field_8 == 0)
        image(texture, 0, 0, 0)->FUN_0061aaf0();
}

// A texture's image, held while its pixels are used
struct HeldPixels {
    __forceinline HeldPixels(Texture *texture)
    {
        held = texture;
        texture->field_8++;
        pixels = image(texture, 0, 0, 0)->field_2c;
    }
    __forceinline ~HeldPixels()
    {
        let_go_pixels(held);
    }

    Texture *held;
    DWORD *pixels;
};

// The images a backend holds (vtable 0x73adf8; 0x6199e0 makes it)
class Class_0073adf8 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073adf8 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef TextureImage *Element;
    void FUN_006c5cd0(int size, int step, int free);    // MFC's SetSize (src/array.h)

    TextureImage **elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};
extern "C" Class_0073adf8 DAT_00a3c8e0;
// One taken out of them
extern "C" void __stdcall FUN_0061a960(TextureImage *texture);
// So many images made, each with pixels of its own (what's in them isn't
// cleared here: 0x6f32e0 does)
extern "C" void __stdcall FUN_00619b00(Class_0073ae50 *images, int count, int width, int height,
                                       DWORD flags);

// A point on the screen: x and y in pixels and z, the depth, 0 to 1. y goes
// down, but up from the bottom under OpenGL: the sign of DAT_009dd034, which
// the camera's matrix takes, makes it so.
// The game's points and colours are classes whose inline functions give
// their parts (VC6 passes on a float it reads itself with a mov, and one an
// inline function returns with fld and fstp, as the original does), so
// these have some.
struct ScreenPoint {
    float x() const { return parts[0]; }
    float y() const { return parts[1]; }
    float z() const { return parts[2]; }

    float parts[3];
};

// A colour: red, green, blue, alpha, each up to g_colour_scale
struct Colour {
    float red() const { return parts[0]; }
    float green() const { return parts[1]; }
    float blue() const { return parts[2]; }
    float alpha() const { return parts[3]; }
    void set(float red, float green, float blue)
    {
        parts[0] = red;
        parts[1] = green;
        parts[2] = blue;
    }
    Colour *FUN_005b5c30(const float *from);            // three of them, and the alpha full
                                                        // (src/treesprites.cpp)

    float parts[4];
};

// A vertex on the screen (0x40 bytes), as the slots that transform make
// them and the ones that draw faces take them
struct Type_005f3510 {
    ScreenPoint field_0;
    Colour field_c;
#ifdef PORT
    float fog;                          // 255 none, 0 nothing else (src/opengl.cpp)
#else
    BYTE unknown_1c[4];
#endif
    float field_20[2];                  // u, v, up to g_texture_scale
    int field_28;                       // 1: off the screen, or out of depth: its faces aren't drawn
    float field_2c[3];                  // the map's lights where it stands: red, green, blue
    float field_38;                     // how bright the map is where it stands
    float field_3c;                     // the sun's light on it, from its normal
};

// The vertices of what's being drawn (50000) and of the faces kept for the
// end of the frame, three each (150000): CArrays made in 0x5fdcf0
class Class_0073af1c {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073af1c *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Type_005f3510 Element;

    Type_005f3510 *elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

extern "C" Class_0073af1c DAT_009dcf68;
extern "C" Class_0073af1c DAT_009dcf50;

// What a kept face is drawn with
struct Type_005fff60 {
    // The deleting destructor, the same as a texture's alone (src/mesh.h)
    void deleting_destructor(unsigned flags) { ((Type_005ca120 *)&field_0)->FUN_005ca120(flags); }
    void construct();                   // the constructor: empty

    Texture *field_0;                   // the texture, a counted reference
    int field_4;                        // which of its images
};

// The kept faces' (50000; made in 0x5fdcf0)
class Class_0073af44 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073af44 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Type_005fff60 Element;

    Type_005fff60 *elements;
    int count;
    int room;
    int grow_by;
};

extern "C" Class_0073af44 DAT_009dcdc0;
extern "C" int DAT_009dcdb8;            // how many faces are kept

// A graphics mode, counted (vtable 0x73ac88, 0x28 bytes)
class Class_0073ac88 : public Counted {
public:
    static const Vftable vftable;

    Class_0073ac88 *FUN_005e49d0(unsigned flags);   // slot 0: the deleting destructor

    // Made inline: the base's constructor out of line (0x6ffc90)
    __forceinline void construct()
    {
        Counted::construct();
        field_8 = 0;
        field_1c = 0;
        field_20 = 0;
        field_24 = 0;
        set_vftable(this, &vftable);
    }

    int field_8;
    int field_c;                        // the width
    int field_10;                       // the height
    int field_14;                       // the bits a pixel: 16, 24 or 32
    int field_18;
    int field_1c;
    int field_20;
    Class_0073ac88 *field_24;           // the next of its device's
};

// A device the game can draw with, counted (vtable 0x73acdc, constructor
// 0x5c20c0); each backend's enumeration makes its own from it
class Class_0073acdc : public Counted {
public:
    static const Vftable vftable;

    Class_0073acdc *construct();        // the constructor
    Class_0073acdc *FUN_005e4950(unsigned flags);   // slot 0: the deleting destructor

    ByteText field_8;                   // its name
    int field_c;                        // the backend: 1 OpenGL, 2 Glide, 3 Direct3D (0x5fdcf0)
    Class_0073ac88 *field_10;           // its modes, the first
    Class_0073ac88 *field_14;           // the mode it's to draw in
    int field_18;                       // the whole screen, not a window
    int field_1c;                       // the monitor's, as Type_005ffd30's, or 0
};

// OpenGL's (vtable 0x73aec0, 0x30 bytes, made in 0x5f3e20)
class Class_0073aec0 : public Class_0073acdc {
public:
    static const Vftable vftable;

    Class_0073aec0 *FUN_005f4b50(unsigned flags);   // slot 0: the deleting destructor

    int field_20[3];                    // the pixel format for 16, 24 and 32 bits
    ByteText field_2c;                  // the library's name
};

// A monitor (0x48 bytes)
struct Type_005ffd30 {
    int field_0;                        // its handle, what 0x5ffd30 looks for
    RECT field_4;                       // where it is,
    RECT field_14;                      // and that without the taskbar
    DWORD field_24;                     // 1: the first of them
    char field_28[0x20];                // its name
};

// The monitors' array (vtable 0x73af0c)
class Class_0073af0c {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073af0c *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Type_005ffd30 Element;

    Type_005ffd30 *elements;
    int count;
    int room;
    int grow_by;
};

extern "C" Class_0073af0c DAT_009dcf98;
// The monitor's index in them, or -1
extern "C" int __stdcall FUN_005ffd30(int monitor);

// The devices there are, each backend's enumeration adding its own (the
// array's code is shared with the vehicles', src/vehicle.h)
struct Type_009dcfd0 {
    void FUN_0063b4f0(int size, int grow, int release);

    BYTE unknown_00[0x4];
    Counted **elements;                 // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};
extern "C" Type_009dcfd0 DAT_009dcfd0;

// The last twenty frames: when each was, and what it drew
struct Type_009dcde8 {
    __int64 field_0;
    int field_8;
    int field_c;
};
enum { FRAMES = 20 };
extern "C" Type_009dcde8 DAT_009dcde8[FRAMES];
extern "C" int DAT_009dcddc;            // where the next goes,
extern "C" int DAT_009dcde0;            // and the first

// The state the backends share
extern "C" int DAT_009dd09c;            // a backend is running
extern "C" int DAT_009dd0d8;            // DAT_009dd074 works (0 under OpenGL)
extern "C" unsigned DAT_009dcf40;       // the screen's width
extern "C" unsigned DAT_009dcf3c;       // and height
extern "C" float DAT_009dcfc8;          // the same as floats
extern "C" float DAT_009dcfc4;
extern "C" float DAT_009dd038;          // half the width
extern "C" float DAT_009dd034;          // the same under OpenGL, negated under the others
extern "C" float DAT_009dd040;
extern "C" float DAT_009dd03c;          // half the height
extern "C" float g_colour_scale;        // a colour's largest value: 1, or 255 under Glide
extern "C" int DAT_009dd0c4;            // 1 under Glide
extern "C" int g_frame_number;          // the frame's number
extern "C" int DAT_009dd0ac;            // triangles asked for this frame
extern "C" int DAT_009dd0b0;            // and drawn
extern "C" float DAT_009dcf48;          // the depth range's near end
extern "C" float DAT_009dcfbc;          // and far
extern "C" int DAT_009dd094;            // which of a texture's images the faces take

// What's added to a picture's left and top, and to its right and bottom, on
// the screen and in its image: without the filter, and with it
extern "C" float DAT_009dd0dc[2];
extern "C" float DAT_009dd0e4[2];
extern "C" float DAT_009dd0ec[2];
extern "C" float DAT_009dd0f4[2];

// Settings
extern "C" int DAT_00751238;            // Gouraud shading
extern "C" int DAT_0075123c;            // textures filtered
extern "C" int DAT_00751244;            // faces with a texture of flags 0x40 drawn

// The interface

// The frame's start: cleared to the colour (red, green, blue, alpha, 0 to
// 1) and the depth to 1, if clear is set; the depth range is back to 0 to
// 1. 0 if it can't be drawn.
extern "C" int (__stdcall *DAT_009dd120)(const Colour *color, int clear);
// The frame's end; show: put it on the screen
extern "C" int (__stdcall *DAT_009dd124)(int show);

// A node's faces whose field_6 has a bit of mask, from DAT_009dcf68's
// vertices; the ones facing away are left out. With a texture of flags
// 0x80 they're kept for DAT_009dd070 instead.
extern "C" void (__stdcall *DAT_009dd128)(Texture *texture, const Class_0073afa4 *faces,
                                          int mask);
// Whether the mouse (DAT_009dc7f8, DAT_009dc7f4) is on one of the faces
extern "C" int (__stdcall *DAT_009dd12c)(const Class_0073afa4 *faces);
// The kept faces drawn (they're the caller's to forget: DAT_009dcdb8)
extern "C" void (__stdcall *DAT_009dd070)(int a);

// A node's vertices to DAT_009dcf68: the one 0x5fee20 chooses of the next
// three
extern "C" int (__stdcall *DAT_009dd178)(const MeshNode *node);
extern "C" int (__stdcall *DAT_009dd180)(const MeshNode *node);        // with the lights near it
extern "C" int (__stdcall *DAT_009dd184)(const MeshNode *node);        // the same, for the SSE
extern "C" int (__stdcall *DAT_009dd188)(const MeshNode *node);        // with the sun alone
// The same, all one colour (red, green, blue, alpha). fog: when above 0,
// the vertices' instead of the map's (below; OpenGL ignores it)
extern "C" int (__stdcall *DAT_009dd17c)(const MeshNode *node, const Colour *color,
                                         float fog);
// DAT_009dcf68's texture coordinates from the node's x and y, as a map
// from above: u = x * scale + offset, times g_texture_scale
extern "C" void (__stdcall *DAT_009dd18c)(const MeshNode *node, float u, float u_scale,
                                          float v, float v_scale);

// Triangles, each vertex a point on the screen (x, y, z), its colour, u, v,
// and, in most, its fog: 255 none, 0 all fog (Direct3D puts it in the
// specular colour's alpha). OpenGL ignores it. Not drawn if a vertex is far off
// the screen (2000 pixels) or out of depth.
// Red, green, blue:
extern "C" void (__stdcall *DAT_009dd15c)(
    const ScreenPoint *a, const Colour *a_color, float a_u, float a_v,
    const ScreenPoint *b, const Colour *b_color, float b_u, float b_v,
    const ScreenPoint *c, const Colour *c_color, float c_u, float c_v);
// The same with the fog:
extern "C" void (__stdcall *DAT_009dd160)(
    const ScreenPoint *a, const Colour *a_color, float a_u, float a_v, float a_fog,
    const ScreenPoint *b, const Colour *b_color, float b_u, float b_v, float b_fog,
    const ScreenPoint *c, const Colour *c_color, float c_u, float c_v, float c_fog);
// One alpha for the three (nothing calls it):
extern "C" void (__stdcall *DAT_009dd164)(
    const ScreenPoint *a, const Colour *a_color, float a_u, float a_v, float a_fog,
    const ScreenPoint *b, const Colour *b_color, float b_u, float b_v, float b_fog,
    const ScreenPoint *c, const Colour *c_color, float c_u, float c_v, float c_fog, float alpha);
// As DAT_009dd160, unless it faces away:
extern "C" void (__stdcall *DAT_009dd168)(
    const ScreenPoint *a, const Colour *a_color, float a_u, float a_v, float a_fog,
    const ScreenPoint *b, const Colour *b_color, float b_u, float b_v, float b_fog,
    const ScreenPoint *c, const Colour *c_color, float c_u, float c_v, float c_fog);
// Red, green, blue, alpha:
extern "C" void (__stdcall *DAT_009dd16c)(
    const ScreenPoint *a, const Colour *a_color, float a_u, float a_v,
    const ScreenPoint *b, const Colour *b_color, float b_u, float b_v,
    const ScreenPoint *c, const Colour *c_color, float c_u, float c_v);
extern "C" void (__stdcall *g_draw_coloured_triangle)(
    const ScreenPoint *a, const Colour *a_color, float a_u, float a_v, float a_fog,
    const ScreenPoint *b, const Colour *b_color, float b_u, float b_v, float b_fog,
    const ScreenPoint *c, const Colour *c_color, float c_u, float c_v, float c_fog);
// Unless it faces away:
extern "C" void (__stdcall *DAT_009dd174)(
    const ScreenPoint *a, const Colour *a_color, float a_u, float a_v, float a_fog,
    const ScreenPoint *b, const Colour *b_color, float b_u, float b_v, float b_fog,
    const ScreenPoint *c, const Colour *c_color, float c_u, float c_v, float c_fog);
// A rectangle: its edges in pixels, y down from the top whatever the
// backend; its colour with red in the low byte and alpha in the high
extern "C" void (__stdcall *DAT_009dd064)(float left, float right, float top, float bottom,
                                          float u_left, float u_right, float v_top, float v_bottom,
                                          DWORD color, float z);

// Textures: on or off (0: what's drawn next has none)
extern "C" void (__stdcall *DAT_009dd130)(int on);
// One taken for what's drawn next, with its filter, and its blending: off
// without alpha, else by alpha
extern "C" void (__stdcall *DAT_009dd134)(const TextureImage *texture);
// Uploaded, by its detail (0 if there's no room), and let go of
extern "C" int (__stdcall *DAT_009dd138)(TextureImage *texture);
extern "C" void (__stdcall *DAT_009dd13c)(TextureImage *texture);
// The three for textures whose +0x84 is set, which only Glide 3 has
extern "C" void (__stdcall *DAT_009dd140)(const TextureImage *texture);
extern "C" int (__stdcall *DAT_009dd144)(TextureImage *texture);
extern "C" void (__stdcall *DAT_009dd148)(TextureImage *texture);
// A film's frame put in the texture that's taken: 256 by 192 pixels, blue
// in the low byte (0x6776f0)
extern "C" int (__stdcall *DAT_009dd068)(const TextureImage *texture, const DWORD *pixels);
// The filter: linear or nearest; and between levels
extern "C" void (__stdcall *DAT_009dd150)(int linear, int levels);
// Whether textures repeat, or stop at their edges
extern "C" void (__stdcall *DAT_009dd118)(int repeat);

// States
extern "C" void (__stdcall *g_blend_adding)();        // blending adds: source + screen
extern "C" void (__stdcall *g_blend_off)();           // no blending
extern "C" void (__stdcall *g_blend_alpha)();         // blending by alpha
extern "C" void (__stdcall *g_write_depth)(int on);   // whether the depth is written
extern "C" void (__stdcall *g_test_depth)(int test);  // drawn where it's as near or nearer, or always
extern "C" void (__stdcall *g_dither)(int on);        // dithering
extern "C" void (__stdcall *g_set_fog_colour)(const Colour *color);     // the fog's colour
extern "C" void (__stdcall *g_set_fog)(int on);       // the fog
extern "C" void (__stdcall *DAT_009dcfb8)(float near_z, float far_z);  // z's 0 to 1 is this part
                                                                       // of the depth
extern "C" void (__stdcall *DAT_009dd074)(float red, float green, float blue);  // the gamma
extern "C" int (__stdcall *DAT_009dd06c)();           // whether it can draw a vertex's fog

// The terrain
//
// The cells in sight, with what the settings and the game ask to be shown
// over it: arrows, terrains and resources, each a texture that 0x612c80,
// its caller, loads first (0x751bf0, 0x751bd8, 0x751c04). a 0: the cells'
// triangles in plain blue and green, not lit.
extern "C" void (__stdcall *DAT_009dd054)(int a, int arrows, int terrains, int resources);
// The texture that's taken laid on the cells (x1, y1) to (x2, y2), those
// in sight: turned by angle (256 a turn) around (x, y) on the map. left,
// top, right and bottom are its size in cells. White:
extern "C" void (__stdcall *DAT_009dcfb4)(int x1, int y1, int x2, int y2, float x, float y, int angle,
                                          float left, float top, float right, float bottom);
// One colour, and whether it takes the terrain's fog:
extern "C" void (__stdcall *g_draw_ground_rectangle)(int x1, int y1, int x2, int y2, float x, float y, int angle,
                                                     float left, float top, float right, float bottom,
                                                     const Colour *color, int fogged);
// The terrain's own colours, and one alpha:
extern "C" void (__stdcall *g_draw_lit_ground_rectangle)(int x1, int y1, int x2, int y2, float x, float y, int angle,
                                                         float left, float top, float right, float bottom,
                                                         float alpha, int fogged);

// Only Glide's start fills these three; OpenGL and Direct3D leave them
extern "C" void (__stdcall *DAT_009dd058)(int a, int b);  // does nothing (0x5e4480)
extern "C" void (*DAT_009dd10c)();                        // a blend, which nothing calls
extern "C" void (__stdcall *DAT_009dd190)(int on);        // 0x5e3d70

// The screen's pixels from (left, top) to (right, bottom), red in the low
// byte, a line at a time from the top
extern "C" void (__stdcall *DAT_009dd084)(int left, int top, int right, int bottom, DWORD *pixels);

#endif
