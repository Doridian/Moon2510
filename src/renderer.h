// The renderer's interface (docs/RENDERER.md, slot by slot). It isn't a class:
// it's a table of function pointers, globals side by side, which each backend's
// start (OpenGL's is start_opengl) fills with its own functions and the rest of
// the game calls. All are __stdcall. What each does is told by the three
// backends' versions of it and its callers.
//
// With it what goes through it: a texture's images, the vertices, the faces
// kept for the end of the frame; and the devices and modes there are.
#ifndef E2150_RENDERER_H
#define E2150_RENDERER_H

#include <windows.h>
#include <gl/gl.h>
#include "mesh.h"

// What of Direct3D's an image holds, let go of with it
struct HeldComObject {
    void destruct();                    // the destructor
    __forceinline void let_go()
    {
        if (object)
            object->Release();
    }

    IUnknown *object;
};

// A texture's image as the renderer gets it (0x88 bytes, an element of
// Texture's array, read from a .tex). The game keeps the ones a backend holds
// in an array, and lets go of the oldest when an upload fails.
struct TextureImage {
    // src/texture.cpp
    TextureImage *construct();          // the constructor: no pixels, nothing uploaded
    void destruct();                    // the destructor
    TextureImage *deleting_destructor(unsigned flags);  // the deleting destructor
    void take(unsigned detail); // taken for what's drawn next, uploaded first at this
                                        // detail if it's there at less
    void upload(unsigned detail); // uploaded so
    void forget_upload();               // let go of by the renderer: it's uploaded anew when used
    void fill(DWORD color);             // all its pixels made this, and that
    // src/textureread.cpp
    int read(DWORD flags, class Stream *stream);                    // read, after its flags
    int read_jpeg(BYTE *data, int size);        // its pixels taken from a JPEG file's

    int last_frame;                     // the frame it was last drawn in (g_frame_number)
    DWORD image_flags;                  // the .tex's flags, among them whether it has alpha
                                        // (src/meshflags.h)
    int file_format;                    // the pixels' format in the .tex: 0x8888, 8 or 0x20000888
    unsigned width;                     // the width
    unsigned height;                    // the height
    unsigned level_count;               // the levels
    int extra_numbers[4];               // four numbers a .tex can have (its flags 0x10000 to
                                        // 0x80000)
    int pixel_count;                    // the pixels, all levels
    DWORD *pixels;                      // the pixels: red in the low byte, alpha in the high; each
                                        // level after the one twice its size
    GLuint gl_texture;                  // OpenGL's name for it, or 0
    BYTE unknown_34[0x50 - 0x34];       // Glide's from +0x38 and +0x4c
    unsigned wanted_detail;             // the most detail asked for in that frame
    unsigned detail_to_upload;          // the detail to upload: 0x1000 all, one less for each level
                                        // left out
    unsigned uploaded_detail;           // the detail uploaded, 0 when it isn't
    HeldComObject direct3d_surface;     // Direct3D's surface
    HeldComObject direct3d_texture;        // and texture
    BYTE unknown_64[0x84 - 0x64];
    int is_small;                       // one of Glide's small ones, kept together
#ifdef PORT
    int larger;                         // the player's picture in its place, 0: none (port/render/larger.h)
#endif
};

// The image of a texture: a side, of 16 a turn, and two numbers more
__forceinline TextureImage *image(const Texture *texture, unsigned side, int b, int c)
{
    return &texture->texture_images.elements[texture->image(side, b, c)];
}

// A texture no longer held, its image let go of with the last hold
static __forceinline void let_go_pixels(Texture *texture)
{
    if (--texture->writers == 0)
        image(texture, 0, 0, 0)->forget_upload();
}

// A texture's image, held while its pixels are used
struct HeldPixels {
    __forceinline HeldPixels(Texture *texture)
    {
        held = texture;
        texture->writers++;
        pixels = image(texture, 0, 0, 0)->pixels;
    }
    __forceinline ~HeldPixels()
    {
        let_go_pixels(held);
    }

    Texture *held;
    DWORD *pixels;
};

// The images a backend holds
class HeldImageArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual HeldImageArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef TextureImage *Element;
    void set_size_called(int size, int step, int free);  // MFC's SetSize (src/array.h)

    TextureImage **elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};
extern "C" HeldImageArray g_held_images;
// One taken out of them
extern "C" void __stdcall forget_held_image(TextureImage *texture);
// So many images made, each with pixels of its own (what's in them isn't
// cleared here: allocate_cleared does)
extern "C" void __stdcall make_images(TextureImageArray *images, int count, int width, int height,
                                      DWORD flags);

// A point on the screen: x and y in pixels and z, the depth, 0 to 1. y goes
// down, but up from the bottom under OpenGL: the sign of g_projection_scale_y, which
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
    Colour *set_opaque(const float *from);              // three of them, and the alpha full
                                                        // (src/treesprites.cpp)

    float parts[4];
};

// A vertex on the screen (0x40 bytes), as the slots that transform make
// them and the ones that draw faces take them
struct ScreenVertex {
    ScreenPoint screen_point;
    Colour colour;
#ifdef PORT
    float fog;                          // 255 none, 0 nothing else (src/opengl.cpp)
#else
    BYTE unknown_1c[4];
#endif
    float texture_coordinates[2];       // u, v, up to g_texture_scale
    int is_off_screen;                  // 1: off the screen, or out of depth: its faces aren't drawn
    float map_light[3];                 // the map's lights where it stands: red, green, blue
    float map_brightness;               // how bright the map is where it stands
    float sun_light;                    // the sun's light on it, from its normal
};

// The vertices of what's being drawn (50000) and of the faces kept for the
// end of the frame, three each (150000): made as the renderer starts
// (start_graphics_device)
class ScreenVertexArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual ScreenVertexArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef ScreenVertex Element;

    ScreenVertex *elements;             // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

extern "C" ScreenVertexArray g_drawn_vertices;
extern "C" ScreenVertexArray g_kept_vertices;

// What a kept face is drawn with
struct KeptLook {
    // The deleting destructor, the same as a texture's alone (src/mesh.h)
    void deleting_destructor(unsigned flags) { ((HeldMeshTexture *)&texture)->deleting_destructor(flags); }
    void construct();                   // the constructor: empty

    Texture *texture;                   // the texture, a counted reference
    int image_index;                    // which of its images
};

// How the kept faces look (50000; made with them)
class KeptLookArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual KeptLookArray *deleting_destructor(unsigned flags);   // the deleting destructor

    static const Vftable vftable;

    typedef KeptLook Element;

    KeptLook *elements;
    int count;
    int room;
    int grow_by;
};

extern "C" KeptLookArray g_kept_looks;
extern "C" int g_kept_face_count;       // how many faces are kept

// A graphics mode, counted (0x28 bytes)
class GraphicsMode : public Counted {
public:
    static const Vftable vftable;

    GraphicsMode *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor

    // Made inline, the base's constructor called
    __forceinline void construct()
    {
        Counted::construct();
        field_8 = 0;
        field_1c = 0;
        field_20 = 0;
        next = 0;
        set_vftable(this, &vftable);
    }

    int field_8;                        // 0 as it's made; what it says isn't known
    int width;                          // the width
    int height;                         // the height
    int pixel_bits;                     // the bits a pixel: 16, 24 or 32
    int field_18;                       // the same of these three
    int field_1c;
    int field_20;
    GraphicsMode *next;                 // the next of its device's
};

// A device the game can draw with, counted; each backend's enumeration
// makes its own from it
class GraphicsDevice : public Counted {
public:
    static const Vftable vftable;

    GraphicsDevice *construct();        // the constructor
    GraphicsDevice *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor

    ByteText name;                      // its name
    int backend;                        // the backend: 1 OpenGL, 2 Glide, 3 Direct3D
    GraphicsMode *modes;                // its modes, the first
    GraphicsMode *mode;                 // the mode it's to draw in
    int is_whole_screen;                // the whole screen, not a window
    int monitor;                        // the monitor's, as ScreenMonitor's, or 0
};

// OpenGL's (0x30 bytes, made in add_opengl_devices)
class OpenGlDevice : public GraphicsDevice {
public:
    static const Vftable vftable;

    OpenGlDevice *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor

    int pixel_formats[3];               // the pixel format for 16, 24 and 32 bits
    ByteText library_name;              // the library's name
};

// A monitor (0x48 bytes)
struct ScreenMonitor {
    int handle;                         // its handle, what monitor_index looks for
    RECT place;                         // where it is,
    RECT work_area;                     // and that without the taskbar
    DWORD monitor_flags;                // 1: the first of them
    char name[0x20];                    // its name
};

// The monitors' array
class MonitorArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual MonitorArray *deleting_destructor(unsigned flags);    // the deleting destructor

    static const Vftable vftable;

    typedef ScreenMonitor Element;

    ScreenMonitor *elements;
    int count;
    int room;
    int grow_by;
};

extern "C" MonitorArray g_monitors;
// The monitor's index in them, or -1
extern "C" int __stdcall monitor_index(int monitor);

// The devices there are, each backend's enumeration adding its own (the
// array's code is shared with the vehicles', src/vehicle.h)
struct GraphicsDevices {
    void set_size_called(int size, int grow, int release);

    BYTE unknown_00[0x4];
    Counted **elements;                 // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};
extern "C" GraphicsDevices g_graphics_devices;

// The last twenty frames: when each was, and what it drew
struct FrameRecord {
    __int64 moment;
    int triangles_asked;
    int triangles_drawn;
};
enum { FRAMES = 20 };
extern "C" FrameRecord g_frame_records[FRAMES];
extern "C" int g_next_frame_record;     // where the next goes,
extern "C" int g_first_frame_record;    // and the first

// The state the backends share
extern "C" int g_renderer_running;      // a backend is running
extern "C" int g_can_set_gamma;         // g_set_gamma works (0 under OpenGL)
extern "C" unsigned g_device_width;     // the screen's width
extern "C" unsigned g_device_height;    // and height
extern "C" float g_screen_width_float;  // the same as floats
extern "C" float g_screen_height_float;
extern "C" float g_half_screen_width;   // half the width
extern "C" float g_projection_scale_y;  // the same under OpenGL, negated under the others
extern "C" float DAT_009dd040;          // half the width too; nothing of ours reads it
extern "C" float g_half_screen_height;  // half the height
extern "C" float g_colour_scale;        // a colour's largest value: 1, or 255 under Glide
extern "C" int g_is_glide;              // 1 under Glide
extern "C" int g_frame_number;          // the frame's number
extern "C" int g_triangles_asked;       // triangles asked for this frame
extern "C" int g_triangles_drawn;       // and drawn
extern "C" float g_depth_near;          // the depth range's near end
extern "C" float g_depth_far;           // and far
extern "C" int g_texture_image_index;   // which of a texture's images the faces take

// What's added to a picture's left and top, and to its right and bottom, on
// the screen and in its image: without the filter, and with it
extern "C" float g_picture_edge_offset[2];
extern "C" float g_picture_far_edge_offset[2];
extern "C" float g_texture_edge_offset[2];
extern "C" float g_texture_far_edge_offset[2];

// Settings
extern "C" int g_shade_smoothly;        // Gouraud shading
extern "C" int g_filter_textures;       // textures filtered
extern "C" int g_draws_unlit_faces;     // faces with a texture of flags 0x40 drawn

// The interface

// The frame's start: cleared to the colour (red, green, blue, alpha, 0 to
// 1) and the depth to 1, if clear is set; the depth range is back to 0 to
// 1. 0 if it can't be drawn.
extern "C" int (__stdcall *g_begin_frame)(const Colour *color, int clear);
// The frame's end; show: put it on the screen
extern "C" int (__stdcall *g_end_frame)(int show);

// A node's faces whose field_6 has a bit of mask, from g_drawn_vertices's
// vertices; the ones facing away are left out. With a texture of flags
// 0x80 they're kept for g_draw_kept_faces instead.
extern "C" void (__stdcall *g_draw_faces)(Texture *texture, const MeshFaceArray *faces,
                                          int mask);
// Whether the mouse (g_mouse_screen_x, g_mouse_screen_y) is on one of the faces
extern "C" int (__stdcall *g_mouse_on_faces)(const MeshFaceArray *faces);
// The kept faces drawn (they're the caller's to forget: g_kept_face_count)
extern "C" void (__stdcall *g_draw_kept_faces)(int a);

// A node's vertices to g_drawn_vertices: the one choose_vertex_lighting chooses of the next
// three
extern "C" int (__stdcall *g_project_vertices)(const MeshNode *node);
extern "C" int (__stdcall *g_project_near_lights)(const MeshNode *node);  // with the lights near it
extern "C" int (__stdcall *g_project_near_lights_sse)(const MeshNode *node);  // the same, for the SSE
extern "C" int (__stdcall *g_project_sun_alone)(const MeshNode *node);  // with the sun alone
// The same, all one colour (red, green, blue, alpha). fog: when above 0,
// the vertices' instead of the map's (below; OpenGL ignores it)
extern "C" int (__stdcall *g_project_one_colour)(const MeshNode *node, const Colour *color,
                                                 float fog);
// g_drawn_vertices's texture coordinates from the node's x and y, as a map
// from above: u = x * scale + offset, times g_texture_scale
extern "C" void (__stdcall *g_map_texture_from_above)(const MeshNode *node, float u, float u_scale,
                                                      float v, float v_scale);

#ifdef PORT
// How far right, or up, a triangle's vertex may be for the triangle to be drawn.
// The original says 2000 pixels whatever the picture's size, and one that's
// wider lost what was at its right. A larger one than its 1024 has the room
// beyond its edge that 2000 leaves that.
inline float farthest_drawn(unsigned size)
{
    return size <= 1024 ? 2000.0f : size + (2000.0f - 1024.0f);
}
#endif

// Triangles, each vertex a point on the screen (x, y, z), its colour, u, v,
// and, in most, its fog: 255 none, 0 all fog (Direct3D puts it in the
// specular colour's alpha). OpenGL ignores it. Not drawn if a vertex is far off
// the screen (2000 pixels) or out of depth.
// Red, green, blue:
extern "C" void (__stdcall *g_draw_opaque_fogged_triangle)(
    const ScreenPoint *a, const Colour *a_color, float a_u, float a_v,
    const ScreenPoint *b, const Colour *b_color, float b_u, float b_v,
    const ScreenPoint *c, const Colour *c_color, float c_u, float c_v);
// The same with the fog:
extern "C" void (__stdcall *g_draw_fogged_triangle)(
    const ScreenPoint *a, const Colour *a_color, float a_u, float a_v, float a_fog,
    const ScreenPoint *b, const Colour *b_color, float b_u, float b_v, float b_fog,
    const ScreenPoint *c, const Colour *c_color, float c_u, float c_v, float c_fog);
// One alpha for the three (nothing calls it):
extern "C" void (__stdcall *g_draw_alpha_triangle)(
    const ScreenPoint *a, const Colour *a_color, float a_u, float a_v, float a_fog,
    const ScreenPoint *b, const Colour *b_color, float b_u, float b_v, float b_fog,
    const ScreenPoint *c, const Colour *c_color, float c_u, float c_v, float c_fog, float alpha);
// As g_draw_fogged_triangle, unless it faces away:
extern "C" void (__stdcall *g_draw_facing_fogged_triangle)(
    const ScreenPoint *a, const Colour *a_color, float a_u, float a_v, float a_fog,
    const ScreenPoint *b, const Colour *b_color, float b_u, float b_v, float b_fog,
    const ScreenPoint *c, const Colour *c_color, float c_u, float c_v, float c_fog);
// Red, green, blue, alpha:
extern "C" void (__stdcall *g_draw_tinted_triangle)(
    const ScreenPoint *a, const Colour *a_color, float a_u, float a_v,
    const ScreenPoint *b, const Colour *b_color, float b_u, float b_v,
    const ScreenPoint *c, const Colour *c_color, float c_u, float c_v);
extern "C" void (__stdcall *g_draw_coloured_triangle)(
    const ScreenPoint *a, const Colour *a_color, float a_u, float a_v, float a_fog,
    const ScreenPoint *b, const Colour *b_color, float b_u, float b_v, float b_fog,
    const ScreenPoint *c, const Colour *c_color, float c_u, float c_v, float c_fog);
// Unless it faces away:
extern "C" void (__stdcall *g_draw_facing_tinted_triangle)(
    const ScreenPoint *a, const Colour *a_color, float a_u, float a_v, float a_fog,
    const ScreenPoint *b, const Colour *b_color, float b_u, float b_v, float b_fog,
    const ScreenPoint *c, const Colour *c_color, float c_u, float c_v, float c_fog);
// A rectangle: its edges in pixels, y down from the top whatever the
// backend; its colour with red in the low byte and alpha in the high
extern "C" void (__stdcall *g_draw_rectangle)(float left, float right, float top, float bottom,
                                              float u_left, float u_right, float v_top, float v_bottom,
                                              DWORD color, float z);

// Textures: on or off (0: what's drawn next has none)
extern "C" void (__stdcall *g_set_textured)(int on);
// One taken for what's drawn next, with its filter, and its blending: off
// without alpha, else by alpha
extern "C" void (__stdcall *g_take_texture)(const TextureImage *texture);
// Uploaded, by its detail (0 if there's no room), and let go of
extern "C" int (__stdcall *g_upload_texture)(TextureImage *texture);
extern "C" void (__stdcall *g_release_texture)(TextureImage *texture);
// The three for textures whose +0x84 is set, which only Glide 3 has
extern "C" void (__stdcall *g_take_small_texture)(const TextureImage *texture);
extern "C" int (__stdcall *g_upload_small_texture)(TextureImage *texture);
extern "C" void (__stdcall *g_release_small_texture)(TextureImage *texture);
// A film's frame put in the texture that's taken: 256 by 192 pixels, blue
// in the low byte (MoviePlayer::show_picture)
extern "C" int (__stdcall *g_put_film_frame)(const TextureImage *texture, const DWORD *pixels);
// The filter: linear or nearest; and between levels
extern "C" void (__stdcall *g_set_texture_filter)(int linear, int levels);
// Whether textures repeat, or stop at their edges
extern "C" void (__stdcall *g_set_texture_repeat)(int repeat);

// States
extern "C" void (__stdcall *g_blend_adding)();        // blending adds: source + screen
extern "C" void (__stdcall *g_blend_off)();           // no blending
extern "C" void (__stdcall *g_blend_alpha)();         // blending by alpha
extern "C" void (__stdcall *g_write_depth)(int on);   // whether the depth is written
extern "C" void (__stdcall *g_test_depth)(int test);  // drawn where it's as near or nearer, or always
extern "C" void (__stdcall *g_dither)(int on);        // dithering
extern "C" void (__stdcall *g_set_fog_colour)(const Colour *color);     // the fog's colour
extern "C" void (__stdcall *g_set_fog)(int on);       // the fog
extern "C" void (__stdcall *g_set_depth_part)(float near_z, float far_z);  // z's 0 to 1 is this part
                                                                       // of the depth
extern "C" void (__stdcall *g_set_gamma)(float red, float green, float blue);   // the gamma
extern "C" int (__stdcall *g_can_draw_two_textures)();  // whether it can draw a vertex's fog

// The terrain
//
// The cells in sight, with what the settings and the game ask to be shown
// over it: arrows, terrains and resources, each a texture that its
// caller, draw_ground, loads first. is_lit 0: the cells' triangles in plain
// blue and green.
extern "C" void (__stdcall *g_draw_terrain)(int is_lit, int arrows, int terrains, int resources);
// The texture that's taken laid on the cells (x1, y1) to (x2, y2), those
// in sight: turned by angle (256 a turn) around (x, y) on the map. left,
// top, right and bottom are its size in cells. White:
extern "C" void (__stdcall *g_lay_texture_on_cells)(int x1, int y1, int x2, int y2, float x, float y,
                                                    int angle,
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
extern "C" void (__stdcall *DAT_009dd058)(int a, int b);  // does nothing in Glide either
extern "C" void (*DAT_009dd10c)();                        // a blend, which nothing calls
extern "C" void (__stdcall *DAT_009dd190)(int on);        // a state, which nothing sets

// The screen's pixels from (left, top) to (right, bottom), red in the low
// byte, a line at a time from the top
extern "C" void (__stdcall *g_read_screen)(int left, int top, int right, int bottom, DWORD *pixels);

#endif
